#ifndef _FILE_H
#define _FILE_H

#include <kernel/sleeplock.h>
#include <kernel/spinlock.h>
#include <kernel/fs.h>
#include <kernel/dirent.h>
#include <net/socket.h>

struct file {
	enum { FD_NONE, FD_PIPE, FD_INODE, FD_SOCKET } type;
	int ref; // reference count
	char readable;
	char writable;
	struct pipe *pipe;
	struct inode *ip;
	struct socket *sock;
	unsigned int off;
	unsigned int flags;	// file flags
	char path[64];	// HACK: should be DIRSIZ.
};

/* fs ops? fops?
 *               /^._
 * ,___,--~~~~--' /'~
 * `~--~\ )___,)/'
 *    (/\\_  (/\\_    */
struct filesystem_ops {
	uint32_t (*bmap)(struct inode *ip, uint32_t bn);
	void (*bzero)(int dev, int bno);
	uint32_t (*balloc)(uint32_t dev);
	void (*bfree)(int dev, uint32_t b);
	int (*ilock)(struct inode *ip);
	void (*iupdate)(struct inode *ip);
	void (*itrunc)(struct inode *ip);
	int (*readi)(struct inode *ip, char *dst, uint32_t off, uint32_t n);
	int (*writei)(struct inode *ip, char *src, uint32_t off, uint32_t n);
	struct inode *(*dirlookup)(struct inode *dp, char *name, uint32_t *poff);
	struct inode *(*ialloc)(uint32_t dev, short type);
	int (*dirlink)(struct inode *dp, char *name, uint32_t inum);
	int (*getdents)(struct inode *ip, uint32_t  *off, struct dirent *de);
};

/*
 * TODO: Replace MAJOR/MINOR with one feild, should probably re-use 'dev'.
 */

// in-memory copy of an inode
struct inode {
	unsigned int dev;	// Major/Minor of the medium we reside on
	unsigned int inum;	// Inode number
	int ref;		// Reference count
	struct sleeplock lock;	// protects everything below here
	struct socket * socket;	// socket (if we are socket)
	struct file * file;	// used for sockets
	int valid;		// inode has been read from disk?
	unsigned int flags;	// file flags (only for tty)
	unsigned int mode;	// Inode's UNIX mode
	unsigned int atime;	// last access time
	unsigned int mtime;	// last modification time
	unsigned int rdev;	// Device's Major/Minor (if we are a device)
	short nlink;		// Number of links to inode
	unsigned int size;	// Size of the inode in bytes
	unsigned int addrs[32]; // Larger than needed, just in case.
	unsigned int uid;	// UID permissions
	unsigned int gid;	// GID permissions
	struct inode * mount; // real root inode
};

struct icache {
	struct spinlock lock;
	struct inode inode[NINODE];
};

extern struct icache icache;

/*
 * Both tables here map a major/minor device number
 * to a function, but device_inode_table is for file
 * reading, while device_block_table is for direct
 * VFS access.
 */
struct device_inode_table {
	int (*read)(int minor, struct inode*, char*, int, uint32_t, int block_size);
	int (*write)(int minor, struct inode*, char*, int, uint32_t, int block_size);
};

struct device_block_table {
	int (*read)(int minor, struct buf *b);
	int (*write)(int minor, struct buf *b);
};

extern struct device_inode_table device_inode_table[];
extern struct device_block_table device_block_table[];

#endif
