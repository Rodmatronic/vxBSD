// Intel 8250 serial port (UART).

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <config/config.h>
#include <kernel/errno.h>
#include <kernel/proc.h>
#include <driver/uart.h>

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
