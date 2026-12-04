/**
 * @file        guid.h
 * @brief       GUID utilities header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include <stdint.h>

typedef struct guid_t {
    uint32_t    time_low;
    uint16_t    time_mid;
    uint16_t    time_high;
    uint8_t     clock_seq_high;
    uint8_t     clock_seq_low;
    char        node[6];
} __attribute__((packed)) guid_t;

int guid_is_zero(const guid_t *guid);
int guid_to_str_r(const guid_t *guid, char *out, size_t out_size);
char *guid_to_str(const guid_t *guid);

int str_to_guid(const char* str, guid_t *guid);