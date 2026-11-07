// graphical workstation tty

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/tty.h>
#include <driver/screen.h>

int wscons_pc_write(struct tty *tty, int c){
	static int CHAR_ABOVE_BOTTOM = SCREEN_HEIGHT - FONT_HEIGHT;

	vesa_cursor(tty);
	switch(c) {
	case('\n'):	// newline
		tty->wscons.x = 0;
		tty->wscons.y += FONT_HEIGHT;
		tty->wscons.cursor_x=0;
		tty->wscons.cursor_y+=FONT_HEIGHT;
		break;
	case('\r'):	// carriage return
		tty->wscons.x = 0;
		tty->wscons.cursor_x=0;
		break;
	case(BACKSPACE):	// backspace if not handled
		tty->wscons.x-=FONT_WIDTH;
		tty->wscons.cursor_x-=FONT_WIDTH;
		vesa_putc(tty->wscons.x, tty->wscons.y, ' ', tty->wscons.fg, tty->wscons.bg);
		break;
	case 0x09:	// ^I (tab)
		if (((tty->wscons.x / FONT_WIDTH)) % 8 == 0){
			for (int i = 0; i < 8; i++){
				tty->wscons.x+=FONT_WIDTH;
				tty->wscons.cursor_x+=FONT_WIDTH;
			}
		} else {
			while (((tty->wscons.x / FONT_WIDTH) - 1) % 8 != 0){
				tty->wscons.x+=FONT_WIDTH;
				tty->wscons.cursor_x+=FONT_WIDTH;
			}
		}
		break;
	case 0x08:	// ^H
	case 0x7f:	// DEL
		if (tty->wscons.x != 0){
			tty->wscons.x-=FONT_WIDTH;
			tty->wscons.cursor_x-=FONT_WIDTH;
		}
		break;
	case 0x0F:	// ^O
	case 0x07:	// ^G BEL
		break;
	default:
		if ((c == 0x00))
			break;
		if ((c & 0xff) < 0x20){	// special characters
			vesa_putc(tty->wscons.x, tty->wscons.y, '^', tty->wscons.fg, tty->wscons.bg);
			tty->wscons.x+=FONT_WIDTH;
			tty->wscons.cursor_x+=FONT_WIDTH;
			vesa_putc(tty->wscons.x, tty->wscons.y, ((c & 0xff) + '@'), tty->wscons.fg, tty->wscons.bg);
			tty->wscons.x+=FONT_WIDTH;
		} else {	// normal characters
			if ((tty->wscons.x >= SCREEN_WIDTH - FONT_WIDTH)){
				tty->wscons.x = 0;
				tty->wscons.y += FONT_HEIGHT;
				tty->wscons.cursor_x=0;
				tty->wscons.cursor_y+=FONT_HEIGHT;
			}
			vesa_putc(tty->wscons.x, tty->wscons.y, c, tty->wscons.fg, tty->wscons.bg);
			tty->wscons.x+=FONT_WIDTH;
		}
		tty->wscons.cursor_x+=FONT_WIDTH;
		break;
	}

	// scroll the screen!
	if (tty->wscons.y >= SCREEN_HEIGHT){
		vesa_scroll_up(1);
		tty->wscons.y = CHAR_ABOVE_BOTTOM;
		tty->wscons.cursor_y = CHAR_ABOVE_BOTTOM;
	}

	{
		vesa_cursor(tty);
	}
	return 0;
}
