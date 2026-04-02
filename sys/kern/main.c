/*
 * Kernel C entrypoint
 */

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

extern char end[]; // first address after kernel loaded from ELF file
char banner[] = KERN_VERSION "\n";

char copyright1[] = "386BSD Release 1.0 by William & Lynne Jolitz.\n";
char copyright2[] = "Copyright (c) 1989-1994 William F. Jolitz. All rights reserved.\n";

// Bootstrap processor starts running C code here.
// Allocate a real stack and switch to it, first
// doing some setup required for memory allocator to work.
int main(uint32_t addr){
	// Enable the early TTY console so that we can see
	// important kernel messages
	tty_init();
	printf(banner);
	printf(copyright1);
	printf(copyright2);

	time_init();	// Set up unix date&time

	multiboot_init(addr);	// Verify Multiboot2 header
	set_memlimit();
	kinit1(end, P2V(4*1024*1024)); // phys page allocator
	kvm_alloc();	// Kernel page table

	printf("checking devices and configuration...\n");
	configure();
	module_scan_init(TYPE_MAINBOARD);
	module_scan_init(TYPE_ISA);
	module_scan_init(TYPE_PCI);

	pit_init();	// PIT timer
	pic_init();	// Enable the PIC

	pci_init();	// Enumerate PCI devices

	segment_init();	// Segment descriptors
	trap_init();	// Trap vectors

	// Below are for setting up the filesystem/IDE disk
	buffer_init();	// Buffer cache
	file_init();	// File table

	process_init();	// Process table

	// TODO: ulimits should be set up here

	ide_init();	// IDE bootdisk 
	kinit2(P2V(4*1024*1024), P2V(PHYSTOP));

	// At this point, we are ready to start loading the first user process (initcode)
	user_init();	// First user process
	idt_init();	// Load idt register
	scheduler();	// Start running processes

	return -1; /* NOT REACHED */
}

pde_t entrypgdir[];	// For entry.S

// The boot page table used in entry.S and entryother.S.
// Page directories (and page tables) must start on page boundaries,
// hence the __aligned__ attribute.
// PTE_PS in a page directory entry enables 4Mbyte pages.
__attribute__((__aligned__(PGSIZE)))
pde_t entrypgdir[NPDENTRIES] = {
	// Map VA's [0, 4MB) to PA's [0, 4MB)
	[0] = (0) | PTE_P | PTE_W | PTE_PS,
	// Map VA's [KERNBASE, KERNBASE+4MB) to PA's [0, 4MB)
	[KERNBASE>>PDXSHIFT] = (0) | PTE_P | PTE_W | PTE_PS,
};

