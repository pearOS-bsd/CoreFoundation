// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// The Foundation types CoreFoundation's bridge uses, for the build on the Mac paths (tools/build.py --apple-branches): there the objc headers are the
// real ones (open SDK) and nothing declares these.  The Linux build gets them from compat/framework/objc/objc.h.
#pragma once
#include <objc/objc.h>
#include <objc/NSObject.h>
typedef unsigned long NSUInteger;
typedef long NSInteger;
typedef struct _NSRange { NSUInteger location; NSUInteger length; } NSRange;
static inline NSRange NSMakeRange(NSUInteger loc, NSUInteger len) { NSRange r = {loc, len}; return r; }
typedef unsigned short unichar;
typedef NSUInteger NSCalendarUnit;
typedef NSUInteger NSStringCompareOptions;
typedef NSInteger NSTimeZoneNameStyle;
#if defined(__OBJC__) && !defined(REEF_NSCLASSES)
@interface NSException : NSObject
@property (readonly, copy) id name;
@property (readonly, copy) id reason;
@property (readonly, copy) id userInfo;
@end
#endif
