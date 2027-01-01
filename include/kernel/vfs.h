#ifndef _VFS_H
#define _VFS_H

#include <kernel/fs.h>
#include <kernel/file.h>

// The super block describes the disk layout:
struct superblock {
	int dev;
	unsigned long flags;
	struct inode *covered;
	struct inode *mounted;
	struct filesystem_ops *ops; // FOPS for this filesystem
	void *fs_info;             // Per-filesystem data
	unsigned int block_size;
	unsigned int fs_size;
	//struct icache icache;
};

struct file_system_type {
	int (*read_super)(int dev, struct superblock *sb);
	char * name;
};

extern struct superblock superblocks[NMOUNT];

int is_mounted(int dev);

#endif
