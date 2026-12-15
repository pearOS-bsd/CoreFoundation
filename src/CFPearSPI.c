// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// The private interfaces of CoreFoundation that the system's own libraries import (Foundation first) and that the open sources do not have:
// found by loading our CoreFoundation in place of Apple's on macOS (dyld names every symbol of the replaced library that another library binds and
// the replacement lacks).  Values of the constants and the answers of the functions are those of Apple's CoreFoundation on macOS 15, taken by
// tests/parity/spi.c (the same program runs with both libraries).  What is not here is listed in docs: NOT done, not stubbed.
#include "CFInternal.h"
#include <objc/runtime.h>
#include <mach/mach_time.h>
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
const CFStringRef kCFNotificationAnyName = CFSTR("kCFNotificationAnyName");
const CFStringRef kCFNotificationAnyObject = CFSTR("kCFNotificationAnyObject");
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
