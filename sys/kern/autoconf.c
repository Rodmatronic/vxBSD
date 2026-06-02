#include <types.h>
#include <defs.h>
#include <config.h>
#include <fs.h>
#include <major.h>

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
