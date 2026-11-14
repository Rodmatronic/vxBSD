#ifndef MINIX_FS_H
#define MINIX_FS_H

// https://d3s.mff.cuni.cz/legacy/teaching/principles_of_computers/Zkouska%20Principy%20pocitacu%202018-19%20-%20varianta%2004%20-%20priloha1%20-%20Intro-MinixFS.pdf
// ^ was a great resource!

/* structure of the MINIX INODE:
 *      | 00 | 01 | 02 | 03 | 04 | 05 | 06 | 07 | 08 | 09 | 0A | 0B | 0C | 0D | 0E | 0F |
 * 0x00 |   MODE  |   UID   |        SIZE       |        TIME       | GID|LNKS|  ZONE 0 |
 * 0x10 |  ZONE 1 |  ZONE 2 |  ZONE 3 |  ZONE 4 |  ZONE 5 |  ZONE 6 |  ZONE 7 |  ZONE 8 |
 */

/* structure of the MINIX DIRENT:
 *      | 00 | 01 | 02 > 1F |
 * 0x00 |INODE NUM|   NAME  |
 */

#define MINIX_SUPER_MAGIC2 0x138F /* minix fs, 30 char names */
#define MINIX_BSIZE 1024  // block size
#define MINIX_INODESTART 2
#define MINIX_DIRSZ 30

#define MINIX_NDIRECT 7
#define MINIX_NINDIRECT (MINIX_BSIZE / sizeof(unsigned short))

#define MINIX_MAXFILE (MINIX_NDIRECT + MINIX_NINDIRECT + MINIX_NINDIRECT * MINIX_NINDIRECT)

// Inodes per block.
#define MINIX_IPB           (MINIX_BSIZE / sizeof(struct minix_dinode))
// Block containing inode i
#define MINIX_IBLOCK(i, sb) ((2 + MINIX_SB(sb)->s_imap_blocks + MINIX_SB(sb)->s_zmap_blocks) + ((i - 1)  / MINIX_IPB))

// Bitmap bits per block
#define MINIX_BPB           (MINIX_BSIZE*8)

// Block of free map containing bit for block b
#define MINIX_BBLOCK(b, sb) (2 + MINIX_SB(sb)->s_imap_blocks + b/MINIX_BPB)

// On-disk inode structure
struct minix_dinode {
	unsigned short mode;
	unsigned short uid;
	unsigned long size;
	unsigned long time;
	unsigned char gid;
	unsigned char nlink;
	unsigned short addrs[9];
};

struct minix_sb_info {
	unsigned short s_ninodes;
	unsigned short s_nzones;
	unsigned short s_imap_blocks;
	unsigned short s_zmap_blocks;
	unsigned short s_firstdatazone;
	unsigned short s_log_zone_size;
	unsigned long s_max_size;
	unsigned short s_magic;
	unsigned short s_state;
};

struct minix_dirent {
	short d_ino;
	char d_name[30];
};

static struct minix_sb_info *MINIX_SB(struct superblock *sb){
	return (struct minix_sb_info *)sb->fs_info;
}

#endif
