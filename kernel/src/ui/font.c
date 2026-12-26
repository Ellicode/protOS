/**
 * @file        font.c
 * @brief       Font rendering utilities source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "ui/vfx.h"
#include "ui/font.h"

uint32_t dim(uint32_t color) {
    uint32_t r1 = (color >> 24U) & 0xFFU;
    uint32_t g1 = (color >> 16U) & 0xFFU;
    uint32_t b1 = (color >> 8U) & 0xFFU;

    uint32_t r2 = r1 / 2;
    uint32_t g2 = g1 / 2;
    uint32_t b2 = b1 / 2;

    return rgb(r2, g2, b2);
}

void draw_char(
    framebuffer_t *fb,
    char c,
    uint32_t x, uint32_t y,
    uint32_t fg, uint32_t bg,
    unsigned char flags
) {
    if (c < ASCII_OFFSET) { return; }

    fg = (flags & FONT_DIM) ? dim(fg) : fg;

    if (bg != 0x00000000 || c == ' ') {
        fill_rect(fb, x, y, FONT_WIDTH, FONT_HEIGHT, bg);
    }

    for (size_t row = 0; row < FONT_HEIGHT; row++) {
        unsigned char row_data = g_console_font[(int)c][row];
        for (size_t col = 0; col < FONT_WIDTH; col++) {
            char pixel_on = FONT_FLIP_X ? (row_data & (1U << ((FONT_WIDTH - 1U) - col))) : (row_data & 1U << col);
            uint32_t pixel_x = x + col - (flags & FONT_ITALIC ? row / ITALIC_SLANT : 0);
            uint32_t pixel_y = y + row;

            if (pixel_on) {
                put_pixel(fb, pixel_x, pixel_y, fg); 
                if (flags & FONT_BOLD) {
                    put_pixel(fb, pixel_x + 1, pixel_y, fg);   
                }
            }

            if (flags & FONT_UNDERLINE) {
                put_pixel(fb, x + col, y + FONT_HEIGHT - 2, fg);
            }
        }
    }

    if (flags & FONT_INVERSE) {
        invert_rect(fb, x, y, FONT_WIDTH, FONT_HEIGHT);
    }
}