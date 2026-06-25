#ifndef _USTAR_FS_H
#define _USTAR_FS_H

struct ustar_entry {
    char name[100];
    unsigned int size;
    unsigned int mode;
    unsigned int uid, gid;
    unsigned int mtime;
    unsigned int type;
    unsigned int dev;
    unsigned long data_block; // block offset into ramdisk where data starts
};

struct ustar_info {
    struct ustar_entry entries[256];
    int count;
};

#endif
