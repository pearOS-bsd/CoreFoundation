// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// The bootstrap calls Apple's CFMessagePort.c makes (launchd's private header is not among the open sources used here).
#pragma once
#include <mach/mach.h>
#include <sys/types.h>
#define BOOTSTRAP_MAX_NAME_LEN 128
#define BOOTSTRAP_PER_PID_SERVICE 1
extern mach_port_t bootstrap_port;
kern_return_t bootstrap_check_in(mach_port_t bp, const char *name, mach_port_t *sp);
kern_return_t bootstrap_register2(mach_port_t bp, const char *name, mach_port_t sp, unsigned long long flags);
kern_return_t bootstrap_look_up2(mach_port_t bp, const char *name, mach_port_t *sp, pid_t target_pid, unsigned long long flags);
const char *bootstrap_strerror(kern_return_t r);
