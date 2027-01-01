/*
 * for syscalls that have multiple versions (eg. open, openat)
 * and common syscall backends
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/sys.h>
#include <kernel/proc.h>
#include <kernel/file.h>
#include <kernel/fs.h>
#include <kernel/fcntl.h>
#include <kernel/stat.h>
#include <kernel/major.h>
#include <kernel/tty.h>
#include <kernel/errno.h>
#include <kernel/dirent.h>
#include <kernel/err.h>
#include <kernel/var.h>
#include <kernel/reboot.h>

extern int errno;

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

char * at_decode_path(int dirfd, char * path, char * new){
    struct file *file;
    int len;

    if (dirfd == AT_FDCWD){ // no dirfd
        strncpy(new, path, DIRSIZ);
        return new;
    }
    file = myproc()->ofile[dirfd];
    debug("at_decode_path: opening %s %s\n", file->path, path);
    if (verify_fd(dirfd) == false)
        return NULL;

    // combine dirfd and path to new
    memset(new, 0, DIRSIZ);
    strncpy(new, file->path, DIRSIZ);
    len = strlen(new);
    if (len > 0 && new[len-1] != '/')
        new[len++] = '/';
    strncat(new, path, DIRSIZ - strlen(new) - 1);
    debug("at_decode_path: decoded %s\n", new);
    return new;
}

// Is the directory dp empty except for "." and ".." ?
int isdirempty(struct inode *dp){
    int off;
    struct dirent de;

    for (off=2*sizeof(de); off<dp->size; off+=sizeof(de)){
        if ((errno = readi(dp, (char*)&de, off, sizeof(de)) != sizeof(de)))
            return errno; // panic("isdirempty: readi");
        if (de.d_ino != 0)
            return 0;
    }
    return 1;
}

int permission(struct inode * inode,int mask){
    int mode = inode->mode;
    struct proc * p = myproc();

    if (p->euid == inode->uid)
        mode >>= 6;
    else if (p->egid == inode->gid)
        mode >>= 3;
    if (((mode & mask & 0007) == mask) || suser())
        return 1;
    return 0;
}

struct inode* create(char *path, mode_t type, unsigned int dev){
    struct inode *ip, *dp;
    char name[DIRSIZ];

    if ((dp = nameiparent(path, name)) == 0)
        return ERR_PTR(-ENOENT);

    if ((errno = ilock(dp)))
        return ERR_PTR(errno);
    if ((ip = dirlookup(dp, name, 0)) != 0){
        iunlockput(dp);
        if ((errno = ilock(ip)))
            return ERR_PTR(errno);
        if ((type & S_IFMT) == S_IFREG)
            return ip;
        iunlockput(ip);
        return ERR_PTR(-EEXIST);
    }

    if (!writeable(dp)){
        iunlockput(dp);
        return ERR_PTR(-EACCES);
    }

    ip = ialloc(dp->dev, type);
    if (IS_ERR(ip))
        return ip;  // marked with error

    if ((errno = ilock(ip)))
        return ERR_PTR(errno);

    ip->rdev = dev;
    ip->mode = type;
    ip->nlink = 1;
    ip->atime = epoch_mktime();
    ip->mtime = epoch_mktime();
    ip->uid = myproc()->uid;
    ip->gid = myproc()->gid;
    iupdate(ip);

    if ((ip->mode & S_IFMT) == S_IFDIR){	// Create . and .. entries.
        ip->nlink++; // for ".."
        dp->nlink++; // parent directory has a new directory
        iupdate(dp);
        // No ip->nlink++ for ".": avoid cyclic ref count.
        if (dirlink(ip, ".", ip->inum) < 0 || dirlink(ip, "..", dp->inum) < 0){
            iunlockput(ip);
            iunlockput(dp);
            return ERR_PTR(-EIO);
        }
    }

    if (dirlink(dp, name, ip->inum) < 0){
        iunlockput(ip);
        iunlockput(dp);
        return ERR_PTR(-EIO);
    }

    iunlockput(dp);
    return ip;
}

// allocate a file and return fd
int do_open(char * path, mode_t omode, mode_t mode){
    struct file *f;
    struct inode *ip;
    struct proc *p = myproc();
    int fd;

    if (omode & O_CREAT){
        if ((IS_ERR(ip = create(path, S_IFREG | (mode & ~S_IFMT & ~myproc()->umask), -1))))
            return PTR_ERR(ip);
        if (IS_ERR(ip))
            return PTR_ERR(ip);
    } else {
        if ((ip = namei(path)) == 0)
            return -ENOENT;
        if ((errno = ilock(ip)))
            return errno;
    }

    if (S_ISDIR(ip->mode) && (omode & O_WRONLY)){
        iunlockput(ip);
        return -EISDIR;
    }

    if (S_ISCHR(ip->mode)){
        if (MAJOR(ip->rdev) == TTY_MAJOR){	// tty
            if (p->leader && p->tty <= 0){
                p->tty = MINOR(ip->rdev);

                // oh boy. If an opened tty is the current tty, we
                // need to find what tty this program actually wants.
                // To do so, we walk through all open fds untill we
                // find a valid tty.
                if (p->tty == CURRENT_TTY){
                    int target_tty = -1;
                    for (int i = 0; i < NOFILE; i++) {
                        struct file *f = p->ofile[i];
                        if (f && f->type == FD_INODE && f->ip && S_ISCHR(f->ip->mode) && MAJOR(f->ip->rdev) == TTY_MAJOR && MINOR(f->ip->rdev) != 0){
                            target_tty = MINOR(f->ip->rdev);
                            break;
                        }
                    }
                    if (target_tty > 0)
                        p->tty = target_tty;
                    else
                        p->tty = vars.active_tty; // last resort fallback
                }
                debug("open console %d\n", p->tty);
                ttys[p->tty].pgrp = myproc()->pgrp;
            }
        }
    }

    if (omode & O_TRUNC)
        itrunc(ip);

    if ((f = file_alloc()) == 0 || (fd = fdalloc(f)) < 0){
        if (f)
            file_close(f);
        iunlockput(ip);
        return -EBADF;
    }

    ip->mtime = epoch_mktime();
    iunlock(ip);
    if (omode & O_APPEND) {
        f->off = ip->size;
    } else {
        f->off = 0;
    }

    f->type = FD_INODE;
    f->ip = ip;
    f->readable = !(omode & O_WRONLY);
    f->writable = (omode & O_WRONLY) || (omode & O_RDWR);
    f->flags = omode;
    strncpy(f->path, path, DIRSIZ);
    return fd;
}

// remove a file
// POSIX.1-2024 does not allow unlink to remove directories, Linux returns the
// non-POSIX -EISDIR, we return correct -EPERM.
int do_unlink(char * path){
    struct inode *ip, *dp;
    struct dirent de;
    char name[DIRSIZ];
    uint32_t off;

    if ((dp = nameiparent(path, name)) == 0)
        return -ENOENT;
    if ((errno = ilock(dp)))
        return errno;
    if (!permission(dp, MAY_WRITE | MAY_EXEC)){
        iunlockput(dp);
        return -EACCES;
    }

    // unlink cannot remove directories, even .. or .
    if (namecmp(name, ".") == 0 || namecmp(name, "..") == 0){
        iunlockput(dp);
        return -EPERM;
    }
    if ((ip = dirlookup(dp, name, &off)) == 0){
        iunlockput(dp);
        return -ENOENT;
    }
    if ((errno = ilock(ip)))
        return errno;
    if (ip->nlink < 1){
        errno = -EBADF;
        printf("I/O error: nlink < 1 (%d) on (%d,%d)\n", ip->nlink, MAJOR(ip->dev), MINOR(ip->dev));
        goto bad;
    }

    if ((ip->mode & S_IFMT) == S_IFDIR || namecmp(name, ".") == 0 || namecmp(name, "..") == 0){
        iunlockput(ip);
        iunlockput(dp);
        return -EPERM;
    }

    memset(&de, 0, sizeof(de));
    if ((errno = writei(dp, (char*)&de, off, sizeof(de))) < 0)
        goto bad;

    ip->nlink--;
    iupdate(ip);
    iupdate(dp);
    iunlockput(ip);
    iunlockput(dp);
    return 0;
bad:
    iunlock(ip);
    iunlock(dp);
    return errno;
}

int do_access(char * path, mode_t mode){
    struct inode *ip;
    int perm;

    mode &= 0007;
    if (!(ip = namei(path)))
        return -EBADF;
    if ((errno = ilock(ip)))
        return errno;

    perm = ip->mode & 0777;
    if (myproc()->uid == ip->uid)
        perm >>= 6;
    else if (myproc()->gid == ip->gid)
        perm >>= 3;

    if ((perm & mode) == mode) {
        iunlockput(ip);
        return 0;
    }

    iunlockput(ip);
    return -EACCES;
}

int do_chmod(char * path, mode_t mode){
    struct inode *ip;

    if ((ip = namei(path)) == 0)
        return -ENOENT;
    if ((errno = ilock(ip)))
        return errno;
    if (myproc()->uid != 0 && myproc()->uid != ip->uid){
        iunlockput(ip);
        return -EACCES;
    }
    ip->mode = (ip->mode & ~07777) | (mode & 07777);
    iupdate(ip);
    iunlockput(ip);
    return 0;
}

int do_chown(char * path, uid_t owner, gid_t group){
    struct inode *ip;

    if ((ip = namei(path)) == 0)
        return -ENOENT;

    if ((errno = ilock(ip)))
        return errno;
    if (myproc()->uid != 0 && myproc()->uid != ip->uid) {
        iunlockput(ip);
        return -EACCES;
    }

    if (owner != -1)
		ip->uid = owner;
    ip->gid = group;

    iupdate(ip);
    iunlockput(ip);
    return 0;
}
