// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The methods of NSDate that Apple's CoreFoundation defines, on the primitive -timeIntervalSinceReferenceDate (so Foundation's
// Swift dates work too).  An -init... of exactly NSDate answers a CFDate (Apple: __NSDate / tagged dates).  Also the small missing
// methods of NSNull.
#include "CFPearCollections.h"
#include <math.h>

#define EPOCH1970 978307200.0	// kCFAbsoluteTimeIntervalSince1970

@interface NSDate : NSObject
- (double)timeIntervalSinceReferenceDate;
- (long)compare:(id)other;
@end

extern Class object_getClass(id);

static CFDateRef dateOf(double t) { return CFDateCreate(kCFAllocatorDefault, t); }

static BOOL sameUnit(id a, id b, unsigned long unit) {
    CFCalendarRef calendar = CFCalendarCopyCurrent();
    CFDateRef x = dateOf([(NSDate *)a timeIntervalSinceReferenceDate]), y = dateOf([(NSDate *)b timeIntervalSinceReferenceDate]);
    CFAbsoluteTime startX = 0, startY = 0;
    Boolean ok = CFCalendarGetTimeRangeOfUnit(calendar, (CFCalendarUnit)unit, CFDateGetAbsoluteTime(x), &startX, NULL) &&
                 CFCalendarGetTimeRangeOfUnit(calendar, (CFCalendarUnit)unit, CFDateGetAbsoluteTime(y), &startY, NULL);
    CFRelease(x);
    CFRelease(y);
    CFRelease(calendar);
    return ok && startX == startY;
}

@implementation NSDate (PearCF)
+ (double)timeIntervalSinceReferenceDate { return CFAbsoluteTimeGetCurrent(); }
+ (id)date { return [[[self alloc] initWithTimeIntervalSinceReferenceDate:CFAbsoluteTimeGetCurrent()] autorelease]; }
+ (id)now { return [self date]; }
+ (id)dateWithTimeIntervalSinceReferenceDate:(double)t { return [[[self alloc] initWithTimeIntervalSinceReferenceDate:t] autorelease]; }
+ (id)dateWithTimeIntervalSinceNow:(double)t { return [self dateWithTimeIntervalSinceReferenceDate:CFAbsoluteTimeGetCurrent() + t]; }
+ (id)dateWithTimeIntervalSince1970:(double)t { return [self dateWithTimeIntervalSinceReferenceDate:t - EPOCH1970]; }
+ (id)dateWithTimeInterval:(double)t sinceDate:(id)date { return [self dateWithTimeIntervalSinceReferenceDate:[(NSDate *)date timeIntervalSinceReferenceDate] + t]; }
+ (id)dateWithDate:(id)date { return [self dateWithTimeIntervalSinceReferenceDate:[(NSDate *)date timeIntervalSinceReferenceDate]]; }
+ (id)distantPast { static id d; if (!d) d = (id)dateOf(-63114076800.0); return d; }
+ (id)distantFuture { static id d; if (!d) d = (id)dateOf(63113904000.0); return d; }
+ (BOOL)supportsSecureCoding { return 1; }

- (id)init { return [self initWithTimeIntervalSinceReferenceDate:CFAbsoluteTimeGetCurrent()]; }
- (id)initWithTimeIntervalSinceReferenceDate:(double)t {
    if (object_getClass(self) != objc_getClass("NSDate")) return self;
    [self release];
    return (id)dateOf(t);
}
- (id)initWithTimeIntervalSinceNow:(double)t { return [self initWithTimeIntervalSinceReferenceDate:CFAbsoluteTimeGetCurrent() + t]; }
- (id)initWithTimeIntervalSince1970:(double)t { return [self initWithTimeIntervalSinceReferenceDate:t - EPOCH1970]; }
- (id)initWithTimeInterval:(double)t sinceDate:(id)date { return [self initWithTimeIntervalSinceReferenceDate:[(NSDate *)date timeIntervalSinceReferenceDate] + t]; }
- (id)initWithDate:(id)date { return [self initWithTimeIntervalSinceReferenceDate:[(NSDate *)date timeIntervalSinceReferenceDate]]; }
- (BOOL)isNSDate__ { return 1; }
- (double)timeIntervalSince1970 { return [self timeIntervalSinceReferenceDate] + EPOCH1970; }
- (double)timeIntervalSinceNow { return [self timeIntervalSinceReferenceDate] - CFAbsoluteTimeGetCurrent(); }
- (id)dateByAddingTimeInterval:(double)t { return [[self class] dateWithTimeIntervalSinceReferenceDate:[self timeIntervalSinceReferenceDate] + t]; }
- (id)addTimeInterval:(double)t { return [self dateByAddingTimeInterval:t]; }
- (BOOL)isEqualToDate:(id)other { return other && [self timeIntervalSinceReferenceDate] == [(NSDate *)other timeIntervalSinceReferenceDate]; }
- (id)earlierDate:(id)other { return [self timeIntervalSinceReferenceDate] <= [(NSDate *)other timeIntervalSinceReferenceDate] ? (id)self : other; }
- (id)laterDate:(id)other { return [self timeIntervalSinceReferenceDate] >= [(NSDate *)other timeIntervalSinceReferenceDate] ? (id)self : other; }
- (long)compare:(id)other toUnitGranularity:(unsigned long)unit { return sameUnit(self, other, unit) ? 0 : [self compare:other]; }
- (BOOL)isEqual:(id)other toUnitGranularity:(unsigned long)unit { return sameUnit(self, other, unit); }
- (BOOL)isInSameDayAsDate:(id)other { return sameUnit(self, other, kCFCalendarUnitDay); }
- (BOOL)isInToday { return sameUnit(self, [NSDate date], kCFCalendarUnitDay); }
- (BOOL)isInTomorrow { return sameUnit(self, [NSDate dateWithTimeIntervalSinceNow:86400], kCFCalendarUnitDay); }
- (BOOL)isInYesterday { return sameUnit(self, [NSDate dateWithTimeIntervalSinceNow:-86400], kCFCalendarUnitDay); }

// "2001-01-01 00:00:00 +0000": UTC
- (id)description {
    double t = [self timeIntervalSinceReferenceDate];
    CFTimeZoneRef utc = CFTimeZoneCreateWithTimeIntervalFromGMT(NULL, 0);
    CFGregorianDate g = CFAbsoluteTimeGetGregorianDate(floor(t), utc);
    CFRelease(utc);
    return AUTO(CFStringCreateWithFormat(NULL, NULL, CFSTR("%04d-%02d-%02d %02d:%02d:%02d +0000"), (int)g.year, g.month, g.day, g.hour, g.minute, (int)g.second));
}
- (id)descriptionWithLocale:(id)locale {
    if (!locale) return [self description];
    CFDateFormatterRef f = CFDateFormatterCreate(NULL, (CFLocaleRef)(const void *)locale, kCFDateFormatterFullStyle, kCFDateFormatterLongStyle);
    CFStringRef s = CFDateFormatterCreateStringWithAbsoluteTime(NULL, f, [self timeIntervalSinceReferenceDate]);
    CFRelease(f);
    return AUTO(s);
}
@end

@interface NSDate (PearProtocols)
@end

@interface NSNull : NSObject
@end
@implementation NSNull (PearCF)
+ (BOOL)supportsSecureCoding { return 1; }
- (id)copyWithZone:(void *)zone { return self; }
@end
