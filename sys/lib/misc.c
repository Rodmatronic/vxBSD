#include <types.h>
#include <defs.h>
#include <config.h>
#include <utsname.h>

void arch_to_name(int arch, char * string){
    switch (arch){
        case ARCH_I386:
            strncpy(string, "i386", UTSNAME_SIZE);
            break;
        case ARCH_RISCV:
            strncpy(string, "riscv", UTSNAME_SIZE);
            break;
        default:
            strncpy(string, "(unknown)", UTSNAME_SIZE);
            break;
    }
}
