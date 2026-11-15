/**
 * @file        symbols.c
 * @brief       Debug symbols source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "debug/logger.h"
#include "user/elf.h"
#include "boot.h"

static elf_st_entry_t *symtab = NULL;
static uint64_t symtab_entries = 0;
static char *strtab = NULL;
char is_symbols_init = 0;

char *symbols_get(uint64_t addr, int *off) {
    if (off) { *off = 0; }

    if (!is_symbols_init) {
        return "???";
    }

    elf_st_entry_t *best_match = NULL;
    uint64_t closest_delta = UINT64_MAX;

    for (uint64_t i = 0; i < symtab_entries; i++) {
        elf_st_entry_t *symbol = &symtab[i];

        if (symbol->st_value == 0) {
            continue;
        }

        if (addr < symbol->st_value) {
            continue;
        }

        uint64_t delta = addr - symbol->st_value;

        if (symbol->st_size > 0 && delta < symbol->st_size) {
            if (off) { *off = (int)delta; }
            return strtab + symbol->st_name;
        }

        if (delta < closest_delta) {
            closest_delta = delta;
            best_match = symbol;
        }
    }

    if (best_match != NULL) {
        if (off) { *off = (int)closest_delta; }
        return strtab + best_match->st_name;
    }

    return "???";
}

int symbols_init() {
    if (g_boot_info.kernel_file_addr == NULL || g_boot_info.kernel_file_size == 0) {
        kerror("Kernel file unsupported by bootloader");
        return 1;
    }

    elf_t elf = (elf_t) { 0 };
    int res = elf_read(g_boot_info.kernel_file_addr, g_boot_info.kernel_file_size, &elf);
    if (res != 0) { return res; }

    void *shstrtab = g_boot_info.kernel_file_addr + elf.shdrs[elf.header->e_shstrndx].sh_offset;
    for (int i = 0; i < elf.header->e_shnum; i++) {
        elf_section_header_t shdr = elf.shdrs[i];

        // SYMTAB
        if (shdr.sh_type == 0x2 && symtab == NULL) { 
            symtab = (elf_st_entry_t *)(g_boot_info.kernel_file_addr + shdr.sh_offset); 
            symtab_entries = shdr.sh_size / sizeof(elf_st_entry_t);
        }

        // STRTAB
        if (shdr.sh_type == 0x3 && strtab == NULL) { strtab = (char *)(g_boot_info.kernel_file_addr + shdr.sh_offset); }
    }

    is_symbols_init = 1;
    return 0;
}