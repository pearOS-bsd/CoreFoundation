// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// What the sources from reef-src asked of Reef's loader, for pearOS.
#include <stddef.h>
#include <stdio.h>

// Reef reaches libraries of its Linux host (libhyphen, libssl). pearOS' Mach-O programs have no such host: nothing is found, and the callers do without
// (no hyphenation; no TLS on the socket-stream pairs).
void *reef_host_symbol(const char *library, const char *symbol) { (void)library; (void)symbol; return NULL; }

void reef_report_unsupported(const char *what) { fprintf(stderr, "CoreFoundation: not supported: %s\n", what ? what : "?"); }
