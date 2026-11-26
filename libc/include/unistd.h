/**
 * @file        errno.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>
#include "sys/types.h"

ssize_t write(int fd, const void *buffer, size_t count);

ssize_t read(int fd, void *buffer, size_t count);