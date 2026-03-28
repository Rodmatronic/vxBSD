#include <types.h>
#include <defs.h>
#include <param.h>
#include <traps.h>
#include <spinlock.h>
#include <sleeplock.h>
#include <fs.h>
#include <file.h>
#include <memlayout.h>
#include <mmu.h>
#include <proc.h>
#include <x86.h>
#include <tty.h>
#include <stdarg.h>
#include <signal.h>
#include <config.h>
#include <termios.h>

extern struct cons cons;

/* This is the same as normal printf, but uses va_args. */
void kprintf(const char *format, va_list args){
        int c;
        char buf[20];

        while ((c = *format++) != 0){
                if (c != '%')
                        console_putchar(c);
                else {
                        char *p, *p2;
                        int pad0 = 0, pad = 0;

                        c = *format++;
                        if (c == '0'){
                                pad0 = 1;
                                c = *format++;
                        }

                        if (c >= '0' && c <= '9'){
                                pad = c - '0';
                                c = *format++;
                        }

                        switch (c){
                                case 'd':
                                case 'u':
                                case 'x':
                                        itoa(buf, c, va_arg(args, int));
                                        p = buf;
                                        goto string;

                                case 's':
                                        p = va_arg(args, char*);
                                        if (!p)
                                                p = "(null)";

                                string:
                                        for (p2 = p; *p2; p2++);
                                        for (; p2 < p + pad; p2++)
                                                console_putchar(pad0 ? '0' : ' ');
                                        while (*p)
                                                console_putchar(*p++);
                                        break;

                                default:
                                        console_putchar(va_arg(args, int));
                                        break;
                        }
                }
        }
}

void printf(const char *fmt, ...){
        int locking;
        va_list args;

        locking = cons.locking;
        if (locking)
                acquire(&cons.lock);

        va_start(args, fmt);
        kprintf(fmt, args); // print the message
        va_end(args);

        if (locking)
                release(&cons.lock);
}

