#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/tty.h>
#include <driver/uart.h>
#include <kernel/x86.h>
#include <config/config.h>

#define TO_CONSOLE 0

int where_char = 0;

// just put it to com1
void debug_putc(int c){
	int i;

        for(i = 0; i < 128 && !(inb(COM1+5) & 0x20); i++)
                microdelay(10);

        switch(c){
                case(0x00):
                        return;
                case(0x100):
                case('\b'):
                case(0x7f):
                        outb(COM1+0, '\b');
                        outb(COM1+0, ' ');
                        outb(COM1+0, '\b');
                        return;

                case('\n'):
                        outb(COM1+0, '\r');
                        outb(COM1+0, '\n');
                        return;

                case('\t'):
                        for(int j = 0; j < 8; j++)
                                outb(COM1+0, ' ');
                        return;
                }

        outb(COM1+0, c & 0xff);
}

void lib_putchar(int c){
	struct tty * tty;
	int old_bg, old_fg;
	tty = &ttys[config.active_tty];
	if (where_char > 0){
		debug_putc(c);
	} else {
		old_fg = tty->wscons.fg, old_bg = tty->wscons.bg;
		tty->wscons.bg = config.printf_bg, tty->wscons.fg = config.printf_fg;
		tty_putc(tty, c);
		tty->wscons.fg = old_fg, tty->wscons.bg = old_bg;
	}
}

/* This is the same as normal printf, but uses va_args. */
void kprintf(const char *format, va_list args){
        int c;
        char buf[21];

        while ((c = *format++) != 0){
                if (c != '%')
                        lib_putchar(c);
                else {
                        char *p, *p2;
                        int pad0 = 0, pad = 0, is_long = 0;

                        c = *format++;
                        if (c == '0'){
                                pad0 = 1;
                                c = *format++;
                        }

                        if (c >= '0' && c <= '9'){
                                pad = c - '0';
                                c = *format++;
                        }

                        if (c == 'l'){
                                is_long = 1;
                                c = *format++;
                                if (c == 'l'){
                                        is_long = 2;
                                        c = *format++;
                                }
                        }

                        switch (c){
                                case 'u':
                                case 'd':
                                case 'x':
                                        if (is_long == 2)
                                                itoa(buf, c, va_arg(args, long long));
                                        else if (is_long == 1)
                                                itoa(buf, c, va_arg(args, long));
                                        else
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
                                                lib_putchar(pad0 ? '0' : ' ');
                                        while (*p)
                                                lib_putchar(*p++);
                                        break;

                                default:
                                        lib_putchar(va_arg(args, int));
                                        break;
                        }
                }
        }
}

// text to debug uart
void debug(const char * fmt, ...){
        if (config.diagnostic == true){
                va_list args;

                where_char = config.debug_port;
                va_start(args, fmt);
                kprintf(fmt, args);
                va_end(args);
        }
}

void printf(const char *fmt, ...){
        va_list args;
        /* HACK: commented so panic doesn't implode */
//        int tty_num = config.active_tty;

//        acquire(&ttys[tty_num].lock);

        where_char = TO_CONSOLE;
        va_start(args, fmt);
        kprintf(fmt, args); // print the message
        va_end(args);

//        release(&ttys[tty_num].lock);
}
