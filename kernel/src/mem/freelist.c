/**
 * @file        freelist.c
 * @brief       Freelist Physical Memory Manager source file
 * 
 * @author      Elliot Laborieux, Evalyn Goemer
 * @copyright   Copyright (c) 2026 Ellicode, Copyright (c) 2026 Evalyn Goemer
*/

/*
    MIT License

    Copyright (c) 2026 Evalyn Goemer & EvalynOS Contributors

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

    https://git.evalyngoemer.com/evalynOS/evalynOS/src/branch/main/kernel/src/mem/freelist_pmm.c
*/

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "mem/pmm.h"
#include "mem/vmm.h"
#include "mem/freelist.h"
#include "boot.h"
#include "_deps/limine.h"
#include "debug/logger.h"
#include "utils/align.h"
#include "utils/ticketlock.h"

ticketlock_t freelist_pmm_lock = { 0 };
freelist_pmm_node_t* freelist_pmm_head = NULL;
uint64_t freelist_pmm_fill_entry = 0;
uint64_t freelist_pmm_fill_offset = 0;

static size_t total_usable_memory_bytes = 0; 
static size_t total_lazy_loaded_bytes = 0;   

void fpmm_fill(uint64_t pages) {
    uint64_t pages_added = 0;

    while (freelist_pmm_fill_entry < g_boot_info.memmap.count && pages_added < pages) {
        memmap_entry_t entry = g_boot_info.memmap.entries[freelist_pmm_fill_entry];

        if (entry.type != LIMINE_MEMMAP_USABLE && entry.type != LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE) {
            freelist_pmm_fill_entry++;
            freelist_pmm_fill_offset = 0;
            continue;
        }

        uint64_t aligned_start = ALIGN_UP(entry.base, PAGE_SIZE);
        uint64_t aligned_end   = ALIGN_DOWN(entry.base + entry.length, PAGE_SIZE);

        // dont allocate memory in the first 1MB
        if (aligned_start < 0x100000ULL) {
            aligned_start = 0x100000ULL;
        }

        if (aligned_end <= aligned_start) {
            freelist_pmm_fill_entry++;
            freelist_pmm_fill_offset = 0;
            continue;
        }

        if (freelist_pmm_fill_offset == 0) {
            freelist_pmm_fill_offset = aligned_start - entry.base;
        }

        while (entry.base + freelist_pmm_fill_offset + PAGE_SIZE <= aligned_end && pages_added < pages) {
            uint64_t page_addr = entry.base + freelist_pmm_fill_offset;
            freelist_pmm_node_t *node = (freelist_pmm_node_t*)(page_addr + g_boot_info.hhdm);
            node->next = freelist_pmm_head;
            freelist_pmm_head = node;
            pages_added++;
            total_lazy_loaded_bytes += PAGE_SIZE;
            freelist_pmm_fill_offset += PAGE_SIZE;
        }

        if (entry.base + freelist_pmm_fill_offset + PAGE_SIZE > aligned_end) {
            freelist_pmm_fill_entry++;
            freelist_pmm_fill_offset = 0;
        }
    }
}

void *fpmm_allocate_page() {
    int lock1r = ticketlock_lock(&freelist_pmm_lock);

    if (freelist_pmm_head == NULL) {
        fpmm_fill(512);
    }
    
    if (freelist_pmm_head == NULL) {
        kwarn("Out of memory");
    }

    freelist_pmm_node_t* node = freelist_pmm_head;
    freelist_pmm_head = node->next;
    uint64_t phys = (uint64_t)((uintptr_t)node - g_boot_info.hhdm);
    memset(node, 0, PAGE_SIZE);
    
    ticketlock_unlock(&freelist_pmm_lock, lock1r);

    return (void *)phys;
}

void fpmm_free_page(void* ptr) {
    int lock1r = ticketlock_lock(&freelist_pmm_lock);

    freelist_pmm_node_t* node = (freelist_pmm_node_t*)(ptr + g_boot_info.hhdm);
    node->next = freelist_pmm_head;
    freelist_pmm_head = node;

    ticketlock_unlock(&freelist_pmm_lock, lock1r);
}

int fpmm_init() {
    fpmm_fill(512);

    g_pmm.is_defined    = 1;
    g_pmm.type          = "FREELIST";

    g_pmm.alloc = fpmm_allocate_page;
    g_pmm.free  = fpmm_free_page;

    g_pmm.size = fpmm_size;
    g_pmm.used = fpmm_used;

    ticketlock_init(&freelist_pmm_lock);

    kdebug("Testing freelist PMM functionality...");

    int ret = 0;
    void *buf = fpmm_allocate_page();
    ret = (buf == NULL) ? 1 : 0;
    fpmm_free_page(buf);
    
    return ret;
}

size_t fpmm_size() {
    if (total_usable_memory_bytes > 0) {
        return total_usable_memory_bytes;
    }

    size_t accumulated_size = 0;
    for (uint64_t i = 0; i < g_boot_info.memmap.count; i++) {
        memmap_entry_t entry = g_boot_info.memmap.entries[i];
        accumulated_size += entry.length;
    }

    total_usable_memory_bytes = accumulated_size;
    return accumulated_size;
}

size_t fpmm_used() {
    size_t free_count = 0;
    freelist_pmm_node_t* current = freelist_pmm_head;

    while (current != NULL) {
        free_count++;
        current = current->next;
    }

    size_t free = free_count * PAGE_SIZE;
    if (total_lazy_loaded_bytes < free) { return 0; }
    return (total_lazy_loaded_bytes - free);
}