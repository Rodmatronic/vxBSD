/*
 * TTY devices
 */

#include <types.h>
#include <defs.h>
#include <file.h>
#include <fs.h>
#include <memlayout.h>
#include <proc.h>
#include <x86.h>
#include <tty.h>
#include <config.h>
#include <errno.h>
#include <term8x16.h>
#include <screen.h>
#include <fcntl.h>

int active_tty = 1;	// default tty of 1
struct tty ttys[NTTYS];

struct termios default_termios = {
	.c_iflag = ICRNL | IXON,
	.c_oflag = OPOST | ONLCR,
	.c_cflag = CS8 | CREAD | CLOCAL,
	.c_lflag = ECHO | ECHOE | ECHOK | ICANON | ISIG | IEXTEN,
	.c_line = 0,
	.c_cc = {
		[VINTR]	= 0x03,  // ^C
		[VQUIT]	= 0x1C,  // backslash
		[VERASE]   = 0x7F,  // DEL
		[VKILL]	= 0x15,  // ^U
		[VEOF]	 = 0x04,  // ^D
		[VTIME]	= 0,
		[VMIN]	 = 1,
		[VSTART]   = 0x11,  // ^Q
		[VSTOP]	= 0x13,  // ^S
		[VSUSP]	= 0x1A,  // ^Z
		[VEOL]	 = 0,
		[VREPRINT] = 0x12,  // ^R
		[VDISCARD] = 0x0F,  // ^O
		[VWERASE]  = 0x17,  // ^W
		[VLNEXT]   = 0x16,  // ^V
		[VEOL2]	= 0,
	},
	.__c_ispeed = B38400,
	.__c_ospeed = B38400,
};

/*
 * Keypress on a tty
 */
void tty_interrupt(int (*getc)(void)){
	int c;
	struct tty *tty;
	int ttynum = active_tty;

	if (ttynum < 0 || ttynum >= NTTYS)
		return;

	tty = &ttys[ttynum];
	while ((c = getc()) >= 0){
		if (c >= 0xE100 && c <= 0xE103){	// convert KBD arrows to ANSI arrows
			char arrow_seq[3];
			arrow_seq[0] = '\033';	// ESC
			arrow_seq[1] = '[';
			switch(c){
				case 0xE100: arrow_seq[2] = 'A'; break;	// Up
				case 0xE101: arrow_seq[2] = 'B'; break;	// Down
				case 0xE102: arrow_seq[2] = 'D'; break;	// Left
				case 0xE103: arrow_seq[2] = 'C'; break;	// Right
			}

			for (int i = 0; i < 3; i++){
				if (tty->input_e - tty->input_r >= INPUT_BUF)	// buffer full
					continue;
				tty->input_buf[tty->input_e++ % INPUT_BUF] = arrow_seq[i];

				// arrows are special guys, echo them
				if (tty->termios.c_lflag & ECHO)
					if (tty->attached_console)
						tty_putc(tty, arrow_seq[i]);
			}

			if (!(tty->termios.c_lflag & ICANON) || tty->input_e == tty->input_r+INPUT_BUF){
				tty->input_w = tty->input_e;
				wakeup(&tty->input_r);
			}
			continue;
		}

		switch(c){
		case C('U'):	// Kill line.
			while (tty->input_e != tty->input_w && tty->input_buf[(tty->input_e-1) % INPUT_BUF] != '\n'){
				tty->input_e--;
				if (tty->attached_console)
					tty_putc(tty, BACKSPACE);
			}
			break;
		case C('C'):	// Interrupt (SIGINT)
			debug("INTERRUPT: tty->pgrp %d\n", tty->pgrp);
			if (tty->termios.c_lflag & ISIG) {
				if (tty->pgrp > 0)
					kill_pgrp(tty->pgrp, SIGINT);
				if (tty->termios.c_lflag & ECHO)
					if (tty->attached_console)
						tty_putc(tty, c);
				// Discard input line
				tty->input_e = tty->input_w = tty->input_r;
			}
			break;
		case C('Z'):	// Suspend (SIGTSTP)
			debug("STOP: tty->pgrp %d\n", tty->pgrp);
			if (tty->termios.c_lflag & ISIG) {
				if (tty->pgrp > 0)
					kill_pgrp(tty->pgrp, SIGTSTP);
				if (tty->termios.c_lflag & ECHO)
					if (tty->attached_console)
						tty_putc(tty, c);
				// Discard input line
				tty->input_e = tty->input_w = tty->input_r;
			}
			break;
		case C('\\'):	// Kill (SIGQUIT)
			debug("QUIT: tty->pgrp %d\n", tty->pgrp);
			if (tty->termios.c_lflag & ISIG) {
				if (tty->pgrp > 0)
					kill_pgrp(tty->pgrp, SIGQUIT);
				if (tty->termios.c_lflag & ECHO)
					if (tty->attached_console)
						tty_putc(tty, c);
				// Discard input line
				tty->input_e = tty->input_w = tty->input_r;
			}
			break;
		case C('H'): case '\x7f':	// Backspace
			if (tty->termios.c_lflag & ICANON){
				if (tty->input_e != tty->input_w){
					tty->input_e--;
					if (tty->termios.c_lflag & ECHO){
						if ((tty->input_buf[tty->input_e % INPUT_BUF] & 0xff) < 0x20){
							if (tty->attached_console){
								tty_putc(tty, BACKSPACE);
								tty_putc(tty, BACKSPACE);
							}
						} else {
							if (tty->attached_console)
								tty_putc(tty, BACKSPACE);
						}
					}
				}
			} else {
				goto normalchar;
				break;
			}
			break;
		default:
		normalchar:
			if (c != 0 && tty->input_e-tty->input_r < INPUT_BUF){
				tty->input_buf[tty->input_e++ % INPUT_BUF] = c;
				if (tty->termios.c_lflag & ECHO)
					if (tty->attached_console)
						tty_putc(tty, c);
				if (!(tty->termios.c_lflag & ICANON) || c == '\n' || c == C('D') || tty->input_e == tty->input_r+INPUT_BUF){
					tty->input_w = tty->input_e;
					wakeup(&tty->input_r);
				}
			}
			break;
		}
	}
}

/*
 * Switch over the context to another virtual TTY
 */
/*
 * TODO: finish me!
 */
int change_tty(int num){
	if (num > NTTYS - 1)	// very important
		return -EINVAL;
	if (num <= -1)
		return -ENOTTY;

	struct tty *new = &ttys[num];

	vesa_clear_screen(0x000000);
	active_tty = num;

	int i = 0;
	for (int y = 0; y <= SCREEN_HEIGHT; y+=FONT_HEIGHT){
		for (int x = 0; x <= SCREEN_WIDTH; x+=FONT_WIDTH){
			vesa_putc(x, y, new->screen_chars[i], 0xaaaaaa, 0x000000);
			i++;
		}
		i--;
	}
	return 0;
}

// get a character from tty's screen buffer
uint8_t tty_screen_get(struct tty *tty, uint32_t x, uint32_t y){
	return tty->screen_chars[(y / FONT_HEIGHT) * SCREEN_COLS + (x / FONT_WIDTH)];
}

// dual-purpose: write to screen on tty and vesa
void tty_screen_set(struct tty *tty, uint32_t x, uint32_t y, uint8_t c, uint32_t fg, uint32_t bg){
	tty->screen_chars[(y / FONT_HEIGHT) * SCREEN_COLS + (x / FONT_WIDTH)] = c;
	if (on_display(tty))
		vesa_putc(x, y, c, tty->ansi_fg, tty->ansi_bg);
}

// add to the TTY log
void tty_add(struct tty *tty, int c){
	if (tty->head <= 0x3FFF){
		tty->buffer[tty->head] = c;
		tty->head++;
	} else {
		memset(tty->buffer, 0, sizeof(tty->buffer));
		tty->head = 0;
	}
}

/*
 * Output to the TTY or VGA console if available.
 */
void tty_putc(struct tty *tty, int c){
	switch(c) {
	case('\n'):	// newline
		if (on_display(tty)){
			tty->x = 0;
			tty->y += FONT_HEIGHT;
		}
		tty_add(tty, c);
		break;
	case('\r'):	// carriage return
		if (on_display(tty)){
			tty->x = 0;
		}
		tty_add(tty, c);
		break;
	case(BACKSPACE):	// backspace if not handled
		if (on_display(tty)){
			tty->x-=FONT_WIDTH;
			tty_screen_set(tty, tty->x, tty->y, ' ', tty->ansi_fg, tty->ansi_bg);
		}
		tty_add(tty, c);
		break;
	case 0x08:	// ^H
	case 0x7f:	// DEL
		if (on_display(tty)){
			if (tty->x != 0)
				tty->x-=FONT_WIDTH;
		}
		tty_add(tty, c);
		break;
	case 0x0F:	// ^O
	case 0x07:	// ^G BEL
		tty_add(tty, c);
		break;
	default:
		// UTF-8
		if ((c & 0xFF) >= 0xC0) { // first byte of a unicode character
			c = 0xFE;
		}
		if ((c & 0xFF) >= 0x80 && (c & 0xFF) < 0xC0) { // trailing characters
			break;
		}

		if ((c == 0x00))
			break;
		if ((c & 0xff) < 0x20){	// special characters
			tty_add(tty, '^');
			tty_add(tty, ((c & 0xff) + '@'));
			if (tty->attached_console && tty->num == active_tty){
				tty_screen_set(tty, tty->x, tty->y, '^', tty->ansi_fg, tty->ansi_bg);
				tty->x+=FONT_WIDTH;
				tty_screen_set(tty, tty->x, tty->y, ((c & 0xff) + '@'), tty->ansi_fg, tty->ansi_bg);
				tty->x+=FONT_WIDTH;
			}
		} else {	// normal characters
			tty_add(tty, c);
			if (on_display(tty)){
				if ((tty->x > SCREEN_WIDTH)){
					tty->x = 0;
					tty->y += FONT_HEIGHT;
				}
			}

			if (on_display(tty)){
				tty_screen_set(tty, tty->x, tty->y, c, tty->ansi_fg, tty->ansi_bg);
				tty->x+=FONT_WIDTH;
			}
		}
		break;
	}

	// scroll the screen!
	if (on_display(tty)){
		if (tty->y >= SCREEN_HEIGHT){
			vesa_scroll_up(1);
			memmove(tty->screen_chars, tty->screen_chars + SCREEN_COLS, (SCREEN_ROWS - 1) * SCREEN_COLS);	// push tty screen up
			memset(tty->screen_chars + (SCREEN_ROWS - 1) * SCREEN_COLS, 0, SCREEN_COLS);	// last row of tty screen
			tty->y = SCREEN_HEIGHT - FONT_HEIGHT;
			if (tty->old_y >= FONT_HEIGHT)
				tty->old_y -= FONT_HEIGHT;
		}
		if (tty->ansi_cursor_enabled == true){
			vesa_putc(tty->old_x, tty->old_y, tty_screen_get(tty, tty->old_x, tty->old_y), tty->ansi_fg, tty->ansi_bg);	// clear the previous cursor position
			vesa_putc(tty->x, tty->y, 0xDB, tty->ansi_fg, tty->ansi_bg);	// cursor graphic (█) at current position
		}
		tty->old_x = tty->x;
		tty->old_y = tty->y;
	}

	// TODO: If this is a PTY, write to master side
}

int tty_write(int minor, struct inode *ip, char *src, int n, uint32_t off){
	struct tty *tty;
	struct proc * p = myproc();
	int target;

	if (minor == 0){	// /dev/tty
		if (p->tty < 0)
			return -ENXIO;
		target = p->tty;
	} else if (minor >= 1 && minor < NTTYS -1){
		target = minor;
	} else {
		return -ENXIO;
	}

	tty = &ttys[target];
	for (int i = 0; i < n; i++){
		if (p->sigpending)
			break;
		termio_putc(tty, src[i] & 0xff);
	}

	return n;
}

int tty_read(int minor, struct inode *ip, char *dst, int n, uint32_t off){
	struct tty *tty;
	struct proc * p = myproc();
	int target;
	int c;
	
	if (minor == 0){ // /dev/tty
		if (p->tty < 0)
			return -ENXIO;
		target = p->tty;
	} else if (minor >= 1 && minor < NTTYS - 1){
		target = minor;
	} else {
		return -ENXIO;
	}
	
	tty = &ttys[target];
	
	target = n;
	acquire(&tty->lock);
	while (n > 0){
		while (tty->input_r == tty->input_w){
			if (p->killed){
				release(&tty->lock);
				return -EINTR;
			}
			if (p->sigpending){
				debug("TTY read interrupted with %d\n", p->sigpending);
				release(&tty->lock);
				return -EINTR;
			}
			if (ip->flags & O_NONBLOCK){
				release(&tty->lock);
				return -EAGAIN;
			}
			sleep(&tty->input_r, &tty->lock);
		}
		c = tty->input_buf[tty->input_r++ % INPUT_BUF];
		if (c == C('D')){	// EOF
			if (n < target){
				// Save ^D for next time, to make sure
				// caller gets a 0-byte result.
				tty->input_r--;
			}
			break;
		}
		*dst++ = c;
		--n;
		if (c == '\n' || !(tty->termios.c_lflag & ICANON))
			break;
	}
	release(&tty->lock);
	return target - n;
}

/*
 * initialize the index of virtual terminals
 */
void tty_init(void){
	for (int i = 0; i < NTTYS; i++){
		ttys[i].num = i;
		ttys[i].pgrp = 0;
		ttys[i].input_r = ttys[i].input_w = ttys[i].input_e = 0;
		ttys[i].attached_console = 1;
		ttys[i].head = 0;
		ttys[i].vc_mode = 0;
		ttys[i].winsize.ws_row = SCREEN_HEIGHT / FONT_HEIGHT;
		ttys[i].winsize.ws_col = SCREEN_WIDTH / FONT_WIDTH;
		ttys[i].winsize.ws_xpixel = 0;
		ttys[i].winsize.ws_ypixel = 0;
		ttys[i].ansi_bg = 0x000000;
		ttys[i].ansi_fg = 0xaaaaaa;
		ttys[i].ansi_param_count = 0;
		ttys[i].ansi_private = 0;
		ttys[i].ansi_cursor_enabled = true;
		ttys[i].termios = default_termios;
		ttys[i].x = 0;
		ttys[i].y = 0;
		ttys[i].old_x = 0;
		ttys[i].old_y = 0;
	}
}
