/**
 * @file        atoi.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "stdlib.h"

int atoi(const char *nptr) {
    return (int)strtol(nptr, (char **)NULL, 10);
}
