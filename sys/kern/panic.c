#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>
#include <stdarg.h>
#include <kernel/tty.h>
#include <config/config.h>

int panicked = 0;

void panic(char *fmt, ...){
	va_list ap;

	cli();
	config.printf_bg = 0xaa0000;
	printf("panic: ");

	va_start(ap, fmt);
	kprintf(fmt, ap);
	va_end(ap);

	panicked=1;	// Freeze other CPUs
	for(;;);
}

