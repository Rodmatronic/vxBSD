// graphical workstation tty

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/file.h>
#include <kernel/proc.h>
#include <kernel/tty.h>
#include <config/config.h>
#include <kernel/errno.h>
#include <fonts/8x16.h>
#include <driver/screen.h>

// I despise this function
void wscons_pc_intr(struct tty * tty, int (*getc)(void)){
	int c;
	int ttynum = config.active_tty;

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
//					if (tty->attached_console)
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
//				if (tty->attached_console)
					tty_putc(tty, BACKSPACE);
			}
			break;
		case C('C'):	// Interrupt (SIGINT)
			debug("INTERRUPT: tty->pgrp %d\n", tty->pgrp);
			if (tty->termios.c_lflag & ISIG) {
				if (tty->pgrp > 0)
					kill_pgrp(tty->pgrp, SIGINT);
				if (tty->termios.c_lflag & ECHO)
//					if (tty->attached_console)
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
//					if (tty->attached_console)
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
//					if (tty->attached_console)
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
//							if (tty->attached_console){
								tty_putc(tty, BACKSPACE);
								tty_putc(tty, BACKSPACE);
							}
						} else {
//							if (tty->attached_console)
								tty_putc(tty, BACKSPACE);
						}
					}
//				}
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
//					if (tty->attached_console)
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

int wscons_pc_write(struct tty *tty, int c){	// writing to graphical PC console
	switch(c) {
	case('\n'):	// newline
		tty->emul.x = 0;
		tty->emul.y += FONT_HEIGHT;
		break;
	case('\r'):	// carriage return
		tty->emul.x = 0;
		break;
	case(BACKSPACE):	// backspace if not handled
		tty->emul.x-=FONT_WIDTH;
		vesa_putc(tty->emul.x, tty->emul.y, ' ', tty->emul.fg, tty->emul.bg);
		break;
	case 0x08:	// ^H
	case 0x7f:	// DEL
		if (tty->emul.x != 0)
			tty->emul.x-=FONT_WIDTH;
		break;
	case 0x0F:	// ^O
	case 0x07:	// ^G BEL
		break;
	default:
		if ((c == 0x00))
			break;
		if ((c & 0xff) < 0x20){	// special characters
			vesa_putc(tty->emul.x, tty->emul.y, '^', tty->emul.fg, tty->emul.bg);
			tty->emul.x+=FONT_WIDTH;
			vesa_putc(tty->emul.x, tty->emul.y, ((c & 0xff) + '@'), tty->emul.fg, tty->emul.bg);
			tty->emul.x+=FONT_WIDTH;
		} else {	// normal characters
			if ((tty->emul.x > SCREEN_WIDTH)){
				tty->emul.x = 0;
				tty->emul.y += FONT_HEIGHT;
			}
			vesa_putc(tty->emul.x, tty->emul.y, c, tty->emul.fg, tty->emul.bg);
			tty->emul.x+=FONT_WIDTH;
		}
		break;
	}

	// scroll the screen!
	if (tty->emul.y >= SCREEN_HEIGHT){
		vesa_scroll_up(1);
		tty->emul.y = SCREEN_HEIGHT - FONT_HEIGHT;
//		if (tty->ansi_cursor_enabled == true){
//			vesa_putc(tty->old_x, tty->old_y, tty_screen_get(tty, tty->old_x, tty->old_y), tty->ansi_fg, tty->ansi_bg);	// clear the previous cursor position
//			for (int y = tty->emul.y; y < tty->emul.y + FONT_HEIGHT; y++)
//				for (int x = tty->emul.x; x < tty->emul.x + FONT_WIDTH; x++)
//					put_pixel(x, y, tty->ansi_fg);
//		}
	}
	return 0;
}
