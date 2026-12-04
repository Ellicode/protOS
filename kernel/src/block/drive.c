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

int drive_init() {
    INIT(ata_init, "ATA");

    char *root_guid_str = kalloc(64);
    cmdline_get("root", root_guid_str, 64);
    kdebug("Root partition GUID: %s", root_guid_str);

    guid_t *root_guid = kalloc(sizeof(guid_t));
    int res = str_to_guid(root_guid_str, root_guid);
    if (res != 0) {
        kerror("Invalid root GUID format: %s (%d). Please use the following format: XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX", strerror(res), res);
        return res;
    }

    kfree(root_guid_str);
    
    kdebug("Decoded root GUID: %s", guid_to_str(root_guid));

    // Run once every driver is initialized
    block_device_t *dev = g_block_devices;
    while (dev != NULL) {
        kinfo("\"%s\" (%d blocks @ %dB = %s)", dev->name, dev->block_count, dev->block_size, strsize(dev->block_count * dev->block_size));
       
        gpt_read(dev, root_guid);
        dev = dev->next;
    }
    

    return 0;
}