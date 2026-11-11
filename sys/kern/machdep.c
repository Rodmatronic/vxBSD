#include <kernel/kernel.h>
#include <kernel/var.h>
#include <version.h>

char banner[] = KERN_VERSION "\n";

#ifdef ARCH_I386

void cpu_startup(void){
	tty_init();
	printf(banner);
        printf("real mem = %llu (%lluM)\n", vars.real_mem, vars.real_mem / 1048576 + 2);
        printf("avail mem = %llu (%lluM)\n", vars.avail_mem, vars.avail_mem / 1048576 + 2);
}

#endif
