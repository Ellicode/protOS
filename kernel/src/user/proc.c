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

int spawn(char *path) {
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
    if (proc == NULL) { return ENOMEM; }

    proc->id = ++current_pid;
    proc->cr3 = (uint64_t)pml4 - g_boot_info.hhdm;
    proc->path = path;
    proc->kstack = kalloc(KERNEL_STACK_SIZE);

    LL_APPEND(proc, g_processes);

    g_tss.rsp0 = (uint64_t)proc->kstack + KERNEL_STACK_SIZE;

    thread_t *thread = uthread_create(proc, (void *)entry);
    thread->proc = proc;

    thread_wrapper_t *wrap = kalloc(sizeof(thread_wrapper_t));
    if (wrap == NULL) {
        kfree(elf);

        LL_UNLINK(proc, g_processes);
        kfree(proc);

        return ENOMEM;
    }

    wrap->thread = thread;
    LL_APPEND(wrap, proc->threads);

    return 0;
}

void proc_destroy(process_t *proc) {
    uint64_t *proc_pml4 = (uint64_t *)(proc->cr3 + g_boot_info.hhdm);
    int ret = vmm_destroy_pml4(proc_pml4);
    if (ret != 0) { 
        kwarn("Failed to destroy process PML4: %s", strerror(ret));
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