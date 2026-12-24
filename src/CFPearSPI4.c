// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Names of CoreFoundation of macOS 26.7.2 that are one jump into CoreServicesInternal (the targets read from the running library),
// wrappers, and the ones that are empty or answer a constant there (disassembled).  Defined by their Mach-O names.
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>

#define EXPORT __attribute__((visibility("default")))

static void *internal(const char *name) {
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ handle = dlopen("/System/Library/PrivateFrameworks/CoreServicesInternal.framework/Versions/A/CoreServicesInternal", RTLD_LAZY); });
    return handle ? dlsym(handle, name) : NULL;
}

// ---------------------------------------------------------------- CoreServicesInternal's, arguments as they are (integers and pointers)
typedef long W;
#define FORWARD(macho, theirs) \
    EXPORT W pear##macho(W a, W b, W c, W d, W e, W f, W g, W h) __asm__(#macho); \
    EXPORT W pear##macho(W a, W b, W c, W d, W e, W f, W g, W h) { \
        static W (*call)(W, W, W, W, W, W, W, W); \
        if (!call) call = internal(theirs); \
        return call ? call(a, b, c, d, e, f, g, h) : 0; \
    }
FORWARD(__CFURLBookmarkCopyDescription, "_CFURLBookmarkDataCopyDescription")
FORWARD(__CFURLBookmarkCreateByAddingSecurityScope, "_CFURLBookmarkDataCreateByAddingSecurityScope")
FORWARD(__CFURLBookmarkDataToAliasHandle, "_CFURLBookmarkToAliasHandle")
FORWARD(__CFURLBookmarkIsSecurityScoped, "_CFURLBookmarkDataIsSecurityScoped")
FORWARD(__CFURLCreateFileReferenceURLFromFSRef, "_FSURLCreateFileReferenceURLFromFSRef")
FORWARD(__CFURLCreateFileReferenceURLFromIDs, "_FSCreateFileReferenceURLFromIDs")
FORWARD(__CFURLCreateStandardError, "_FSURLCreateStandardError")
FORWARD(_CFURLEnumeratorGetSourceDidChange, "_URLEnumeratorGetSourceDidChange")
FORWARD(__CFURLEnumeratorGetURLsBulk, "_URLEnumeratorGetURLsBulk")
FORWARD(__CFURLFileCacheClearPropertyValueForKey, "_FileCacheClearPropertyValueForKey")
FORWARD(__CFURLFileCacheGetFinderInfo, "_FileCacheGetFinderInfo")
FORWARD(__CFURLFileCacheGetFlags, "_FileCacheGetFlags")
FORWARD(__CFURLFileCacheGetName, "_FileCacheGetName")
FORWARD(__CFURLFileCacheGetPropertyValueForKey, "_FileCacheGetPropertyValueForKey")
FORWARD(__CFURLFileCacheSetPropertyValueForKey, "_FileCacheSetPropertyValueForKey")
FORWARD(__CFURLGetCatalogInfo, "_FSURLGetCatalogInfo")
FORWARD(__CFURLGetFSRef, "_FSURLGetFSRef")
FORWARD(__CFURLGetObjectInformationNoIO, "_FSURLGetObjectInformationNoIO")
FORWARD(__CFURLRegisterFilePropertyProvider, "_RegisterFilePropertyProvider")
FORWARD(__CFURLRegisterFilePropertyWithOptions, "_RegisterFilePropertyWithOptions")
FORWARD(__CFURLRevocableBookmarksCopyClientBundleIdentifiers, "_RevocableBookmarksCopyClientBundleIdentifiers")
FORWARD(__CFURLRevocableBookmarksCopyClients, "_RevocableBookmarksCopyClients")
FORWARD(__CFURLRevocableBookmarksRevokeForBundleIdentifier, "_RevocableBookmarksRevokeForBundleIdentifier")
FORWARD(__CFURLRevocableBookmarksSetActiveStatusForBundleIdentifier, "_RevocableBookmarksSetActiveStatusForBundleIdentifier")

// ---------------------------------------------------------------- with the URL's cache of resource values
extern void *__CFURLResourceInfoPtr(CFURLRef);
#define CACHED(name, theirs) \
    EXPORT W name(CFURLRef url, W argument) { \
        static W (*call)(CFURLRef, void *, W); \
        if (!call) call = internal(theirs); \
        return call ? call(url, __CFURLResourceInfoPtr(url), argument) : 0; \
    }
CACHED(__CFURLBeginResourcePropertyCacheAccess, "_FSURLBeginResourcePropertyCacheAccess")
CACHED(__CFURLEndResourcePropertyCacheAccess, "_FSURLEndResourcePropertyCacheAccess")
CACHED(_CFURLCacheGetAutoFlushingEnabled, "_FSURLGetCacheAutoFlushingEnabled")
CACHED(_CFURLCacheSetAutoFlushingEnabled, "_FSURLSetCacheAutoFlushingEnabled")

// ---------------------------------------------------------------- wrappers
EXPORT void *CFAllocatorAllocateBytes(CFAllocatorRef allocator, CFIndex size, CFOptionFlags hint) { return CFAllocatorAllocate(allocator, size, hint); }
EXPORT void *CFAllocatorReallocateBytes(CFAllocatorRef allocator, void *bytes, CFIndex size, CFOptionFlags hint) {
    return CFAllocatorReallocate(allocator, bytes, size, hint);
}

// ---------------------------------------------------------------- empty or constant in Apple's
#define ZERO(macho) EXPORT long pear##macho(void) __asm__(#macho); EXPORT long pear##macho(void) { return 0; }
ZERO(__CFCalendarGetMidnightNoteCount)
ZERO(__CFGetOutOfMemoryErrorCallBack)
ZERO(__CFLocaleGetNoteCount)
ZERO(__CFPropertListCreateFromFrozen)
ZERO(__CFPropertyListCopyShared)
ZERO(__CFPropertyListCreateFrozen)
ZERO(__CFPropertyListShare)
ZERO(__CFRSCompatible)
ZERO(__CFURLComponentsCreateWithStringInternal)
ZERO(_os_log_callback)
ZERO(__CFPreferencesWriteUserPreferencesWithCorrectOwner)
ZERO(__CFPrefsEnableWritingToExternalAppCloudPreferences)
ZERO(__CFSetOutOfMemoryErrorCallBack)
ZERO(__CFXPreferencesSetUserDefaultsPointer)
EXPORT Boolean _CFURLPromiseSetResourcePropertyForKey(void) { return true; }
EXPORT CFStringRef _CFPreferencesGetUserIdentifierForUID(void) { return CFSTR(""); }
EXPORT CFStringRef _CFPrefsCopyDescriptionOfAllSearchLists(void) { return CFSTR("Obsolete"); }
