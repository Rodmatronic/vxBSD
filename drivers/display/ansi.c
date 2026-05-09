#include <defs.h>
#include <types.h>
#include <x86.h>
#include <tty.h>

void enable_cursor(void){
    // 14-line tall cursor for visibility
    outb(0x3D4, 0x0A);
    outb(0x3D5, (inb(0x3D5) & 0xC0) | 0);
    outb(0x3D4, 0x0B);
    outb(0x3D5, (inb(0x3D5) & 0xE0) | 0x0E);
}

void hide_cursor(void){
    outb(0x3D4, 0x0A);
    outb(0x3D5, 0x20);
}

// is the VGA screen visible?
int on_display(struct tty* tty){
    if (tty->attached_console && tty->num == active_tty)
        return 1;
    else
        return 0;
}

void update_cursor(struct tty *tty){
    if (tty->attached_console && tty->num == active_tty){
        outb(CRTPORT, 14);
        outb(CRTPORT+1, vga_pos>>8);
        outb(CRTPORT, 15);
        outb(CRTPORT+1, vga_pos);
    }
}

void set_cursor(struct tty *tty, int x, int y){
    if (x < 0) x = 0;
    if (x > 79) x = 79;
    if (y < 0) y = 0;
    if (y > 24) y = 24;
    vga_pos = (y * 80 + x);
    update_cursor(tty);
}

void handle_vga_ansi_sgr(struct tty *tty, int param){
    switch(param){
        case 0:	// reset
            tty->ansi_sgr = 0x0700; // white on black
            break;
        case 1:	// bold
            tty->ansi_sgr |= 0x0800;
            break;
        case 30: // black foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0000;
            break;
        case 31: // red foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0400;
            break;
        case 32: // green foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0200;
            break;
        case 33: // yellow foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0600;
            break;
        case 34: // blue foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0100;
            break;
        case 35: // magenta foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0500;
            break;
        case 36: // cyan foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0300;
            break;
        case 37: // white foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0700;
            break;

        case 40: // black background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x0000;
            break;
        case 41: // red background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x4000;
            break;
        case 42: // green background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x2000;
            break;
        case 43: // yellow background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x6000;
            break;
        case 44: // blue background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x1000;
            break;
        case 45: // magenta background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x5000;
            break;
        case 46: // cyan background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x3000;
            break;
        case 47: // white background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x7000;
            break;

        case 90: // hi black foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0800;
            break;
        case 91: // hi red foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0C00;
            break;
        case 92: // hi green foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0A00;
            break;
        case 93: // hi yellow foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0E00;
            break;
        case 94: // hi blue foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0900;
            break;
        case 95: // hi magenta foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0D00;
            break;
        case 96: // hi cyan foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0B00;
            break;
        case 97: // hi white foreground
            tty->ansi_sgr = (tty->ansi_sgr & 0xF8FF) | 0x0F00;
            break;

        case 100: // hi black background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x8000;
            break;
        case 101: // hi red background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0xC000;
            break;
        case 102: // hi green background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0xA000;
            break;
        case 103: // hi yellow background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0xE000;
            break;
        case 104: // hi blue background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0x9000;
            break;
        case 105: // hi magenta background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0xD000;
            break;
        case 106: // hi cyan background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0xB000;
            break;
        case 107: // hi white background
            tty->ansi_sgr = (tty->ansi_sgr & 0x0FFF) | 0xF000;
            break;
    }
}

void handle_vga_ansi_sgr_sequence(struct tty *tty, int params[], int count){
    for (int i = 0; i < count; i++)
        handle_vga_ansi_sgr(tty, params[i]);
}

void handle_ansi_clear(struct tty *tty, int param){
    if (param == 0){	// clear from cursor to end
        for (int i = vga_pos; i < 80*25; i++){
            if (tty->attached_console && tty->num == active_tty)
                crt[i] = ' ' | tty->ansi_sgr;
        }
    } else if (param == 1){	// clear from top to cursor
        for (int i = 0; i <= vga_pos; i++){
            if (tty->attached_console && tty->num == active_tty)
                crt[i] = ' ' | tty->ansi_sgr;
        }
    } else if (param == 2){	// 2J = clear entire screen
        set_cursor(tty, 0, 0);
        for (int i = 0; i < 80*25; i++){
            if (tty->attached_console && tty->num == active_tty)
                crt[i] = ' ' | tty->ansi_sgr;
        }
    }
}


/*
 * Pretty things up before putting characters down to the screen
 */
void termio_putc(struct tty *tty, char c){
    int x, y, start, end, n = 1;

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
                                y = vga_pos / 80;
                                y -= n;
                                set_cursor(tty, vga_pos % 80, y);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'B') {
                                y = vga_pos / 80;
                                y += n;
                                set_cursor(tty, vga_pos % 80, y);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'C') {
                                vga_pos++;
                                update_cursor(tty);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'D') {
                                vga_pos--;
                                update_cursor(tty);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'E') {
                                y = vga_pos / 80;
                                y += n;
                                set_cursor(tty, 0, y);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'F') {
                                y = vga_pos / 80;
                                y -= n;
                                set_cursor(tty, 0, y);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'G') {
                                y = vga_pos / 80;
                                y += n;
                                set_cursor(tty, y, vga_pos / 80);
                                tty->ansi_state = ANSI_NORMAL;
                                return;
                            } else if (c == 'K') {
                                y = vga_pos / 80;
                                start = vga_pos;
                                end = y * 80 + tty->winsize.ws_col;
                                for (int i = start; i < end; i++)
                                    crt[i] = ' ';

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
                                    n = tty->ansi_params[0];
                                    y = vga_pos / 80;
                                    y -= n;
                                    set_cursor(tty, vga_pos % 80, y);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'B') {
                                    n = tty->ansi_params[0];
                                    y = vga_pos / 80;
                                    y += n;
                                    set_cursor(tty, vga_pos % 80, y);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'C') {
                                    n = tty->ansi_params[0];
                                    x = vga_pos % 80;
                                    x += n;
                                    set_cursor(tty, x, vga_pos / 80);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'D') {
                                    n = tty->ansi_params[0];
                                    x = vga_pos % 80;
                                    x -= n;
                                    set_cursor(tty, x, vga_pos / 80);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'E') {
                                    n = tty->ansi_params[0];
                                    y = vga_pos / 80;
                                    y += n;
                                    set_cursor(tty, 0, y);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'F') {
                                    n = tty->ansi_params[0];
                                    y = vga_pos / 80;
                                    y -= n;
                                    set_cursor(tty, 0, y);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'G') {
                                    set_cursor(tty, tty->ansi_params[0]-1, vga_pos / 80);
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
                                    set_cursor(tty, col, row);
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if (c == 'K') {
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
                                    }
                                    tty->ansi_state = ANSI_NORMAL;
                                    return;
                                } else if ((c == 'h' || c == 'l') && tty->ansi_private){
                                    int param = tty->ansi_params[0];

                                    if (param == 25){
                                        if (c == 'h'){	// show cursor
                                            enable_cursor();
                                        } else {	// hide cursor
                                            hide_cursor();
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
