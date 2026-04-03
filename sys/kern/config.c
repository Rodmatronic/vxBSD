#include <types.h>
#include <defs.h>
#include <param.h>
#include <memlayout.h>
#include <mmu.h>
#include <proc.h>
#include <x86.h>
#include <config.h>
#include <time.h>
#include <version.h>
#include <traps.h>
#include <fs.h>
#include <major.h>
#include <modconfig.h>
#include <isa_driver.h>

/*
 * Module Communications, by class type.
 */

// modules that arent PCI, ISA, et al.
struct module mainboard_modules[] = {
    {cpu_probe, cpu_extra, "cpu"},
    {pci_probe, pci_extra, "pci"},
    {0, 0, 0}
};

struct module isa_modules[] = {
    {attimer_probe, attimer_extra, "attimer"},
    {pic_probe, pic_extra, "pic"},
    {uart_probe, uart_extra, "uart"},
    {kbd_probe, kbd_extra, "kbd"},
    //{floppy_probe, floppy_extra, "fd"},
    {ide_probe, ide_extra, "wd"},
    {0, 0, 0}
};

struct module pci_modules[] = {
    {0, 0, 0}
};

/* tell all modules of a class type to initialize themselves */
void module_scan_init(int TYPE){
    char * parent;
    int i, number = 0;

    switch (TYPE){
        case TYPE_ISA:
            parent = "isa0";
            for (i = 0; isa_modules[i].name != 0; i++){
                number = isa_modules[i].probe();
                if (number > -1){
                    printf("%s%d at %s", isa_modules[i].name, number, parent);
                    if (isa_modules[i].extra != 0)
                        isa_modules[i].extra();
                    printf("\n");
                }
            }
            break;
        case TYPE_PCI:
            parent = "pci0";
            for (i = 0; pci_modules[i].name != 0; i++){
                number = pci_modules[i].probe();
                if (number > -1){
                    printf("%s%d at %s", pci_modules[i].name, number, parent);
                    if (pci_modules[i].extra != 0)
                        pci_modules[i].extra();
                    printf("\n");
                }
            }
            break;
        case TYPE_MAINBOARD:
            parent = "mainboard";
            for (i = 0; mainboard_modules[i].name != 0; i++){
                number = mainboard_modules[i].probe();
                if (number > -1){
                    printf("%s%d at %s", mainboard_modules[i].name, number, parent);
                    if (mainboard_modules[i].extra != 0)
                        mainboard_modules[i].extra();
                    printf("\n");
                }
            }
            break;
        default:
            parent = "unknown";
            break;
    }
}
