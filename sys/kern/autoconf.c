#include <types.h>
#include <defs.h>
#include <param.h>
#include <memlayout.h>
#include <mmu.h>
#include <proc.h>
#include <x86.h>
#include <config.h>
#include <time.h>
#include <version.h>
#include <traps.h>
#include <fs.h>
#include <major.h>

// Figure out where we are booted from, or otherwise
// try and find a root
void config_root(){
    if (bootdev != 0){
        rootdev = bootdev;
    } else {
        rootdev = MKDEV(IDE0_MAJOR, 0);
    }
}

void configure(){
    config_root();
    pci_init();	// Enumerate PCI devices
}
