/**
 * @file        proc.c
 * @brief       Processes source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "std/errno.h"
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

int spawn(const char *path) {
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
    proc->kstack = kalloc(KERNEL_STACK_SIZE);

    LL_APPEND(proc, g_processes);

    g_tss.rsp0 = (uint64_t)proc->kstack + KERNEL_STACK_SIZE;

    thread_t *thread = uthread_create(proc->cr3, (void *)entry);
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