/**
 * @file        strerror_r.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "string.h"
#include "errno.h"

static char *errmsgs[] = {
    [OK]        = "OK",
    [ENOENT]    = "No such file or directory",
    [ENOMEM]    = "Not enough space",
    [ENOEXEC]   = "Executable file format error",
    [EACCES]    = "Access denied",
    [EINVAL]    = "Invalid argument",
    [ENOSYS]    = "Function not supported",
    [ERANGE]    = "Result too large",
    [ETIMEDOUT] = "Connection timed out",
    [EIO]       = "I/O error",
    [ENODEV]    = "No such device",
    [ENOTDIR]   = "Not a directory",
    [ENFILE]    = "Too many files open in system",
    [EBADF]     = "Bad file descriptor",
};

int strerror_r(int errnum, char *strerrbuf, size_t buflen) {
    if (strerrbuf == NULL || buflen == 0) { return EINVAL; }
    if (errnum > ERR_NUM || errnum < 0 || errmsgs[errnum] == NULL) {
        strncpy(strerrbuf, "Unknown error", buflen);
        return EINVAL;
    }
    char *msg = errmsgs[errnum];
    if (buflen < strlen(msg)) { return ERANGE; }
    strncpy(strerrbuf, msg, buflen);
    return 0;
}