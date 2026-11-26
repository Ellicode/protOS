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

void cmdline_split();