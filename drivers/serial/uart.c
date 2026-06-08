// Intel 8250 serial port (UART).

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>
#include <kernel/proc.h>
#include <kernel/x86.h>
#include <driver/uart.h>
#include <kernel/errno.h>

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
		else if (uart_exists(COM2))
			highest_uart = COM2;
		else if (uart_exists(COM3))
			highest_uart = COM3;
		else if (uart_exists(COM4))
			highest_uart = COM4;
		else if (uart_exists(COM5))
			highest_uart = COM5;
		else if (uart_exists(COM6))
			highest_uart = COM6;
		else if (uart_exists(COM7))
			highest_uart = COM7;
		else if (uart_exists(COM8))
			highest_uart = COM8;
	}


	pic_enable(IRQ_COM2_4);
	pic_enable(IRQ_COM1_3);
	return 0;
}

int num_to_uart(uint16_t num){
	switch (num){
		case 1:
			return COM1;
		case 2:
			return COM2;
		case 3:
			return COM3;
		case 4:
			return COM4;
		case 5:
			return COM5;
		case 6:
			return COM6;
		case 7:
			return COM7;
		case 8:
			return COM8;
		default:
			return -ENODEV;
	}
}

void uart_extra(void){
	if (!highest_uart)
		return;
	printf(" <0x%x to 0x%x> @ %d baud", COM1, highest_uart, BAUD);
}

void uart_putc(int COM, int c){
	int i;

	//if(!uart)
	//	return;

	for(i = 0; i < 128 && !(inb(COM+5) & 0x20); i++)
		microdelay(10);

	switch(c){
		case(0x00):
			return;
		case(0x100):
		case('\b'):
		case(0x7f):
			outb(COM+0, '\b');
			outb(COM+0, ' ');
			outb(COM+0, '\b');
			return;

		case('\n'):
			outb(COM+0, '\r');
			outb(COM+0, '\n');
			return;

		case('\t'):
			for(int j = 0; j < 8; j++)
				outb(COM+0, ' ');
			return;
		}

	outb(COM+0, c & 0xff);
}

void uart_interrupt(void){
	//console_interrupt(uart_getchar);
}
