/**
 * @file        drive.c
 * @brief       Hard drive management source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include "block/drive.h"
#include "block/gpt.h"
#include "drivers/block/ata/ata.h"
#include "debug/logger.h"
#include "boot/cmdline.h"
#include "utils/strsize.h"
#include "boot.h"

block_device_t *g_block_devices = NULL;
partition_t *g_partitions       = NULL;
partition_t *g_root_partition   = NULL;

int part_read(partition_t *part, lba_t lba, size_t count, char *buf, uint16_t flags) {
    if (part == NULL || buf == NULL) { return EINVAL; }
    if (count == 0) { return 0; }
    if (part->start_lba + lba > part->end_lba) { return EINVAL; };

    return part->device->ops.read(part->device, part->start_lba + lba, count, buf, flags);
}

int part_write(partition_t *part, lba_t lba, size_t count, const char *buf, uint16_t flags) {
    if (part == NULL || buf == NULL) { return EINVAL; }
    if (count == 0) { return 0; }
    if (part->start_lba + lba > part->end_lba) { return EINVAL; };

    return part->device->ops.write(part->device, part->start_lba + lba, count, buf, flags);
}

int drive_init() {
    char *root_guid_str = kalloc(64);
    cmdline_get("root", root_guid_str, 64);
    kdebug("Root partition GUID: %s", root_guid_str);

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
    
    char *buf = kalloc(g_root_partition->device->sector_size * 2);
    part_read(g_root_partition, 2, 2, buf, D_POLL);
    for (int i = 0; i < g_root_partition->device->sector_size * 2; i++) {
        kprintf("%02x", (uint8_t)buf[i]);
    }

    return 0;
}