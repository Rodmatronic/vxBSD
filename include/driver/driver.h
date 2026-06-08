#ifndef _ISA_DRIVER_H
#define _ISA_DRIVER_H

struct module {
    char * parent;  // parent bus
    int arch;   // what architecture is this for? -1 is generic, following are determined by defs_config.h
    int (*probe)(void);  // -1 if no device, 0 or more if found
    void (*extra)(void);    // extra information including addresses, ranges, etc
    char * name;
};

#endif
