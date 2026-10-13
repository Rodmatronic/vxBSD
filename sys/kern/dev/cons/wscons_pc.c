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
