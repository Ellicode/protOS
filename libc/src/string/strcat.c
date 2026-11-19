/**
 * @file        strcat.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "string.h"

char *strcat(char *__restrict dst, const char *__restrict src) {
    char *d = dst + strlen(dst);
    while ((*d++ = *src++) != '\0') {
    }
    return dst;
}
