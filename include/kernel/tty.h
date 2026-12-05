#ifndef _TTY_H
#define _TTY_H

#include <kernel/spinlock.h>
#include <kernel/termios.h>
#include <kernel/param.h>
#include <kernel/x86.h>
#include <kernel/types.h>
#include <driver/screen.h>
#include <fonts/font.h>

#define INPUT_BUF 64
#define C(x)	((x)-'@')	// Control-x
#define BACKSPACE 0x100

#define WSCONS_OFFSET 9
#define SYSTEM_CONSOLE_TTY NTTYS-WSCONS_OFFSET
#define CURRENT_TTY NTTYS // last entry
#define WSCONS_INT_COUNT 3

struct winsize {
	unsigned short ws_row;
	unsigned short ws_col;
	unsigned short ws_xpixel;
	unsigned short ws_ypixel;
};

// parameters for workstation consoles
#define WSCONS_CURSOR 0
struct tty_wscons {
	int x, y;	// position
	int cursor_x, cursor_y;
	int fg, bg;	// colour
	char escape_begin, escape_argument, escape_arg_int[WSCONS_INT_COUNT];
	int escape_int_index;
};

// structure for fake and real ttys
struct tty {
	char configured; // are we set up??
	char input_buf[INPUT_BUF];
	char num; // TTY minor number
	int32_t pgrp; // TTY program group
	uint32_t input_r; // Read index
	uint32_t input_w; // Write index
	uint32_t input_e; // Edit index
	struct termios termios;	// TTY specific termios struct
	struct spinlock lock; // TTY lock
	struct winsize winsize;
	struct tty_wscons wscons;
	int (*write)(struct tty *tty, int c); // device-specific write
	void (*intr)(struct trapframe *tf); // device interrupt on keypress
};

// TTY indicies
extern struct tty ttys[NTTYS];

void tty_register(int num, int (*write)(struct tty *tty, int c), void (*intr)(struct trapframe *tf), int baud);
void tty_interrupt(struct tty * tty, int (*getc)(void));

#endif
