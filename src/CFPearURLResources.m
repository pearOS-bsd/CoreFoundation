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

// ---------------------------------------------------------------- flags, caches and promised items (the private calls)

// a false answer of CoreServicesInternal carries an error; a URL that is no file URL has nothing
#define FLAGS(name, theirs) \
    EXPORT Boolean name(CFURLRef url, unsigned long long mask, unsigned long long *flags, CFErrorRef *error) { \
        if (!fileURL(url)) { \
            *flags = 0; \
            return true; \
        } \
        typedef Boolean (*Get)(CFURLRef, unsigned long long, unsigned long long *, void *, CFErrorRef *); \
        CALL(theirs, Get); \
        CFErrorRef made = NULL; \
        if (call && call(url, mask, flags, __CFURLResourceInfoPtr(url), &made)) return true; \
        hand(made, error); \
        return false; \
    }
FLAGS(_CFURLGetResourcePropertyFlags, "_FSURLGetResourcePropertyFlags")
FLAGS(_CFURLGetVolumePropertyFlags, "_FSURLGetVolumePropertyFlags")

EXPORT Boolean _CFURLCopyResourcePropertyForKeyFromCache(CFURLRef url, CFStringRef key, void *value) {
    if (!fileURL(url)) {
        *(CFTypeRef *)value = NULL;
        return true;
    }
    typedef Boolean (*Get)(CFURLRef, CFStringRef, void *, void *);
    CALL("_FSURLCopyResourcePropertyForKeyFromCache", Get);
    return call ? call(url, key, value, __CFURLResourceInfoPtr(url)) : false;
}

EXPORT Boolean _CFURLCacheResourcePropertiesForKeys(CFURLRef url, CFArrayRef keys, CFErrorRef *error) {
    if (!fileURL(url)) return true;
    typedef Boolean (*Cache)(CFURLRef, CFArrayRef, void *, CFErrorRef *);
    CALL("_FSURLCacheResourcePropertiesForKeys", Cache);
    CFErrorRef made = NULL;
    if (call && call(url, keys, __CFURLResourceInfoPtr(url), &made)) return true;
    if (!made) return true;
    hand(made, error);
    return false;
}

extern Boolean _CFURLIsItemPromiseAtURL(CFURLRef);
extern CFStringRef _CFURLCopyLogicalNameOfPromiseAtURL(CFURLRef, CFErrorRef *);
extern CFDictionaryRef _CFURLCopyPropertiesOfPromiseAtURL(CFURLRef, CFErrorRef *);
EXPORT Boolean _CFURLPromiseCopyResourcePropertyForKey(CFURLRef url, CFStringRef key, void *value, CFErrorRef *error) {
    CFTypeRef result = NULL;
    if (CFEqual(key, CFSTR("_NSURLPromiseLogicalNameKey")) || CFEqual(key, CFSTR("NSURLUbiquitousItemLogicalNameKey"))) {
        if (_CFURLIsItemPromiseAtURL(url) && !(result = _CFURLCopyLogicalNameOfPromiseAtURL(url, error))) return false;
    } else if (CFEqual(key, CFSTR("_NSURLPromisePropertiesKey")) || CFEqual(key, CFSTR("NSURLUbiquitousItemPromiseDictionaryKey"))) {
        if (_CFURLIsItemPromiseAtURL(url) && !(result = _CFURLCopyPropertiesOfPromiseAtURL(url, error))) return false;
    } else return false;
    *(CFTypeRef *)value = result;
    return true;
}

// ---------------------------------------------------------------- the folders a program may not take away

// {relative to the home folder, path}: the table of CoreFoundation of macOS 26.7.2
static const struct { char home; const char *path; } protectedPaths[] = {
    {1, ""}, {1, "/Desktop"}, {1, "/Documents"}, {1, "/Downloads"}, {1, "/Library"}, {1, "/Movies"}, {1, "/Music"}, {1, "/Pictures"},
    {1, "/Public"}, {1, "/Sites"}, {0, "/Applications"}, {0, "/Library"}, {0, "/System"}, {0, "/Users"}, {0, "/Users/Shared"},
    {1, "/Public/Drop Box"}, {1, "/Library/Application Support"}, {1, "/Library/Assistants"}, {1, "/Library/Audio/Plug-Ins/Components"},
    {1, "/Library/Audio/Plug-Ins/Digidesign"}, {1, "/Library/Audio"}, {1, "/Library/Audio/Sounds/Alerts"}, {1, "/Library/Audio/Plug-Ins"},
    {1, "/Library/Audio/Sounds"}, {1, "/Library/Audio/Plug-Ins/VST"}, {1, "/Library/Audio/Sounds/Banks"}, {1, "/Library/ColorPickers"},
    {1, "/Library/Compositions"}, {1, "/Library/Favorites"}, {1, "/Library/Fonts"}, {1, "/Library/FontCollections"}, {1, "/Library/iMovie"},
    {1, "/Library/iMovie/Plug-ins"}, {1, "/Library/iMovie/Sound Effects"}, {1, "/Library/Input Methods"}, {1, "/Library/Internet Plug-Ins"},
    {1, "/Library/Keyboard Layouts"}, {1, "/Library/Preferences"}, {1, "/Library/Printers"}, {1, "/Library/Sounds"},
};

static CFTypeRef identifierOf(CFURLRef url) {
    CFTypeRef value = NULL;
    CFURLClearResourcePropertyCacheForKey(url, kCFURLFileResourceIdentifierKey);
    CFURLCopyResourcePropertyForKey(url, kCFURLFileResourceIdentifierKey, &value, NULL);
    return value;
}

EXPORT Boolean _CFURLIsProtectedDirectory(CFURLRef directory) {
    static CFMutableArrayRef urls;
    static CFMutableSetRef set, names;
    static dispatch_once_t once;
    if (!directory) return false;
    dispatch_once(&once, ^{
        urls = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
        set = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
        names = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
        char home[1024] = "";
        CFURLRef h = CFCopyHomeDirectoryURLForUser(NULL);
        if (h) CFURLGetFileSystemRepresentation(h, true, (UInt8 *)home, sizeof home);
        void (^add)(CFURLRef) = ^(CFURLRef url) {
            CFStringRef name = CFURLCopyLastPathComponent(url);
            CFArrayAppendValue(urls, url);
            CFSetAddValue(set, url);
            if (name) {
                CFSetAddValue(names, name);
                CFRelease(name);
            }
        };
        for (unsigned i = 0; i < sizeof protectedPaths / sizeof *protectedPaths; i++) {
            char p[1024];
            snprintf(p, sizeof p, "%s%s", protectedPaths[i].home ? home : "", protectedPaths[i].path);
            CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)p, (CFIndex)strlen(p), true);
            if (url) {
                add(url);
                CFRelease(url);
            }
        }
        // the folders above the home folder
        for (CFURLRef url = h ? (CFURLRef)CFRetain(h) : NULL; url;) {
            CFStringRef name = CFURLCopyLastPathComponent(url);
            Boolean top = !name || CFEqual(name, CFSTR("/"));
            if (name) CFRelease(name);
            if (top) {
                CFRelease(url);
                break;
            }
            add(url);
            CFURLRef up = CFURLCreateCopyDeletingLastPathComponent(NULL, url);
            CFRelease(url);
            url = up;
        }
        if (h) CFRelease(h);
    });
    char p[1024];
    CFURLRef url = CFURLIsFileReferenceURL(directory)
        ? (CFURLGetFileSystemRepresentation(directory, true, (UInt8 *)p, sizeof p) ? CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)p, (CFIndex)strlen(p), true) : NULL)
        : CFURLCopyAbsoluteURL(directory);
    if (!url) return false;
    Boolean result = CFSetContainsValue(set, url);
    if (!result) {
        CFStringRef name = NULL;
        CFURLCopyResourcePropertyForKey(url, kCFURLNameKey, &name, NULL);
        CFTypeRef mine = name && CFSetContainsValue(names, name) ? identifierOf(url) : NULL;
        if (name) CFRelease(name);
        for (CFIndex i = 0; mine && !result && i < CFArrayGetCount(urls); i++) {
            CFTypeRef theirs = identifierOf((CFURLRef)CFArrayGetValueAtIndex(urls, i));
            if (theirs) {
                result = CFEqual(mine, theirs);
                CFRelease(theirs);
            }
        }
        if (mine) CFRelease(mine);
    }
    if (!result) {
        CFStringRef path = CFURLCopyPath(url);
        if (path) {
            result = (CFStringHasPrefix(path, CFSTR("/System/Volumes/")) && !CFStringHasPrefix(path, CFSTR("/System/Volumes/Data/")))
                  || CFStringHasPrefix(path, CFSTR("/System/Cryptexes"));
            CFRelease(path);
        }
    }
    CFRelease(url);
    return result;
}

// ---------------------------------------------------------------- the URL as a property list (aliases are CarbonCore's)

static void *carbon(const char *name) {
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ handle = dlopen("/System/Library/Frameworks/CoreServices.framework/Versions/A/Frameworks/CarbonCore.framework/Versions/A/CarbonCore", RTLD_LAZY); });
    return handle ? dlsym(handle, name) : NULL;
}

// `alias` is an AliasHandle or NULL; CFURL's type and strings, and the alias record when there is one
EXPORT CFDictionaryRef _CFURLCopyExtendedPropertyListPrimitive(CFURLRef url, void **alias) {
    const void *keys[5], *values[5];
    CFIndex n = 0, owned = 0;
    CFAllocatorRef allocator = url ? CFGetAllocator(url) : NULL;
    CFTypeRef made[5];
    if (url) {
        int type = 0xf;	// a URL made from a UTF-8 string
        CFURLRef base = CFURLGetBaseURL(url);
        keys[n] = CFSTR("_CFURLStringType");
        values[n++] = made[owned++] = CFNumberCreate(allocator, kCFNumberSInt32Type, &type);
        keys[n] = CFSTR("_CFURLString");
        values[n++] = CFURLGetString(url);
        if (base) {
            keys[n] = CFSTR("_CFURLBaseStringType");
            values[n++] = made[owned++] = CFNumberCreate(allocator, kCFNumberSInt32Type, &type);
            keys[n] = CFSTR("_CFURLBaseURLString");
            values[n++] = CFURLGetString(base);
        }
    }
    if (alias) {
        long (*size)(const void *) = carbon("GetAliasSizeFromPtr");
        keys[n] = CFSTR("_CFURLAliasData");
        values[n++] = made[owned++] = CFDataCreate(allocator, (const UInt8 *)*alias, size ? size(*alias) : 0);
    }
    CFDictionaryRef result = CFDictionaryCreate(allocator, keys, values, n, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    while (owned) CFRelease(made[--owned]);
    return result;
}

EXPORT CFDictionaryRef _CFURLCopyExtendedPropertyListRepresentation(CFURLRef url) {
    struct { uint8_t bytes[80]; } ref;
    void **alias = NULL;
    Boolean (*getRef)(CFURLRef, void *) = (Boolean (*)(CFURLRef, void *))dlsym(RTLD_SELF, "CFURLGetFSRef");
    short (*newAlias)(const void *, const void *, void ***) = carbon("FSNewAlias");
    if (getRef && newAlias && getRef(url, &ref) && newAlias(NULL, &ref, &alias)) alias = NULL;
    CFDictionaryRef result = _CFURLCopyExtendedPropertyListPrimitive(url, alias);
    void (*dispose)(void **) = carbon("DisposeHandle");
    if (alias && dispose) dispose(alias);
    return result;
}

EXPORT CFDataRef _CFURLCopyAliasFromPropertyListRepresentation(CFTypeRef representation) {
    if (CFGetTypeID(representation) != CFDictionaryGetTypeID()) return NULL;
    CFTypeRef data = CFDictionaryGetValue((CFDictionaryRef)representation, CFSTR("_CFURLAliasData"));
    return data ? CFRetain(data) : NULL;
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
