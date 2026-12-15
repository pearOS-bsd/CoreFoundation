// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// Build on the Mac paths (tools/build.py --apple-branches): the availability annotations of the open headers that nothing open defines are empty.
#pragma once
#define OS_OBJECT_USE_OBJC 0	// CFRunLoop.c declares os_release as a function
#define NS_RETURNS_RETAINED __attribute__((ns_returns_retained))
#include <Availability.h>
#undef __API_AVAILABLE
#define __API_AVAILABLE(...)
#undef __API_UNAVAILABLE
#define __API_UNAVAILABLE(...)
#undef __API_DEPRECATED
#define __API_DEPRECATED(...)
#undef __API_DEPRECATED_WITH_REPLACEMENT
#define __API_DEPRECATED_WITH_REPLACEMENT(...)
#undef __OSX_DEPRECATED
#define __OSX_DEPRECATED(...)
#undef __OSX_AVAILABLE
#define __OSX_AVAILABLE(...)
#define DYLD_DRIVERKIT_UNAVAILABLE
#define DYLD_EXCLAVEKIT_UNAVAILABLE

// The static objects of the library (the allocators, the booleans, the numbers) are objects of the Objective-C classes of NSClasses.m, as on the Mac;
// the others (NSNull, a class of Foundation) are given theirs when the library is initialized (__CFBridgeInitialize).  ForFoundationOnly.h, included before
// this file, defines the references as NULL for a library without Objective-C.
#if DEPLOYMENT_RUNTIME_OBJC
extern char OBJC_CLASS_$___NSCFType, OBJC_CLASS_$___NSCFBoolean, OBJC_CLASS_$___NSCFNumber;
#undef STATIC_CLASS_REF
#undef DECLARE_STATIC_CLASS_REF
#define STATIC_CLASS_REF_CLASS___NSCFType (&OBJC_CLASS_$___NSCFType)
#define STATIC_CLASS_REF_CLASS___NSCFBoolean (&OBJC_CLASS_$___NSCFBoolean)
#define STATIC_CLASS_REF_CLASS___NSCFNumber (&OBJC_CLASS_$___NSCFNumber)
#define STATIC_CLASS_REF_CLASS_NSNull NULL
#define STATIC_CLASS_REF_CLASS_NSMutableData NULL
#define STATIC_CLASS_REF_PASTE(x, y) x ## y
#define STATIC_CLASS_REF_EXPAND(CLASSNAME) STATIC_CLASS_REF_PASTE(STATIC_CLASS_REF_CLASS_, CLASSNAME)
#define STATIC_CLASS_REF(CLASSNAME) STATIC_CLASS_REF_EXPAND(CLASSNAME)
#define DECLARE_STATIC_CLASS_REF(...)
#endif

