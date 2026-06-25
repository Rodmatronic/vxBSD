#include <kernel/multiboot.h>
#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/memlayout.h>
#include <kernel/mmu.h>
#include <kernel/fs.h>
#include <kernel/major.h>
#include <config/config.h>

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

struct multiboot_tag_framebuffer * get_framebuffer(void){
	return (struct multiboot_tag_framebuffer *)modget(MULTIBOOT_TAG_TYPE_FRAMEBUFFER);
}

void set_memlimit(void){ // Set the memory amount based on Multiboot2 Memory maps
	struct multiboot_tag *tag;
	struct multiboot_tag_mmap *mmap;
	uint64_t max_top = 0;
	extern char end[];
	uint64_t limit = 0x7DFE0000ULL;

	tag = (struct multiboot_tag *)modget(MULTIBOOT_TAG_TYPE_MMAP);
	if (!tag)
		return;

	mmap = (struct multiboot_tag_mmap *)tag;
	unsigned char *p = (unsigned char *)mmap->entries;
	unsigned char *endp = (unsigned char *)mmap + mmap->size;

	while (p + sizeof(struct multiboot_mmap_entry) <= endp) {
		struct multiboot_mmap_entry *e = (struct multiboot_mmap_entry *)p;
		uint64_t start = e->addr;
		uint64_t len   = e->len;

		p += mmap->entry_size;

		if (e->type != MULTIBOOT_MEMORY_AVAILABLE)
			continue;

		if (len == 0)
			continue;

		if (start >= 0x100000000ULL)
			continue;

		uint64_t end = start + len;

		if (end < start)
			continue;

		if (end > 0x10000000ULL)
			end = 0x10000000ULL;

		if (end > max_top)
			max_top = end;

		debug("[start=%08x end=%08x len=%08x] usable\n", (uint32_t)start, (uint32_t)end, (uint32_t)len);
	}

	if (max_top == 0)
		return;

	if (max_top > limit){ // FIXME: Memory can only go to 0x7DFE0000ULL, and not as high as it should
		max_top = limit;
		debug("max_top gimping PHYSTOP to %u\n", limit);
	}

	/* round down to page boundary so PHYSTOP is safe to use for page allocs */
	PHYSTOP = (uint32_t)(max_top & ~(PGSIZE - 1));
	uint32_t pa_end = V2P(end);
	uint32_t pa_end_aligned = PGROUNDUP(pa_end);
	config.total_mem = PHYSTOP - pa_end_aligned;
	debug("PHYSTOP: 0x%x\n", PHYSTOP);
}

void find_initrd(void){
	struct multiboot_tag_module * initrd = (struct multiboot_tag_module
	*)multiboot2_locate_tag(mbi_addr, MULTIBOOT_TAG_TYPE_MODULE);

	if(!initrd){
		debug("No initial ramdisk found.\n");
		config.ramdisk_location = 0;
		return;
	} else {
		debug("found an initial ramdisk! 0x%x, start 0x%x, end 0x%x\n", initrd, initrd->mod_start, initrd->mod_end);
		config.initrd_phys_start = initrd->mod_start;
		config.initrd_phys_end = initrd->mod_end;
		config.ramdisk_location = P2V(initrd->mod_start);
	}
}

void multiboot_init(unsigned long addr){
	char cmdline[CONFIG_STRING_LEN];
	mbi_addr = (unsigned int)addr;

	struct multiboot_tag_string * multiboot_cmdline;
	struct multiboot_tag_framebuffer *framebuffer_tag = (struct multiboot_tag_framebuffer *)modget(MULTIBOOT_TAG_TYPE_FRAMEBUFFER);

	if (mbi_addr & 7)
		panic("mbootinit: invalid boot info\n");
	if (!framebuffer_tag)
		panic("framebuffer required!!\n");

	find_initrd();

	real_framebuffer_address = (unsigned int)framebuffer_tag->common.framebuffer_addr;
	debug("framebuffer addr:   0x%08x\n", (unsigned int)framebuffer_tag->common.framebuffer_addr);
	debug("framebuffer width: %d\n", framebuffer_tag->common.framebuffer_width);
	debug("framebuffer height: %d\n", framebuffer_tag->common.framebuffer_height);
	debug("framebuffer pitch: %d\n", framebuffer_tag->common.framebuffer_pitch);
	debug("framebuffer bpp: %d\n", framebuffer_tag->common.framebuffer_bpp);
	debug("framebuffer type: %d\n", framebuffer_tag->common.framebuffer_type);
	mbi_size = *(unsigned int *)mbi_addr;

	multiboot_cmdline = (struct multiboot_tag_string *)modget(MULTIBOOT_TAG_TYPE_CMDLINE);
	memmove(cmdline, multiboot_cmdline->string, strlen(multiboot_cmdline->string));
	strncpy(config.cmdline, cmdline, sizeof(cmdline));
	config.cmdline[sizeof(config.cmdline) - 1] = '\0';
}
