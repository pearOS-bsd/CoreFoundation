// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// NSPort and NSMachPort as the macOS 26 CoreFoundation defines them: the classes (names, instance variables in this order, the methods that
// CoreFoundation itself implements) are read from the Objective-C metadata of Apple's CoreFoundation.  Foundation adds the rest (delegate, run loop
// scheduling, send, retain/release) in categories of these classes and subclasses them; its images and others (SecurityFoundation's SFMachPort) need
// the classes to exist (the protocol conformances come with Foundation's categories) with this layout.  NOT done: -_increaseRetainCountWithLock:, -_decreaseRetainCountAndMaybeDeallocWithLock:andPerformWhenZero:
// (the behaviour is not decompiled yet; calling them is an unrecognized selector, not a made-up answer).
#import <objc/NSObject.h>
#include <stdint.h>

__attribute__((visibility("default")))
@interface NSPort : NSObject {
    @public
    char _valid;
    unsigned long _reservedSpaceLength;
}
- (BOOL)isValid;
- (unsigned long)reservedSpaceLength;
@end

@implementation NSPort
- (BOOL)isValid { return _valid; }
- (unsigned long)reservedSpaceLength { return _reservedSpaceLength; }
@end

__attribute__((visibility("default")))
@interface NSMachPort : NSPort {
    @public
    id _delegate;
    unsigned long _flags;
    unsigned long _retainCount;
    unsigned int _machPort;
}
- (id)_delegate;
- (unsigned long)_flags;
- (unsigned long)_retainCount;
- (void)_setDelegate:(id)d;
- (void)_setFlags:(unsigned long)f;
- (void)_setMachPort:(unsigned int)p;
- (unsigned int)_machPort;
- (unsigned int)machPort;
@end

@implementation NSMachPort
- (id)_delegate { return _delegate; }
- (unsigned long)_flags { return _flags; }
- (unsigned long)_retainCount { return _retainCount; }
- (void)_setDelegate:(id)d { _delegate = d; }
- (void)_setFlags:(unsigned long)f { _flags = f; }
- (void)_setMachPort:(unsigned int)p { _machPort = p; }
- (unsigned int)_machPort { return _machPort; }
- (unsigned int)machPort { return _machPort; }
@end
