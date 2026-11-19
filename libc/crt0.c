/**
 * @file        crt0.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "stdlib.h"

extern int main();

void _start() { // NOLINT
    main();

    exit(0);
}