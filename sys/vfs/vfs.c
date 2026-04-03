#include <types.h>
#include <defs.h>
#include <param.h>
#include <stat.h>
#include <mmu.h>
#include <proc.h>
#include <spinlock.h>
#include <sleeplock.h>
#include <fs.h>
#include <buf.h>
#include <file.h>
#include <errno.h>
#include <dirent.h>
#include <major.h>
#include <vfs.h>

int rootdev = 0;
int bootdev = 0;
struct icache icache;

struct mount mounts[NMOUNT];

char* device_strings[] = {
	"wd",
	"tty",
	"mem",
	"rwd",
	"sd",
	"ttyp",
	"cd",
	"klog",
	"none",
	"rfd",
	"rwt",
	"none",
	"vga",
	"rsd",
	"rst",
	"rcd",
	"lpt",
	"ch",
	"none",
	"tw",
	"none",
	"none",
	"std",
	"bpf",
	"dcf",
	"lpa",
	"speaker",
	"mse",
	"tty",
};

char * DEVTONAME(int dev){
	char * string = kalloc();
	char num[12];

	itoa(num, 10, MINOR(dev));
	strncpy(string, device_strings[MAJOR(dev)], sizeof(string));
	strncpy(string+strlen(string), num, sizeof(num));
	return string;
}

int xv6fs_read_super(int dev, struct superblock *sb);

struct file_system_type filesystems[] = {
        {xv6fs_read_super, "xv6fs"},
        {0, 0}
};

struct device_block_table device_block_table[NDEV] = {
	[WD_MAJOR]	= {ide_block_read, ide_block_write},
//	[RAW_FD_MAJOR]	= {floppy_block_read, floppy_block_write},
};

struct superblock * get_superblock(int dev){
	for (int i = 0; i < NMOUNT; i++){
		if(mounts[i].dev == dev)
			return &mounts[i].sb;
	}
	panic("getsb: unknown filesystem device");
}

int xv6fs_read_super(int dev, struct superblock *sb){
	struct buf *bp;

	bp = buffer_read(dev, 1);
	memmove(sb, bp->data, sizeof(*sb));
	buffer_release(bp);

	if (sb->size == 0 || sb->nblocks == 0)
		return 1;

	debug("size       : %d\n", sb->size);
	debug("nblocks    : %d\n", sb->nblocks);
	debug("ninodes    : %d\n", sb->ninodes);
	debug("nlog       : %d\n", sb->nlog);
	debug("logstart   : %d\n", sb->logstart);
	debug("inodestart : %d\n", sb->inodestart);
	debug("bmap start : %d\n", sb->bmapstart);
	return 0;
}

int mount(int dev, char * src, char * dest, char * type, char * flags, struct superblock *sb){
	for (int i = 0; i < NMOUNT; i++){
		if (mounts[i].dev == 0){
			mounts[i].dev = dev;
			strncpy(mounts[i].src, src, sizeof(mounts[i].src));
			strncpy(mounts[i].dest, dest, sizeof(mounts[i].dest));
			strncpy(mounts[i].type, type, sizeof(mounts[i].type));
			strncpy(mounts[i].flags, flags, sizeof(mounts[i].flags));
			mounts[i].sb = *sb;
			printf("mounted %s on %s type %s (%s)\n", &mounts[0].src, &mounts[0].dest, &mounts[0].type, &mounts[0].flags);
			return i;
		}
	}
	return -1;
}

/*
 * Try and find a usable filesystem on rootdev
 */
int vfs_mount_root(void){
	int i = 0;

	initlock(&icache.lock, "icache");
	for (i = 0; i < NINODE; i++)
		initsleeplock(&icache.inode[i].lock, "inode");
	if ((MAJOR(rootdev) == RAW_FD_MAJOR)){
		printf("insert boot floppy and press RETURN\n");
		while (kgetchar() != '\n');
	}
	for (int f = 0; filesystems[f].name != 0; f++){
		if (filesystems[f].read_super(rootdev, &mounts[0].sb) == 0){
			mount(rootdev, DEVTONAME(rootdev), "/", filesystems[f].name, "rw", &mounts[0].sb);	// 0 is always root
			return 1;
		}
	}
	return 0;
}
