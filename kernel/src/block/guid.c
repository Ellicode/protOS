/**
 * @file        guid.c
 * @brief       GUID utilities source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include "block/guid.h"

int guid_is_zero(const guid_t *guid) {
    if (guid == NULL) { return 0; }

    static const guid_t zero_guid = {0};
    return memcmp(guid, &zero_guid, sizeof(guid_t)) == 0;
}

int guid_to_str_r(const guid_t *guid, char *out, size_t out_size) {
    if (guid == NULL || out == NULL || out_size == 0) { return -1; }

    // todo: make it cleaner wtf is this
    return snprintf(out, out_size, 
        "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", 
        guid->time_low, guid->time_mid, guid->time_high, guid->clock_seq_high, guid->clock_seq_low, 
        (uint8_t)guid->node[0], (uint8_t)guid->node[1], (uint8_t)guid->node[2], 
        (uint8_t)guid->node[3], (uint8_t)guid->node[4], (uint8_t)guid->node[5]
    );
}

char *guid_to_str(const guid_t *guid) {
    static char out[37];
    guid_to_str_r(guid, out, 37);
    return out;
}

static int guid_parse_chunk(const char *str, off_t offset, size_t len, uint64_t *out) {
    char temp[17] = { 0 };
    char *endptr = NULL;

    if (len > sizeof(temp)) { return 1; }
    strncpy(temp, str + offset, len);

    *out = strtol(temp, &endptr, 16);
    if (endptr == temp) { return 1; } // No digits found

    return 0;
}

int str_to_guid(const char* str, guid_t *guid) {
    if (guid == NULL || str == NULL) { return EINVAL; }
    if (strlen(str) != 36) { return EINVAL; }
    if (str[8] != '-' || str[13]  != '-' || str[18]  != '-' || str[23] != '-') { return EINVAL; }
    
    uint64_t t_low, t_mid, t_high, c_seq_low, c_seq_high, node_val;

    if (guid_parse_chunk(str, 0, 8, &t_low) != 0) { return -1; }
    if (guid_parse_chunk(str, 9, 4, &t_mid) != 0) { return -1; }
    if (guid_parse_chunk(str, 14, 4, &t_high) != 0) { return -1; }
    if (guid_parse_chunk(str, 19, 2, &c_seq_high) != 0) { return -1; }
    if (guid_parse_chunk(str, 21, 2, &c_seq_low) != 0) { return -1; }
    if (guid_parse_chunk(str, 24, 12, &node_val) != 0) { return -1; }

    guid->time_low  = (uint32_t)t_low;
    guid->time_mid  = (uint16_t)t_mid;
    guid->time_high = (uint16_t)t_high;
    guid->clock_seq_high = (uint8_t)c_seq_high;
    guid->clock_seq_low = (uint8_t)c_seq_low;

    for (int i = 0; i < 6; i++) {
        guid->node[i] = (char)((node_val >> ((5U - i) * 8)) & 0xFFU);
    }

    return 0;
}