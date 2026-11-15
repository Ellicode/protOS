/**
 * @file        errno.h
 * @brief       Standard errors utilities header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once

enum {
    _,
    ENOENT,
    ENOMEM,
    ENOEXEC,
    EACCES,
    EINVAL,

    ERR_NUM,
};

char *strerror(int errnum);