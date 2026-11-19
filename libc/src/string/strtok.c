/**
 * @file        strtok.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "string.h"

char *strtok(char *__restrict s, const char *__restrict delim) {
    static char *saveptr = NULL;
    return strtok_r(s, delim, &saveptr);
}
