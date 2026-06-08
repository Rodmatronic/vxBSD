#ifndef __SCREEN_H_
#define __SCREEN_H_

#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768
#define SCREEN_BPP 32
#define SCREEN_BYTE_PP (SCREEN_BPP / 8)

#ifndef __ASSEMBLER__
    #define SCREEN_COLS (SCREEN_WIDTH / FONT_WIDTH)
    #define SCREEN_ROWS (SCREEN_HEIGHT / FONT_HEIGHT)
#endif
#endif
