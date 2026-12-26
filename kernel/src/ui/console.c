/**
 * @file        console.c
 * @brief       Console rendering source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stdio.h>
#include <stddef.h>
#include "boot.h"
#include "ui/font.h"
#include "ui/console.h"
#include "ui/vfx.h"
#include "drivers/serial.h"
#include "std/string.h"
#include "string.h"
#include "mem/heap.h"
#include "debug/logger.h"
#include "utils/ticketlock.h"

const uint32_t color_palette_dim[] = {
    0x00000000,
    0x88000000,
    0x00CC0000,
    0x88880000,
    0x00008800,
    0x88008800,
    0x00888800,
    0x88888800,
};

const uint32_t color_palette[] = {
    0x00000000,
    0xCC000000,
    0x00CC0000,
    0xCC770000,
    0x0000CC00,
    0xCC00CC00,
    0x00CCCC00,
    0xCCCCCC00,
};

const uint32_t color_palette_bright[] = {
    0x55555500,
    0xFF555500,
    0x55FF5500,
    0xFFFF5500,
    0x5555FF00,
    0xFF55FF00,
    0x55FFFF00,
    0xFFFFFF00,
};

uint64_t cursor_row     = 0; 
uint64_t cursor_col     = 0;
uint32_t current_fg     = color_palette[7];
uint32_t current_bg     = color_palette[0];
char cursor_visibility  = 0;
char bright             = 0;
char is_fbcon_init      = 0;
unsigned char flags     = 0;
ticketlock_t console_lock = (ticketlock_t){ 0 };
framebuffer_t *console_backbuffer = NULL;

void scroll_y(int cols) {
    if (!is_fbcon_init) { return; }
    if (cols == 0) { return; }

    int lock1r = ticketlock_lock(&console_lock);

    uint8_t *fb_base = (uint8_t *)console_backbuffer->address;
    uint32_t fb_width = console_backbuffer->width;
    uint32_t fb_height = console_backbuffer->height;

    size_t row_bytes = fb_width * sizeof(uint32_t); 
    
    size_t abs_cols = (cols > 0) ? cols : -cols;
    size_t pixel_rows = abs_cols * FONT_HEIGHT;

    if (pixel_rows >= fb_height) {
        memset(fb_base, 0, fb_height * row_bytes);
        return;
    }

    size_t offset_bytes = pixel_rows * row_bytes;
    size_t bytes_to_move = (fb_height - pixel_rows) * row_bytes;

    if (cols > 0) {
        memmove(
            fb_base, 
            fb_base + offset_bytes, 
            bytes_to_move
        );
        memset(
            fb_base + bytes_to_move, 
            0, 
            offset_bytes
        );
    } else {
        memmove(
            fb_base + offset_bytes, 
            fb_base, 
            bytes_to_move
        );
        memset(
            fb_base, 
            0, 
            offset_bytes
        );
    }

    memcpy(g_boot_info.framebuffer.address, console_backbuffer->address, console_backbuffer->pitch * console_backbuffer->height);

    ticketlock_unlock(&console_lock, lock1r);
}

void render_cursor() {
    if (!is_fbcon_init) { return; }
    invert_rect(&g_boot_info.framebuffer, cursor_col * FONT_WIDTH, cursor_row * FONT_HEIGHT, FONT_WIDTH, FONT_HEIGHT);
    invert_rect(console_backbuffer, cursor_col * FONT_WIDTH, cursor_row * FONT_HEIGHT, FONT_WIDTH, FONT_HEIGHT);
}

void print_char(char c) {
    uint64_t max_cols = g_boot_info.framebuffer.width / FONT_WIDTH;
    uint64_t max_rows = g_boot_info.framebuffer.height / FONT_HEIGHT;

    if (cursor_visibility == 1) { render_cursor(); }

    switch (c) {
        case '\n':
            cursor_col = 0;
            cursor_row++;
            break;
        case '\b':
            if (cursor_col > 0) {
                cursor_col--;
            }
            break;
        case '\t':
            cursor_col = ((cursor_col / TAB_WIDTH) + 1) * TAB_WIDTH;            
            if (cursor_col >= max_cols) {
                cursor_col = 0;
                cursor_row++;
            }
            break;
        case '\r':
            break;
        default:
            draw_char(&g_boot_info.framebuffer, c, cursor_col * FONT_WIDTH, cursor_row * FONT_HEIGHT, current_fg, current_bg, flags);
            draw_char(console_backbuffer, c, cursor_col * FONT_WIDTH, cursor_row * FONT_HEIGHT, current_fg, current_bg, flags);
            cursor_col++;
            if (cursor_col >= max_cols) {
                cursor_col = 0;
                cursor_row++;
            }
            break;
    }

    if (cursor_row >= max_rows) {
        scroll_y(1);
        cursor_row = max_rows - 1;
    }

    if (cursor_visibility == 1) { render_cursor(); }
}

void set_color(uint32_t fg, uint32_t bg) {
    current_fg = fg;
    current_bg = bg;
}

void show_cursor() {
    if (cursor_visibility == 0) { render_cursor(); }
    cursor_visibility = 1;
}

void hide_cursor() {
    if (cursor_visibility == 1) { render_cursor(); }
    cursor_visibility = 0;
}

void toggle_cursor() {
    if (cursor_visibility == 0) { show_cursor(); }
    else { hide_cursor(); }
}

void set_cursor(uint32_t x, uint32_t y) {
    uint64_t max_cols = g_boot_info.framebuffer.width / FONT_WIDTH;
    uint64_t max_rows = g_boot_info.framebuffer.height / FONT_HEIGHT;

    if (x > max_cols || y > max_rows) { return; }

    if (cursor_visibility == 1) { render_cursor(); }
    cursor_col = x;
    cursor_row = y;
    if (cursor_visibility == 1) { render_cursor(); }
}

void print(const char *str) {
    size_t len = strlen(str);
    size_t i = 0;
    while (i < len) {
        serial_write(str[i]);
        if (is_fbcon_init) { 
            if (str[i] == '\e' && str[i + 1] == '[') {
                volatile int args[16] = { 0 };
                int arg_len = 0;
                i += 2; // Skip \e and [
                serial_write('\e');
                serial_write('[');
                while (i < len) {
                    serial_write(str[i]);
                    if (str[i] == ';') {
                        if (arg_len < 15) { arg_len++; }
                    } else if (str[i] >= '0' && str[i] <= '9') {
                        args[arg_len] = (args[arg_len] * 10) + (str[i] - '0');
                    } else if (str[i] == 'm') {
                        for (int j = 0; j <= arg_len; j++) {
                            int arg = args[j];
                            if (arg == 0) { // Reset escape code
                                flags = 0;
                                set_color(color_palette[7], color_palette[0]);
                            } else if (arg == 1) {
                                flags |= FONT_BOLD;
                            } else if (arg == 2) {
                                flags |= FONT_DIM;
                            } else if (arg == 3) {
                                flags |= FONT_ITALIC;
                            } else if (arg == 4) {
                                flags |= FONT_UNDERLINE;
                            } else if (arg == 7) {
                                flags |= FONT_INVERSE;
                            } else if (arg >= 90 && arg <= 97) {
                                current_fg = color_palette_bright[arg - 90];
                            } else if (arg >= 100 && arg <= 107) {
                                current_bg = color_palette_bright[arg - 100];
                            } else if (arg >= 30 && arg <= 37) {
                                current_fg = color_palette[arg - 30];
                            } else if (arg >= 40 && arg <= 47) {
                                current_bg = color_palette[arg - 40];
                            } else if (arg == 38) {
                                if (args[j + 1] == 2) { // 24 bit color mode
                                    current_fg = rgb(args[j + 2], args[j + 3], args[j + 4]);
                                }
                                j += 4;
                            } else if (arg == 48) {
                                if (args[j + 1] == 2) { // 24 bit color mode
                                    current_bg = rgb(args[j + 2], args[j + 3], args[j + 4]);
                                }
                                j += 4;
                            }
                        }
                        i++;
                        break;
                    } else if (str[i] == 'A') { // Move cursor up
                        cursor_row -= args[0] == 0 ? 1 : args[0];
                        set_cursor(cursor_row, cursor_col);
                        i++;
                        break;
                    } else if (str[i] == 'B') { // Move cursor down
                        cursor_row += args[0] == 0 ? 1 : args[0];
                        set_cursor(cursor_row, cursor_col);
                        i++;
                        break;
                    } else if (str[i] == 'C') { // Move cursor right
                        cursor_col += args[0] == 0 ? 1 : args[0];
                        set_cursor(cursor_row, cursor_col);
                        i++;
                        break;
                    } else if (str[i] == 'D') { // Move cursor left
                        cursor_col -= args[0] == 0 ? 1 : args[0];
                        set_cursor(cursor_row, cursor_col);
                        i++;
                        break;
                    } else if (str[i] == 'E') { // Move cursor to the next line
                        cursor_row += args[0] == 0 ? 1 : args[0];
                        set_cursor(cursor_row, 0);
                        i++;
                        break;
                    } else if (str[i] == 'F') { // Move cursor to the previous line
                        cursor_row -= args[0] == 0 ? 1 : args[0];
                        set_cursor(cursor_row, 0);
                        i++;
                        break;
                    } else if (str[i] == 'H') { // Set cursor position
                        int x = args[0];
                        int y = args[1];
                        set_cursor(x, y);
                        i++;
                        break;
                    } else if (str[i] == 'S') { // Scroll up
                        int cols = args[0] == 0 ? 1 : args[0];
                        scroll_y(cols);
                    } else if (str[i] == 'T') { // Scroll down
                        int cols = args[0] == 0 ? 1 : args[0];
                        scroll_y(-cols);
                    } else {
                        i++;
                        break;
                    }
                    i++;
                }
            } else {
                print_char(str[i]);
                i++;
            }
        } else { i++; }
    }
}

int kprintf(const char *restrict format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    int ret = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    print(buffer);
    return ret;
}

int fbcon_init() {
    if (!is_heap_init) {
        kwarn("Heap is required to be initialized to allocate the backbuffer");
        return 1;
    }

    console_backbuffer = kalloc(sizeof(framebuffer_t));
    if (console_backbuffer == NULL) { 
        return 1; 
    }
    
    console_backbuffer->width = g_boot_info.framebuffer.width;
    console_backbuffer->height = g_boot_info.framebuffer.height;
    console_backbuffer->pitch = g_boot_info.framebuffer.pitch;
    console_backbuffer->bpp = g_boot_info.framebuffer.bpp;
    console_backbuffer->red_mask_size = g_boot_info.framebuffer.red_mask_size;
    console_backbuffer->red_mask_shift = g_boot_info.framebuffer.red_mask_shift;
    console_backbuffer->green_mask_size = g_boot_info.framebuffer.green_mask_size;
    console_backbuffer->green_mask_shift = g_boot_info.framebuffer.green_mask_shift;
    console_backbuffer->blue_mask_size = g_boot_info.framebuffer.blue_mask_size;
    console_backbuffer->blue_mask_shift = g_boot_info.framebuffer.blue_mask_shift;

    console_backbuffer->address = kalloc(console_backbuffer->pitch * console_backbuffer->height);
    if (console_backbuffer->address == NULL) {
        kfree(console_backbuffer);
        console_backbuffer = NULL;
        return 1;
    }

    is_fbcon_init = 1;
    
    kdebug("\e[40m   \e[41m   \e[42m   \e[43m   \e[44m   \e[45m   \e[46m   \e[47m   \e[0m");
    kdebug("\e[100m   \e[101m   \e[102m   \e[103m   \e[104m   \e[105m   \e[106m   \e[107m   \e[0m");
    
    return 0;
}