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

static size_t cmdline_parse(const char *src, size_t len, char *out, size_t out_size) {
    if (src == NULL || out == NULL) { return -1; }

    size_t i = 0;
    size_t j = 0;

    while (i < len) {
        char c = src[i++];

        if (c == '\\') {
            if (i >= len) {
                return -1;
            }

            switch (src[i++]) {
                case '\\': c = '\\'; break;
                case '\'': c = '\''; break;
                case '"':  c = '"';  break;
                case 'n':  c = '\n'; break;
                case 'r':  c = '\r'; break;
                case 't':  c = '\t'; break;

                default:
                    c = ' ';
                    break;
            }
        }

        if (j + 1 >= out_size) {
            return -1;
        }

        out[j++] = c;
    }

    out[j] = '\0';
    return j;
}

size_t cmdline_get(const char *key, char *out, size_t out_size) {
    if (out == NULL) { return -1; }

    cmdline_chunk *chunk = cmdline_has(key);
    if (chunk == NULL) {
        kdebug("Command line argument \"%s\" not found", key);
        return -1;
    }

    size_t key_len = strlen(key);
    const char *start = chunk->start + key_len + 1;
    size_t len = chunk->length - (key_len + 1);

    if (*start == '\'' || *start == '"') {
        start++;
        len -= 2;
    }

    return cmdline_parse(start, len, out, out_size);
}

char cmdline_get_bool(const char *key) {
    cmdline_chunk *chunk = cmdline_has(key);
    if (chunk == NULL) { return 0; }

    size_t key_len = strlen(key);
    const char *start = chunk->start + key_len + 1;

    if (*start == '0') { return 0; }
    if (*start == '1') { return 1; }
    if (strncmp(start, "true", 4) == 0) { return 1; }
    if (strncmp(start, "false", 4) == 0) { return 0; }

    return 1;
}

int cmdline_get_int(const char *key) {
    char *val;
    size_t len = cmdline_get(key, val, 255);
    if (len > 255) { return 0; }

    char buf[255];
    strncpy(buf, val, len);

    char *endptr;
    long out = strtol(buf, &endptr, 10);

    if (endptr == buf) {
        kdebug("Argument \"%s\" is not a valid digit: \"%.*s\".", key, len, val);
        return 0;
    }

    return (int)out;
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
}