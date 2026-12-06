/**
 * @file        part.c
 * @brief       Partition management source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include "block/part.h"
#include "block/gpt.h"
#include "drivers/block/ata/ata.h"
#include "debug/logger.h"
#include "boot/cmdline.h"
#include "utils/strsize.h"
#include "fs/extfs.h"
#include "boot.h"

block_device_t *g_block_devices = NULL;
partition_t *g_partitions       = NULL;
partition_t *g_root_partition   = NULL;

int part_read(partition_t *part, lba_t lba, size_t count, char *buf, uint16_t flags) {
    if (part == NULL || buf == NULL || part->device == NULL) { return EINVAL; }
    if (count == 0) { return 0; }
    if (part->start_lba + lba > part->end_lba) { return EINVAL; };

    if (part->device->ops.read == NULL) { return ENODEV; }

    return part->device->ops.read(part->device, part->start_lba + lba, count, buf, flags);
}

int part_write(partition_t *part, lba_t lba, size_t count, const char *buf, uint16_t flags) {
    if (part == NULL || buf == NULL || part->device == NULL) { return EINVAL; }
    if (count == 0) { return 0; }
    if (part->start_lba + lba > part->end_lba) { return EINVAL; };

    if (part->device->ops.write == NULL) { return ENODEV; }

    return part->device->ops.write(part->device, part->start_lba + lba, count, buf, flags);
}

int part_init() {
    char *root_guid_str = kalloc(64);
    cmdline_get("root", root_guid_str, 64);
    kdebug("Root partition GUID: %s", root_guid_str);

    if (root_guid_str == NULL) { 
        kerror("No root GUID argument passed to the kernel commandline.");
        return EINVAL;
    }

    guid_t *root_guid = kalloc(sizeof(guid_t));
    int res = str_to_guid(root_guid_str, root_guid);
    if (res != 0) {
        kerror("Invalid root GUID format. Please use the following format: XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX");
        return res;
    }

    kfree(root_guid_str);

    INIT(ata_init, "ATA");

    // Run once every driver is initialized
    block_device_t *dev = g_block_devices;
    while (dev != NULL) {
        kinfo("\"%s\" (%d sectors @ %dB = %s)", dev->name, dev->sector_count, dev->sector_size, strsize(dev->sector_count * dev->sector_size));
       
        gpt_read(dev, root_guid);
        dev = dev->next;
    }
    
    if (g_root_partition == NULL) {
        kerror("No root partition found.");
        return ENODEV;
    }
    extfs_init(g_root_partition);
    return 0;
}