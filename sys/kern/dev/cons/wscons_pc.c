// graphical workstation tty

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/tty.h>
#include <driver/screen.h>

int wscons_pc_write(struct tty *tty, int c){	// writing to graphical PC console
	static int CHAR_ABOVE_BOTTOM = SCREEN_HEIGHT - FONT_HEIGHT;

	vesa_putc(tty->emul.cursor_x, tty->emul.cursor_y, WSCONS_CURSOR, tty->emul.bg, tty->emul.bg);
	switch(c) {
	case('\n'):	// newline
		tty->emul.x = 0;
		tty->emul.y += FONT_HEIGHT;
		tty->emul.cursor_x=0;
		tty->emul.cursor_y+=FONT_HEIGHT;
		break;
	case('\r'):	// carriage return
		tty->emul.x = 0;
		break;
	case(BACKSPACE):	// backspace if not handled
		tty->emul.x-=FONT_WIDTH;
		tty->emul.cursor_x-=FONT_WIDTH;
		vesa_putc(tty->emul.x, tty->emul.y, ' ', tty->emul.fg, tty->emul.bg);
		break;
	case 0x08:	// ^H
	case 0x7f:	// DEL
		if (tty->emul.x != 0){
			tty->emul.x-=FONT_WIDTH;
			tty->emul.cursor_x-=FONT_WIDTH;
		}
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
				tty->emul.cursor_x=0;
				tty->emul.cursor_y+=FONT_HEIGHT;
			}
			vesa_putc(tty->emul.x, tty->emul.y, c, tty->emul.fg, tty->emul.bg);
			tty->emul.x+=FONT_WIDTH;
		}
		tty->emul.cursor_x+=FONT_WIDTH;
		break;
	}

	{
		vesa_putc(tty->emul.cursor_x, tty->emul.cursor_y, WSCONS_CURSOR, tty->emul.fg, tty->emul.bg);
	}

	// scroll the screen!
	if (tty->emul.y >= SCREEN_HEIGHT){
		vesa_scroll_up(1);
		tty->emul.y = CHAR_ABOVE_BOTTOM;
		tty->emul.cursor_y = CHAR_ABOVE_BOTTOM;
	}
	return 0;
}
