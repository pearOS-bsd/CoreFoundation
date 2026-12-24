// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Resource values and bookmarks of file URLs, and NSURL's methods for them.  As CoreFoundation of macOS 26.7.2 (decompiled): the work is
// CoreServicesInternal's (values are kept in the URL, __CFURLResourceInfoPtr), and Foundation has no code of its own for these - the methods
// are CoreFoundation's.  tests/parity/urlres.m compares.
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <objc/objc.h>

extern void *__CFURLResourceInfoPtr(CFURLRef);

#define EXPORT __attribute__((visibility("default")))

static void *internal(const char *name) {
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ handle = dlopen("/System/Library/PrivateFrameworks/CoreServicesInternal.framework/Versions/A/CoreServicesInternal", RTLD_LAZY); });
    return handle ? dlsym(handle, name) : NULL;
}
#define CALL(name, type) static type call; static dispatch_once_t once; dispatch_once(&once, ^{ call = (type)internal(name); })

static Boolean fileURL(CFURLRef url) {
    CFStringRef scheme = url ? CFURLCopyScheme(url) : NULL;
    if (!scheme) {
        CFURLRef base = url ? CFURLCopyAbsoluteURL(url) : NULL;
        scheme = base ? CFURLCopyScheme(base) : NULL;
        if (base) CFRelease(base);
    }
    Boolean file = scheme && CFStringCompare(scheme, CFSTR("file"), kCFCompareCaseInsensitive) == kCFCompareEqualTo;
    if (scheme) CFRelease(scheme);
    else CFLog(kCFLogLevelWarning, CFSTR("CFURLCopyResourcePropertyForKey failed because it was passed a URL which has no scheme"));
    return file;
}

// the error CoreServicesInternal made goes to the caller, or is released
static void hand(CFErrorRef made, CFErrorRef *error) {
    if (!made) return;
    if (error) *error = made;
    else CFRelease(made);
}

EXPORT Boolean CFURLCopyResourcePropertyForKey(CFURLRef url, CFStringRef key, void *value, CFErrorRef *error) {
    if (!fileURL(url)) {
        *(CFTypeRef *)(void *)value = NULL;
        return true;
    }
    typedef Boolean (*Copy)(CFURLRef, CFStringRef, void *, void *, CFErrorRef *);
    CALL("_FSURLCopyResourcePropertyForKey", Copy);
    CFErrorRef made = NULL;
    if (call && call(url, key, value, __CFURLResourceInfoPtr(url), &made)) return true;
    if (!made) {
        *(CFTypeRef *)(void *)value = NULL;
        return true;
    }
    hand(made, error);
    return false;
}

EXPORT CFDictionaryRef CFURLCopyResourcePropertiesForKeys(CFURLRef url, CFArrayRef keys, CFErrorRef *error) {
    if (fileURL(url)) {
        typedef CFDictionaryRef (*Copy)(CFURLRef, CFArrayRef, void *, CFErrorRef *);
        CALL("_FSURLCopyResourcePropertiesForKeys", Copy);
        CFErrorRef made = NULL;
        CFDictionaryRef values = call ? call(url, keys, __CFURLResourceInfoPtr(url), &made) : NULL;
        if (values) return values;
        if (made) {
            hand(made, error);
            return NULL;
        }
    }
    return CFDictionaryCreate(CFGetAllocator(url), NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
}

// the plain-value form (CoreFoundation of macOS 26.7.2: the URL's cache and a local error are added, CoreServicesInternal does it)
EXPORT Boolean pearURLValuesAndFlags(CFURLRef url, unsigned long long requested, unsigned long long *actual, void *values, unsigned long long mask, unsigned long long *flags, CFErrorRef *error) __asm__("__CFURLCopyResourcePropertyValuesAndFlags");
EXPORT Boolean pearURLValuesAndFlags(CFURLRef url, unsigned long long requested, unsigned long long *actual, void *values, unsigned long long mask, unsigned long long *flags, CFErrorRef *error) {
    if (!fileURL(url)) {
        if (actual) *actual = 0;
        if (flags) *flags = 0;
        return true;
    }
    typedef Boolean (*Copy)(CFURLRef, unsigned long long, unsigned long long *, void *, unsigned long long, unsigned long long *, void *, CFErrorRef *);
    CALL("_FSURLCopyResourcePropertyValuesAndFlags", Copy);
    CFErrorRef made = NULL;
    if (call && call(url, requested, actual, values, mask, flags, __CFURLResourceInfoPtr(url), &made)) return true;
    hand(made, error);
    return false;
}

typedef Boolean (*SetOne)(CFURLRef, CFStringRef, CFTypeRef, Boolean, void *, CFErrorRef *);

EXPORT Boolean CFURLSetResourcePropertyForKey(CFURLRef url, CFStringRef key, CFTypeRef value, CFErrorRef *error) {
    if (!fileURL(url)) return true;
    CALL("_FSURLSetResourcePropertyForKey", SetOne);
    CFErrorRef made = NULL;
    if (!call || call(url, key, value, true, __CFURLResourceInfoPtr(url), &made) || !made) return true;
    hand(made, error);
    return false;
}

EXPORT Boolean CFURLSetResourcePropertiesForKeys(CFURLRef url, CFDictionaryRef values, CFErrorRef *error) {
    if (!fileURL(url)) return true;
    typedef Boolean (*SetMany)(CFURLRef, CFDictionaryRef, void *, CFErrorRef *);
    CALL("_FSURLSetResourcePropertiesForKeys", SetMany);
    CFErrorRef made = NULL;
    if (!call || call(url, values, __CFURLResourceInfoPtr(url), &made) || !made) return true;
    hand(made, error);
    return false;
}

EXPORT void CFURLSetTemporaryResourcePropertyForKey(CFURLRef url, CFStringRef key, CFTypeRef value) {
    if (!fileURL(url)) return;
    CALL("_FSURLSetResourcePropertyForKey", SetOne);
    if (call) call(url, key, value, false, __CFURLResourceInfoPtr(url), NULL);
}

EXPORT void CFURLClearResourcePropertyCacheForKey(CFURLRef url, CFStringRef key) {
    typedef void (*Clear)(CFURLRef, CFStringRef, void *);
    CALL("_FSURLClearResourcePropertyCacheForKey", Clear);
    if (call) call(url, key, __CFURLResourceInfoPtr(url));
}

EXPORT void CFURLClearResourcePropertyCache(CFURLRef url) { CFURLClearResourcePropertyCacheForKey(url, NULL); }

EXPORT Boolean CFURLResourceIsReachable(CFURLRef url, CFErrorRef *error) {
    CFIndex code = 0x106;	// NSFileReadUnsupportedSchemeError
    if (fileURL(url)) {
        typedef Boolean (*Reachable)(CFURLRef, CFErrorRef *);
        CALL("_FSURLResourceIsReachable", Reachable);
        CFErrorRef made = NULL;
        if (call && call(url, &made)) return true;
        if (made) {
            hand(made, error);
            return false;
        }
        code = 4;	// NSFileNoSuchFileError
    }
    if (error) *error = CFErrorCreate(kCFAllocatorDefault, kCFErrorDomainCocoa, code, NULL);
    return false;
}

// bookmarks: CoreServicesInternal's functions of the same names, arguments as they are
typedef long W;
#define FORWARD(name) \
    EXPORT W pear##name(W a, W b, W c, W d, W e, W f, W g, W h) __asm__("_" #name); \
    EXPORT W pear##name(W a, W b, W c, W d, W e, W f, W g, W h) { \
        typedef W (*F)(W, W, W, W, W, W, W, W); \
        CALL("_" #name, F); \
        return call ? call(a, b, c, d, e, f, g, h) : 0; \
    }
FORWARD(CFURLCreateBookmarkData)
FORWARD(CFURLCreateByResolvingBookmarkData)
FORWARD(CFURLCreateResourcePropertiesForKeysFromBookmarkData)
FORWARD(CFURLCreateResourcePropertyForKeyFromBookmarkData)
FORWARD(CFURLCreateBookmarkDataFromFile)
FORWARD(CFURLWriteBookmarkDataToFile)
FORWARD(CFURLCreateBookmarkDataFromAliasRecord)

// ---------------------------------------------------------------- NSURL

@interface NSURL {
    Class isa;
}
@end

#define SELF ((CFURLRef)self)

@interface NSURL (PearResources)
@end
@implementation NSURL (PearResources)
+ (BOOL)supportsSecureCoding { return YES; }
- (BOOL)getResourceValue:(out id *)value forKey:(id)key error:(out id *)error {
    return CFURLCopyResourcePropertyForKey(SELF, (CFStringRef)(void *)key, value, (CFErrorRef *)(void *)error) ? YES : NO;
}
- (id)resourceValuesForKeys:(id)keys error:(out id *)error {
    return (id)CFURLCopyResourcePropertiesForKeys(SELF, (CFArrayRef)(void *)keys, (CFErrorRef *)(void *)error);
}
- (BOOL)setResourceValue:(id)value forKey:(id)key error:(out id *)error {
    return CFURLSetResourcePropertyForKey(SELF, (CFStringRef)(void *)key, value, (CFErrorRef *)(void *)error) ? YES : NO;
}
- (BOOL)setResourceValues:(id)values error:(out id *)error {
    return CFURLSetResourcePropertiesForKeys(SELF, (CFDictionaryRef)(void *)values, (CFErrorRef *)(void *)error) ? YES : NO;
}
- (void)removeCachedResourceValueForKey:(id)key { CFURLClearResourcePropertyCacheForKey(SELF, (CFStringRef)(void *)key); }
- (void)removeAllCachedResourceValues { CFURLClearResourcePropertyCache(SELF); }
- (void)setTemporaryResourceValue:(id)value forKey:(id)key { CFURLSetTemporaryResourcePropertyForKey(SELF, (CFStringRef)(void *)key, value); }
- (BOOL)startAccessingSecurityScopedResource { return CFURLStartAccessingSecurityScopedResource(SELF) ? YES : NO; }
- (void)stopAccessingSecurityScopedResource { CFURLStopAccessingSecurityScopedResource(SELF); }
- (id)bookmarkDataWithOptions:(unsigned long)options includingResourceValuesForKeys:(id)keys relativeToURL:(id)base error:(out id *)error {
    return [(id)(void *)CFURLCreateBookmarkData(NULL, SELF, options, (CFArrayRef)(void *)keys, (CFURLRef)(void *)base, (CFErrorRef *)(void *)error) autorelease];
}
+ (id)resourceValuesForKeys:(id)keys fromBookmarkData:(id)data {
    return [(id)(void *)CFURLCreateResourcePropertiesForKeysFromBookmarkData(NULL, (CFArrayRef)(void *)keys, (CFDataRef)(void *)data) autorelease];
}
+ (id)bookmarkDataWithContentsOfURL:(id)url error:(out id *)error {
    return [(id)(void *)CFURLCreateBookmarkDataFromFile(NULL, (CFURLRef)(void *)url, (CFErrorRef *)(void *)error) autorelease];
}
+ (BOOL)writeBookmarkData:(id)data toURL:(id)url options:(unsigned long)options error:(out id *)error {
    return CFURLWriteBookmarkDataToFile((CFDataRef)(void *)data, (CFURLRef)(void *)url, options, (CFErrorRef *)(void *)error) ? YES : NO;
}
- (id)filePathURL { return [(id)(void *)CFURLCreateFilePathURL(NULL, SELF, NULL) autorelease]; }
- (id)fileReferenceURL { return [(id)(void *)CFURLCreateFileReferenceURL(NULL, SELF, NULL) autorelease]; }
@end

// LaunchServices asks the path of a URL, a string, for its file system representation (bookmark creation)
__attribute__((objc_root_class)) @interface NSString @end
@implementation NSString (PearPath)
- (BOOL)getFileSystemRepresentation:(char *)buffer maxLength:(unsigned long)length {
    return CFStringGetFileSystemRepresentation((CFStringRef)(const void *)self, buffer, (CFIndex)length);
}
@end
