// global kernel variables and strings

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <driver/uart.h>

struct kernel_config config = {
    .active_tty         = 1,        // default tty of 1
    .arch               = ARCH_I386,      // target platform
//  .cmdline
    .cpu                = "unk",    // cpu model
    .ctrlaltdel         = 1,        // this indicates wether you can reboot with ctrl-alt-del:
                                    // the default is yes
    .debug_port         = COM1,
    .diagnostic         = false,    // export diagnostic data over serial
    .domainname         = "domainname",
    .have_initrd        = false,    // true if found
    .nodename           = "localhost",
//  .initrd_phys_start
//  .initrd_phys_end
//  .rootdev
//  .struct multiboot_tag_module * ramdisk_location;
//  .total_mem
};
