/**
 * @file        printf.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "stdio.h"
#include "unistd.h"
#include "string.h"

int printf(const char *restrict format, ...) {
    va_list args;
    va_start(args, format);
    
    char buffer[1024];
    int ret = vsnprintf(buffer, sizeof(buffer), format, args);

    va_end(args);

    write(1, buffer, strlen(buffer)); // TODO: replace with stdout
    return ret;
};