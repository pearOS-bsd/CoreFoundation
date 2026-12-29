// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// The categories macOS 26's CoreFoundation puts on NSObject: "NSObject" (description, methodSignatureForSelector:, instanceMethodSignatureForSelector:,
// doesNotRecognizeSelector:, _copyDescription), "NSKindOfAdditions" (isNSString__ ... ) and "__NSCFType" (_cfTypeID).  libobjc's NSObject says "+[NSObject
// methodSignatureForSelector:] not available without CoreFoundation" and stops the process until CoreFoundation provides these.
// Evidence: the decompiled methods of Apple's CoreFoundation (rea/Ghidra, macOS 26.7.2):
//  -methodSignatureForSelector:  nil for a null selector or one the class does not have; else [NSMethodSignature signatureWithObjCTypes: its type encoding]
//  -doesNotRecognizeSelector:    raises NSInvalidArgumentException, reason "-[Class selector]: unrecognized selector sent to instance 0xADDR"
//                                (class receiver: "+[Class selector]: unrecognized selector sent to class 0xADDR"); "(null class)" / "(null selector)"
//  -description                  "<Class: 0xADDR>" (autoreleased);  +description  the class name
//  -_copyDescription             retained result of -description;  -_cfTypeID  CFTypeGetTypeID()
// NOT done: __retain_OA / __release_OA / ___tryRetain_OA / __dealloc_zombie / __allocWithZone_OA: (not decompiled), the os_log record of the exception.
#import <objc/NSObject.h>
#include <objc/runtime.h>
#include "CFBase.h"
#include "CFString.h"
extern CFTypeID CFTypeGetTypeID(void);

extern id objc_msgSend(id, SEL, ...);
extern id objc_autorelease(id);
extern void objc_exception_throw(id) __attribute__((noreturn));

@interface NSObject (NSObject)
@end

static id pear_autoreleased(CFStringRef s) { return s ? objc_autorelease((id)s) : nil; }

static id pear_signature(Class cls, SEL sel, BOOL instance) {
    if (!sel) return nil;
    Method m = instance ? class_getInstanceMethod(cls, sel) : class_getClassMethod(cls, sel);
    if (!m) return nil;
    const char *types = method_getTypeEncoding(m);
    return types ? objc_msgSend((id)objc_getClass("NSMethodSignature"), sel_registerName("signatureWithObjCTypes:"), types) : nil;
}

static void pear_unrecognized(const char *kind, const char *cls, const char *sel, void *receiver, const char *what) {
    CFStringRef reason = CFStringCreateWithFormat(NULL, NULL, CFSTR("%s[%s %s]: unrecognized selector sent to %s %p"), kind, cls, sel, what, receiver);
    objc_autorelease((id)reason);
    // as macOS: the message is logged before the exception is raised, so it is seen even when no handler reports the exception
    CFLog(3 /* kCFLogLevelError */, CFSTR("%@"), reason);
    id e = objc_msgSend((id)objc_getClass("NSException"), sel_registerName("exceptionWithName:reason:userInfo:"), CFSTR("NSInvalidArgumentException"), reason, nil);
    objc_exception_throw(e);
}

@implementation NSObject (NSObject)
- (id)description { return pear_autoreleased(CFStringCreateWithFormat(NULL, NULL, CFSTR("<%s: %p>"), class_getName(object_getClass(self)), self)); }
+ (id)description { return pear_autoreleased(CFStringCreateWithFormat(NULL, NULL, CFSTR("%s"), class_getName(self))); }
- (id)_copyDescription { id d = objc_msgSend(self, sel_registerName("description")); return d ? (id)CFRetain(d) : nil; }
+ (id)_copyDescription { id d = objc_msgSend(self, sel_registerName("description")); return d ? (id)CFRetain(d) : nil; }
- (id)methodSignatureForSelector:(SEL)sel { return pear_signature(object_getClass(self), sel, YES); }
+ (id)methodSignatureForSelector:(SEL)sel { return pear_signature(self, sel, NO); }
+ (id)instanceMethodSignatureForSelector:(SEL)sel { return pear_signature(self, sel, YES); }
- (void)doesNotRecognizeSelector:(SEL)sel {
    Class c = object_getClass(self);
    pear_unrecognized("-", c ? class_getName(c) : "(null class)", sel ? sel_getName(sel) : "(null selector)", self, "instance");
}
+ (void)doesNotRecognizeSelector:(SEL)sel {
    pear_unrecognized("+", self ? class_getName(self) : "(null class)", sel ? sel_getName(sel) : "(null selector)", self, "class");
}
@end

@interface NSObject (NSKindOfAdditions)
@end
@implementation NSObject (NSKindOfAdditions)
- (BOOL)isNSCFConstantString__ { return NO; }
- (BOOL)isNSDate__ { return NO; }
- (BOOL)isNSNumber__ { return NO; }
- (BOOL)isNSString__ { return NO; }
- (BOOL)isNSArray__ { return NO; }
- (BOOL)isNSData__ { return NO; }
- (BOOL)isNSDictionary__ { return NO; }
- (BOOL)isNSObject__ { return YES; }
- (BOOL)isNSOrderedSet__ { return NO; }
- (BOOL)isNSSet__ { return NO; }
- (BOOL)isNSTimeZone__ { return NO; }
- (BOOL)isNSURL__ { return NO; }
- (BOOL)isNSValue__ { return NO; }
@end

@interface NSObject (__NSCFType)
@end
@implementation NSObject (__NSCFType)
- (CFTypeID)_cfTypeID { return CFTypeGetTypeID(); }
@end
