// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// The private interfaces of CoreFoundation that the system's own libraries import (Foundation first) and that the open sources do not have:
// found by loading our CoreFoundation in place of Apple's on macOS (dyld names every symbol of the replaced library that another library binds and
// the replacement lacks).  Values of the constants and the answers of the functions are those of Apple's CoreFoundation on macOS 15, taken by
// tests/parity/spi.c (the same program runs with both libraries).  What is not here is listed in docs: NOT done, not stubbed.
#include <stdlib.h>
#include "CFInternal.h"
#include <objc/runtime.h>
#include <mach/mach_time.h>
#include <string.h>
typedef unsigned long NSUInteger;
#include "CFAttributedString.h"
#include "CFPreferences.h"
#include "CFURL.h"
#include "CFData.h"
#include "CFDate.h"

extern id objc_autorelease(id);
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *);
extern id objc_rootAutorelease(id) __attribute__((weak_import));

// ---- constants (values: Apple's, tests/parity/spi.c)
const CFStringRef kCFNumberFormatterMinGroupingDigits = CFSTR("kCFNumberFormatterMinGroupingDigitsKey");
const CFStringRef _kCFStringFormatMetadataAddedIsolatesKey = CFSTR("AddedIsolates");
const CFStringRef _kCFURLFaultLogicalFileIsHiddenKey = CFSTR("_NSURLFaultLogicalFileIsHiddenKey");
const CFStringRef _kCFURLFinderInfoKey = CFSTR("_NSURLFinderInfoKey");
const CFStringRef _kCFURLIsReadableKey = CFSTR("NSURLIsReadableKey");
const CFStringRef _kCFURLVolumeDeviceIDKey = CFSTR("_NSURLVolumeDeviceIDKey");
const CFStringRef _kCFURLVolumeIsIgnoringOwnershipKey = CFSTR("_NSURLVolumeIsIgnoringOwnershipKey");
const CFStringRef _kCFURLVolumeRefNumKey = CFSTR("_NSURLVolumeRefNumKey");
const CFStringRef NSDateFormatterPatternLiteralKey = CFSTR("kCFDateFormatterPatternLiteralKey");
const CFStringRef NSDateFormatterPatternRangeKey = CFSTR("kCFDateFormatterPatternRangeKey");
const CFStringRef NSDateFormatterPatternStringKey = CFSTR("kCFDateFormatterPatternStringKey");
const CFStringRef NSLocaleCalendarIdentifier = CFSTR("calendar");
const CFStringRef NSLocaleMeasurementSystemMetric = CFSTR("Metric");
const CFStringRef NSLocaleMeasurementSystemUK = CFSTR("U.K.");
const CFStringRef NSLocaleMeasurementSystemUS = CFSTR("U.S.");
const CFStringRef NSLocaleTemperatureUnit = CFSTR("kCFLocaleTemperatureUnitKey");
const CFStringRef NSLocaleTemperatureUnitCelsius = CFSTR("Celsius");
const CFStringRef NSLocaleTemperatureUnitFahrenheit = CFSTR("Fahrenheit");
const CFStringRef NSURLDirectoryEntryCountKey = CFSTR("NSURLDirectoryEntryCountKey");
const CFStringRef NSURLFileContentIdentifierKey = CFSTR("NSURLFileContentIdentifierKey");
const CFStringRef NSURLFileIdentifierKey = CFSTR("NSURLFileIdentifierKey");
const CFStringRef NSURLIsPurgeableKey = CFSTR("NSURLIsPurgeableKey");
const CFStringRef NSURLIsSparseKey = CFSTR("NSURLIsSparseKey");
const CFStringRef NSURLMayHaveExtendedAttributesKey = CFSTR("NSURLMayHaveExtendedAttributesKey");
const CFStringRef NSURLMayShareFileContentKey = CFSTR("NSURLMayShareFileContentKey");
const CFStringRef NSURLUbiquitousItemContainerDisplayNameKey = CFSTR("NSURLUbiquitousItemContainerDisplayNameKey");
const CFStringRef NSURLUbiquitousItemDownloadRequestedKey = CFSTR("NSURLUbiquitousItemDownloadRequestedKey");
const CFStringRef NSURLUbiquitousItemIsSharedKey = CFSTR("NSURLUbiquitousItemIsSharedKey");
const CFStringRef NSURLUbiquitousSharedItemCurrentUserPermissionsKey = CFSTR("NSURLUbiquitousSharedItemCurrentUserPermissionsKey");
const CFStringRef NSURLUbiquitousSharedItemCurrentUserRoleKey = CFSTR("NSURLUbiquitousSharedItemCurrentUserRoleKey");
const CFStringRef NSURLUbiquitousSharedItemMostRecentEditorNameComponentsKey = CFSTR("NSURLUbiquitousSharedItemMostRecentEditorNameComponentsKey");
const CFStringRef NSURLUbiquitousSharedItemOwnerNameComponentsKey = CFSTR("NSURLUbiquitousSharedItemOwnerNameComponentsKey");
const CFStringRef NSURLVolumeMountFromLocationKey = CFSTR("NSURLVolumeMountFromLocationKey");
const CFStringRef NSURLVolumeSubtypeKey = CFSTR("NSURLVolumeSubtypeKey");

// ---- autorelease pools: CoreFoundation's pools are the Objective-C runtime's
// (declared with uintptr_t in compat/internal/CFInternal.h, the same register)
CF_EXPORT uintptr_t _CFAutoreleasePoolPush(void) {
    return (uintptr_t)objc_autoreleasePoolPush();
}

CF_EXPORT void _CFAutoreleasePoolPop(uintptr_t pool) {
    objc_autoreleasePoolPop((void *)pool);
}

// the first argument is the pool and is not used (decompiled: Apple's calls objc_rootAutorelease(object))
CF_EXPORT void _CFAutoreleasePoolAddObject(void *pool, CFTypeRef object) {
    objc_autorelease((id)object);
}

// ---- is the object an instance of this Foundation class?  (without Foundation: by the type of the Core Foundation object)
static Boolean __CFIsKindOfNamed(const void *object, const char *name, CFTypeID (*typeID)(void)) {
    if (!object) return false;
    Class wanted = objc_getClass(name);
    if (!wanted) return typeID && !((uintptr_t)object & 1) && CFGetTypeID(object) == typeID();
    for (Class c = object_getClass((id)object); c; c = class_getSuperclass(c)) {
        if (c == wanted) return true;
    }
    return false;
}

#define IS_KIND(function, name, typeid) CF_EXPORT Boolean function(const void *object) { return __CFIsKindOfNamed(object, name, typeid); }
IS_KIND(_NSIsNSString, "NSString", CFStringGetTypeID)
IS_KIND(_NSIsNSArray, "NSArray", CFArrayGetTypeID)
IS_KIND(_NSIsNSDictionary, "NSDictionary", CFDictionaryGetTypeID)
IS_KIND(_NSIsNSSet, "NSSet", CFSetGetTypeID)
IS_KIND(_NSIsNSData, "NSData", CFDataGetTypeID)
IS_KIND(_NSIsNSNumber, "NSNumber", NULL)
IS_KIND(_NSIsNSValue, "NSValue", NULL)
IS_KIND(_NSIsNSDate, "NSDate", CFDateGetTypeID)
IS_KIND(_NSIsNSURL, "NSURL", CFURLGetTypeID)
IS_KIND(_NSIsNSAttributedString, "NSAttributedString", CFAttributedStringGetTypeID)
IS_KIND(_NSIsNSOrderedSet, "NSOrderedSet", NULL)
IS_KIND(_NSIsNSCFConstantString, "__NSCFConstantString", NULL)

CF_EXPORT Boolean _NSIsNSObject(const void *object) {
    return object != NULL;
}

// ---- time
CF_EXPORT double CFGetSystemUptime(void) {
    static mach_timebase_info_data_t base;
    if (!base.denom) mach_timebase_info(&base);
    return (double)mach_absolute_time() * base.numer / base.denom / 1e9;
}

// ---- allocator: the typed variants carry a malloc type for the allocator's tools, not for its behaviour here
CF_EXPORT void *CFAllocatorAllocateTyped(CFAllocatorRef allocator, CFIndex size, uint64_t type, CFOptionFlags hint) {
    return CFAllocatorAllocate(allocator, size, hint);
}

CF_EXPORT void *CFAllocatorReallocateTyped(CFAllocatorRef allocator, void *ptr, CFIndex size, uint64_t first, uint64_t second) {
    return CFAllocatorReallocate(allocator, ptr, size, 0);	// the two extra words are the malloc type and the hint
}

// "safely": a failed reallocation stops the process (Apple's ___CFReallocationFailed)
static void *reallocated(void *result, CFIndex size) {
    if (!result && size) abort();
    return result;
}
CF_EXPORT void *__CFSafelyReallocateTyped(void *ptr, size_t size, uint64_t type, const void *message) {
    return reallocated(realloc(ptr, size), size);
}
CF_EXPORT void *__CFSafelyReallocateWithAllocatorTyped(CFAllocatorRef allocator, void *ptr, CFIndex size, uint64_t type, CFOptionFlags hint, const void *message) {
    return reallocated(CFAllocatorReallocate(allocator, ptr, size, hint), size);
}

// ---- URLs: the accessors Foundation's NSURL uses under their private names answer as the public ones (tests/parity/spi.c)
CF_EXPORT CFStringRef _CFURLCopyHostName(CFURLRef url) { return CFURLCopyHostName(url); }
CF_EXPORT CFStringRef _CFURLCopyPath(CFURLRef url) { return CFURLCopyPath(url); }
CF_EXPORT CFStringRef _CFURLCopyUserName(CFURLRef url) { return CFURLCopyUserName(url); }
CF_EXPORT CFStringRef _CFURLCopyPassword(CFURLRef url) { return CFURLCopyPassword(url); }
CF_EXPORT CFStringRef _CFURLCopyQueryString(CFURLRef url) { return CFURLCopyQueryString(url, NULL); }
CF_EXPORT CFStringRef _CFURLCopyFragment(CFURLRef url) { return CFURLCopyFragment(url, NULL); }

// decompiled: with NSURL not in Swift (the case here) it is the public function with an empty base allocator
CF_EXPORT CFURLRef _CFURLCreateCopyAppendingPathComponent(CFURLRef url, CFStringRef component, Boolean isDirectory) {
    return CFURLCreateCopyAppendingPathComponent(NULL, url, component, isDirectory);
}

// ---- preferences of an application in a container (a sandbox's): without a container the plain calls, as on the Mac for a program that has none.
// A container URL is not honoured yet (preferences of sandboxed programs would be read from the user's folder).
CF_EXPORT CFPropertyListRef _CFPreferencesCopyAppValueWithContainer(CFStringRef key, CFStringRef applicationID, CFURLRef container) {
    return CFPreferencesCopyAppValue(key, applicationID);
}

CF_EXPORT void _CFPreferencesSetAppValueWithContainer(CFStringRef key, CFPropertyListRef value, CFStringRef applicationID, CFURLRef container) {
    CFPreferencesSetAppValue(key, value, applicationID);
}

CF_EXPORT Boolean _CFPreferencesAppSynchronizeWithContainer(CFStringRef applicationID, CFURLRef container) {
    return CFPreferencesAppSynchronize(applicationID);
}

CF_EXPORT Boolean _CFPreferencesGetAppBooleanValueWithContainer(CFStringRef key, CFStringRef applicationID, CFURLRef container, Boolean *keyExistsAndHasValidFormat) {
    return CFPreferencesGetAppBooleanValue(key, applicationID, keyExistsAndHasValidFormat);
}

CF_EXPORT CFIndex _CFPreferencesGetAppIntegerValueWithContainer(CFStringRef key, CFStringRef applicationID, CFURLRef container, Boolean *keyExistsAndHasValidFormat) {
    return CFPreferencesGetAppIntegerValue(key, applicationID, keyExistsAndHasValidFormat);
}

// ---- preferences interfaces that Foundation's NSUserDefaults binds (names and argument lists as on the Mac)
extern CFStringRef _CFPreferencesGetByHostIdentifierString(void);
extern Boolean _CFSynchronizeDomainCache(void);
extern void _CFPreferencesPurgeDomainCache(void);
static Boolean __CFPearSyncIsSynchronous = true, __CFPearInvalidPlistDeletion = false;

CF_EXPORT CFStringRef _CFXPreferencesGetByHostIdentifierString(void) { return _CFPreferencesGetByHostIdentifierString(); }

// At process exit: write every domain that has changes (here the writes are already synchronous).
CF_EXPORT void _CFPrefsSynchronizeForProcessTermination(void) { _CFSynchronizeDomainCache(); }

// Forget what is cached for an application: pending changes are written first, the next read comes from the file.
CF_EXPORT void _CFPreferencesFlushCachesForIdentifier(CFStringRef applicationID, CFStringRef userName) { _CFPreferencesPurgeDomainCache(); }

// Recorded only: our synchronisation is always synchronous, and an invalid property list file is never deleted.
CF_EXPORT void _CFPrefsSetSynchronizeIsSynchronous(Boolean synchronous) { __CFPearSyncIsSynchronous = synchronous; }
CF_EXPORT void _CFPrefSetInvalidPropertyListDeletionEnabled(Boolean enabled) { __CFPearInvalidPlistDeletion = enabled; }

// ---- thread sanitizer hooks: variables of ForFoundationOnly.h, empty in a build without the sanitizer (the macros that use them test for NULL)
void * _Nullable __CFTSANTagMutableArray = NULL;
void * _Nullable __CFTSANTagMutableDictionary = NULL;
void * _Nullable __CFTSANTagMutableSet = NULL;
void * _Nullable __CFTSANTagMutableOrderedSet = NULL;
void * _Nullable __CFTSANTagMutableData = NULL;
void (* _Nullable __cf_tsanReadFunction)(void *, void *, void *) = NULL;
void (* _Nullable __cf_tsanWriteFunction)(void *, void *, void *) = NULL;

// ---- a preference value read as a Boolean: the rules of CFPreferencesGetAppBooleanValue (CFApplicationPreferences.c) on a value in hand
CF_EXPORT Boolean __CFPreferencesGetBooleanValueWithValue(CFPropertyListRef value, Boolean *keyExistsAndHasValidFormat) {
    Boolean valid = false, result = false;
    if (value) {
        CFTypeID type = CFGetTypeID(value);
        if (type == CFStringGetTypeID()) {
            if (CFStringCompare(value, CFSTR("true"), kCFCompareCaseInsensitive) == kCFCompareEqualTo || CFStringCompare(value, CFSTR("YES"), kCFCompareCaseInsensitive) == kCFCompareEqualTo) {
                valid = true;
                result = true;
            } else if (CFStringCompare(value, CFSTR("false"), kCFCompareCaseInsensitive) == kCFCompareEqualTo || CFStringCompare(value, CFSTR("NO"), kCFCompareCaseInsensitive) == kCFCompareEqualTo) {
                valid = true;
            }
        } else if (type == CFNumberGetTypeID()) {
            if (!CFNumberIsFloatType(value)) {
                int i;
                valid = true;
                CFNumberGetValue(value, kCFNumberIntType, &i);
                result = i != 0;
            }
        } else if (type == CFBooleanGetTypeID()) {
            valid = true;
            result = value == kCFBooleanTrue;
        }
    }
    if (keyExistsAndHasValidFormat) *keyExistsAndHasValidFormat = valid;
    return result;
}

// ---- NSGetSizeAndAlignment: size and alignment of an Objective-C type encoding, returns the position after the type (layout of the C ABI of x86_64)
static const char *__CFEncodingSkipQualifiers(const char *t) {
    while (*t && strchr("rnNoORV", *t)) t++;
    return t;
}

static const char *__CFEncodingSkipName(const char *t) {	// "field name" in front of a member of an instance variable's type
    if (*t == '"') {
        t++;
        while (*t && *t != '"') t++;
        if (*t) t++;
    }
    return t;
}

static const char *__CFEncodingLayout(const char *t, size_t *size, size_t *align) {
    size_t s = 0, a = 1;
    t = __CFEncodingSkipQualifiers(t);
    switch (*t) {
    case 'c': case 'C': case 'B': s = a = 1; t++; break;
    case 's': case 'S': s = a = 2; t++; break;
    case 'i': case 'I': case 'f': s = a = 4; t++; break;
    case 'l': case 'L': s = a = 4; t++; break;
    case 'q': case 'Q': case 'd': s = a = 8; t++; break;
    case 'D': s = a = 16; t++; break;
    case '*': case ':': case '#': s = a = 8; t++; break;
    case '@':
        s = a = 8; t++;
        if (*t == '?') t++;	// a block
        else if (*t == '"') { t++; while (*t && *t != '"') t++; if (*t) t++; }	// a class name
        break;
    case '^': {
        size_t ignored, ignoredAlign;
        s = a = 8; t++;
        t = __CFEncodingLayout(t, &ignored, &ignoredAlign);
        break;
    }
    case 'v': s = 0; a = 1; t++; break;
    case '?': s = a = 8; t++; break;	// a function
    case 'b': {	// bit field: its width rounded up to bytes
        t++;
        long bits = 0;
        while (*t >= '0' && *t <= '9') bits = bits * 10 + (*t++ - '0');
        s = (size_t)((bits + 7) / 8); a = 1;
        break;
    }
    case '[': {
        size_t count = 0, es, ea;
        t++;
        while (*t >= '0' && *t <= '9') count = count * 10 + (size_t)(*t++ - '0');
        t = __CFEncodingLayout(t, &es, &ea);
        if (*t == ']') t++;
        s = count * es; a = ea;
        break;
    }
    case '{': case '(': {
        char close = *t == '{' ? '}' : ')';
        int isUnion = *t == '(';
        size_t offset = 0, maxSize = 0;
        t++;
        while (*t && *t != '=' && *t != close) t++;	// the name
        if (*t == '=') t++;
        while (*t && *t != close) {
            size_t ms, ma;
            t = __CFEncodingSkipName(t);
            const char *next = __CFEncodingLayout(t, &ms, &ma);
            if (next == t) break;
            t = next;
            if (ma > a) a = ma;
            if (isUnion) { if (ms > maxSize) maxSize = ms; }
            else { offset = (offset + ma - 1) / ma * ma + ms; }
        }
        if (*t == close) t++;
        s = isUnion ? maxSize : offset;
        s = (s + a - 1) / a * a;
        break;
    }
    default: break;	// not a type: nothing consumed
    }
    *size = s;
    *align = a;
    return t;
}

CF_EXPORT const char *NSGetSizeAndAlignment(const char *type, NSUInteger *sizep, NSUInteger *alignp) {
    size_t size, align;
    const char *end = __CFEncodingLayout(type, &size, &align);
    if (sizep) *sizep = size;
    if (alignp) *alignp = align;
    return end;
}
