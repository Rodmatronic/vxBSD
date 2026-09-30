/*
 * Kernel traps
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/x86.h>
#include <kernel/traps.h>
#include <kernel/spinlock.h>
#include <kernel/syscall.h>
#include <config/config.h>
#include <kernel/tty.h>

// Interrupt descriptor table (shared by all CPUs).
struct gatedesc idt[256];
extern unsigned int vectors[];	// in vectors.S: array of 256 entry pointers
struct spinlock tickslock;
unsigned int ticks;

const char* exceptions[] = {
	"Division Error",			// 0
	"Debug",				// 1
	"Non-maskable Interrupt",		// 2
	"Breakpoint",				// 3
	"Overflow",				// 4
	"Bound Range Exceeded",			// 5
	"Invalid Opcode",			// 6
	"Device Not Available",			// 7
	"Double Fault",				// 8
	"Coprocessor Segment Overrun",		// 9
	"Invalid TSS",				// 10
	"Segment Not Present",			// 11
	"Stack-Segment Fault",			// 12
	"General Protection Fault",		// 13
	"Page Fault",				// 14
	"Reserved",				// 15
	"x87 Floating-Point Exception",		// 16
	"Alignment Check",			// 17
	"Machine Check",			// 18
	"SIMD Floating-Point Exception",	// 19
	"Virtualization Exception",		// 20
	"Control Protection Exception",		// 21
	"Reserved",				// 22
	"Reserved",				// 23
	"Reserved",				// 24
	"Reserved",				// 25
	"Reserved",				// 26
	"Reserved",				// 27
	"Hypervisor Injection Exception",	// 28
	"VMM Communication Exception",		// 29
	"Security Exception",			// 30
	"Reserved"				// 31
};

void trap_init(void){
	int i;

	for (i = 0; i < 256; i++)
		SETGATE(idt[i], 0, SEG_KCODE<<3, vectors[i], 0);

	SETGATE(idt[T_SYSCALL], 1, SEG_KCODE<<3, vectors[T_SYSCALL], DPL_USER);
	initlock(&tickslock, "time");
}

void idt_init(void){
	lidt(idt, sizeof(idt));
}

void interrupt_eoi(void){
	outb(0x20, 0x20);	// End-Of-Interrupt command
	outb(0xA0, 0x20);	// End-Of-Interrupt to slave
}

void trap(struct trapframe *tf){
	struct proc *p = myproc();

	if (tf->trapno == T_SYSCALL){	// Syscall
		if (p->killed)
			exit(0);
		p->tf = tf;
		p->sigreturn = 0;

		if (config.diagnostic == true)
			cli();

		syscall();

		if (config.diagnostic == true)
			sti();

		if (p->killed)
			exit(0);
		if (!p->sigreturn)
			dosignal();
		return;
	}

	switch(tf->trapno){
	case T_IRQ0 + IRQ_PIT: // Timer increment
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
		break;
	case T_IRQ0 + IRQ_IDE:
		ide_interrupt();
		break;
	case T_IRQ0 + IRQ_IDE+1:
		// Bochs generates spurious IDE1 interrupts.
		break;
	case T_IRQ0 + IRQ_KBD:
		pckbd_interrupt(SYSTEM_CONSOLE_TTY);
		break;
	case T_IRQ0 + IRQ_MOUSE:
		pcmouse_interrupt();
		break;
	case T_IRQ0 + IRQ_COM2:
		//uart_interrupt_2();
		break;
	case T_IRQ0 + IRQ_COM1:
		//uart_interrupt_1_3();
		break;
	case T_IRQ0 + 7:
	case T_IRQ0 + IRQ_SPURIOUS:
		printf("warning: spurious interrupt at 0x%x:0x%x\n", tf->cs, tf->eip);
		break;

	default:
		if (p == 0 || (tf->cs&3) == 0){
			// In kernel, it must be our mistake.
			config.printf_bg = 0xaa0000;
			printf("unexpected hardware trap %d [eip=0x%x][cr2=0x%x]\n", tf->trapno, tf->eip, rcr2());
			if (exceptions[tf->trapno]!= 0)
				panic("%s", exceptions[tf->trapno]);
			else
				panic("trap");	// avoid printing (null)
		}
		// In user space, assume process misbehaved.
		debug("%s[%d]: %s[%d] ip:0x%x sp:0x%x cr2:0x%x err:0x%x\n", p->name, p->pid, exceptions[p->tf->trapno], p->tf->trapno, tf->eip, p->tf->esp, rcr2(), p->tf->err);
		p->sigpending |= (1 << SIGSEGV);
		dosignal();
	}
	interrupt_eoi();

	// Force process exit if it has been killed and is in user space.
	// (If it is still executing in the kernel, let it keep running
	// until it gets to the regular system call return.)
	if (p && p->killed && (tf->cs&3) == DPL_USER)
		exit(0);
	// Force process to give up CPU on clock tick.
	// If interrupts were on while locks held, would need to check nlock.
	if (p && p->state == RUNNING)
		yield();

	// Check if the process has been killed since we yielded
	if (p && p->killed && (tf->cs&3) == DPL_USER)
		exit(0);
}
