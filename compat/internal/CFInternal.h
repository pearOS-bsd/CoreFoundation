// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause
//
// Reconstructed from the published binary.
// CFInternal.h of CoreFoundation 6.0 with the Objective-C dispatch of the Mac build: a CF call on an object that is not a CF object of its type
// (tagged pointer, or an isa other than the one registered for the type) is sent as a message to the Objective-C object.
#pragma once
#include_next "CFInternal.h"

#ifndef __kCFAllocatorTypeID_CONST
#define __kCFAllocatorTypeID_CONST _kCFRuntimeIDCFAllocator
#endif
#if DEPLOYMENT_RUNTIME_OBJC
extern uintptr_t _CFAutoreleasePoolPush(void);
extern void _CFAutoreleasePoolPop(uintptr_t pool);
#endif

#if DEPLOYMENT_RUNTIME_OBJC
#ifdef __OBJC__
#include <Foundation/NSDispatch.h>
#endif

extern int __CFConstantStringClassReference[];
// pearOS: the dictionaries and arrays of CF objects have the classes __NSDictionaryI/M and __NSArrayI/M, as on macOS (CFReefMisc.c)
extern __attribute__((visibility("hidden"))) uintptr_t __CFPearConcreteClass[2][3];   // [array][immutable, mutable, one element]
CF_PRIVATE void __CFPearSetSingleObjectClass(CFTypeRef cf, int array);
CF_PRIVATE CFTypeRef __CFPearEmptyArray(void);
CF_PRIVATE CFTypeRef __CFPearEmptyDictionary(void);
CF_PRIVATE CFTypeRef __CFPearTaggedDate(CFAbsoluteTime at);
CF_PRIVATE void __CFPearSetDateClass(CFTypeRef cf);
extern __attribute__((visibility("hidden"))) uintptr_t __CFPearDateClass;   // __NSDate: a date that is an object
CF_PRIVATE Boolean __CFPearUsesDefaultAllocator(CFAllocatorRef allocator);
CF_PRIVATE void __CFPearSetConcreteClass(CFTypeRef cf, int array, Boolean mutable);
CF_INLINE int __CFPearIsConcreteClass(CFTypeID typeID, uintptr_t isa) {
    if (typeID == _kCFRuntimeIDCFDate) return isa == __CFPearDateClass;
    if (typeID != _kCFRuntimeIDCFDictionary && typeID != _kCFRuntimeIDCFArray) return 0;
    int array = typeID == _kCFRuntimeIDCFArray;
    return isa == __CFPearConcreteClass[array][0] || isa == __CFPearConcreteClass[array][1] || isa == __CFPearConcreteClass[array][2];
}

CF_INLINE int __CFIsObjC(CFTypeID typeID, const void *obj) {
    if ((uintptr_t)obj & 1) return 1;
    uintptr_t isa = (uintptr_t)((CFRuntimeBase *)obj)->_cfisa;
    if (isa == 0 || isa == __CFISAForTypeID(typeID) || __CFPearIsConcreteClass(typeID, isa)) return 0;
    if (typeID == _kCFRuntimeIDCFString && isa == (uintptr_t)__CFConstantStringClassReference) return 0;
    return 1;
}

#undef CF_IS_OBJC
#undef CF_OBJC_FUNCDISPATCHV
#undef CF_OBJC_RETAINED_FUNCDISPATCHV
#undef CF_OBJC_CALLV
#define CF_IS_OBJC(typeID, obj) __CFIsObjC(typeID, (const void *)(obj))
#ifdef __OBJC__
#define CF_OBJC_FUNCDISPATCHV(typeID, rettype, obj, ...) do { \
    if (__builtin_expect(CF_IS_OBJC(typeID, obj), 0)) { return (rettype)[(id)(obj) __VA_ARGS__]; } \
} while (0)
#define CF_OBJC_RETAINED_FUNCDISPATCHV(typeID, rettype, obj, ...) do { \
    if (__builtin_expect(CF_IS_OBJC(typeID, obj), 0)) { return (rettype)[(id)(obj) __VA_ARGS__]; } \
} while (0)
#define CF_OBJC_CALLV(obj, ...) ([(id)(obj) __VA_ARGS__])
#endif
#endif
