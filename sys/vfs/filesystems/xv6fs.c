// all FOPS for the XV6FS filesystem

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/param.h>
#include <kernel/fs.h>
#include <kernel/stat.h>
#include <kernel/file.h>
#include <kernel/buffer.h>
#include <kernel/errno.h>
#include <kernel/dirent.h>
#include <kernel/err.h>
#include <config/config.h>

// On-disk inode structure
struct xv6fs_dinode {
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

struct xv6fs_sb_info {
	unsigned int size;         // Size of file system image (blocks)
	unsigned int nblocks;      // Number of data blocks
	unsigned int ninodes;      // Number of inodes.
	unsigned int nlog;         // Number of log blocks
	unsigned int logstart;     // Block number of first log block
	unsigned int inodestart;   // Block number of first inode block
	unsigned int bmapstart;    // Block number of first free map block
};

struct xv6fs_sb_info *XV6FS_SB(struct superblock *sb) {
	return (struct xv6fs_sb_info *)sb->fs_info;
}

#define MAXFILE (NDIRECT + NINDIRECT)

// Inodes per block.
#define IPB           (XV6_BSIZE / sizeof(struct xv6fs_dinode))
// Block containing inode i
#define IBLOCK(i, sb)     ((i) / IPB + XV6FS_SB(sb)->inodestart)

// Bitmap bits per block
#define BPB           (XV6_BSIZE*8)

// Block of free map containing bit for block b
#define BBLOCK(b, sb) (b/BPB + XV6FS_SB(sb)->bmapstart)

void xv6fs_bzero(int dev, int bno){
	struct buf *bp;

	bp = buffer_read(dev, bno);
	memset(bp->data, 0, XV6_BSIZE);
	log_write(bp);
	buffer_release(bp);
}

uint32_t xv6fs_balloc(uint32_t dev){
	int b, bi, m;
	struct buf *bp;
	struct superblock *sb = get_superblock(dev);
	struct xv6fs_sb_info *info = XV6FS_SB(sb);

	bp = 0;
	for (b = 0; b < info->size; b += BPB){
		bp = buffer_read(dev, BBLOCK(b, sb));
		for (bi = 0; bi < BPB && b + bi < info->size; bi++){
			m = 1 << (bi % 8);
			if ((bp->data[bi/8] & m) == 0){	// Is block free?
				bp->data[bi/8] |= m;	// Mark block in use.
				log_write(bp);
				buffer_release(bp);
				sb->ops->bzero(dev, b + bi);
				return b + bi;
			}
		}
		buffer_release(bp);
	}
	panic("balloc: out of blocks");
}

void xv6fs_bfree(int dev, uint32_t b){
	struct buf *bp;
	struct superblock *sb = get_superblock(dev);
	int bi, m;

	bp = buffer_read(dev, BBLOCK(b, sb));
	bi = b % BPB;
	m = 1 << (bi % 8);
	if ((bp->data[bi/8] & m) == 0)
		panic("freeing free block");
	bp->data[bi/8] &= ~m;
	log_write(bp);
	buffer_release(bp);
}

void xv6fs_ilock(struct inode *ip){
    struct buf *bp;
    struct xv6fs_dinode *dip;
    struct superblock *sb;

    sb = get_superblock(ip->mount);

    if (ip == 0 || ip->ref < 1)
        panic("invalid inode reference in xv6fs ilock!");

    acquiresleep(&ip->lock);

    if (ip->valid == 0){
        bp = buffer_read(ip->mount, IBLOCK(ip->inum, sb));
        dip = (struct xv6fs_dinode*)bp->data + ip->inum%IPB;
        ip->mode = dip->mode;
        ip->mtime = dip->mtime;
        ip->atime = dip->atime;
        ip->dev = dip->dev;
        ip->nlink = dip->nlink;
        ip->size = dip->size;
        ip->uid = dip->uid;
        ip->gid = dip->gid;
        memmove(ip->addrs, dip->addrs, sizeof(ip->addrs));
        buffer_release(bp);
        ip->valid = 1;
        if (ip->mode == 0)
            panic("ilock on xv6fs: no mode");
    }
}

void xv6fs_iupdate(struct inode *ip){
    struct buf *bp;
    struct xv6fs_dinode *dip;
    struct superblock *sb;

    sb = get_superblock(ip->mount);

    bp = buffer_read(ip->mount, IBLOCK(ip->inum, sb));
    dip = (struct xv6fs_dinode*)bp->data + ip->inum%IPB;
    dip->mode = ip->mode;
    dip->mtime = ip->mtime;
    dip->dev = ip->dev;
    dip->nlink = ip->nlink;
    dip->size = ip->size;
    dip->uid = ip->uid;
    dip->gid = ip->gid;
    memmove(dip->addrs, ip->addrs, sizeof(ip->addrs));
    log_write(bp);
    buffer_release(bp);
}

void xv6fs_itrunc(struct inode *ip){
    int i, j;
    struct buf *bp;
    uint32_t *a;

    for (i = 0; i < NDIRECT; i++){
        if (ip->addrs[i]){
            bfree(ip->mount, ip->addrs[i]);
            ip->addrs[i] = 0;
        }
    }

    if (ip->addrs[NDIRECT]){
        bp = buffer_read(ip->mount, ip->addrs[NDIRECT]);
        a = (uint32_t*)bp->data;
        for (j = 0; j < NINDIRECT; j++){
            if (a[j])
                bfree(ip->mount, a[j]);
        }
        buffer_release(bp);
        bfree(ip->mount, ip->addrs[NDIRECT]);
        ip->addrs[NDIRECT] = 0;
    }

    ip->size = 0;
    iupdate(ip);
}

int xv6fs_readi(struct inode *ip, char *dst, uint32_t off, uint32_t n){
    uint32_t tot, m;
    struct buf *bp;

    if (((ip->mode & S_IFMT) == S_IFCHR) || ((ip->mode & S_IFMT) == S_IFBLK)){
        if (MAJOR(ip->dev) < 0 || MAJOR(ip->dev) >= NDEV || !device_inode_table[MAJOR(ip->dev)].read)
            return -ENXIO;
        return device_inode_table[MAJOR(ip->dev)].read(MINOR(ip->dev), ip, dst, n, off);
    }

    if (off > ip->size || off + n < off)
        return -1;
    if (off + n > ip->size)
        n = ip->size - off;

    for (tot=0; tot<n; tot+=m, off+=m, dst+=m){
        bp = buffer_read(ip->mount, bmap(ip, off/XV6_BSIZE));
        m = min(n - tot, XV6_BSIZE - off%XV6_BSIZE);
        memmove(dst, bp->data + off%XV6_BSIZE, m);
        buffer_release(bp);
    }
    return n;
}

int xv6fs_writei(struct inode *ip, char *src, uint32_t off, uint32_t n){
    uint32_t tot, m;
    struct buf *bp;

    if (ip->mode & S_IFCHR){
        if (MAJOR(ip->dev) < 0 || MAJOR(ip->dev) >= NDEV || !device_inode_table[MAJOR(ip->dev)].write)
            return -1;
        return device_inode_table[MAJOR(ip->dev)].write(MINOR(ip->dev), ip, src, n, off);
    }

    /* TODO: This technically works, but should zero out to avoid stale file contents */
//  if (off > ip->size || off + n < off)
//      return -1;

    if (off + n > MAXFILE*XV6_BSIZE)
        return -EFBIG;

    for (tot=0; tot<n; tot+=m, off+=m, src+=m){
        bp = buffer_read(ip->mount, bmap(ip, off/XV6_BSIZE));
        m = min(n - tot, XV6_BSIZE - off%XV6_BSIZE);
        memmove(bp->data + off%XV6_BSIZE, src, m);
        log_write(bp);
        buffer_release(bp);
    }

    if (n > 0 && off > ip->size){
        ip->size = off;

        if (!S_ISCHR(ip->mode)){
            ip->atime = epoch_mktime();
            ip->mtime = epoch_mktime();
            iupdate(ip);
        }
    }
    return n;
}

struct inode* xv6fs_dirlookup(struct inode *dp, char *name, uint32_t *poff){
    uint32_t off, inum;
    static struct dirent de;

    if ((dp->mode & S_IFMT) != S_IFDIR)
        panic("dirlookup not DIR");

    for (off = 0; off < dp->size; off += sizeof(de)){
        if (readi(dp, (char*)&de, off, sizeof(de)) != sizeof(de)){
            printf("!!WARNING!!: corrupt directory \"%s\"\n", name);
            return 0;
        }
        if (de.d_ino == 0)
            continue;
        if (namecmp(name, de.d_name) == 0){
            // entry matches path element
            if (poff)
                *poff = off;
            inum = de.d_ino;
            return iget(dp->mount, inum);
        }
    }

    return 0;
}

struct inode* xv6fs_ialloc(uint32_t dev, short type){
    int inum;
    struct buf *bp;
    struct superblock * sb = get_superblock(dev);
    struct xv6fs_dinode *dip;

    for (inum = 1; inum < XV6FS_SB(sb)->ninodes; inum++){
        bp = buffer_read(dev, IBLOCK(inum, sb));
        dip = (struct xv6fs_dinode*)bp->data + inum%IPB;
        if (dip->mode == 0){	// a free inode
            memset(dip, 0, sizeof(*dip));
            dip->mode = type;
            dip->atime = epoch_mktime();
            log_write(bp);	 // mark it allocated on the disk
            buffer_release(bp);
            return iget(dev, inum);
        }
        buffer_release(bp);
    }
    return ERR_PTR(-ENOSPC);
}

struct filesystem_ops xv6fs_inode_fops = {
	.bzero = xv6fs_bzero,
	.balloc = xv6fs_balloc,
	.bfree = xv6fs_bfree,
    .ilock = xv6fs_ilock,
    .iupdate = xv6fs_iupdate,
    .itrunc = xv6fs_itrunc,
    .readi = xv6fs_readi,
    .writei = xv6fs_writei,
    .dirlookup = xv6fs_dirlookup,
    .ialloc = xv6fs_ialloc,
};

int xv6fs_read_super(int dev, struct superblock *sb){
    struct xv6fs_sb_info *info = (struct xv6fs_sb_info *)kalloc();
    struct buf *bp;

    if (!info)
        return -1;

    bp = buffer_read(dev, 1);
    memmove(info, bp->data, sizeof(*info));
    buffer_release(bp);

    if (info->size == 0 || info->nblocks == 0){
        //kfree(info);
        return -1;
    }

    sb->ops = &xv6fs_inode_fops;
    sb->fs_info = info;

    debug("size       : %d\n", XV6FS_SB(sb)->size);
    debug("nblocks    : %d\n", XV6FS_SB(sb)->nblocks);
    debug("ninodes    : %d\n", XV6FS_SB(sb)->ninodes);
    debug("nlog       : %d\n", XV6FS_SB(sb)->nlog);
    debug("logstart   : %d\n", XV6FS_SB(sb)->logstart);
    debug("inodestart : %d\n", XV6FS_SB(sb)->inodestart);
    debug("bmap start : %d\n", XV6FS_SB(sb)->bmapstart);
    return 0;
}
