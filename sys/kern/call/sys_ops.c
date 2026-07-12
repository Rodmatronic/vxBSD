/*
 * for syscalls that have multiple versions (eg. open, openat)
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
#include <config/config.h>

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
        if (readi(dp, (char*)&de, off, sizeof(de)) != sizeof(de))
            panic("isdirempty: readi");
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

    ilock(dp);
    if ((ip = dirlookup(dp, name, 0)) != 0){
        iunlockput(dp);
        ilock(ip);
        if ((type & S_IFMT) == S_IFREG)
            return ip;
        iunlockput(ip);
        return ERR_PTR(-EEXIST);
    }

    if (!writeable(dp)){
        iunlockput(dp);
        return ERR_PTR(-EACCES);
    }

    ip = ialloc(dp->mount, type);
    if (IS_ERR(ip))
        return ip;  // marked with error

    ilock(ip);
    ip->dev = dev;
    ip->mode = type;
    ip->nlink = 1;
    ip->atime = epoch_mktime();
    ip->mtime = epoch_mktime();
    ip->uid = myproc()->uid;
    ip->gid = myproc()->gid;
    iupdate(ip);

    if ((ip->mode & S_IFMT) == S_IFDIR){	// Create . and .. entries.
        dp->nlink++;	// for ".."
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

    begin_op();

    if (omode & O_CREAT){
        ip = create(path, S_IFREG | (mode & ~S_IFMT & ~myproc()->umask), 0);
        if (IS_ERR(ip)){
            end_op();
            return PTR_ERR(ip);
        }
    } else {
        if ((ip = namei(path)) == 0){
            end_op();
            return -ENOENT;
        }
        ilock(ip);
    }

    if (S_ISDIR(ip->mode) && (omode & O_WRONLY)){
        iunlockput(ip);
        end_op();
        return -EISDIR;
    }

    if (S_ISCHR(ip->mode)){
        if (MAJOR(ip->dev) == TTY_MAJOR){	// tty
            if (p->leader && p->tty < 0){
                p->tty = MINOR(ip->dev);

                // oh boy. If an opened tty is 0, we need to find
                // what tty this program actually wants. To do so,
                // we walk through all open fds untill we find a
                // valid tty.
                if (p->tty == 0){
                    int target_tty = -1;
                    for (int i = 0; i < NOFILE; i++) {
                        struct file *f = p->ofile[i];
                        if (f && f->type == FD_INODE && f->ip && S_ISCHR(f->ip->mode) && MAJOR(f->ip->dev) == TTY_MAJOR && MINOR(f->ip->dev) != 0){
                            target_tty = MINOR(f->ip->dev);
                            break;
                        }
                    }
                    if (target_tty > 0)
                        p->tty = target_tty;
                    else
                        p->tty = config.active_tty; // last resort fallback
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
        end_op();
        return -EBADF;
    }

    ip->mtime = epoch_mktime();
    iunlock(ip);
    if (omode & O_APPEND) {
        f->off = ip->size;
    } else {
        f->off = 0;
    }

    end_op();
    f->type = FD_INODE;
    f->ip = ip;
    f->readable = !(omode & O_WRONLY);
    f->writable = (omode & O_WRONLY) || (omode & O_RDWR);
    f->flags = omode;
    strncpy(f->path, path, DIRSIZ);
    return fd;
}

// remove a file
int do_unlink(char * path){
    struct inode *ip, *dp;
    struct dirent de;
    char name[DIRSIZ];
    uint32_t off;

    begin_op();
    if ((dp = nameiparent(path, name)) == 0){
        end_op();
        return -ENOENT;
    }

    ilock(dp);
    if (!permission(dp, MAY_WRITE | MAY_EXEC)){
        iunlockput(dp);
        end_op();
        return -EACCES;
    }

    // unlink cannot remove directories, even .. or .
    if (namecmp(name, ".") == 0 || namecmp(name, "..") == 0){
        iunlockput(dp);
        end_op();
        return -EISDIR;
    }

    if ((ip = dirlookup(dp, name, &off)) == 0){
        iunlockput(dp);
        end_op();
        return -ENOENT;
    }

    ilock(ip);
    if (ip->nlink < 1)
        panic("unlink: nlink < 1");

    if ((ip->mode & S_IFMT) == S_IFDIR){
        if (!isdirempty(ip)){
            iunlockput(ip);
            iunlockput(dp);
            end_op();
            return -ENOTEMPTY;
        }
    }

    memset(&de, 0, sizeof(de));
    if (writei(dp, (char*)&de, off, sizeof(de)) != sizeof(de))
        panic("unlink: writei");

    ip->nlink--;
    iupdate(ip);
    iupdate(dp);
    iunlockput(ip);
    iunlockput(dp);
    end_op();

    return 0;
}

int do_access(char * path, mode_t mode){
    struct inode *ip;
    int perm;
    int uid = myproc()->uid;
    int gid = myproc()->gid;

    begin_op();

    mode &= 0007;
    ip = namei(path);
    if (!ip) {
        end_op();
        return -EBADF;
    }

    ilock(ip);

    perm = ip->mode & 0777;
    if (uid == ip->uid)
        perm >>= 6;
    else if (gid == ip->gid)
        perm >>= 3;

    if ((perm & mode) == mode) {
        iunlockput(ip);
        end_op();
        return 0;
    }

    iunlockput(ip);
    end_op();
    return -EACCES;
}

int do_chmod(char * path, mode_t mode){
    struct inode *ip;

    begin_op();
    if ((ip = namei(path)) == 0) {
        end_op();
        return -ENOENT;
    }

    ilock(ip);
    if (myproc()->uid != 0 && myproc()->uid != ip->uid) {
        iunlockput(ip);
        end_op();
        return -EACCES;
    }
    ip->mode = (ip->mode & ~07777) | (mode & 07777);
    iupdate(ip);
    iunlockput(ip);
    end_op();

    return 0;
}

int do_chown(char * path, uid_t owner, gid_t group){
    struct inode *ip;

    begin_op();
    if ((ip = namei(path)) == 0) {
        end_op();
        return -ENOENT;
    }

    ilock(ip);
    if (myproc()->uid != 0 && myproc()->uid != ip->uid) {
        iunlockput(ip);
        end_op();
        return -EACCES;
    }

    ip->uid = owner;
    ip->gid = group;

    iupdate(ip);
    iunlockput(ip);
    end_op();

    return 0;
}
