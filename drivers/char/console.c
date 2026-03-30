// Console input and output.
// Input is from the keyboard or serial port.
// Output is written to the screen and serial port.

#include <types.h>
#include <defs.h>
#include <param.h>
#include <traps.h>
#include <spinlock.h>
#include <sleeplock.h>
#include <fs.h>
#include <file.h>
#include <memlayout.h>
#include <mmu.h>
#include <proc.h>
#include <x86.h>
#include <tty.h>
#include <stdarg.h>
#include <signal.h>
#include <config.h>
#include <termios.h>

struct {
	char buf[INPUT_BUF];
	uint32_t r;	// Read index
	uint32_t w;	// Write index
	uint32_t e;	// Edit index
} input;

int current_color = 0x0700;
struct cons cons;
int x, y, pos = 0;
unsigned short *crt = (ushort*)P2V(0xb8000);	// CGA memory

void cgaputc(int c){
	int rflag = 0;

	// Cursor position: col + 80*row.
	outb(CRTPORT, 14);
	pos = inb(CRTPORT+1) << 8;
	outb(CRTPORT, 15);
	pos |= inb(CRTPORT+1);

	int spaces = 8 - (pos % 8);

	switch(c) {
		case('\n'):
			pos += 80 - pos%80;
			break;

		case('\r'):
			pos -= pos % 80;
			rflag = 1;
			break;

		case(BACKSPACE):
			if (pos > 0) -- pos;
			break;

	case('\t'):
		for (int i = 0; i < spaces; i++){
			crt[pos++] = ' ' | current_color;
			if ((pos/80) >= 25){
				memmove(crt, crt+80, sizeof(crt[0])*24*80);
				pos -= 80;
				memset(crt+pos, 0, sizeof(crt[0])*(25*80 - pos));
			}
		}
		break;

	default:
		if ((c == 0x00))
			break;
		if ((c & 0xff) < 0x20){
			crt[pos++] = '^' | current_color;
			crt[pos++] = ((c & 0xff) + '@') | current_color;
		}else{
			crt[pos++] = (c & 0xff) | current_color;
		}
		break;
	}

	if ((pos/80) >= 25){	// Scroll up.
		memmove(crt, crt+80, sizeof(crt[0])*24*80);
		pos -= 80;
		memset(crt+pos, 0, sizeof(crt[0])*(25*80 - pos));
	}

	outb(CRTPORT, 14);
	outb(CRTPORT+1, pos>>8);
	outb(CRTPORT, 15);
	outb(CRTPORT+1, pos);
	if (!rflag)
		crt[pos] = ' ' | 0x0700;
}

void console_putchar(int c){
	int sgr;
	if (panicked){
		cli();
		for (;;);
	}

	if (uart_debug){	// this is for the serial debug line, don't print to vga
		uart_putc(c);
		return;
	}

	sgr = ttys[active_tty].ansi_sgr;
	ttys[active_tty].ansi_sgr = 0x1F00;
	tty_putc(&ttys[active_tty], c);
	ttys[active_tty].ansi_sgr = sgr;
}
