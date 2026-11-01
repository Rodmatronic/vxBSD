// global kernel variables and strings

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/tty.h>
#include <config/config.h>
#include <driver/uart.h>

struct kernel_config config = {
    .active_tty         = NTTYS-WSCONS_OFFSET,        // default tty of emulated tty 1
    .arch               = ARCH_I386,      // target platform
//  .cmdline
    .cpu                = "unk",    // cpu model
    .ctrlaltdel         = 1,        // this indicates wether you can reboot with ctrl-alt-del:
                                    // the default is yes
    .debug_port         = COM1,
    .diagnostic         = true,     // export diagnostic data over serial
    .domainname         = "domainname",
    .init               = "/sbin/init",
//  .initrd_phys_start
//  .initrd_phys_end
    .nodename           = "localhost",
    .panicked           = false,
    .printf_bg          = 0xFFFFFF,
    .printf_fg          = 0x000000,
//  .rootdev
//  .struct multiboot_tag_module * ramdisk_location;
//  .total_mem
};
