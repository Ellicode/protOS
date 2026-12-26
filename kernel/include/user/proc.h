/**
 * @file        proc.h
 * @brief       Processes header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <sys/types.h>
#include "fs/vfs.h"
#include "sched/thread.h"

#define USER_STACK_BASE         0x0000100000000000ULL
#define USER_STACK_SIZE         0x100000ULL

#define KERNEL_STACK_SIZE       0x4000ULL

#define USER_HEAP_BASE          0x0000200000000000ULL
#define USER_HEAP_MIN_SIZE      0x0000000000004000ULL // 16k
#define USER_HEAP_MAX_SIZE      0x00000FFFFFFFFFFFULL

#define USER_SPACE_MAX          0x0000800000000000ULL
#define USER_LOAD_BASE          0x400000

#define PROC_MAX_FDS            256

#define STACK_PUSH(rsp, type, val) {    \
    *(rsp) -= sizeof(type);             \
    *(type *)(*(rsp)) = val;            \
}

typedef struct thread_wrapper_t {
    thread_t                *thread;

    struct thread_wrapper_t *next;
    struct thread_wrapper_t *prev;
} thread_wrapper_t;

struct process_t {
    pid_t               id;
    char                *path;
    
    uid_t               uid;
    gid_t               gid;

    void                *kstack;
    uint64_t            cr3;
    inode_t             *cwd;
    file_descriptor_t   **fds;

    thread_wrapper_t    *threads;
    int                 thread_count;

    struct process_t    *next;
    struct process_t    *prev;
};

int spawn(char *path, char *argv[], char *envp[]);
void proc_destroy(process_t *proc);
void proc_stop(process_t *proc);
int proc_open(process_t *proc, const char *path, int oflag);
int proc_close(process_t *proc, int fd);