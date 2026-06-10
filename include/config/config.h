#ifndef __CONFIG_H
#define __CONFIG_H

#include <kernel/utsname.h>
#include <config/defs_config.h>

#define CONFIG_STRING_LEN 128

struct kernel_config {
    int     active_tty;
    int     arch;
    char    cmdline[CONFIG_STRING_LEN];
    char    cpu[CONFIG_STRING_LEN];
    int     ctrlaltdel;
    int     debug_port;
    bool    diagnostic;
    char    domainname[UTSNAME_SIZE];
    char    nodename[UTSNAME_SIZE];
    int     rootdev;
    uint32_t    total_mem;
};

extern struct kernel_config config;
#endif
