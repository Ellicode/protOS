/**
 * @file        errors.c
 * @brief       Standard errors utilities source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <stddef.h>
#include "std/errno.h"

static char *errmsgs[] = {
    [0]         = "OK",
    [ENOENT]    = "No such file or directory",
    [ENOMEM]    = "Not enough space",
    [ENOEXEC]   = "Executable file format error",
    [EACCES]    = "Access denied",
    [EINVAL]    = "Invalid argument",
};

char *strerror(int errnum) {
    if (errnum > ERR_NUM || errnum < 0 || errmsgs[errnum] == NULL) {
        return "Unknown error";
    }
    return errmsgs[errnum];
}

//TODO: strerror_r