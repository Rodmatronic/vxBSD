// RAMDISK I/O, just the multiboot2 USTAR remdisk for now

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/param.h>
#include <kernel/fs.h>
#include <kernel/stat.h>
#include <kernel/file.h>
#include <kernel/buffer.h>
#include <kernel/errno.h>
#include <config/config.h>

int ramdisk_block_read(int minor, struct buf *b){
    switch (minor){
        case 0: // USTAR ramdisk
            break;
    }
    return -EROFS;
}

int ramdisk_block_write(int minor, struct buf *b){  // USTAR is read-only
    return -EROFS;
}
