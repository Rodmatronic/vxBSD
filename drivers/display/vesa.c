#include <multiboot.h>
#include <defs.h>
#include <types.h>
#include <x86.h>
#include <memlayout.h>

static struct fb_rgb fb_rgb = { 0 };
static struct multiboot_tag_framebuffer_common fb_common = { 0 };
static void *fb;

void screen_init(struct multiboot_tag_framebuffer *tag){
    fb_rgb = tag->rgb;
    fb_common = tag->common;
    fb = (void *)(unsigned int)fb_common.framebuffer_addr;
}

void put_pixel(uint32_t x, uint32_t y, uint32_t color){
    if (x >= fb_common.framebuffer_width || y >= fb_common.framebuffer_height) {
        return;
    }

    size_t pixel_offset =
    fb_common.framebuffer_pitch * y + (fb_common.framebuffer_bpp / 8) * x;
    multiboot_uint32_t *pixel = (multiboot_uint32_t *)((uint8_t *)fb + pixel_offset);
    *pixel = color;
}
