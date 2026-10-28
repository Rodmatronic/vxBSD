#ifndef _TTY_H
#define _TTY_H

#include <kernel/spinlock.h>
#include <kernel/termios.h>
#include <kernel/param.h>
#include <kernel/types.h>
#include <driver/screen.h>
#include <fonts/8x16.h>

#define INPUT_BUF 64
#define C(x)	((x)-'@')	// Control-x
#define BACKSPACE 0x100

#define WSCONS_OFFSET 9
#define SYSTEM_CONSOLE_TTY NTTYS-WSCONS_OFFSET
#define CURRENT_TTY NTTYS // last entry

extern int last_free_tty;

void tty_register(int num, int (*write)(struct tty *tty, int c), void (*intr)(struct trapframe *tf), int baud);
void tty_interrupt(struct tty * tty, int (*getc)(void));

struct winsize {
	unsigned short ws_row;
	unsigned short ws_col;
	unsigned short ws_xpixel;
	unsigned short ws_ypixel;
};

// parameters for workstation consoles
#define WSCONS_CURSOR 255
struct tty_emul {
	int x, y;	// position
	int cursor_x, cursor_y;
	int fg, bg;	// colour
};

// structure for fake and real ttys
struct tty {
	char configured;	// are we set up??
	uint8_t num;	// TTY minor number
	int pgrp;	// TTY program group
	struct termios termios;	// TTY specific termios struct
	struct spinlock lock;	// TTY lock
	struct winsize winsize;
	char input_buf[INPUT_BUF];
	uint32_t input_r;	// Read index
	uint32_t input_w;	// Write index
	uint32_t input_e;	// Edit index

	struct tty_emul emul;
	int (*write)(struct tty *tty, int c);	// device-specific write
	void (*intr)(struct trapframe *tf);	// device interrupt on keypress
};

// TTY indicies
extern struct tty ttys[NTTYS];

#endif
