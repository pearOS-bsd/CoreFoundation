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

#ifdef CF_APPLE_PATHS
// swift-corelibs defines it only in its Swift runtime build; CFStream calls it in every one
#include <errno.h>
#include <pthread.h>
int _CFThreadSetName(pthread_t thread, const char *name) { return pthread_equal(pthread_self(), thread) ? pthread_setname_np(name) : EINVAL; }

// A send that failed without the kernel taking the message leaves its rights with the sender: destroy them (CFRunLoop's wake-up and the port code of the 6.0
// base ask for it; Apple's CFMachPort.c of 2021 does not have the function yet).
#include <mach/mach.h>
void __CFMachMessageCheckForAndDestroyUnsentMessage(kern_return_t const kr, mach_msg_header_t *const msg)
{
	if (kr == MACH_SEND_TIMEOUT || kr == MACH_SEND_INTERRUPTED || kr == MACH_SEND_INVALID_DEST) mach_msg_destroy(msg);
}
#endif
