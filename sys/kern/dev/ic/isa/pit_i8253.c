/* 
 * Intel 8253/8254/82C54 Programmable Interval Timer (PIT).
 * Only used on uniprocessorsl SMP machines use the local
 * APIC timer (not currently).
 * 
 * TODO: this can be replaced by the TSC and takes up space.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>
#include <kernel/x86.h>
#include <kernel/time.h>
#include <kernel/mmu.h>
#include <kernel/proc.h>
#include <driver/module.h>

#define IO_TIMER1       0x040	   // 8253 Timer #1

// Frequency of all three count-down timers;
// (TIMER_FREQ/freq) is the appropriate count
// to generate a frequency of freq Hz.

uint16_t pit_i8253_read(void) {
	outb(0x40, 0x00);
	uint8_t lo = inb(0x40);
	uint8_t hi = inb(0x40);
	return (hi << 8) | lo;
}

int pit_i8253_probe(int minor){
	if (minor != 0)
		return PROBE_FAILED;
	return PROBE_OK; // do we really need to check? yes
}

void pit_i8253_trap(struct trapframe *tf){
	struct proc * p = myproc();
	// Up the timer
	acquire(&tickslock);
	ticks++;
	wakeup(&ticks);
	release(&tickslock);
	update_itimers();
	if (p && (tf->cs&3) == DPL_USER){
		if (p->alarmticks > 0){
			p->alarmticks--;
			if (p->alarmticks == 0){
				if ((p->sigpending = 0))
					kill(p->pid, SIGALRM);
			}
		}
	}
}

void pit_i8253_attach(int minor){
	// Interrupt 100 times/sec.
	outb(TIMER_MODE, TIMER_SEL0 | TIMER_RATEGEN | TIMER_16BIT);
	outb(IO_TIMER1, TIMER_DIV(100) % 256);
	outb(IO_TIMER1, TIMER_DIV(100) / 256);
	register_irq(IRQ_PIT, pit_i8253_trap);
}
