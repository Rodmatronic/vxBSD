// On-disk file system format.
// Both the kernel and user programs use this header file.

#ifndef _FS_H
#define _FS_H

#define ROOTINO 1  // root i-number
#define XV6_BSIZE 6144  // block size

#define MAJOR(a) (int)((unsigned short)(a) >> 8)
#define MINOR(a) (int)((unsigned short)(a) & 0xFF)
#define MKDEV(a,b) ((int)((((a) & 0xff) << 8) | ((b) & 0xff)))

#define MAY_EXEC 1
#define MAY_WRITE 2
#define MAY_READ 4

#define	SEEK_SET	0	/* set file offset to offset */
#define	SEEK_CUR	1	/* set file offset to current plus offset */
#define	SEEK_END	2	/* set file offset to EOF plus offset */

// xv6fs Disk layout:
// [ boot block | super block | log | inode blocks | free bit map | data blocks  ]
//
// mkfs computes the super block and builds an initial file system. The
// super block describes the disk layout:
struct superblock {
	struct filesystem_ops *ops; // FOPS for this filesystem
	void *fs_info;             // Per-filesystem data
};

#define NDIRECT 11
#define NINDIRECT (XV6_BSIZE / sizeof(unsigned int))

#endif
