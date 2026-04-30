#include <types.h>
#include <defs.h>
#include <traps.h>

int cpu_probe(void){
    return 0;
}

void cpu_extra(void){
    tsc_init();
}
