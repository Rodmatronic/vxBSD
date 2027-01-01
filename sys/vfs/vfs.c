/*
 * VFS filesystem layer.
 *
 * TODO: mounts are not finished.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/sleeplock.h>
#include <kernel/fs.h>
#include <kernel/buffer.h>
#include <kernel/file.h>
#include <kernel/errno.h>
#include <kernel/major.h>
#include <kernel/vfs.h>
#include <kernel/var.h>
#include <kernel/minix_fs.h>
#include <kernel/stat.h>

struct icache icache;	// TODO: should reaaaaalllyyyyy be per-fs
struct superblock superblocks[NMOUNT];
extern int errno;

char* device_strings[] = {
	"wd",
	"fd",
	"pci",
	"mem",
	"tty",
	"ptty",
	"rd",
	"disp",
	"psaux",
	"nvram",
	"random",
	"usb",
	NULL
};

int device_majors[] = {
	HARDDISK_MAJOR,
	FLOPPY_MAJOR,
	PCI_MAJOR,
	MEM_MAJOR,
	TTY_MAJOR,
	PTTY_MAJOR,
	RAMDISK_MAJOR,
	DISPLAY_MAJOR,
	MOUSE_MAJOR,
	NVRAM_MAJOR,
	RANDOM_MAJOR,
	USB_MAJOR,
};

// convert device name (hd) to its MAJOR number
int NAMETONUM(char * dev){
	for (int i = 0; i < sizeof(device_majors) / sizeof(device_majors[0]); i++)
		if (strncmp(dev, device_strings[i], strlen(device_strings[i])) == 0)
			return device_majors[i];
	return -1;
}

// convert device string (hd0) to MKDEV
int MKNAME(char * dev){
	char name[64];
	int major = 0, minor = 0, i = 0;
	while (i < strlen(dev) && !isdigit(dev[i]))
		i++;
	minor = (i < strlen(dev)) ? dev[i] - '0' : 0;
	for (i = 0; i < strlen(dev); i++)
		if (!isdigit(dev[i]))
			name[i] = dev[i];
	name[i] = '\0';
	if (name[0] == 0)
		return -ENXIO;
	if ((major = NAMETONUM(name)) < 0)
		return -ENXIO;
	return MKDEV(major, minor);
}

char * DEVTONAME(int dev){
	size_t len = strlen(device_strings[MAJOR(dev)]);
	char * string = kalloc();
	char num[12];

	itoa(num, 10, MINOR(dev));
	strncpy(string, device_strings[MAJOR(dev)], len);
	string[len] = '\0';
	strncat(string, num, strlen(string));
	return string;
}

struct file_system_type filesystems[] = {
		{minix_read_super, "minix"},
        {0, 0}
};

struct device_block_table device_block_table[NDEV] = {
	[HARDDISK_MAJOR]	= {ide_block_read, ide_block_write},
//	[FLOPPY_MAJOR]	= {floppy_block_read, floppy_block_write},
	[RAMDISK_MAJOR]	= {ramdisk_block_read, ramdisk_block_write},
};

struct superblock * get_superblock(int dev){
	for (int i = 0; i < NMOUNT; i++){
		if (superblocks[i].dev == dev)
			return &superblocks[i];
	}
	debug("well well well, we dont work?\n");
	return ERR_PTR(-ENXIO);
}

int is_mounted(int dev){
	for (int i = 0; i < NMOUNT; i++){
		if (superblocks[i].dev == dev)
			return 0;
	}
	return -1;
}

int mount(int dev, char * dir, char * type, unsigned long flags){
	struct inode * dip;
	struct superblock * sb;

	if ((dip = namei(dir)) == 0)
		return -ENOENT;
    if ((errno = ilock(dip)))
        return errno;
    if ((dip->mode & S_IFMT) != S_IFDIR){
		iunlockput(dip);
        return -EPERM;
    }
	sb = get_superblock(dev);
	if (sb == NULL){
		iunlockput(dip);
		return -EBUSY;
	}
	sb->covered = dip;
	dip->mount = sb->mounted;
	for (int i = 0; i < NMOUNT; i++){
		if (superblocks[i].dev == -1){
			superblocks[i].dev = dev;
			superblocks[i].flags = flags;
			// rest is filled by filesystem sb routine
			return i;
		}
	}
	return -1;
}

int umount(int dev){
	for (int i = 0; i < NMOUNT; i++){
		if (superblocks[i].dev == dev){
			superblocks[i].dev = -1;
			debug("unmounted %s\n", DEVTONAME(dev));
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

	if (vars.rootdev == -1){
		printf("unknown root device. Available root devices:\n");
		for (int i = 0; device_strings[i] != NULL; i++)
			printf("%s ", device_strings[i]);
		printf("\n");
		panic("unknown root device!");
	}

	for (i = 0; i < NMOUNT; i++)
		superblocks[i].dev = -1;

	initlock(&icache.lock, "icache");
	for (i = 0; i < NINODE; i++)
		initsleeplock(&icache.inode[i].lock, "inode");

	if ((MAJOR(vars.rootdev) == FLOPPY_MAJOR)){
		printf("insert boot floppy and press RETURN\n");
		while (getchar() != '\n');
	}
	for (int f = 0; filesystems[f].name != 0; f++){
		// cannot rely on calling mount() from here because it uses namei which
		// cannot function without the superblock
		if (filesystems[f].read_super(vars.rootdev, &superblocks[0]) == 0){
			struct superblock * sb = &superblocks[0];
			struct inode * dip;
			sb->mounted = iget(vars.rootdev, ROOTINO);
			dip = sb->mounted;
			sb->covered = dip;
			sb->dev = vars.rootdev;
			sb->flags = 0;
			myproc()->root = dip;
			myproc()->cwd = dip;
			printf("mounted boot device %s%d (%d, %d) type %s\n", device_strings[MAJOR(vars.rootdev)], MINOR(vars.rootdev), MAJOR(vars.rootdev), MINOR(vars.rootdev), filesystems[f].name);
			return 1;
		} else
			umount(vars.rootdev);
	}
	return 0;
}
