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

// Figure out where we are booted from, or otherwise
// try and find a root
void config_root(){

}

void configure(){
    config_root();
    pci_init();	// Enumerate PCI devices
}
