#include <kernel/param.h>
#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>
#include <kernel/reboot.h>

/*
 * (This routine is effectively copied from Linux circa 1.0. Most
 * things related to rebooting and ctrl+alt+del are!)
 *
 * This routine reboots the machine by asking the keyboard
 * controller to pulse the reset-line low. We try that for a while,
 * and if it doesn't work, we do some other stupid things.
 */

long no_idt[2] = {0, 0};

void cpu_reset(void){
    int i, j;

    sti();
    for (;;) {
        for (i=0; i<100; i++) {
            for (j = 0; j < 100000 ; j++)
                /* nothing */;
            outb(0x64,0xfe);	 /* pulse reset low */
        }
        asm("   lidt    no_idt");
        asm("   movl	$0, %esp ");
    }
    for(;;);
}

void reboot(int arg){
    if (arg&RB_NOSYNC){
        printf("sync\n");
        sync();
    }

    if (arg&RB_HALT){
        printf("\nthe operating system has halted, please press any key to reboot\n");
        getchar();
    }
    cpu_reset();
}
