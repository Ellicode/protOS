/**
 * @file        vfx.c
 * @brief       Visual effects utilities source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "ui/vfx.h"

// Gets the color value compatible with the current framebuffer format
uint32_t get_direct_color(framebuffer_t *fb, uint32_t color) {
    uint32_t direct_color = 0;
    direct_color =
            ((color >> 24U) >>
            (8U - fb->red_mask_size)) <<
            fb->red_mask_shift;
    direct_color |=
            ((color >> 16U & 0xFFU) >>
            (8U - fb->green_mask_size)) <<
            fb->green_mask_shift;
    direct_color |=
            ((color >> 8U & 0xFFU) >>
            (8U - fb->blue_mask_size)) <<
            fb->blue_mask_shift;

    return direct_color;
}


static inline void write_pixel(
    framebuffer_t *fb,
    uint8_t *pixel,
    uint32_t color
) {
    uint32_t direct = get_direct_color(fb, color);

    switch (fb->bpp) {
        case 32:
            *(uint32_t *)pixel = direct;
            break;
        case 16:
            *(uint16_t *)pixel = (uint16_t)direct;
            break;
        case 8:
            *pixel = (uint8_t)direct;
            break;
    }
}

// Draws a singular pixel to the framebuffer.
void put_pixel(
    framebuffer_t *fb,
    uint32_t x, uint32_t y, 
    uint32_t color
) {
    if (fb == NULL || fb->address == NULL) { return; }
    if (x >= fb->width || y >= fb->height) { return; }

    void *fb_ptr = fb->address + (y * fb->pitch) + (x * fb->bpp / 8);
    
    write_pixel(fb, fb_ptr, color);
}

void fill_rect(
    framebuffer_t *fb,
    uint32_t x, uint32_t y,
    uint32_t w, uint32_t h,
    uint32_t color
) {
    if (fb == NULL || fb->address == NULL) { return; }

    uint32_t width = fb->width;
    uint32_t height = fb->height;

    // Clip rectangle
    if (x >= width || y >= height) { return; }
    if (w > width - x) { w = width - x; }
    if (h > height - y) { h = height - y; }

    uint8_t *fb_base = (uint8_t *)fb->address;
    uint32_t pitch = fb->pitch;
    uint32_t bytes_per_pixel = fb->bpp / 8;

    for (uint32_t row = y; row < y + h; row++) {
        uint8_t *row_ptr = fb_base + (row * pitch);
        uint8_t *pixel = row_ptr + (x * bytes_per_pixel);

        for (uint32_t col = 0; col < w; col++) {
            write_pixel(fb, pixel, color);

            pixel += bytes_per_pixel;
        }
    }
}

void invert_rect(
    framebuffer_t *fb,
    uint32_t x, uint32_t y,
    uint32_t w, uint32_t h
) {
    if (fb == NULL || fb->address == NULL) { return; }

    uint32_t width = fb->width;
    uint32_t height = fb->height;

    // Clip rectangle
    if (x >= width || y >= height) { return; }
    if (w > width - x) { w = width - x; }
    if (h > height - y) { h = height - y; }

    uint8_t *fb_base = (uint8_t *)fb->address;
    uint32_t pitch = fb->pitch;
    uint32_t bytes_per_pixel = fb->bpp / 8;

    for (uint32_t row = y; row < y + h; row++) {
        
        uint8_t *row_ptr = fb_base + (row * pitch);
        uint32_t *pixel = (uint32_t *)(row_ptr + (x * bytes_per_pixel));

        for (uint32_t col = 0; col < w; col++) {
            *pixel ^= 0x00FFFFFFU;

            pixel++; 
        }
    }
}

uint32_t rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return ((uint32_t)r << 24U) | ((uint32_t)g << 16U) | ((uint32_t)b << 8U) | (uint32_t)a;
}

uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return rgba(r, g, b, 0xFFU);
}
