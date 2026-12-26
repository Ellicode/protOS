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
    if (g_curr_thread->proc == NULL) { return -EINVAL; }
    if (!user_ptr_validate(path, strlen(path))) { return -EINVAL; }

    process_t *proc = g_curr_thread->proc;
    return proc_open(proc, path, oflag);    
}

int sys_close(int fd) {
    if (fd > PROC_MAX_FDS) { return ERANGE; }

    process_t *proc = g_curr_thread->proc;
    return proc_close(proc, fd);
}

ssize_t sys_write(int fd, const void *buffer, size_t count) {
    if (g_curr_thread->proc == NULL) { return -EINVAL; }
    if (buffer == NULL) { return -EINVAL; }
    if (!user_ptr_validate(buffer, strlen(buffer))) { return -EINVAL; }
    if (fd < 0 || fd > PROC_MAX_FDS) { return -EBADF; } 

    process_t *proc = g_curr_thread->proc;
    file_descriptor_t *fd_obj = proc->fds[fd];
    if (fd_obj == NULL) { return -EBADF; }

    return kwrite(fd_obj, buffer, count);
}

ssize_t sys_read(int fd, void *buffer, size_t count) {
    if (g_curr_thread->proc == NULL) { return -1; }
    if (buffer == NULL) { return EINVAL; }
    if (!user_ptr_validate(buffer, strlen(buffer))) { return EINVAL; }
    if (fd < 0 || fd > PROC_MAX_FDS) { return -EBADF; }

    process_t *proc = g_curr_thread->proc;
    file_descriptor_t *fd_obj = proc->fds[fd];
    if (fd_obj == NULL) { return -EBADF; }

    return kread(fd_obj, buffer, count);
}