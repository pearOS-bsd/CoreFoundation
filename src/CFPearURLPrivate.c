// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Private URL calls Foundation and AppKit import (promised files, security scope), the run loop's options and the service controller's
// question whether a provider is there.  As CoreFoundation of macOS 26.7.2 (decompiled), compared with it by tests/parity/urlspi.c.
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <pthread.h>

#define EXPORT __attribute__((visibility("default")))

static Boolean isFileURL(CFURLRef url) {
    if (!url) return false;
    CFStringRef scheme = CFURLCopyScheme(url);
    Boolean file = scheme && CFEqual(scheme, CFSTR("file"));
    if (scheme) CFRelease(scheme);
    return file;
}

// ---------------------------------------------------------------- promises

// the physical URL of a promised file: a property of the URL object (kCFNull: it is the URL itself); it cannot be taken back with NULL
static char physicalKey;

EXPORT void _CFURLPromiseSetPhysicalURL(CFURLRef url, CFURLRef physical) {
    if (!isFileURL(url) || !physical) return;
    id value = physical == url ? (id)kCFNull : (id)physical;
    objc_setAssociatedObject((id)url, &physicalKey, value, OBJC_ASSOCIATION_RETAIN);
}
EXPORT CFURLRef _CFURLPromiseCopyPhysicalURL(CFURLRef url) {
    if (!isFileURL(url)) return NULL;
    CFTypeRef value = (CFTypeRef)objc_getAssociatedObject((id)url, &physicalKey);
    if (!value) return NULL;
    return (CFURLRef)CFRetain(value == kCFNull ? (CFTypeRef)url : value);
}

static Boolean path(CFURLRef url, char *buffer, CFIndex size) { return CFURLGetFileSystemRepresentation(url, true, (UInt8 *)buffer, size); }

// the promised file's own name is an extended attribute of the placeholder
EXPORT CFURLRef _CFURLCopyLogicalURLOfPromiseAtURL(CFURLRef url, CFErrorRef *error) {
    char file[1025], name[765];
    CFURLRef result = NULL;
    ssize_t n = url && path(url, file, sizeof file) ? getxattr(file, "com.apple.icloud.itemName", name, sizeof name - 1, 0, XATTR_NOFOLLOW) : -1;
    CFStringRef leaf = n > 0 ? CFStringCreateWithBytes(NULL, (const UInt8 *)name, n, kCFStringEncodingUTF8, false) : NULL;
    if (leaf) {
        CFURLRef folder = CFURLCreateCopyDeletingLastPathComponent(NULL, url);
        if (folder) {
            result = CFURLCreateCopyAppendingPathComponent(NULL, folder, leaf, false);
            CFRelease(folder);
        }
        CFRelease(leaf);
    }
    if (result) _CFURLPromiseSetPhysicalURL(result, url);
    else if (error) *error = CFErrorCreate(NULL, kCFErrorDomainCocoa, 256, NULL);
    return result;
}

// the placeholder is a property list of the file's resource values; what follows from the type is added
EXPORT CFDictionaryRef _CFURLCopyPropertiesOfPromiseAtURL(CFURLRef url, CFErrorRef *error) {
    CFErrorRef failure = NULL;
    CFMutableDictionaryRef result = NULL;
    CFReadStreamRef stream = CFReadStreamCreateWithFile(NULL, url);
    if (stream && !CFReadStreamOpen(stream)) {
        CFErrorRef underlying = CFReadStreamCopyError(stream);
        CFIndex code = 256;
        CFDictionaryRef info = NULL;
        if (underlying) {
            if (CFEqual(CFErrorGetDomain(underlying), kCFErrorDomainPOSIX) && CFErrorGetCode(underlying) == 2) code = 4;
            const void *key = kCFErrorUnderlyingErrorKey, *value = underlying;
            info = CFDictionaryCreate(NULL, &key, &value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        }
        failure = CFErrorCreate(NULL, kCFErrorDomainCocoa, code, info);
        if (info) CFRelease(info);
        if (underlying) CFRelease(underlying);
    } else if (stream) {
        CFTypeRef plist = CFPropertyListCreateWithStream(NULL, stream, 0, kCFPropertyListMutableContainers, NULL, &failure);
        CFReadStreamClose(stream);
        if (plist && CFGetTypeID(plist) != CFDictionaryGetTypeID()) {
            CFRelease(plist);
            failure = CFErrorCreate(NULL, kCFErrorDomainCocoa, 259, NULL);
        } else if (plist) {
            CFMutableDictionaryRef values = (CFMutableDictionaryRef)plist;
            CFTypeRef type = CFDictionaryGetValue(values, CFSTR("NSURLFileResourceTypeKey"));
            if (type) {
                Boolean regular = CFEqual(type, CFSTR("NSURLFileResourceTypeRegular"));
                CFDictionarySetValue(values, CFSTR("NSURLIsSymbolicLinkKey"), kCFBooleanFalse);
                CFDictionarySetValue(values, CFSTR("NSURLIsAliasFileKey"), kCFBooleanFalse);
                CFDictionarySetValue(values, CFSTR("NSURLIsVolumeKey"), kCFBooleanFalse);
                CFDictionarySetValue(values, CFSTR("NSURLIsPackageKey"), regular ? kCFBooleanFalse : kCFBooleanTrue);
                CFDictionarySetValue(values, CFSTR("NSURLIsDirectoryKey"), regular ? kCFBooleanFalse : kCFBooleanTrue);
                CFDictionarySetValue(values, CFSTR("NSURLIsRegularFileKey"), regular ? kCFBooleanTrue : kCFBooleanFalse);
                result = values;
            } else
                CFRelease(values);
        }
    }
    if (stream) CFRelease(stream);
    if (!result) {
        if (!failure) failure = CFErrorCreate(NULL, kCFErrorDomainCocoa, 256, NULL);
        if (error) *error = failure;
        else CFRelease(failure);
    } else if (failure)
        CFRelease(failure);
    return result;
}

// ---------------------------------------------------------------- promise (placeholder) names: ".<name>.icloud"

EXPORT Boolean _CFURLIsPromiseName(CFStringRef name) {
    return name && CFStringGetLength(name) > 0 && CFStringGetCharacterAtIndex(name, 0) == '.' && CFStringHasSuffix(name, CFSTR(".icloud"));
}
EXPORT Boolean _CFURLCStringIsPromiseName(const char *name) {
    size_t n = name && name[0] == '.' ? strlen(name) : 0;
    return n >= 7 && !memcmp(name + n - 7, ".icloud", 7);
}
// at most NAME_MAX bytes: the part before the extension is cut
EXPORT CFStringRef _CFURLCopyPromiseNameOfLogicalURL(CFURLRef url) {
    if (!isFileURL(url)) return NULL;
    CFStringRef leaf = CFURLCopyLastPathComponent(url);
    if (!leaf) return NULL;
    char name[1024], extension[64] = "";
    CFStringRef result = NULL;
    if (CFStringGetLength(leaf) && CFStringGetCString(leaf, name, sizeof name, kCFStringEncodingUTF8)) {
        size_t length = strlen(name);
        if (length > 255 - 8) {
            const char *dot = strrchr(name, '.');
            if (dot && dot != name && strlen(dot) < sizeof extension) strcpy(extension, dot);
            length = 255 - 8 - strlen(extension);
            while (length && ((unsigned char)name[length] & 0xc0) == 0x80) length--;
            name[length] = 0;
        }
        result = CFStringCreateWithFormat(NULL, NULL, CFSTR(".%@%@.icloud"), (CFStringRef)CFAutorelease(CFStringCreateWithCString(NULL, name, kCFStringEncodingUTF8)),
                                          (CFStringRef)CFAutorelease(CFStringCreateWithCString(NULL, extension, kCFStringEncodingUTF8)));
    }
    CFRelease(leaf);
    return result;
}
EXPORT CFURLRef _CFURLCopyPromiseURLOfLogicalURL(CFURLRef url) {
    CFStringRef name = url ? _CFURLCopyPromiseNameOfLogicalURL(url) : NULL;
    if (!name) return NULL;
    CFURLRef folder = CFURLCreateCopyDeletingLastPathComponent(NULL, url), result = NULL;
    if (folder) {
        result = CFURLCreateCopyAppendingPathComponent(NULL, folder, name, false);
        CFRelease(folder);
    }
    CFRelease(name);
    return result;
}
EXPORT CFStringRef _CFURLCopyLogicalNameOfPromiseAtURL(CFURLRef url, CFErrorRef *error) {
    char file[1026], name[765];
    CFStringRef result = NULL;
    ssize_t n = url && path(url, file, sizeof file) ? getxattr(file, "com.apple.icloud.itemName", name, sizeof name - 1, 0, XATTR_NOFOLLOW) : -1;
    if (n > 0) result = CFStringCreateWithBytes(NULL, (const UInt8 *)name, n, CFStringFileSystemEncoding(), false);
    if (!result && error) *error = CFErrorCreate(NULL, kCFErrorDomainCocoa, 256, NULL);
    return result;
}

// ---------------------------------------------------------------- security scope

// The scope data of a file, kept by path (macOS keeps it outside the URL object).  pearOS has no sandbox: nothing is enforced with it.
static pthread_mutex_t scopeLock = PTHREAD_MUTEX_INITIALIZER;
static CFMutableDictionaryRef scopes;

EXPORT void _CFURLAttachSecurityScopeToFileURL(CFURLRef url, CFDataRef scope) {
    if (!isFileURL(url) || !scope) return;
    CFStringRef key = CFURLCopyFileSystemPath(url, kCFURLPOSIXPathStyle);
    if (!key) return;
    pthread_mutex_lock(&scopeLock);
    if (!scopes) scopes = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(scopes, key, scope);
    pthread_mutex_unlock(&scopeLock);
    CFRelease(key);
}
EXPORT CFDataRef _CFURLCopySecurityScopeFromFileURL(CFURLRef url) {
    if (!isFileURL(url)) return NULL;
    CFStringRef key = CFURLCopyFileSystemPath(url, kCFURLPOSIXPathStyle);
    if (!key) return NULL;
    pthread_mutex_lock(&scopeLock);
    CFDataRef scope = scopes ? CFDictionaryGetValue(scopes, key) : NULL;
    if (scope) CFRetain(scope);
    pthread_mutex_unlock(&scopeLock);
    CFRelease(key);
    return scope;
}

// ---------------------------------------------------------------- creating

// a file URL of a POSIX path: a directory is what is one on disk (a symbolic link is not followed)
EXPORT CFURLRef _CFURLCreateWithFileSystemPathCachingResourcePropertiesForKeys(CFAllocatorRef allocator, CFStringRef posix, CFArrayRef keys, CFErrorRef *error) {
    (void)keys, (void)error;	// no cache of resource values here
    CFURLRef url = CFURLCreateWithFileSystemPath(allocator, posix, kCFURLPOSIXPathStyle, false);
    char file[1025];
    struct stat st;
    if (url && path(url, file, sizeof file) && !lstat(file, &st) && S_ISDIR(st.st_mode)) {
        CFRelease(url);
        url = CFURLCreateWithFileSystemPath(allocator, posix, kCFURLPOSIXPathStyle, true);
    }
    return url;
}

// ---------------------------------------------------------------- run loop options, service controller

// A run with options.  CFRunLoopRunSpecific of macOS 26.7.2 is RunSpecificWithOptions with options = returnAfterSourceHandled ? 1 : 0
// (read from the function in the running process); the other bits are not known and are ignored.  The Finder's main loop runs in this:
// as a stub that answers 0 it span at 100% CPU and nothing was drawn.
EXPORT SInt32 CFRunLoopRunInModeWithOptions(CFStringRef mode, CFTimeInterval seconds, CFOptionFlags options) {
    return CFRunLoopRunInMode(mode, seconds, (options & 1) != 0);
}
// options of a run made with them: none are kept
EXPORT CFOptionFlags CFRunLoopGetRunOptions(void) { return 0; }
// hints to the power management of macOS (app nap, automatic termination), which pearOS does not have
EXPORT void pearRunLoopSetOptionsReason(CFOptionFlags options, CFStringRef reason) __asm__("___CFRunLoopSetOptionsReason");
EXPORT void pearRunLoopSetOptionsReason(CFOptionFlags options, CFStringRef reason) { (void)options, (void)reason; }
EXPORT void pearRunLoopSetOptions(CFOptionFlags options) __asm__("___CFRunLoopSetOptions");
EXPORT void pearRunLoopSetOptions(CFOptionFlags options) { (void)options; }

// a framework names the class its CFType is an instance of (RunningBoardServices, the Finder's process)
extern void _CFRuntimeBridgeTypeToClass(CFTypeID, const void *);
EXPORT void pearRuntimeBridgeClasses(CFTypeID type, const char *name) __asm__("__CFRuntimeBridgeClasses");
EXPORT void pearRuntimeBridgeClasses(CFTypeID type, const char *name) {
    const void *cls = name ? (const void *)objc_lookUpClass(name) : NULL;
    if (cls) _CFRuntimeBridgeTypeToClass(type, cls);
}

// a service provider is there when its message port is
EXPORT Boolean CFServiceControllerCanConnect(CFStringRef provider) {
    CFStringRef name = CFStringCreateWithFormat(NULL, NULL, CFSTR("%@.ServiceProvider"), provider);
    CFMessagePortRef port = CFMessagePortCreateRemote(NULL, name);
    CFRelease(name);
    if (!port) return false;
    CFMessagePortInvalidate(port);
    CFRelease(port);
    return true;
}
