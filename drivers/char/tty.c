/*
 * TTY devices
 */

#include <types.h>
#include <defs.h>
#include <fs.h>
#include <memlayout.h>
#include <proc.h>
#include <x86.h>
#include <tty.h>
#include <config.h>
#include <errno.h>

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
	//uint16_t *crt = (uint16_t*)P2V(0xB8000);
	struct tty *tty;

	if (num > NTTYS - 1)	// very important
		return -EINVAL;
	if (num <= -1)
		return -ENOTTY;

	memset(crt, 0,  sizeof(crt[0])*24*80);
	tty = &ttys[num];
	for (int i = 0; i < tty->head; i++){
		termio_putc(tty, tty->buffer[i]);
	}

	active_tty = num;
/*
	outb(CRTPORT, 14);
	outb(CRTPORT+1, new->pos >> 8);
	outb(CRTPORT, 15);
	outb(CRTPORT+1, new->pos);
	*/
	return 0;
}

void tty_sgr(struct tty *tty, int sgr){
	tty->ansi_sgr = (tty->ansi_sgr & ~0x0F00) | sgr;
}

void tty_add(struct tty *tty, int c){
	if (tty->head <= 0x3FFF){
		tty->buffer[tty->head] = '^'; tty->head++;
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
			vga_wrap_pending = 0;
			vga_pos += 80 - vga_pos%80;
		}
		tty_add(tty, c);
		break;
	case('\r'):	// carriage return
		if (on_display(tty)){
			vga_wrap_pending = 0;
			vga_pos -= vga_pos % 80;
		}
		tty_add(tty, c);
		break;
	case(BACKSPACE):	// backspace if not handled
		if (on_display(tty)){
			vga_pos--;
			crt[vga_pos] = ' ' | 0x0700;
		}
		tty_add(tty, c);
		break;
	case 0x08:	// ^H
	case 0x7f:	// DEL
		if (on_display(tty)){
			if (vga_pos % 80 != 0)
				vga_pos--;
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
				crt[vga_pos] = '^' | tty->ansi_sgr;
				crt[vga_pos+1] = ((c & 0xff) + '@') | tty->ansi_sgr;
			}
		} else {	// normal characters
			if (on_display(tty)){
				if (vga_wrap_pending) {
					vga_pos += 80 - vga_pos % 80;
					vga_wrap_pending = 0;
				}
			}

			tty_add(tty, c);
			if (on_display(tty)){
				if ((vga_pos % 80) == 79)
					vga_wrap_pending = 1;
				else
					vga_pos++;
			}

			if (on_display(tty))
				vga_putc(tty, c);
		}
		break;
	}

	/* VGA ONLY */
	if ((vga_pos/80) >= 25){
		memmove(crt, crt+80, sizeof(crt[0])*24*80);
		vga_pos -= 80;
		// memset is faster but doesn't keep the SGR
		//memset(crt+vga_pos, 0, sizeof(crt[0])*(25*80 - vga_pos));
		uint16_t blank = ' ' | tty->ansi_sgr;
		for (int i = vga_pos; i < 25*80; i++)
			crt[i] = blank;
	}

	// update cursor position on vga
	if (on_display(tty)){
		update_cursor(tty);
	}

	// TODO: If this is a PTY, write to master side
}

int ttywrite(int minor, struct inode *ip, char *src, int n, uint32_t off){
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

int ttyread(int minor, struct inode *ip, char *dst, int n, uint32_t off){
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
	enable_cursor();
	for (int i = 0; i < NTTYS; i++){
		ttys[i].num = i;
		ttys[i].pgrp = 0;
		ttys[i].input_r = ttys[i].input_w = ttys[i].input_e = 0;
		ttys[i].attached_console = 1;
		ttys[i].head = 0;
		ttys[i].vc_mode = 0;
		ttys[i].winsize.ws_row = 25;
		ttys[i].winsize.ws_col = 80;
		ttys[i].winsize.ws_xpixel = 0;
		ttys[i].winsize.ws_ypixel = 0;
		ttys[i].ansi_sgr = 0x0700;
		ttys[i].ansi_param_count = 0;
		ttys[i].ansi_private = 0;
		ttys[i].termios = default_termios;
	}
}
