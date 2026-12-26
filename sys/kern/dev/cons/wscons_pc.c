/*
 * wscons, virtual framebuffer ttys located at
 * the end of the tty index. required early on
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/var.h>
#include <kernel/tty.h>
#include <driver/screen.h>

#define ASCII_TO_NUM(c) (c-0x30)

int wscons_pc_write(struct tty *tty, int c){
	static int CHAR_ABOVE_BOTTOM = SCREEN_HEIGHT - FONT_HEIGHT;

	/* VT emulation section */
	int lines, cols;
	if (tty->wscons.escape_argument > 0){ // arg for escape code
		debug("got argument %c %d\n", c, c);
		if (c >= 0x30 && c <= 0x39){ //numberino
			int integer = ASCII_TO_NUM(c);
			if (tty->wscons.escape_arg_int[tty->wscons.escape_int_index] == -1){
				tty->wscons.escape_arg_int[tty->wscons.escape_int_index] = integer;
			} else {
				tty->wscons.escape_arg_int[tty->wscons.escape_int_index] = concat(tty->wscons.escape_arg_int[tty->wscons.escape_int_index], integer);
			}
			tty->wscons.escape_argument++;
			return 0;
		}
		switch(c){
		case('?'):
			return 0;
		case(';'):
			tty->wscons.escape_argument++;
			tty->wscons.escape_int_index++;
			return 0;
		case('A'):
			if (tty->wscons.escape_arg_int[0] == 0)
				tty->wscons.escape_arg_int[0] = 1;
			lines = tty->wscons.escape_arg_int[0] * FONT_HEIGHT;
			if ((tty->wscons.y - lines) > 0)
				tty->wscons.y -= lines;
			tty->wscons.cursor_y = tty->wscons.y;
			goto done;
		case('B'):
			if (tty->wscons.escape_arg_int[0] == 0)
				tty->wscons.escape_arg_int[0] = 1;
			lines = tty->wscons.escape_arg_int[0] * FONT_HEIGHT;
			if ((tty->wscons.y + lines) > 0)
				tty->wscons.y += lines;
			tty->wscons.cursor_y = tty->wscons.y;
			goto done;
		case('C'):
			if (tty->wscons.escape_arg_int[0] == 0)
				tty->wscons.escape_arg_int[0] = 1;
			cols = tty->wscons.escape_arg_int[0] * FONT_WIDTH;
			if ((tty->wscons.x + cols) > 0)
				tty->wscons.x += cols;
			tty->wscons.cursor_x = tty->wscons.x;
			goto done;
		case('D'):
			if (tty->wscons.escape_arg_int[0] == 0)
				tty->wscons.escape_arg_int[0] = 1;
			cols = tty->wscons.escape_arg_int[0] * FONT_WIDTH;
			if ((tty->wscons.x - cols) > 0)
				tty->wscons.x -= cols;
			tty->wscons.cursor_x = tty->wscons.x;
			goto done;
		case('G'):
			cols = tty->wscons.escape_arg_int[0] * FONT_WIDTH;
			if (cols > SCREEN_WIDTH || cols < 0)
				goto done;
			tty->wscons.x = tty->wscons.x;
			tty->wscons.cursor_x = tty->wscons.x;
			goto done;
		case('f'):
		case('H'):
			tty->wscons.x = tty->wscons.escape_arg_int[1] * FONT_WIDTH, tty->wscons.y = tty->wscons.escape_arg_int[0] * FONT_HEIGHT;
			tty->wscons.cursor_x = tty->wscons.escape_arg_int[1] * FONT_WIDTH, tty->wscons.cursor_y = tty->wscons.escape_arg_int[0] * FONT_HEIGHT;
			if (tty->wscons.x < 0)
				tty->wscons.x = 0;
			if (tty->wscons.x > SCREEN_WIDTH)
				tty->wscons.x = SCREEN_WIDTH;
			if (tty->wscons.y < 0)
				tty->wscons.y = 0;
			if (tty->wscons.y > SCREEN_HEIGHT)
				tty->wscons.y = SCREEN_HEIGHT;
			tty->wscons.cursor_x = tty->wscons.x;
			tty->wscons.cursor_y = tty->wscons.y;
			goto done;
		case('J'):
			switch(tty->wscons.escape_arg_int[0]){
				case(2):
					framebuffer_clear(vars.printf_bg);
					goto done;
				case(1):
					for (int y = 0; y < tty->wscons.y + FONT_HEIGHT; y++){
						for (int x = 0; x < SCREEN_WIDTH; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
					for (int y = tty->wscons.y; y < tty->wscons.y + FONT_HEIGHT; y++){
						for (int x = SCREEN_WIDTH; x < tty->wscons.x; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
					goto done;
				case(0):
					for (int y = SCREEN_HEIGHT; y > tty->wscons.y + FONT_HEIGHT; y--){
						for (int x = 0; x < SCREEN_WIDTH; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
					for (int y = tty->wscons.y; y < tty->wscons.y + FONT_HEIGHT; y++){
						for (int x = SCREEN_WIDTH; x < tty->wscons.x; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
					goto done;
				default:
					goto done;
			}
		case('K'):
			switch(tty->wscons.escape_arg_int[0]){
				case(2):
					for (int y = tty->wscons.y; y < tty->wscons.y + FONT_HEIGHT; y++){
						for (int x = 0; x < SCREEN_WIDTH; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
					goto done;
				case(1):
					for (int y = tty->wscons.y; y < tty->wscons.y + FONT_HEIGHT; y++){
						for (int x = 0; x < tty->wscons.x; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
				case(0):
					for (int y = tty->wscons.y; y < tty->wscons.y + FONT_HEIGHT; y++){
						for (int x = tty->wscons.x; x < SCREEN_WIDTH; x++){
							put_pixel(x, y, vars.printf_bg);
						}
					}
					goto done;
			}
			if ((tty->wscons.y - FONT_HEIGHT) > 0)
				tty->wscons.y -= FONT_HEIGHT;
			goto done;
default:
			debug("\n\n\033[107m\033[1;90mwscons: unimplemented vt argument %c\033[0m\n\n\n", c);
done:
			vesa_cursor(tty);
			debug("vt: done with ints %d;%d;%d\n", tty->wscons.escape_arg_int[0], tty->wscons.escape_arg_int[1], tty->wscons.escape_arg_int[2]);
			debug("[%d, %d]\n", tty->wscons.escape_arg_int[1], tty->wscons.escape_arg_int[0]);
			tty->wscons.escape_argument = 0;
			for (int i = 0; i < WSCONS_INT_COUNT; i++)
				tty->wscons.escape_arg_int[i] = 0;
			tty->wscons.escape_int_index = 0;
			return 0;
		}
	} else if (tty->wscons.escape_begin == 1){ // within ESC
		vesa_cursor(tty);
		switch(c){
		case('['):	// should get open [ after ESC for a valid sequence
			tty->wscons.escape_begin = 0;
			tty->wscons.escape_argument = 1;
			return 0;
		default:
			tty->wscons.escape_begin = 0;
			break;
		}
	}
	vesa_cursor(tty);
	/* regular characters */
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
    case 0x1b:
		tty->wscons.escape_begin = 1;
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
		if (c == 0x00)
			break;
		if ((c & 0xff) < 0x20){	// special characters
			vesa_putc(tty->wscons.x, tty->wscons.y, '^', tty->wscons.fg, tty->wscons.bg);
			tty->wscons.x+=FONT_WIDTH;
			tty->wscons.cursor_x+=FONT_WIDTH;
			vesa_putc(tty->wscons.x, tty->wscons.y, ((c & 0xff) + '@'), tty->wscons.fg, tty->wscons.bg);
			tty->wscons.x+=FONT_WIDTH;
			tty->wscons.cursor_x+=FONT_WIDTH;
		} else {	// normal characters
			vesa_putc(tty->wscons.x, tty->wscons.y, c, tty->wscons.fg, tty->wscons.bg);
			tty->wscons.x+=FONT_WIDTH;
			tty->wscons.cursor_x+=FONT_WIDTH;
			if ((tty->wscons.x >= SCREEN_WIDTH - FONT_WIDTH)){
				tty->wscons.x = 0;
				tty->wscons.y += FONT_HEIGHT;
				tty->wscons.cursor_x=0;
				tty->wscons.cursor_y+=FONT_HEIGHT;
			}
		}
		break;
	}

	// scroll the screen!
	if (tty->wscons.y >= SCREEN_HEIGHT){
		vesa_scroll_up(1);
		debug("\nchar at [%d, %d]\n\n", tty->wscons.x, tty->wscons.y);
		tty->wscons.y = CHAR_ABOVE_BOTTOM;
		tty->wscons.cursor_y = CHAR_ABOVE_BOTTOM;
	}

	{
		vesa_cursor(tty);
	}
	return 0;
}
