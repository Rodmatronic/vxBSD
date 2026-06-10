#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <kernel/utsname.h>
#include <kernel/tty.h>
#include <driver/screen.h>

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
