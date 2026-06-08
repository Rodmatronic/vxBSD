#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>

int cpu_probe(void){
    return 0;
}

void cpu_extra(void){
    tsc_init();
}
