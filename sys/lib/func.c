#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <kernel/utsname.h>
#include <kernel/tty.h>
#include <kernel/proc.h>
#include <kernel/file.h>
#include <kernel/stat.h>
#include <kernel/errno.h>
#include <driver/uart.h>
#include <driver/screen.h>

int oct2bin(unsigned char *str, int size) {
    int n = 0;
    unsigned char *c = str;
    while (size-- > 0) {
        n *= 8;
        n += *c - '0';
        c++;
    }
    return n;
}

void arch_to_name(int arch, char * string){
    switch (arch){
        case ARCH_I386:
            strncpy(string, "i386", UTSNAME_SIZE);
            break;
        case ARCH_RISCV:
            strncpy(string, "riscv", UTSNAME_SIZE);
            break;
        default:
            strncpy(string, "(unknown)", UTSNAME_SIZE);
            break;
    }
}

void image_blit(int image[], int x, int y, uint32_t width, uint32_t height){
    int i = 0;

    if (y == -1){
        struct tty * tty = &ttys[config.active_tty];
        y = tty->y;
    }
    for (int imgy = 0; imgy < height; imgy++){
        for (int imgx = 0; imgx < width; imgx++){
            if (image[i] != 0x000000)
                put_pixel(x + imgx, y + imgy, image[i]);
            i++;
        }
    }
}

int readable(struct inode *ip){
    struct proc *p = myproc();
    if (p->euid == 0) // root can read
        return 1;
    if (p->euid == ip->uid) // if we are the owner, can we read?
        return (ip->mode & S_IRUSR) != 0;
    if (p->egid == ip->gid)
        return (ip->mode & S_IRGRP) != 0; // ^
    for (int i = 0; i < NGROUPS; i++)
        if (p->groups[i] == ip->gid) // does our group have access?
            return (ip->mode & S_IRGRP) != 0;
    return ((ip->mode & S_IROTH) != 0); // not owner, can we read?
}

int writeable(struct inode *ip){
    struct proc *p = myproc();
    if (p->euid == 0) // root can write
        return 1;
    if (p->euid == ip->uid) // if we are the owner, can we write?
        return (ip->mode & S_IWUSR) != 0;
    if (p->egid == ip->gid)
        return (ip->mode & S_IWGRP) != 0; // ^
    for (int i = 0; i < NGROUPS; i++)
        if (p->groups[i] == ip->gid) // does our group have access?
            return (ip->mode & S_IWGRP) != 0;
    return ((ip->mode & S_IWOTH) != 0); // not owner, can we write?
}

int num_to_uart(uint16_t num){
	switch (num){
		case 1:
			return COM1;
		case 2:
			return COM2;
		case 3:
			return COM3;
		case 4:
			return COM4;
		case 5:
			return COM5;
		case 6:
			return COM6;
		case 7:
			return COM7;
		case 8:
			return COM8;
		default:
			return -ENODEV;
	}
}

// TODO: Add me!
void
microdelay(int us)
{
}
