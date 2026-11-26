/**
 * @file        font.c
 * @brief       Font rendering utilities source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "ui/vfx.h"
#include "ui/font.h"

void draw_char(
    framebuffer_t *fb,
    char c,
    uint32_t x, uint32_t y,
    uint32_t fg, uint32_t bg
) {
   if (c < ASCII_OFFSET) { return; }

    for (unsigned char row = 0; row < FONT_HEIGHT; row++) {
        unsigned char row_data = g_console_font[c][row];
        for (unsigned char col = 0; col < FONT_WIDTH; col++) {
            char pixel_on = FONT_FLIP_X ? (row_data & (1U << ((FONT_WIDTH - 1U) - col))) : (row_data & 1U << col);
            put_pixel(fb, x + col, y + row, pixel_on ? fg : bg); 
        }
    }
}