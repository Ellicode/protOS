/**
 * @file        memmove.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include <stdint.h>
#include "string.h"

void *memmove(void *dst, const void *src, size_t len) {
    uint8_t *d = dst;
    const uint8_t *s = src;

    if (d == s || len == 0) { return dst; }

    if (d < s || d >= s + len) {
        return memcpy(dst, src, len);
    }

    d += len;
    s += len;

    size_t tail = len % 8;
    while (tail--) {
        *--d = *--s;
    }

    size_t qwords = len / 8;
    while (qwords--) {
        d -= 8;
        s -= 8;
        *(uint64_t *)d = *(const uint64_t *)s;
    }
    return dst;
}
