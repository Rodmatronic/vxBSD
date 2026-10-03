/*
 * TTY devices
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/file.h>
#include <kernel/proc.h>
#include <kernel/tty.h>
#include <config/config.h>
#include <kernel/errno.h>
#include <kernel/fcntl.h>

struct tty ttys[NTTYS];
int last_free_tty = 0;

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

void tty_interrupt(int dev, int (*getc)(void)){
	struct tty *tty = &ttys[dev];
	if (tty->configured)
		tty->intr(tty, getc);
}

int tty_dummy_write(struct tty *tty, int c){
	return -ENXIO;
}

void tty_dummy_intr(struct tty *tty, int (*getc)(void)){
}

/*
 * generic tty FOPS
 */
int tty_write(int minor, struct inode *ip, char *src, int n, uint32_t off){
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

int tty_read(int minor, struct inode *ip, char *dst, int n, uint32_t off){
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

void tty_register(int num, int (*write)(struct tty *tty, int c), void (*intr)(struct tty *tty, int (*getc)(void)), int baud){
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
	tty->emul.x = 0;
	tty->emul.y = 0;
	tty->emul.fg = 0xaaaaaa;
	tty->emul.bg = 0x000000;
	tty->termios = default_termios;
	tty->write = tty_dummy_write;
	tty->intr = tty_dummy_intr;
}

/*
 * initialize the index of ttys (see tty.h)
 */
void tty_init(void){
	extern int wscons_pc_write(struct tty *tty, int c);
	extern void wscons_pc_intr(struct tty *tty, int (*getc)(void));

	for (int i = 0; i < NTTYS; i++)
		tty_sane_defaults(&ttys[i], i);

        for (int n = 1; n <= 8; n++)	// special wscons need special numbering
                tty_sane_defaults(&ttys[(NTTYS-WSCONS_OFFSET)+n], n);

	// is this a hack? force wscons (console) to be the default
	// screen so boot messages can work
	tty_register(NTTYS-WSCONS_OFFSET, wscons_pc_write, wscons_pc_intr, B9600);
}
