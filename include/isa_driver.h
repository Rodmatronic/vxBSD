struct module {
    int (*probe)(void);  // -1 if no device, 0 or more if found
    void (*extra)(void);    // extra information including addresses, ranges, etc
    char * name;
};

extern struct module module;
