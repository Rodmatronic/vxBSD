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

int screenread(int minor, struct inode *ip, char *dst, int n, uint32_t off){
    switch (minor){
        default:
            return -ENXIO;
    }
}

int screenwrite(int minor, struct inode *ip, char *src, int n, uint32_t off){
    int vga_addr;
    switch (minor){
        case 0: // VGA graphics buffer
            vga_addr = (0xA0000 + off);
            if (off >= 0x10000 || off + n > 0x10000)
                return -EINVAL;

            memmove(P2V(vga_addr), src, n);
            return n;
        default:
            return -ENXIO;
    }
}

