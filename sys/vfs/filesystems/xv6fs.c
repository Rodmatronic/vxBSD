#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/param.h>
#include <kernel/fs.h>
#include <kernel/stat.h>
#include <kernel/file.h>
#include <kernel/buffer.h>
#include <kernel/errno.h>
#include <config/config.h>

int xv6fs_read_super(int dev, struct superblock *sb){
    struct buf *bp;

    bp = buffer_read(dev, 1);
    memmove(sb, bp->data, sizeof(*sb));
    buffer_release(bp);

    if (sb->size == 0 || sb->nblocks == 0)
        return 1;

    debug("size       : %d\n", sb->size);
    debug("nblocks    : %d\n", sb->nblocks);
    debug("ninodes    : %d\n", sb->ninodes);
    debug("nlog       : %d\n", sb->nlog);
    debug("logstart   : %d\n", sb->logstart);
    debug("inodestart : %d\n", sb->inodestart);
    debug("bmap start : %d\n", sb->bmapstart);
    return 0;
}
