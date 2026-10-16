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
    char cmdline[CONFIG_STRING_LEN];
    char cpu[CONFIG_STRING_LEN];
    int ctrlaltdel;
    int debug_port;
    bool diagnostic;
    char domainname[UTSNAME_SIZE];
    char init[CONFIG_STRING_LEN];
    uint32_t initrd_phys_start;
    uint32_t initrd_phys_end;
    char nodename[UTSNAME_SIZE];
    uint32_t printf_bg;
    uint32_t printf_fg;
    uint64_t raw_clock_freq_hz;
    uint64_t raw_clock_offset;
    uint64_t raw_clock_realtime;
    int clocksource;
    int rootdev;
    struct multiboot_tag_module * ramdisk_location;
    uint32_t total_mem;
};

extern struct kernel_config config;
#endif
