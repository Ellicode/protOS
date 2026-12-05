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

    char *header_buf = NULL;
    char *array_buf = NULL;

    header_buf = kalloc(dev->sector_size);
    if (header_buf == NULL) { return ENOMEM; }
    int ret = dev->ops.read(dev, GPT_HEADER_LBA, 1, header_buf, D_POLL);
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

    if (header->size < sizeof(gpt_header_t) || header->size > dev->sector_size) {
        kerror("Invalid header size");
        goto inval;
    }

    if (header->lba != GPT_HEADER_LBA) {
        kerror("Invalid current LBA");
        goto inval;
    } 

    if (header->first_usable_block > header->last_usable_block || header->last_usable_block > dev->sector_count) {
        kerror("Invalid usable block range");
        goto inval;
    }

    if (header->alt_lba > dev->sector_count) {
        kerror("Invalid alternate LBA");
        goto inval;
    }

    if (header->array_count == 0) {
        kerror("No partitions have been created in this drive");
        goto inval;
    }
    // TODO: add crc32 check

    kdebug("gpt_header { rev=%d, size=%d, lba=%d, alt_lba=%d, first_usable_block=%d, last_usable_block=%d, array_lba=%d, array_count=%d, array_size=%d }", header->revision, header->size, header->lba, header->alt_lba, header->first_usable_block, header->last_usable_block, header->array_lba, header->array_count, header->array_size);

    uint64_t array_size = (uint64_t)header->array_count * header->array_size;
    uint32_t array_blocks = (array_size + dev->sector_size - 1) / dev->sector_size;

    if (header->array_lba >= dev->sector_count || array_blocks > dev->sector_count - header->array_lba) {
        kerror("GPT array out of bounds");
        goto inval;
    }

    if (header->array_size < sizeof(gpt_part_header_t)) {
        kerror("Invalid partition array entry size");
        goto inval;
    }

    array_buf = kalloc((size_t)array_blocks * dev->sector_size);
    if (array_buf == NULL) { return ENOMEM; }

    int table_ret = dev->ops.read(dev, header->array_lba, array_blocks, array_buf, D_POLL);
    if (table_ret != 0) {
        kerror("Could not read GPT array: %s (%d)", strerror(table_ret), table_ret);
        if (header_buf != NULL) { kfree(header_buf); }
        return table_ret;
    }

    gpt_part_header_t *array = (gpt_part_header_t *)array_buf;
    for (uint32_t i = 0; i < header->array_count; i++) {
        gpt_part_header_t partition_hdr = array[i];

        if (guid_is_zero(&partition_hdr.type_guid)) { continue; }
        if (partition_hdr.start_lba > partition_hdr.end_lba) {
            goto inval;
        }

        if (partition_hdr.end_lba > header->last_usable_block || partition_hdr.start_lba < header->first_usable_block) {
            kerror("GPT partition out of bounds");
            goto inval;
        }
        // TODO: add more checks and crc32
        
        kdebug("gpt_partition { attr=0x%x, start=%d, end=%d, unique_guid=\"%s\" }", partition_hdr.attributes, partition_hdr.start_lba, partition_hdr.end_lba, guid_to_str(&partition_hdr.unique_guid));

        partition_t *partition = kalloc(sizeof(partition_t));
        if (partition == NULL) { 
            if (header_buf != NULL) { kfree(header_buf); }
            if (array_buf != NULL) { kfree(array_buf); }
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
    kfree(array_buf);
    return 0;

    inval:
    if (header_buf != NULL) { kfree(header_buf); }
    if (array_buf != NULL) { kfree(array_buf); }
    return EINVAL;
}