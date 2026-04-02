// Intel 8250 serial port (UART).

#include <types.h>
#include <defs.h>
#include <param.h>
#include <traps.h>
#include <spinlock.h>
#include <sleeplock.h>
#include <fs.h>
#include <file.h>
#include <mmu.h>
#include <proc.h>
#include <x86.h>

#define COM1	0x3f8
#define COM2 	0x2F8
#define COM3 	0x3E8
#define COM4 	0x2E8
#define COM5 	0x5F8
#define COM6 	0x4F8
#define COM7 	0x5E8
#define COM8 	0x4E8
#define BAUD	9600

int uart_debug = 0;
int highest_uart = 0;

int uart_exists(int uart){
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
	if(inb(uart+5) == 0xFF) {
		return -1;
	}

	// Acknowledge pre-existing interrupt conditions;
	// enable interrupts.
	inb(uart+2);
	inb(uart+0);

	return 0;
}

int uart_probe(void){
	int i;

	for (i = 1; i < 8; i++){
		if (uart_exists(COM1))
			highest_uart = COM1;
		if (uart_exists(COM2))
			highest_uart = COM2;
		if (uart_exists(COM3))
			highest_uart = COM3;
		if (uart_exists(COM4))
			highest_uart = COM4;
		if (uart_exists(COM5))
			highest_uart = COM5;
		if (uart_exists(COM6))
			highest_uart = COM6;
		if (uart_exists(COM7))
			highest_uart = COM7;
		if (uart_exists(COM8))
			highest_uart = COM8;
	}

	pic_enable(IRQ_COM1);
	return 0;
}

void uart_extra(void){
	if (!highest_uart)
		return;
	printf(" <0x%x to 0x%x> @ %d baud", COM1, highest_uart, BAUD);
}

void uart_putc(int c){
	int i;

	//if(!uart)
	//	return;

	for(i = 0; i < 128 && !(inb(COM1+5) & 0x20); i++)
		microdelay(10);

	switch(c){
		case(0x00):
			return;
		case(0x100):
		case('\b'):
		case(0x7f):
			outb(COM1+0, '\b');
			outb(COM1+0, ' ');
			outb(COM1+0, '\b');
			return;

		case('\n'):
			outb(COM1+0, '\r');
			outb(COM1+0, '\n');
			return;

		case('\t'):
			for(int j = 0; j < 8; j++)
				outb(COM1+0, ' ');
			return;
		}

	outb(COM1+0, c & 0xff);
}

void uart_interrupt(void){
	//console_interrupt(uart_getchar);
}

int uart_write(struct inode *ip, char *src, int n, uint32_t off){
	int i;

	for(i = 0; i < n; i++){
		uart_putc(src[i]);
	}

	return n;
}
