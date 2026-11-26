/**
 * @file        stdio.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>
#include <stdarg.h>

// TODO: clearerr

// TODO: ctermid

// TODO: dprintf

// TODO: fclose

// TODO: fdopen

// TODO: feof

// TODO: ferror

// TODO: fflush

// TODO: fgetc

// TODO: fgetpos

// TODO: fgets

// TODO: fileno

// TODO: flockfile

// TODO: fmemopen

// TODO: fopen

// TODO: fprintf

// TODO: fputc

// TODO: fputs

// TODO: fread

// TODO: freopen

// TODO: fscanf

// TODO: fseek

// TODO: fseeko

// TODO: fsetpos

// TODO: ftell

// TODO: ftello

// TODO: ftrylockfile

// TODO: funlockfile

// TODO: fwrite

// TODO: getc

// TODO: getchar

// TODO: getc_unlocked

// TODO: getchar_unlocked

// TODO: getdelim

// TODO: getline

// TODO: gets

// TODO: open_memstream

// TODO: pclose

// TODO: perror

// TODO: popen

int printf(const char *restrict format, ...);

// TODO: putc

// TODO: putchar

// TODO: putc_unlocked

// TODO: putchar_unlocked

// TODO: puts

// TODO: remove

// TODO: rename

// TODO: renameat

// TODO: rewind

// TODO: scanf

// TODO: setbuf

// TODO: setvbuf

int snprintf(char *restrict str, size_t size, const char *restrict format, ...);

// TODO: sprintf

// TODO: sscanf

// TODO: tempnam

// TODO: tmpfile

// TODO: tmpnam

// TODO: ungetc

// TODO: vdprintf

// TODO: vfprintf

// TODO: vfscanf

// TODO: vprintf

// TODO: vscanf

int vsnprintf(char *__restrict str, size_t size, const char *__restrict format, va_list args);

// TODO: vsprintf

// TODO: vsscanf