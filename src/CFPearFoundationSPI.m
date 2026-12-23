// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Private names of CoreFoundation that Foundation calls, as Apple's CoreFoundation of macOS 26 has them (decompiled).  The first
// ones found by running `defaults` and Foundation programs with ours in place of Apple's (PEAR_CF_TRACE=1).
#import <objc/runtime.h>
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <stdlib.h>

extern id objc_retain(id obj);
extern id objc_autorelease(id obj);
extern id objc_storeWeakOrNil(id *location, id obj);
extern id objc_storeWeak(id *location, id obj);
extern id objc_loadWeakRetained(id *location);
extern bool _os_feature_enabled_impl(const char *domain, const char *feature);

// a weak slot that falls back to a plain pointer for objects that refuse weak references; *unsafe says which it is
CF_EXPORT id _NSObjectStoreWeak(id *location, id value, uint8_t *unsafe) {
    if (value) {
        if (*unsafe) *location = 0;
        id stored = objc_storeWeakOrNil(location, value);
        if (stored) {
            *unsafe = 0;
            return stored;
        }
        *unsafe = 1;
        *location = value;
        return value;
    }
    if (*location) {
        if (*unsafe) *location = 0;
        else objc_storeWeakOrNil(location, 0);
    }
    return 0;
}

CF_EXPORT id _NSObjectLoadWeakRetained(id *location, const uint8_t *unsafe) {
    return *unsafe ? objc_retain(*location) : objc_loadWeakRetained(location);
}

CF_EXPORT id _NSObjectLoadWeak(id *location, const uint8_t *unsafe) {
    return objc_autorelease(_NSObjectLoadWeakRetained(location, unsafe));
}

// whether Foundation uses the Swift NSURL: both feature flags (or the environment) must say so
CF_EXPORT Boolean _foundation_swift_nsurl_feature_enabled(void) {
    static dispatch_once_t once;
    static Boolean enabled;
    dispatch_once(&once, ^{
        enabled = (_os_feature_enabled_impl("Foundation", "NSSwiftURL") || getenv("NSSwiftURL")) &&
                  (_os_feature_enabled_impl("Foundation", "NSURLUseSwift") || getenv("NSURLUseSwift"));
    });
    return enabled;
}

@interface NSObject
- (void)release;
@end

@interface NSURL : NSObject
@end

@interface NSURL (PearPlaceholder)
+ (id)__unurl;
@end

@implementation NSURL (PearPlaceholder)
// the URL that Foundation's placeholder for [NSURL alloc] stands on
+ (id)__unurl {
    static dispatch_once_t once;
    static CFURLRef placeholder;
    dispatch_once(&once, ^{ placeholder = CFURLCreateWithString(kCFAllocatorDefault, CFSTR("__immutablePlaceholderNSURL"), NULL); });
    return (id)placeholder;
}
@end

// Foundation's Swift locale (_NSSwiftLocale) is a subclass and calls these on itself; for exactly NSLocale the CF locale takes the
// object's place (Apple has a placeholder class for that)
@interface NSLocale : NSObject
@end
extern Class object_getClass(id);
@implementation NSLocale (PearCF)
- (id)init { return self; }
- (id)initWithLocaleIdentifier:(id)identifier {
    if (object_getClass(self) != objc_getClass("NSLocale")) return self;
    [self release];
    return identifier ? (id)CFLocaleCreate(kCFAllocatorDefault, (CFStringRef)(const void *)identifier) : nil;
}
@end
