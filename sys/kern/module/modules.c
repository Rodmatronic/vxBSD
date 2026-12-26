/*
 * module definitions to be probed by
 * audoconf.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/var.h>
#include <driver/module.h>
#include <driver/pci.h>

// parent  arch  probe  attach  name

struct module mainboard_modules[] = {
	{"virt", ARCH_GENERIC, fb_probe, fb_attach, "fb"},
	{"mainboard", ARCH_GENERIC, cpu_probe, cpu_attach, "cpu"},
	{"cpu", ARCH_X86, tsc_probe, tsc_attach, "tsc"}, /* the TSC isn't technically a device, but it is convenient to have it here */
	{0, 0, 0, 0, 0}
};

struct pci_module pci_modules_vendor_based[] = {
	//{"pci", 0x8086, 0x100e, e1000_attatch, "e1000"},
	//{"pci", 0x1b36, 0x0002, e1000_attatch, "com1x"},
	//{"pci", 0x1b36, 0x0003, e1000_attatch, "com2x"},
	//{"pci", 0x1b36, 0x0004, e1000_attatch, "com4x"},
	{0, 0, 0, 0, 0},
};

struct module isa_modules[] = {
	{"isa", ARCH_X86, pic_8259a_probe, pic_8259a_attach, "pic"},
	{"isa", ARCH_X86, pit_i8253_probe, pit_i8253_attach, "attimer"},
	{"isa", ARCH_X86, rtc_mc146818a_probe, rtc_mc146818a_attach, "rtc"},
	{"isa", ARCH_X86, com_8250_probe, com_8250_attach, "com"},
	{"isa", ARCH_X86, pckbd_i8042_probe, pckbd_i8042_attach, "pckbd"},
	{"isa", ARCH_X86, pcmouse_i8042_probe, pcmouse_i8042_attach, "pcmouse"},
	{"isa", ARCH_X86, pio_ide_probe, pio_ide_attach, "wd"},
	{0, 0, 0, 0, 0}
};