#include <kernel/types.h>
#include <kernel/var.h>
#include <kernel/tty.h>
#include <kernel/param.h>
#include <driver/uart.h>

// global kernel variables
struct kernel_vars vars = {
    .active_tty         = NTTYS-WSCONS_OFFSET,        // default tty of emulated tty 1
    .arch               = ARCH_I386,      // target platform
//  .cmdline
    .cpu                = "unk",    // cpu model
    .ctrlaltdel         = 1,        // this indicates wether you can reboot with ctrl-alt-del:
                                    // the default is yes
    .debug_port         = COM1,
    .diagnostic         = true,     // export diagnostic data over serial
    .domainname         = "domainname",
    .framebuffer        = false,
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
