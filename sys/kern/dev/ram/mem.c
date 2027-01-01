/*
 * MEM_MAJOR read/write fops.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/fs.h>
#include <kernel/file.h>
#include <kernel/errno.h>
#include <kernel/memlayout.h>
#include <kernel/var.h>

int mem_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size){
	switch (minor){
		case 0: // mem
			if (off + n > vars.avail_mem)
				n = vars.avail_mem - off;
			if (n <= 0)
				return 0;
			memmove(dst, P2V(off), n);
			return n;
		case 1: // kmem
			if (off < KERNBASE || off + n > KERNBASE + vars.avail_mem)
				return -EFAULT;
			memmove(dst, (char*)off, n);
			return n;
		case 2: // null
			return 0;
		case 3: // full
			return -ENOSPC;
		case 4: // zero
			memset(dst, 0, n);
			return n;
		case 5:	// klog
			return n;
		default:
			return -ENXIO;
	}
}

int mem_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size){
	switch (minor){
		case 0: // mem
			if (!suser())
				return -EPERM;
			debug("%d, %x, %x\n", off, n, off+ n);
			if (off >= KERNBASE)
				return 0;
			if (off + n > vars.avail_mem)
				n = vars.avail_mem - off;
			if (n <= 0)
				return 0;
			memmove(P2V(off), src, n);
			return n;
		case 1: // kmem
			return -ENXIO;
		case 2: // null
			return n;
		case 3: // full
			return -ENOSPC;
		case 4: // zero
			return n;
		default:
			return -ENXIO;
	}
}

