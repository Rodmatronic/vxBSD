// File system implementation. Five layers:
//	 + Blocks: allocator for raw disk blocks.
//	 + Log: crash recovery for multi-step updates.
//	 + Files: inode allocator, reading, writing, metadata.
//	 + Directories: inode with special contents (list of other inodes!)
//	 + Names: paths like /usr/rtm/xv6/fs.c for convenient naming.
//
// This file contains the low-level file system manipulation
// routines.	The (higher-level) system call implementations
// are in sysfile.c.

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/stat.h>
#include <kernel/proc.h>
#include <kernel/sleeplock.h>
#include <kernel/fs.h>
#include <kernel/buffer.h>
#include <kernel/file.h>
#include <kernel/errno.h>
#include <kernel/dirent.h>
#include <kernel/major.h>
#include <kernel/err.h>
#include <config/config.h>

#define min(a, b) ((a) < (b) ? (a) : (b))

// Read the super block.
void readsb(int dev, struct superblock *sb){
	struct buf *bp;

	bp = buffer_read(dev, 1);
	memmove(sb, bp->data, sizeof(*sb));
	buffer_release(bp);
}

// Zero a block.
static void bzero(int dev, int bno){
	struct buf *bp;

	bp = buffer_read(dev, bno);
	memset(bp->data, 0, XV6_BSIZE);
	log_write(bp);
	buffer_release(bp);
}

// Blocks.

// Allocate a zeroed disk block.
static uint32_t balloc(uint32_t dev){
	int b, bi, m;
	struct buf *bp;
	struct superblock * sb = get_superblock(dev);

	bp = 0;
	for (b = 0; b < sb->size; b += BPB){
		bp = buffer_read(dev, BBLOCK(b, sb));
		for (bi = 0; bi < BPB && b + bi < sb->size; bi++){
			m = 1 << (bi % 8);
			if ((bp->data[bi/8] & m) == 0){	// Is block free?
				bp->data[bi/8] |= m;	// Mark block in use.
				log_write(bp);
				buffer_release(bp);
				bzero(dev, b + bi);
				return b + bi;
			}
		}
		buffer_release(bp);
	}
	panic("balloc: out of blocks");
}

// Free a disk block.
void bfree(int dev, uint32_t b){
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

// Inodes.
//
// An inode describes a single unnamed file.
// The inode disk structure holds metadata: the file's type,
// its size, the number of links referring to it, and the
// list of blocks holding the file's content.
//
// The inodes are laid out sequentially on disk at
// sb->startinode. Each inode has a number, indicating its
// position on the disk.
//
// The kernel keeps a cache of in-use inodes in memory
// to provide a place for synchronizing access
// to inodes used by multiple processes. The cached
// inodes include book-keeping information that is
// not stored on disk: ip->ref and ip->valid.
//
// An inode and its in-memory representation go through a
// sequence of states before they can be used by the
// rest of the file system code.
//
// * Allocation: an inode is allocated if its type (on disk)
//	 is non-zero. ialloc() allocates, and iput() frees if
//	 the reference and link counts have fallen to zero.
//
// * Referencing in cache: an entry in the inode cache
//	 is free if ip->ref is zero. Otherwise ip->ref tracks
//	 the number of in-memory pointers to the entry (open
//	 files and current directories). iget() finds or
//	 creates a cache entry and increments its ref; iput()
//	 decrements ref.
//
// * Valid: the information (type, size, &c) in an inode
//	 cache entry is only correct when ip->valid is 1.
//	 ilock() reads the inode from
//	 the disk and sets ip->valid, while iput() clears
//	 ip->valid if ip->ref has fallen to zero.
//
// * Locked: file system code may only examine and modify
//	 the information in an inode and its content if it
//	 has first locked the inode.
//
// Thus a typical sequence is:
//	 ip = iget(dev, inum)
//	 ilock(ip)
//	 ... examine and modify ip->xxx ...
//	 iunlock(ip)
//	 iput(ip)
//
// ilock() is separate from iget() so that system calls can
// get a long-term reference to an inode (as for an open file)
// and only lock it for short periods (e.g., in read()).
// The separation also helps avoid deadlock and races during
// pathname lookup. iget() increments ip->ref so that the inode
// stays cached and pointers to it remain valid.
//
// Many internal file system functions expect the caller to
// have locked the inodes involved; this lets callers create
// multi-step atomic operations.
//
// The icache.lock spin-lock protects the allocation of icache
// entries. Since ip->ref indicates whether an entry is free,
// and ip->mount and ip->inum indicate which i-node an entry
// holds, one must hold icache.lock while using any of those fields.
//
// An ip->lock sleep-lock protects all ip-> fields other than ref,
// dev, and inum.	One must hold ip->lock in order to
// read or write that inode's ip->valid, ip->size, ip->type, &c.

// Allocate an inode on device dev.
// Mark it as allocated by	giving it type type.
// Returns an unlocked but allocated and referenced inode.
struct inode* ialloc(uint32_t dev, short type){
	struct superblock *sb = get_superblock(dev);
	return sb->ops->ialloc(dev, type);
}

// Lock the given inode.
// Reads the inode from disk if necessary.
void ilock(struct inode *ip){
	struct superblock *sb = get_superblock(ip->mount);
	sb->ops->ilock(ip);
}

// Copy a modified in-memory inode to disk.
// Must be called after every change to an ip->xxx field
// that lives on disk, since i-node cache is write-through.
// Caller must hold ip->lock.
void iupdate(struct inode *ip){
	struct superblock *sb = get_superblock(ip->mount);
	sb->ops->iupdate(ip);
}

// Read data from inode.
// Caller must hold ip->lock.
int readi(struct inode *ip, char *src, uint32_t off, uint32_t n){
	struct superblock *sb = get_superblock(ip->mount);
	return sb->ops->readi(ip, src, off, n);
}

// Write data to inode.
// Caller must hold ip->lock.
int writei(struct inode *ip, char *src, uint32_t off, uint32_t n){
	struct superblock *sb = get_superblock(ip->mount);
	return sb->ops->writei(ip, src, off, n);
}

// Look for a directory entry in a directory.
// If found, set *poff to byte offset of entry.
struct inode* dirlookup(struct inode *dp, char *name, uint32_t *poff){
	struct superblock *sb = get_superblock(dp->mount);
	return sb->ops->dirlookup(dp, name, poff);
}

// Truncate inode (discard contents).
// Only called when the inode has no links
// to it (no directory entries referring to it)
// and has no in-memory reference to it (is
// not an open file or current directory).
void itrunc(struct inode *ip){
	struct superblock *sb = get_superblock(ip->mount);
	sb->ops->itrunc(ip);
}

// Find the inode with number inum on device dev
// and return the in-memory copy. Does not lock
// the inode and does not read it from disk.
struct inode* iget(uint32_t dev, uint32_t inum){
	struct inode *ip, *empty;

	acquire(&icache.lock);

	// Is the inode already cached?
	empty = 0;
	for (ip = &icache.inode[0]; ip < &icache.inode[NINODE]; ip++){
		if (ip->ref > 0 && ip->mount == dev && ip->inum == inum){
			ip->ref++;
			release(&icache.lock);
			return ip;
		}
		if (empty == 0 && ip->ref == 0)		// Remember empty slot.
			empty = ip;
	}

	// Recycle an inode cache entry.
	if (empty == 0)
		panic("iget: no inodes");

	ip = empty;
	ip->mount = dev;
	ip->inum = inum;
	ip->ref = 1;
	ip->valid = 0;
	release(&icache.lock);

	return ip;
}

// Increment reference count for ip.
// Returns ip to enable ip = idup(ip1) idiom.
struct inode* idup(struct inode *ip){
	acquire(&icache.lock);
	ip->ref++;
	release(&icache.lock);
	return ip;
}

// Unlock the given inode.
void iunlock(struct inode *ip){
	if (ip == 0 || !holdingsleep(&ip->lock) || ip->ref < 1)
		panic("iunlock");

	releasesleep(&ip->lock);
}

// Drop a reference to an in-memory inode.
// If that was the last reference, the inode cache entry can
// be recycled.
// If that was the last reference and the inode has no links
// to it, free the inode (and its content) on disk.
// All calls to iput() must be inside a transaction in
// case it has to free the inode.
void iput(struct inode *ip){
	acquiresleep(&ip->lock);
	if (ip->valid && ip->nlink == 0){
		acquire(&icache.lock);
		int r = ip->ref;
		release(&icache.lock);
		if (r == 1){
			// inode has no links and no other references: truncate and free.
			itrunc(ip);
			ip->mode = 0;
			iupdate(ip);
			ip->valid = 0;
		}
	}
	releasesleep(&ip->lock);

	acquire(&icache.lock);
	ip->ref--;
	release(&icache.lock);
}

// Common idiom: unlock, then put.
void iunlockput(struct inode *ip){
	iunlock(ip);
	iput(ip);
}

// Inode content
//
// The content (data) associated with each inode is stored
// in blocks on the disk. The first NDIRECT block numbers
// are listed in ip->addrs[].	The next NINDIRECT blocks are
// listed in block ip->addrs[NDIRECT].

// Return the disk block address of the nth block in inode ip.
// If there is no such block, bmap allocates one.
uint32_t bmap(struct inode *ip, uint32_t bn){
	uint32_t addr, *a;
	struct buf *bp;

	if (bn < NDIRECT){
		if ((addr = ip->addrs[bn]) == 0)
			ip->addrs[bn] = addr = balloc(ip->mount);
		return addr;
	}
	bn -= NDIRECT;

	if (bn < NINDIRECT){
		// Load indirect block, allocating if necessary.
		if ((addr = ip->addrs[NDIRECT]) == 0)
			ip->addrs[NDIRECT] = addr = balloc(ip->mount);
		bp = buffer_read(ip->mount, addr);
		a = (uint32_t*)bp->data;
		if ((addr = a[bn]) == 0){
			a[bn] = addr = balloc(ip->mount);
			log_write(bp);
		}
		buffer_release(bp);
		return addr;
	}

	panic("bmap: out of range");
}

// Copy stat information from inode.
// Caller must hold ip->lock.
void stati(struct inode *ip, struct stat *st){
	st->st_dev = ip->mount;
	st->st_ino = ip->inum;
	st->st_mode = ip->mode;
	st->st_mtime = ip->mtime;
	st->st_atime = ip->atime;
	st->st_nlink = ip->nlink;
	st->st_size = ip->size;
	st->st_uid = ip->uid;
	st->st_gid = ip->gid;
}

// Directories

int namecmp(const char *s, const char *t){
	return strncmp(s, t, DIRSIZ);
}

// Write a new directory entry (name, inum) into the directory dp.
int dirlink(struct inode *dp, char *name, uint32_t inum){
	int off;
	static struct dirent de;
	struct inode *ip;
	struct superblock *sb = get_superblock(dp->mount);

	// Check that name is not present.
	if ((ip = sb->ops->dirlookup(dp, name, 0)) != 0){
		iput(ip);
		return -1;
	}

	// Look for an empty dirent.
	for (off = 0; off < dp->size; off += sizeof(de)){
		if (readi(dp, (char*)&de, off, sizeof(de)) != sizeof(de))
			panic("dirlink read");
		if (de.d_ino == 0)
			break;
	}

	strncpy(de.d_name, name, DIRSIZ);
	de.d_ino = inum;
	if (writei(dp, (char*)&de, off, sizeof(de)) != sizeof(de))
		panic("dirlink");

	return 0;
}

// Paths

// Copy the next path element from path into name.
// Return a pointer to the element following the copied one.
// The returned path has no leading slashes,
// so the caller can check *path=='\0' to see if the name is the last one.
// If no name to remove, return 0.
//
// Examples:
//	 skipelem("a/bb/c", name) = "bb/c", setting name = "a"
//	 skipelem("///a//bb", name) = "bb", setting name = "a"
//	 skipelem("a", name) = "", setting name = "a"
//	 skipelem("", name) = skipelem("////", name) = 0
//
static char* skipelem(char *path, char *name){
	char *s;
	int len;

	while (*path == '/')
		path++;
	if (*path == 0)
		return 0;
	s = path;
	while (*path != '/' && *path != 0)
		path++;
	len = path - s;
	if (len >= DIRSIZ)
		memmove(name, s, DIRSIZ);
	else {
		memmove(name, s, len);
		name[len] = 0;
	}
	while (*path == '/')
		path++;
	return path;
}

// Look up and return the inode for a path name.
// If parent != 0, return the inode for the parent and copy the final
// path element into name, which must have room for DIRSIZ bytes.
// Must be called inside a transaction since it calls iput().
static struct inode* namex(struct inode * start, char *path, int nameiparent, char *name){
	struct inode *ip, *next;

	if (*path == '/')
		ip = iget(config.rootdev, ROOTINO);
	else if (start != 0)
		ip = idup(start);
	else
		ip = idup(myproc()->cwd);

	debug("%s\n", path);
	while ((path = skipelem(path, name)) != 0){
		ilock(ip);
		if ((ip->mode & S_IFMT) != S_IFDIR){
			iunlockput(ip);
			return 0;
		}
		if (nameiparent && *path == '\0'){
			// Stop one level early.
			iunlock(ip);
			return ip;
		}
		if ((next = dirlookup(ip, name, 0)) == 0){
			iunlockput(ip);
			return 0;
		}
		iunlockput(ip);
		ip = next;
	}
	if (nameiparent){
		iput(ip);
		return 0;
	}
	return ip;
}

struct inode* namei(char *path){
	char name[DIRSIZ];
	return namex(0, path, 0, name);
}

struct inode* nameiparent(char *path, char *name){
	return namex(0, path, 1, name);
}

struct inode* namei_at(struct inode *base, char *path) {
	char name[DIRSIZ];
	return namex(base, path, 0, name);
}

struct inode* nameiparent_at(struct inode * base, char *path, char *name){
	return namex(base, path, 1, name);
}
