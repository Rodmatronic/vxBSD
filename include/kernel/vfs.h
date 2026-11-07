#ifndef _VFS_H
#define _VFS_H

#include <kernel/fs.h>
#include <kernel/file.h>

// Structure for a mounted filesystem
struct mount {
	int dev;
	char src[128];
	char dest[128];
	char type[32];
	unsigned long flags;
	struct superblock sb;
	struct icache icache;
};

struct file_system_type {
	int (*read_super)(int dev, struct superblock *sb);
	char * name;
};

extern struct mount mounts[NMOUNT];

int is_mounted(int dev);

#endif
