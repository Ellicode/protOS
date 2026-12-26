/**
 * @file        proc.c
 * @brief       Processes source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <fcntl.h>
#include "user/elf.h"
#include "user/proc.h"
#include "sched/thread.h"
#include "mem/vmm.h"
#include "mem/heap.h"
#include "utils/ll.h"
#include "debug/logger.h"
#include "boot.h"
#include "dt/gdt.h"

process_t *g_processes;
pid_t current_pid = 0;

static void stack_push_u64(process_t *proc, uintptr_t *rsp, uint64_t val) {
    *rsp -= sizeof(uint64_t);
    void *phys = vmm_virt_to_phys((uint64_t *)(proc->cr3 + g_boot_info.hhdm), (void *)*rsp);
    void *dst = (phys + g_boot_info.hhdm);
    *(uint64_t*)dst = val;
}

static uintptr_t stack_push_str(process_t *proc, uintptr_t *rsp, const char *str) {
    size_t len = strlen(str) + 1;
    *rsp -= len;
    void *phys = vmm_virt_to_phys((uint64_t *)(proc->cr3 + g_boot_info.hhdm), (void *)*rsp);
    void *dst = (phys + g_boot_info.hhdm);
    memcpy(dst, str, len);
    return *rsp;
}

static uintptr_t stack_setup(process_t *proc, uintptr_t *rsp, char *argv[], char *envp[]) {
    if (argv == NULL || envp == NULL || proc == NULL || rsp == NULL) { return -1; }

    int argc = 0;
    int envc = 0;

    while (envp[envc] != NULL) { envc++; }
    while (argv[argc] != NULL) { argc++; }

    uintptr_t *envp_ptrs = kalloc(sizeof(uintptr_t) * envc);
    uintptr_t *argv_ptrs = kalloc(sizeof(uintptr_t) * argc);

    for (int i = 0; i < envc; i++) {
        envp_ptrs[i] = stack_push_str(proc, rsp, envp[i]);
    }

    for (int j = 0; j < argc; j++) {
        argv_ptrs[j] = stack_push_str(proc, rsp, argv[j]);
    }

    *rsp &= ~0xFULL;

    stack_push_u64(proc, rsp, 0);
    for (int k = envc; k > 0; k--) {
        stack_push_u64(proc, rsp, envp_ptrs[k - 1]);
    }

    stack_push_u64(proc, rsp, 0);
    for (int l = argc; l > 0; l--) {
        stack_push_u64(proc, rsp, argv_ptrs[l - 1]);
    }

    stack_push_u64(proc, rsp, (uint64_t)argc);

    kfree(envp_ptrs);
    kfree(argv_ptrs);

    return *rsp;
}

int spawn(char *path, char *argv[], char *envp[]) {
    if (path == NULL) { return EINVAL; }

    kdebug("Spawning process \"%s\"", path);

    elf_t *elf = kalloc(sizeof(elf_t));
    if (elf == NULL) { return ENOMEM; }
    
    int open_ret = elf_open(path, elf);
    if (open_ret != 0) {
        kerror("Could not open ELF file: %s", strerror(open_ret));
        kfree(elf);
        return open_ret;
    }

    uint64_t *pml4 = vmm_create_pml4();
    if (pml4 == NULL) {
        kerror("Could not create PML4");
        kfree(elf);
        return ENOMEM;
    }

    uint64_t entry = elf_load(elf, pml4);

    process_t *proc = kalloc(sizeof(process_t));
    if (proc == NULL) {
        kfree(elf);
        vmm_destroy_pml4(pml4);
        return ENOMEM;
    }

    proc->id        = ++current_pid;
    proc->cr3       = (uint64_t)pml4 - g_boot_info.hhdm;
    proc->path      = path;
    proc->cwd       = (g_curr_thread != NULL && g_curr_thread->proc != NULL) ? g_curr_thread->proc->cwd : g_rootfs->root;
    proc->kstack    = kalloc(KERNEL_STACK_SIZE);
    proc->fds       = (file_descriptor_t **)kalloc(sizeof(file_descriptor_t *) * PROC_MAX_FDS);

    if (g_curr_thread != NULL && g_curr_thread->proc != NULL && g_curr_thread->proc->fds != NULL) {
        memcpy(proc->fds, g_curr_thread->proc->fds, sizeof(file_descriptor_t *) * PROC_MAX_FDS);
    } else {
        proc_open(proc, "/dev/tty0", O_RDONLY); // stdin
        proc_open(proc, "/dev/tty0", O_WRONLY); // stdout
        proc_open(proc, "/dev/tty0", O_WRONLY); // stderr
    }

    LL_APPEND(proc, g_processes);

    thread_t *thread = uthread_create(proc, (void *)entry);
    if (thread == NULL) {
        kfree(elf);
        vmm_destroy_pml4(pml4);
        LL_UNLINK(proc, g_processes);
        kfree(proc);
        return ENOMEM;
    }
    thread->proc = proc;
    if (stack_setup(proc, &thread->ctx->rsp, argv, envp) == (uintptr_t)NULL) {
        kfree(elf);
        vmm_destroy_pml4(pml4);
        kfree(thread->ctx);
        kfree(thread);
        LL_UNLINK(proc, g_processes);
        kfree(proc);
        return -1;
    }

    thread_wrapper_t *wrapper = kalloc(sizeof(thread_wrapper_t));
    if (wrapper == NULL) {
        kfree(elf);
        vmm_destroy_pml4(pml4);
        kfree(thread->ctx);
        kfree(thread);
        LL_UNLINK(proc, g_processes);
        kfree(proc);
        return ENOMEM;
    }

    wrapper->thread = thread;
    LL_APPEND(wrapper, proc->threads);

    return 0;
}

void proc_destroy(process_t *proc) {
    uint64_t *proc_pml4 = (uint64_t *)(proc->cr3 + g_boot_info.hhdm);
    int ret = vmm_destroy_pml4(proc_pml4);
    if (ret != 0) { 
        kwarn("Failed to destroy process PML4: %s", strerror(ret));
    }

    for (int i = 0; i < PROC_MAX_FDS - 1; i++) {
        if (proc->fds[i] == NULL) { break; }
        proc_close(proc, i);
    }

    LL_UNLINK(proc, g_processes);
    kfree(proc->kstack);
    kfree(proc);
}

void proc_stop(process_t *proc) {
    thread_wrapper_t *current = proc->threads;
    thread_wrapper_t *next = NULL;
    while (current != NULL) {
        next = current->next;
        thread_stop(current->thread);
        kfree(current);
        current = next;
    }
}

int proc_open(process_t *proc, const char *path, int oflag) {
    if (proc == NULL || path == NULL) { return -EINVAL; }

    file_descriptor_t *fd = NULL;

    int ret = kopen(proc->cwd, path, oflag, &fd);
    if (ret != 0) { return -ret; }

    for (int i = 0; i < PROC_MAX_FDS; i++) {
        file_descriptor_t *fd_local = proc->fds[i];
        if (fd_local == NULL) {
            proc->fds[i] = fd;
            return i;
        }
    }

    return -ENFILE;
}

int proc_close(process_t *proc, int fd) {
    if (proc == NULL) { return EINVAL; }

    file_descriptor_t *fd_obj = proc->fds[fd];
    if (fd_obj == NULL) { return EBADF; }

    int ret = kclose(fd_obj);
    if (ret != 0) { return -ret; }

    proc->fds[fd] = NULL;

    return 0;
}