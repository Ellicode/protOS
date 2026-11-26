/**
 * @file        fcntl.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "sys/syscall.h"

int open(const char *path, int oflag, ...) {
    return (int)syscall(SYS_OPEN, (uint64_t)path, oflag, 0, 0, 0, 0);
}