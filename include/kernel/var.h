#ifndef __VAR_H
#define __VAR_H

#include <kernel/types.h>
#include <kernel/multiboot.h>
#include <kernel/utsname.h>
//#include <kernel/tty.h>

#define ARCH_GENERIC 0
#define ARCH_X86 1
#define ARCH_RISCV 2
#define ARCH_ARM 3
#define ARCH_PPC 4
#define ARCH_VAX 5
#define ARCH_M68K 6

// ARCH is set within makefile. Default is  X86
#ifndef ARCH
#define ARCH ARCH_X86
#endif

#define CONFIG_STRING_LEN 128
#define CLOCKSOURCE_NONE 0
#define CLOCKSOURCE_TSC 0

struct kernel_vars {
    int active_tty;
    int arch;
    int clocksource;
    char cmdline[CONFIG_STRING_LEN];
    char console[CONFIG_STRING_LEN];
    char cpu[CONFIG_STRING_LEN];
    int ctrlaltdel;
    int debug_port;
    bool diagnostic;
    char domainname[UTSNAME_SIZE];
    bool framebuffer;
    char init[CONFIG_STRING_LEN];
    uint32_t initrd_phys_start;
    uint32_t initrd_phys_end;
    int last_free_tty;
    char nodename[UTSNAME_SIZE];
    char panicked;
    uint32_t printf_bg;
    uint32_t printf_fg;
    struct multiboot_tag_module * ramdisk_location;
    uint64_t raw_clock_freq_hz;
    uint64_t raw_clock_offset;
    uint64_t raw_clock_realtime;
    uint64_t (*read_ticks_func)(void);
    uint64_t real_fb_addr;
    uint64_t real_mem;
    int rootdev;
    uint64_t avail_mem;
};

extern struct kernel_vars vars;
#endif
