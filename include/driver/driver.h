#ifndef _ISA_DRIVER_H
#define _ISA_DRIVER_H

struct module {
    char * bus; // parent bus
    int arch; // what architecture is this for? -1 is generic, following are determined by defs_config.h
    int (*probe)(int minor); // PROBE_FAILED if no device, PROBE_OK if found
    void (*attach)(int minor); // if probe was OK, we attach
    char * name;
};

#endif
