#include <types.h>
#include <defs.h>
#include <proc.h>
#include <config.h>
#include <modconfig.h>
#include <isa_driver.h>
#include <icons.h>

/*
 * Module Communications
 */

struct module modules[] = {
    {"mainboard", ARCH_GENERIC, cpu_probe, cpu_extra, "cpu"},
    {"mainboard", ARCH_GENERIC, pci_probe, pci_extra, "pci"},
    {"isa", ARCH_I386, attimer_probe, attimer_extra, "attimer"},
    {"isa", ARCH_I386, pic_probe, pic_extra, "pic"},
    {"isa", ARCH_I386, ide_probe, ide_extra, "hd"},
    {"isa", ARCH_I386, uart_probe, uart_extra, "com"},
    {"isa", ARCH_I386, kbd_probe, kbd_extra, "ps2kbd"},
    {"isa", ARCH_I386, ps2_mouse_probe, ps2_mouse_extra, "ps2mouse"},
    {0, 0, 0, 0, 0}
};

/* tell all modules of a class type to initialize themselves */
void module_scan_init(void){
    int i, number = 0;

    for (i = 0; modules[i].name != 0; i++){
        if (modules[i].arch == ARCH || modules[i].arch == ARCH_GENERIC){
            number = modules[i].probe();
            if (number > -1){
                printf("    %s%d at %s", modules[i].name, number,
                modules[i].parent);
                blit_to_screen(icon_module_add, 8, -1, ICON_WIDTH, ICON_HEIGHT);
                if (modules[i].extra != 0)
                    modules[i].extra();
                printf("\n");
            }
        }
    }
}
