/*
 * The graphical framebuffer for wscons.
 *
 * The framebuffer information is passed down from the
 * multiboot_tag_framebuffer multiboot2 tag, with the
 * framebuffer address mapped within DEVSPACE memory.
 */

#include <kernel/multiboot.h>
#include <kernel/kernel.h>
#include <kernel/types.h>
#include <kernel/tty.h>
#include <kernel/var.h>
#include <kernel/errno.h>
#include <driver/screen.h>
#include <fonts/font.h>
#include <version.h>

static struct fb_rgb fb_rgb = { 0 };
static struct multiboot_tag_framebuffer_common fb_common = { 0 };
static void *fb;
struct multiboot_tag_framebuffer *tag;

char banner[] = KERN_VERSION;

int fb_probe(int minor){
    if (minor != 0) // simple fb driver only supports one screen
        return PROBE_FAILED;
    tag = modget(MULTIBOOT_TAG_TYPE_FRAMEBUFFER);
    if (!tag)
        return PROBE_FAILED;
    return PROBE_OK;
}

void fb_attach(int minor){
    fb_rgb = tag->rgb;
    fb_common = tag->common;
    vars.real_fb_addr = (unsigned int)tag->common.framebuffer_addr;
    fb = (void *)(unsigned int)fb_common.framebuffer_addr;
    framebuffer_clear(vars.printf_bg);
    vars.framebuffer = true;
    printf(banner);
    printf(" %s", arch_names[vars.arch]);
}

void vesa_cursor(struct tty * tty){ // inverted cursor guy
    for (uint32_t y = tty->wscons.cursor_y; y < tty->wscons.cursor_y + FONT_HEIGHT; y++){
        for (uint32_t x = tty->wscons.cursor_x; x < tty->wscons.cursor_x + FONT_WIDTH; x++){
            multiboot_uint32_t pixel = get_pixel(x, y);
            put_pixel(x, y, ~pixel);
        }
    }
}

void vesa_scroll_up(uint16_t lines){
    uint32_t line_size = fb_common.framebuffer_pitch;
    uint32_t copy_height = fb_common.framebuffer_height - lines * FONT_HEIGHT;
    uint8_t *dst = (uint8_t *)fb;
    uint8_t *src = (uint8_t *)fb + lines * FONT_HEIGHT * line_size;

    memmove(dst, src, copy_height * line_size); // move up framebuffer
    memset(dst + copy_height * line_size, vars.printf_bg, lines * FONT_HEIGHT * line_size);  // clear bottom line
}

void vesa_putc(uint16_t x, uint16_t y, unsigned char c, uint32_t fg, uint32_t bg) {
    // UTF-8
    // this will be rewritten later... shouldn't even be here!
    //if ((c & 0xFF) >= 0xC0) // first byte of a unicode character
    //    c = 0x01;
    //if ((c & 0xFF) >= 0x80 && (c & 0xFF) < 0xC0) // trailing characters
    //    return;
    uint16_t* glyph = &fontdata[((uint16_t)c * FONT_HEIGHT)];
    for (int row = 0; row < FONT_HEIGHT; row++) {
        uint16_t line = reverse_uint16(glyph[row]);
        for (int col = 0; col < FONT_WIDTH; col++) {
            put_pixel(x + col, y + row, line & (1 << (col)) ? fg : bg);
        }
    }
}

multiboot_uint32_t get_pixel(uint32_t x, uint32_t y){
    if (x >= fb_common.framebuffer_width || y >= fb_common.framebuffer_height)
        return 0;

    size_t pixel_offset = fb_common.framebuffer_pitch * y + (fb_common.framebuffer_bpp / 8) * x;
    multiboot_uint32_t * pixel = (multiboot_uint32_t *)((uint8_t *)fb + pixel_offset);
    return pixel[0];
}

void put_pixel(uint32_t x, uint32_t y, uint32_t color){
    if (x >= fb_common.framebuffer_width || y >= fb_common.framebuffer_height)
        return;

    size_t pixel_offset = fb_common.framebuffer_pitch * y + (fb_common.framebuffer_bpp / 8) * x;
    multiboot_uint32_t *pixel = (multiboot_uint32_t *)((uint8_t *)fb + pixel_offset);
    *pixel = color;
}

void framebuffer_clear(uint32_t bg){
    memset(fb, bg, fb_common.framebuffer_height * fb_common.framebuffer_pitch);
}

int framebuffer_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size){
    switch (minor){
        default:
            return -ENXIO;
    }
}

int framebuffer_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size){
    uint32_t addr;
    switch (minor){
        case 0: // Framebuffer display 0
            addr = (vars.real_fb_addr + off);
            if (off >= SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP || off + n > SCREEN_WIDTH * SCREEN_HEIGHT * SCREEN_BYTE_PP )
                return -ENOSPC;

            memmove((void*)addr, src, n);
            return n;
        default:
            return -ENXIO;
    }
}
