// FOPS for the ustar filesystem used by the initial ramdisk.
// Importantly, USTAR is read-only so non-device writes are
// not implemented. Majority of comments for the FOPS functions
// are in fs.c
// osdev was a great resource https://wiki.osdev.org/USTAR

// pretty broken, don't use yet

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/param.h>
#include <kernel/fs.h>
#include <kernel/stat.h>
#include <kernel/file.h>
#include <kernel/buffer.h>
#include <kernel/errno.h>
#include <kernel/dirent.h>
#include <kernel/multiboot.h>
#include <kernel/err.h>
#include <kernel/ustar_fs.h>
#include <config/config.h>
#include <kernel/memlayout.h>

#define USTAR_IPB 512
#define USTAR_MAX_ENTRIES (4096 / sizeof(struct ustar_entry))

struct ustar_header {
    unsigned char name[100]; // 0x000
    unsigned char mode[8]; // 0x064
    unsigned char uid[8]; // 0x06c
    unsigned char gid[8]; // 0x074
    unsigned char size[12]; // 0x07c
    unsigned char mtime[12]; // 0x088
    unsigned char checksum[8]; // 0x094
    unsigned char type; // 0x09c
    unsigned char linkname[100]; // 0x09d
    unsigned char magic[6]; // 0x101  "ustar"
    unsigned char version[2]; // 0x107
    unsigned char uname[32]; // 0x109
    unsigned char gname[32]; // 0x129
    unsigned char devmajor[8]; // 0x149
    unsigned char devminor[8]; // 0x151
    unsigned char prefix[155]; // 0x159
    unsigned char pad[12]; // 0x1f4
};

int ustar_mode_to_unix(unsigned char type){
    switch (type){
        case '\0':
        case '0':
            return S_IFREG;
        case '1':
            return S_IFLNK;
        case '2':
            return S_IFLNK;
        case '3':
            return S_IFCHR;
        case '4':
            return S_IFBLK;
        case '5':
            return S_IFDIR;
        case '6':
            return S_IFIFO;
    }
    return S_IFREG; // can't return 0 or an error because modes rely on this
}

void ustar_ilock(struct inode *ip){
    struct ustar_entry *file;
    struct superblock *sb = get_superblock(ip->mount);
    struct ustar_info *info = (struct ustar_info *)sb->fs_info;

    if (ip == 0 || ip->ref < 1)
        panic("invalid inode reference in ustar ilock!");

    acquiresleep(&ip->lock);
    if (ip->valid == 0){
        file = &info->entries[ip->inum];
        ip->mode = file->mode | file->type;
        ip->mtime = file->mtime;
        ip->atime = file->mtime;
        ip->dev = file->dev;
        ip->nlink = 1;
        ip->size = file->size;
        ip->uid = file->uid;
        ip->gid = file->gid;
        ip->addrs[0] = file->data_block;
        ip->valid = 1;
        if (ip->mode == 0)
            panic("ilock on ustar: no mode");
    }
}

int ustar_readi(struct inode *ip, char *dst, uint32_t off, uint32_t n){
    struct superblock *sb = get_superblock(ip->mount);
    struct ustar_info *info = sb->fs_info;
    struct ustar_entry *file = &info->entries[ip->inum];

    if (((ip->mode & S_IFMT) == S_IFCHR) || ((ip->mode & S_IFMT) == S_IFBLK)){
        if (MAJOR(ip->dev) < 0 || MAJOR(ip->dev) >= NDEV || !device_inode_table[MAJOR(ip->dev)].read)
            return -ENXIO;
        return device_inode_table[MAJOR(ip->dev)].read(MINOR(ip->dev), ip, dst, n, off);
    }

    if (off > ip->size)
        return -1;
    if (off + n > ip->size)
        n = ip->size - off;

    unsigned char *src = (unsigned char *)config.ramdisk_location + file->data_block + off;
    memmove(dst, src, n);
    return n;
}

// only write to devices
int ustar_writei(struct inode *ip, char *dst, uint32_t off, uint32_t n){
    if (((ip->mode & S_IFMT) == S_IFCHR) || ((ip->mode & S_IFMT) == S_IFBLK)){
        if (MAJOR(ip->dev) < 0 || MAJOR(ip->dev) >= NDEV || !device_inode_table[MAJOR(ip->dev)].write)
            return -ENXIO;
        return device_inode_table[MAJOR(ip->dev)].write(MINOR(ip->dev), ip, dst, n, off);
    } else
        return -EROFS;
}

struct inode* ustar_dirlookup(struct inode *dp, char *name, uint32_t *poff){
    struct superblock *sb = get_superblock(dp->mount);
    struct ustar_info *info = (struct ustar_info *)sb->fs_info;
    char *dirpath = info->entries[dp->inum].name;

    if ((dp->mode & S_IFMT) != S_IFDIR)
        panic("dirlookup not DIR");

    for (int off = 0; off < info->count; off++){
        char *epath = info->entries[off].name;

        if (strlen(dirpath) > 0){
            if (strncmp(epath, dirpath, strlen(dirpath)) != 0)
                continue;
            if (epath[strlen(dirpath)] != '/')
                continue;
            epath += strlen(dirpath) + 1;
        }

        if (namecmp(name, epath) == 0){
            // entry matches path element
            if (epath[strlen(name)] != '\0')
                continue;
            if (poff)
                *poff = off;

            return iget(dp->mount, off);
        }
    }

    return 0;
}

struct inode* ustar_ialloc(uint32_t dev, short type){
    return ERR_PTR(-EROFS); // no writing
}

// HACK: because of kalloc, this can only index ~30 files, I will
// make it use file offsets dynamically later to avoid this. Or
// perhaps simply allocate it with zeroes and make it static.
void ustar_scan(int dev, struct ustar_info *info){
    struct ustar_entry *file, *root;
    struct ustar_header *hdr;
    unsigned char *ptr = (unsigned char *)config.ramdisk_location;
    int filesize, count;

    // root entry setup
    root = &info->entries[ROOTINO];
    memset(root, 0, sizeof(*root));
    root->mode = 0755;
    root->type = S_IFDIR;
    count = ROOTINO + 1;
    while (memcmp(ptr + 257, "ustar", 5) == 0){
        if (count >= USTAR_MAX_ENTRIES)
            panic("ustar_scan: too many entries");

        hdr = (struct ustar_header *)ptr;

        if (hdr->name[0] == '\0')   // two zeroed blocks means end of archive
            break;

        file = &info->entries[count];
        strncpy(file->name, (char*)hdr->name, sizeof(file->name));
        filesize = oct2bin(hdr->size, 11);

        if (strlen(file->name) > 0 && file->name[strlen(file->name) - 1] == '/') // skip trailing /
            file->name[strlen(file->name) - 1] = '\0';
        if (file->name[0] == '.' && file->name[1] == '/') // strip leading ./
            memmove(file->name, file->name + 2, sizeof(file->name) - 2);

        // filling out the entry[count] with the ustar header
        file->size = filesize;
        file->mode = oct2bin(hdr->mode, 7);
        file->uid = oct2bin(hdr->uid, 7);
        file->gid = oct2bin(hdr->gid, 7);
        file->mtime = oct2bin(hdr->mtime, 11);
        file->type = ustar_mode_to_unix(hdr->type);
        file->dev = MKDEV(oct2bin(hdr->devmajor, 7), oct2bin(hdr->devminor, 7));
        file->data_block = ((unsigned char*)ptr - (unsigned char*)config.ramdisk_location) + USTAR_IPB;
        debug("%d: made %s %s:%s\n", count, file->name, hdr->devmajor, hdr->devminor);
        count++;
        ptr += USTAR_IPB + ((filesize + USTAR_IPB - 1) / USTAR_IPB) * USTAR_IPB;
    }
    info->count = count;
}

struct filesystem_ops ustar_inode_fops = {
    .ilock = ustar_ilock,
    .iupdate = NULL,
    .itrunc = NULL,
    .readi = ustar_readi,
    .writei = ustar_writei,
    .dirlookup = ustar_dirlookup,
    .ialloc = ustar_ialloc,
};

int ustar_read_super(int dev, struct superblock *sb){
	/*
    struct ustar_info *info = (struct ustar_info *)kalloc();
    struct multiboot_tag_module * mod = modget(MULTIBOOT_TAG_TYPE_MODULE);
    unsigned char *memdisk;

    memdisk = P2V(mod->mod_start);
    if (memdisk != 0){
        if (!memcmp(memdisk + 257, "ustar", 5)){
            ustar_scan(dev, info);
            sb->ops = &ustar_inode_fops;
            sb->fs_info = info;
            return 0;
        }
    }*/
    return -1;
}
