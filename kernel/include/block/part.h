/**
 * @file        part.h
 * @brief       Partition management header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include <stddef.h>
#include <stdint.h>
#include "block/guid.h"

enum {
    DRIVE_ATA,
};

#define BLOCK_DEVICE_NAME_MAX   100

#define D_POLL                  (1U << 0U)

typedef uint64_t lba_t;

typedef struct block_device_t {
    char                name[BLOCK_DEVICE_NAME_MAX];
    int                 type;

    struct block_device_ops_t {
        int (*read)(
            struct block_device_t *dev,
            lba_t lba,
            size_t count,
            void *buffer,
            uint16_t flags
        );

        int (*write)(
            struct block_device_t *dev,
            lba_t lba,
            size_t count,
            const void *buffer,
            uint16_t flags
        );
    } ops;

    size_t              sector_size;
    size_t              sector_count;

    void                *data;

    struct block_device_t      *prev;
    struct block_device_t      *next;
} block_device_t;

typedef struct partition_t {
    block_device_t      *device;

    guid_t              unique_guid;

    uint64_t            start_lba;
    uint64_t            end_lba;

    struct partition_t  *next;
    struct partition_t  *prev;
} partition_t;

extern block_device_t *g_block_devices;
extern partition_t *g_partitions;
extern partition_t *g_root_partition;

int part_read(partition_t *part, lba_t lba, size_t count, char *buf, uint16_t flags);
int part_write(partition_t *part, lba_t lba, size_t count, const char *buf, uint16_t flags);

int part_init();