#ifndef __CONFIG_H
#define __CONFIG_H

#include <kernel/multiboot.h>
#include <kernel/utsname.h>
#include <config/defs_config.h>

#define CONFIG_STRING_LEN 128
#define CLOCKSOURCE_NONE 0
#define CLOCKSOURCE_TSC 0

struct kernel_config {
    int active_tty;
    int arch;
    int clocksource;
    char cmdline[CONFIG_STRING_LEN];
    char cpu[CONFIG_STRING_LEN];
    int ctrlaltdel;
    int debug_port;
    bool diagnostic;
    char domainname[UTSNAME_SIZE];
    char init[CONFIG_STRING_LEN];
    uint32_t initrd_phys_start;
    uint32_t initrd_phys_end;
    int last_free_tty;
    char nodename[UTSNAME_SIZE];
    char panicked;
    uint32_t printf_bg;
    int printf_flags;
    uint32_t printf_fg;
    struct multiboot_tag_module * ramdisk_location;
    uint64_t raw_clock_freq_hz;
    uint64_t raw_clock_offset;
    uint64_t raw_clock_realtime;
    uint64_t real_fb_addr;
    uint64_t real_mem;
    int rootdev;
    uint64_t avail_mem;
};

extern struct kernel_config config;
#endif
