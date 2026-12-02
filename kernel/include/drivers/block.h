/**
 * @file        block.h
 * @brief       Block device header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include <stddef.h>
#include <stdint.h>

enum {
    DRIVE_ATA,
};

#define BLOCK_DEVICE_NAME_MAX 100

typedef struct block_device_t {
    char                name[BLOCK_DEVICE_NAME_MAX];
    int                 type;

    struct block_device_ops_t {
        int (*read)(
            struct block_device_t *dev,
            uint64_t lba,
            uint32_t count,
            void *buffer
        );

        int (*write)(
            struct block_device_t *dev,
            uint64_t lba,
            uint32_t count,
            const void *buffer
        );
    } ops;

    size_t              block_size;
    size_t              block_count;

    void                *data;

    struct block_device_t      *prev;
    struct block_device_t      *next;
} block_device_t;

extern block_device_t *g_block_devices;

int block_init();