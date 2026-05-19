#include <types.h>
#include <defs.h>
#include <proc.h>
#include <ioctls.h>
#include <errno.h>
#include <tty.h>
#include <x86.h>
#include <screen.h>

int ioctl_get_winsize(struct winsize *ws) {
    struct tty *tty;
    if (!ws) return -EINVAL;

    if (myproc()->tty < 0)
        return -ENOTTY;

    tty = &ttys[myproc()->tty];

    ws->ws_row = tty->winsize.ws_row;
    ws->ws_col = tty->winsize.ws_col;
    ws->ws_xpixel = tty->winsize.ws_xpixel;
    ws->ws_ypixel = tty->winsize.ws_ypixel;

    return 0;
}

int ioctl_get_termios(struct termios *termios){
    struct tty *tty;

    if (!termios)
        return -EINVAL;

    if (myproc()->tty < 0)
        return -ENOTTY;

    tty = &ttys[myproc()->tty];

    termios->c_iflag = tty->termios.c_iflag;
    termios->c_oflag = tty->termios.c_oflag;
    termios->c_cflag = tty->termios.c_cflag;
    termios->c_lflag = tty->termios.c_lflag;
    termios->c_line = tty->termios.c_line;

    for (int i = 0; i < NCCS; i++)
        termios->c_cc[i] = tty->termios.c_cc[i];

    termios->__c_ispeed = tty->termios.__c_ispeed;
    termios->__c_ospeed = tty->termios.__c_ospeed;
    return 0;
}

int ioctl_set_termios(struct termios *termios){
    struct tty *tty;

    if (!termios)
        return -EINVAL;

    if (myproc()->tty < 0)
        return -ENOTTY;

    tty = &ttys[myproc()->tty];

    tty->termios.c_iflag = termios->c_iflag;
    tty->termios.c_oflag = termios->c_oflag;
    tty->termios.c_cflag = termios->c_cflag;
    tty->termios.c_lflag = termios->c_lflag;
    tty->termios.c_line = termios->c_line;

    for (int i = 0; i < NCCS; i++)
        tty->termios.c_cc[i] = termios->c_cc[i];

    tty->termios.__c_ispeed = termios->__c_ispeed;
    tty->termios.__c_ospeed = termios->__c_ospeed;
    return 0;
}

/*
 * placeholder for X
 */
int ioctl_fix_screeninfo(struct fb_fix_screeninfo *finfo){
    if (!finfo)
        return -EINVAL;

    strncpy(finfo->id, "display0", 16);
    finfo->smem_start = real_framebuffer_address;
    finfo->smem_len = SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP;
    finfo->type = FB_TYPE_PACKED_PIXELS;
    finfo->type_aux = 0;
    finfo->visual = FB_VISUAL_TRUECOLOR;
    finfo->xpanstep = 0;
    finfo->ypanstep = 0;
    finfo->ywrapstep = 0;
    finfo->line_length = SCREEN_WIDTH * SCREEN_BYTE_PP;
    finfo->mmio_start = 0;
    finfo->mmio_len = 0;
    finfo->accel = FB_ACCEL_NONE;
    finfo->capabilities = 0;
    return 0;
}

/*
 * placeholder for X
 */
int ioctl_var_screeninfo(struct fb_var_screeninfo *vinfo){
    if (!vinfo)
        return -EINVAL;

    vinfo->xres = SCREEN_WIDTH;
    vinfo->yres = SCREEN_HEIGHT;
    vinfo->xres_virtual = SCREEN_WIDTH;
    vinfo->yres_virtual = SCREEN_HEIGHT;
    vinfo->xoffset = 0;
    vinfo->yoffset = 0;
    vinfo->bits_per_pixel = SCREEN_BPP;
    vinfo->grayscale = 0;
    vinfo->red.offset      = 0;  vinfo->red.length      = 8; vinfo->red.msb_right   = 0;
    vinfo->green.offset    = 8;  vinfo->green.length    = 8; vinfo->green.msb_right = 0;
    vinfo->blue.offset     = 16; vinfo->blue.length     = 8; vinfo->blue.msb_right  = 0;
    vinfo->transp.offset   = 24; vinfo->transp.length   = 8; vinfo->transp.msb_right= 0;
    vinfo->nonstd = 0;
    vinfo->activate = FB_ACTIVATE_NOW;
    vinfo->height = 203;
    vinfo->width = 270;
    vinfo->accel_flags = 0;
    vinfo->pixclock = 39722;
    vinfo->left_margin = 48;
    vinfo->right_margin = 16;
    vinfo->upper_margin = 33;
    vinfo->lower_margin = 10;
    vinfo->hsync_len = 96;
    vinfo->vsync_len = 2;
    vinfo->sync = 0;
    vinfo->vmode = FB_VMODE_NONINTERLACED;
    vinfo->rotate = 0;
    vinfo->colorspace = 0;

    return 0;
}

int ioctl_fill_vstat(struct vt_stat *vt_stat){
    if (!vt_stat)
        return -EINVAL;

    vt_stat->v_active = 1;
    vt_stat->v_signal = 0;
    vt_stat->v_state = 0x0002;

    return 0;
}
