// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Private methods of Apple's CoreFoundation classes that Apple's frameworks send: the list is the selectors in the selector
// references of AppKit, Foundation, CoreUI and the rest that no class of ours answered.  Behaviour as macOS 26.7.2
// (tests/parity/spi10.m).
#include "CFPearCollections.h"
#include <stdio.h>

typedef signed char PearBOOL;
typedef struct { unsigned long state; id *itemsPtr; unsigned long *mutationsPtr; unsigned long extra[5]; } NSFastEnumerationState;
extern void objc_enumerationMutation(id);
@interface NSException : NSObject @end
@interface NSString : NSObject @end
@interface NSInputStream : NSObject @end
@interface NSOutputStream : NSObject @end
@interface NSMutableCharacterSet : NSObject @end
@interface NSDate : NSObject @end
@interface NSData : NSObject @end
@interface NSURL : NSObject @end
@interface NSLocale : NSObject @end
#define SEND(type, obj, name) (((type (*)(id, SEL))objc_msgSend)((obj), sel_registerName(name)))

// ---------------------------------------------------------------- redacted descriptions, unarchived exceptions

@interface NSException (PearRedacted) @end
@implementation NSException (PearRedacted)
- (id)redactedDescription { return SEND(id, self, "description"); }
- (PearBOOL)_isUnarchived { return 0; }	// macOS 26.7.2 answers NO after _markAsUnarchived too, for an exception made here
- (void)_markAsUnarchived {}
@end

@interface __NSCFConstantString : NSString @end
@interface __NSCFConstantString (PearRedacted) @end
@implementation __NSCFConstantString (PearRedacted)
- (id)redactedDescription { return self; }
@end

// ---------------------------------------------------------------- CF streams as NSStream (Foundation's run loop code)

@interface __NSCFInputStream : NSInputStream @end
@interface __NSCFOutputStream : NSOutputStream @end

@interface __NSCFInputStream (PearFoundation) @end
@implementation __NSCFInputStream (PearFoundation)
- (void)_scheduleInCFRunLoop:(CFRunLoopRef)loop forMode:(CFStringRef)mode { CFReadStreamScheduleWithRunLoop((CFReadStreamRef)self, loop, mode); }
- (void)_unscheduleFromCFRunLoop:(CFRunLoopRef)loop forMode:(CFStringRef)mode { CFReadStreamUnscheduleFromRunLoop((CFReadStreamRef)self, loop, mode); }
- (PearBOOL)_setCFClientFlags:(CFOptionFlags)flags callback:(CFReadStreamClientCallBack)callback context:(CFStreamClientContext *)context {
    return CFReadStreamSetClient((CFReadStreamRef)self, flags, callback, context);
}
@end

@interface __NSCFOutputStream (PearFoundation) @end
@implementation __NSCFOutputStream (PearFoundation)
- (void)_scheduleInCFRunLoop:(CFRunLoopRef)loop forMode:(CFStringRef)mode { CFWriteStreamScheduleWithRunLoop((CFWriteStreamRef)self, loop, mode); }
- (void)_unscheduleFromCFRunLoop:(CFRunLoopRef)loop forMode:(CFStringRef)mode { CFWriteStreamUnscheduleFromRunLoop((CFWriteStreamRef)self, loop, mode); }
- (PearBOOL)_setCFClientFlags:(CFOptionFlags)flags callback:(CFWriteStreamClientCallBack)callback context:(CFStreamClientContext *)context {
    return CFWriteStreamSetClient((CFWriteStreamRef)self, flags, callback, context);
}
@end

// an optimisation of the representation of Apple's sets; ours have one representation
@interface NSMutableCharacterSet (PearRepresentation) @end
@implementation NSMutableCharacterSet (PearRepresentation)
- (void)makeCharacterSetFast {}
- (void)makeCharacterSetCompact {}
@end

// ---------------------------------------------------------------- dates from "YYYY-MM-DD HH:MM:SS +HHMM"

@interface NSDate (PearStrings)
- (id)initWithString:(NSString *)text;
- (id)initWithTimeIntervalSinceReferenceDate:(double)interval;
@end
@implementation NSDate (PearStrings)
- (id)initWithString:(NSString *)text {
    int year, month, day, hour, minute, second, zoneHours, zoneMinutes, used = 0;
    char separator, sign;
    const char *s = SEND(const char *, (id)text, "UTF8String");
    if (!s || sscanf(s, "%4d-%2d-%2d%c%2d:%2d:%2d %c%2d%2d%n", &year, &month, &day, &separator, &hour, &minute, &second, &sign, &zoneHours,
            &zoneMinutes, &used) != 10 || s[used] || (sign != '+' && sign != '-') || month < 1) {
        SEND(void, self, "release");
        return nil;
    }
    // days since 1970-01-01 of the proleptic Gregorian calendar; a month past 12 runs into the next year, as on macOS
    long y = year + (month - 1) / 12, m = (month - 1) % 12 + 1;
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    long days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    double seconds = days * 86400.0 + hour * 3600 + minute * 60 + second - (sign == '-' ? -1 : 1) * (zoneHours * 3600 + zoneMinutes * 60);
    return [self initWithTimeIntervalSinceReferenceDate:seconds - kCFAbsoluteTimeIntervalSince1970];
}
+ (id)dateWithString:(NSString *)text { return SEND(id, [SEND(id, (id)self, "alloc") initWithString:text], "autorelease"); }
@end

// ---------------------------------------------------------------- the enumerator over a fast enumeration

@interface __NSFastEnumerationEnumerator : NSEnumerator {
    @public
    id _obj; id _origObj; unsigned long _index, _count, _mut; id _objects[16];
    NSFastEnumerationState _state;
}
@end

@interface __NSFastEnumerationEnumerator (PearEnumeration) @end
@implementation __NSFastEnumerationEnumerator (PearEnumeration)
- (id)initWithObject:(id)object {
    if ((self = [super init])) {
        _obj = [object retain];
        _origObj = _obj;
    }
    return self;
}
- (void)dealloc {
    [_origObj release];
    [super dealloc];
}
- (id)nextObject {
    if (!_obj) return nil;
    if (_index >= _count) {
        BOOL first = !_state.state;
        _count = [_obj countByEnumeratingWithState:&_state objects:_objects count:16];
        _index = 0;
        if (first && _state.mutationsPtr) _mut = *_state.mutationsPtr;
        if (!_count) {
            _obj = nil;
            return nil;
        }
    }
    if (_state.mutationsPtr && *_state.mutationsPtr != _mut) objc_enumerationMutation(_origObj);
    return _state.itemsPtr[_index++];
}
@end

// ---------------------------------------------------------------- URL resolve flags

// The flags are a "/.resolve/<flags>/" prefix of the path, which the XNU name lookup reads.  Ours does not have that in the
// kernel, so a URL is not given the prefix.
@interface NSURL (PearResolveFlags) @end
@implementation NSURL (PearResolveFlags)
- (unsigned int)_resolveFlags {
    unsigned int flags = 0;
    CFStringRef path = CFURLCopyFileSystemPath((CFURLRef)self, kCFURLPOSIXPathStyle);
    char text[64] = "";
    if (path) {
        CFStringGetBytes(path, CFRangeMake(0, CFStringGetLength(path) < 32 ? CFStringGetLength(path) : 32), kCFStringEncodingUTF8, '?', false,
            (UInt8 *)text, sizeof text - 1, NULL);
        CFRelease(path);
    }
    sscanf(text, "/.resolve/%u/", &flags);
    return flags;
}
- (id)_URLByInsertingResolveFlags:(unsigned int)flags { return self; }
- (id)_URLByRemovingResolveFlags { return self; }
@end

@interface NSLocale (PearPreferences) @end
@implementation NSLocale (PearPreferences)
- (id)_prefForKey:(NSString *)key {
    return [(id)CFPreferencesCopyAppValue((CFStringRef)key, kCFPreferencesCurrentApplication) autorelease];
}
@end

// ---------------------------------------------------------------- CF character sets as NSCharacterSet

// Apple's class answers these itself; Foundation's abstract class raises for the first one.
@interface __NSCFCharacterSet : NSObject @end
@interface __NSCFCharacterSet (PearFoundation) @end
@implementation __NSCFCharacterSet (PearFoundation)
- (id)mutableCopyWithZone:(struct _NSZone *)zone { return (id)(void *)CFCharacterSetCreateMutableCopy(NULL, (CFCharacterSetRef)(void *)self); }
- (PearBOOL)isSupersetOfSet:(id)other { return CFCharacterSetIsSupersetOfSet((CFCharacterSetRef)(void *)self, (CFCharacterSetRef)(void *)other); }
- (id)bitmapRepresentation { return SEND(id, (id)(void *)CFCharacterSetCreateBitmapRepresentation(NULL, (CFCharacterSetRef)(void *)self), "autorelease"); }
@end

// ---------------------------------------------------------------- constant data and dates

// Objects the compiler puts in a program's constant data (CoreText has its character set bitmaps as these): never counted or freed.
#define PEAR_CONSTANT_OBJECT \
    - (id)retain { return self; } \
    - (oneway void)release {} \
    - (id)autorelease { return self; } \
    - (unsigned long)retainCount { return ~0UL; } \
    - (id)copy { return self; } \
    - (id)copyWithZone:(struct _NSZone *)zone { return self; }

@interface NSConstantData : NSData { @public unsigned long _length; const void *_bytes; } @end
@interface NSConstantData (PearConstant) @end
@implementation NSConstantData (PearConstant)
PEAR_CONSTANT_OBJECT
- (unsigned long)length { return _length; }
- (const void *)bytes { return _bytes; }
- (PearBOOL)_isCompact { return 1; }
@end

@interface NSConstantDate : NSDate { @public double _ti; } @end
@interface NSConstantDate (PearConstant) @end
@implementation NSConstantDate (PearConstant)
PEAR_CONSTANT_OBJECT
- (double)timeIntervalSinceReferenceDate { return _ti; }
@end

// ---------------------------------------------------------------- zombies

// Foundation's NSDeallocateObject copies this class for a freed object when NSZombieEnabled is set; without it, it crashes there.
__attribute__((objc_root_class)) @interface _NSZombie_ { Class isa; } @end
@implementation _NSZombie_
+ (void)initialize {}
@end
