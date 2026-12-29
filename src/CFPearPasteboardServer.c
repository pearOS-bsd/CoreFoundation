// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The pasteboard server inside CoreFoundation, where macOS keeps it: /usr/libexec/pboard is a small program that calls __CFPBStart, puts its
// queue in _CFPasteboardServerQueue, creates the listener com.apple.pasteboard.1 and gives it to __CFPasteboardStartServicingConnection.
// Order of the calls and arguments read from that program (macOS 26.7.2).  The protocol itself is CFPearPasteboardCore.c.
#include <stdbool.h>
#include <stddef.h>
#include <dispatch/dispatch.h>
#include <Block.h>

#include "pbcore.h"

#define EXPORT __attribute__((visibility("default")))

typedef struct _xpc_type_s *pb_xpc_type_t;
extern pb_xpc_type_t xpc_get_type(xpc_object_t);
extern const struct _xpc_type_s _xpc_type_dictionary, _xpc_type_connection;
extern xpc_object_t xpc_retain(xpc_object_t);
extern void xpc_connection_set_event_handler(xpc_object_t, void (^)(xpc_object_t));
extern void xpc_connection_set_target_queue(xpc_object_t, dispatch_queue_t);
extern void xpc_connection_resume(xpc_object_t);
extern void xpc_connection_send_message_with_reply(xpc_object_t, xpc_object_t, dispatch_queue_t, void (^)(xpc_object_t));

// one serial queue for the listener and every peer: the store takes no locks
EXPORT dispatch_queue_t _CFPasteboardServerQueue;

__attribute__((visibility("hidden"))) void pb_ask_peer(xpc_object_t conn, xpc_object_t msg, void (*done)(void *, xpc_object_t), void *ctx) {
    xpc_connection_send_message_with_reply(conn, msg, _CFPasteboardServerQueue, ^(xpc_object_t r) { done(ctx, r); });
}

EXPORT bool __CFPBStart(void *unused) {
    return true;
}

EXPORT void __CFPasteboardStartServicingConnection(xpc_object_t listener, void *unused) {
    xpc_retain(listener);
    xpc_connection_set_event_handler(listener, ^(xpc_object_t c) {
        if (xpc_get_type(c) != &_xpc_type_connection) return;
        xpc_retain(c);
        pb_client_new(c);
        xpc_connection_set_target_queue(c, _CFPasteboardServerQueue);
        xpc_connection_set_event_handler(c, ^(xpc_object_t m) {
            if (xpc_get_type(m) == &_xpc_type_dictionary) pb_client_message(c, m);
            else pb_client_gone(c);    // an error object: the peer is gone
        });
        xpc_connection_resume(c);
    });
    xpc_connection_resume(listener);
}
