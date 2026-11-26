/**
 * @file        cmdline.c
 * @brief       Boot command line source file
 * 
 * @author      Elliot Laborieux, Adrian
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stdlib.h>
#include <string.h>
#include "debug/logger.h"
#include "boot/cmdline.h"
#include "boot.h"

static cmdline_chunk    cmdline_args[CMDLINE_ARGS_MAX];
static size_t           cmdline_args_len = 0;

static cmdline_chunk *cmdline_has(const char *key) {
    if (key == NULL) { return 0; }
    size_t key_len = strlen(key);

    for (size_t i = 0; i < cmdline_args_len; i++) {
        cmdline_chunk *arg = &cmdline_args[i];

        if (arg->length < key_len) { continue; }
        if (memcmp(arg->start, key, key_len) == 0 && (arg->length == key_len || arg->start[key_len] == '=')) {
            return arg;
        }
    }

    return NULL;
}

size_t cmdline_get(const char *key, char **out) {
    cmdline_chunk *chunk = cmdline_has(key);
    if (chunk == NULL) {
        kdebug("Command line argument \"%s\" not found", key);
        return -1;
    }

    size_t key_len = strlen(key);
    char *start = chunk->start + key_len + 1;
    size_t len = chunk->length - (key_len + 1);

    if (*start == '\'' || *start == '"') {
        start++;
        len -= 2;
    }
    *out = start;

    return len;
}

char cmdline_get_bool(const char *key) {
    cmdline_chunk *chunk = cmdline_has(key);
    if (chunk == NULL) { return 0; }

    size_t key_len = strlen(key);
    char *start = chunk->start + key_len + 1;

    if (*start == '0') { return 0; }

    return 1;
}

int cmdline_get_int(const char *key) {
    char *val;
    size_t len = cmdline_get(key, &val);

    char buf[255];
    strncpy(buf, val, len);

    return atoi(buf);
}

static void cmdline_push(const char *start, size_t len) {
    if (cmdline_args_len > CMDLINE_ARGS_MAX) { return; }
    cmdline_args[cmdline_args_len++] = (cmdline_chunk) {
        .start = start,
        .length = len,
    };
}

// Thanks a lot Adrian for this beautifully made tokenizer <3
void cmdline_init() {
    size_t len = strlen(g_boot_info.cmdline);
    if (len > CMDLINE_MAX) {
        kerror("Command line is too long! Please shrink it down to %d characters.", CMDLINE_MAX);
        return;
    }

    const char* start   = NULL;
    size_t chunk_len    = 0;
    size_t trimmed_len  = 0;
    char quote_char     = 0;
    char escape_next    = 0;

    for (const char* ptr = g_boot_info.cmdline; *ptr; ptr++) {
        if (start == NULL) {
            if (*ptr == ' ' || *ptr == '\t' || *ptr == CMDLINE_SEP) { continue; }
            start = ptr;
            chunk_len = 0;
            trimmed_len = 0;
        }

        if (quote_char) {
            if (!escape_next) {
                if (*ptr == '\\') { escape_next = 1; }
                else if (*ptr == quote_char) { quote_char = 0; }
            } else {
                escape_next = 0;
            }
        } else if (*ptr == '\'' || *ptr == '"') {
            quote_char = *ptr;
        } else if (*ptr == CMDLINE_SEP) {
            cmdline_push(start, trimmed_len);
            start = NULL;
            continue;
        }

        chunk_len++;

        if (*ptr != ' ' && *ptr != '\t') {
            trimmed_len = chunk_len;
        }
    }

    if (quote_char != 0 || escape_next) {
        kerror("Parsing ended with an unterminated string");
        return;
    }

    if (start != NULL) {
        cmdline_push(start, trimmed_len);
    }

    for (size_t i = 0; i < cmdline_args_len; i++) {
        kdebug("'%.*s'", cmdline_args[i].length, cmdline_args[i].start);
    }

    char *val;
    size_t test_len = cmdline_get("a", &val);
    kdebug("a=\e[93m%.*s\e[m", test_len, val);
    kdebug("b=\e[93m%d\e[m", cmdline_get_bool("b"));
    kdebug("c=\e[93m%d\e[m", cmdline_get_int("c"));
}