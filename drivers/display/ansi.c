#include <kernel/kernel.h>
#include <kernel/types.h>
#include <kernel/x86.h>
#include <kernel/tty.h>
#include <fonts/term8x16.h>
#include <driver/screen.h>
#include <config/config.h>

struct {
    char buf[INPUT_BUF];
    uint32_t r;	// Read index
    uint32_t w;	// Write index
    uint32_t e;	// Edit index
} input;

struct cons cons;
int wrap_pending = 0;

// is the VGA screen visible?
int on_display(struct tty* tty){
    if (tty->attached_console && tty->num == config.active_tty)
        return 1;
    else
        return 0;
}

// manually jump the vesa cursor to x y
void set_cursor(struct tty *tty, int x, int y){
    if (on_display(tty)) {
        vesa_putc(tty->old_x, tty->old_y, tty_screen_get(tty, tty->old_x, tty->old_y), tty->ansi_fg, tty->ansi_bg);
        tty->x = x * FONT_WIDTH;
        tty->y = y * FONT_HEIGHT;
        vesa_putc(tty->x, tty->y, 0xDB, tty->ansi_fg, tty->ansi_bg);
        tty->old_x = tty->x;
        tty->old_y = tty->y;
    }
}

void handle_vga_ansi_sgr(struct tty *tty, int param){
    switch(param){
        case 0:	// reset
            tty->ansi_fg = 0xaaaaaa;
            tty->ansi_bg = 0x000000;
            break;
        case 1:	// bold
            break;
        case 30: // black foreground
            tty->ansi_fg = 0x000000;
            break;
        case 31: // red foreground
            tty->ansi_fg = 0xaa0000;
            break;
        case 32: // green foreground
            tty->ansi_fg = 0x00aa00;
            break;
        case 33: // yellow foreground
            tty->ansi_fg = 0xaa5500;
            break;
        case 34: // blue foreground
            tty->ansi_fg = 0x0000aa;
            break;
        case 35: // magenta foreground
            tty->ansi_fg = 0xaa00aa;
            break;
        case 36: // cyan foreground
            tty->ansi_fg = 0x00aaaa;
            break;
        case 37: // white foreground
            tty->ansi_fg = 0xaaaaaa;
            break;

        case 40: // black background
            tty->ansi_bg = 0x000000;
            break;
        case 41: // red background
            tty->ansi_bg = 0xaa0000;
            break;
        case 42: // green background
            tty->ansi_bg = 0x00aa00;
            break;
        case 43: // yellow background
            tty->ansi_bg = 0xaa5500;
            break;
        case 44: // blue background
            tty->ansi_bg = 0x0000aa;
            break;
        case 45: // magenta background
            tty->ansi_bg = 0xaa00aa;
            break;
        case 46: // cyan background
            tty->ansi_bg = 0x00aaaa;
            break;
        case 47: // white background
            tty->ansi_bg = 0xaaaaaa;
            break;

        case 90: // hi black foreground
            tty->ansi_fg = 0x555555;
            break;
        case 91: // hi red foreground
            tty->ansi_fg = 0xff5555;
            break;
        case 92: // hi green foreground
            tty->ansi_fg = 0x55ff55;
            break;
        case 93: // hi yellow foreground
            tty->ansi_fg = 0xffff55;
            break;
        case 94: // hi blue foreground
            tty->ansi_fg = 0x5555ff;
            break;
        case 95: // hi magenta foreground
            tty->ansi_fg = 0xff55ff;
            break;
        case 96: // hi cyan foreground
            tty->ansi_fg = 0x55ffff;
            break;
        case 97: // hi white foreground
            tty->ansi_fg = 0xffffff;
            break;

        case 100: // hi black background
            tty->ansi_bg = 0x555555;
            break;
        case 101: // hi red background
            tty->ansi_bg = 0xff5555;
            break;
        case 102: // hi green background
            tty->ansi_bg = 0x55ff55;
            break;
        case 103: // hi yellow background
            tty->ansi_bg = 0xffff55;
            break;
        case 104: // hi blue background
            tty->ansi_bg = 0x5555ff;
            break;
        case 105: // hi magenta background
            tty->ansi_bg = 0xff55ff;
            break;
        case 106: // hi cyan background
            tty->ansi_bg = 0x55ffff;
            break;
        case 107: // hi white background
            tty->ansi_bg = 0xffffff;
            break;
    }
}

void handle_vga_ansi_sgr_sequence(struct tty *tty, int params[], int count){
    for (int i = 0; i < count; i++)
        handle_vga_ansi_sgr(tty, params[i]);
}

void handle_ansi_clear(struct tty *tty, int param){
    if (on_display(tty)){
        if (param == 0){   // clear from cursor to end
            int start_col = tty->x / FONT_WIDTH;
            int start_row = tty->y / FONT_HEIGHT;
            memset(tty->screen_chars + (start_row) * SCREEN_COLS + start_col, 0, SCREEN_COLS - start_col);  // remainder of current row
            memset(tty->screen_chars + (start_row + 1) * SCREEN_COLS, 0, (SCREEN_ROWS - start_row - 1) * SCREEN_COLS);   // all rows below

            for (int x = tty->x; x < SCREEN_WIDTH; x++){
                for (int y = tty->y; y < SCREEN_HEIGHT; y++){
                    put_pixel(x, y, tty->ansi_bg);
                }
            }
        } else if (param == 1){    // clear from top to cursor
            /*for (int i = 0; i <= vga_pos; i++){
                if (tty->attached_console && tty->num == active_tty)
                    crt[i] = ' ' | tty->ansi_sgr;
            }*/
        } else if (param == 2){    // 2J = clear entire screen
            vesa_clear_screen(tty->ansi_bg);
            for (int i = 0; i < SCREEN_COLS * SCREEN_ROWS; i++){
                    tty->screen_chars[i] = 0;
            }
            set_cursor(tty, 0, 0);
        }
    }
}

/*
 * Pretty things up before putting characters down to the screen
 */
void termio_putc(struct tty *tty, char c){
    int start, end, n = 1;

    // If output processing is disabled, just pass through
    if (!(tty->termios.c_oflag & OPOST)){
        tty_putc(tty, c);
        return;
    }

    switch (c){
        case '\n':
            if (tty->termios.c_oflag & ONLCR){	// Map NL to CR-NL
                tty_putc(tty, '\r');
                tty_putc(tty, '\n');
            } else {
                tty_putc(tty, '\n');
            }
            break;

        case '\r':
            if (tty->termios.c_oflag & OCRNL){	// Map CR to NL
                tty_putc(tty, '\r');
                tty_putc(tty, '\n');
            } else if (!(tty->termios.c_oflag & ONOCR)){ // Don't output CR at column 0 if ONOCR set
                tty_putc(tty, '\r');
            }
            break;

            /*
             *	This is only for VGA. Serial terminals do this
             */
            default:
                if (on_display(tty)){
                    switch(tty->ansi_state){
                        case ANSI_NORMAL:
                            if (c == 0x1B){ // ESC
                                tty->ansi_state = ANSI_ESCAPE;
                                tty->ansi_param_count = 0;
                                return;
                            } else {
                                tty_putc(tty, c);	// normal
                                return;
                            }
                            break;

                        case ANSI_ESCAPE:
                            if (c == '[')
                                tty->ansi_state = ANSI_BRACKET;
                        else
                            tty->ansi_state = ANSI_NORMAL;
                        return;

                        case ANSI_BRACKET:
                            tty-> ansi_param_count = 0;
                            memset(tty->ansi_params, 0, sizeof(tty->ansi_params));
                            if (c >= '0' && c <= '9'){
                                tty->ansi_params[0] = c - '0';
                                tty->ansi_param_count = 1;
                                tty->ansi_state = ANSI_PARAM;
                            } else if (c == 'm'){
                                handle_vga_ansi_sgr(tty, 0);
                                tty->ansi_state = ANSI_NORMAL;
                            } else if (c == 'H'){
                                set_cursor(tty, 0, 0);
                                tty->ansi_state = ANSI_NORMAL;
                            } else if (c == 'J'){
                                handle_ansi_clear(tty, 0);
                                tty->ansi_state = ANSI_NORMAL;
                            } else if (c == 'A') {
                                tty->y -= FONT_HEIGHT;
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'B') {
                                tty->y += FONT_HEIGHT;
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'C') {
                                tty->x += FONT_WIDTH;
                                if (tty->x >= SCREEN_WIDTH){
                                    tty->x = 0;
                                    tty->y += FONT_HEIGHT;
                                }
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'D') {
                                tty->x -= FONT_WIDTH;
                                if (tty->x <= 0){
                                    tty->x = SCREEN_WIDTH - FONT_WIDTH;
                                    tty->y -= FONT_HEIGHT;
                                }
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'E') {
                                tty->x = 0;
                                tty->y += n * FONT_HEIGHT;
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'F') {
                                tty->x = 0;
                                tty->y -= n * FONT_HEIGHT;
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'G') {
                                tty->x = n * FONT_WIDTH;
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'K') {
                                start = tty->x / FONT_WIDTH;
                                end = SCREEN_WIDTH / FONT_WIDTH;
                                for (int i = start; i < end; i++)
                                    tty_screen_set(tty, i * FONT_WIDTH, tty->y, ' ', tty->ansi_fg, tty->ansi_bg);

                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == '?'){
                                tty->ansi_private = 1;
                                tty->ansi_param_count = 1;
                                tty->ansi_params[0] = 0;
                                tty->ansi_state = ANSI_PARAM;
                            } else {
                                tty->ansi_state = ANSI_NORMAL; // invalid
                            }
                            return;

                            case ANSI_PARAM:
                                n = tty->ansi_params[0] ? tty->ansi_params[0] : 1;
                                if (c >= '0' && c <= '9'){
                                    tty->ansi_params[tty->ansi_param_count - 1] = tty->ansi_params[tty->ansi_param_count - 1] * 10 + (c - '0');
                                    return;
                                } else if (c == ';'){
                                    if (tty->ansi_param_count < 4)
                                        tty->ansi_param_count++;
                                    return;
                                } else if (c == 'm'){
                                    handle_vga_ansi_sgr_sequence(tty, tty->ansi_params, tty->ansi_param_count);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'A') {
                                    tty->y -= (n * FONT_HEIGHT);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'B') {
                                    tty->y += (n * FONT_HEIGHT);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'C') {
                                    for (int i = 0; i <= n; i++){
                                        if (tty->x > SCREEN_WIDTH){
                                            tty->y = 0;
                                            tty->x = 0;
                                        }
                                        tty->x += FONT_WIDTH;
                                    }
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'D') {
                                    tty->x -= n * FONT_WIDTH;
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'E') {
                                    tty->x = 0;
                                    tty->y += n * FONT_HEIGHT;
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'F') {
                                    tty->x = 0;
                                    tty->y -= n * FONT_HEIGHT;
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'G') {
                                    tty->x = n * FONT_WIDTH;
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'J'){
                                    int param = tty->ansi_param_count > 0 ? tty->ansi_params[0] : 0;
                                    handle_ansi_clear(tty, param);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'f'){
                                    int row = (tty->ansi_param_count >= 1 ? tty->ansi_params[0] : 1) - 1;
                                    int col = (tty->ansi_param_count >= 2 ? tty->ansi_params[1] : 1) - 1;
                                    set_cursor(tty, col, row);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'H'){
                                    int row = (tty->ansi_param_count >= 1 ? tty->ansi_params[0] : 1) - 1;
                                    int col = (tty->ansi_param_count >= 2 ? tty->ansi_params[1] : 1) - 1;
                                    tty->ansi_state = ANSI_NORMAL;
                                    set_cursor(tty, col, row);
                                    return;
                                } else if (c == 'K') {
                                    /*
                                    int y = vga_pos / 80;
                                    if (tty->ansi_params[0] == 0){
                                        start = vga_pos;
                                        end = y * 80 + tty->winsize.ws_col;
                                    } else if (tty->ansi_params[0] == 1){
                                        start = y * 80;
                                        end = vga_pos + 1;
                                    } else {
                                        start = y * 80;
                                        end = y * 80 + tty->winsize.ws_col;
                                    }
                                    for (int i = start; i < end; i++){
                                        crt[i] = ' ';
                                    }*/
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if ((c == 'h' || c == 'l') && tty->ansi_private){
                                    int param = tty->ansi_params[0];

                                    if (param == 25){
                                        if (c == 'h'){	// show cursor
                                            tty->ansi_cursor_enabled = true;
                                        } else {	// hide cursor
                                            tty->ansi_cursor_enabled = false;
                                        }
                                    }
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else {
                                    tty->ansi_state = ANSI_NORMAL; // not valid
                                    return;
                                }
                                return;
                    }
                }
                tty_putc(tty, c);
                break;
    }
}
