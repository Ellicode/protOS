/**
 * @file        cmdline.h
 * @brief       Boot command line header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>

#define CMDLINE_MAX         512
#define CMDLINE_ARGS_MAX    128
#define CMDLINE_SEP         ','

typedef struct cmdline_chunk {
    const char* start;
    size_t      length;
} cmdline_chunk;

size_t cmdline_get(const char *key, char *out, size_t out_size);
char cmdline_get_bool(const char *key);
int cmdline_get_int(const char *key);

void cmdline_init();