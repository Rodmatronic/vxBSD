#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>
#include <stdarg.h>
#include <kernel/var.h>

void panic(char *fmt, ...){
	va_list ap;

#if ARCH == ARCH_X86
	cli();
#endif
	vars.panicked = true;
	printf("panic: ");

	va_start(ap, fmt);
	kprintf(fmt, ap);
	va_end(ap);

	for(;;);
}

