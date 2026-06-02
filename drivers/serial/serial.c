// Intel 8250 serial port (UART).

#include <types.h>
#include <defs.h>
#include <config.h>
#include <errno.h>
#include <proc.h>
#include <uart.h>

// TODO
int serial_read(int minor, struct inode *ip, char *dst, int n, uint32_t off){
    switch (minor){
        default:
            return -ENXIO;
    }
}

int serial_write(int minor, struct inode *ip, char *src, int n, uint32_t off){
    struct proc * p = myproc();
    int com = num_to_uart(minor);
    for (int i = 0; i < n; i++){
        if (p->sigpending)
            break;
        uart_putc(com, src[i]);
    }
    return n;
}
