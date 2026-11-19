/**
 * @file        strerror.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "string.h"

#define STRERROR_BUFFER_LENGTH 255

char *strerror(int errnum) {
    static char buf[STRERROR_BUFFER_LENGTH];
    strerror_r(errnum, buf, STRERROR_BUFFER_LENGTH);
    return buf;
}