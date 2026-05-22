#ifndef _TTY_H
#define _TTY_H

#include <spinlock.h>
#include <termios.h>
#include <param.h>
#include <types.h>
#include <screen.h>
#include <term8x16.h>

#define INPUT_BUF 128
#define C(x)	((x)-'@')	// Control-x
#define BACKSPACE 0x100
#define CRTPORT 0x3d4

extern unsigned short *crt;
extern unsigned int vga_pos;
extern int wrap_pending;

struct cons {
	struct spinlock lock;
	int locking;
};

struct winsize {
	unsigned short ws_row;
	unsigned short ws_col;
	unsigned short ws_xpixel;
	unsigned short ws_ypixel;
};

struct tty {
	int num;	// TTY minor number
	int pgrp;	// TTY program group
	int attached_console;	// VGA or PTY (unused for now)
	struct termios termios;	// TTY specific termios struct
	struct spinlock lock;	// TTY lock
	char buffer[0x3FFF];	// Buffer for text
	int head;	// Where in the buffer are we?

	enum {
		ANSI_NORMAL,
		ANSI_ESCAPE,
		ANSI_BRACKET,
		ANSI_PARAM
	} ansi_state;

	struct winsize winsize;
	int ansi_params[8];
	int ansi_param_count;
	int ansi_private;
	uint32_t ansi_bg;	// background of a character cell (hex)
	uint32_t ansi_fg;	// foreground of a character cell (hex)
	bool ansi_cursor_enabled;
	unsigned char vc_mode;	// text or graphics?
	char input_buf[INPUT_BUF];
	uint32_t input_r;	// Read index
	uint32_t input_w;	// Write index
	uint32_t input_e;	// Edit index
	uint32_t x, y, old_x, old_y;

	// I'm sure someone much smarter than me can figure out a solution to
	// a software cursor without a buffer for on-screen text, but I am not
	// that smart
	uint8_t screen_chars[SCREEN_WIDTH / FONT_WIDTH * SCREEN_HEIGHT / FONT_HEIGHT];
	//uint8_t screen_colours[SCREEN_WIDTH / FONT_WIDTH * SCREEN_HEIGHT / FONT_HEIGHT];
};

extern int active_tty;	// active TTY getting all the attention (keyboard)
extern struct tty ttys[NTTYS];	// TTY index

#endif
