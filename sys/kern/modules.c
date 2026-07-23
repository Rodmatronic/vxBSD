#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <config/config.h>
#include <driver/driver.h>

/*
 * Module Communications
 */

struct module modules[] = {
    {"mainboard", ARCH_GENERIC, cpu_probe, cpu_attach, "cpu"},
    //{"mainboard", ARCH_GENERIC, pci_probe, pci_attach, "pci"},
    {"isa", ARCH_I386, pic_probe, pic_attach, "pic"},
    {"isa", ARCH_I386, attimer_probe, attimer_attach, "attimer"},
    {"isa", ARCH_I386, rtc_probe, rtc_attach, "rtc"},
    {"isa", ARCH_I386, uart_probe, uart_attach, "com"},
    {"isa", ARCH_I386, pckbd_probe, pckbd_attach, "pckbd"},
    {"isa", ARCH_I386, pcmouse_probe, pcmouse_attach, "pcmouse"},
    {"isa", ARCH_I386, ide_probe, ide_attach, "hd"},
    {0, 0, 0, 0, 0}
};

void register_irq(int irq){
	pic_enable(irq);
	printf(" irq %d", irq);
}

/* tell all modules of a class type to initialize themselves */
void module_scan_init(void){
    for (int i = 0; modules[i].name != 0; i++){
        if (modules[i].arch == config.arch || modules[i].arch == ARCH_GENERIC){
			for (int minor = 0; ; minor++){
				if (modules[i].probe(minor) == PROBE_OK){ // we found a device
					printf("%s%d at %s", modules[i].name, minor, modules[i].bus);
					modules[i].attach(minor);
					printf("\n");
				} else
					break;
			}
        }
    }
}
