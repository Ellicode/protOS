/**
 * @file        debug.c
 * @brief       Debug syscalls
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "sched/thread.h"
#include "user/syscalls.h"
#include "std/string.h"
#include "string.h"
#include "debug/logger.h"
#include "mem/heap.h"

void sys_dbg_log(char *msg) {
    if (g_curr_thread->proc == NULL) { return; }
    if (!user_ptr_validate(msg, strlen(msg))) { return; }

    char *msg_dup = strdup(msg);
    kdebug("\e[90m(%s)\e[0m %s", g_curr_thread->proc->path, msg_dup);

    kfree(msg_dup);
}