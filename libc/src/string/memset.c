/**
 * @file        memset.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include <stdint.h>
#include "string.h"

void *memset(void *dst, int val, size_t len) {
    void *ret = dst;
    uint64_t pattern = (uint8_t)val * 0x0101010101010101ULL;
    size_t qwords = len / 8;
    size_t tail = len % 8;

    __asm__ volatile("rep stosq"
        : "+D"(dst), "+c"(qwords)
        : "a"(pattern)
        : "memory");

    __asm__ volatile("rep stosb"
        : "+D"(dst), "+c"(tail)
        : "a"(val)
        : "memory");

    return ret;
}
