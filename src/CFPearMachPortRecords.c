// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The records that keep a Mach port's rights until both its users are done with it: the dispatch source CFMachPort watches it with, and the
// NSMachPort of Foundation.  As CoreFoundation of macOS 26.7.2 (decompiled: __cfmp_record_*).  CFMachPort.c calls the first three.
#include <CoreFoundation/CoreFoundation.h>
#include <os/lock.h>
#include <dispatch/dispatch.h>
#include <mach/mach.h>
#include <stdlib.h>

#define EXPORT __attribute__((visibility("default")))

enum {
    kOwnerDone = 0x02, kSourceDone = 0x04, kDropSend = 0x08, kDropReceive = 0x10,	// CFMachPort's side
    kNSInterested = 0x20, kNSDropSend = 0x40, kNSDropReceive = 0x80,			// NSMachPort's side
};
struct record { mach_port_t port; uint8_t flags; };

static os_unfair_lock lock = OS_UNFAIR_LOCK_INIT;
static CFMutableSetRef records;

static Boolean equal(const void *a, const void *b) { return ((const struct record *)a)->port == ((const struct record *)b)->port; }
static CFHashCode hash(const void *a) { return ((const struct record *)a)->port; }

static struct record *find(mach_port_t port) {	// the lock is held
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        CFSetCallBacks callbacks = {0, NULL, NULL, NULL, equal, hash};
        records = CFSetCreateMutable(NULL, 0, &callbacks);
    });
    struct record key = {port, 0};
    return (struct record *)CFSetGetValue(records, &key);
}

static void cleanup(mach_port_t port, uint8_t flags) {
    if (flags & kDropReceive) mach_port_mod_refs(mach_task_self(), port, MACH_PORT_RIGHT_RECEIVE, -1);
    if (flags & kDropSend) mach_port_deallocate(mach_task_self(), port);
    if (flags & kNSInterested) {
        if (flags & kNSDropReceive) mach_port_mod_refs(mach_task_self(), port, MACH_PORT_RIGHT_RECEIVE, -1);
        if (flags & kNSDropSend) mach_port_deallocate(mach_task_self(), port);
    }
}

__attribute__((visibility("hidden"))) void __CFPearMachPortRecordIntent(mach_port_t port) {
    if (!port) return;
    os_unfair_lock_lock(&lock);
    if (!find(port)) {
        struct record *r = calloc(1, sizeof *r);
        r->port = port;
        CFSetAddValue(records, r);
    }
    os_unfair_lock_unlock(&lock);
}

__attribute__((visibility("hidden"))) void __CFPearMachPortRecordSourceInvalidated(mach_port_t port) {
    os_unfair_lock_lock(&lock);
    struct record *r = find(port);
    if (r && (r->flags & kOwnerDone)) {
        uint8_t flags = r->flags;
        CFSetRemoveValue(records, r);
        os_unfair_lock_unlock(&lock);
        free(r);
        cleanup(port, flags);
        return;
    }
    if (r) r->flags |= kSourceDone;
    os_unfair_lock_unlock(&lock);
}

__attribute__((visibility("hidden"))) void __CFPearMachPortRecordDeallocation(mach_port_t port, Boolean send, Boolean receive) {
    if (!port) return;
    uint8_t mine = (send ? kDropSend : 0) | (receive ? kDropReceive : 0);
    os_unfair_lock_lock(&lock);
    struct record *r = find(port);
    if (r && !(r->flags & kSourceDone)) {
        r->flags = (r->flags & ~(kDropSend | kDropReceive)) | mine | kOwnerDone;
        os_unfair_lock_unlock(&lock);
        return;
    }
    if (r) {
        mine |= r->flags & ~(kDropSend | kDropReceive);
        CFSetRemoveValue(records, r);
        free(r);
    }
    os_unfair_lock_unlock(&lock);
    cleanup(port, mine);
}

// Foundation: an NSMachPort wants to be asked about this port (a CFMachPort that is being invalidated has a record)
EXPORT void _cfmp_record_nsmachport_is_interested(const void *unused, mach_port_t port) {
    (void)unused;
    if (!port) return;
    os_unfair_lock_lock(&lock);
    struct record *r = find(port);
    if (r) r->flags |= kNSInterested;
    os_unfair_lock_unlock(&lock);
}

// Foundation: the NSMachPort is gone and these rights of the port are to be given up
EXPORT void _cfmp_record_nsmachport_deallocation(const void *unused, mach_port_t port, Boolean send, Boolean receive) {
    (void)unused;
    if ((!send && !receive) || !port) return;
    uint8_t theirs = (send ? kNSDropSend : 0) | (receive ? kNSDropReceive : 0);
    os_unfair_lock_lock(&lock);
    struct record *r = find(port);
    if (!r) {
        os_unfair_lock_unlock(&lock);
        cleanup(port, theirs | kNSInterested);
        return;
    }
    if (!(r->flags & kNSInterested)) CFLog(kCFLogLevelError, CFSTR("setting nsport state - when its not interested (port %u)"), port);
    else if (r->flags & kSourceDone) {
        uint8_t flags = (r->flags & 0x3f) | theirs;
        CFSetRemoveValue(records, r);
        os_unfair_lock_unlock(&lock);
        free(r);
        cleanup(port, flags);
        return;
    } else r->flags = (r->flags & 0x39) | theirs | kOwnerDone;
    os_unfair_lock_unlock(&lock);
}
