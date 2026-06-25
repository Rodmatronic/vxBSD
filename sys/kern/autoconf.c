#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/fs.h>
#include <kernel/major.h>
#include <config/config.h>

// try and find a root
void configure_root(void){
    config.rootdev = MKDEV(HARDDISK_MAJOR, 0);
}
