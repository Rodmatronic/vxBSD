// RAMDISK I/O, just the multiboot2 USTAR remdisk for now

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/param.h>
#include <kernel/fs.h>
#include <kernel/stat.h>
#include <kernel/file.h>
#include <kernel/buffer.h>
#include <kernel/errno.h>
#include <kernel/memlayout.h>
#include <config/config.h>

int ramdisk_block_read(int minor, struct buf *b){
	struct superblock * sb;

	sb = get_superblock(b->mount);
	if (IS_ERR(sb))
		return PTR_ERR(sb);
	if(!holdingsleep(&b->lock))
		panic("ramdisk read: buf not locked");
	if((b->flags & (B_VALID|B_DIRTY)) == B_VALID)
		panic("ramdisk read: nothing to do");

    switch (minor){
        case 0: // Boot ramdisk (initrd)
			struct multiboot_tag_module * mod = modget(MULTIBOOT_TAG_TYPE_MODULE);
			unsigned char *memdisk;

			memdisk = P2V(mod->mod_start);
			if (memdisk != 0)
				memmove(b->data, memdisk + (b->blockno * sb->block_size), sb->block_size);
			else
				return -1;
            return 0;
    }
    return -ENOSPC;
}

int ramdisk_block_write(int minor, struct buf *b){ // not implemented (yet)
	struct superblock * sb;

	sb = get_superblock(b->mount);
	if (IS_ERR(sb))
		return PTR_ERR(sb);
	if(!holdingsleep(&b->lock))
		panic("ramdisk write: buf not locked");
	if((b->flags & (B_VALID|B_DIRTY)) == B_VALID)
		panic("ramdisk write: nothing to do");

	switch (minor){
		case 0: // Boot ramdisk (initrd)
			struct multiboot_tag_module * mod = modget(MULTIBOOT_TAG_TYPE_MODULE);
			unsigned char *memdisk;

			memdisk = P2V(mod->mod_start);
			if (memdisk != 0){
				if(b->blockno < sb->fs_size)
					memmove(memdisk + (b->blockno * sb->block_size), b->data, sb->block_size);
			} else
				return -1;
			return 0;
	}
    return -ENOSPC;
}
