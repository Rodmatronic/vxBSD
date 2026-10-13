// Intel 8250/16450 serial

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>
#include <kernel/proc.h>
#include <kernel/x86.h>
#include <kernel/tty.h>
#include <driver/uart.h>
#include <kernel/errno.h>
#include <version.h>

static uint32_t com_ports[] = { COM1, COM2, COM3, COM4, COM5, COM6, COM7, COM8 };

int com_8250_write(struct tty * tty, int c);
void com_8250_trap(struct trapframe *tf);

int local_tty_num = 0;

int com_8250_exists(int uart){
	// Turn off the FIFO
	outb(uart+2, 0);

	// 9600 baud, 8 data bits, 1 stop bit, parity off.
	outb(uart+3, 0x80);	// Unlock divisor
	outb(uart+0, 115200/BAUD);
	outb(uart+1, 0);
	outb(uart+3, 0x03);	// Lock divisor, 8 data bits.
	outb(uart+4, 0);
	outb(uart+1, 0x01);	// Enable receive interrupts.

	// If status is 0xFF, no serial port.
	if(inb(uart+5) == 0xFF)
		return PROBE_FAILED;

	// Acknowledge pre-existing interrupt conditions;
	// enable interrupts.
	inb(uart+2);
	inb(uart+0);

	for (int c = 0; c < strlen(KERN_OSRELEASE); c++)
		outb(uart+0, KERN_OSRELEASE[c]);
	outb(uart+0, '\r');
	outb(uart+0, '\n');

	tty_register(last_free_tty, com_8250_write, com_8250_trap, BAUD);
	last_free_tty++;

	return PROBE_OK;
}

int com_8250_probe(int minor){
	if (minor >= 8)
		return PROBE_FAILED;
	if (com_8250_exists(com_ports[minor]) != PROBE_OK)
		return PROBE_FAILED;
	return PROBE_OK;
}

int com_8250_getc(void){
	uint16_t COM = num_to_uart(local_tty_num);
	int c;
	if (!(inb(COM+5) & 0x01))
		return -ENXIO;
	c = inb(COM+0);
	switch (c){
		case (0xd):
			c = 0xa;
			break;
	}
	return c;
}

void com_8250_trap(struct trapframe *tf){
	// not done
	for (int i = 0; i < 8; i++){
		local_tty_num = i;
		tty_interrupt(&ttys[i], com_8250_getc);
	}
}

void com_8250_attach(int minor){
	if (minor == 0)
		register_irq(IRQ_COM1, com_8250_trap);
	else if (minor == 1)
		register_irq(IRQ_COM2, com_8250_trap);
}

int com_8250_write(struct tty * tty, int c){
	int i;
	uint16_t COM = num_to_uart(tty->num);

	for(i = 0; i < 128 && !(inb(COM+5) & 0x20); i++)
		microdelay(10);
	switch(c){
		case(0x00):
			return 0;
		case(0x100):
		case('\b'):
		case(0x7f):
			outb(COM+0, '\b');
			outb(COM+0, ' ');
			outb(COM+0, '\b');
			return 0;

		case('\n'):
			outb(COM+0, '\r');
			outb(COM+0, '\n');
			return 0;

		case('\t'):
			for(int j = 0; j < 8; j++)
				outb(COM+0, ' ');
			return 0;
		}

	outb(COM+0, c & 0xff);
	return 0;
}
