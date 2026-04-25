#include <types.h>
#include <defs.h>
#include <config.h>
#include <fs.h>
#include <major.h>

// Figure out where we are booted from, or otherwise
// try and find a root
void configure_root(){
    if (bootdev != 0){
        rootdev = bootdev;
    } else {
        rootdev = MKDEV(WD_MAJOR, 0);
    }
}
