#include <kernel/multiboot.h>
#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/memlayout.h>
#include <kernel/mmu.h>
#include <kernel/fs.h>
#include <kernel/major.h>
#include <kernel/var.h>

unsigned int mbi_addr;
unsigned int mbi_size;

uint8_t mbi_buf[65536] __attribute__((aligned(8)));

void * modget(int type){
	for(struct multiboot_header_tag * tag = (struct multiboot_header_tag *)(mbi_addr + 8); tag->type != MULTIBOOT_TAG_TYPE_END; tag = (struct multiboot_header_tag *)((u_char *)tag + ((tag->size + 7) & ~7))){
		if (tag->type == type){
			return (void *)tag;
		}
	}
	return 0;
}

void * multiboot2_locate_tag(uintptr_t addr, int type){
	struct multiboot_header_tag * tag = (struct multiboot_header_tag *)(uintptr_t)(addr + 8);
	while(1){
		if(!tag->type)
			return NULL;
		if(tag->type == type)
			return (void *)tag;
		tag = (struct multiboot_header_tag *)((uint8_t *) tag + ((tag->size + 7) & ~7));
	}
}

void set_memlimit(void){ // Set the memory amount based on Multiboot2 Memory maps
	struct multiboot_tag *tag;
	struct multiboot_tag_mmap *mmap;

	tag = (struct multiboot_tag *)modget(MULTIBOOT_TAG_TYPE_MMAP);
	if (!tag)
		return;

	mmap = (struct multiboot_tag_mmap *)tag;
	unsigned char *p = (unsigned char *)mmap->entries;
	unsigned char *endp = (unsigned char *)mmap + mmap->size;

	while (p + sizeof(struct multiboot_mmap_entry) <= endp) {
		struct multiboot_mmap_entry *e = (struct multiboot_mmap_entry *)p;

		p += mmap->entry_size;

		if (e->type != MULTIBOOT_MEMORY_AVAILABLE)
			continue;

		if (e->addr >= 0x100000000ULL)
			continue;

		if (e->len == 0 || e->addr + e->len < e->addr)
			continue;

		if (e->addr + e->len > 0)
			vars.real_mem = e->addr + e->len;

		debug("[start=%08x end=%08x len=%08x] usable\n", (uint32_t)e->addr, (uint32_t)((e->addr)+(e->len)), (uint32_t)e->len);
	}

	if (!vars.real_mem)
		panic("no memory");

	vars.real_mem = PGROUNDUP(vars.real_mem);
	if ((vars.avail_mem = PGROUNDUP(vars.real_mem)) > REAL_MEM_LIMIT)
		vars.avail_mem = PGROUNDUP(REAL_MEM_LIMIT);
	debug("mem = 0x%llx\n", vars.avail_mem);
}

void find_initrd(void){
	struct multiboot_tag_module * initrd = (struct multiboot_tag_module
	*)multiboot2_locate_tag(mbi_addr, MULTIBOOT_TAG_TYPE_MODULE);

	if(!initrd){
		debug("No initial ramdisk found.\n");
		vars.ramdisk_location = 0;
		return;
	} else {
		debug("rd: 0x%x, start 0x%x, end 0x%x\n", initrd, initrd->mod_start, initrd->mod_end);
		vars.initrd_phys_start = initrd->mod_start;
		vars.initrd_phys_end = initrd->mod_end;
		vars.ramdisk_location = P2V(initrd->mod_start);
	}
}

/*
 * get what we can from GRUB, what we get is defined
 * in the entry.S header . we currently get cmdline,
 * memory map and framebuffer from the MBI (Multiboot2
 * Information Structure). ideally, i'd like to move
 * away from multiboot2 to the linux loader will make
 * this boot on many more devices.
 */
void multiboot_init(unsigned long addr){
	char cmdline[CONFIG_STRING_LEN];
	mbi_addr = (unsigned int)addr;

	struct multiboot_tag_string * multiboot_cmdline;

	find_initrd();

	multiboot_cmdline = (struct multiboot_tag_string *)modget(MULTIBOOT_TAG_TYPE_CMDLINE);
	memmove(cmdline, multiboot_cmdline->string, strlen(multiboot_cmdline->string));
	strncpy(vars.cmdline, cmdline, sizeof(cmdline));
	vars.cmdline[sizeof(vars.cmdline) - 1] = '\0';
	set_memlimit();
	cmdline_apply(); // Setup kernel config from cmdline
}
