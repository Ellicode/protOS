/**
 * @file        snprintf.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include <stdarg.h>
#include "stdio.h"

int snprintf(char *restrict str, size_t size, const char *restrict format, ...) {
    va_list args;
    va_start(args, format);
    
    int result = vsnprintf(str, size, format, args);
    
    va_end(args);
    return result;
}