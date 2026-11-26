/**
 * @file        unistd.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "sys/types.h"
#include "sys/syscall.h"

ssize_t write(int fd, const void *buffer, size_t count) {
    return (ssize_t)syscall(SYS_WRITE, fd, (uint64_t)buffer, count, 0, 0, 0);
}

ssize_t read(int fd, void *buffer, size_t count) {
    return (ssize_t)syscall(SYS_READ, fd, (uint64_t)buffer, count, 0, 0, 0);
}