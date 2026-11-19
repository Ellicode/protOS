/**
 * @file        strrchr.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "string.h"

char *strrchr(const char *s, int c) {
    char *last_match = NULL;
    while (*s != '\0') {
        if (*s == (char)c) {
            last_match = (char *)s;
        }
        s++;
    }

    if ((char)c == '\0') {
        return (char *)s;
    }

    return last_match;
}
