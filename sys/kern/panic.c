#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>
#include <stdarg.h>
#include <config/config.h>

void panic(char *fmt, ...){
	va_list ap;

	cli();
	config.printf_bg = 0xaa0000;
	printf("panic: ");

	va_start(ap, fmt);
	kprintf(fmt, ap);
	va_end(ap);

	config.panicked = true;
	for(;;);
}

