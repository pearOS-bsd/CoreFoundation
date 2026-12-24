// SPDX-License-Identifier: BSD-2-Clause
// The Objective-C methods of Apple's CoreFoundation classes that programs call: NSOrderedSet, NSDateComponents, NSCalendar, NSLocale,
// NSTimeZone.  The declarations are our own, so the program also builds without an SDK.  Pointers and class names of objects that
// Apple makes in Swift are not printed.
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
typedef unsigned long NSUInteger;
typedef long NSInteger;
typedef signed char B;
typedef struct { NSUInteger location, length; } NSRange;
extern id objc_getClass(const char *);
extern const char *object_getClassName(id);
extern id CFStringCreateWithCString(void *, const char *, unsigned);
extern void *objc_autoreleasePoolPush(void);

@interface X
+ (id)alloc; + (id)new; - (id)init; - (id)description; - (const char *)UTF8String; - (NSUInteger)count; - (id)objectAtIndex:(NSUInteger)i; - (id)copy; - (id)mutableCopy;
- (B)isEqual:(id)o; - (NSUInteger)hash; - (B)containsObject:(id)o; - (NSUInteger)indexOfObject:(id)o; - (id)firstObject; - (id)lastObject; - (id)objectAtIndexedSubscript:(NSUInteger)i;
+ (id)orderedSet; + (id)orderedSetWithObject:(id)o; + (id)orderedSetWithObjects:(const id *)o count:(NSUInteger)n; + (id)orderedSetWithArray:(id)a; + (id)orderedSetWithOrderedSet:(id)s;
+ (id)orderedSetWithCapacity:(NSUInteger)n; + (id)orderedSetWithSet:(id)s; + (id)orderedSetWithObjects:(id)o, ...; - (id)array; - (id)set; - (id)reversedOrderedSet; - (id)objectEnumerator; - (id)reverseObjectEnumerator; - (id)nextObject;
- (B)isEqualToOrderedSet:(id)s; - (B)intersectsSet:(id)s; - (B)isSubsetOfOrderedSet:(id)s; - (NSUInteger)countForObject:(id)o; - (void)addObject:(id)o; - (void)insertObject:(id)o atIndex:(NSUInteger)i;
- (void)removeObjectAtIndex:(NSUInteger)i; - (void)removeObject:(id)o; - (void)exchangeObjectAtIndex:(NSUInteger)i withObjectAtIndex:(NSUInteger)j; - (void)replaceObjectAtIndex:(NSUInteger)i withObject:(id)o;
- (void)setObject:(id)o atIndex:(NSUInteger)i; - (void)setObject:(id)o atIndexedSubscript:(NSUInteger)i; - (void)addObjectsFromArray:(id)a; - (void)unionOrderedSet:(id)s; - (void)minusOrderedSet:(id)s; - (void)intersectOrderedSet:(id)s;
- (void)removeObjectsInRange:(NSRange)r; - (void)removeAllObjects; - (void)removeLastObject; - (void)removeFirstObject; - (id)sortedArrayUsingComparator:(id)c; - (void)sortUsingComparator:(id)c;
- (void)enumerateObjectsUsingBlock:(id)b; - (NSUInteger)indexOfObjectPassingTest:(id)b; - (id)objectPassingTest:(id)b;
+ (id)arrayWithObject:(id)o; + (id)arrayWithObjects:(const id *)o count:(NSUInteger)n; + (id)setWithObject:(id)o; - (id)objectForKey:(id)k;
// calendar
+ (id)currentCalendar; + (id)autoupdatingCurrentCalendar; + (id)calendarWithIdentifier:(id)i; - (id)initWithCalendarIdentifier:(id)i; - (id)calendarIdentifier;
- (void)setTimeZone:(id)t; - (id)timeZone; - (void)setLocale:(id)l; - (id)locale; - (NSUInteger)firstWeekday; - (void)setFirstWeekday:(NSUInteger)w; - (NSUInteger)minimumDaysInFirstWeek; - (void)setMinimumDaysInFirstWeek:(NSUInteger)w;
- (id)eraSymbols; - (id)longEraSymbols; - (id)monthSymbols; - (id)shortMonthSymbols; - (id)veryShortMonthSymbols; - (id)standaloneMonthSymbols; - (id)shortStandaloneMonthSymbols; - (id)veryShortStandaloneMonthSymbols;
- (id)weekdaySymbols; - (id)shortWeekdaySymbols; - (id)veryShortWeekdaySymbols; - (id)standaloneWeekdaySymbols; - (id)shortStandaloneWeekdaySymbols; - (id)veryShortStandaloneWeekdaySymbols;
- (id)quarterSymbols; - (id)shortQuarterSymbols; - (id)standaloneQuarterSymbols; - (id)shortStandaloneQuarterSymbols; - (id)AMSymbol; - (id)PMSymbol;
- (NSRange)minimumRangeOfUnit:(NSUInteger)u; - (NSRange)maximumRangeOfUnit:(NSUInteger)u; - (NSRange)rangeOfUnit:(NSUInteger)s inUnit:(NSUInteger)l forDate:(id)d;
- (NSUInteger)ordinalityOfUnit:(NSUInteger)s inUnit:(NSUInteger)l forDate:(id)d; - (B)rangeOfUnit:(NSUInteger)u startDate:(id *)s interval:(double *)t forDate:(id)d;
- (id)dateFromComponents:(id)c; - (id)components:(NSUInteger)u fromDate:(id)d; - (id)dateByAddingComponents:(id)c toDate:(id)d options:(NSUInteger)o;
- (id)components:(NSUInteger)u fromDate:(id)a toDate:(id)b options:(NSUInteger)o; - (NSInteger)component:(NSUInteger)u fromDate:(id)d;
- (void)getEra:(NSInteger *)e year:(NSInteger *)y month:(NSInteger *)m day:(NSInteger *)d fromDate:(id)date;
- (void)getEra:(NSInteger *)e yearForWeekOfYear:(NSInteger *)y weekOfYear:(NSInteger *)w weekday:(NSInteger *)d fromDate:(id)date;
- (void)getHour:(NSInteger *)h minute:(NSInteger *)m second:(NSInteger *)s nanosecond:(NSInteger *)n fromDate:(id)date;
- (id)dateWithEra:(NSInteger)e year:(NSInteger)y month:(NSInteger)m day:(NSInteger)d hour:(NSInteger)h minute:(NSInteger)mi second:(NSInteger)s nanosecond:(NSInteger)n;
- (id)dateWithEra:(NSInteger)e yearForWeekOfYear:(NSInteger)y weekOfYear:(NSInteger)w weekday:(NSInteger)d hour:(NSInteger)h minute:(NSInteger)mi second:(NSInteger)s nanosecond:(NSInteger)n;
- (id)dateByAddingUnit:(NSUInteger)u value:(NSInteger)v toDate:(id)d options:(NSUInteger)o; - (NSInteger)compareDate:(id)a toDate:(id)b toUnitGranularity:(NSUInteger)u;
- (B)isDate:(id)a equalToDate:(id)b toUnitGranularity:(NSUInteger)u; - (B)isDate:(id)a inSameDayAsDate:(id)b; - (B)isDateInToday:(id)d; - (B)isDateInTomorrow:(id)d; - (B)isDateInYesterday:(id)d; - (B)isDateInWeekend:(id)d;
- (B)rangeOfWeekendStartDate:(id *)s interval:(double *)t containingDate:(id)d; - (B)nextWeekendStartDate:(id *)s interval:(double *)t options:(NSUInteger)o afterDate:(id)d;
- (void)enumerateDatesStartingAfterDate:(id)d matchingComponents:(id)c options:(NSUInteger)o usingBlock:(id)b;
- (id)nextDateAfterDate:(id)d matchingComponents:(id)c options:(NSUInteger)o; - (id)nextDateAfterDate:(id)d matchingHour:(NSInteger)h minute:(NSInteger)m second:(NSInteger)s options:(NSUInteger)o;
- (id)nextDateAfterDate:(id)d matchingUnit:(NSUInteger)u value:(NSInteger)v options:(NSUInteger)o; - (id)dateBySettingUnit:(NSUInteger)u value:(NSInteger)v ofDate:(id)d options:(NSUInteger)o;
- (id)dateBySettingHour:(NSInteger)h minute:(NSInteger)m second:(NSInteger)s ofDate:(id)d options:(NSUInteger)o; - (B)date:(id)d matchesComponents:(id)c;
- (id)componentsInTimeZone:(id)t fromDate:(id)d; - (id)components:(NSUInteger)u fromDateComponents:(id)a toDateComponents:(id)b options:(NSUInteger)o; - (id)startOfDayForDate:(id)d;
// date components
- (NSInteger)era; - (NSInteger)year; - (NSInteger)month; - (NSInteger)day; - (NSInteger)hour; - (NSInteger)minute; - (NSInteger)second; - (NSInteger)nanosecond; - (NSInteger)weekday; - (NSInteger)weekdayOrdinal; - (NSInteger)quarter;
- (NSInteger)weekOfMonth; - (NSInteger)weekOfYear; - (NSInteger)yearForWeekOfYear; - (NSInteger)week; - (B)isLeapMonth; - (B)isLeapMonthSet; - (id)calendar; - (id)date; - (NSInteger)valueForComponent:(NSUInteger)u; - (B)isValidDate;
- (void)setEra:(NSInteger)v; - (void)setYear:(NSInteger)v; - (void)setMonth:(NSInteger)v; - (void)setDay:(NSInteger)v; - (void)setHour:(NSInteger)v; - (void)setMinute:(NSInteger)v; - (void)setSecond:(NSInteger)v; - (void)setWeekday:(NSInteger)v;
- (void)setWeekOfYear:(NSInteger)v; - (void)setValue:(NSInteger)v forComponent:(NSUInteger)u; - (void)setCalendar:(id)c;
// locale
+ (id)currentLocale; + (id)systemLocale; + (id)localeWithLocaleIdentifier:(id)i; - (id)initWithLocaleIdentifier:(id)i; + (id)preferredLanguages; + (id)componentsFromLocaleIdentifier:(id)i; + (id)localeIdentifierFromComponents:(id)c;
+ (id)canonicalLocaleIdentifierFromString:(id)s; + (id)canonicalLanguageIdentifierFromString:(id)s; + (NSUInteger)characterDirectionForLanguage:(id)s; + (NSUInteger)lineDirectionForLanguage:(id)s;
+ (unsigned)windowsLocaleCodeFromLocaleIdentifier:(id)s; + (id)localeIdentifierFromWindowsLocaleCode:(unsigned)c; + (id)ISOLanguageCodes; + (id)ISOCountryCodes; + (id)ISOCurrencyCodes; + (id)commonISOCurrencyCodes; + (id)availableLocaleIdentifiers;
- (id)localeIdentifier; - (id)identifier; - (id)languageCode; - (id)countryCode; - (id)regionCode; - (id)scriptCode; - (id)variantCode; - (id)languageIdentifier; - (id)calendarIdentifier; - (id)collationIdentifier; - (id)collatorIdentifier;
- (id)currencyCode; - (id)currencySymbol; - (id)decimalSeparator; - (id)groupingSeparator; - (B)usesMetricSystem; - (id)quotationBeginDelimiter; - (id)quotationEndDelimiter; - (id)alternateQuotationBeginDelimiter; - (id)alternateQuotationEndDelimiter;
- (id)localizedStringForLanguageCode:(id)c; - (id)localizedStringForCountryCode:(id)c; - (id)localizedStringForScriptCode:(id)c; - (id)localizedStringForVariantCode:(id)c; - (id)localizedStringForLocaleIdentifier:(id)c;
- (id)localizedStringForCurrencyCode:(id)c; - (id)localizedStringForCurrencySymbol:(id)c; - (id)localizedStringForCalendarIdentifier:(id)c; - (id)localizedStringForCollationIdentifier:(id)c;
// time zone
+ (id)timeZoneWithName:(id)n; + (id)timeZoneForSecondsFromGMT:(NSInteger)s; + (id)timeZoneWithAbbreviation:(id)a; + (id)systemTimeZone; + (id)defaultTimeZone; + (id)localTimeZone; + (id)knownTimeZoneNames; + (id)abbreviationDictionary; + (void)setDefaultTimeZone:(id)z;
- (id)initWithName:(id)n; - (id)name; - (NSInteger)secondsFromGMT; - (NSInteger)secondsFromGMTForDate:(id)d; - (id)abbreviation; - (B)isDaylightSavingTime; - (double)daylightSavingTimeOffset; - (id)nextDaylightSavingTimeTransition; - (B)isEqualToTimeZone:(id)z;
+ (id)dateWithTimeIntervalSinceReferenceDate:(double)t; - (double)timeIntervalSinceReferenceDate;
@end

#define C(n) ((id)objc_getClass(#n))
static id S(const char *s) { return CFStringCreateWithCString(0, s, 0x08000100); }
static const char *D(id o) {	// the description on one line
    static char buffers[8][4096];
    static int i;
    char *b = buffers[i = (i + 1) & 7];
    const char *u = o ? [[o description] UTF8String] : "(nil)";
    int n = 0, space = 0;
    for (; u && *u && n < 4000; u++) {
        if (*u == '\n' || *u == ' ') { if (!space) b[n++] = ' '; space = 1; continue; }
        space = 0;
        if (u[0] == '0' && u[1] == 'x') { u += 2; while (*u && strchr("0123456789abcdef", *u)) u++; u--; b[n++] = 'P'; continue; }
        b[n++] = *u;
    }
    b[n] = 0;
    return b;
}
#define P(label, ...) printf("%s: %s\n", label, D(__VA_ARGS__))
#define nil ((id)0)
#define N(label, v) printf("%s: %ld\n", label, (long)(v))
#define R(label, r) do { NSRange rr = (r); printf("%s: {%ld, %ld}\n", label, (long)rr.location, (long)rr.length); } while (0)
#define T(label, d) do { id dd = (d); if (dd) printf("%s: %.3f\n", label, [dd timeIntervalSinceReferenceDate]); else printf("%s: nil\n", label); } while (0)
#define TRY(label, statement) do { printf("-- %s\n", label); fflush(stdout); statement; fflush(stdout); } while (0)

static void orderedSets(void) {
    id a = S("a"), b = S("b"), c = S("c"), d = S("d"), list[5] = { c, a, c, b, a };
    id e = [C(NSOrderedSet) orderedSet], s = [C(NSOrderedSet) orderedSetWithObjects:list count:5], m = [C(NSMutableOrderedSet) orderedSetWithCapacity:4];
    printf("class: %s %s %s\n", object_getClassName(e), object_getClassName(s), object_getClassName(m));
    P("empty", e); P("set", s); N("count", [s count]); P("one", [C(NSOrderedSet) orderedSetWithObject:a]);
    P("varargs", [C(NSOrderedSet) orderedSetWithObjects:d, a, d, nil]);
    P("fromArray", [C(NSOrderedSet) orderedSetWithArray:[C(NSArray) arrayWithObjects:list count:5]]);
    P("at1", [s objectAtIndex:1]); P("sub2", [s objectAtIndexedSubscript:2]); P("first", [s firstObject]); P("last", [s lastObject]); P("emptyfirst", [e firstObject]);
    N("index b", [s indexOfObject:b]); N("index d", [s indexOfObject:d]); N("has a", [s containsObject:a]); N("countFor", [s countForObject:a]);
    P("array", [s array]); P("asset count", [[s set] containsObject:b] ? S("yes") : S("no")); N("set count", [[s set] count]);
    P("reversed", [s reversedOrderedSet]); P("enum", [[s objectEnumerator] nextObject]); P("renum", [[s reverseObjectEnumerator] nextObject]);
    N("equal", [s isEqual:[C(NSOrderedSet) orderedSetWithOrderedSet:s]]); N("equalOS", [s isEqualToOrderedSet:e]); N("hash", [s hash]);
    N("subset", [e isSubsetOfOrderedSet:s]); N("intersectsSet", [s intersectsSet:[C(NSSet) setWithObject:a]]);
    [m addObject:a]; [m addObject:b]; [m addObject:a]; P("m", m);
    [m insertObject:c atIndex:0]; P("insert", m); [m exchangeObjectAtIndex:0 withObjectAtIndex:2]; P("exchange", m);
    [m replaceObjectAtIndex:1 withObject:d]; P("replace", m); [m setObject:c atIndexedSubscript:3]; P("subscript", m);
    [m setObject:c atIndex:0]; P("setexisting", m);
    [m removeObjectAtIndex:0]; [m removeObject:d]; P("removed", m);
    [m unionOrderedSet:s]; P("union", m); [m minusOrderedSet:[C(NSOrderedSet) orderedSetWithObject:a]]; P("minus", m);
    [m intersectOrderedSet:s]; P("intersect", m); [m removeFirstObject]; [m removeLastObject]; P("trim", m); [m removeAllObjects]; P("none", m);
    [m addObjectsFromArray:[C(NSArray) arrayWithObjects:list count:5]];
    [m sortUsingComparator:^NSInteger(id x, id y) { return strcmp([x UTF8String], [y UTF8String]); }]; P("sorted", m);
    P("copy", [m copy]); P("mcopy", [s mutableCopy]); printf("copyclass: %s %s\n", object_getClassName([m copy]), object_getClassName([s mutableCopy]));
    N("test", [s indexOfObjectPassingTest:^B(id o, NSUInteger i, B *stop) { return [o isEqual:b]; }]);
    __block int count = 0; [s enumerateObjectsUsingBlock:^(id o, NSUInteger i, B *stop) { count += 1 + (int)i; if (i == 1) *stop = 1; }]; N("enumerate", count);
}

#define ERA 2UL
#define YEAR 4UL
#define MONTH 8UL
#define DAY 16UL
#define HOUR 32UL
#define MINUTE 64UL
#define SECOND 128UL
#define WEEKDAY 512UL
#define WEEKDAYORDINAL 1024UL
#define QUARTER 2048UL
#define WEEKOFMONTH 4096UL
#define WEEKOFYEAR 8192UL
#define YEARFORWEEK 16384UL
#define NANO 32768UL

static void timeZones(void) {
    id z = [C(NSTimeZone) timeZoneWithName:S("America/New_York")], utc = [C(NSTimeZone) timeZoneForSecondsFromGMT:0], x = [C(NSTimeZone) timeZoneForSecondsFromGMT:19800];
    id date = [C(NSDate) dateWithTimeIntervalSinceReferenceDate:700000000];
    P("zname", [z name]); N("zdate", [z secondsFromGMTForDate:date]); N("x", [x secondsFromGMT]); P("xname", [x name]); P("xabbr", [x abbreviation]); P("utc", [utc name]);
    P("abbrzone", [[C(NSTimeZone) timeZoneWithAbbreviation:S("EST")] name]); P("bad", [C(NSTimeZone) timeZoneWithName:S("No/Where")]);
    P("init", [[[C(NSTimeZone) alloc] initWithName:S("Europe/Bucharest")] name]);
    N("zequal", [z isEqualToTimeZone:[C(NSTimeZone) timeZoneWithName:S("America/New_York")]]); N("zunequal", [z isEqual:utc]);
    N("dstoffset>=0", [z daylightSavingTimeOffset] >= 0); N("known>300", [[C(NSTimeZone) knownTimeZoneNames] count] > 300);
    P("abbrdict", [[C(NSTimeZone) abbreviationDictionary] objectForKey:S("PST")]);
    [C(NSTimeZone) setDefaultTimeZone:z]; P("default", [[C(NSTimeZone) defaultTimeZone] name]); [C(NSTimeZone) setDefaultTimeZone:utc];
}

static void components(const char *label, id c) {
    printf("%s: e%ld y%ld M%ld d%ld h%ld m%ld s%ld wd%ld wdo%ld q%ld wm%ld wy%ld yw%ld\n", label, (long)[c era], (long)[c year], (long)[c month], (long)[c day], (long)[c hour], (long)[c minute], (long)[c second],
           (long)[c weekday], (long)[c weekdayOrdinal], (long)[c quarter], (long)[c weekOfMonth], (long)[c weekOfYear], (long)[c yearForWeekOfYear]);
}

static void calendars(void) {
    id cal = [[C(NSCalendar) alloc] initWithCalendarIdentifier:S("gregorian")];
    [cal setLocale:[C(NSLocale) localeWithLocaleIdentifier:S("en_US")]];
    [cal setTimeZone:[C(NSTimeZone) timeZoneWithName:S("Europe/Bucharest")]];
    P("id", [cal calendarIdentifier]); N("first", [cal firstWeekday]); N("mindays", [cal minimumDaysInFirstWeek]); P("tz", [[cal timeZone] name]); P("locale", [[cal locale] localeIdentifier]);
    P("bad", [C(NSCalendar) calendarWithIdentifier:S("nosuch")]); P("iso", [[C(NSCalendar) calendarWithIdentifier:S("iso8601")] calendarIdentifier]);
    N("equal", [cal isEqual:[cal copy]]); P("current", [[C(NSCalendar) currentCalendar] calendarIdentifier]); P("auto", [[C(NSCalendar) autoupdatingCurrentCalendar] calendarIdentifier]);
    P("era", [cal eraSymbols]); P("longera", [cal longEraSymbols]); P("month", [cal monthSymbols]); P("smonth", [cal shortMonthSymbols]); P("vmonth", [cal veryShortMonthSymbols]);
    P("stmonth", [cal standaloneMonthSymbols]); P("sstmonth", [cal shortStandaloneMonthSymbols]); P("vstmonth", [cal veryShortStandaloneMonthSymbols]);
    P("wd", [cal weekdaySymbols]); P("swd", [cal shortWeekdaySymbols]); P("vwd", [cal veryShortWeekdaySymbols]); P("stwd", [cal standaloneWeekdaySymbols]); P("sstwd", [cal shortStandaloneWeekdaySymbols]); P("vstwd", [cal veryShortStandaloneWeekdaySymbols]);
    P("q", [cal quarterSymbols]); P("sq", [cal shortQuarterSymbols]); P("stq", [cal standaloneQuarterSymbols]); P("sstq", [cal shortStandaloneQuarterSymbols]); P("am", [cal AMSymbol]); P("pm", [cal PMSymbol]);
    id date = [C(NSDate) dateWithTimeIntervalSinceReferenceDate:700000000.25];	// 2023-03-08
    for (NSUInteger u = ERA; u <= NANO; u <<= 1) if (u != 256) { printf("unit %lu ", u); R("min", [cal minimumRangeOfUnit:u]); printf("unit %lu ", u); R("max", [cal maximumRangeOfUnit:u]); }
    R("days in month", [cal rangeOfUnit:DAY inUnit:MONTH forDate:date]); R("days in year", [cal rangeOfUnit:DAY inUnit:YEAR forDate:date]); R("weeks", [cal rangeOfUnit:WEEKOFMONTH inUnit:MONTH forDate:date]);
    N("day of year", [cal ordinalityOfUnit:DAY inUnit:YEAR forDate:date]); N("week of year", [cal ordinalityOfUnit:WEEKOFYEAR inUnit:YEAR forDate:date]);
    id start = nil; double length = 0;
    N("rangeOfMonth", [cal rangeOfUnit:MONTH startDate:&start interval:&length forDate:date]); T("start", start); N("length", length);
    components("all", [cal components:0x7ffe fromDate:date]);
    id some = [cal components:YEAR | MONTH | DAY fromDate:date]; components("some", some); P("somedesc", some); T("back", [cal dateFromComponents:some]);
    N("nano", [[cal components:NANO fromDate:date] nanosecond]); N("component", [cal component:HOUR fromDate:date]);
    id c = [[C(NSDateComponents) alloc] init];
    components("fresh", c); P("freshdesc", c); N("leapset", [c isLeapMonthSet]);
    [c setMonth:1]; [c setDay:2]; T("added", [cal dateByAddingComponents:c toDate:date options:0]); P("cdesc", c); N("value", [c valueForComponent:DAY]); [c setValue:5 forComponent:HOUR]; N("hour", [c hour]);
    N("cequal", [c isEqual:[c copy]]); N("cunequal", [c isEqual:some]);
    id later = [C(NSDate) dateWithTimeIntervalSinceReferenceDate:750000000];
    components("diff", [cal components:YEAR | MONTH | DAY | HOUR | MINUTE | SECOND fromDate:date toDate:later options:0]);
    NSInteger e, y, m, d, n; [cal getEra:&e year:&y month:&m day:&d fromDate:date]; printf("ymd: %ld %ld %ld %ld\n", e, y, m, d);
    [cal getEra:&e yearForWeekOfYear:&y weekOfYear:&m weekday:&d fromDate:date]; printf("ywd: %ld %ld %ld %ld\n", e, y, m, d);
    [cal getHour:&e minute:&y second:&m nanosecond:&n fromDate:date]; printf("hms: %ld %ld %ld %ld\n", e, y, m, n);
    T("era date", [cal dateWithEra:1 year:2024 month:2 day:29 hour:12 minute:30 second:15 nanosecond:0]);
    T("week date", [cal dateWithEra:1 yearForWeekOfYear:2024 weekOfYear:10 weekday:3 hour:1 minute:2 second:3 nanosecond:0]);
    T("addunit", [cal dateByAddingUnit:DAY value:40 toDate:date options:0]);
    N("compare", [cal compareDate:date toDate:later toUnitGranularity:DAY]); N("compare2", [cal compareDate:later toDate:date toUnitGranularity:YEAR]); N("compare3", [cal compareDate:date toDate:date toUnitGranularity:SECOND]);
    N("eqmonth", [cal isDate:date equalToDate:later toUnitGranularity:MONTH]); N("sameday", [cal isDate:date inSameDayAsDate:date]);
    id now = [C(NSDate) new]; N("today", [cal isDateInToday:now]); N("tomorrow", [cal isDateInTomorrow:now]); N("yesterday", [cal isDateInYesterday:now]);
    id saturday = [cal dateWithEra:1 year:2024 month:3 day:9 hour:15 minute:0 second:0 nanosecond:0];
    N("weekend", [cal isDateInWeekend:saturday]); N("weekend2", [cal isDateInWeekend:date]);
    N("wrange", [cal rangeOfWeekendStartDate:&start interval:&length containingDate:saturday]); T("wstart", start); N("wlength", length);
    N("wrange0", [cal rangeOfWeekendStartDate:&start interval:&length containingDate:date]);
    N("next", [cal nextWeekendStartDate:&start interval:&length options:0 afterDate:saturday]); T("nstart", start); N("nlength", length);
    N("prev", [cal nextWeekendStartDate:&start interval:&length options:4 afterDate:saturday]); T("pstart", start);
    id nine = [[C(NSDateComponents) alloc] init]; [nine setHour:9];
    T("nextdate", [cal nextDateAfterDate:date matchingComponents:nine options:1024]);
    T("nexthms", [cal nextDateAfterDate:date matchingHour:23 minute:0 second:0 options:1024]);
    T("nextunit", [cal nextDateAfterDate:date matchingUnit:WEEKDAY value:2 options:1024]);
    __block int seen = 0;
    [cal enumerateDatesStartingAfterDate:date matchingComponents:nine options:1024 usingBlock:^(id when, B exact, B *stop) { printf("enum: %.0f %d\n", [when timeIntervalSinceReferenceDate], exact); if (++seen == 3) *stop = 1; }];
    T("setunit", [cal dateBySettingUnit:DAY value:20 ofDate:date options:1024]);
    T("sethour", [cal dateBySettingHour:8 minute:15 second:0 ofDate:date options:1024]);
    N("matches", [cal date:[cal dateBySettingHour:9 minute:0 second:0 ofDate:date options:1024] matchesComponents:nine]);
    components("inzone", [cal componentsInTimeZone:[C(NSTimeZone) timeZoneForSecondsFromGMT:0] fromDate:date]);
    id from = [[C(NSDateComponents) alloc] init]; [from setYear:2024]; [from setMonth:1]; [from setDay:1];
    id to = [[C(NSDateComponents) alloc] init]; [to setYear:2024]; [to setMonth:3]; [to setDay:5];
    components("cdiff", [cal components:MONTH | DAY fromDateComponents:from toDateComponents:to options:0]);
    T("startofday", [cal startOfDayForDate:date]);
    [some setCalendar:cal]; T("cdate", [some date]); N("valid", [some isValidDate]);
}

static void locales(void) {
    const char *ids[] = { "en_US", "ro_RO", "zh-Hant_TW", "de_DE@currency=CHF;calendar=buddhist;collation=phonebook", "en_GB_POSIX" };
    for (int i = 0; i < 5; i++) {
        id l = [C(NSLocale) localeWithLocaleIdentifier:S(ids[i])];
        printf("== %s\n", ids[i]);
        P("li", [l localeIdentifier]); P("id", [l identifier]); P("lang", [l languageCode]); P("country", [l countryCode]); P("region", [l regionCode]); P("script", [l scriptCode]); P("variant", [l variantCode]);
        P("langid", [l languageIdentifier]); P("calid", [l calendarIdentifier]); P("coll", [l collationIdentifier]); P("collator", [l collatorIdentifier]);
        P("cur", [l currencyCode]); P("sym", [l currencySymbol]); P("dec", [l decimalSeparator]); P("grp", [l groupingSeparator]); N("metric", [l usesMetricSystem]);
        P("q1", [l quotationBeginDelimiter]); P("q2", [l quotationEndDelimiter]); P("q3", [l alternateQuotationBeginDelimiter]); P("q4", [l alternateQuotationEndDelimiter]);
        P("n-lang", [l localizedStringForLanguageCode:S("fr")]); P("n-country", [l localizedStringForCountryCode:S("JP")]); P("n-script", [l localizedStringForScriptCode:S("Latn")]);
        P("n-variant", [l localizedStringForVariantCode:S("POSIX")]); P("n-loc", [l localizedStringForLocaleIdentifier:S("pt_BR")]); P("n-cur", [l localizedStringForCurrencyCode:S("EUR")]);
        P("n-cursym", [l localizedStringForCurrencySymbol:S("\xe2\x82\xac")]); P("n-cal", [l localizedStringForCalendarIdentifier:S("buddhist")]); P("n-coll", [l localizedStringForCollationIdentifier:S("phonebook")]);
    }
    P("system", [[C(NSLocale) systemLocale] localeIdentifier]);
    P("initl", [[[C(NSLocale) alloc] initWithLocaleIdentifier:S("fr_FR")] localeIdentifier]);
    P("components", [C(NSLocale) componentsFromLocaleIdentifier:S("sr_Latn_RS@calendar=gregorian")]);
    P("fromc", [C(NSLocale) localeIdentifierFromComponents:[C(NSLocale) componentsFromLocaleIdentifier:S("sr_Latn_RS")]]);
    P("canon", [C(NSLocale) canonicalLocaleIdentifierFromString:S("en-US")]); P("canonlang", [C(NSLocale) canonicalLanguageIdentifierFromString:S("iw")]);
    N("chardir", [C(NSLocale) characterDirectionForLanguage:S("he")]); N("linedir", [C(NSLocale) lineDirectionForLanguage:S("he")]);
    N("win", [C(NSLocale) windowsLocaleCodeFromLocaleIdentifier:S("ro_RO")]); P("fromwin", [C(NSLocale) localeIdentifierFromWindowsLocaleCode:1033]);
    N("iso>100", [[C(NSLocale) ISOLanguageCodes] count] > 100); N("countries>200", [[C(NSLocale) ISOCountryCodes] count] > 200); N("currencies>100", [[C(NSLocale) ISOCurrencyCodes] count] > 100);
    N("common>50", [[C(NSLocale) commonISOCurrencyCodes] count] > 50); N("available>500", [[C(NSLocale) availableLocaleIdentifiers] count] > 500); N("preferred>0", [[C(NSLocale) preferredLanguages] count] > 0);
    N("lequal", [[C(NSLocale) localeWithLocaleIdentifier:S("fr_FR")] isEqual:[C(NSLocale) localeWithLocaleIdentifier:S("fr_FR")]]);
}

int main(int argc, char **argv) {
    Dl_info info;
    dladdr(dlsym(RTLD_DEFAULT, "CFRetain"), &info);
    fprintf(stderr, "CoreFoundation in use: %s\n", info.dli_fname);
    TRY("orderedSets", orderedSets());
    TRY("timeZones", timeZones());
    TRY("locales", locales());
    TRY("calendars", calendars());
    return 0;
}
