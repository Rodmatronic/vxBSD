/*
 * File descriptors
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/fs.h>
#include <kernel/file.h>
#include <kernel/proc.h>
#include <kernel/stat.h>
#include <kernel/errno.h>
#include <kernel/buffer.h>
#include <kernel/major.h>
#include <kernel/err.h>
#include <driver/devices.h>

struct {
	struct spinlock lock;
	struct file file[NFILE];
} ftable;

void file_init(void){
	initlock(&ftable.lock, "ftable");
}

int bad_write(int minor, struct inode *ip, char *buf, int nm, uint32_t off) { return -1; }
int bad_read(int minor, struct inode *ip, char *buf, int n, uint32_t off) { return -1; }

struct device_inode_table device_inode_table[NDEV] = {
	[HARDDISK_MAJOR] = {ide_read, ide_write},
	[FLOPPY_MAJOR] = {bad_read, bad_write},
	[PCI_MAJOR] = {bad_read, bad_write},
	[MEM_MAJOR] = {mem_read, mem_write},
	[TTY_MAJOR] = {tty_read, tty_write},
	[PTTY_MAJOR] = {bad_read, bad_write},
	[DISPLAY_MAJOR] = {screen_read, screen_write},
	[SERIAL_MAJOR] = {serial_read, serial_write},
	[MOUSE_MAJOR] = {ps2_mouse_read, ps2_mouse_write},
	[NVRAM_MAJOR] = {bad_read, bad_write},
	[RANDOM_MAJOR] = {entropy_read, entropy_write},
	[USB_MAJOR] = {bad_read, bad_write},
};

// Allocate a file structure.
struct file* file_alloc(void){
	struct file *f;

	acquire(&ftable.lock);
	for(f = ftable.file; f < ftable.file + NFILE; f++){
		if (f->ref == 0){
			f->ref = 1;
			release(&ftable.lock);
			return f;
		}
	}
	release(&ftable.lock);
	return 0;
}

// Increment ref count for file f.
struct file* file_dup(struct file *f){
	acquire(&ftable.lock);
	if (f->ref < 1){
		release(&ftable.lock);
		return ERR_PTR(-ENOENT);
	}
	f->ref++;
	release(&ftable.lock);
	return f;
}

// Close file f. (Decrement ref count, close when reaches 0.)
void file_close(struct file *f){
	struct file ff;

	if (f == NULL)
		return;
	acquire(&ftable.lock);
	if (f->ref < 1){	// no file
		release(&ftable.lock);
		return;
	}
	if (--f->ref > 0){
		release(&ftable.lock);
		return;
	}
	ff = *f;
	f->ref = 0;
	f->type = FD_NONE;
	release(&ftable.lock);

	if (ff.type == FD_PIPE)
		pipe_close(ff.pipe, ff.writable);
	if (ff.type == FD_SOCKET)
		sock_release(ff.sock);
	else if (ff.type == FD_INODE){
		begin_op();
		iput(ff.ip);
		end_op();
	}
}

// Get metadata about file f.
int file_stat(struct file *f, struct stat *st){
	if (f == NULL)
		return -EBADF;
	if (f->type == FD_INODE){
		ilock(f->ip);
		stati(f->ip, st);
		iunlock(f->ip);
		return 0;
	}
	return -1;
}

// Read from file f.
int file_read(struct file *f, char *addr, int n){
	int r;

	if (f == NULL)
		return -EBADF;
	if (f->readable == 0)
		return -EACCES;
	if (f->type == FD_PIPE){
		debug("(pipe?)");
		return pipe_read(f->pipe, addr, n, f->flags);
	} else if (f->type == FD_SOCKET){
		debug("(socket?)");
		return socket_read(f, addr, n);
	} else if (f->type == FD_INODE){
		debug("(inode? Reading on %d:%d)", MAJOR(f->ip->dev), MINOR(f->ip->dev));
		if ((f->ip->mode & S_IFMT) == S_IFCHR || (f->ip->mode & S_IFMT) == S_IFBLK){ // don't lock on character/block devices
			f->ip->flags = f->flags;	// HACK
			if ((r = readi(f->ip, addr, f->off, n)) > 0)
				f->off += r;
			return r;
		}
		ilock(f->ip);
		if (S_ISDIR(f->ip->mode)){
			iunlock(f->ip);
			return -EISDIR;
		}
		if (!readable(f->ip)){
			iunlock(f->ip);
			if (!S_ISCHR(f->ip->mode))
				end_op();
			return -EACCES;
		}
		if ((r = readi(f->ip, addr, f->off, n)) > 0)
			f->off += r;
		iunlock(f->ip);
		return r;
	}
	panic("fileread");
}

// Write to file f.
int file_write(struct file *f, char *addr, int n){
	int r = 0;

	if (f == NULL)
		return -EBADF;
	if (f->writable == 0)
		return -EACCES;
	if (f->type == FD_PIPE)
		return pipe_write(f->pipe, addr, n, f->flags);
	if (f->type == FD_SOCKET)
		return socket_write(f, addr, n);
	if (f->type == FD_INODE){
		// write a few blocks at a time to avoid exceeding
		// the maximum log transaction size, including
		// i-node, indirect block, allocation blocks,
		// and 2 blocks of slop for non-aligned writes.
		// this really belongs lower down, since writei()
		// might be writing a device like the console.
		int max = ((MAXOPBLOCKS-1-1-2) / 2) * 512;
		int i = 0;
		while(i < n){
			int n1 = n - i;
			if (n1 > max)
				n1 = max;

			if (!S_ISCHR(f->ip->mode))
				begin_op();
			ilock(f->ip);

			if (!writeable(f->ip)){
				iunlock(f->ip);
				if (!S_ISCHR(f->ip->mode))
					end_op();
				return -EACCES;
			}
			if ((r = writei(f->ip, addr + i, f->off, n1)) > 0){
				f->off += r;
				if (!S_ISCHR(f->ip->mode)){	// character special devices don't need all that
					f->ip->mtime = epoch_mktime();
					iupdate(f->ip);
				}
			}
			iunlock(f->ip);
			if (!S_ISCHR(f->ip->mode))
				end_op();

			if (r < 0)
				break;
			if (r != n1)
				panic("short filewrite");
			i += r;
		}
		return i == n ? n : r;
	}
	panic("filewrite");
}

