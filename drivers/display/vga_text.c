#include <defs.h>
#include <types.h>
#include <x86.h>
#include <tty.h>

void vga_putc(struct tty *tty, int c){
    crt[vga_pos - 1] = (c & 0xff) | tty->ansi_sgr;
}
