/*
 * all FOPS for the minix vII filesystem.
 *
 * TODO: relatively stable, though has
 * some very strange issues that need be
 * resolved. namely files being replaced
 * when unlinked and sockets are involved.
 */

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
#include <kernel/minix_fs.h>

static struct minix_sb_info *MINIX_SB(struct superblock *sb){
	return (struct minix_sb_info *)sb->fs_info;
}

void minix_bzero(int dev, int bno){
	struct buf *bp;

	bp = buffer_read(dev, bno, MINIX_BSIZE);
	memset(bp->data, 0, MINIX_BSIZE);
	buffer_write(bp);
	buffer_release(bp);
}

uint32_t minix_balloc(uint32_t dev){
	debug("minix: allocate block on dev %d,%d\n", MAJOR(dev), MINOR(dev));
	int b, m;//bi, m;
	struct buf *bp;
	struct superblock *sb;
	struct minix_sb_info *info;

	sb = get_superblock(dev);
	if (IS_ERR(sb))
		return PTR_ERR(sb);
	info = MINIX_SB(sb);
	for (b = 1; b < (info->s_nzones - info->s_firstdatazone + 1); b++){
		bp = buffer_read(dev, MINIX_BBLOCK(b, sb), MINIX_BSIZE);
		m = 1 << (b % 8);
		if ((bp->data[(b%MINIX_BPB) / 8] & m) == 0){	// Is block free?
			bp->data[(b%MINIX_BPB) / 8] |= m;	// Mark block in use.
			buffer_write(bp);
			buffer_release(bp);
			sb->ops->bzero(dev, b + info->s_firstdatazone - 1);
			return b + info->s_firstdatazone - 1;
		}
		buffer_release(bp);
	}
	// no more space, should eventually return -ENOSPC in the future
	panic("balloc: out of blocks");
}

void minix_bfree(int dev, uint32_t b){
	debug("minix: bfree block %d\n", b);
	struct buf *bp;
	struct superblock *sb;
	int bi, m;

	sb = get_superblock(dev);
	if (IS_ERR(sb))
		return;
	bp = buffer_read(dev, MINIX_BBLOCK(b, sb), MINIX_BSIZE);
	bi = b % MINIX_BPB;
	m = 1 << (bi % 8);

	// I do not know weither this is just dumb or catastrophically dumb
//	if ((bp->data[bi/8] & m) == 0)
//		panic("freeing free block");
	bp->data[bi/8] &= ~m;
	buffer_write(bp);
	buffer_release(bp);
}

int minix_ilock(struct inode *ip){
	debug("minix: locking inode %d\n", ip->inum);
	struct buf *bp;
	struct minix_dinode *dip;
	struct superblock *sb;

	sb = get_superblock(ip->dev);
	if (IS_ERR(sb))
		return PTR_ERR(sb);

	if (ip == 0 || ip->ref < 1)
		return -ESTALE; // panic("invalid inode reference in xv6fs ilock!");

	acquiresleep(&ip->lock);

	if (ip->valid == 0){
		bp = buffer_read(ip->dev, MINIX_IBLOCK(ip->inum, sb), MINIX_BSIZE);
		dip = (struct minix_dinode*)bp->data + (ip->inum - 1) % MINIX_IPB;
        debug("inum=%u MINIX_IPB=%u block=%u slot=%u\n", ip->inum, MINIX_IPB, MINIX_IBLOCK(ip->inum, sb), (ip->inum - 1) % MINIX_IPB);
		ip->mode = dip->mode;
		ip->mtime = dip->time;
		ip->nlink = dip->nlink;
		ip->size = dip->size;
		ip->uid = dip->uid;
		ip->gid = dip->gid;
        memset(ip->addrs, 0, sizeof(ip->addrs));
        for (int i = 0; i < 9; i++)
            ip->addrs[i] = dip->addrs[i];
		// addrs[0] is the dev
        if (S_ISCHR(ip->mode) || S_ISBLK(ip->mode))
            ip->rdev = dip->addrs[0];
		buffer_release(bp);
		if (ip->mode == 0){ // shits fucked
			releasesleep(&ip->lock);
			return -ESTALE; // panic("ilock on minixfs: no mode");
		}
		ip->valid = 1;
	}
	return 0;
}

void minix_iupdate(struct inode *ip){
	debug("minix: iupdate inode %d\n", ip->inum);
	struct buf *bp;
	struct minix_dinode *dip;
	struct superblock *sb;

	sb = get_superblock(ip->dev);
	if (IS_ERR(sb))
		return;

	bp = buffer_read(ip->dev, MINIX_IBLOCK(ip->inum, sb), MINIX_BSIZE);
	dip = (struct minix_dinode*)bp->data + (ip->inum - 1) % MINIX_IPB;
	dip->mode = ip->mode;
	dip->time = ip->mtime;
	dip->nlink = ip->nlink;
	dip->size = ip->size;
	dip->uid = ip->uid;
	dip->gid = ip->gid;

    // addrs[0] is for device dev
    for (int i = 0; i < 7; i++)
        dip->addrs[i] = (unsigned short)ip->addrs[i];
    if (S_ISCHR(ip->mode) || S_ISBLK(ip->mode)) {
        dip->addrs[0] = (unsigned short)ip->rdev;
        for (int i = 1; i < 8; i++)
            dip->addrs[i] = 0;
    } else {
        for (int i = 0; i < 8; i++)
        dip->addrs[i] = (unsigned short)ip->addrs[i];
    }
	buffer_write(bp);
	buffer_release(bp);
}

void minix_itrunc(struct inode *ip){
	debug("minix: itrunc inode %d\n", ip->inum);
	int i, j;
	struct buf *bp;
	uint32_t *a;

	for (i = 0; i < MINIX_NDIRECT; i++){
		if (ip->addrs[i]){
			bfree(ip->dev, ip->addrs[i]);
			ip->addrs[i] = 0;
		}
	}

	if (ip->addrs[MINIX_NDIRECT]){
		bp = buffer_read(ip->dev, ip->addrs[MINIX_NDIRECT], MINIX_BSIZE);
		a = (uint32_t*)bp->data;
		for (j = 0; j < MINIX_NINDIRECT; j++){
			if (a[j])
				bfree(ip->dev, a[j]);
		}
		buffer_release(bp);
		bfree(ip->dev, ip->addrs[MINIX_NDIRECT]);
		ip->addrs[MINIX_NDIRECT] = 0;
	}

	ip->size = 0;
	iupdate(ip);
}

int minix_readi(struct inode *ip, char *dst, uint32_t off, uint32_t n){
	debug("minix: readi inode %d\n", ip->inum);
	uint32_t tot, m;
	struct buf *bp;

	if (((ip->mode & S_IFMT) == S_IFCHR) || ((ip->mode & S_IFMT) == S_IFBLK)){
		if (MAJOR(ip->rdev) < 0 || MAJOR(ip->rdev) >= NDEV || !device_inode_table[MAJOR(ip->rdev)].read)
			return -ENXIO;
		return device_inode_table[MAJOR(ip->rdev)].read(MINOR(ip->rdev), ip, dst, n, off, MINIX_BSIZE);
	}

	if (off > ip->size || off + n < off)
		return -1;
	if (off + n > ip->size)
		n = ip->size - off;

	for (tot=0; tot<n; tot+=m, off+=m, dst+=m){
		bp = buffer_read(ip->dev, bmap(ip, off/MINIX_BSIZE), MINIX_BSIZE);
		m = min(n - tot, MINIX_BSIZE - off%MINIX_BSIZE);
		memmove(dst, bp->data + off%MINIX_BSIZE, m);
		buffer_release(bp);
	}
	return n;
}

int minix_writei(struct inode *ip, char *src, uint32_t off, uint32_t n){
	debug("minix: writei inode %d\n", ip->inum);
	uint32_t tot, m;
	struct buf *bp;

	if (ip->mode & S_IFCHR){
		if (MAJOR(ip->rdev) < 0 || MAJOR(ip->rdev) >= NDEV || !device_inode_table[MAJOR(ip->rdev)].write)
			return -1;
		return device_inode_table[MAJOR(ip->rdev)].write(MINOR(ip->rdev), ip, src, n, off, MINIX_BSIZE);
	}

	/* TODO: This technically works, but should zero out to avoid stale file contents */
	//  if (off > ip->size || off + n < off)
	//      return -1;

	if (off + n > MINIX_MAXFILE*MINIX_BSIZE) // not correct, double indirect
		return -ENOSPC;

	for (tot=0; tot<n; tot+=m, off+=m, src+=m){
		bp = buffer_read(ip->dev, bmap(ip, off/MINIX_BSIZE), MINIX_BSIZE);
		m = min(n - tot, MINIX_BSIZE - off%MINIX_BSIZE);
		memmove(bp->data + off%MINIX_BSIZE, src, m);
		buffer_write(bp);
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

struct inode* minix_dirlookup(struct inode *dp, char *name, uint32_t *poff){
	debug("minix: dirlookup inode %d\n", dp->inum);
	uint32_t off, inum;
	struct minix_dirent de;

	if ((dp->mode & S_IFMT) != S_IFDIR)
		panic("dirlookup not DIR");

	for (off = 0; off < dp->size; off += sizeof(de)){
		if (minix_readi(dp, (char*)&de, off, sizeof(de)) != sizeof(de)){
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
            debug("lookup %s -> inode %u\n", name, inum);
			return iget(dp->dev, inum);
		}
	}

	return 0;
}

struct inode* minix_ialloc(uint32_t dev, short type){
	debug("minix: ialloc dev %d,%d type %d\n", MAJOR(dev), MINOR(dev), type);
	int inum;
	struct buf *bp;
	struct superblock * sb;
	struct minix_dinode *dip;

	sb = get_superblock(dev);
	if (IS_ERR(sb))
		return NULL;

	for (inum = 1; inum < MINIX_SB(sb)->s_ninodes; inum++){
		bp = buffer_read(dev, MINIX_IBLOCK(inum, sb), MINIX_BSIZE);
		dip = (struct minix_dinode*)bp->data + (inum - 1) % MINIX_IPB;
		if (dip->mode == 0){	// a free inode
			memset(dip, 0, sizeof(*dip));
			dip->mode = type;
			dip->time = epoch_mktime();
			buffer_write(bp);	 // mark it allocated on the disk
			buffer_release(bp);
			return iget(dev, inum);
		}
		buffer_release(bp);
	}
	return ERR_PTR(-ENOSPC);
}

uint32_t minix_bmap(struct inode *ip, uint32_t bn){
	debug("minix: bmap inode %d\n", ip->inum);
    uint32_t addr;
    unsigned short *a;
    struct buf *bp;

    if (bn < MINIX_NDIRECT){
        if ((addr = ip->addrs[bn]) == 0)
            ip->addrs[bn] = addr = minix_balloc(ip->dev);
        return addr;
    }
    bn -= MINIX_NDIRECT;

    if (bn < MINIX_NINDIRECT){
        // Load indirect block, allocating if necessary.
        if ((addr = ip->addrs[MINIX_NDIRECT]) == 0)
            ip->addrs[MINIX_NDIRECT] = addr = minix_balloc(ip->dev);
        bp = buffer_read(ip->dev, addr, MINIX_BSIZE);
        a = (unsigned short*)bp->data;
        if ((addr = a[bn]) == 0){
            a[bn] = addr = minix_balloc(ip->dev);
            buffer_write(bp);
        }
        buffer_release(bp);
        return addr;
    }
	bn -= MINIX_NINDIRECT;

	// Load indirect block, allocating if necessary.
	if ((addr = ip->addrs[MINIX_NDIRECT+1]) == 0)
		ip->addrs[MINIX_NDIRECT+1] = addr = minix_balloc(ip->dev);
	bp = buffer_read(ip->dev, addr, MINIX_BSIZE);
	a = (unsigned short*)bp->data;
	if ((addr = a[bn / MINIX_NINDIRECT]) == 0){
		a[bn/MINIX_NINDIRECT] = addr = minix_balloc(ip->dev);
		buffer_write(bp);
	}
	buffer_release(bp);

	// Load double-indirect block
	bp = buffer_read(ip->dev, addr, MINIX_BSIZE);
	a = (unsigned short*)bp->data;
	if ((addr = a[bn % MINIX_NINDIRECT]) == 0){
		a[bn%MINIX_NINDIRECT] = addr = minix_balloc(ip->dev);
		buffer_write(bp);
	}
	buffer_release(bp);
	return addr;
}

// fill out standard dirent with minix dirent
int minix_getdents(struct inode *ip, uint32_t  *off, struct dirent *de){
	debug("minix: getdents inode %d\n", ip->inum);
	struct minix_dirent entry;

	if (minix_readi(ip, (char*)&entry, *off, sizeof(entry)) != sizeof(entry))
		return -1;
	*off += sizeof(entry);
	if (entry.d_ino == 0)
		return 0;

	de->d_ino = entry.d_ino;
	memmove(de->d_name, entry.d_name, strlen(entry.d_name));
	de->d_name[strlen(entry.d_name)] = '\0';
	de->d_off = *off;
	de->d_reclen = sizeof(struct dirent);
	return 1;
}

int minix_dirlink(struct inode *dp, char *name, uint32_t inum){
	debug("minix: dirlink inode %d\n", dp->inum);
    int off;
    struct minix_dirent de;
    struct inode *ip;
    struct superblock *sb;

    sb = get_superblock(dp->dev);
    if (IS_ERR(sb))
        return PTR_ERR(sb);

    // Check that name is not present.
    if ((ip = sb->ops->dirlookup(dp, name, 0)) != 0){
        iput(ip);
        return -1;
    }

    // Look for an empty dirent.
    for (off = 0; off < dp->size; off += sizeof(de)){
        if (minix_readi(dp, (char*)&de, off, sizeof(de)) != sizeof(de))
            panic("dirlink read");
        if (de.d_ino == 0)
            break;
    }

    strncpy(de.d_name, name, MINIX_DIRSZ);
    de.d_ino = inum;
    if (minix_writei(dp, (char*)&de, off, sizeof(de)) != sizeof(de))
        panic("dirlink");

    return 0;
}

struct filesystem_ops minix_inode_fops = {
    .bmap = minix_bmap,
	.bzero = minix_bzero,
	.balloc = minix_balloc,
	.bfree = minix_bfree,
	.ilock = minix_ilock,
	.iupdate = minix_iupdate,
	.itrunc = minix_itrunc,
	.readi = minix_readi,
	.writei = minix_writei,
	.dirlookup = minix_dirlookup,
	.ialloc = minix_ialloc,
    .dirlink = minix_dirlink,
	.getdents = minix_getdents,
};

int minix_read_super(int dev, struct superblock *sb){
	struct minix_sb_info *info = (struct minix_sb_info *)kalloc();
	struct buf *bp;

	if (!info)
		return -1;

	sb->block_size = MINIX_BSIZE;

	bp = buffer_read(dev, 1, MINIX_BSIZE);
	memmove(info, bp->data, sizeof(*info));
	buffer_release(bp);
	debug("s_ninodes %x\ns_nzones %x\ns_imap_blocks %x\n \
		s_zmap_blocks %x\ns_firstdatazone %x\ns_log_zone_size %x\n \
		s_max_size %x\ns_magic %x\ns_state %x\n",
		info->s_ninodes, info->s_nzones, info->s_imap_blocks,
		info->s_zmap_blocks, info->s_firstdatazone, info->s_log_zone_size,
		info->s_max_size, info->s_magic, info->s_state);

	if (info->s_magic != MINIX_SUPER_MAGIC2){
		//kfree(info);
		return -1;
	}

	sb->fs_size = info->s_max_size;
	sb->ops = &minix_inode_fops;
	sb->fs_info = info;

	return 0;
}
