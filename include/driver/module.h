#ifndef _ISA_DRIVER_H
#define _ISA_DRIVER_H

#include <config/config.h>

struct module {
    char * bus; // parent bus
    int arch; // what architecture is this for? -1 is generic, following are determined by defs_config.h
    int (*probe)(int minor); // PROBE_FAILED if no device, PROBE_OK if found
    void (*attach)(int minor); // if probe was OK, we attach
    char * name;
};

extern struct module modules[];

int attimer_8253_probe(int minor);
void attimer_8253_attach(int minor);

int com_8250_probe(int minor);
void com_8250_attach(int minor);

int cpu_probe(int minor);
void cpu_attach(int minor);

int pio_ide_probe(int minor);
void pio_ide_attach(int minor);

int pci_probe(int num);
void pci_attach(int minor);

int pckbd_i8042_probe(int minor);
void pckbd_i8042_attach(int minor);

int pcmouse_i8042_probe(int minor);
void pcmouse_i8042_attach(int minor);

int pic_8259a_probe(int minor);
void pic_8259a_attach(int minor);

int tsc_probe(int minor);
void tsc_attach(int minor);

int rtc_mc146818a_probe(int minor);
void rtc_mc146818a_attach(int minor);

#endif
