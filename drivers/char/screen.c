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
#include <screen.h>

int screen_read(int minor, struct inode *ip, char *dst, int n, uint32_t off){
    switch (minor){
        default:
            return -ENXIO;
    }
}

int screen_write(int minor, struct inode *ip, char *src, int n, uint32_t off){
    uint32_t addr;
    switch (minor){
        case 0: // Framebuffer display 0
            addr = (real_framebuffer_address + off);
            if (off >= SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP || off + n > SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP )
                return -E2BIG;

            memmove((void*)addr, src, n);
            return n;
        default:
            return -ENXIO;
    }
}

