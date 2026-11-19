/**
 * @file        strcpy.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "string.h"

char *strcpy(char *__restrict dst, const char *__restrict src) {
    memcpy(dst, src, strlen(src) + 1);
    return dst;
}
