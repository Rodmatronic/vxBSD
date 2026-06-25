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
	unsigned int size;         // Size of file system image (blocks)
	unsigned int nblocks;      // Number of data blocks
	unsigned int ninodes;      // Number of inodes.
	unsigned int nlog;         // Number of log blocks
	unsigned int logstart;     // Block number of first log block
	unsigned int inodestart;   // Block number of first inode block
	unsigned int bmapstart;    // Block number of first free map block
	struct filesystem_ops *ops; // FOPS for this filesystem
	void *fs_info;             // Per-filesystem data (only used in USTAR for now)
};

#define NDIRECT 11
#define NINDIRECT (XV6_BSIZE / sizeof(unsigned int))
#define MAXFILE (NDIRECT + NINDIRECT)

// On-disk inode structure
struct dinode {
	unsigned int mode;	// File type
	unsigned int atime;	// last access time
	unsigned int mtime;	// last modification time
	unsigned int dev;	// Device's MAJOR/MINOR
	short nlink;	// Number of links to inode in file system
	unsigned int size;	// Size of file (bytes)
	unsigned int addrs[NDIRECT+1];	// Data block addresses
	unsigned int uid;
	unsigned int gid;
};

// Inodes per block.
#define IPB           (XV6_BSIZE / sizeof(struct dinode))
// Block containing inode i
#define IBLOCK(i, sb)     ((i) / IPB + sb->inodestart)

// Bitmap bits per block
#define BPB           (XV6_BSIZE*8)

// Block of free map containing bit for block b
#define BBLOCK(b, sb) (b/BPB + sb->bmapstart)

#endif
