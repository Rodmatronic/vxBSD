// Memory layout

#ifndef _MEMLAYOUT_H
#define _MEMLAYOUT_H

#define EXTMEM  0x100000            // Start of extended memory

// addresses get complicated for framebuffers, map:
// 0xC0000000 - kernel
// 0xE0000000   - possible DEVSPACE, lower overall memory by 0x10000000 but wider net for framebuffers
// 0xe0000000 - Copy.SH v86 framebuffer
// 0xF0000000   - possible DEVSPACE (loses v86)
// 0xfa000000 - Intel Celeron
// 0xfd000000 - QEMU
// 0xC0000000 - UEFI GOP fb base
// 0xfc0000000 - UEFI GOP fb

#define DEVSPACE 0xE0000000
#define USERSTACK (64 * 1024 * 32)  // Userspace stack size

// Key addresses for address space layout (see kmap in vm.c for layout)
#define KERNBASE 0xC0000000         // First kernel virtual address
#define KERNLINK (KERNBASE+EXTMEM)  // Address where kernel is linked
#define REAL_MEM_LIMIT 0x0D000000 // ~210 mb

#define V2P(a) (((unsigned int) (a)) - KERNBASE)
#define P2V(a) ((void *)(((char *) (a)) + KERNBASE))

#define V2P_WO(x) ((x) - KERNBASE)    // same as V2P, but without casts
#define P2V_WO(x) ((x) + KERNBASE)    // same as P2V, but without casts

#endif
