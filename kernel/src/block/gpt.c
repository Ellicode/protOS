/**
 * @file        gpt.c
 * @brief       GUID Partition Table source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <string.h>
#include <errno.h>
#include "debug/logger.h"
#include "mem/heap.h"
#include "block/gpt.h"

int gpt_read(block_device_t *dev) {
    if (dev == NULL) { return EINVAL; }

    char *header_buf = kalloc(dev->block_size);
    if (header_buf == NULL) { return ENOMEM; }
    int ret = dev->ops.read(dev, GPT_HEADER_LBA, 1, header_buf, BLK_OP_POLL);
    if (ret != 0) { return ret; }
    
    // Basic validation, needs further improvements
    gpt_header_t *header = (gpt_header_t *)header_buf;
    if (strncmp(header->signature, "EFI PART", 8) != 0) {
        kdebug("Invalid GPT header");
        goto inval_header;
    }
    if (header->size < sizeof(gpt_header_t)) {
        kdebug("Invalid header size");
        goto inval_header;
    }
    if (header->lba != GPT_HEADER_LBA) {
        kdebug("Invalid LBA");
        goto inval_header;
    } 
    // TODO: add crc32 check

    

    kdebug("gpt_header { rev=%d, size=%d, lba=%d, alt_lba=%d, first_usable_block=%d, last_usable_block=%d, part_table_lba=%d, part_table_count=%d, part_table_size=%d }", header->revision, header->size, header->lba, header->alt_lba, header->first_usable_block, header->last_usable_block, header->part_table_lba, header->part_table_count, header->part_table_size);

    inval_header:
    kfree(header_buf);
    return EINVAL;
}