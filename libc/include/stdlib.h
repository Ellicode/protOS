/**
 * @file        stdlib.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once

/**
 * Terminates the current running process
 * 
 * @param status The status signal
 */
__attribute__((noreturn)) void exit(int status);