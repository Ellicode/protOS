/**
 * @file        memcpy.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>

void *memcpy(void *restrict dest, const void *restrict src, size_t len) {
    void *ret = dest;
    size_t qwords = len / 8;
    size_t tail = len % 8;

    __asm__ volatile("rep movsq"
        : "+D"(dest), "+S"(src), "+c"(qwords)
        :: "memory");

    __asm__ volatile("rep movsb"
        : "+D"(dest), "+S"(src), "+c"(tail)
        :: "memory");

    return ret;
}