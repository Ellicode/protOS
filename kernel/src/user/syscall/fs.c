/**
 * @file        fs.c
 * @brief       Filesystem syscalls
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <string.h>
#include <errno.h>
#include "sched/thread.h"
#include "fs/vfs.h"
#include "user/syscall.h"

int sys_open(const char *path, int oflag) {
    if (g_curr_thread->proc == NULL) { return -1; }
    if (!user_ptr_validate(path, strlen(path))) { return -EINVAL; }

    process_t *proc = g_curr_thread->proc;
    return proc_open(proc, path, oflag);    
}

ssize_t sys_write(int fd, const void *buffer, size_t count) {
    if (g_curr_thread->proc == NULL) { return -1; }
    if (buffer == NULL) { return EINVAL; }
    if (!user_ptr_validate(buffer, strlen(buffer))) { return EINVAL; }

    process_t *proc = g_curr_thread->proc;
    if (fd > proc->next_fd) { return -1; } // TODO: use actual posix error code
    return kwrite(proc->fds[fd], buffer, count);
}

ssize_t sys_read(int fd, void *buffer, size_t count) {
    if (g_curr_thread->proc == NULL) { return -1; }
    if (buffer == NULL) { return EINVAL; }
    if (!user_ptr_validate(buffer, strlen(buffer))) { return EINVAL; }

    process_t *proc = g_curr_thread->proc;
    if (fd < 0 || fd >= proc->next_fd) { return -1; }
    return kread(proc->fds[fd], buffer, count);
}