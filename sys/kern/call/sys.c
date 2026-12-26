/*
 * i386 system calls which allow userspace->
 * kernel communication. syscalls are in the
 * order defined in syscall.h .
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/stat.h>
#include <kernel/proc.h>
#include <kernel/file.h>
#include <kernel/fcntl.h>
#include <kernel/tty.h>
#include <kernel/utsname.h>
#include <kernel/errno.h>
#include <kernel/ioctls.h>
#include <kernel/select.h>
#include <kernel/reboot.h>
#include <kernel/major.h>
#include <kernel/poll.h>
#include <kernel/var.h>
#include <version.h>

int errno = 0;

// Is the file descriptor valid?
bool verify_fd(int fd){
	if (fd > NOFILE - 1 || fd < 0)
		return false;
	return true;
}

// Allocate a file descriptor for the given file.
// Takes over file reference from caller on success.
int fdalloc(struct file *f){
	int fd;
	struct proc *curproc = myproc();

	for (fd = 0; fd < NOFILE; fd++){
		if (curproc->ofile[fd] == 0){
			curproc->ofile[fd] = f;
			return fd;
		}
	}
	return -1;
}

int copy_strings(uint32_t uargv, char **argv){
	uint32_t utemp;
	int i;

	memset(argv, 0, MAXARG * sizeof(*argv));
	for (i=0;; i++){
		if (i >= MAXARG)
			return -EINVAL;
		if (fetchint(uargv+4*i, (int*)&utemp) < 0)
			return -ENOMEM;
		if (utemp == 0){
			argv[i] = 0;
			break;
		}
		if (fetchstr(utemp, &argv[i]) < 0)
			return -EPERM;
	}
	return 0;
}

/* both setre* functions are from linux 0.11 */
int setreuid(int ruid, int euid){
	int old_ruid = myproc()->uid;
	struct proc *p = myproc();

	if (p->uid>0 || ruid>0) {
		if ((p->euid==ruid) || (old_ruid == ruid) || suser())
			p->uid = ruid;
		else
			return -EPERM;
	}
	if (p->uid>0 || euid>0) {
		if ((old_ruid == euid) || (p->euid == euid) || suser())
			p->euid = euid;
		else {
			p->uid = old_ruid;
			return -EPERM;
		}
	}
	return 0;
}

int setregid(int rgid, int egid){
	struct proc *p = myproc();

	if (p->gid>0 || rgid>0) {
		if ((p->gid == rgid) || suser())
			p->gid = rgid;
		else
			return -EPERM;
	}
	if (p->gid>0 || egid>0) {
		if ((p->gid == egid) || (p->egid == egid) || (p->sgid == egid) || suser())
			p->egid = egid;
		else
			return -EPERM;
	}
	return 0;
}

void ctrl_alt_del(void){
	if (vars.ctrlaltdel){
		printf("console abort: reboot (y/n)? ");
prompt:
		switch(getchar()){
			case 'y':
				printf("y ");
				reboot(RB_AUTOBOOT|RB_DUMP);
				printf("please press the reset button\n");
				cli();
				for(;;);
				break;
			case 'n':
				printf("n\n");
				break;
			default:
				goto prompt;
				break;
		}
	} else {
		struct proc * init = find_proc(1, NULL);
		if (init)
			kill(init->pid, SIGINT);
	}
}

/*
 * actual syscalls start here!
 */

void sys_exit(int status){
	exit(status);
}

int sys_fork(void){
	return fork();
}

int sys_read(int fd, void * buf, size_t count){
	struct file *file = myproc()->ofile[fd];
	if (verify_fd(fd) == false)
		return -EBADF;
	return file_read(file, buf, count);
}

int sys_write(int fd, void * buf, size_t count){
	struct file *file = myproc()->ofile[fd];
	if (verify_fd(fd) == false)
		return -EBADF;
	return file_write(file, buf, count);
}

int sys_open(char * path, mode_t omode, mode_t mode){
	return do_open(path, omode, mode);
}

int sys_close(int fd){
	struct file *file = myproc()->ofile[fd];
	if (verify_fd(fd) == false)
		return -EBADF;
	myproc()->ofile[fd] = 0;
	file_close(file);
	return 0;
}

int sys_waitpid(int pid, int * status, int options){
	return (waitpid(-1, status, 0)); // Wait for any child
}

int sys_creat(char * path, int mode){
	int fd;
	struct inode *ip;
	struct file *f;

	/* forced create+truncate */
	ip = create(path,(S_IFREG|mode) & ~myproc()->umask,0);
	if (IS_ERR(ip))
		return PTR_ERR(ip);
	if (ip==0)
		return -ENOENT;

	itrunc(ip);

	if ((f=file_alloc())==0 || (fd=fdalloc(f))<0){
		if (f){
			ip->mtime=epoch_mktime();
			file_close(f);
		}
		iunlockput(ip);
		return -ENOENT;
	}

	iunlock(ip);

	f->type=FD_INODE;
	f->ip=ip;
	f->readable=0;
	f->writable=1;
	f->off=0;

	return fd;
}

int sys_link(char * old, char * new){
	struct inode *dp, *ip;
	char name[DIRSIZ];

	if ((ip = namei(old)) == 0)
		return -ENOENT;

	if ((errno = ilock(ip)))
		return errno;

	ip->nlink++;
	iupdate(ip);
	iunlock(ip);

	if ((dp = nameiparent(new, name)) == 0)
		goto bad;
	if ((errno = ilock(dp)))
		goto bad;
	if (dp->mount != ip->mount || dirlink(dp, name, ip->inum) < 0){
		iunlockput(dp);
		goto bad;
	}
	iunlockput(dp);
	iput(ip);

	return 0;

bad:
	ilock(ip);
	ip->nlink--;
	iupdate(ip);
	iunlockput(ip);
	return -ENOENT;
}

int sys_unlink(char * path){
	return do_unlink(path);
}

int sys_execve(char * path, uint32_t uargv, uint32_t uenvp){
	struct inode *ip;
	struct proc *p = myproc();
	char *argv[MAXARG], *envp[MAXARG];
	uint32_t mode, owner, group;
	int can_exec = 0;

	copy_strings(uargv, argv);
	copy_strings(uenvp, envp);

	ip = namei(path);
	if (ip == 0)
		return -ENOENT;

	if ((errno = ilock(ip)))
		return errno;
	mode = ip->mode;
	owner = ip->uid;
	group = ip->gid;

	if (p->uid == owner)
		can_exec = mode & S_IXUSR;
	else if (p->gid == group)
		can_exec = mode & S_IXGRP;
	else
		can_exec = mode & S_IXOTH;

	if (!can_exec) {
		iunlockput(ip);
		return -EPERM;
	}

	iunlockput(ip);
	return execve(path, argv, envp);
}

int sys_chdir(char * path){
	struct inode *ip;
	struct proc *curproc = myproc();

	if ((ip = namei(path)) == 0){
		return -ENOENT;
	}
	if ((errno = ilock(ip)))
		return errno;
	if ((ip->mode & S_IFMT) != S_IFDIR){
		iunlock(ip);
		return -ENOTDIR;
	}
	iunlock(ip);
	curproc->cwd = ip;
	return 0;
}

int sys_time(time_t tloc){
	tloc = epoch_mktime();  // seconds since epoch
	return tloc;
}

int sys_mknod(char * path, int mode, int dev){
	struct inode *ip;
	struct superblock * sb;

	if (!suser())
		return -EPERM;

	ip = create(path, mode, dev);
	if (IS_ERR(ip))
		return PTR_ERR(ip);

	if ((mode & S_IFMT) == S_IFBLK){
		sb = get_superblock(ip->mount);
		if (IS_ERR(sb))
			return PTR_ERR(sb);
		ip->size = sb->fs_size * sb->block_size;
	}

	iunlockput(ip);
	return 0;
}

int sys_chmod(char * path, mode_t mode){
	return do_chmod(path, mode);
}

int sys_chown(char * path, uid_t owner, gid_t group){
	return do_chown(path, owner, group);
}

int sys_break(void){
	return -ENOSYS;
}

int sys_stat(void){
	return -ENOSYS;
}

int sys_lseek(int fd, off_t offset, int whence){
	struct file *file = myproc()->ofile[fd];

	if (verify_fd(fd) == false)
		return -EBADF;

	if (file->type == FD_PIPE)
		return -ESPIPE;

	if ((errno = ilock(file->ip)))
		return errno;

	switch (whence) {
		case SEEK_SET:
			file->off = offset;
			break;
		case SEEK_CUR:
			file->off += offset;
			break;
		case SEEK_END:
			file->off = file->ip->size + offset;
			break;
		default:
			iunlock(file->ip);
			return -EINVAL;
		}

		iunlock(file->ip);
		return file->off;
}

int sys_getpid(void){
	return myproc()->pid;
}

int sys_mount(char * source, char * target, char * filesystem_type, unsigned long mountflags, void * data){
	printf("should mount %s to %s with %s (%d)\n", source, target, filesystem_type, mountflags);
	return -ENOSYS;
}

int sys_umount(char * target){
	printf("should umount %s\n", target);
	return -1;
}

int sys_setuid(uid_t uid){
	return(setreuid(uid, uid));
}

int sys_getuid(void){
	return myproc()->uid;
}

int sys_stime(time_t epoch){
	if (!suser())
		return -EPERM;

	vars.raw_clock_realtime = epoch * 1000000000ULL;
	return 0;
}

int sys_ptrace(void){
	return -ENOSYS;
}

int sys_alarm(uint32_t ticks){
	struct proc *p = myproc();

	if (ticks < 0)
		return -EPERM;

	int old = p->alarminterval;

	p->alarmticks = ticks;
	p->alarminterval = ticks;

	return old;
}

int sys_fstat(int fd, struct stat * statbuf){
	struct file *file = myproc()->ofile[fd];

	if (verify_fd(fd) == false)
		return -EBADF;

	// Use memset to ensure padding is zeroed
	memset(statbuf, 0, sizeof(&statbuf));
	stati(file->ip, statbuf);

	if (copyout(myproc()->pgdir, (uint32_t)statbuf, statbuf, sizeof(statbuf)) < 0)
		return -ENOENT;

	return 0;
}

int sys_pause(void){
	pause();
	return 0;
}

int sys_utime(char * path){
	struct inode *ip;
	time_t now;

	ip = namei(path);
	if (ip == 0)
		return -ENOENT;

	if ((errno = ilock(ip)))
		return errno;
	now = epoch_mktime();
	ip->atime = now;
	ip->mtime = now;
	iupdate(ip);
	iunlockput(ip);
	return 0;
}

int sys_stty(void){
	return -ENOSYS;
}

int sys_gtty(void){
	return -ENOSYS;
}

int sys_access(char * path, mode_t mode){
	return do_access(path, mode);
}

int sys_nice(void){
	return -ENOSYS;
}

int sys_ftime(void){
	return -ENOSYS;
}

int sys_sync(void){
	sync();
	return 0;
}

int sys_kill(pid_t pid, int signo){
	struct proc *p = find_proc(pid, myproc()->parent);

	if (signo < 1 || signo >= NSIG)
		return -EINVAL;

	if (p->euid != myproc()->euid && myproc()->euid != 0)
		return -EPERM;

	return kill(pid, signo);
}

int sys_rename(void){
	return -ENOSYS;
}

int sys_mkdir(char * path, mode_t mode){
	struct inode *ip;

	ip = create(path, (S_IFDIR | S_IRUSR | S_IXUSR | S_IWUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) & ~myproc()->umask, 0);
	if (IS_ERR(ip))
		return PTR_ERR(ip);
	iunlockput(ip);
	return 0;
}

int sys_rmdir(char * path){
	struct inode *ip, *dp;
	static struct dirent de;
	char name[DIRSIZ];
	uint32_t off;

	if ((dp = nameiparent(path, name)) == 0)
		return -ENOENT;

	if ((errno = ilock(dp)))
		return errno;

	if (myproc()->uid != dp->uid) {
		iunlockput(dp);
		return -EPERM;
	}

	if (namecmp(name, ".") == 0 || namecmp(name, "..") == 0) {
		iunlockput(dp);
		return -EPERM;
	}

	if ((ip = dirlookup(dp, name, &off)) == 0) {
		iunlockput(dp);
		return -ENOENT;
	}
	if ((errno = ilock(ip))){
		iunlockput(dp);
		return errno;
	}

	if (!S_ISDIR(ip->mode)) {
		iunlockput(ip);
		iunlockput(dp);
		return -ENOTDIR;
	}

	if (!isdirempty(ip)) { // ensure the directory is empty
		iunlockput(ip);
		iunlockput(dp);
		return -ENOTEMPTY;
	}

	memset(&de, 0, sizeof(de));
	if (sizeof(de) != sizeof(de)){
		errno = -EIO;
		goto bad;
	}
	if ((errno = writei(dp, (char*)&de, off, sizeof(de))) < 0)
		goto bad; // panic("rmdir: writei");
	dp->nlink--;
	iupdate(dp);
	iunlockput(dp);

	ip->nlink--;
	iupdate(ip);
	iunlockput(ip);
	return 0;
bad:
	iunlock(dp);
	iunlock(ip);
	return errno;
}

int sys_dup(int fd){
	struct file *file = myproc()->ofile[fd];

	if (verify_fd(fd) == false)
		return -EBADF;

	if ((fd=fdalloc(file)) < 0)
		return -ENOENT;

	if (file_dup(file) == 0)
		return -ENOENT;

	return fd;
}

int sys_pipe(int * fd){
	struct file *rf, *wf;
	int fd0, fd1;

	if (pipe_alloc(&rf, &wf) < 0)
		return -ENOMEM;

	fd0 = -1;
	if ((fd0 = fdalloc(rf)) < 0 || (fd1 = fdalloc(wf)) < 0){
		if (fd0 >= 0)
			myproc()->ofile[fd0] = 0;
		file_close(rf);
		file_close(wf);
		return -ENOMEM;
	}
	fd[0] = fd0;
	fd[1] = fd1;
	return 0;
}

int sys_times(void){
	return -ENOSYS;
}

int sys_prof(void){
	return -ENOSYS;
}

/*
 * change the location of the program break (and return the new address)
 */
int sys_brk(uint32_t brk){
	struct proc * p = myproc();
	uint32_t new_brk, old_brk;

	if (brk < p->sz)
		return p->sz;
	new_brk = PGROUNDUP(brk);
	old_brk = PGROUNDUP(p->sz);
	if (old_brk == new_brk)
		return p->sz = brk;

	if (brk <= p->sz){
		p->sz = brk;
		do_munmap(new_brk, old_brk-new_brk);
		return brk;
	}

	do_mmap(0, old_brk, new_brk-old_brk, PROT_READ|PROT_WRITE|PROT_EXEC, MAP_FIXED|MAP_PRIVATE, 0);
	return brk;
}

int sys_setgid(gid_t gid){
	return setregid(gid, gid);
}

int sys_getgid(void){
	return myproc()->gid;
}

int sys_signal(int signum, uint32_t handler, uint32_t restorer){
	int i;
	struct proc *p = myproc();

	switch (signum){
		case SIGHUP: case SIGINT: case SIGQUIT: case SIGILL:
		case SIGTRAP: case SIGABRT: case SIGFPE: case SIGUSR1:
		case SIGSEGV: case SIGUSR2: case SIGPIPE: case SIGALRM:
		case SIGCHLD:
			i=(long) p->sighandlers[signum];
			p->sighandlers[signum] = handler;
			p->sigrestorers[signum] = restorer;
			return i;
		default: return -1;
	}

	uint32_t old = p->sighandlers[signum];
	p->sighandlers[signum] = handler;

	return old;
}

int sys_geteuid(void){
	return myproc()->euid;
}

int sys_getegid(void){
	return myproc()->egid;
}

int sys_acct(void){
	return -ENOSYS;
}

int sys_phys(void){
	return -ENOSYS;
}

int sys_lock(void){
	return -ENOSYS;
}

int sys_ioctl(int fd, int req, void * arg){
	struct file *file = myproc()->ofile[fd];
	struct tty *tty;
	struct proc * p = myproc();
	int tty_num;

	if (verify_fd(fd) == false)
		return -EBADF;

	tty_num = MINOR(file->ip->dev);
	if (tty_num == CURRENT_TTY)
		tty_num = p->tty;

	if (tty_num > NTTYS)
		return -EINVAL;
	tty = &ttys[tty_num];
	switch(req){
		case FBIOGET_FSCREENINFO:
			return ioctl_fix_screeninfo((struct fb_fix_screeninfo*)arg);
		case FBIOPUT_VSCREENINFO:
			return 0;
		case FBIOGET_VSCREENINFO:
			return ioctl_var_screeninfo((struct fb_var_screeninfo*)arg);
		case KDSETMODE:
			return 0;
		case TCGETS:
			return ioctl_get_termios(tty, (struct termios*)arg);
		case TCSETS:
		case TCSETSW:
		case TCSETSF:
			return ioctl_set_termios(tty, (struct termios*)arg);
		case TIOCGWINSZ: // 21523 / 0x5413 winsize
			if (MAJOR(file->ip->dev) != TTY_MAJOR)
				return -ENOTTY;
			return ioctl_get_winsize((struct winsize*)arg);
		case TIOCGPGRP:
			if (MAJOR(file->ip->dev) != TTY_MAJOR)
				return -ENOTTY;
			tty = &ttys[MINOR(file->ip->dev)];
			*(int *)arg = 0;
			return 0;
		case TIOCSPGRP:
			tty->pgrp = *(int *)arg;
			return 0;
		case VT_ACTIVATE: // linux stuff (switch)
			return 0;
//			if ((int)arg == 0)
//				return change_tty((int)myproc()->tty);
//			return change_tty((int)arg);
		case VT_WAITACTIVE:
			return 0;
		case VT_OPENQRY:
			return 0;
		case VT_GETMODE:
			return 0;
		case VT_SETMODE:
			return 0;
		case VT_GETSTATE:	// this should fill vt_stat
			return ioctl_fill_vstat((struct vt_stat*)arg);
		default:
			debug("\n\n\033[107m\033[1;90m%s: bad ioctl request [0x%x]\033[0m\n\n\n", myproc()->name, req);
			return -ENOTTY;
	}
}

int sys_fcntl(int fd, int cmd, int arg){
	struct file *file = myproc()->ofile[fd];
	struct proc *curproc = myproc();

	if (verify_fd(fd) == false)
		return -EBADF;

	switch(cmd){
		case F_DUPFD:
		case F_DUPFD_CLOEXEC:
			// find the lowest fd >= arg
			for (int i = arg; i < NOFILE; i++){
				if (curproc->ofile[i] == 0){
					curproc->ofile[i] = file;
					file_dup(file);
					if (cmd == F_DUPFD_CLOEXEC){
						curproc->close_on_exec |= (1 << i);
					}
					return i;
				}
			}
			return -EMFILE;
		case F_GETFD:
			if (curproc->close_on_exec & (1 << fd))
				return FD_CLOEXEC;
			return 0;
		case F_SETFD:
			if (arg&1)
				curproc->close_on_exec |= (1<<fd);
			else
				curproc->close_on_exec &= ~(1<<fd);
			return 0;
			/* socket stuff */
		case F_GETFL:
			return file->flags;
		case F_SETFL:
			//if (arg & ~O_APPEND)
			//	return -EPERM;
			file->flags &= ~(O_APPEND |O_NONBLOCK);
			file->flags |= arg & (O_APPEND |O_NONBLOCK);
			return 0;
			// i hate fcntl so much
		case F_SETOWN:
			sigio_rec = arg;
			return 0;
		case F_GETOWN:
			return -EPERM;
			/* end of socket stuff */
		default:
			return -EPERM;
	}
}

int sys_mpx(void){
	return -ENOSYS;
}

int sys_ulimit(void){
	return -ENOSYS;
}

int sys_oldolduname(void){
	return -ENOSYS;
}

int sys_umask(mode_t mask){
	mode_t old = myproc()->umask;
	myproc()->umask = mask & 0777;
	return old;
}

int sys_chroot(void){
	return -ENOSYS;
}

int sys_ustat(void){
	return -ENOSYS;
}

int sys_dup2(int oldfd, int newfd){
	struct file *f;
	struct proc *p = myproc();

	if (verify_fd(oldfd) == false)
		return -EBADF;

	if (oldfd < 0 || oldfd >= NOFILE || newfd < 0 || newfd >= NOFILE)
		return -EBADF;

	f = p->ofile[oldfd];
	if (f == 0)
		return -EBADF;

	if (oldfd == newfd)
		return newfd;

	if (p->ofile[newfd]){
		file_close(p->ofile[newfd]);
		p->ofile[newfd] = 0;
	}

	p->ofile[newfd] = f;
	file_dup(f);
	p->close_on_exec &= ~(1<<newfd);
	return newfd;
}

int sys_getppid(void){
	return myproc()->parent->pid;
}

int sys_getpgrp(void){
	return myproc()->pgrp;
}

int sys_setsid(void){
	struct proc *p = myproc();

	if (p->leader && !suser())
		return -EPERM;

	p->leader = 1;
	p->session = p->pid;
	p->pgrp = p->pid;
	p->tty = -1;
	return p->pgrp;
}

int sys_sigaction(void){
	return -ENOSYS;
}

int sys_sgetmask(void){
	return -ENOSYS;
}
int sys_ssetmask(void){
	return -ENOSYS;
}

int sys_setreuid(uid_t ruid, uid_t euid){
	return setreuid(ruid, euid);
}

int sys_setregid(gid_t rgid, gid_t egid){
	return setregid(rgid, egid);
}

int sys_sethostname(char * hostname, size_t len){
	if (!suser())
		return -EPERM;

	if (len > UTSNAME_SIZE)
		return -EINVAL;
	strncpy(vars.nodename, hostname, len);
	vars.nodename[len] = '\0';
	return 0;
}

struct rusage {
	struct timespec64 ru_utime; /* user CPU time used */
	struct timespec64 ru_stime; /* system CPU time used */
	long   ru_maxrss;	/* maximum resident set size */
	long   ru_ixrss;	 /* integral shared memory size */
	long   ru_idrss;	 /* integral unshared data size */
	long   ru_isrss;	 /* integral unshared stack size */
	long   ru_minflt;	/* page reclaims (soft page faults) */
	long   ru_majflt;	/* page faults (hard page faults) */
	long   ru_nswap;	 /* swaps */
	long   ru_inblock;       /* block input operations */
	long   ru_oublock;       /* block output operations */
	long   ru_msgsnd;	/* IPC messages sent */
	long   ru_msgrcv;	/* IPC messages received */
	long   ru_nsignals;      /* signals received */
	long   ru_nvcsw;	 /* voluntary context switches */
	long   ru_nivcsw;	/* involuntary context switches */
};

/*
 * This is effectively a placeholder
 */
int sys_getrusage(pid_t pid, struct rusage *uru){
	return 0;
	struct rusage ru;

	struct proc *pp = find_proc(pid, myproc());
	if (!pp)
		return -ESRCH;

	ru.ru_utime.tv_sec = 0;
	ru.ru_stime.tv_nsec = 0;
	ru.ru_maxrss = 0;
	ru.ru_ixrss = 0;
	ru.ru_idrss = 0;
	ru.ru_isrss = 0;
	ru.ru_minflt = 0;
	ru.ru_majflt = 0;
	ru.ru_nswap = 0;
	ru.ru_inblock = 0;
	ru.ru_oublock = 0;
	ru.ru_msgsnd = 0;
	ru.ru_msgrcv = 0;
	ru.ru_nsignals = 0;
	ru.ru_nvcsw = 0;
	ru.ru_nivcsw = 0;

	if (copyout(myproc()->pgdir, (uint32_t)uru, &ru, sizeof(ru)) < 0)
		return -EFAULT;

	return 0;
}

/*
 * Supplementary group IDs
 */
int sys_setgroups(size_t size, gid_t * ugroups){
	struct proc *p = myproc();

	if (!suser())
		return -EPERM;

	if (size < 0 || size > NGROUPS)
		return -EINVAL;

	memmove(p->groups, ugroups, size * sizeof(gid_t));
	return 0;
}

/*
 * TODO: THIS IS A STUB!
 */
int sys_select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds, struct timespec64 *timeout){
	struct tty *tty;
	struct proc * p = myproc();

	tty = &ttys[myproc()->tty];
	acquire(&tty->lock);

	while (tty->input_w == tty->input_r){	// TODO: This is a stub
		if (timeout){	// TODO: Right now, any timeout makes it return 0. It should return that once it has counted down.
			release(&tty->lock);
			return 0;
		}
		if (p->sigpending){
			release(&tty->lock);
			return -EINTR;
		}
		sleep(&tty->input_r, &tty->lock);
	}
	release(&tty->lock);
	return 1;
}

int sys_symlink(char * old, char * new){
	return sys_link(old, new);
}

int sys_oldlstat(void){
	return -ENOSYS;
}

int sys_readlink(char * path, size_t size, char * buf){
	struct inode *ip;
	int n;

	if ((ip = namei(path)) == 0) // don't follow symlinks
		return -ENOENT;

	if ((errno = ilock(ip)))
		return errno;

	if(!S_ISLNK(ip->mode)){
		iunlockput(ip);
		return -EINVAL;
	}

	if((n = readi(ip, buf, 0, size)) < 0){
		iunlockput(ip);
		return -EIO;
	}

	iunlockput(ip);
	return n;
}

int sys_reboot(int magic, int magic_too, int flag){
	if (!suser())
		return -EPERM;

	if (magic != 0xfee1dead || magic_too != 672274793)
		return -EINVAL;
	if (flag == 0x01234567)
		reboot(0);
	else if (flag == 0x89ABCDEF)
		vars.ctrlaltdel = 1;
	else if (!flag)
		vars.ctrlaltdel = 0;
	else
		return -EINVAL;
	return 0;
}

int sys_munmap(uint32_t addr, uint32_t size){
	if (addr > 0)
		return do_munmap(addr, size);
	return -EINVAL;
}

/*
 * The f versions of chmod & chown are the same, but use proc's ip instead of path
 */
int sys_fchmod(int fd, mode_t mode){
	struct file *file = myproc()->ofile[fd];

	if (verify_fd(fd) == false)
		return -EBADF;

	return do_chmod(file->path, mode);
}

int sys_fchown(int fd, uid_t owner, gid_t group){
	struct file *file = myproc()->ofile[fd];

	if (verify_fd(fd) == false)
		return -EBADF;

	return do_chown(file->path, owner, group);
}

int sys_setitimer(int which, const struct itimerval * restrict new_value, struct itimerval * old_value){
	struct proc *p = myproc();

	//debug(" (%s gave %ld, %ld) ", p->name, new_value->it_value.tv_usec, new_value->it_interval.tv_usec);
	if (old_value){
		old_value->it_interval.tv_usec = p->itimer_interval_us;
		old_value->it_value.tv_usec = p->itimer_value_us;
	}

	if (new_value){
		p->itimer_interval_us = new_value->it_interval.tv_usec;
		p->itimer_value_us = new_value->it_value.tv_usec;
	}
	return 0;
}

int sys_iopl(int level){
	struct trapframe *tf = myproc()->tf;

	if (!suser())
		return -EPERM;

	if (level < 0 || level > 3)
		return -EINVAL;

	// IOPL is bits 12-13 of EFLAGS
	tf->eflags = (tf->eflags & ~0x3000) | ((level & 3) << 12);
	return 0;
}

int sys_vhangup(void){
	myproc()->sigpending |= SIGHUP;
	return 0;
}

/*
 * Pretty much a placeholder
 */
int sys_idle(void){
	asm volatile("	sti\n"
					"hlt");
	return 0;
}

int sys_wait4(pid_t pid, int * status, int options){
	return waitpid(pid, status, options);
}

int sys_fsync(int fd){
	return sys_sync();
}

void sys_rt_sigreturn(void);

int sys_sigreturn(void){
	sys_rt_sigreturn();
	return 0;
}

int sys_setdomainname(char * domainname, size_t len){
	if (!suser())
		return -EPERM;

	if (len > UTSNAME_SIZE)
		return -EINVAL;
	strncpy(vars.domainname, domainname, len);
	vars.domainname[len] = '\0';
	return 0;
}

int sys_uname(struct utsname *u){
	char machine[UTSNAME_SIZE];
	strncpy(machine, arch_names[vars.arch], strlen(arch_names[vars.arch]));
	safestrcpy(u->sysname, KERN_OSTYPE, sizeof(u->sysname));
	safestrcpy(u->nodename, vars.nodename, sizeof(u->nodename));
	safestrcpy(u->release, KERN_OSRELEASE, sizeof(u->release));
	safestrcpy(u->version, KERN_VERSION, sizeof(u->version));
	safestrcpy(u->machine, machine, sizeof(u->machine));
	safestrcpy(u->domainname, vars.domainname, sizeof(u->domainname));
	return 0;
}

int sys_getpgid(void){
	return myproc()->parent->gid;
}

int sys_fchdir(int fd){
	struct file *file = myproc()->ofile[fd];
	struct proc *curproc = myproc();

	if (verify_fd(fd) == false)
		return -EBADF;

	if ((errno = ilock(file->ip)))
		return errno;
	if ((file->ip->mode & S_IFMT) != S_IFDIR){
		iunlock(file->ip);
		return -ENOTDIR;
	}
	iunlock(file->ip);
	curproc->cwd = file->ip;
	return 0;
}

/*
 * long lseek
 */
int sys__llseek(int fd, unsigned long offset_high, unsigned long offset_low, uint64_t * result, int whence){
	struct file *file = myproc()->ofile[fd];
	uint64_t offset;
	uint64_t new_offset;

	if (verify_fd(fd) == false)
		return -EBADF;

	if (file->type == FD_PIPE)
		return -ESPIPE;

	offset = ((uint64_t)offset_high << 32) | (uint64_t)offset_low;

	if ((errno = ilock(file->ip)))
		return errno;

	switch (whence) {
		case SEEK_SET:
			new_offset = offset;
			break;
		case SEEK_CUR:
			new_offset = file->off + offset;
			break;
		case SEEK_END:
			new_offset = file->ip->size + offset;
			break;
		default:
			iunlock(file->ip);
			return -EINVAL;
	}

	file->off = new_offset;
	iunlock(file->ip);
	*result = new_offset;
	return 0;
}

int sys_getdents(int fd, struct dirent *dp, size_t count){
	struct file *f;
	struct inode *ip;
	struct dirent de;
	struct superblock *sb;
	int n = 0;

	if (verify_fd(fd) == false)
		return -EBADF;

	f = myproc()->ofile[fd];
	ip = f->ip;
	if (ip == 0 || !(ip->mode & S_IFDIR))
		return -ENOENT;

	sb = get_superblock(ip->mount);
	if ((errno = ilock(ip)))
		return errno;
	while (f->off < ip->size){
		if (count - n < sizeof(struct dirent))
			break;

		int ret = sb->ops->getdents(ip, &f->off, &de);
		if (ret < 0)
			return -ENOENT;
		if (ret == 0)
			continue;

		if (copyout(myproc()->pgdir, (uint32_t)dp + n, (char*)&de, sizeof(de)) < 0){
			iunlock(ip);
			return -ENOMEM;
		}

		n += sizeof(struct dirent);
	}
	iunlock(ip);
	return n;
}

int sys__newselect(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds, struct timespec64 *timeout){
	return sys_select(nfds, readfds, writefds, exceptfds, timeout);
}

/*
 * multiple buffer read
 */
int sys_readv(int fd, uint32_t *vec, size_t count){
	struct file *file = myproc()->ofile[fd];
	int i;
	int total;

	if (verify_fd(fd) == false)
		return -EBADF;

	total = 0;
	for (i = 0; i < count; i++){
		char *p = (char*)vec[i * 2];
		int n = (int)vec[i * 2 + 1];
		int r = file_read(file, p, n);
		if (r < 0)
			return r;
		total += r;
		// Stop if we got a short read (EOF or would block)
		if (r < n)
			break;
	}
	return total;
}

/*
 * multiple buffer write
 */
int sys_writev(int fd, uint32_t * vec, size_t count){
	struct file *file = myproc()->ofile[fd];
	int i;
	int total;

	if (verify_fd(fd) == false)
		return -EBADF;

	total = 0;
	for (i = 0; i < count; i++){
		char *p = (char*)vec[i * 2];
		int n = (int)vec[i * 2 + 1];
		char tmp[n + 1];
		int r = file_write(file, p, n);
		memmove(tmp, p, n);
		tmp[n] = '\0';
		debug("'%s' ", tmp);
		if (r < 0)
			return r;
		total += r;
	}
	return total;
}

int sys_getsid(pid_t pid){
	if (pid == 0){
		struct proc * p = myproc();
		return p->session;
	} else {
		struct proc * p = find_proc(pid, NULL);
		if (p == NULL)
			return -ESRCH;
		return p->session;
	}
}

int sys_nanosleep(struct timespec *dur, struct timespec *rem){
	if (dur->tv_sec < 0)
		return -EINVAL;

	struct proc * p = myproc();
	uint64_t deadline = clock_now_ns() + dur->tv_sec * 1000000000ULL + dur->tv_nsec;

	acquire(&tickslock);
	while (clock_now_ns() < deadline){
		if (p->killed)
			break;
		sleep(&ticks, &tickslock);
	}
	release(&tickslock);
	return 0;
}

int sys_setresuid(uid_t uid, uid_t euid, uid_t suid){
	struct proc *p = myproc();

	if (uid < -1 || euid < -1 || suid < -1)
		return -EPERM;

	if (p->uid != 0) {
		if (uid != -1 && uid != p->uid && uid != p->euid)
			return -EPERM;
		if (euid != -1 && euid != p->uid && euid != p->suid)
			return -EPERM;
	}

	if (uid != -1)
		p->uid = uid;
	if (euid != -1)
		p->euid = euid;
	if (suid != -1)
		p->suid = suid;
	else if (euid != -1)
		p->suid = p->euid;

	return 0;
}

int sys_getresuid(uid_t *ruid, uid_t *euid, uid_t *suid){
	struct proc * p = myproc();

	if (copyout(p->pgdir, (uint32_t)ruid, (char*)&p->uid, sizeof(p->uid)) ||
			copyout(p->pgdir, (uint32_t)euid, (char*)&p->euid, sizeof(p->euid)) ||
			copyout(p->pgdir, (uint32_t)suid, (char*)&p->suid, sizeof(p->suid)))
		return -EFAULT;

	return 0;
}

// TODO: complete me!
// HACK: doesn't work right and is big and fat. Probably the cause for the
// deadlock in sockets. I hate you poll. i'm going to bed
int sys_poll(struct pollfd *fds, nfds_t nfds, int timeout){
	int ready = 0;
	int timed_out = 0;
	unsigned int ticks0 = ticks;
	struct file *f;

	// check if anything is already ready
	for (nfds_t i = 0; i < nfds; i++){
		fds[i].revents = 0;
		if (fds[i].fd < 0)
			continue;

		if (!verify_fd(fds[i].fd) || (f = myproc()->ofile[fds[i].fd]) == 0){
			fds[i].revents = POLLNVAL;
			ready=1;
			continue;
		}
		poll_check(f, fds, nfds, i, &ready);;
	}

	debug("poll nfds=%d, events %x, revents %x\n", nfds, fds[0].events, fds[0].revents);

	if (ready > 0 || timeout == 0)
		return ready;

	// nothing ready: sleep until something changes
	while (!timed_out){
		if (myproc()->killed)
			return -EINTR;

		ready = 0;
		for (nfds_t i = 0; i < nfds; i++){
			fds[i].revents = 0;
			if (fds[i].fd < 0)
				continue;

			if (!verify_fd(fds[i].fd) || (f = myproc()->ofile[fds[i].fd]) == 0){
				fds[i].revents = POLLNVAL;
				ready=1;
				continue;
			}
			poll_check(f, fds, nfds, i, &ready);
		}

		//debug("poll exit ready=%d revents=%x\n", ready, fds[0].revents);
		if (ready > 0 || timeout == 0)
			return ready;
		// sleep one tick
		acquire(&tickslock);
		sleep(&ticks, &tickslock);
		if (timeout > 0 && (ticks - ticks0) * (1000 / vars.raw_clock_freq_hz) >= timeout)
			timed_out = 1;
		release(&tickslock);
	}

	return 0;
}

int sys_setresgid(gid_t gid, gid_t egid, gid_t sgid){
	struct proc *p = myproc();

	if (gid < -1 || egid < -1 || sgid < -1)
		return -EPERM;

	if (p->gid != 0) {
		if (gid != -1 && gid != p->gid && gid != p->egid)
			return -EPERM;
		if (egid != -1 && egid != p->gid && egid != p->sgid)
			return -EPERM;
	}

	if (gid != -1)
		p->gid = gid;
	if (egid != -1)
		p->egid = egid;
	if (sgid != -1)
		p->sgid = sgid;
	else if (egid != -1)
		p->sgid = p->egid;

	return 0;
}

int sys_getresgid(gid_t *rgid, gid_t *egid, gid_t *sgid){
	struct proc * p = myproc();

	if (copyout(p->pgdir, (uint32_t)rgid, (char*)&p->gid, sizeof(p->gid)) ||
			copyout(p->pgdir, (uint32_t)egid, (char*)&p->egid, sizeof(p->egid)) ||
			copyout(p->pgdir, (uint32_t)sgid, (char*)&p->sgid, sizeof(p->sgid)))
		return -EFAULT;

	return 0;
}

/*
 * return signal
 */
void sys_rt_sigreturn(void){
	struct proc *p = myproc();

	// Restore the trapframe at the top of the trapframe stack, saved by dosignal
	p->sigreturn = 1;
	if (p->saved_trapframe_top > 0){
		//debug(" (saved eip=%x esp=%x) ", p->saved_frames[0].tf.eip, p->saved_frames[0].tf.esp);
		p->saved_trapframe_top--;
		*p->tf = p->saved_frames[p->saved_trapframe_top].tf;
		p->sigmask = p->saved_frames[p->saved_trapframe_top].sigmask;
	}
}

/*
 * signal mask
 */
int sys_rt_sigprocmask(int how, uint32_t *set, uint32_t *oldset){
	struct proc *curproc = myproc();

	// return old mask if requested
	if (oldset != 0)
		*oldset = curproc->sigmask;

	// apply new mask if provided
	if (set != 0) {
		uint32_t newmask = *set;
		newmask &= ~((1 << SIGKILL) | (1 << SIGSTOP));
		switch(how) {
			case SIG_BLOCK:
				curproc->sigmask |= newmask;
				break;
			case SIG_UNBLOCK:
				curproc->sigmask &= ~newmask;
				break;
			case SIG_SETMASK:
				curproc->sigmask = newmask;
				break;
			default:
				return -EPERM;
		}
	}

	return 0;
}

struct sigaction {
	uint32_t sa_handler;
	uint32_t sa_flags;
	uint32_t sa_restorer;
	uint32_t sa_mask;
};

int sys_rt_sigaction(int signum, struct sigaction *actp, struct sigaction*oldactp){
	struct sigaction act, oldact;

	if (signum < 1 || signum >= NSIG || signum == SIGKILL || signum == SIGSTOP)
		return -EPERM;

	struct proc *p = myproc();

	if (oldactp){
		oldact.sa_handler  = p->sighandlers[signum];
		oldact.sa_restorer = p->sigrestorers[signum];
		if (copyout(p->pgdir, (uint32_t)oldactp, (char*)&oldact, sizeof(oldact)) < 0)
			return -EFAULT;
	}

	if (actp){
		memmove(&act, actp, sizeof(act));
		if (act.sa_restorer == 0 || act.sa_restorer == (uint32_t)-1)
			return -EINVAL;

		p->sighandlers[signum] = act.sa_handler;
		p->sigrestorers[signum] = act.sa_restorer;
	}

	return 0;
}

/*
 * SYS_rt_sigsuspend is in proc.c
 */

/*
 * build a path from the proc's cwd
 */
int sys_getcwd(char * buf, size_t size){
	struct proc *curproc = myproc();
	struct inode *cwd = curproc->cwd;

	char path[DIRSIZ];
	int pos = DIRSIZ - 1;
	path[pos] = '\0';

	if ((errno = ilock(cwd)))
		return errno;
	struct inode *root = namei("/");

	while (cwd->inum != root->inum) {
		struct inode *parent = dirlookup(cwd, "..", 0);
		if (!parent) break;

		if ((errno = ilock(parent))){
			iunlock(cwd);
			return errno;
		}
		static struct dirent de;
		for (uint32_t off = 0; off < parent->size; off += sizeof(de)) {
			readi(parent, (char*)&de, off, sizeof(de));
			if (de.d_ino == cwd->inum) {
				int len = strlen(de.d_name);
				pos -= len + 1;
				path[pos] = '/';
				memmove(&path[pos + 1], de.d_name, len);
				break;
			}
		}
		iunlock(cwd);
		cwd = parent;
	}
	iunlock(cwd);
	iput(root);

	if (path[pos] == '\0') path[--pos] = '/';

	memmove(buf, &path[pos], 128 - pos);
	return (int)buf;
}

int sys_vfork(void){
	return sys_fork();
}

int sys_ugetrlimit(void){ // TODO: placeholder, bash needs this
	return -EOPNOTSUPP;
}

int sys_mmap2(uint32_t addr, uint32_t length, uint32_t prot, uint32_t flags, uint32_t fd, uint32_t pgoffset){
	struct file * file = 0;

	if (!(flags & MAP_ANONYMOUS)){
		file = myproc()->ofile[fd];
		if (verify_fd(fd) == false)
			return -EBADF;
	}

	return do_mmap(file, addr, length, prot, flags, pgoffset);
}

int sys_getuid32(void){
	return myproc()->uid;
}

int sys_getgid32(void){
	return myproc()->gid;
}

int sys_geteuid32(void){
	return myproc()->euid;
}

int sys_getegid32(void){
	return myproc()->egid;
}

int sys_setgroups32(size_t size, gid_t * ugroups){
	return sys_setgroups(size, ugroups);
}

int sys_fchown32(int fd, uid_t owner, gid_t group){
	return sys_fchown(fd, owner, group);
}

int sys_setresuid32(uid_t uid, uid_t euid, uid_t suid){
	return sys_setresuid(uid, euid, suid);
}

int sys_getresuid32(uid_t *ruid, uid_t *euid, uid_t *suid){
	return sys_getresuid(ruid, euid, suid);
}

int sys_setresgid32(gid_t gid, gid_t egid, gid_t sgid){
	return sys_setresgid(gid, egid, sgid);
}

int sys_getresgid32(gid_t *rgid, gid_t *egid, gid_t *sgid){
	return sys_getresgid(rgid, egid, sgid);
}

int sys_chown32(char * path, uid_t owner, gid_t group){
	return sys_chown(path, owner, group);
}

int sys_setuid32(uid_t uid){
	return sys_setuid(uid);
}

int sys_setgid32(gid_t gid){
	return sys_setgid(gid);
}

int sys_getdents64(int fd, struct dirent *dp, size_t count){
	return sys_getdents(fd, dp, count);
}

int sys_fcntl64(int fd, int cmd, int arg){
	return sys_fcntl(fd, cmd, arg);
}

struct user_desc {
	uint32_t entry_number;
	uint32_t base_addr;
	uint32_t limit;
	uint32_t flags;
};

int sys_set_thread_area(struct user_desc *u){
	struct proc *p = myproc();

	p->tls_base = u->base_addr;
	u->entry_number = SEG_TLS;

	cli();
	mycpu()->gdt[SEG_TLS] = SEG(STA_W, u->base_addr, 0xffffffff, DPL_USER);	// GDT slot 6
	sti();

	// Selector: (6 << 3) | 3 = 0x33, ring 3
	p->tf->gs = (SEG_TLS << 3) | 0x3;
	return 0;
}

/*
 * we aint got no threads
 */
void sys_exit_group(int status){
	exit(status);
}

/*
 * this syscall SHOULD return the thread ID, but we don't got that.
 * return PID.
 */
int sys_set_tid_address(int * tidptr){
	return myproc()->pid;
}

int sys_clock_settime32(int clkid, struct timespec64 * utp){
	if (!suser())
		return -EPERM;

	if (clkid != CLOCK_REALTIME)
		return -EPERM;

	system_time = utp->tv_sec - (vars.read_ticks_func() - vars.raw_clock_offset) / vars.raw_clock_freq_hz;
	return 0;
}

int sys_clock_settime64(int clkid, struct timespec64 * utp){
	return sys_clock_settime32(clkid, utp);
}

int sys_clock_gettime(int clkid, struct timespec64 *utp){
	int64_t tsc_delta, ns, tsc_now;

	tsc_now = vars.read_ticks_func();
	tsc_delta = tsc_now - vars.raw_clock_offset;

	int64_t seconds = tsc_delta / vars.raw_clock_freq_hz;
	int64_t remainder = tsc_delta % vars.raw_clock_freq_hz;
	ns = seconds * 1000000000LL + (remainder * 1000000000LL) / vars.raw_clock_freq_hz;

	switch(clkid) {
		case CLOCK_MONOTONIC:
			break;
		case CLOCK_REALTIME:
			ns += vars.raw_clock_realtime;
			break;
		default:
			return -EPERM;
	}

	struct timespec64 ts;
	ts.tv_sec = system_time + ns / 1000000000LL;
	ts.tv_nsec = ns % 1000000000LL;

	if (copyout(myproc()->pgdir, (uint32_t)utp, &ts, sizeof(ts)) < 0)
		return -EINVAL;
	return 0;
}

int sys_openat(int dirfd, char *path, int flags, mode_t mode){
	char decoded_path[DIRSIZ];

	if (at_decode_path(dirfd, path, decoded_path) == NULL)
		return -EBADF;
	return do_open(decoded_path, flags, mode);
}

int sys_fchownat(int dirfd, char * path, uid_t owner, gid_t group, int flags){
	char decoded_path[DIRSIZ];

	if (at_decode_path(dirfd, path, decoded_path) == NULL)
		return -EBADF;

	return do_chown(decoded_path, owner, group);
}

int sys_unlinkat(int dirfd, char * path, int flags){
	char decoded_path[DIRSIZ];

	if (at_decode_path(dirfd, path, decoded_path) == NULL)
		return -EBADF;

	return do_unlink(decoded_path);
}

/*
 * Pretty much a placeholder for the LN utility
 * to work correctly. sys_linkat is like sys_link
 * but doesn't allow directories, and should
 * probably accept flags.
 */
int sys_linkat(char * old, char * new){
	char name[DIRSIZ];
	struct inode *dp, *ip;

	if ((ip = namei(old)) == 0)
		return -ENOENT;

	if ((errno = ilock(ip)))
		return errno;

	if (S_ISDIR(ip->mode)){
		iunlockput(ip);
		return -EPERM;
	}

	ip->nlink++;
	iupdate(ip);
	iunlock(ip);

	if ((dp = nameiparent(new, name)) == 0)
		goto bad;
	if ((errno = ilock(dp)))
		goto bad;
	if (dp->mount != ip->mount || dirlink(dp, name, ip->inum) < 0){
		iunlockput(dp);
		goto bad;
	}
	iunlockput(dp);
	iput(ip);
	return 0;

bad:
	ilock(ip);
	ip->nlink--;
	iupdate(ip);
	iunlockput(ip);
	return -ENOENT;
}

int sys_fchmodat(int dirfd, char * path, mode_t mode, int flags){
	char decoded_path[DIRSIZ];

	if (at_decode_path(dirfd, path, decoded_path) == NULL)
		return -EBADF;
	return do_chmod(decoded_path, mode);
}

int sys_faccessat(int dirfd, char * path, mode_t mode){
	char decoded_path[DIRSIZ];

	if (at_decode_path(dirfd, path, decoded_path) == NULL)
		return -EBADF;
	return do_access(decoded_path, mode);
}

int sys_pselect6(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds, struct timespec64 *timeout){
	return sys_select(nfds, readfds, writefds, exceptfds, timeout);
}

int sys_pipe2(int * fd){
	return sys_pipe(fd);
}

int sys_prlimit64(void){ // TODO: placeholder, bash needs this
	return -EOPNOTSUPP;
}

int sys_socket(int domain, int type, int protocol){
	struct socket* sock;
	struct file * file;
	struct proc * p = myproc();
	int fd;

	if ((file = file_alloc()) == 0 || (fd = fdalloc(file)) < 0){
		file_close(file);
		return -ENFILE;
	}
	debug("%s wants a socket. %d\n", p->name, fd);

	if (!(sock = sock_alloc(1))){
		printf("sock_alloc: no more sockets\n");
		file_close(file);
		myproc()->ofile[fd] = 0;
		return -EAGAIN;
	}
	sock->file = file;
	sock->type = type;
	file->type = FD_SOCKET;
	file->sock = sock;
	file->readable = 1;
	file->writable = 1;
	return fd;
}

int sys_bind(int sockfd, struct sockaddr *addr, socklen_t addrlen){
	return sock_bind(sockfd, addr, addrlen);
}

int sys_connect(int sockfd, struct sockaddr *addr, socklen_t addrlen){
	return sock_connect(sockfd, addr, addrlen);
}

int sys_listen(int sockfd, int backlog){
	return sock_listen(sockfd, backlog);
}

int sys_accept4(int sockfd, struct sockaddr * addr, socklen_t addrlen, int flags){
	return sock_accept4(sockfd, addr, addrlen, flags);
}

int sys_getsockopt(int socket, int level, int option_name, const void *option_value, socklen_t option_len){
	return sock_getsockopt(socket, level, option_name, option_value, option_len);
}

int sys_setsockopt(int socket, int level, int option_name, const void *option_value, socklen_t option_len){
	return sock_setsockopt(socket, level, option_name, option_value, option_len);
}

int sys_sendto(int sockfd, void *buf, size_t len, int flags, struct sockaddr *dest_addr, int addrlen){
	return sock_sendto(sockfd, buf, len, flags, dest_addr, addrlen);
}

int sys_recvfrom(int sockfd, void * buf, size_t len, int flags, struct sockaddr * src_addr, socklen_t addrlen){
	return sock_recv(sockfd, buf, len, flags, src_addr, addrlen);
}

int sys_recvmsg(int fd, struct msghdr *msg, int flags){
	return sock_recvmsg(fd, msg, flags);
}

int sys_sendmsg(int sockfd, struct msghdr *msg, int flags){
	return sock_sendmsg(sockfd, msg, flags);
}

int sys_shutdown(int sockfd, int how){
	return sock_shutdown(sockfd, how);
}

int sys_statx(int dirfd, char * pathname, int flags, unsigned int mask, struct statx * user_statxbuf){
	struct statx stxbuf;
	struct inode *ip;
	struct stat st;
	struct superblock *sb;
	char decoded_path[DIRSIZ];

	if (pathname == NULL || pathname[0] == '\0'){
		struct file *file = myproc()->ofile[dirfd];
		if (file == NULL)
			return -EBADF;
		strncpy(decoded_path, file->path, DIRSIZ - 1);
		decoded_path[DIRSIZ - 1] = '\0';
	} else if (dirfd == AT_FDCWD){
		strncpy(decoded_path, pathname, DIRSIZ - 1);
		decoded_path[DIRSIZ - 1] = '\0';
	} else {
		if (at_decode_path(dirfd, pathname, decoded_path) == NULL)
			return -EBADF;
	}

	if ((ip = namei(decoded_path)) == 0)
		return -ENOENT;

	if ((errno = ilock(ip)))
		return errno;

	memset(&st, 0, sizeof(st));
	stati(ip, &st);
	memset(&stxbuf, 0, sizeof(stxbuf));

	sb = get_superblock(ip->mount);
	if (IS_ERR(sb))
		return PTR_ERR(sb);
	stxbuf.stx_mask = mask;
	stxbuf.stx_blksize = sb->block_size;
	stxbuf.stx_nlink = st.st_nlink;
	stxbuf.stx_uid = st.st_uid;
	stxbuf.stx_gid = st.st_gid;
	stxbuf.stx_mode = st.st_mode;
	stxbuf.stx_ino = st.st_ino;
	stxbuf.stx_size = st.st_size;
	stxbuf.stx_blocks = (st.st_size + 512) / 512; // required to be in 512-byte blocks
	stxbuf.stx_ctime.tv_sec = st.st_atime;
	stxbuf.stx_ctime.tv_nsec = 0;
	stxbuf.stx_mtime.tv_sec = st.st_mtime;
	stxbuf.stx_mtime.tv_nsec = 0;
	stxbuf.stx_btime.tv_sec = st.st_atime;
	stxbuf.stx_btime.tv_nsec = 0;
	stxbuf.stx_atime.tv_sec = st.st_mtime;
	stxbuf.stx_atime.tv_nsec = 0;
	stxbuf.stx_rdev_major = MAJOR(ip->dev);
	stxbuf.stx_rdev_minor = MINOR(ip->dev);

	iunlockput(ip);

	if (copyout(myproc()->pgdir, (uint32_t)user_statxbuf, &stxbuf, sizeof(stxbuf)) < 0)
		return -EINVAL;

	return 0;
}

int sys_clock_gettime64(int clkid, struct timespec64 *utp){
	return sys_clock_gettime(clkid, utp);
}

int sys_faccessat2(int fd, char * path, mode_t mode){
	return sys_faccessat(fd, path, mode);
;}
