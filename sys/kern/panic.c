#include <types.h>
#include <defs.h>
#include <x86.h>
#include <stdarg.h>
#include <tty.h>

int panicked = 0;

void panic(char *fmt, ...){
	va_list ap;

	cli();
	printf("panic: ");

	va_start(ap, fmt);
	kprintf(fmt, ap);
	va_end(ap);

	panicked=1;	// Freeze other CPUs
	for(;;);
}

