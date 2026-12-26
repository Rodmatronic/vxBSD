/*
 * executing programs. for ELF binaries
 * with MUSL libc (though works on others).
 * 
 * TODO: ugly ugly ugly!
 */

#include <kernel/types.h>
#include <kernel/memlayout.h>
#include <kernel/proc.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>
#include <kernel/elf.h>
#include <kernel/errno.h>
#include <kernel/stat.h>
#include <kernel/file.h>

int execve_die(int errno, struct inode *ip){
	if (ip)
		iunlockput(ip);
	return errno;
}

int execve(char *path, char **argv, char **envp){
	char *s, *last;
	int i, off;
	unsigned int argc, envc, sz, sp, ustack[3+MAXARG+1+MAXARG+1];
	struct elfhdr elf;
	struct inode *ip;
	struct proghdr ph;
	pde_t *pgdir, *oldpgdir;
	struct proc *curproc = myproc();
	char buf[128];
	char *nargv[MAXARG];

	if ((ip = namei(path)) == 0)
		return -ENOENT;

	ilock(ip);

	if (S_ISDIR(ip->mode))
		return execve_die(-EISDIR, ip);

	pgdir = 0;

	if (readi(ip, buf, 0, sizeof(buf)) < 2)
		return execve_die(-ENOEXEC, ip);

	// SHEBANG handler
	if (buf[0] == '#' && buf[1] == '!'){
		char *p = buf + 2;
		while(*p == ' ' || *p == '\t') p++;
		char *interp = p;
		while(*p && *p != ' ' && *p != '\t' && *p != '\n')
			p++;
		*p = 0; // terminate interpreter path

		nargv[0] = interp;
		nargv[1] = path;
		for(i = 1; argv[i] && i < MAXARG-2; i++)
			nargv[i+1] = argv[i];
		nargv[i+1] = 0;

		iunlockput(ip);
		return execve(interp, nargv, envp);
	}

	// Check ELF header
	if (readi(ip, (char*)&elf, 0, sizeof(elf)) != sizeof(elf))
		return execve_die(-ENOEXEC, ip);
	if (elf.magic != ELF_MAGIC)
		return execve_die(-ENOEXEC, ip);

	if ((pgdir = setupkvm()) == 0)
		return execve_die(-ENOMEM, ip);

	debug("\n1\n\n");

	// Load program into memory.
	sz = 0;
	for(i=0, off=elf.phoff; i<elf.phnum; i++, off+=sizeof(ph)){
		debug("readi...");
		if (readi(ip, (char*)&ph, off, sizeof(ph)) != sizeof(ph))
			return execve_die(-ENOEXEC, ip);
		debug("ELF...");
		if (ph.type != ELF_PROG_LOAD)
			continue;
		debug("TYPE...");
		if (ph.memsz < ph.filesz)
			return execve_die(-ENOEXEC, ip);
		debug("ph.memsz < ph.filesz...");
		if (ph.vaddr + ph.memsz < ph.vaddr)
			return execve_die(-ENOEXEC, ip);
		debug("ph.vaddr + ph.memsz < ph.vaddr...");
		if ((sz = allocuvm(pgdir, sz, ph.vaddr + ph.memsz)) == 0)
			return execve_die(-ENOMEM, ip);
		debug("(ph.vaddr = 0x%x, ip = 0x%x, ph.off = 0x%x, ph.filesz = 0x%x)...", ph.vaddr, ip, ph.off, ph.filesz);
		if (loaduvm(pgdir, (char*)ph.vaddr, ip, ph.off, ph.filesz) < 0)
			return execve_die(-ENOMEM, ip);
		debug("conitnue...");
	}

	debug("\ndone!\n");

	// setuid-root binaries (eg. su)
	curproc->euid = curproc->uid;
	curproc->egid = curproc->gid;
	if (ip->mode & S_ISUID)
		curproc->euid = ip->uid;
	if (ip->mode & S_ISGID)
		curproc->egid = ip->gid;

	iunlockput(ip);
	ip = 0;

	// Allocate two pages at the next page boundary.
	// Make the first inaccessible.	Use the second as the user stack.
	sz = PGROUNDUP(sz);
	if ((sz = allocuvm(pgdir, sz, sz + USERSTACK)) == 0)
		return execve_die(-ENOMEM, ip);
	clearpteu(pgdir, (char*)(sz - USERSTACK));
	sp = sz;

	// Push argument strings, prepare rest of stack in ustack.
	for(argc = 0; argv[argc]; argc++){
		if (argc >= MAXARG)
			return execve_die(E2BIG, ip);
		sp = (sp - (strlen(argv[argc]) + 1)) & ~3;
		if (copyout(pgdir, sp, argv[argc], strlen(argv[argc]) + 1) < 0)
			return execve_die(E2BIG, ip);
		ustack[1 + argc] = sp;
	}
	ustack[1 + argc] = 0;

	// Push environment strings
	for(envc = 0; envp && envp[envc]; envc++) {
		if (envc >= MAXARG)
			return execve_die(E2BIG, ip);
		sp = (sp - (strlen(envp[envc]) + 1)) & ~3;
		if (copyout(pgdir, sp, envp[envc], strlen(envp[envc]) + 1) < 0)
			return execve_die(E2BIG, ip);
		ustack[1 + argc + 1 + envc] = sp;
	}

	ustack[0] = argc;

	ustack[1 + argc + 1 + envc] = 0;	// null terminate envp
	ustack[1 + argc + 1 + envc + 1] = 6;	// AT_PAGESZ
	ustack[1 + argc + 1 + envc + 2] = 4096;
	ustack[1 + argc + 1 + envc + 3] = 0;	// AT_NULL
	ustack[1 + argc + 1 + envc + 4] = 0;	// AT_NULL

	int frame = (1 + argc + 1 + envc + 1 + 4) * 4;
	sp -= frame;

	if (copyout(pgdir, sp, ustack, frame) < 0)
		return execve_die(-ENOMEM, ip);

	// Save program name for debugging.
	for(last=s=path; *s; s++)
		if (*s == '/')
			last = s+1;
	safestrcpy(curproc->name, last, sizeof(curproc->name));

	// Commit to the user image.
	oldpgdir = curproc->pgdir;
	curproc->pgdir = pgdir;
	curproc->sz = sz;
	curproc->tf->eip = elf.entry;	// main
	curproc->tf->esp = sp;
	curproc->tls_base = 0;
	curproc->tf->gs = 0;
	switchuvm(curproc);
	freevm(oldpgdir);

	for (int i = 0; i < NSIG; i++)
		curproc->sighandlers[i] = (uint32_t)SIG_DFL;

	return 0;
}
