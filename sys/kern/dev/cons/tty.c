/*
 * TTY devices. "regular" serial ttys are 0-64,
 * virtual workstation consoles (wscons) are
 * allocated at the end of this range, plus our
 * currently occupied terminal at the highest
 * index. so 64-8-1 .
 * 
 * TODO: modularity? 
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/file.h>
#include <kernel/proc.h>
#include <kernel/tty.h>
#include <kernel/var.h>
#include <kernel/errno.h>
#include <kernel/fcntl.h>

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
 * generic tty read/intr ops
 */
int tty_putc(struct tty *tty, int c){
	int errno = 0;
	if (tty->configured)
		errno = tty->write(tty, c);
	else
		errno = -ENXIO;
	return errno;
}

/*
 * generic tty interrupt function
 */
void tty_interrupt(struct tty * tty, int (*getc)(void)){
	int c, ttynum = tty->num;

	if (ttynum < 0 || ttynum >= NTTYS || !(tty->configured))
		return;

	while ((c = getc()) >= 0){
		// ---
		// this should really be moved to a future vt100-specific emul. layer...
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
					tty->write(tty, arrow_seq[i]);
			}

			if (!(tty->termios.c_lflag & ICANON) || tty->input_e == tty->input_r+INPUT_BUF){
				tty->input_w = tty->input_e;
				wakeup(&tty->input_r);
			}
			continue;
		}
		// ---

		switch(c){
		case C('U'):	// Kill line.
			while (tty->input_e != tty->input_w && tty->input_buf[(tty->input_e-1) % INPUT_BUF] != '\n'){
				tty->input_e--;
//				if (tty->attached_console)
					tty->write(tty, BACKSPACE);
			}
			break;
		case C('C'):	// Interrupt (SIGINT)
			debug("INTERRUPT: tty->pgrp %d\n", tty->pgrp);
			if (tty->termios.c_lflag & ISIG) {
				if (tty->pgrp > 0)
					kill_pgrp(tty->pgrp, SIGINT);
				if (tty->termios.c_lflag & ECHO)
					tty->write(tty, c);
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
					tty->write(tty, c);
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
					tty->write(tty, c);
				// Discard input line
				tty->input_e = tty->input_w = tty->input_r;
			}
			break;
		case C('H'): case '\x7f':	// Backspace
			if (tty->termios.c_lflag & ICANON){
				if (tty->input_e != tty->input_w){
					tty->input_e--;
					if (tty->termios.c_lflag & ECHO){
						if ((tty->input_buf[tty->input_e % INPUT_BUF] & 0xff))
							tty->write(tty, BACKSPACE);
					} else {
						tty->write(tty, BACKSPACE);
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
					tty->write(tty, c);
				if (!(tty->termios.c_lflag & ICANON) || c == '\n' || c == C('D') || tty->input_e == tty->input_r+INPUT_BUF){
					tty->input_w = tty->input_e;
					wakeup(&tty->input_r);
				}
			}
			break;
		}
	}
}

int tty_dummy_write(struct tty *tty, int c){
	return -ENXIO;
}

void tty_dummy_intr(struct trapframe *tf){
}

/*
 * generic tty FOPS
 */
int tty_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size){
	struct tty *tty;
	struct proc * p = myproc();
	int target, errno = 0;

	if (minor == CURRENT_TTY){	// /dev/tty
		if (p->tty < 0 || p->tty > NTTYS-1)
			return -ENXIO;
		target = p->tty;
	} else if (minor >= 0 && minor < NTTYS -1){
		target = minor;
	} else {
		return -ENXIO;
	}

	tty = &ttys[target];
	for (int i = 0; i < n; i++){
		if (p->sigpending)
			break;
		errno = tty_putc(tty, src[i] & 0xff); // & 0xff feels unneeded but i am keeping it anyways
		if (errno) // short write from error
			return errno;
	}

	return n;
}

int tty_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size){
	struct tty *tty;
	struct proc * p = myproc();
	int target;
	int c;
	
	if (minor == CURRENT_TTY){ // /dev/tty
		if (p->tty < 0 || p->tty > NTTYS-1)
			return -ENXIO;
		target = p->tty;
	} else if (minor >= 0 && minor < NTTYS-1){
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

void tty_register(int num, int (*write)(struct tty *tty, int c), void (*intr)(struct trapframe *tf), int baud){
	ttys[num].write = write;
	ttys[num].intr = intr;
	ttys[num].configured = 1;
	ttys[num].termios.__c_ispeed = baud;
	ttys[num].termios.__c_ospeed = baud;
}

void tty_sane_defaults(struct tty * tty, int num){
	tty->configured = 0; // not configured yet
	tty->num = num;
	tty->pgrp = 0;
	tty->input_r = ttys[num].input_w = ttys[num].input_e = 0;
	tty->winsize.ws_row = SCREEN_HEIGHT / FONT_HEIGHT;
	tty->winsize.ws_col = SCREEN_WIDTH / FONT_WIDTH;
	tty->winsize.ws_xpixel = 0;
	tty->winsize.ws_ypixel = 0;
	tty->wscons.x = 0;
	tty->wscons.y = 0;
	tty->wscons.cursor_x = 0;
	tty->wscons.cursor_y = 0;
	tty->wscons.fg = vars.printf_fg;
	tty->wscons.bg = vars.printf_bg;
	tty->wscons.escape_begin = 0;
	tty->wscons.escape_argument = 0;
	for (int i = 0; i < WSCONS_INT_COUNT; i++)
		tty->wscons.escape_arg_int[i] = -1;
	tty->wscons.escape_int_index = 0;
	tty->termios = default_termios;
	tty->write = tty_dummy_write;
	tty->intr = tty_dummy_intr;
}

/*
 * initialize the index of ttys defined in kernel/tty.h
 * this assumes a working wscons at some point in the
 * future (reliant on framebuffer). without one we will
 * perish.
 */
void tty_init(void){
	extern int wscons_pc_write(struct tty *tty, int c);
	extern void pckbd_i8042_trap(struct trapframe *tf);

	strncpy(vars.console, "/dev/ttyE1", CONFIG_STRING_LEN); //default
	vars.last_free_tty = 0;
	for (int i = 0; i < NTTYS; i++)
		tty_sane_defaults(&ttys[i], i);

	for (int n = 1; n <= 8; n++)	// special wscons need special numbering
        tty_sane_defaults(&ttys[(NTTYS-WSCONS_OFFSET)+n], n);

	// HACK?: force wscons (console) to be the default
	// screen so boot messages can work
	tty_register(NTTYS-WSCONS_OFFSET, wscons_pc_write, pckbd_i8042_trap, B9600);
}
