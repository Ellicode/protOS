/**
 * @file        strsize.c
 * @brief       Size to string utilities source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stdio.h>
#include <stddef.h>

const char *suffixes[] = {
    "B",
    "KiB",
    "MiB",
    "GiB",
};

size_t suffix_sizes[] = {
    1,
    1024,
    (size_t)1024*1024,
    (size_t)1024*1024*1024,
};

size_t strsize_r(size_t size, char *buf) {
    if (buf == NULL) { return 0; }

    size_t unit = 0;

    for (size_t i = 1; i < sizeof(suffix_sizes) / sizeof(suffix_sizes[0]); i++) {
        if (size < suffix_sizes[i]) { break; }
        unit = i;
    }

    double value = (double)size / (double)suffix_sizes[unit];
    return snprintf(buf, 32, "%.2f %s", value, suffixes[unit]);
}

char *strsize(size_t size) {
    static char buf[32];
    strsize_r(size, buf);
    return buf;
}