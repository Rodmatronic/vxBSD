// Simple PIO-based (non-DMA) IDE driver code.

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/param.h>
#include <kernel/x86.h>
#include <kernel/traps.h>
#include <kernel/spinlock.h>
#include <kernel/sleeplock.h>
#include <kernel/fs.h>
#include <kernel/stat.h>
#include <kernel/file.h>
#include <kernel/buffer.h>
#include <kernel/errno.h>

#define SECTOR_SIZE	512
#define IDE_FBUS	0xFF	// floating bus
#define IDE_BSY		0x80
#define IDE_DRDY	0x40
#define IDE_DF		0x20
#define IDE_ERR		0x01

#define IDE_RETRIES 10000

#define IDE_CMD_READ	0x20
#define IDE_CMD_WRITE	0x30
#define IDE_CMD_RDMUL	0xc4
#define IDE_CMD_WRMUL	0xc5

// idequeue points to the buf now being read/written to the disk.
// idequeue->qnext points to the next buf to be processed.
// You must hold idelock while manipulating queue.

static struct spinlock idelock;
static struct buf *idequeue;
static int havedisk0, havedisk1 = 0;
static int ide_start(struct buf*);

// Wait for IDE disk to become ready.
static int idewait(int checkerr){
	int r;
	int disk;

	for (int i = 0; i < IDE_RETRIES; i++){
		if (((r = inb(0x1F7)) & (IDE_BSY|IDE_DRDY|IDE_ERR)) != IDE_DRDY){
			disk=0;
		} else {
			disk=1;
			break;
		}
	}

	if (!disk || (checkerr && (r & (IDE_DF|IDE_ERR))) != 0)
		return -1;
	return 0;
}

int pio_ide_probe(int minor){
	int r;

	if ((r = inb(0x1F7)) == IDE_FBUS)
		return PROBE_FAILED; // cant have PIO if floating

	initlock(&idelock, "ide");

	if (minor == 0){
		// Explicitly select drive 0
		outb(0x1f6, 0xe0 | (0<<4));	// Select drive 0, LBA mode
		if (idewait(0)){	// Wait for drive 0 to be ready
			havedisk0 = 0;	// disk not there
			return PROBE_FAILED;
		} else {
			havedisk0 = 1;
			return PROBE_OK;
		}
	}

	if (minor == 1){
		// Check if disk 1 is present
		outb(0x1f6, 0xe0 | (1<<4));	// Select drive 1
		if (idewait(0) == 0){
			havedisk1 = 1;
			return PROBE_OK;
		}
		// Switch back to disk 0
		outb(0x1f6, 0xe0 | (0<<4));
		return PROBE_FAILED;
	}
	return PROBE_FAILED;
}

void pio_ide_trap(struct trapframe *tf){
        ide_interrupt();
}

void pio_ide_bochs_spurious(struct trapframe *tf){
}

void pio_ide_attach(int minor){
	if (minor == 0)
		register_irq(IRQ_IDE, pio_ide_trap);
	if (minor == 1)
		register_irq(IRQ_IDE2, pio_ide_trap);
//	register_irq(T_IRQ0 + IRQ_IDE+1, pio_ide_bochs_spurious);
}

// Start the request for b. Caller must hold idelock.
static int ide_start(struct buf *b){
	struct superblock *sb;

	sb = get_superblock(b->mount);
	if (IS_ERR(sb))
		return PTR_ERR(sb);
	if(b == 0)
		panic("failed to start ide (b = 0)");
	if (sb->fs_size != 0)
		if(b->blockno >= sb->fs_size)
			return -EINVAL;

	int sector_per_block =	sb->block_size/SECTOR_SIZE;
	int sector = b->blockno * sector_per_block;
	int read_cmd = (sector_per_block == 1) ? IDE_CMD_READ :	IDE_CMD_RDMUL;
	int write_cmd = (sector_per_block == 1) ? IDE_CMD_WRITE : IDE_CMD_WRMUL;
	int drive = MINOR(b->mount);

/* this doesn't seem to be necessary
	if (sector_per_block > 7){
		printf("IDE: incorrect sector-per-block amount (%d) [OPERATION CANCELLED]\n", sector_per_block);
		return -EINVAL;
	}
*/
	outb(0x1f6, 0xe0 | (drive << 4));	// select the drive before waiting
	idewait(0);

	outb(0x3f6, 0);	// generate interrupt
	outb(0x1f2, sector_per_block);	// number of sectors
	outb(0x1f3, sector & 0xff);
	outb(0x1f4, (sector >> 8) & 0xff);
	outb(0x1f5, (sector >> 16) & 0xff);
	outb(0x1f6, 0xe0 | (drive << 4) | ((sector >> 24) & 0x0f));

	if (b->flags & B_DIRTY){
		outb(0x1f7, write_cmd);
		outsl(0x1f0, b->data, sb->block_size/4);
	} else {
		outb(0x1f7, read_cmd);
	}
	return 0;
}

// Interrupt handler.
void ide_interrupt(void){
	struct buf *b;
	struct superblock *sb;

	// First queued buffer is the active request.
	acquire(&idelock);

	if((b = idequeue) == 0){
		release(&idelock);
		return;
	}
	idequeue = b->qnext;

	sb = get_superblock(b->mount);
	if (IS_ERR(sb))
		return;

	// Read data if needed.
	if(!(b->flags & B_DIRTY) && idewait(1) >= 0)
		insl(0x1f0, b->data, sb->block_size/4);

	// Wake process waiting for this buf.
	b->flags |= B_VALID;
	b->flags &= ~B_DIRTY;
	wakeup(b);

	// Start disk on next buf in queue.
	if(idequeue != 0)
		ide_start(idequeue);

	release(&idelock);
}

// Sync buf with disk.
// If B_DIRTY is set, write buf to disk, clear B_DIRTY, set B_VALID.
// Else if B_VALID is not set, read buf from disk, set B_VALID.
int ide_block_write(int minor, struct buf *b){
	struct buf **pp;

	if(!holdingsleep(&b->lock))
		panic("iderw: buf not locked");
	if((b->flags & (B_VALID|B_DIRTY)) == B_VALID)
		panic("iderw: nothing to do");
	if(MINOR(b->mount) != 0 && !havedisk1)
		return 1;

	acquire(&idelock);	//DOC:acquire-lock

	// Append b to idequeue.
	b->qnext = 0;
	for(pp=&idequeue; *pp; pp=&(*pp)->qnext); //DOC:insert-queue
	*pp = b;

	// Start disk if necessary.
	if(idequeue == b){
		int errno = ide_start(b);
		if (errno){
			release(&idelock);
			return errno;
		}
	}

	// Wait for request to finish.
	while((b->flags & (B_VALID|B_DIRTY)) != B_VALID){
		if ((inb(0x1F7) == IDE_FBUS))	// don't lock up if no IDE device exists
			break;
		sleep(b, &idelock);
	}

	release(&idelock);
	return 0;
}

int ide_block_read(int minor, struct buf *b){
	return ide_block_write(minor, b);
}

int ide_read(int minor, struct inode *ip, char *dst, int n, uint32_t off){
	struct buf *bp;
	struct superblock *sb;
	int bytes_read = 0;

	sb = get_superblock(ip->dev);
	if (IS_ERR(sb))
		return PTR_ERR(sb);

	while(n > 0) {
		uint32_t sector = off / sb->block_size;
		uint32_t sector_off = off % sb->block_size;

		bp = buffer_read(ip->mount, sector);
		int count = min(n, sb->block_size - sector_off);
		memmove(dst, bp->data + sector_off, count);
		buffer_release(bp);
		dst += count;
		bytes_read += count;
		n -= count;
		off += count;
	}

	return bytes_read;
}

int ide_write(int minor, struct inode *ip, char *src, int n, uint32_t off){
	struct buf *bp;
	struct superblock *sb;
	int tot = 0;

	sb = get_superblock(ip->dev);
	if (IS_ERR(sb))
		return PTR_ERR(sb);

	if((ip->mode & S_IFMT) == S_IFBLK){
		uint32_t base = MINOR(ip->mount);

		while(n > 0){
			uint32_t sector = base + (off / sb->block_size);
			uint32_t boff = off % sb->block_size;

			bp = buffer_read(ip->mount, sector);

			int count = sb->block_size - boff;
			if(count > n)
				count = n;

			memmove(bp->data + boff, src, count);

			buffer_write(bp);
			buffer_release(bp);

			off += count;
			src += count;
			n -= count;
			tot += count;
		}
		return tot;
	}

	while(n > 0){
		uint32_t lbn = off / sb->block_size;
		uint32_t boff = off % sb->block_size;
		uint32_t sector = bmap(ip, lbn);

		bp = buffer_read(ip->mount, sector);

		int count = sb->block_size - boff;
		if(count > n)
			count = n;

		memmove(bp->data + boff, src, count);

		buffer_write(bp);
		buffer_release(bp);

		off += count;
		src += count;
		n -= count;
		tot += count;
	}

	if(off > ip->size){
		ip->size = off;
		iupdate(ip);
	}

	return tot;
}

