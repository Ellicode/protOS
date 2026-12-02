/**
 * @file        font.h
 * @brief       Font rendering utilities header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stdint.h>

#include "fonts/ter-u16n.h"
// #include "fonts/xnu-iso.h"

#define ASCII_OFFSET    32
#define ITALIC_SLANT    4

#define FONT_BOLD       (1U << 0U)
#define FONT_DIM        (1U << 1U)
#define FONT_ITALIC     (1U << 2U)
#define FONT_UNDERLINE  (1U << 3U)
#define FONT_INVERSE    (1U << 4U)

void draw_char(
    framebuffer_t *fb,
    char c,
    uint32_t x, uint32_t y,
    uint32_t fg, uint32_t bg,
   unsigned char flags
);