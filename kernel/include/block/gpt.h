/**
 * @file        gpt.h
 * @brief       GUID Partition Table header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include <stdint.h>
#include "block/drive.h"

#define GPT_HEADER_LBA 1

typedef struct guid_t {
    uint32_t    time_low;
    uint16_t    time_mid;
    uint16_t    time_high;
    uint16_t    clock_seq;
    char        node[6];
} __attribute__((packed)) guid_t;

typedef struct gpt_header_t {
    char        signature[8];
    uint32_t    revision;
    uint32_t    size;
    uint32_t    crc32;
    uint32_t    reserved;
    uint64_t    lba;
    uint64_t    alt_lba;
    uint64_t    first_usable_block;
    uint64_t    last_usable_block;
    guid_t      guid;
    uint64_t    part_table_lba;
    uint32_t    part_table_count;
    uint32_t    part_table_size;
    uint32_t    part_table_crc32;
} __attribute__((packed)) gpt_header_t;

typedef struct gpt_part_header_t {
    guid_t      type_guid;
    guid_t      unique_guid;
    uint64_t    start_lba;
    uint64_t    end_lba;
    uint64_t    attributes;
} __attribute__((packed)) gpt_part_header_t;

int gpt_read(block_device_t *dev);