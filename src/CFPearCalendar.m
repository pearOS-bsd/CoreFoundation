// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// NSCalendar and NSDateComponents as Apple's CoreFoundation names them, over CFCalendar and CFDateComponents of the 6.0 base.
// On macOS 26 the objects behind these class methods are Foundation's Swift ones (+currentCalendar sends +_current); ours are CF
// calendars, so the CF functions and the methods work on the same object.  Behaviour compared with macOS 26 by tests/parity/classes.m.
#include "CFPearCollections.h"
#include <math.h>
#include <CoreFoundation/CFCalendar.h>
#include "CFDateComponents.h"
#include "CFCalendar_Internal.h"

typedef unsigned long Units;
typedef struct { CFTimeInterval onsetTime, ceaseTime; CFIndex start, end; } WeekendRange;
extern Boolean _CFCalendarIsDateInWeekend(CFCalendarRef, CFDateRef);
extern void _CFCalendarEnumerateDates(CFCalendarRef, CFDateRef, CFDateComponentsRef, CFOptionFlags, void (^)(CFDateRef, Boolean, Boolean *));
extern CFDateRef _CFCalendarCreateDateByAddingDateComponentsToDate(CFAllocatorRef, CFCalendarRef, CFDateComponentsRef, CFDateRef, CFOptionFlags);
extern CFStringRef _CFDateComponentsCopyDescriptionInner(CFDateComponentsRef);
extern CFCalendarRef _CFCalendarGetAutoupdatingCurrent(void);
extern Class object_getClass(id);

#define UNSET CFDateComponentUndefined
#define CAL ((CFCalendarRef)self)
#define CFD(d) ((CFDateRef)(d))

@interface NSDate : NSObject
+ (id)dateWithTimeIntervalSinceReferenceDate:(double)t;
- (double)timeIntervalSinceReferenceDate;
@end

@interface NSCalendar : NSObject
@end

__attribute__((visibility("default"))) @interface NSDateComponents : NSObject {
    @public
    CFDateComponentsRef _dc;
    CFIndex _dayOfYear;
}
@end

static CFDateRef newDate(double t) { return CFDateCreate(NULL, t); }
static id dateAt(double t) { return AUTO(newDate(t)); }
static double timeOf(id d) { return [(NSDate *)d timeIntervalSinceReferenceDate]; }
static CFDateComponentsRef componentsOf(id c) { return c ? ((NSDateComponents *)c)->_dc : NULL; }

static id wrapComponents(CFDateComponentsRef taken) {
    NSDateComponents *c = [[NSDateComponents alloc] init];
    CFRelease(c->_dc);
    c->_dc = taken;
    return AUTO(c);
}

#define FIELD(get, set, unit) \
    - (long)get { return CFDateComponentsGetValue(_dc, (CFCalendarUnit)(unit)); } \
    - (void)set:(long)v { CFDateComponentsSetValue(_dc, (CFCalendarUnit)(unit), v); }

@implementation NSDateComponents
+ (BOOL)supportsSecureCoding { return 1; }
- (id)init {
    _dc = CFDateComponentsCreate(NULL);
    _dayOfYear = UNSET;
    return self;
}
- (void)dealloc {
    if (_dc) CFRelease(_dc);
    [super dealloc];
}
FIELD(era, setEra, kCFCalendarUnitEra)
FIELD(year, setYear, kCFCalendarUnitYear)
FIELD(month, setMonth, kCFCalendarUnitMonth)
FIELD(day, setDay, kCFCalendarUnitDay)
FIELD(hour, setHour, kCFCalendarUnitHour)
FIELD(minute, setMinute, kCFCalendarUnitMinute)
FIELD(second, setSecond, kCFCalendarUnitSecond)
FIELD(nanosecond, setNanosecond, kCFCalendarUnitNanosecond)
FIELD(week, setWeek, kCFCalendarUnitWeek)
FIELD(weekday, setWeekday, kCFCalendarUnitWeekday)
FIELD(weekdayOrdinal, setWeekdayOrdinal, kCFCalendarUnitWeekdayOrdinal)
FIELD(quarter, setQuarter, kCFCalendarUnitQuarter)
FIELD(weekOfMonth, setWeekOfMonth, kCFCalendarUnitWeekOfMonth)
FIELD(weekOfYear, setWeekOfYear, kCFCalendarUnitWeekOfYear)
FIELD(yearForWeekOfYear, setYearForWeekOfYear, kCFCalendarUnitYearForWeekOfYear)
- (long)dayOfYear { return _dayOfYear; }
- (void)setDayOfYear:(long)v { _dayOfYear = v; }
- (BOOL)isLeapMonth { return CFDateComponentsIsLeapMonth(_dc); }
- (void)setLeapMonth:(BOOL)v { CFDateComponentsSetValue(_dc, (CFCalendarUnit)kCFCalendarUnitLeapMonth, v ? 1 : 0); }
- (BOOL)isLeapMonthSet { return CFDateComponentsIsLeapMonthSet(_dc); }
- (BOOL)isRepeatedDay { return 0; }
- (void)setRepeatedDay:(BOOL)v { }
- (BOOL)isRepeatedDaySet { return 0; }
- (id)calendar { return AUTO(CFDateComponentsCopyCalendar(_dc)); }
- (void)setCalendar:(id)c { CFDateComponentsSetCalendar(_dc, (CFCalendarRef)(const void *)c); }
- (id)timeZone { return AUTO(CFDateComponentsCopyTimeZone(_dc)); }
- (void)setTimeZone:(id)z { CFDateComponentsSetTimeZone(_dc, (CFTimeZoneRef)(const void *)z); }
- (void)setValue:(long)v forComponent:(Units)u {
    if (u == (1UL << 16)) { _dayOfYear = v; return; }
    CFDateComponentsSetValue(_dc, (CFCalendarUnit)u, v);
}
- (long)valueForComponent:(Units)u {
    if (u == (1UL << 16)) return _dayOfYear;
    return CFDateComponentsGetValue(_dc, (CFCalendarUnit)u);
}
- (id)date {
    CFCalendarRef c = CFDateComponentsCopyCalendar(_dc);
    if (!c) return nil;
    CFDateRef d = CFCalendarCreateDateFromComponents(NULL, c, _dc);
    CFRelease(c);
    return AUTO(d);
}
- (BOOL)isValidDate { return CFDateComponentsIsValidDate(_dc); }
- (BOOL)isValidDateInCalendar:(id)c { return CFDateComponentsIsValidDateInCalendar(_dc, (CFCalendarRef)(const void *)c); }
- (BOOL)isEqual:(id)o { return o == self || (o && [o isKindOfClass:[NSDateComponents class]] && CFEqual(_dc, componentsOf(o))); }
- (unsigned long)hash { return CFHash(_dc); }
- (id)copyWithZone:(void *)zone {
    NSDateComponents *c = [[NSDateComponents alloc] init];
    CFRelease(c->_dc);
    c->_dc = CFDateComponentsCreateCopy(NULL, _dc);
    c->_dayOfYear = _dayOfYear;
    return c;
}
- (id)description {
    CFStringRef inner = _CFDateComponentsCopyDescriptionInner(_dc);
    CFStringRef s = CFStringCreateWithFormat(NULL, NULL, CFSTR("<%s: %p> %@"), object_getClassName(self), self, inner);
    CFRelease(inner);
    return AUTO(s);
}
- (void)encodeWithCoder:(id)coder { }
- (id)initWithCoder:(id)coder { [self release]; return nil; }
@end

#pragma mark - NSCalendar

static id symbols(id self, CFStringRef key) {
    CFLocaleRef locale = CFCalendarCopyLocale(CAL);
    CFDateFormatterRef f = CFDateFormatterCreate(NULL, locale, kCFDateFormatterFullStyle, kCFDateFormatterFullStyle);
    CFDateFormatterSetProperty(f, kCFDateFormatterCalendar, CAL);
    CFTypeRef v = CFDateFormatterCopyProperty(f, key);
    CFRelease(f);
    CFRelease(locale);
    return AUTO(v);
}
#define SYMBOLS(name, key) - (id)name { return symbols(self, key); }

static NSRange nsRange(CFRange r) {
    if (r.location == kCFNotFound) return (NSRange){ NSNotFound, NSNotFound };
    return (NSRange){ (unsigned long)r.location, (unsigned long)r.length };
}

static BOOL rangeOf(CFCalendarRef cal, Units unit, double at, double *start, double *length) {
    CFAbsoluteTime s = 0;
    CFTimeInterval l = 0;
    if (!CFCalendarGetTimeRangeOfUnit(cal, (CFCalendarUnit)unit, at, &s, &l)) return 0;
    if (start) *start = s;
    if (length) *length = l;
    return 1;
}
static double startOfDay(CFCalendarRef cal, double at) {
    double s = at;
    rangeOf(cal, kCFCalendarUnitDay, at, &s, NULL);
    return s;
}
static BOOL inWeekend(CFCalendarRef cal, double at) {
    CFDateRef d = newDate(at);
    BOOL r = _CFCalendarIsDateInWeekend(cal, d);
    CFRelease(d);
    return r;
}
// the weekend (a run of whole weekend days) around a time in it
static void weekendAround(CFCalendarRef cal, double at, double *start, double *end) {
    double s = startOfDay(cal, at), e = s;
    for (int i = 0; i < 7 && inWeekend(cal, startOfDay(cal, s - 3600) + 43200); i++) s = startOfDay(cal, s - 3600);
    for (int i = 0; i < 7 && inWeekend(cal, e + 43200); i++) e = startOfDay(cal, e + 36 * 3600);
    *start = s;
    *end = e;
}

@implementation NSCalendar (PearCF)
+ (BOOL)supportsSecureCoding { return 1; }
+ (id)currentCalendar { return AUTO(CFCalendarCopyCurrent()); }
+ (id)autoupdatingCurrentCalendar { return (id)_CFCalendarGetAutoupdatingCurrent(); }
+ (id)calendarWithIdentifier:(id)identifier { return [[[self alloc] initWithCalendarIdentifier:identifier] autorelease]; }
- (id)init { return self; }
- (id)initWithCalendarIdentifier:(id)identifier {
    if (object_getClass(self) != objc_getClass("NSCalendar")) return self;
    [self release];
    return identifier ? (id)CFCalendarCreateWithIdentifier(NULL, (CFStringRef)(const void *)identifier) : nil;
}
- (void)encodeWithCoder:(id)coder { }
- (id)initWithCoder:(id)coder { [self release]; return nil; }
- (id)copyWithZone:(void *)zone {
    CFCalendarRef copy = CFCalendarCreateWithIdentifier(NULL, CFCalendarGetIdentifier(CAL));
    CFLocaleRef locale = CFCalendarCopyLocale(CAL);
    CFTimeZoneRef timeZone = CFCalendarCopyTimeZone(CAL);
    CFCalendarSetLocale(copy, locale);
    CFCalendarSetTimeZone(copy, timeZone);
    CFCalendarSetFirstWeekday(copy, CFCalendarGetFirstWeekday(CAL));
    CFCalendarSetMinimumDaysInFirstWeek(copy, CFCalendarGetMinimumDaysInFirstWeek(CAL));
    CFRelease(locale);
    CFRelease(timeZone);
    return (id)copy;
}

- (id)calendarIdentifier { return (id)CFCalendarGetIdentifier(CAL); }
- (id)locale { return AUTO(CFCalendarCopyLocale(CAL)); }
- (void)setLocale:(id)l { CFCalendarSetLocale(CAL, (CFLocaleRef)(const void *)l); }
- (id)timeZone { return AUTO(CFCalendarCopyTimeZone(CAL)); }
- (void)setTimeZone:(id)z { CFCalendarSetTimeZone(CAL, (CFTimeZoneRef)(const void *)z); }
- (unsigned long)firstWeekday { return CFCalendarGetFirstWeekday(CAL); }
- (void)setFirstWeekday:(unsigned long)w { CFCalendarSetFirstWeekday(CAL, w); }
- (unsigned long)minimumDaysInFirstWeek { return CFCalendarGetMinimumDaysInFirstWeek(CAL); }
- (void)setMinimumDaysInFirstWeek:(unsigned long)n { CFCalendarSetMinimumDaysInFirstWeek(CAL, n); }
- (id)gregorianStartDate { return AUTO(CFCalendarCopyGregorianStartDate(CAL)); }
- (void)setGregorianStartDate:(id)d { CFCalendarSetGregorianStartDate(CAL, CFD(d)); }

SYMBOLS(eraSymbols, kCFDateFormatterEraSymbols)
SYMBOLS(longEraSymbols, kCFDateFormatterLongEraSymbols)
SYMBOLS(monthSymbols, kCFDateFormatterMonthSymbols)
SYMBOLS(shortMonthSymbols, kCFDateFormatterShortMonthSymbols)
SYMBOLS(veryShortMonthSymbols, kCFDateFormatterVeryShortMonthSymbols)
SYMBOLS(standaloneMonthSymbols, kCFDateFormatterStandaloneMonthSymbols)
SYMBOLS(shortStandaloneMonthSymbols, kCFDateFormatterShortStandaloneMonthSymbols)
SYMBOLS(veryShortStandaloneMonthSymbols, kCFDateFormatterVeryShortStandaloneMonthSymbols)
SYMBOLS(weekdaySymbols, kCFDateFormatterWeekdaySymbols)
SYMBOLS(shortWeekdaySymbols, kCFDateFormatterShortWeekdaySymbols)
SYMBOLS(veryShortWeekdaySymbols, kCFDateFormatterVeryShortWeekdaySymbols)
SYMBOLS(standaloneWeekdaySymbols, kCFDateFormatterStandaloneWeekdaySymbols)
SYMBOLS(shortStandaloneWeekdaySymbols, kCFDateFormatterShortStandaloneWeekdaySymbols)
SYMBOLS(veryShortStandaloneWeekdaySymbols, kCFDateFormatterVeryShortStandaloneWeekdaySymbols)
SYMBOLS(quarterSymbols, kCFDateFormatterQuarterSymbols)
SYMBOLS(shortQuarterSymbols, kCFDateFormatterShortQuarterSymbols)
SYMBOLS(standaloneQuarterSymbols, kCFDateFormatterStandaloneQuarterSymbols)
SYMBOLS(shortStandaloneQuarterSymbols, kCFDateFormatterShortStandaloneQuarterSymbols)
SYMBOLS(AMSymbol, kCFDateFormatterAMSymbol)
SYMBOLS(PMSymbol, kCFDateFormatterPMSymbol)

// The two units ICU has no range for, and macOS's own numbers for the week-based year
- (NSRange)pearRangeOfUnit:(Units)u maximum:(BOOL)maximum {
    BOOL gregorian = CFEqual(CFCalendarGetIdentifier(CAL), kCFGregorianCalendar);
    if (u == kCFCalendarUnitWeekdayOrdinal && gregorian) return (NSRange){ 1, maximum ? 5 : 4 };
    if (u == kCFCalendarUnitYearForWeekOfYear && gregorian) return (NSRange){ 140742, maximum ? 3942 : 1 };
    return nsRange(maximum ? CFCalendarGetMaximumRangeOfUnit(CAL, (CFCalendarUnit)u) : CFCalendarGetMinimumRangeOfUnit(CAL, (CFCalendarUnit)u));
}
- (NSRange)minimumRangeOfUnit:(Units)u { return [(id)self pearRangeOfUnit:u maximum:0]; }
- (NSRange)maximumRangeOfUnit:(Units)u { return [(id)self pearRangeOfUnit:u maximum:1]; }
- (NSRange)rangeOfUnit:(Units)smaller inUnit:(Units)larger forDate:(id)d {
    return nsRange(CFCalendarGetRangeOfUnit(CAL, (CFCalendarUnit)smaller, (CFCalendarUnit)larger, timeOf(d)));
}
- (unsigned long)ordinalityOfUnit:(Units)smaller inUnit:(Units)larger forDate:(id)d {
    CFIndex r = CFCalendarGetOrdinalityOfUnit(CAL, (CFCalendarUnit)smaller, (CFCalendarUnit)larger, timeOf(d));
    return r == kCFNotFound ? NSNotFound : (unsigned long)r;
}
- (BOOL)rangeOfUnit:(Units)u startDate:(id *)start interval:(double *)length forDate:(id)d {
    double s;
    if (!d || !rangeOf(CAL, u, timeOf(d), &s, length)) return 0;
    if (start) *start = dateAt(s);
    return 1;
}

- (id)dateFromComponents:(id)c { return AUTO(CFCalendarCreateDateFromComponents(NULL, CAL, componentsOf(c))); }
- (id)components:(Units)units fromDate:(id)d {
    if (!d) return nil;
    CFDateRef date = newDate(timeOf(d));
    CFDateComponentsRef c = CFCalendarCreateDateComponentsFromDate(NULL, CAL, (CFCalendarUnit)units, date);
    CFRelease(date);
    // ICU has no quarter: the third of the year its month is in
    if (units & kCFCalendarUnitQuarter) {
        CFIndex month = CFDateComponentsGetValue(c, (CFCalendarUnit)kCFCalendarUnitMonth);
        if (month == UNSET) {
            CFDateRef again = newDate(timeOf(d));
            month = CFCalendarGetComponentFromDate(CAL, (CFCalendarUnit)kCFCalendarUnitMonth, again);
            CFRelease(again);
        }
        CFDateComponentsSetValue(c, (CFCalendarUnit)kCFCalendarUnitQuarter, (month - 1) / 3 + 1);
    }
    return wrapComponents(c);
}
- (long)component:(Units)unit fromDate:(id)d { return [(id)[self components:unit fromDate:d] valueForComponent:unit]; }
- (id)dateByAddingComponents:(id)c toDate:(id)d options:(Units)options {
    if (!c || !d) return nil;
    CFDateRef date = newDate(timeOf(d));
    CFDateRef r = _CFCalendarCreateDateByAddingDateComponentsToDate(NULL, CAL, componentsOf(c), date, options);
    CFRelease(date);
    return AUTO(r);
}
- (id)dateByAddingUnit:(Units)unit value:(long)v toDate:(id)d options:(Units)options {
    NSDateComponents *c = [[[NSDateComponents alloc] init] autorelease];
    [c setValue:v forComponent:unit];
    return [self dateByAddingComponents:c toDate:d options:options];
}
- (id)components:(Units)units fromDate:(id)from toDate:(id)to options:(Units)options {
    static const struct { Units unit; char letter; } order[] = {
        { kCFCalendarUnitEra, 'G' }, { kCFCalendarUnitYear, 'y' }, { kCFCalendarUnitQuarter, 'Q' }, { kCFCalendarUnitMonth, 'M' },
        { kCFCalendarUnitYearForWeekOfYear, 'Y' }, { kCFCalendarUnitWeek, '^' }, { kCFCalendarUnitWeekOfYear, 'w' }, { kCFCalendarUnitWeekOfMonth, 'W' },
        { kCFCalendarUnitDay, 'd' }, { kCFCalendarUnitWeekday, 'E' }, { kCFCalendarUnitWeekdayOrdinal, 'F' }, { kCFCalendarUnitHour, 'H' },
        { kCFCalendarUnitMinute, 'm' }, { kCFCalendarUnitSecond, 's' }, { kCFCalendarUnitNanosecond, '#' },
    };
    char letters[20];
    int values[20], *pointers[20], n = 0;
    Units used[20];
    for (unsigned i = 0; i < sizeof order / sizeof *order; i++)
        if (units & order[i].unit) {
            letters[n] = order[i].letter;
            used[n] = order[i].unit;
            values[n] = 0;
            pointers[n] = &values[n];
            n++;
        }
    letters[n] = 0;
    NSDateComponents *c = [[[NSDateComponents alloc] init] autorelease];
    if (_CFCalendarGetComponentDifferenceV(CAL, timeOf(from), timeOf(to), options, letters, pointers, n))
        for (int i = 0; i < n; i++) [c setValue:values[i] forComponent:used[i]];
    return c;
}
- (id)components:(Units)units fromDateComponents:(id)from toDateComponents:(id)to options:(Units)options {
    id a = [self dateFromComponents:from], b = [self dateFromComponents:to];
    return a && b ? [self components:units fromDate:a toDate:b options:options] : nil;
}
- (id)componentsInTimeZone:(id)zone fromDate:(id)d {
    CFTimeZoneRef old = CFCalendarCopyTimeZone(CAL);
    CFCalendarSetTimeZone(CAL, (CFTimeZoneRef)(const void *)zone);
    // every unit, the calendar and the time zone
    id c = [self components:0x7efe | kCFCalendarUnitNanosecond | kCFCalendarUnitCalendar | kCFCalendarUnitTimeZone fromDate:d];
    CFCalendarSetTimeZone(CAL, old);
    CFRelease(old);
    return c;
}

- (void)getEra:(long *)era year:(long *)year month:(long *)month day:(long *)day fromDate:(id)d {
    NSDateComponents *c = [self components:kCFCalendarUnitEra | kCFCalendarUnitYear | kCFCalendarUnitMonth | kCFCalendarUnitDay fromDate:d];
    if (era) *era = [c era];
    if (year) *year = [c year];
    if (month) *month = [c month];
    if (day) *day = [c day];
}
- (void)getEra:(long *)era yearForWeekOfYear:(long *)year weekOfYear:(long *)week weekday:(long *)weekday fromDate:(id)d {
    NSDateComponents *c = [self components:kCFCalendarUnitEra | kCFCalendarUnitYearForWeekOfYear | kCFCalendarUnitWeekOfYear | kCFCalendarUnitWeekday fromDate:d];
    if (era) *era = [c era];
    if (year) *year = [c yearForWeekOfYear];
    if (week) *week = [c weekOfYear];
    if (weekday) *weekday = [c weekday];
}
- (void)getHour:(long *)hour minute:(long *)minute second:(long *)second nanosecond:(long *)nanosecond fromDate:(id)d {
    NSDateComponents *c = [self components:kCFCalendarUnitHour | kCFCalendarUnitMinute | kCFCalendarUnitSecond | kCFCalendarUnitNanosecond fromDate:d];
    if (hour) *hour = [c hour];
    if (minute) *minute = [c minute];
    if (second) *second = [c second];
    if (nanosecond) *nanosecond = [c nanosecond];
}
- (id)dateWithEra:(long)era year:(long)year month:(long)month day:(long)day hour:(long)hour minute:(long)minute second:(long)second nanosecond:(long)nanosecond {
    NSDateComponents *c = [[[NSDateComponents alloc] init] autorelease];
    [c setEra:era]; [c setYear:year]; [c setMonth:month]; [c setDay:day];
    [c setHour:hour]; [c setMinute:minute]; [c setSecond:second]; [c setNanosecond:nanosecond];
    return [self dateFromComponents:c];
}
- (id)dateWithEra:(long)era yearForWeekOfYear:(long)year weekOfYear:(long)week weekday:(long)weekday hour:(long)hour minute:(long)minute second:(long)second nanosecond:(long)nanosecond {
    NSDateComponents *c = [[[NSDateComponents alloc] init] autorelease];
    [c setEra:era]; [c setYearForWeekOfYear:year]; [c setWeekOfYear:week]; [c setWeekday:weekday];
    [c setHour:hour]; [c setMinute:minute]; [c setSecond:second]; [c setNanosecond:nanosecond];
    return [self dateFromComponents:c];
}

- (long)compareDate:(id)a toDate:(id)b toUnitGranularity:(Units)unit {
    double x = timeOf(a), y = timeOf(b);
    if (unit == kCFCalendarUnitNanosecond) return x < y ? -1 : x > y ? 1 : 0;
    double sx = x, sy = y;
    if (rangeOf(CAL, unit, x, &sx, NULL) && rangeOf(CAL, unit, y, &sy, NULL) && sx == sy) return 0;
    return x < y ? -1 : x > y ? 1 : 0;
}
- (BOOL)isDate:(id)a equalToDate:(id)b toUnitGranularity:(Units)unit { return [self compareDate:a toDate:b toUnitGranularity:unit] == 0; }
- (BOOL)isDate:(id)a inSameDayAsDate:(id)b { return startOfDay(CAL, timeOf(a)) == startOfDay(CAL, timeOf(b)); }
- (BOOL)isDateInToday:(id)d { return startOfDay(CAL, timeOf(d)) == startOfDay(CAL, CFAbsoluteTimeGetCurrent()); }
- (BOOL)isDateInTomorrow:(id)d {
    double today = startOfDay(CAL, CFAbsoluteTimeGetCurrent());
    return startOfDay(CAL, timeOf(d)) == startOfDay(CAL, today + 36 * 3600);
}
- (BOOL)isDateInYesterday:(id)d { return startOfDay(CAL, timeOf(d)) == startOfDay(CAL, startOfDay(CAL, CFAbsoluteTimeGetCurrent()) - 3600); }
- (id)startOfDayForDate:(id)d { return dateAt(startOfDay(CAL, timeOf(d))); }

- (BOOL)isDateInWeekend:(id)d { return inWeekend(CAL, timeOf(d)); }
- (BOOL)rangeOfWeekendStartDate:(id *)start interval:(double *)length containingDate:(id)d {
    if (!inWeekend(CAL, timeOf(d))) return 0;
    double s, e;
    weekendAround(CAL, timeOf(d), &s, &e);
    if (start) *start = dateAt(s);
    if (length) *length = e - s;
    return 1;
}
- (BOOL)nextWeekendStartDate:(id *)start interval:(double *)length options:(Units)options afterDate:(id)d {
    BOOL back = (options & kCFCalendarSearchBackwards) != 0;
    double t = startOfDay(CAL, timeOf(d)), s, e;
    if (inWeekend(CAL, timeOf(d))) {	// leave the weekend the date is in
        weekendAround(CAL, timeOf(d), &s, &e);
        t = back ? s : e;
        if (back) t = startOfDay(CAL, t - 3600);
    }
    for (int i = 0; i < 15; i++) {
        if (inWeekend(CAL, t + 43200)) {
            weekendAround(CAL, t + 43200, &s, &e);
            if (start) *start = dateAt(s);
            if (length) *length = e - s;
            return 1;
        }
        t = startOfDay(CAL, back ? t - 3600 : t + 36 * 3600);
    }
    return 0;
}

- (void)enumerateDatesStartingAfterDate:(id)d matchingComponents:(id)c options:(Units)options usingBlock:(void (^)(id, BOOL, BOOL *))block {
    if (!d || !c || !block) return;
    CFDateRef date = newDate(timeOf(d));
    _CFCalendarEnumerateDates(CAL, date, componentsOf(c), options, ^(CFDateRef found, Boolean exact, Boolean *stop) {
        block((id)found, exact, (BOOL *)stop);
    });
    CFRelease(date);
}
- (id)nextDateAfterDate:(id)d matchingComponents:(id)c options:(Units)options {
    __block id result = nil;
    [self enumerateDatesStartingAfterDate:d matchingComponents:c options:options usingBlock:^(id found, BOOL exact, BOOL *stop) {
        result = [found retain];
        *stop = 1;
    }];
    return [result autorelease];
}
- (id)nextDateAfterDate:(id)d matchingHour:(long)hour minute:(long)minute second:(long)second options:(Units)options {
    NSDateComponents *c = [[[NSDateComponents alloc] init] autorelease];
    [c setHour:hour]; [c setMinute:minute]; [c setSecond:second];
    return [self nextDateAfterDate:d matchingComponents:c options:options];
}
- (id)nextDateAfterDate:(id)d matchingUnit:(Units)unit value:(long)v options:(Units)options {
    NSDateComponents *c = [[[NSDateComponents alloc] init] autorelease];
    [c setValue:v forComponent:unit];
    return [self nextDateAfterDate:d matchingComponents:c options:options];
}
- (id)dateBySettingUnit:(Units)unit value:(long)v ofDate:(id)d options:(Units)options {
    if ([self component:unit fromDate:d] == v) return d;
    return [self nextDateAfterDate:d matchingUnit:unit value:v options:options];
}
- (id)dateBySettingHour:(long)hour minute:(long)minute second:(long)second ofDate:(id)d options:(Units)options {
    // the first such time of the date's day
    return [self nextDateAfterDate:dateAt(startOfDay(CAL, timeOf(d)) - 0.5) matchingHour:hour minute:minute second:second options:options];
}
- (BOOL)date:(id)d matchesComponents:(id)c {
    if (!d || !c) return 0;
    // every component that is set has the date's value
    CFCalendarRef calendar = CAL;
    CFTimeZoneRef zone = CFDateComponentsCopyTimeZone(componentsOf(c)), old = CFCalendarCopyTimeZone(calendar);
    if (zone) CFCalendarSetTimeZone(calendar, zone);
    NSDateComponents *of = [self components:0x7efe | kCFCalendarUnitNanosecond fromDate:d];
    BOOL same = 1;
    for (Units u = kCFCalendarUnitEra; u <= kCFCalendarUnitNanosecond; u <<= 1) {
        long want = [(NSDateComponents *)c valueForComponent:u];
        if (u != kCFCalendarUnitWeek && want != UNSET && want != [of valueForComponent:u]) same = 0;
    }
    CFCalendarSetTimeZone(calendar, old);
    CFRelease(old);
    if (zone) CFRelease(zone);
    return same;
}
- (BOOL)isEqual:(id)o {
    if (o == self) return 1;
    if (!o || CFGetTypeID((const void *)o) != CFCalendarGetTypeID()) return 0;
    CFCalendarRef other = (CFCalendarRef)(const void *)o;
    if (!CFEqual(CAL, other)) return 0;	// the identifier
    CFTimeZoneRef z = CFCalendarCopyTimeZone(CAL), oz = CFCalendarCopyTimeZone(other);
    CFLocaleRef l = CFCalendarCopyLocale(CAL), ol = CFCalendarCopyLocale(other);
    BOOL same = CFEqual(z, oz) && CFEqual(l, ol) && CFCalendarGetFirstWeekday(CAL) == CFCalendarGetFirstWeekday(other) &&
                CFCalendarGetMinimumDaysInFirstWeek(CAL) == CFCalendarGetMinimumDaysInFirstWeek(other);
    CFRelease(z); CFRelease(oz); CFRelease(l); CFRelease(ol);
    return same;
}
- (unsigned long)hash { return CFHash(CAL); }
@end
