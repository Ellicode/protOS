/**
 * @file        strtok_r.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "string.h"

char *strtok_r(char *__restrict s, const char *__restrict delim, char **__restrict saveptr) {
    char *str = s != NULL ? s : *saveptr;

    if (str == NULL) {
        return NULL;
    }

    while (*str != '\0' && strchr(delim, *str) != NULL) {
        str++;
    }

    if (*str == '\0') {
        *saveptr = str;
        return NULL;
    }

    char *token = str;

    while (*str != '\0') {
        if (strchr(delim, *str) != NULL) {
            *str = '\0';
            *saveptr = str + 1;
            return token;
        }
        str++;
    }

    *saveptr = str;
    return token;
}
