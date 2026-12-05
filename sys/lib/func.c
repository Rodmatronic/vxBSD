#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/var.h>
#include <kernel/utsname.h>
#include <kernel/tty.h>
#include <kernel/proc.h>
#include <kernel/file.h>
#include <kernel/stat.h>
#include <kernel/errno.h>
#include <driver/uart.h>
#include <driver/screen.h>

uint64_t clock_now_ns(void){
	#ifdef ARCH_I386
        if (vars.clocksource == CLOCKSOURCE_TSC)
                return (rdtsc() / (vars.raw_clock_freq_hz / 1000000ULL)) * 1000ULL;
        else
	#endif
                return -ENOSYS; // no clocksource?
}

#ifdef ARCH_I386
// requires at least a pentium
void cpuid(uint32_t code, uint32_t * a, uint32_t * b, uint32_t * c, uint32_t * d){
    asm volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(code));
}
uint64_t rdtsc(void){
    uint64_t ret;
    asm volatile ( "rdtsc" : "=A"(ret));
    return ret;
}
#endif

uint32_t xorshift32(uint32_t *state){
	uint32_t x = *state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	*state = x;
	return x;
}

uint16_t reverse_uint16(uint16_t x) {
    x = ((x & 0xAAAA) >> 1) | ((x & 0x5555) << 1);
    x = ((x & 0xCCCC) >> 2) | ((x & 0x3333) << 2);
    x = ((x & 0xF0F0) >> 4) | ((x & 0x0F0F) << 4);
    x = (x >> 8) | (x << 8);
    return x;
}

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
		case 0:
			return COM1;
		case 1:
			return COM2;
		case 2:
			return COM3;
		case 3:
			return COM4;
		case 4:
			return COM5;
		case 5:
			return COM6;
		case 6:
			return COM7;
		case 7:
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

int concat(int a, int b){
	int pow = 10;
    while (b >= pow)
        pow *= 10;
    return a * pow + b;
}