/**
 * @file        elf.c
 * @brief       Executable and Linkable Format utilities source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include "user/elf.h"
#include "user/proc.h"
#include "fs/vfs.h"
#include "utils/align.h"
#include "debug/logger.h"
#include "mem/heap.h"
#include "mem/vmm.h"
#include "boot.h"

int elf_read(void *buf, size_t count, elf_t *elf) {
    if (buf == NULL || elf == NULL) { return EINVAL; }

    elf_header_t *ehdr = (elf_header_t *)buf;

    if (count < sizeof(elf_header_t)) {
        kerror("ELF file too small");
        return ENOEXEC;
    }

    if (strncmp(ehdr->e_ident, E_IDENT, 4) != 0) {
        kerror("Invalid ELF magic");
        return ENOEXEC;
    }
    
    elf_program_header_t *phdrs = (elf_program_header_t*)((uintptr_t)ehdr + ehdr->e_phoff);
    elf_section_header_t *shdrs = (elf_section_header_t*)((uintptr_t)ehdr + ehdr->e_shoff);

    elf->header = ehdr;
    elf->phdrs  = phdrs;
    elf->shdrs  = shdrs;

    return 0;
}

int elf_open(const char *path, elf_t *elf) {
    if (path == NULL || elf == NULL) { return EINVAL; }
    
    file_descriptor_t *fd;
    int res = kopen(NULL, path, O_RDONLY, &fd);
    if (res != 0) {
        kerror("Could not open ELF file at \"%s\": %s", path, strerror(res));
        return res;
    }

    size_t size = fd->inode->size;
    char *buf = kalloc(size);
    if (buf == NULL) {
        return ENOMEM;
    }

    size_t read_res = kread(fd, buf, size);
    if (read_res <= 0) {
        kerror("Could not read ELF file");
        return (int)read_res;
    }

    int elf_read_res = elf_read(buf, size, elf);
    return elf_read_res;
}

static int elf_load_phdr(elf_t *elf, elf_program_header_t *phdr, void *base, uint64_t *pml4) {
    if (elf == NULL || phdr == NULL || pml4 == NULL) { return EINVAL; }
    if (phdr->p_type != PT_LOAD) { return EACCES; }

    void *vaddr = phdr->p_vaddr + base;
    
    uint64_t flags = VMM_USER;
    if (phdr->p_flags & PF_W) { flags |= VMM_WRITE; }
    if (!(phdr->p_flags & PF_X)) { flags |= VMM_NX; }

    vmm_map_range(pml4, vaddr, phdr->p_memsz, flags);

    size_t written  = 0;
    size_t filesz   = phdr->p_filesz;
    size_t memsz    = phdr->p_memsz;

    while (written < memsz) {
        void *page_vaddr = vaddr + written;

        void *phys  = vmm_virt_to_phys(pml4, page_vaddr);
        void *hhdm  = phys + g_boot_info.hhdm;

        uint64_t to_write = PAGE_SIZE;

        if (written < filesz) {
            uint64_t src_off = phdr->p_offset + written;
            uint64_t copy    = MIN(to_write, filesz - written);
            memcpy(hhdm, (void*)elf->header + src_off, copy);
            if (copy < to_write) {
                memset(hhdm + copy, 0, to_write - copy);  // zero BSS portion
            }
        } else {
            memset(hhdm, 0, to_write);  // pure BSS page
        }

        written += PAGE_SIZE;
    }

    return 0;
}

uint64_t elf_load(elf_t *elf, uint64_t *pml4) {
    if (elf == NULL || pml4 == NULL) { return EINVAL; }

    void *load_base = (elf->header->e_type == ET_DYN) ? (void *)USER_LOAD_BASE : 0;

    for (int i = 0; i < elf->header->e_phnum; i++) {
        elf_program_header_t phdr = elf->phdrs[i];

        elf_load_phdr(elf, &phdr, load_base, pml4);
    }

    return elf->header->e_entry + (uint64_t)load_base;
}