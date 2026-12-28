// On-disk file system format.
// Both the kernel and user programs use this header file.

#ifndef _FS_H
#define _FS_H

// TODO: this is not modular and dumb
#define ROOTINO 1  // root i-number

#define MAJOR(a) (int)((unsigned short)(a) >> 8)
#define MINOR(a) (int)((unsigned short)(a) & 0xFF)
#define MKDEV(a,b) ((int)((((a) & 0xff) << 8) | ((b) & 0xff)))

#define MAY_EXEC 1
#define MAY_WRITE 2
#define MAY_READ 4

#define	SEEK_SET	0	/* set file offset to offset */
#define	SEEK_CUR	1	/* set file offset to current plus offset */
#define	SEEK_END	2	/* set file offset to EOF plus offset */

#define MS_RDONLY    1 /* mount read-only */
#define MS_NOSUID    2 /* ignore suid and sgid bits */
#define MS_NODEV     4 /* disallow access to device special files */
#define MS_NOEXEC    8 /* disallow program execution */
#define MS_SYNC     16 /* writes are synced at once */
#define	MS_REMOUNT  32 /* alter flags of a mounted FS */

// The super block describes the disk layout:
struct superblock {
	struct filesystem_ops *ops; // FOPS for this filesystem
	void *fs_info;             // Per-filesystem data
	unsigned int block_size;
	unsigned int fs_size;
};

extern int fs_size; // size of file system in blocks

#endif
