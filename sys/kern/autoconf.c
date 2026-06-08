#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <kernel/fs.h>
#include <kernel/major.h>

// Figure out where we are booted from, or otherwise
// try and find a root
void configure_root(void){
    if (bootdev != 0){
        rootdev = bootdev;
    } else {
        // this should use root=
        rootdev = MKDEV(HD_MAJOR, 0);
    }
}
