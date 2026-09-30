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
int last_free_tty = 1;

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
void tty_putc(struct tty *tty, int c){
	if (tty->configured)
		tty->write(tty, c);
}

void tty_interrupt(int dev, int (*getc)(void)){
	struct tty *tty = &ttys[dev];
	if (tty->configured)
		tty->intr(tty, getc);
}

/*
 * generic tty FOPS
 */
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
		tty_putc(tty, src[i] & 0xff); // & 0xff feels unneeded but i am keeping it anyways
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

int tty_register(void (*write)(struct tty *tty, int c), void (*intr)(struct tty *tty, int (*getc)(void)), int baud){
	ttys[last_free_tty].write = write;
	ttys[last_free_tty].intr = intr;
	ttys[last_free_tty].configured = 1;
	ttys[last_free_tty].termios.__c_ispeed = baud;
	ttys[last_free_tty].termios.__c_ospeed = baud;
	return last_free_tty++;
}

/*
 * initialize the index of ttys
 */
void tty_init(void){
	extern void wscons_pc_write(struct tty *tty, int c);
	extern void wscons_pc_intr(struct tty *tty, int (*getc)(void));

	for (int i = 0; i < NTTYS; i++){
		ttys[i].configured = 0;	// not configured yet
		ttys[i].num = i;
		ttys[i].pgrp = 0;
		ttys[i].input_r = ttys[i].input_w = ttys[i].input_e = 0;
		ttys[i].winsize.ws_row = SCREEN_HEIGHT / FONT_HEIGHT;
		ttys[i].winsize.ws_col = SCREEN_WIDTH / FONT_WIDTH;
		ttys[i].winsize.ws_xpixel = 0;
		ttys[i].winsize.ws_ypixel = 0;
		ttys[i].emul.x = 0;
		ttys[i].emul.y = 0;
		ttys[i].emul.fg = 0xaaaaaa;
		ttys[i].emul.bg = 0x000000;
		ttys[i].termios = default_termios;
	}
	// is this a hack? force tty1 (console) to be the default screen
	// so boot messages can work
	tty_register(wscons_pc_write, wscons_pc_intr, B9600);
}
