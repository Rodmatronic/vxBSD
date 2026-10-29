#include <kernel/kernel.h>
#include <kernel/types.h>
#include <config/config.h>
#include <version.h>

char banner[] = KERN_VERSION "\n";

void cpu_startup(void){
	tty_init();
	printf(banner);
        printf("real mem = %llu (%lluM)\n", config.real_mem, config.real_mem / 1048576 + 2);
        printf("avail mem = %llu (%lluM)\n", config.avail_mem, config.avail_mem / 1048576 + 2);
}
