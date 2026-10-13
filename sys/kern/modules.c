#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <driver/module.h>

struct module modules[] = {
	{"mainboard", ARCH_GENERIC, cpu_probe, cpu_attach, "cpu"},
	{"cpu", ARCH_I386, tsc_probe, tsc_attach, "tsc"}, /* the TSC isn't technically a device, but it is convenient to have it here */
	//{"mainboard", ARCH_GENERIC, pci_probe, pci_attach, "pci"},
	{"isa", ARCH_I386, pic_8259a_probe, pic_8259a_attach, "pic"},
	{"isa", ARCH_I386, attimer_8253_probe, attimer_8253_attach, "attimer"},
	{"isa", ARCH_I386, rtc_mc146818a_probe, rtc_mc146818a_attach, "rtc"},
	{"isa", ARCH_I386, com_8250_probe, com_8250_attach, "com"},
	{"isa", ARCH_I386, pckbd_i8042_probe, pckbd_i8042_attach, "pckbd"},
	{"isa", ARCH_I386, pcmouse_i8042_probe, pcmouse_i8042_attach, "pcmouse"},
	{"isa", ARCH_I386, pio_ide_probe, pio_ide_attach, "hd"},
	{0, 0, 0, 0, 0}
};
