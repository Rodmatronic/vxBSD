/*
 * Kernel C entrypoint
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/memlayout.h>
#include <kernel/proc.h>
#include <config/config.h>
#include <kernel/time.h>
#include <version.h>
#include <kernel/multiboot.h>
#include <net/socket.h>

extern char end[]; // first address after kernel loaded from ELF file
char banner[] = KERN_VERSION "\n";
struct multiboot_tag_framebuffer *fb;

// Bootstrap processor starts running C code here.
// Allocate a real stack and switch to it, first
// doing some setup required for memory allocator to work.
int main(uint32_t addr){
	tty_init();	// done early to make kernel messages visible

	multiboot_init(addr);	// Verify Multiboot2 header
	set_memlimit();
	fb = get_framebuffer();
	screen_init(fb);
	kinit1(end, P2V(8*1024*1024));	// phys page allocator
	trap_init();	// Trap vectors
	kvm_alloc();	// Kernel page table

	printf(banner);
	printf("kernel command-line: %s\n", config.cmdline);
	printf("real mem = %d (%dM)\n", config.total_mem, config.total_mem / 1048576 + 2);
	time_init();	// Set up unix date&time
	segment_init();	// Segment descriptors

	printf("checking devices and configuration...\n");
	module_scan_init();

	buffer_init();	// Buffer cache
	file_init();	// File table
	configure_root();	// Boot device
	sock_init();	// sockets
	process_init();	// Process table

	// TODO: ulimits should be set up here
	kinit2(P2V(8*1024*1024), P2V(PHYSTOP));
	user_init();	// First user process (initcode)
	idt_init();	// Load idt register
	scheduler();	// Start running processes

	return -1;	/* NOT REACHED */
}

pde_t entrypgdir[];	// For entry.S

// The boot page table used in entry.S and entryother.S.
// Page directories (and page tables) must start on page boundaries,
// hence the __aligned__ attribute.
// PTE_PS in a page directory entry enables 4Mbyte pages.
__attribute__((__aligned__(PGSIZE)))
pde_t entrypgdir[NPDENTRIES] = {
	// Map VA's [0, 8MB) to PA's [0, 8MB)
	[0] = (0x0000000) | PTE_P | PTE_W | PTE_PS,
	[1] = (0x0400000) | PTE_P | PTE_W | PTE_PS,
	// Map VA's [KERNBASE, KERNBASE+8MB) to PA's [0, 8MB)
	[KERNBASE>>PDXSHIFT]     = (0x0000000) | PTE_P | PTE_W | PTE_PS,
	[(KERNBASE>>PDXSHIFT) + 1] = (0x0400000) | PTE_P | PTE_W | PTE_PS,
};

