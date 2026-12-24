// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// CFVolumeObserver (private), as CoreFoundation of macOS 26.7.2 does it (decompiled): volumes that appear, are about to be unmounted, are gone or
// renamed, from a DiskArbitration session.  DiskArbitration is loaded when the first observer is made.
#include <CoreFoundation/CoreFoundation.h>
#include "CFRuntime.h"
#include <dispatch/dispatch.h>
#include <Block.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define EXPORT __attribute__((visibility("default")))

typedef const struct __DADisk *DADisk;
typedef struct __DASession *DASession;
typedef struct __DADissenter *DADissenter;

static struct {
    DASession (*sessionCreate)(CFAllocatorRef);
    void (*setQueue)(DASession, dispatch_queue_t);
    CFDictionaryRef (*copyDescription)(DADisk);
    void (*appeared)(DASession, CFDictionaryRef, void (*)(DADisk, void *), void *);
    void (*changed)(DASession, CFDictionaryRef, CFArrayRef, void (*)(DADisk, CFArrayRef, void *), void *);
    void (*disappeared)(DASession, CFDictionaryRef, void (*)(DADisk, void *), void *);
    void (*approval)(DASession, CFDictionaryRef, DADissenter (*)(DADisk, void *), void *);
    void (*idle)(DASession, void (*)(void *), void *);
    CFStringRef *volumePath, *volumeName;
} da;

static Boolean loadDiskArbitration(void) {
    static dispatch_once_t once;
    static Boolean loaded;
    dispatch_once(&once, ^{
        void *h = dlopen("/System/Library/Frameworks/DiskArbitration.framework/Versions/A/DiskArbitration", RTLD_LAZY);
        if (!h) return;
        da.sessionCreate = dlsym(h, "DASessionCreate");
        da.setQueue = dlsym(h, "DASessionSetDispatchQueue");
        da.copyDescription = dlsym(h, "DADiskCopyDescription");
        da.appeared = dlsym(h, "DARegisterDiskAppearedCallback");
        da.changed = dlsym(h, "DARegisterDiskDescriptionChangedCallback");
        da.disappeared = dlsym(h, "DARegisterDiskDisappearedCallback");
        da.approval = dlsym(h, "DARegisterDiskUnmountApprovalCallback");
        da.idle = dlsym(h, "DARegisterIdleCallback");
        da.volumePath = dlsym(h, "kDADiskDescriptionVolumePathKey");
        da.volumeName = dlsym(h, "kDADiskDescriptionVolumeNameKey");
        loaded = da.sessionCreate && da.setQueue && da.copyDescription && da.appeared && da.changed && da.disappeared && da.approval &&
                 da.idle && da.volumePath && da.volumeName;
    });
    return loaded;
}

// events, and the bits of the mask that asks for them
enum { kMounted = 1, kWillUnmount = 2, kUnmounted = 4, kGone = 8, kRenamed = 0x10, kInitialDone = 0x20 };
enum { kReportPresent = 1, kIncludeAutomounted = 2 };	// flags of the creation

typedef void (^Handler)(DADisk disk, unsigned long event, CFURLRef volume, CFStringRef name);

struct observer {
    Boolean valid, started;
    dispatch_queue_t queue;
    dispatch_source_t timer;
    unsigned long mask, flags;
    Handler handler;
    DASession session;
    CFMutableDictionaryRef disks;	// disk -> {volume path, volume name, dissenter}
    CFMutableArrayRef unmounting;	// disks the approval was asked for
    CFMutableSetRef automounted;	// their first appearance is not told
};

struct __CFVolumeObserver { CFRuntimeBase base; struct observer *o; };

#define DISSENTER CFSTR("_kCFVolumeObserverDissenterKey")

// the writable volume of a split system volume is not reported
static Boolean isDataVolume(CFURLRef url) {
    static void (*property)(int, char *);
    static dispatch_once_t once;
    dispatch_once(&once, ^{ property = dlsym(RTLD_DEFAULT, "fakelink_get_property"); });
    if (!property) return false;
    char system[1024] = "", data[1024] = "";
    property(0, system);
    property(1, data);
    if (strcmp(system, data) == 0) return false;
    CFURLRef volume = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)data, strlen(data), true);
    Boolean same = volume && CFEqual(url, volume);
    if (volume) CFRelease(volume);
    return same;
}

static Boolean isAutomounted(CFURLRef url) {
    CFBooleanRef value = NULL;
    Boolean automounted = CFURLCopyResourcePropertyForKey(url, kCFURLVolumeIsAutomountedKey, &value, NULL) && value && CFBooleanGetValue(value);
    if (value) CFRelease(value);
    return automounted;
}

// a record {path, name} of a mounted disk; the name is the file system's when DiskArbitration has none
static CFMutableDictionaryRef record(CFDictionaryRef description, CFURLRef url, CFStringRef *name) {
    CFMutableDictionaryRef r = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(r, *da.volumePath, url);
    CFStringRef n = CFDictionaryGetValue(description, *da.volumeName);
    if (n) CFRetain(n);
    else CFURLCopyResourcePropertyForKey(url, kCFURLVolumeNameKey, &n, NULL);
    if (n) {
        CFDictionarySetValue(r, *da.volumeName, n);
        CFRelease(n);
    }
    *name = n;
    return r;
}

static void forgetDisk(struct observer *o, DADisk disk, CFURLRef url) {
    if (url) CFSetRemoveValue(o->automounted, url);
    CFDictionaryRemoveValue(o->disks, disk);
    CFIndex at = CFArrayGetFirstIndexOfValue(o->unmounting, CFRangeMake(0, CFArrayGetCount(o->unmounting)), disk);
    if (at != kCFNotFound) CFArrayRemoveValueAtIndex(o->unmounting, at);
}

static Boolean quiet(struct observer *o, CFURLRef url) { return !(o->flags & kIncludeAutomounted) && CFSetContainsValue(o->automounted, url); }

static void appeared(DADisk disk, void *context) {
    struct observer *o = context;
    if (!o || !o->valid) return;
    CFDictionaryRef description = da.copyDescription(disk);
    if (!description) return;
    CFURLRef url = CFDictionaryGetValue(description, *da.volumePath);
    if (url && !isDataVolume(url)) {
        CFStringRef name = NULL;
        CFMutableDictionaryRef r = record(description, url, &name);
        CFDictionarySetValue(o->disks, disk, r);
        // without the flag an automounted volume is told once, and nothing about its going
        Boolean tell = true;
        if (!(o->flags & kIncludeAutomounted) && isAutomounted(url)) {
            tell = !CFSetContainsValue(o->automounted, url);
            CFSetAddValue(o->automounted, url);
        }
        if (tell && o->started && (o->mask & kMounted)) o->handler(disk, kMounted, url, name);
        CFRelease(r);
    }
    CFRelease(description);
}

static void disappeared(DADisk disk, void *context) {
    struct observer *o = context;
    if (!o || !o->valid) return;
    CFDictionaryRef r = CFDictionaryGetValue(o->disks, disk);
    if (!r) return;
    CFRetain(r);
    CFURLRef url = CFDictionaryGetValue(r, *da.volumePath);
    CFStringRef name = CFDictionaryGetValue(r, *da.volumeName);
    if (!quiet(o, url) && (o->mask & kGone)) o->handler(disk, kGone, url, name);
    forgetDisk(o, disk, url);
    CFRelease(r);
}

static void changed(DADisk disk, CFArrayRef keys, void *context) {
    struct observer *o = context;
    if (!o || !o->valid) return;
    CFRange all = CFRangeMake(0, CFArrayGetCount(keys));
    Boolean pathChanged = CFArrayContainsValue(keys, all, *da.volumePath), nameChanged = CFArrayContainsValue(keys, all, *da.volumeName);
    if (!pathChanged && !nameChanged) return;
    CFDictionaryRef description = da.copyDescription(disk);
    if (!description) return;
    CFURLRef url = CFDictionaryGetValue(description, *da.volumePath);
    if (!url || isDataVolume(url)) {	// unmounted
        CFDictionaryRef r = CFDictionaryGetValue(o->disks, disk);
        if (r) {
            CFRetain(r);
            CFURLRef old = CFDictionaryGetValue(r, *da.volumePath);
            if (!quiet(o, old) && (o->mask & kGone)) o->handler(disk, kGone, old, CFDictionaryGetValue(r, *da.volumeName));
            forgetDisk(o, disk, old);
            CFRelease(r);
        }
    } else {
        Boolean known = CFDictionaryContainsKey(o->disks, disk);
        CFStringRef name = NULL;
        CFMutableDictionaryRef r = record(description, url, &name);
        CFDictionarySetValue(o->disks, disk, r);
        if (nameChanged) {
            if (o->mask & kRenamed) o->handler(disk, kRenamed, url, name);
        } else {
            Boolean tell = true;
            if (!known && !(o->flags & kIncludeAutomounted) && isAutomounted(url)) {
                tell = !CFSetContainsValue(o->automounted, url);
                CFSetAddValue(o->automounted, url);
            }
            if (tell && o->started && (o->mask & kMounted)) o->handler(disk, kMounted, url, name);
        }
        CFRelease(r);
    }
    CFRelease(description);
}

static DADissenter approval(DADisk disk, void *context) {
    struct observer *o = context;
    if (!o || !o->valid) return NULL;
    CFDictionaryRef r = CFDictionaryGetValue(o->disks, disk);
    if (!r) return NULL;
    CFArrayAppendValue(o->unmounting, disk);
    CFURLRef url = CFDictionaryGetValue(r, *da.volumePath);
    if (!quiet(o, url) && (o->mask & kWillUnmount)) o->handler(disk, kWillUnmount, url, CFDictionaryGetValue(r, *da.volumeName));
    DADissenter dissenter = (DADissenter)CFDictionaryGetValue(r, DISSENTER);
    if (dissenter) CFRetain((CFTypeRef)dissenter);
    return dissenter;
}

// the list of what is mounted is complete
static void started(struct observer *o) {
    if (o->mask & kInitialDone) {
        o->handler(NULL, kInitialDone, NULL, NULL);
        o->mask &= ~(unsigned long)kInitialDone;
    }
    o->started = true;
}

static void idle(void *context) {
    struct observer *o = context;
    if (!o || !o->valid) return;
    started(o);
    for (CFIndex i = CFArrayGetCount(o->unmounting); i-- > 0;) {	// asked for, and nothing left to say: unmounted
        DADisk disk = CFArrayGetValueAtIndex(o->unmounting, i);
        CFDictionaryRef r = CFDictionaryGetValue(o->disks, disk);
        if (r && (o->mask & kUnmounted)) o->handler(disk, kUnmounted, CFDictionaryGetValue(r, *da.volumePath), CFDictionaryGetValue(r, *da.volumeName));
    }
    CFArrayRemoveAllValues(o->unmounting);
}

static void destroy(struct observer *o) {
    o->valid = false;
    if (o->timer) dispatch_source_cancel(o->timer);
    da.setQueue(o->session, NULL);
    dispatch_barrier_sync(o->queue, ^{
        if (o->timer) dispatch_release(o->timer);
        CFRelease(o->session);
        CFRelease(o->disks);
        CFRelease(o->unmounting);
        CFRelease(o->automounted);
        Block_release(o->handler);
    });
    dispatch_release(o->queue);
    free(o);
}

static struct observer *take(struct __CFVolumeObserver *v) {
    struct observer *o = v->o;
    return o && __sync_bool_compare_and_swap(&v->o, o, NULL) ? o : NULL;
}

static void finalize(CFTypeRef cf) {
    struct observer *o = take((struct __CFVolumeObserver *)cf);
    if (o) dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{ destroy(o); });
}

static CFTypeID typeID;
static const CFRuntimeClass observerClass = {0, "CFVolumeObserver", NULL, NULL, finalize, NULL, NULL, NULL, NULL};

EXPORT CFTypeID _CFVolumeObserverGetTypeID(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{ typeID = _CFRuntimeRegisterClass(&observerClass); });
    return typeID;
}

EXPORT CFTypeRef _CFVolumeObserverCreate(CFAllocatorRef allocator, unsigned long mask, unsigned long flags, Handler handler) {
    if (!handler || !loadDiskArbitration()) return NULL;
    struct __CFVolumeObserver *v = (struct __CFVolumeObserver *)_CFRuntimeCreateInstance(allocator, _CFVolumeObserverGetTypeID(), sizeof(*v) - sizeof(CFRuntimeBase), NULL);
    if (!v) return NULL;
    struct observer *o = calloc(1, sizeof *o);
    o->session = da.sessionCreate(allocator);
    if (!o->session) {
        free(o);
        CFRelease(v);
        return NULL;
    }
    char label[64];
    snprintf(label, sizeof label, "com.apple.CFVolumeObserver.%p", v);
    o->queue = dispatch_queue_create(label, dispatch_queue_attr_make_with_qos_class(NULL, QOS_CLASS_UTILITY, 0));
    o->mask = mask;
    o->flags = flags;
    o->handler = (Handler)Block_copy(handler);
    o->disks = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    o->unmounting = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    o->automounted = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
    o->started = flags & kReportPresent;
    o->valid = true;
    v->o = o;
    da.appeared(o->session, NULL, appeared, o);
    da.changed(o->session, NULL, NULL, changed, o);
    da.disappeared(o->session, NULL, disappeared, o);
    da.approval(o->session, NULL, approval, o);
    da.idle(o->session, idle, o);
    da.setQueue(o->session, o->queue);
    if (mask & kInitialDone) {	// in case DiskArbitration has nothing to say
        o->timer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, o->queue);
        dispatch_source_set_timer(o->timer, dispatch_time(DISPATCH_TIME_NOW, 100000000), DISPATCH_TIME_FOREVER, 10000000);
        dispatch_source_set_event_handler(o->timer, ^{ if (o->valid) started(o); });
        dispatch_resume(o->timer);
    }
    return v;
}

EXPORT void _CFVolumeObserverInvalidate(CFTypeRef observer) {
    struct observer *o = observer ? take((struct __CFVolumeObserver *)observer) : NULL;	// Create answers NULL without DiskArbitration
    if (o) destroy(o);
}

EXPORT void _CFVolumeObserverInvalidateWithCompletionHandler(CFTypeRef observer, void (^done)(void)) {
    struct __CFVolumeObserver *v = (struct __CFVolumeObserver *)observer;
    if (!v || !v->o) return;
    struct observer *o = take(v);
    if (!o) {
        if (done) done();
        return;
    }
    void (^copy)(void) = done ? Block_copy(done) : NULL;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
        destroy(o);
        if (copy) { copy(); Block_release(copy); }
    });
}

EXPORT void _CFVolumeObserverSetUnmountDissenterForDisk(CFTypeRef observer, DADisk disk, DADissenter dissenter) {
    struct observer *o = ((struct __CFVolumeObserver *)observer)->o;
    if (!o || !o->valid) return;
    CFMutableDictionaryRef r = (CFMutableDictionaryRef)CFDictionaryGetValue(o->disks, disk);
    if (!r) return;
    if (dissenter) CFDictionarySetValue(r, DISSENTER, dissenter);
    else CFDictionaryRemoveValue(r, DISSENTER);
}

EXPORT DADissenter _CFVolumeObserverGetUnmountDissenterForDisk(CFTypeRef observer, DADisk disk) {
    struct observer *o = ((struct __CFVolumeObserver *)observer)->o;
    if (!o || !o->valid) return NULL;
    CFDictionaryRef r = CFDictionaryGetValue(o->disks, disk);
    return r ? (DADissenter)CFDictionaryGetValue(r, DISSENTER) : NULL;
}
