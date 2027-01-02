// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// CFPasteboard: the client of pboard (com.apple.pasteboard.1), behind NSPasteboard, the Pasteboard Manager and drag and drop.  Messages,
// return codes and behaviour as CoreFoundation of macOS 26.7.2 (decompiled, then compared call by call with tests/parity/pasteboard.c
// against the same daemon).  The daemon is Apple's pboard, or d/darwin/pboard, both over the server in CFPearPasteboardServer.c / CFPearPasteboardCore.c.
//
// A pasteboard object keeps a copy of the current generation: entries {item, flavor, data or promise, flags}.  The daemon says when it is
// stale (invalidate-cache: generation changed; invalidate-entries: entries changed) and asks the owner for what it has not given yet
// (flush-entries, fulfill-promise).
// Not done: approval dialogs and paste verification, sandbox extensions / security scope (pearOS has none), pattern detection (the daemon
// answers that there is none), the remote (universal) clipboard.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreFoundation/CFRuntime.h>
#include <dispatch/dispatch.h>
#include <Block.h>
#include <mach/mach_time.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define EXPORT __attribute__((visibility("default")))

typedef void *xpc_object_t;
typedef const struct _xpc_type_s *xpc_type_t;
extern const struct _xpc_type_s _xpc_type_dictionary;
#define XPC_TYPE_DICTIONARY (&_xpc_type_dictionary)
extern xpc_type_t xpc_get_type(xpc_object_t);
extern void xpc_release(xpc_object_t);
extern xpc_object_t xpc_retain(xpc_object_t);
extern xpc_object_t xpc_connection_create_mach_service(const char *, dispatch_queue_t, uint64_t);
extern void xpc_connection_set_event_handler(xpc_object_t, void (^)(xpc_object_t));
extern void xpc_connection_resume(xpc_object_t);
extern void xpc_connection_send_message(xpc_object_t, xpc_object_t);
extern void xpc_connection_send_message_with_reply(xpc_object_t, xpc_object_t, dispatch_queue_t, void (^)(xpc_object_t));
extern xpc_object_t xpc_connection_send_message_with_reply_sync(xpc_object_t, xpc_object_t);
extern xpc_object_t xpc_dictionary_create(const char *const *, const xpc_object_t *, size_t);
extern xpc_object_t xpc_dictionary_create_reply(xpc_object_t);
extern xpc_object_t xpc_dictionary_get_remote_connection(xpc_object_t);
extern void xpc_dictionary_set_value(xpc_object_t, const char *, xpc_object_t);
extern void xpc_dictionary_set_string(xpc_object_t, const char *, const char *);
extern void xpc_dictionary_set_uint64(xpc_object_t, const char *, uint64_t);
extern void xpc_dictionary_set_int64(xpc_object_t, const char *, int64_t);
extern void xpc_dictionary_set_bool(xpc_object_t, const char *, _Bool);
extern void xpc_dictionary_set_data(xpc_object_t, const char *, const void *, size_t);
extern void xpc_dictionary_set_uuid(xpc_object_t, const char *, const unsigned char *);
extern xpc_object_t xpc_dictionary_get_value(xpc_object_t, const char *);
extern const char *xpc_dictionary_get_string(xpc_object_t, const char *);
extern uint64_t xpc_dictionary_get_uint64(xpc_object_t, const char *);
extern int64_t xpc_dictionary_get_int64(xpc_object_t, const char *);
extern _Bool xpc_dictionary_get_bool(xpc_object_t, const char *);
extern const void *xpc_dictionary_get_data(xpc_object_t, const char *, size_t *);
extern const uint8_t *xpc_dictionary_get_uuid(xpc_object_t, const char *);
extern xpc_object_t xpc_array_create(const xpc_object_t *, size_t);
extern void xpc_array_append_value(xpc_object_t, xpc_object_t);
extern size_t xpc_array_get_count(xpc_object_t);
extern xpc_object_t xpc_array_get_value(xpc_object_t, size_t);
extern xpc_object_t _CFXPCCreateXPCObjectFromCFObject(CFTypeRef);
extern CFTypeRef _CFXPCCreateCFObjectFromXPCObject(xpc_object_t);

#define P "com.apple.pboard."

typedef struct __CFPasteboard *CFPasteboardRef;
typedef struct { int32_t err; long gen; } Generation;	// CFPasteboardBeginGeneration's return (rax, rdx): AppKit takes the generation from the second word
typedef struct { int32_t err; long gen; long value; } Result;	// the getters' return, through a hidden pointer
typedef struct { int32_t err; long gen; CFDataRef data; long flags; } DataResult;
typedef struct { int32_t err; long gen; CFArrayRef items, flavors; } ItemsResult;
typedef struct { void *info; Boolean (*function)(void *info, CFPasteboardRef, long gen, long item, CFStringRef flavor); } PromiseKeeper;
typedef Boolean (^KeeperBlock)(CFPasteboardRef, long, long, CFStringRef);
typedef void (^AsyncKeeperBlock)(CFPasteboardRef, long, long, CFStringRef, int, void (^)(Boolean));

enum {
    errNoGeneration = -2,	// "the current generation" given where a number is needed
    errNoData = -3,
    errNoDaemon = -5,
    errStale = -6,		// not the current generation
    errNotOwner = -7,
    errNoItem = -8,
    errNoFlavor = -9,
    errUnavailable = -10,
    errNothingPromised = -11,
    errNotAFile = -15,
    errTooBig = -16,
    errNotEmpty = -19,		// a property of a generation set after it has entries
};

typedef struct {
    long item, flags;
    CFStringRef flavor;
    CFDataRef data;
    CFUUIDRef uuid;		// of a promise
    Boolean promise, hidden, pending;	// pending: not registered with the daemon yet
} Entry;

struct __CFPasteboard {
    CFRuntimeBase base;
    CFStringRef name;
    CFUUIDRef uuid;		// of the pasteboard, from the daemon
    long gen, change;
    Boolean owner, countsValid, entriesValid, haveData, batching, announced;
    Entry *entries;
    size_t n, cap;
    CFDataRef telemetry, token;
    struct __CFPasteboard *next;
};

typedef struct promise {	// what this process has said it will give
    CFUUIDRef uuid;
    CFPasteboardRef pb;
    long gen, item;
    CFStringRef flavor;
    PromiseKeeper keeper;
    KeeperBlock block;
    AsyncKeeperBlock async;
    struct promise *next;
} Promise;

static pthread_mutex_t lock;		// recursive: every pasteboard, promise and the list of them
static xpc_object_t connection;
static CFPasteboardRef all;
static Promise *promises;
#define LOCK() pthread_mutex_lock(&lock)
#define UNLOCK() pthread_mutex_unlock(&lock)

// ---------------------------------------------------------------- entries and promises

static void entryClear(Entry *e) {
    if (e->flavor) CFRelease(e->flavor);
    if (e->data) CFRelease(e->data);
    if (e->uuid) CFRelease(e->uuid);
}
static void entriesClear(CFPasteboardRef pb) {
    for (size_t i = 0; i < pb->n; i++) entryClear(&pb->entries[i]);
    pb->n = 0;
}
static Entry *entryAdd(CFPasteboardRef pb, long item, CFStringRef flavor) {
    if (pb->n == pb->cap) {
        pb->cap = pb->cap ? pb->cap * 2 : 8;
        pb->entries = realloc(pb->entries, pb->cap * sizeof *pb->entries);
    }
    Entry *e = &pb->entries[pb->n++];
    memset(e, 0, sizeof *e);
    e->item = item;
    e->flavor = CFStringCreateCopy(NULL, flavor);
    return e;
}
static Entry *entryFind(CFPasteboardRef pb, long item, CFStringRef flavor) {
    for (size_t i = 0; i < pb->n; i++) if (pb->entries[i].item == item && CFEqual(pb->entries[i].flavor, flavor)) return &pb->entries[i];
    return NULL;
}
static void promisesDrop(CFPasteboardRef pb, long keepGeneration) {
    for (Promise **p = &promises; *p;) {
        Promise *q = *p;
        if (q->pb != pb || q->gen == keepGeneration) { p = &q->next; continue; }
        *p = q->next;
        CFRelease(q->uuid);
        CFRelease(q->flavor);
        if (q->block) Block_release(q->block);
        if (q->async) Block_release(q->async);
        free(q);
    }
}
static Promise *promiseByUUID(CFUUIDRef u) {
    for (Promise *p = promises; p; p = p->next) if (CFEqual(p->uuid, u)) return p;
    return NULL;
}

// the daemon's generation is another one: nothing of ours is current any more
static void newGeneration(CFPasteboardRef pb, long gen, Boolean owner) {
    entriesClear(pb);
    pb->gen = gen;
    pb->owner = owner;
    pb->entriesValid = owner;
    pb->haveData = owner;
    pb->announced = false;
    promisesDrop(pb, gen);
}

// ---------------------------------------------------------------- messages

static void fulfill(Promise *p, int synchronous);
static void flush(CFPasteboardRef pb, Boolean wait);

static xpc_object_t cfxpc(CFTypeRef o) { return _CFXPCCreateXPCObjectFromCFObject(o); }
static void setCF(xpc_object_t d, const char *key, CFTypeRef o) {
    if (!o) return;
    xpc_object_t x = cfxpc(o);
    if (!x) return;
    xpc_dictionary_set_value(d, key, x);
    xpc_release(x);
}
static xpc_object_t message(CFPasteboardRef pb, const char *command) {
    xpc_object_t m = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_string(m, P "message", command);
    setCF(m, P "pboardName", pb->name);
    setCF(m, P "uuid", pb->uuid);
    return m;
}
static xpc_object_t entryMessage(const Entry *e, Boolean withData) {
    xpc_object_t d = xpc_dictionary_create(NULL, NULL, 0);
    setCF(d, "flavorName", e->flavor);
    xpc_dictionary_set_bool(d, "hidden", e->hidden);
    xpc_dictionary_set_int64(d, "identifier", e->item);
    if (e->flags) xpc_dictionary_set_uint64(d, "dataflags", e->flags);
    if (e->uuid) {
        xpc_dictionary_set_bool(d, "promise", true);
        setCF(d, "uuid", e->uuid);
    }
    if (withData && e->data) xpc_dictionary_set_data(d, "data", CFDataGetBytePtr(e->data), CFDataGetLength(e->data));
    return d;
}
// sends and releases the message; NULL when there is no daemon
static xpc_object_t ask(xpc_object_t m) {
    xpc_object_t r = xpc_connection_send_message_with_reply_sync(connection, m);
    xpc_release(m);
    if (r && xpc_get_type(r) == XPC_TYPE_DICTIONARY) return r;
    if (r) xpc_release(r);
    return NULL;
}
static void tell(xpc_object_t m) {
    xpc_connection_send_message(connection, m);
    xpc_release(m);
}

static void handleFulfill(xpc_object_t m) {
    CFUUIDRef u = NULL;
    xpc_object_t x = xpc_dictionary_get_value(m, P "entry-uuid");
    if (x) u = (CFUUIDRef)_CFXPCCreateCFObjectFromXPCObject(x);
    xpc_retain(m);
    // the keeper runs on the main thread's run loop, as on macOS
    CFRunLoopRef main = CFRunLoopGetMain();
    CFRunLoopPerformBlock(main, kCFRunLoopCommonModes, ^{
        Boolean given = false;
        LOCK();
        Promise *p = u ? promiseByUUID(u) : NULL;
        UNLOCK();
        if (p) {
            CFPasteboardRef pb = (CFPasteboardRef)CFRetain(p->pb);
            long item = p->item;
            CFStringRef flavor = CFStringCreateCopy(NULL, p->flavor);
            fulfill(p, 1);
            LOCK();
            Entry *e = entryFind(pb, item, flavor);
            given = e && e->data;
            if (given) flush(pb, false);
            UNLOCK();
            CFRelease(flavor);
            CFRelease(pb);
        }
        xpc_object_t r = xpc_dictionary_create_reply(m);
        if (r) {
            xpc_dictionary_set_bool(r, P "success", given);
            xpc_connection_send_message(xpc_dictionary_get_remote_connection(r), r);
            xpc_release(r);
        }
        xpc_release(m);
        if (u) CFRelease(u);
    });
    CFRunLoopWakeUp(main);
}

static void handleEvent(xpc_object_t m) {
    if (xpc_get_type(m) != XPC_TYPE_DICTIONARY) {	// the daemon went away: ask again next time
        // not on this queue: a caller may hold the lock over a synchronous send that waits for this handler to return
        dispatch_async(dispatch_get_global_queue(0, 0), ^{
            LOCK();
            for (CFPasteboardRef pb = all; pb; pb = pb->next) pb->countsValid = pb->entriesValid = false;
            UNLOCK();
        });
        return;
    }
    const char *command = xpc_dictionary_get_string(m, P "message");
    if (!command || strncmp(command, P, sizeof P - 1)) return;
    command += sizeof P - 1;
    if (!strcmp(command, "fulfill-promise")) { handleFulfill(m); return; }
    xpc_object_t x = xpc_dictionary_get_value(m, P "uuid");
    CFTypeRef u = x ? _CFXPCCreateCFObjectFromXPCObject(x) : NULL;
    if (!u) return;
    Boolean asked = !strcmp(command, "flush-entries");
    // flush-entries carries the generation as int64, the invalidations as uint64 (as CoreFoundation reads them)
    long gen = asked ? (long)xpc_dictionary_get_int64(m, P "generation") : (long)xpc_dictionary_get_uint64(m, P "generation");
    LOCK();
    for (CFPasteboardRef pb = all; pb; pb = pb->next) {
        if (!pb->uuid || !CFEqual(pb->uuid, u)) continue;
        if (!strcmp(command, "flush-entries")) {
            if (gen == pb->gen) flush(pb, false);
        } else if (!strcmp(command, "invalidate-cache")) {
            if (gen != pb->gen) pb->countsValid = pb->entriesValid = false;
        } else if (!strcmp(command, "invalidate-entries")) {
            if (gen == pb->gen) pb->entriesValid = false;
        }
    }
    UNLOCK();
    CFRelease(u);
    if (asked) {	// the daemon waits for the entries before it goes on
        xpc_object_t r = xpc_dictionary_create_reply(m);
        if (r) {
            xpc_connection_send_message(xpc_dictionary_get_remote_connection(r), r);
            xpc_release(r);
        }
    }
}

// ---------------------------------------------------------------- the daemon's state

static void adoptCounts(CFPasteboardRef pb, long gen, long change) {
    if (gen != pb->gen) newGeneration(pb, gen, false);
    pb->change = change;
    pb->countsValid = true;
}
static int counts(CFPasteboardRef pb) {
    if (pb->countsValid) return 0;
    xpc_object_t r = ask(message(pb, P "get-counts"));
    if (!r) return errNoDaemon;
    adoptCounts(pb, (long)xpc_dictionary_get_uint64(r, P "generation"), (long)xpc_dictionary_get_uint64(r, P "change"));
    xpc_release(r);
    return 0;
}

// the entries of the current generation, with their data too when withData
static int refresh(CFPasteboardRef pb, Boolean withData) {
    if (pb->entriesValid && (!withData || pb->haveData)) return 0;
    flush(pb, false);
    xpc_object_t m = message(pb, P "refresh-cache");
    // no change count: with one equal to the daemon's, Apple's pboard leaves the entries out of the reply
    xpc_dictionary_set_bool(m, P "includeAvailableData", withData);
    xpc_object_t r = ask(m);
    if (!r) return errNoDaemon;
    int err = (int)xpc_dictionary_get_int64(r, P "error");
    long gen = (long)xpc_dictionary_get_uint64(r, P "generation");
    if (gen != pb->gen) newGeneration(pb, gen, false);
    if (gen) pb->change = (long)xpc_dictionary_get_uint64(r, P "change");
    pb->countsValid = true;
    xpc_object_t array = xpc_dictionary_get_value(r, P "entry-array");
    if (!err) {		// no array: no entries
        Entry *old = pb->entries;
        size_t oldN = pb->n;
        pb->entries = NULL;
        pb->n = pb->cap = 0;
        for (size_t i = 0; array && i < xpc_array_get_count(array); i++) {
            xpc_object_t d = xpc_array_get_value(array, i);
            const char *name = xpc_dictionary_get_string(d, "flavorName");
            CFStringRef flavor = name ? CFStringCreateWithCString(NULL, name, kCFStringEncodingUTF8) : NULL;
            if (!flavor) continue;
            Entry *e = entryAdd(pb, (long)xpc_dictionary_get_int64(d, "identifier"), flavor);
            CFRelease(flavor);
            e->flags = (long)xpc_dictionary_get_uint64(d, "dataflags");
            e->hidden = xpc_dictionary_get_bool(d, "hidden");
            e->promise = xpc_dictionary_get_bool(d, "promise");
            const uint8_t *u = xpc_dictionary_get_uuid(d, "uuid");
            if (u) e->uuid = CFUUIDCreateFromUUIDBytes(NULL, *(const CFUUIDBytes *)u);
            size_t length = 0;
            const void *bytes = xpc_dictionary_get_data(d, "data", &length);
            if (xpc_dictionary_get_value(d, "data")) e->data = CFDataCreate(NULL, bytes, length);
            for (size_t j = 0; !e->data && j < oldN; j++)	// data already here
                if (old[j].item == e->item && CFEqual(old[j].flavor, e->flavor) && old[j].data) e->data = CFRetain(old[j].data);
            if (e->data) e->promise = false;
        }
        for (size_t j = 0; j < oldN; j++) entryClear(&old[j]);
        free(old);
    }
    pb->entriesValid = true;
    pb->haveData = withData;
    xpc_release(r);
    return err;
}

// registers what the daemon has not heard of
static void flush(CFPasteboardRef pb, Boolean wait) {
    xpc_object_t array = NULL;
    for (size_t i = 0; i < pb->n; i++) {
        Entry *e = &pb->entries[i];
        if (!e->pending) continue;
        if (!array) array = xpc_array_create(NULL, 0);
        xpc_object_t d = entryMessage(e, true);
        xpc_array_append_value(array, d);
        xpc_release(d);
        e->pending = false;
    }
    pb->announced = false;
    if (!array) return;
    xpc_object_t m = message(pb, P "register-entries");
    xpc_dictionary_set_uint64(m, P "generation", pb->gen);
    xpc_dictionary_set_uint64(m, P "change", pb->change);
    xpc_dictionary_set_value(m, P "entry-array", array);
    xpc_release(array);
    if (wait) {
        xpc_object_t r = ask(m);
        if (r) xpc_release(r);
    } else {
        xpc_connection_send_message_with_reply(connection, m, dispatch_get_global_queue(0, 0), ^(xpc_object_t r) { (void)r; });
        xpc_release(m);
    }
}

// a local change of an entry: at once, or (batching) announced now and registered a little later
static void changed(CFPasteboardRef pb, Entry *e) {
    // the data of a promise is registered before going on: the daemon has to hold it when the keeper's reply reaches it
    Boolean fulfilled = e->uuid && e->data;
    e->pending = true;
    pb->change++;
    for (CFPasteboardRef o = all; o; o = o->next)	// other objects of this process for the same pasteboard are not told by the daemon
        if (o != pb && pb->uuid && o->uuid && CFEqual(o->uuid, pb->uuid)) o->entriesValid = false;
    if (!pb->batching || fulfilled) { flush(pb, fulfilled); return; }
    if (pb->announced) return;
    pb->announced = true;
    xpc_object_t m = message(pb, P "has-entries");
    xpc_dictionary_set_uint64(m, P "generation", pb->gen);
    tell(m);
    CFRetain(pb);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 50 * NSEC_PER_MSEC), dispatch_get_global_queue(0, 0), ^{
        LOCK();
        flush(pb, false);
        UNLOCK();
        CFRelease(pb);
    });
}

// ---------------------------------------------------------------- the object

static void deallocate(CFTypeRef cf) {
    CFPasteboardRef pb = (CFPasteboardRef)cf;
    LOCK();
    flush(pb, false);
    for (CFPasteboardRef *p = &all; *p; p = &(*p)->next) if (*p == pb) { *p = pb->next; break; }
    promisesDrop(pb, -1);
    if (pb->uuid) tell(message(pb, P "release"));
    entriesClear(pb);
    free(pb->entries);
    if (pb->uuid) CFRelease(pb->uuid);
    if (pb->telemetry) CFRelease(pb->telemetry);
    if (pb->token) CFRelease(pb->token);
    CFRelease(pb->name);
    UNLOCK();
}
static CFStringRef describe(CFTypeRef cf) {
    CFPasteboardRef pb = (CFPasteboardRef)cf;
    return CFStringCreateWithFormat(NULL, NULL, CFSTR("<CFPasteboard %p [%p]>{name = %@}"), cf, CFGetAllocator(cf), pb->name);
}
static CFTypeID typeID;
static const CFRuntimeClass pasteboardClass = {0, "CFPasteboard", NULL, NULL, deallocate, NULL, NULL, NULL, describe};

EXPORT CFTypeID CFPasteboardGetTypeID(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{ typeID = _CFRuntimeRegisterClass(&pasteboardClass); });
    return typeID;
}

static void setup(void) {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&lock, &attr);
    pthread_mutexattr_destroy(&attr);
    dispatch_queue_t queue = dispatch_queue_create("com.apple.CFPasteboard.client-messages", NULL);
    connection = xpc_connection_create_mach_service("com.apple.pasteboard.1", queue, 0);
    xpc_connection_set_event_handler(connection, ^(xpc_object_t m) { handleEvent(m); });
    xpc_connection_resume(connection);
}

EXPORT CFPasteboardRef CFPasteboardCreate(CFAllocatorRef allocator, CFStringRef name) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, setup);
    CFPasteboardRef pb = (CFPasteboardRef)_CFRuntimeCreateInstance(allocator, CFPasteboardGetTypeID(), sizeof(struct __CFPasteboard) - sizeof(CFRuntimeBase), NULL);
    if (!pb) return NULL;
    memset((char *)pb + sizeof(CFRuntimeBase), 0, sizeof(struct __CFPasteboard) - sizeof(CFRuntimeBase));
    pb->name = CFStringCreateCopy(NULL, name ? name : CFSTR("Apple CFPasteboard general"));
    CFUUIDRef mine = CFUUIDCreate(NULL);
    pb->uuid = mine;
    xpc_object_t r = ask(message(pb, P "create"));
    pb->uuid = NULL;
    CFRelease(mine);
    xpc_object_t x = r ? xpc_dictionary_get_value(r, P "uuid") : NULL;
    if (x) pb->uuid = (CFUUIDRef)_CFXPCCreateCFObjectFromXPCObject(x);
    if (!pb->uuid) {
        if (r) xpc_release(r);
        CFRelease(pb->name);
        pb->name = CFSTR("");
        CFRelease(pb);
        return NULL;
    }
    // generation 0 is what a new object holds already: its change count stays 0 until something happens
    long gen = (long)xpc_dictionary_get_uint64(r, P "generation");
    if (gen) {
        pb->gen = gen;
        pb->change = (long)xpc_dictionary_get_uint64(r, P "change");
    }
    pb->owner = xpc_dictionary_get_bool(r, P "isOwner");
    pb->countsValid = true;
    xpc_release(r);
    LOCK();
    pb->next = all;
    all = pb;
    UNLOCK();
    return pb;
}

EXPORT CFPasteboardRef CFPasteboardCreateUnique(void) {
    uint64_t now = mach_absolute_time();
    CFStringRef name = CFStringCreateWithFormat(NULL, NULL, CFSTR("CFPasteboardUnique-%x%x"), (unsigned)(now >> 32), (unsigned)now);
    CFPasteboardRef pb = CFPasteboardCreate(NULL, name);
    CFRelease(name);
    return pb;
}

EXPORT CFStringRef CFPasteboardCopyName(CFPasteboardRef pb) { return CFStringCreateCopy(NULL, pb->name); }

EXPORT long CFPasteboardGetGenerationCount(CFPasteboardRef pb) {
    LOCK();
    long v = counts(pb) ? -1 : pb->gen;
    UNLOCK();
    return v;
}
EXPORT long CFPasteboardGetChangeCount(CFPasteboardRef pb) {
    LOCK();
    long v = counts(pb) ? -1 : pb->change;
    UNLOCK();
    return v;
}

EXPORT Generation CFPasteboardBeginGeneration(CFPasteboardRef pb) {
    LOCK();
    xpc_object_t r = ask(message(pb, P "begin-generation"));
    int err = errNoDaemon;
    if (r) {
        err = 0;
        newGeneration(pb, (long)xpc_dictionary_get_uint64(r, P "generation"), true);
        pb->change = (long)xpc_dictionary_get_uint64(r, P "change");
        pb->countsValid = true;
        xpc_release(r);
    }
    Generation result = { err, err ? -1 : pb->gen };
    UNLOCK();
    return result;
}

// ---------------------------------------------------------------- writing

static int writable(CFPasteboardRef pb, long gen) {
    if (gen == -1) return errNoGeneration;
    if (!pb->owner) return errNotOwner;
    return gen == pb->gen ? 0 : errStale;
}
static int setData(CFPasteboardRef pb, long item, CFStringRef flavor, CFDataRef data, long flags) {
    if (!data) return errNoData;
    CFIndex length = CFDataGetLength(data);
    if (length >= 0x10000000) return errTooBig;
    if (length == 42 && CFEqual(flavor, CFSTR("public.url")) && !memcmp(CFDataGetBytePtr(data), "bplist00", 8)) return errNoData;	// as macOS: a property list is not a URL
    Entry *e = entryFind(pb, item, flavor);
    if (!e) e = entryAdd(pb, item, flavor);
    CFDataRef copy = CFDataCreateCopy(NULL, data);
    if (e->data) CFRelease(e->data);
    e->data = copy;
    e->flags = flags;
    e->promise = false;
    changed(pb, e);
    return 0;
}

EXPORT int32_t CFPasteboardSetData(CFPasteboardRef pb, long gen, long item, CFStringRef flavor, CFDataRef data, long flags) {
    LOCK();
    int err = writable(pb, gen);
    if (!err) err = setData(pb, item, flavor, data, flags);
    UNLOCK();
    return err;
}

static int promise(CFPasteboardRef pb, long gen, long item, CFStringRef flavor, PromiseKeeper keeper, KeeperBlock block, AsyncKeeperBlock async) {
    LOCK();
    int err = writable(pb, gen);
    if (!err) {
        Entry *e = entryFind(pb, item, flavor);
        if (!e) e = entryAdd(pb, item, flavor);
        if (e->data) CFRelease(e->data);
        e->data = NULL;
        if (e->uuid) CFRelease(e->uuid);
        e->uuid = CFUUIDCreate(NULL);
        e->promise = true;
        Promise *p = calloc(1, sizeof *p);
        p->uuid = CFRetain(e->uuid);
        p->pb = pb;
        p->gen = gen;
        p->item = item;
        p->flavor = CFStringCreateCopy(NULL, flavor);
        p->keeper = keeper;
        p->block = block ? Block_copy(block) : NULL;
        p->async = async ? Block_copy(async) : NULL;
        Promise **end = &promises;
        while (*end) end = &(*end)->next;
        *end = p;
        changed(pb, e);
    }
    UNLOCK();
    return err;
}
EXPORT int32_t CFPasteboardPromiseData(CFPasteboardRef pb, long gen, long item, CFStringRef flavor, const PromiseKeeper *keeper) {
    if (!keeper) return errNoData;
    return promise(pb, gen, item, flavor, *keeper, NULL, NULL);
}
EXPORT int32_t CFPasteboardPromiseDataUsingBlock(CFPasteboardRef pb, long gen, long item, CFStringRef flavor, KeeperBlock block) {
    return promise(pb, gen, item, flavor, (PromiseKeeper){0}, block, NULL);
}
EXPORT int32_t CFPasteboardPromiseDataUsingAsyncBlock(CFPasteboardRef pb, long gen, long item, CFStringRef flavor, AsyncKeeperBlock block) {
    return promise(pb, gen, item, flavor, (PromiseKeeper){0}, NULL, block);
}

// calls the keeper of a promise; the data arrives through CFPasteboardSetData.  Not called with the lock held.
static void fulfill(Promise *p, int synchronous) {
    LOCK();
    CFPasteboardRef pb = (CFPasteboardRef)CFRetain(p->pb);
    long gen = p->gen, item = p->item;
    CFStringRef flavor = CFStringCreateCopy(NULL, p->flavor);
    PromiseKeeper keeper = p->keeper;
    KeeperBlock block = p->block ? Block_copy(p->block) : NULL;
    AsyncKeeperBlock async = p->async ? Block_copy(p->async) : NULL;
    UNLOCK();
    if (keeper.function) keeper.function(keeper.info, pb, gen, item, flavor);
    if (block) { block(pb, gen, item, flavor); Block_release(block); }
    if (async) {
        __block Boolean done = false;
        async(pb, gen, item, flavor, synchronous, ^(Boolean given) { (void)given; done = true; });
        CFAbsoluteTime limit = CFAbsoluteTimeGetCurrent() + 30;
        while (!done && CFAbsoluteTimeGetCurrent() < limit)
            if (CFRunLoopRunInMode(CFSTR("com.apple.CFPasteboard.promise"), 0.01, true) == kCFRunLoopRunFinished) usleep(2000);
        Block_release(async);
    }
    CFRelease(flavor);
    CFRelease(pb);
}

static void resolve(CFPasteboardRef only) {
    for (;;) {
        Promise *next = NULL;
        LOCK();
        for (Promise *p = promises; p && !next; p = p->next) {
            Entry *e = (!only || p->pb == only) && p->gen == p->pb->gen ? entryFind(p->pb, p->item, p->flavor) : NULL;
            if (e && e->promise && !e->data && e->uuid && CFEqual(e->uuid, p->uuid)) next = p;
        }
        UNLOCK();
        if (!next) return;
        CFUUIDRef u = CFRetain(next->uuid);
        fulfill(next, 1);
        LOCK();
        Promise *p = promiseByUUID(u);
        if (p) {	// a keeper that gave nothing is not asked again
            Entry *e = entryFind(p->pb, p->item, p->flavor);
            if (e && !e->data) e->promise = false;
        }
        UNLOCK();
        CFRelease(u);
    }
}
EXPORT int32_t CFPasteboardResolvePromisedData(CFPasteboardRef pb, long gen) {
    LOCK();
    int err = counts(pb);
    if (!err && gen != -1 && gen != pb->gen) err = errStale;
    UNLOCK();
    if (err) return err;
    if (pb->owner) {
        Boolean left = false;
        LOCK();
        for (size_t i = 0; i < pb->n; i++) left |= pb->entries[i].promise && !pb->entries[i].data;
        UNLOCK();
        if (!left) return errNothingPromised;
        resolve(pb);
        return 0;
    }
    // somebody else's promises: the daemon asks their owner
    xpc_object_t m = message(pb, P "resolve-pboard-promises");
    xpc_object_t reply = ask(m);
    if (!reply) return errNoDaemon;
    err = (int)xpc_dictionary_get_int64(reply, P "error");
    xpc_release(reply);
    LOCK();
    pb->entriesValid = false;
    UNLOCK();
    return err;
}
EXPORT void CFPasteboardResolveAllPromisedData(void) { resolve(NULL); }

EXPORT void CFPasteboardEnableBatching(CFPasteboardRef pb) {
    LOCK();
    pb->batching = true;
    UNLOCK();
}
EXPORT void CFPasteboardFlushEntries(CFPasteboardRef pb) {
    LOCK();
    flush(pb, true);
    UNLOCK();
}
EXPORT void pearPasteboardInvalidateCache(CFPasteboardRef pb) __asm__("__CFPasteboardInvalidateCache");
EXPORT void pearPasteboardInvalidateCache(CFPasteboardRef pb) {
    LOCK();
    flush(pb, true);
    pb->countsValid = pb->entriesValid = false;
    UNLOCK();
}

// ---------------------------------------------------------------- reading

// common start of the getters: the cache is filled and the generation asked for is the current one.  Returns with the lock held.
static int readable(CFPasteboardRef pb, long gen, Boolean withData) {
    LOCK();
    int err = refresh(pb, withData);
    if (!err && gen != -1 && gen != pb->gen) err = errStale;
    return err;
}
// the item numbers in the order they appeared; returns how many
static long items(CFPasteboardRef pb, long index, long *item) {
    long count = 0;
    for (size_t i = 0; i < pb->n; i++) {
        size_t j = 0;
        while (j < i && pb->entries[j].item != pb->entries[i].item) j++;
        if (j < i) continue;
        if (++count == index && item) *item = pb->entries[i].item;
    }
    return count;
}
static Boolean hasItem(CFPasteboardRef pb, long item) {
    for (size_t i = 0; i < pb->n; i++) if (pb->entries[i].item == item) return true;
    return false;
}

EXPORT Result CFPasteboardGetItemCount(CFPasteboardRef pb, long gen) {
    Result r = {readable(pb, gen, false), 0, 0};
    r.gen = pb->gen;
    if (!r.err) r.value = items(pb, 0, NULL);
    UNLOCK();
    return r;
}
EXPORT Result CFPasteboardGetItemAtIndex(CFPasteboardRef pb, long gen, long index) {
    Result r = {readable(pb, gen, false), 0, 0};
    r.gen = pb->gen;
    if (!r.err && (index < 1 || index > items(pb, index, &r.value))) r.err = errNoItem, r.value = 0;
    UNLOCK();
    return r;
}
static Result flavorsOf(CFPasteboardRef pb, long gen, long item, CFMutableArrayRef into) {
    Result r = {readable(pb, gen, false), 0, 0};
    r.gen = pb->gen;
    if (!r.err && !hasItem(pb, item)) r.err = errNoItem;
    for (size_t i = 0; !r.err && i < pb->n; i++) {
        if (pb->entries[i].item != item || pb->entries[i].hidden) continue;
        if (into) CFArrayAppendValue(into, pb->entries[i].flavor);
        r.value++;
    }
    UNLOCK();
    return r;
}
EXPORT Result CFPasteboardGetFlavorCount(CFPasteboardRef pb, long gen, long item) { return flavorsOf(pb, gen, item, NULL); }
EXPORT Result CFPasteboardCopyFlavorsForItem(CFPasteboardRef pb, long gen, long item) {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    Result r = flavorsOf(pb, gen, item, a);
    if (r.err) CFRelease(a), r.value = 0;
    else r.value = (long)a;
    return r;
}
EXPORT ItemsResult CFPasteboardCopyItemsAndFlavors(CFPasteboardRef pb, long gen) {
    ItemsResult r = {readable(pb, gen, false), 0, NULL, NULL};
    r.gen = pb->gen;
    if (!r.err) {
        CFMutableArrayRef numbers = CFArrayCreateMutable(NULL, 0, NULL), flavors = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
        for (size_t i = 0; i < pb->n; i++) {
            if (pb->entries[i].hidden) continue;
            CFArrayAppendValue(numbers, (const void *)pb->entries[i].item);
            CFArrayAppendValue(flavors, pb->entries[i].flavor);
        }
        r.items = numbers;
        r.flavors = flavors;
    }
    UNLOCK();
    return r;
}

// the entry asked for, or why not; lock held
static int find(CFPasteboardRef pb, long item, CFStringRef flavor, Entry **e) {
    if (!hasItem(pb, item)) return errNoItem;
    *e = entryFind(pb, item, flavor);
    return *e ? 0 : errNoFlavor;
}

EXPORT DataResult CFPasteboardCopyData(CFPasteboardRef pb, long gen, long item, CFStringRef flavor) {
    DataResult r = {readable(pb, gen, false), 0, NULL, 0};
    r.gen = pb->gen;
    Entry *e = NULL;
    if (!r.err) r.err = find(pb, item, flavor, &e);
    if (!r.err && !e->data && e->uuid) {
        Promise *p = promiseByUUID(e->uuid);
        if (p) {		// promised by this process: ask the keeper here, the daemon could not reach us while we wait for it
            UNLOCK();
            fulfill(p, 0);
            LOCK();
            r.err = find(pb, item, flavor, &e);
        }
    }
    if (!r.err && !e->data) {
        xpc_object_t m = message(pb, P "request-data"), d = entryMessage(e, false);
        xpc_dictionary_set_value(m, P "entry", d);
        xpc_release(d);
        xpc_dictionary_set_uint64(m, P "generation", pb->gen);
        xpc_dictionary_set_bool(m, P "expectPasteVerificationToken", false);
        if (pb->token) xpc_dictionary_set_data(m, P "pasteVerificationToken", CFDataGetBytePtr(pb->token), CFDataGetLength(pb->token));
        xpc_object_t reply = ask(m);
        if (!reply) r.err = errNoDaemon;
        else {
            xpc_object_t got = xpc_dictionary_get_value(reply, P "entry");
            size_t length = 0;
            const void *bytes = got ? xpc_dictionary_get_data(got, "data", &length) : NULL;
            if (got && xpc_dictionary_get_value(got, "data")) {
                e->data = CFDataCreate(NULL, bytes, length);
                e->flags = (long)xpc_dictionary_get_uint64(got, "dataflags");
                e->promise = false;
            } else {
                r.err = (int)xpc_dictionary_get_int64(reply, P "error");
                if (!r.err) r.err = errUnavailable;
            }
            xpc_release(reply);
        }
    }
    if (!r.err) {
        if (!e->data) r.err = errUnavailable;
        else r.data = CFRetain(e->data), r.flags = e->flags;
    }
    UNLOCK();
    return r;
}

EXPORT Result CFPasteboardIsDataPromised(CFPasteboardRef pb, long gen, long item, CFStringRef flavor) {
    Result r = {readable(pb, gen, false), 0, 0};
    r.gen = pb->gen;
    Entry *e = NULL;
    if (!r.err) r.err = find(pb, item, flavor, &e);
    if (!r.err) r.value = e->promise && !e->data;
    UNLOCK();
    return r;
}
EXPORT Result CFPasteboardGetDataFlags(CFPasteboardRef pb, long gen, long item, CFStringRef flavor) {
    Result r = {readable(pb, gen, false), 0, 0};
    r.gen = pb->gen;
    Entry *e = NULL;
    if (!r.err) r.err = find(pb, item, flavor, &e);
    if (!r.err) r.value = e->flags;
    UNLOCK();
    return r;
}
EXPORT Result CFPasteboardSetDataFlags(CFPasteboardRef pb, long gen, long item, CFStringRef flavor, long flags) {
    if (gen == -1) return (Result){errNoGeneration, 0, 0};
    Result r = {readable(pb, gen, false), 0, 0};
    r.gen = pb->gen;
    Entry *e = NULL;
    if (!r.err) r.err = find(pb, item, flavor, &e);
    if (!r.err) {
        e->flags = flags;
        r.value = flags;
        if (pb->owner) changed(pb, e);
        else {
            xpc_object_t m = message(pb, P "set-data-flags"), d = entryMessage(e, false);
            xpc_dictionary_set_value(m, P "entry", d);
            xpc_release(d);
            xpc_dictionary_set_uint64(m, P "generation", pb->gen);
            xpc_object_t reply = ask(m);
            if (!reply) r.err = errNoDaemon;
            else {
                r.err = (int)xpc_dictionary_get_int64(reply, P "error");
                if (!r.err) pb->change = (long)xpc_dictionary_get_uint64(reply, P "change");
                xpc_release(reply);
            }
        }
    }
    UNLOCK();
    return r;
}

static int applyEntries(CFPasteboardRef pb, long gen, void (^each)(Entry *, long length, const UInt8 *bytes, Boolean *stop)) {
    int err = readable(pb, gen, true);
    // copy what is there: the callee may use the pasteboard
    size_t n = err ? 0 : pb->n;
    Entry *copy = calloc(n ? n : 1, sizeof *copy);
    for (size_t i = 0; i < n; i++) {
        copy[i] = pb->entries[i];
        CFRetain(copy[i].flavor);
        copy[i].data = NULL;
    }
    UNLOCK();
    Boolean stop = false;
    for (size_t i = 0; i < n && !stop; i++) {
        DataResult d = CFPasteboardCopyData(pb, gen, copy[i].item, copy[i].flavor);
        each(&copy[i], d.data ? CFDataGetLength(d.data) : -1, d.data ? CFDataGetBytePtr(d.data) : NULL, &stop);
        if (d.data) CFRelease(d.data);
    }
    for (size_t i = 0; i < n; i++) CFRelease(copy[i].flavor);
    free(copy);
    return err;
}
EXPORT int32_t CFPasteboardApplyFunction(CFPasteboardRef pb, long gen, void (*function)(const void *, void *), void *context) {
    __block long current = 0;
    LOCK();
    if (!counts(pb)) current = pb->gen;
    UNLOCK();
    return applyEntries(pb, gen, ^(Entry *e, long length, const UInt8 *bytes, Boolean *stop) {
        (void)stop;
        struct { long gen, item; CFStringRef flavor; const UInt8 *bytes; long length, flags; } info = {current, e->item, e->flavor, bytes, length, e->flags};
        function(&info, context);
    });
}
EXPORT int32_t CFPasteboardEnumeratePasteboardUsingBlock(CFPasteboardRef pb, long gen, void (^block)(long, long, CFStringRef, CFDataRef, long, Boolean *)) {
    __block long current = 0;
    LOCK();
    if (!counts(pb)) current = pb->gen;
    UNLOCK();
    return applyEntries(pb, gen, ^(Entry *e, long length, const UInt8 *bytes, Boolean *stop) {
        if (!bytes && length < 0) return;
        CFDataRef data = CFDataCreate(NULL, bytes, length);
        block(current, e->item, e->flavor, data, e->flags, stop);
        CFRelease(data);
    });
}

// ---------------------------------------------------------------- properties of a generation

EXPORT Result CFPasteboardGetIsExcludedFromHistory(CFPasteboardRef pb, long gen) {
    if (gen == -1) return (Result){errNoGeneration, 0, 0};
    Result r = {0, 0, 0};
    LOCK();
    r.err = counts(pb);
    if (!r.err && gen != pb->gen) r.err = errStale;
    r.gen = pb->gen;
    if (!r.err) {
        xpc_object_t m = message(pb, P "get-is-excluded-from-history");
        xpc_dictionary_set_uint64(m, P "generation", gen);
        xpc_object_t reply = ask(m);
        if (!reply) r.err = errNoDaemon;
        else {
            r.err = (int)xpc_dictionary_get_int64(reply, P "error");
            if (!r.err) r.value = xpc_dictionary_get_bool(reply, P "isExcluded");
            xpc_release(reply);
        }
    }
    UNLOCK();
    return r;
}
// set by the owner before the first entry; the daemon takes these from entitled programs only
static int generationProperty(CFPasteboardRef pb, long gen, const char *command, const char *key, CFTypeRef value) {
    LOCK();
    int err = writable(pb, gen);
    if (!err && pb->n) err = errNotEmpty;
    if (!err) {
        xpc_object_t m = message(pb, command);
        xpc_dictionary_set_uint64(m, P "generation", gen);
        if (key) setCF(m, key, value);
        tell(m);
    }
    UNLOCK();
    return err;
}
EXPORT int32_t CFPasteboardSetIsExcludedFromHistory(CFPasteboardRef pb, long gen, Boolean excluded) {
    return generationProperty(pb, gen, P "set-is-excluded-from-history", P "isExcluded", excluded ? kCFBooleanTrue : kCFBooleanFalse);
}
EXPORT int32_t CFPasteboardSetExpirationDate(CFPasteboardRef pb, long gen, CFDateRef date) {
    return generationProperty(pb, gen, P "set-expiration-date", P "date", date);
}
EXPORT int32_t CFPasteboardMakeGenerationLocalOnly(CFPasteboardRef pb, long gen) {
    return generationProperty(pb, gen, P "make-generation-local", NULL, NULL);
}

EXPORT Result CFPasteboardCopySourceSigningIdentifier(CFPasteboardRef pb, long gen) {
    if (gen == -1) return (Result){errNoGeneration, 0, 0};
    Result r = {0, 0, 0};
    LOCK();
    r.err = counts(pb);
    if (!r.err && gen != pb->gen) r.err = errStale;
    r.gen = pb->gen;
    if (!r.err) {	// the daemon tells it to entitled programs only (-21 for the others)
        xpc_object_t m = message(pb, P "get-paste-source");
        xpc_dictionary_set_uint64(m, P "generation", gen);
        xpc_object_t reply = ask(m);
        if (!reply) r.err = errNoDaemon;
        else {
            r.err = (int)xpc_dictionary_get_int64(reply, P "error");
            if (!r.err) r.err = errUnavailable;	// the form of a recorded source is not known
            xpc_release(reply);
        }
    }
    UNLOCK();
    return r;
}

static int restriction(CFPasteboardRef pb, long gen, const char *command, int pid) {
    if (gen == -1) return errNoGeneration;
    LOCK();
    xpc_object_t m = message(pb, command);
    xpc_dictionary_set_uint64(m, P "generation", gen);
    if (pid) xpc_dictionary_set_int64(m, P "pid", pid);
    xpc_object_t reply = ask(m);
    int err = errNoDaemon;
    if (reply) {
        err = (int)xpc_dictionary_get_int64(reply, P "error");
        xpc_release(reply);
    }
    UNLOCK();
    return err;
}
EXPORT int32_t CFPasteboardRestrictSandboxExtensionAccess(CFPasteboardRef pb, long gen) { return restriction(pb, gen, P "restrict-extension", 0); }
EXPORT int32_t CFPasteboardAllowSandboxExtensionAccessForPID(CFPasteboardRef pb, long gen, int pid) { return restriction(pb, gen, P "restrict-extension-process", pid); }
EXPORT int32_t CFPasteboardAllowSandboxExtensionAccessForProcess(CFPasteboardRef pb, long gen) { return restriction(pb, gen, P "restrict-extension-process", getpid()); }
EXPORT void pearReleaseExtensions(void) __asm__("__CFPasteboardReleasePreviouslyConsumedSandboxExtensions");
EXPORT void pearReleaseExtensions(void) {}
// pearOS has no sandbox extensions: there is no scope to attach or to make data of
EXPORT Boolean CFPasteboardAttachSecurityScopeToURL(CFPasteboardRef pb, long gen, long item, CFURLRef url) { (void)pb, (void)gen, (void)item, (void)url; return false; }
EXPORT CFDataRef CFPasteboardCreateSecurityScopeDataForURL(CFURLRef url) { (void)url; return NULL; }

// ---------------------------------------------------------------- drags and file promises

EXPORT void CFPasteboardBeginDragAndDrop(void) {}	// empty on macOS too
EXPORT void CFPasteboardEndDragAndDrop(void) {}

// the receiver of a promised file says where it wants it and as what type: an entry of the current generation, though it is not the owner
EXPORT CFDataRef CFPasteboardCreateDataForString(CFAllocatorRef, CFStringRef);
static int receiverEntry(CFPasteboardRef pb, long gen, long index, CFStringRef flavor, CFDataRef data, long flags) {
    int err = readable(pb, gen, false);
    long item = 0;
    if (!err && (index < 1 || index > items(pb, index, &item))) err = errNoItem;
    if (!err) err = setData(pb, item, flavor, data, flags);
    UNLOCK();
    return err;
}
EXPORT int32_t CFPasteboardSetPasteLocation(CFPasteboardRef pb, long gen, long index, CFURLRef location, long flags) {
    if (location) {
        CFStringRef scheme = CFURLCopyScheme(location);
        Boolean file = scheme && CFEqual(scheme, CFSTR("file"));
        if (scheme) CFRelease(scheme);
        if (!file) return errNotAFile;
    }
    CFDataRef data = location ? CFURLCreateData(NULL, location, kCFStringEncodingUTF8, true) : NULL;
    int err = receiverEntry(pb, gen, index, CFSTR("com.apple.pastelocation"), data, flags);
    if (data) CFRelease(data);
    return err;
}
EXPORT int32_t CFPasteboardSetPasteFileType(CFPasteboardRef pb, long gen, long index, CFStringRef type) {
    CFDataRef data = CFPasteboardCreateDataForString(NULL, type);
    int err = receiverEntry(pb, gen, index, CFSTR("com.apple.pastetype"), data, 0);
    if (data) CFRelease(data);
    return err;
}
EXPORT CFURLRef CFPasteboardCreateUniquePromiseFileURL(CFPasteboardRef pb, long gen, long item, CFURLRef url) {
    CFURLRef result = NULL;
    LOCK();
    if (!counts(pb) && (gen == -1 || gen == pb->gen)) {
        xpc_object_t m = message(pb, P "unique-promise-file");
        xpc_dictionary_set_uint64(m, P "generation", pb->gen);
        xpc_dictionary_set_uint64(m, "itemIdentifier", item);
        setCF(m, P "url", url);
        xpc_object_t reply = ask(m);
        xpc_object_t x = reply ? xpc_dictionary_get_value(reply, P "url") : NULL;
        CFTypeRef o = x ? _CFXPCCreateCFObjectFromXPCObject(x) : NULL;
        if (o && CFGetTypeID(o) == CFURLGetTypeID()) result = (CFURLRef)o;
        else if (o) CFRelease(o);
        if (reply) xpc_release(reply);
    }
    UNLOCK();
    return result;
}

// ---------------------------------------------------------------- detection, verification, telemetry

static int32_t detect(CFPasteboardRef pb, long gen, const char *command, CFTypeRef patterns, void (^completion)(CFDictionaryRef, int32_t)) {
    LOCK();
    xpc_object_t m = message(pb, command);
    xpc_dictionary_set_uint64(m, P "generation", gen == -1 ? pb->gen : gen);
    setCF(m, P "patterns", patterns);
    xpc_object_t reply = ask(m);
    int err = errNoDaemon;
    if (reply) {
        err = (int)xpc_dictionary_get_int64(reply, P "error");
        if (!err) err = errUnavailable;	// no detection engine
        xpc_release(reply);
    }
    UNLOCK();
    if (completion) {
        void (^copy)(CFDictionaryRef, int32_t) = Block_copy(completion);
        dispatch_async(dispatch_get_global_queue(0, 0), ^{ copy(NULL, err); Block_release(copy); });
    }
    return err;
}
EXPORT void CFPasteboardDetectPatternsForPatterns(CFPasteboardRef pb, long gen, long item, CFTypeRef patterns, void (^completion)(CFDictionaryRef, int32_t)) {
    (void)item;
    detect(pb, gen, P "detect-patterns", patterns, completion);
}
EXPORT void CFPasteboardDetectValuesForPatterns(CFPasteboardRef pb, long gen, long item, CFTypeRef patterns, void (^completion)(CFDictionaryRef, int32_t)) {
    (void)item;
    detect(pb, gen, P "detect-values", patterns, completion);
}
EXPORT void CFPasteboardDetectMetadataForTypes(CFPasteboardRef pb, long gen, long item, CFTypeRef types, void (^completion)(CFDictionaryRef, int32_t)) {
    (void)item;
    detect(pb, gen, P "detect-metadata", types, completion);
}

static void replace(CFDataRef *slot, CFDataRef value) {
    LOCK();
    if (value) CFRetain(value);
    if (*slot) CFRelease(*slot);
    *slot = value;
    UNLOCK();
}
// These four take NULL (what CFPasteboardCreate answers without a server) on macOS 26.7.2: -1, no crash.  The other calls crash there too.
EXPORT int32_t CFPasteboardSetPasteVerificationToken(CFPasteboardRef pb, CFDataRef token) {
    if (!pb) return -1;
    replace(&pb->token, token);
    return 0;
}
EXPORT int32_t CFPasteboardSetTelemetry(CFPasteboardRef pb, CFDataRef telemetry) {
    if (!pb) return -1;
    replace(&pb->telemetry, telemetry);
    return 0;
}
EXPORT CFDataRef pearLastToken(CFPasteboardRef pb) __asm__("__CFPasteboardGetLastPasteVerificationToken");
EXPORT CFDataRef pearLastToken(CFPasteboardRef pb) { return pb->token; }
EXPORT CFDataRef pearLastTelemetry(CFPasteboardRef pb) __asm__("__CFPasteboardGetLastPasteTelemetry");
EXPORT CFDataRef pearLastTelemetry(CFPasteboardRef pb) { return pb->telemetry; }
EXPORT void CFPasteboardAddUserPasteAuthToken(CFPasteboardRef pb, void *unused, CFDataRef token) { (void)unused; CFPasteboardSetTelemetry(pb, token); }
EXPORT Boolean CFPasteboardIsPrivacyDeveloperPreviewEnabled(void) { return false; }
// no approval dialogs: the daemon never asks, so the callbacks are never needed
EXPORT int32_t CFPasteboardSetPasteboardValidationCallbacks(CFPasteboardRef pb, void *a, void *b, void *c, void *d) { (void)a, (void)b, (void)c, (void)d; return pb ? 0 : -1; }

// ---------------------------------------------------------------- strings

EXPORT CFStringRef CFPasteboardCreateStringFromData(CFAllocatorRef allocator, CFDataRef data) {
    if (!data) return NULL;
    if (!CFDataGetLength(data)) return CFRetain(CFSTR(""));
    return CFStringCreateFromExternalRepresentation(allocator, data, kCFStringEncodingUTF8);
}
EXPORT CFDataRef CFPasteboardCreateDataForString(CFAllocatorRef allocator, CFStringRef string) {
    if (!string) return NULL;
    if (!CFStringGetLength(string)) return CFDataCreate(allocator, NULL, 0);
    return CFStringCreateExternalRepresentation(allocator, string, kCFStringEncodingUTF8, 0);
}
