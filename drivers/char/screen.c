/*
 * Handle MEM_MAJOR read/write
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/fs.h>
#include <kernel/file.h>
#include <kernel/errno.h>
#include <kernel/memlayout.h>
#include <driver/screen.h>
#include <config/config.h>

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
            addr = (config.real_fb_addr + off);
            if (off >= SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP || off + n > SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP )
                return -ENOSPC;

            memmove((void*)addr, src, n);
            return n;
        default:
            return -ENXIO;
    }
}

