/**
 * @file        cmdline.c
 * @brief       Boot command line source file
 * 
 * @author      Elliot Laborieux, Adrian
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <string.h>
#include "debug/logger.h"
#include "boot/cmdline.h"
#include "boot.h"

static cmdline_chunk    cmdline_args[CMDLINE_ARGS_MAX];
static size_t           cmdline_args_len = 0;

void cmdline_parse(cmdline_chunk chunk) {
    
}

void cmdline_push(const char *start, size_t len) {
    if (cmdline_args_len > CMDLINE_ARGS_MAX) { return; }
    cmdline_args[cmdline_args_len++] = (cmdline_chunk) {
        .start = start,
        .length = len,
    };
}

// Thanks a lot Adrian for this beautifully made tokenizer <3
void cmdline_split() {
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
        kdebug("Parsing ended with an unterminated string");
    }

    if (start != NULL) {
        cmdline_push(start, trimmed_len);
    }

    for (size_t i = 0; i < cmdline_args_len; i++) {
        kdebug("'%.*s'", cmdline_args[i].length, cmdline_args[i].start);
    }
}
