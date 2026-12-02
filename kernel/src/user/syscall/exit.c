/**
 * @file        exit.c
 * @brief       The `exit` syscall
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "user/proc.h"
#include "sched/thread.h"

void sys_exit(int status) {
    (void)status;

    if (g_curr_thread->proc == NULL) { return; }
    proc_stop(g_curr_thread->proc);

    sched_yield();
}