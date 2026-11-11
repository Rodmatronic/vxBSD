#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>
#include <kernel/var.h>
#include <driver/module.h>

/*
 * Module Communications
 */

void register_irq(int irq, void (*trap_op)(struct trapframe *tf)){
	pic_enable(irq);
	traps[irq].trap_op = trap_op;
	printf(" irq %d", irq);
}

void module_scan(struct module * modules){
	for (int i = 0; modules[i].name != 0; i++){
		if (modules[i].arch == vars.arch || modules[i].arch == ARCH_GENERIC){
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

/* tell all modules of a class type to initialize themselves */
void autoconf(void){
	printf("autoconfiguring devices...\n");
	module_scan(mainboard_modules);
	pci_init();
	module_scan(isa_modules);
}
