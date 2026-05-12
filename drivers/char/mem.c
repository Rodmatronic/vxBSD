/*
 * Handle MEM_MAJOR read/write
 */

#include <types.h>
#include <defs.h>
#include <proc.h>
#include <fs.h>
#include <file.h>
#include <errno.h>
#include <memlayout.h>

extern int entropy(char * dst, int n);

int memread(int minor, struct inode *ip, char *dst, int n, uint32_t off){
	switch (minor){
		case 0: // mem
			if (off + n > PHYSTOP)
				n = PHYSTOP - off;
			if (n <= 0)
				return 0;
			memmove(dst, P2V(off), n);
			return n;
		case 1: // kmem
			if (off < KERNBASE || off + n > KERNBASE + PHYSTOP)
				return -EFAULT;
			memmove(dst, (char*)off, n);
			return n;
		case 2: // null
			return 0;
		case 6: // full
			memset(dst, 0, n);
			return n;
		case 7: // random
		case 8: // urandom
			return entropy(dst, n);
		case 12: // zero
			memset(dst, 0, n);
			return n;

		default:
			return -ENXIO;
	}
}

int memwrite(int minor, struct inode *ip, char *src, int n, uint32_t off){
	uint32_t vga_addr;
	switch (minor){
		case 0: // mem
			if (!suser())
				return -EPERM;
			if (off + n > PHYSTOP)
				n = PHYSTOP - off;
			if (n <= 0)
				return 0;
			memmove(P2V(off), src, n);
			return n;
		case 1: // kmem
			return -ENXIO;
		case 2: // null
			return n;
		case 6: // full
			return -ENOSPC;
		case 8: // random
		case 9: // urandom
			return n; // this should enhance entropy but whatever, we dont have a pool
		case 11: // VGA graphics buffer
			vga_addr = (0xA0000 + off);
			if (off >= 0x10000 || off + n > 0x10000)
				return -EINVAL;

			memmove(P2V(vga_addr), src, n);
			return n;
		case 12: // zero
			return n;
		default:
			return -ENXIO;
	}
}

