/**
 * @file        stdlib.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "stdlib.h"
#include "sys/syscall.h"

void exit(int status) {
    syscall(SYS_EXIT, status, 0, 0, 0, 0, 0);

    for (;;) {
    }
}