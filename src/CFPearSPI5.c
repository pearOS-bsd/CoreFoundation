// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 pearOS contributors
//
// Private names of CoreFoundation that Apple's libraries, daemons and programs import (other than Foundation and AppKit), as CoreFoundation
// of macOS 26.7.2 does them (disassembled), compared with it by tests/parity/spi5.c.
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <mach/mach.h>
#include <malloc/malloc.h>
#include <objc/runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/xattr.h>
#include <time.h>
#include <unistd.h>
#include <Block.h>
#include "CFUniChar.h"

#define EXPORT __attribute__((visibility("default")))

extern void *objc_msgSend(void);


// ---------------------------------------------------------------- allocator of a malloc zone

static void *zoneAllocate(CFIndex size, CFOptionFlags hint, void *info) { return malloc_zone_malloc((malloc_zone_t *)info, (size_t)size); }
static void *zoneReallocate(void *p, CFIndex size, CFOptionFlags hint, void *info) { return malloc_zone_realloc((malloc_zone_t *)info, p, (size_t)size); }
static void zoneDeallocate(void *p, void *info) { malloc_zone_free((malloc_zone_t *)info, p); }

EXPORT CFAllocatorRef CFAllocatorCreateWithZone(CFAllocatorRef allocator, malloc_zone_t *zone) {
    CFAllocatorContext context = {0, zone, NULL, NULL, NULL, zoneAllocate, zoneReallocate, zoneDeallocate, NULL};
    return CFAllocatorCreate(allocator, &context);
}

// ---------------------------------------------------------------- mutability bits (the lowest information bit of the object)

static Boolean mutableBit(const void *object) {
    uintptr_t p = (uintptr_t)object;
    if ((p & 1) || (p >> 63)) return false;	// a tagged pointer
    return ((const uint64_t *)object)[1] & 1;
}
EXPORT Boolean __CFStringIsMutable(CFStringRef string) { return mutableBit(string); }
EXPORT Boolean __CFDataMtbl(CFDataRef data) { return mutableBit(data); }

// ---------------------------------------------------------------- system version

EXPORT CFDictionaryRef _CFCopySupplementalVersionDictionary(void) {
    static CFDictionaryRef result;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        const char *paths[] = {"/System/Cryptexes/OS/System/Library/CoreServices/SystemVersion.plist", "/System/Library/CoreServices/SystemVersion.plist"};
        for (int i = 0; i < 2 && !result; i++) {
            CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)paths[i], (CFIndex)strlen(paths[i]), false);
            CFReadStreamRef stream = CFReadStreamCreateWithFile(NULL, url);
            if (stream && CFReadStreamOpen(stream)) {
                CFPropertyListRef p = CFPropertyListCreateWithStream(NULL, stream, 0, kCFPropertyListImmutable, NULL, NULL);
                if (p && CFGetTypeID(p) == CFDictionaryGetTypeID()) result = (CFDictionaryRef)p;
                else if (p) CFRelease(p);
                CFReadStreamClose(stream);
            }
            if (stream) CFRelease(stream);
            CFRelease(url);
        }
    });
    return result ? CFRetain(result) : NULL;
}

// ---------------------------------------------------------------- CF objects as XPC messages: a binary property list under one fixed key

typedef void *xpc_t;
extern xpc_t xpc_data_create(const void *, size_t);
extern xpc_t xpc_dictionary_create(const char *const *, const xpc_t *, size_t);
extern const void *xpc_dictionary_get_data(xpc_t, const char *, size_t *);
extern void xpc_release(xpc_t);
#define PLIST_KEY "ECF19A18-7AA6-4141-B4DC-A2E5123B2B5C"

EXPORT xpc_t _CFXPCCreateXPCMessageWithCFObject(CFPropertyListRef object) {
    CFDataRef data = object ? CFPropertyListCreateData(NULL, object, kCFPropertyListBinaryFormat_v1_0, 0, NULL) : NULL;
    if (!data) return NULL;
    xpc_t value = xpc_data_create(CFDataGetBytePtr(data), (size_t)CFDataGetLength(data));
    CFRelease(data);
    const char *key = PLIST_KEY;
    xpc_t message = xpc_dictionary_create(&key, &value, 1);
    xpc_release(value);
    return message;
}

EXPORT CFPropertyListRef _CFXPCCreateCFObjectFromXPCMessage(xpc_t message) {
    size_t length = 0;
    const void *bytes = xpc_dictionary_get_data(message, PLIST_KEY, &length);
    if (!bytes) return NULL;
    CFDataRef data = CFDataCreate(NULL, (const UInt8 *)bytes, (CFIndex)length);
    CFPropertyListRef object = CFPropertyListCreateWithData(NULL, data, kCFPropertyListImmutable, NULL, NULL);
    CFRelease(data);
    return object;
}

// ---------------------------------------------------------------- Mach and message ports: no App Nap while a message waits

static int denap(mach_port_t port) {
    if (!port) return -1;
    return mach_port_set_attributes(mach_task_self(), port, 6 /* MACH_PORT_DENAP_RECEIVER */, NULL, 0);
}
EXPORT int _CFMachPortSetOptions(CFMachPortRef port, CFOptionFlags options) {
    return (options & 0x40) ? denap(CFMachPortGetPort(port)) : -1;
}
// The importance boost a message port's Mach port carries: nothing on this kernel boosts one, so there is none to hand out.
EXPORT CFTypeRef _CFMachPortCreateBoost(CFAllocatorRef allocator, CFMachPortRef port) { return NULL; }
EXPORT CFTypeRef _CFMachPortCopyCurrentBoost(void) { return NULL; }

// ---------------------------------------------------------------- objects of AppKit, made only when AppKit is loaded

EXPORT CFTypeRef _NSURLCreateNSColorWithRGBAValues(float red, float green, float blue, float alpha) {
    Class color = objc_getClass("NSColor");
    if (!color) return NULL;
    void *o = ((void *(*)(Class, SEL, double, double, double, double))objc_msgSend)(color, sel_registerName("colorWithCalibratedRed:green:blue:alpha:"), red, green, blue, alpha);
    return o ? CFRetain(o) : NULL;
}

EXPORT CFTypeRef _NSURLCreateNSImageWithIconRef(void *icon) {
    Class image = objc_getClass("NSImage");
    if (!image) return NULL;
    void *o = ((void *(*)(Class, SEL))objc_msgSend)(image, sel_registerName("alloc"));
    o = ((void *(*)(void *, SEL, void *))objc_msgSend)(o, sel_registerName("initWithIconRef:"), icon);
    if (o) CFRetain(o);
    ((void (*)(void *, SEL))objc_msgSend)(o, sel_registerName("release"));
    return o;
}

// ---------------------------------------------------------------- file coordination is Foundation's NSFileCoordinator

EXPORT void _CFFileCoordinateReadingItemAtURL2(CFURLRef url, CFOptionFlags options, CFStringRef purpose,
                                              void (^accessor)(CFURLRef, CFErrorRef, void (^)(void))) {
    Class coordinator = objc_lookUpClass("NSFileCoordinator");
    if (!coordinator) {
        CFErrorRef error = CFErrorCreate(NULL, kCFErrorDomainCocoa, 0xd00, NULL);
        accessor(NULL, error, ^{});
        CFRelease(error);
        return;
    }
    void *o = ((void *(*)(Class, SEL))objc_msgSend)(coordinator, sel_registerName("alloc"));
    o = ((void *(*)(void *, SEL))objc_msgSend)(o, sel_registerName("init"));
    ((void (*)(void *, SEL, CFURLRef, CFOptionFlags, CFStringRef, void *))objc_msgSend)(
        o, sel_registerName("__coordinateReadingItemAtURL:options:purposeID:byAccessor:"), url, options, purpose,
        (void *)^(CFURLRef read, CFErrorRef error, void (^done)(void)) { accessor(read, error, done); });
    ((void (*)(void *, SEL))objc_msgSend)(o, sel_registerName("release"));
}

// ---------------------------------------------------------------- the self test log: ~/Library/Logs (or /Library/Logs)/<program>_<pid>.selftest.txt

EXPORT void CFLogTest(Boolean local, CFStringRef format, ...) {
    static FILE *file;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        char library[1024] = "/Library";
        if (!local) {
            CFArrayRef a = CFCopySearchPathForDirectoriesInDomains(5 /* library */, 1 /* user */, true);
            if (!a || !CFArrayGetCount(a) || !CFURLGetFileSystemRepresentation((CFURLRef)CFArrayGetValueAtIndex(a, 0), true, (UInt8 *)library, sizeof library)) {
                if (a) CFRelease(a);
                return;
            }
            CFRelease(a);
        }
        char name[1100];
        snprintf(name, sizeof name, "%s/Logs", library);
        mkdir(name, 0777);
        snprintf(name, sizeof name, "%s/Logs/%s_%d.selftest.txt", library, *_CFGetProgname(), getpid());
        file = fopen(name, "w");
        if (!file) CFLog(kCFLogLevelError, CFSTR("Couldn't write to self test log file %s"), name);
    });
    if (!file) return;
    va_list arguments;
    va_start(arguments, format);
    CFStringRef s = CFStringCreateWithFormatAndArguments(NULL, NULL, format, arguments);
    va_end(arguments);
    struct timeval now;
    struct tm utc;
    gettimeofday(&now, NULL);
    gmtime_r(&now.tv_sec, &utc);
    char date[32], text[4096];
    strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S ", &utc);
    if (!s || !CFStringGetCString(s, text, sizeof text, kCFStringEncodingUTF8)) text[0] = 0;
    fprintf(file, "%s%s\n", date, text);
    fflush(file);
    if (s) CFRelease(s);
}

// ---------------------------------------------------------------- bidirectional text (the calls UIFoundation makes)

// the bidirectional class of every UTF-16 unit; both units of a surrogate pair carry the character's class
EXPORT void CFUniCharGetBidiCategory(const UniChar *characters, CFIndex length, uint8_t *categories) {
    for (CFIndex i = 0; i < length;) {
        UTF32Char c = characters[i];
        CFIndex units = 1;
        if (CFUniCharIsSurrogateHighCharacter(characters[i]) && i + 1 < length && CFUniCharIsSurrogateLowCharacter(characters[i + 1])) {
            c = CFUniCharGetLongCharacterForSurrogatePair(characters[i], characters[i + 1]);
            units = 2;
        }
        const uint8_t *bitmap = (const uint8_t *)CFUniCharGetUnicodePropertyDataForPlane(kCFUniCharBidiProperty, (c >> 16) & 0x1f);
        uint8_t category = 1;	// left to right
        if (bitmap) {
            category = bitmap[(c >> 8) & 0xff];
            if (category >= 0x13) category = bitmap[256 + (category - 0x13) * 256 + (c & 0xff)];
        }
        for (CFIndex u = 0; u < units; u++) categories[i + u] = category;
        i += units;
    }
}

// the units of the first paragraph; its separator becomes class 0xa and the segment separators on the way become neutrals
EXPORT CFIndex CFUniCharGetFirstBidiParagraphLength(uint8_t *categories, CFIndex length) {
    for (CFIndex i = 0; i < length; i++) {
        uint8_t c = categories[i];
        if (c == 0xd) {
            categories[i] = 0xa;
            return i + 1;
        }
        if ((uint8_t)(c - 0xb) <= 2) categories[i] = 0;
    }
    return length > 0 ? length : 0;
}

// ---------------------------------------------------------------- App Nap: there is none, the block is kept and never called

EXPORT void __CFRunLoopEnableAuxiliaryAppNapNotifications(void (^block)(void)) {
    static void (^kept)(void);
    if (kept) Block_release(kept);
    kept = block ? Block_copy(block) : NULL;
}

// ---------------------------------------------------------------- strings of a validated format

extern CFStringRef _CFStringCreateStringWithValidatedFormatAuxWithDesc(CFAllocatorRef, void *, void *, CFDictionaryRef, CFDictionaryRef, CFStringRef, CFStringRef, va_list, CFErrorRef *);
EXPORT CFStringRef CFStringCreateStringWithValidatedFormatAndArguments(CFAllocatorRef allocator, CFDictionaryRef options, CFStringRef expected, CFStringRef format, va_list arguments, CFErrorRef *error) {
    return _CFStringCreateStringWithValidatedFormatAuxWithDesc(allocator, NULL, NULL, options, NULL, expected, format, arguments, error);
}
