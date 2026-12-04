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
#include "utils/ll.h"

int gpt_read(block_device_t *dev, guid_t *root) {
    if (dev == NULL) { return EINVAL; }

    char *header_buf = kalloc(dev->block_size);
    if (header_buf == NULL) { return ENOMEM; }
    int ret = dev->ops.read(dev, GPT_HEADER_LBA, 1, header_buf, BLK_OP_POLL);
    if (ret != 0) { 
        kerror("Could not read GPT header: %s (%d)", strerror(ret), ret);
        return ret;
    }
    
    // Basic validation, needs further improvements
    gpt_header_t *header = (gpt_header_t *)header_buf;
    if (strncmp(header->signature, "EFI PART", 8) != 0) {
        kdebug("Invalid GPT header, skipping this drive...");
        goto inval;
    }
    if (header->size < sizeof(gpt_header_t)) {
        kdebug("Invalid header size");
        goto inval;
    }
    if (header->lba != GPT_HEADER_LBA) {
        kdebug("Invalid LBA");
        goto inval;
    } 
    // TODO: add crc32 check

    kdebug("gpt_header { rev=%d, size=%d, lba=%d, alt_lba=%d, first_usable_block=%d, last_usable_block=%d, part_table_lba=%d, part_table_count=%d, part_table_size=%d }", header->revision, header->size, header->lba, header->alt_lba, header->first_usable_block, header->last_usable_block, header->part_table_lba, header->part_table_count, header->part_table_size);

    uint64_t table_size = (uint64_t)header->part_table_count * header->part_table_size;
    uint32_t table_blocks = (table_size + dev->block_size - 1) / dev->block_size;

    if (header->part_table_lba >= dev->block_count) {
        kdebug("GPT table out of bounds");
        goto inval;
    }

    char *part_table_buf = kalloc((size_t)table_blocks * dev->block_size);
    if (part_table_buf == NULL) { return ENOMEM; }
    int table_ret = dev->ops.read(dev, header->part_table_lba, table_blocks, part_table_buf, BLK_OP_POLL);
    if (table_ret != 0) {
        kerror("Could not read GPT table: %s (%d)", strerror(table_ret), table_ret);
        if (header_buf != NULL) { kfree(header_buf); }
        return table_ret;
    }

    gpt_part_header_t *part_table = (gpt_part_header_t *)part_table_buf;
    for (uint32_t i = 0; i < header->part_table_count; i++) {
        gpt_part_header_t partition_hdr = part_table[i];
        if (guid_is_zero(&partition_hdr.type_guid)) { continue; }
        if (partition_hdr.start_lba > partition_hdr.end_lba) {
            goto inval;
        }
        if (partition_hdr.end_lba > header->last_usable_block || partition_hdr.start_lba < header->first_usable_block) {
            kdebug("GPT partition out of bounds");
            goto inval;
        }
        // TODO: add more checks and crc32
        
        kdebug("gpt_partition { attr=0x%x, start=%d, end=%d, unique_guid=\"%s\" }", partition_hdr.attributes, partition_hdr.start_lba, partition_hdr.end_lba, guid_to_str(&partition_hdr.unique_guid));

        partition_t *partition = kalloc(sizeof(partition_t));
        if (partition == NULL) { 
            if (header_buf != NULL) { kfree(header_buf); }
            if (part_table_buf != NULL) { kfree(part_table_buf); }
            return ENOMEM;
        }
        partition->device       = dev;
        partition->start_lba    = partition_hdr.start_lba;
        partition->end_lba      = partition_hdr.end_lba;
        memcpy(&partition->unique_guid, &partition_hdr.unique_guid, sizeof(guid_t));

        LL_APPEND(partition, g_partitions);

        if (memcmp(&partition->unique_guid, root, sizeof(guid_t)) == 0) {
            kdebug("Found root partition: %s", guid_to_str(&partition->unique_guid));
            g_root_partition = partition;
        }
    }
    

    kfree(header_buf);
    kfree(part_table_buf);
    return 0;

    inval:
    if (header_buf != NULL) { kfree(header_buf); }
    if (part_table_buf != NULL) { kfree(part_table_buf); }
    return EINVAL;
}