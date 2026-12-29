// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 pearOS contributors
//
// Private bundle calls Apple's libraries and programs import, as CoreFoundation of macOS 26.7.2 does them (disassembled); the Resource
// Manager is CarbonCore's, looked up when it is first needed, as Apple's does.  Compared with Apple's by tests/parity/spi7.c.
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <mach/machine.h>
#include <stdlib.h>
#include <string.h>
#include <sys/xattr.h>
#include <libkern/OSByteOrder.h>

#define EXPORT __attribute__((visibility("default")))

extern CFBundleRef _CFBundleCreateUnique(CFAllocatorRef, CFURLRef);

EXPORT CFBundleRef _CFBundleCreateUniqueWithOptions(CFAllocatorRef allocator, CFURLRef url, CFOptionFlags options) {
    return _CFBundleCreateUnique(allocator, url);
}
EXPORT CFArrayRef _CFBundleCopyBundleLocalizationsAddingDevelopmentLocalization(CFBundleRef bundle) {
    return CFBundleCopyBundleLocalizations(bundle);
}

// ---------------------------------------------------------------- architectures: an x86_64 machine runs x86_64

#if defined(__arm64__)
#define HOST_CPU CPU_TYPE_ARM64
#else
#define HOST_CPU CPU_TYPE_X86_64
#endif

EXPORT Boolean CFBundleIsArchitectureLoadable(cpu_type_t architecture) { return architecture == HOST_CPU; }

EXPORT cpu_type_t _CFBundleGetPreferredExecutableArchitectureForURL(CFURLRef url) {
    CFArrayRef all = CFBundleCopyExecutableArchitecturesForURL(url);
    cpu_type_t result = 0;
    for (CFIndex i = 0; all && i < CFArrayGetCount(all); i++) {
        int type = 0;
        CFNumberGetValue((CFNumberRef)CFArrayGetValueAtIndex(all, i), kCFNumberIntType, &type);
        if (type == HOST_CPU) result = type;
    }
    if (all) CFRelease(all);
    return result;
}

// ---------------------------------------------------------------- the 'plst' resource of a file (old bundles and applications)

// the data of resource (type, id) in a resource fork; NULL when the fork or the resource is not there
static const uint8_t *resource(const uint8_t *fork, size_t size, uint32_t type, int16_t identifier, size_t *length) {
#define U16(at) OSReadBigInt16(fork, at)
#define U32(at) OSReadBigInt32(fork, at)
    if (size < 16) return NULL;
    size_t data = U32(0), map = U32(4), mapLength = U32(12);
    if (map > size || mapLength > size - map || mapLength < 30) return NULL;
    size_t types = map + U16(map + 24);
    if (types + 2 > size) return NULL;
    unsigned count = (uint16_t)(U16(types) + 1);
    for (unsigned i = 0; i < count && types + 2 + 8 * (i + 1) <= size; i++) {
        size_t entry = types + 2 + 8 * i;
        if (U32(entry) != type) continue;
        unsigned n = U16(entry + 4) + 1;
        size_t list = types + U16(entry + 6);
        for (unsigned k = 0; k < n && list + 12 * (k + 1) <= size; k++) {
            if ((int16_t)U16(list + 12 * k) != identifier) continue;
            size_t at = data + (U32(list + 12 * k + 4) & 0xffffff);
            if (at + 4 > size || U32(at) > size - at - 4) return NULL;
            *length = U32(at);
            return fork + at + 4;
        }
    }
    return NULL;
#undef U16
#undef U32
}

EXPORT CFDictionaryRef _CFBundleCopyInfoDictionaryInResourceFork(CFURLRef url) {
    char path[1026];
    if (!url || !CFURLGetFileSystemRepresentation(url, true, (UInt8 *)path, sizeof path)) return NULL;
    ssize_t size = getxattr(path, XATTR_RESOURCEFORK_NAME, NULL, 0, 0, 0);
    if (size <= 0) return NULL;
    uint8_t *fork = (uint8_t *)malloc((size_t)size);
    CFDictionaryRef result = NULL;
    if (fork && getxattr(path, XATTR_RESOURCEFORK_NAME, fork, (size_t)size, 0, 0) == size) {
        size_t length = 0;
        const uint8_t *bytes = resource(fork, (size_t)size, 'plst', 0, &length);
        if (!bytes) bytes = resource(fork, (size_t)size, 'plst', 1, &length);
        if (bytes) {
            CFDataRef data = CFDataCreate(NULL, bytes, (CFIndex)length);
            CFPropertyListRef p = CFPropertyListCreateWithData(NULL, data, kCFPropertyListImmutable, NULL, NULL);
            CFRelease(data);
            if (p && CFGetTypeID(p) == CFDictionaryGetTypeID()) result = (CFDictionaryRef)p;
            else if (p) CFRelease(p);
        }
    }
    free(fork);
    return result;
}

// ---------------------------------------------------------------- the bundle's resource maps (Resource Manager)

typedef int ResFileRefNum;
static void *carbon(const char *name) {
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ handle = dlopen("/System/Library/Frameworks/CoreServices.framework/Versions/A/Frameworks/CarbonCore.framework/Versions/A/CarbonCore", RTLD_LAZY); });
    return handle ? dlsym(handle, name) : NULL;
}

// the data fork (resource files) or the resource fork (executables) opened as a resource map; -1 when it has none
static ResFileRefNum openResourceFile(CFURLRef url, Boolean resourceFork) {
    struct { uint8_t bytes[80]; } ref;
    int (*makeRef)(const uint8_t *, void *, uint8_t *) = carbon("FSPathMakeRef");
    short (*open)(const void *, unsigned long, const UniChar *, signed char, ResFileRefNum *) = carbon("FSOpenResourceFile");
    char path[1026];
    ResFileRefNum number = -1;
    UniChar name[] = {'R', 'E', 'S', 'O', 'U', 'R', 'C', 'E', '_', 'F', 'O', 'R', 'K'};
    if (!makeRef || !open || !CFURLGetFileSystemRepresentation(url, true, (UInt8 *)path, sizeof path) || makeRef((const uint8_t *)path, &ref, NULL)) return -1;
    if (open(&ref, resourceFork ? 13 : 0, resourceFork ? name : NULL, 1 /* read */, &number)) return -1;
    return number;
}

EXPORT SInt32 CFBundleOpenBundleResourceFiles(CFBundleRef bundle, ResFileRefNum *main, ResFileRefNum *localized) {
    ResFileRefNum first = -1, second = -1;
    CFURLRef url = CFBundleCopyExecutableURL(bundle);
    CFStringRef executable = url ? CFURLCopyLastPathComponent(url) : NULL;
    CFURLRef file = executable ? CFBundleCopyResourceURL(bundle, executable, CFSTR("rsrc"), NULL) : NULL;
    if (file) first = openResourceFile(file, false);
    if (first == -1 && url) first = openResourceFile(url, true);
    CFURLRef strings = CFBundleCopyResourceURL(bundle, CFSTR("Localized"), CFSTR("rsrc"), NULL);
    if (strings) second = openResourceFile(strings, false);
    if (main) *main = first;
    if (localized) *localized = second;
    if (strings) CFRelease(strings);
    if (file) CFRelease(file);
    if (executable) CFRelease(executable);
    if (url) CFRelease(url);
    return first == -1 && second == -1 ? -193 /* resFNotFound */ : 0;
}

EXPORT ResFileRefNum CFBundleOpenBundleResourceMap(CFBundleRef bundle) {
    ResFileRefNum main = -1, localized = -1;
    CFBundleOpenBundleResourceFiles(bundle, &main, &localized);
    if (main != -1 && localized != -1) {
        void (*insert)(ResFileRefNum, ResFileRefNum) = carbon("InsertResourceOverrideFile");
        if (insert) insert(localized, main);
        return main;
    }
    return main != -1 ? main : localized;
}

EXPORT void CFBundleCloseBundleResourceMap(CFBundleRef bundle, ResFileRefNum number) {
    void (*close)(ResFileRefNum) = carbon("CloseResFile");
    if (number != -1 && close) close(number);
}
