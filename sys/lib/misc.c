#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <kernel/utsname.h>
#include <kernel/tty.h>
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
