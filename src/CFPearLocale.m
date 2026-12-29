// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// NSLocale and NSTimeZone as Apple's CoreFoundation names them, over CFLocale and CFTimeZone.  On macOS 26 the objects behind these
// class methods are Foundation's Swift ones; ours are the CF objects.  Compared with macOS 26 by tests/parity/classes.m.
#include "CFPearCollections.h"
#include <CoreFoundation/CoreFoundation.h>

extern Class object_getClass(id);
extern CFArrayRef CFLocaleCopyCommonISOCurrencyCodes(void);
extern CFStringRef CFTimeZoneCopyLocalizedName(CFTimeZoneRef, CFTimeZoneNameStyle, CFLocaleRef);

#define LOC ((CFLocaleRef)self)
#define TZ ((CFTimeZoneRef)self)
#define CFS(x) ((CFStringRef)(const void *)(x))

@interface NSLocale : NSObject
- (id)objectForKey:(id)key;
- (id)localeIdentifier;
@end
@interface NSTimeZone : NSObject
- (id)name;
- (id)data;
- (long)secondsFromGMTForDate:(id)date;
@end

static id value(id self, CFStringRef key) { return [(NSLocale *)self objectForKey:(id)key]; }
static id named(id self, CFStringRef key, id v) {
    return v ? AUTO(CFLocaleCopyDisplayNameForPropertyValue(LOC, key, CFS(v))) : nil;
}
#define PROPERTY(name, key) - (id)name { return value(self, key); }
#define DISPLAY(name, key) - (id)name:(id)v { return named(self, key, v); }

@implementation NSLocale (PearLocale)
+ (BOOL)supportsSecureCoding { return 1; }
+ (id)currentLocale { return AUTO(CFLocaleCopyCurrent()); }
+ (id)systemLocale { return (id)CFLocaleGetSystem(); }
+ (id)localeWithLocaleIdentifier:(id)i { return [[[self alloc] initWithLocaleIdentifier:i] autorelease]; }
+ (id)preferredLanguages { return AUTO(CFLocaleCopyPreferredLanguages()); }
+ (id)availableLocaleIdentifiers { return AUTO(CFLocaleCopyAvailableLocaleIdentifiers()); }
+ (id)ISOLanguageCodes { return AUTO(CFLocaleCopyISOLanguageCodes()); }
+ (id)ISOCountryCodes { return AUTO(CFLocaleCopyISOCountryCodes()); }
+ (id)ISOCurrencyCodes { return AUTO(CFLocaleCopyISOCurrencyCodes()); }
+ (id)commonISOCurrencyCodes { return AUTO(CFLocaleCopyCommonISOCurrencyCodes()); }
+ (id)componentsFromLocaleIdentifier:(id)i { return AUTO(CFLocaleCreateComponentsFromLocaleIdentifier(NULL, CFS(i))); }
+ (id)localeIdentifierFromComponents:(id)c { return AUTO(CFLocaleCreateLocaleIdentifierFromComponents(NULL, (CFDictionaryRef)(const void *)c)); }
+ (id)canonicalLocaleIdentifierFromString:(id)s { return AUTO(CFLocaleCreateCanonicalLocaleIdentifierFromString(NULL, CFS(s))); }
+ (id)canonicalLanguageIdentifierFromString:(id)s { return AUTO(CFLocaleCreateCanonicalLanguageIdentifierFromString(NULL, CFS(s))); }
+ (unsigned long)characterDirectionForLanguage:(id)code { return CFLocaleGetLanguageCharacterDirection(CFS(code)); }
+ (unsigned long)lineDirectionForLanguage:(id)code { return CFLocaleGetLanguageLineDirection(CFS(code)); }
+ (unsigned)windowsLocaleCodeFromLocaleIdentifier:(id)i { return CFLocaleGetWindowsLocaleCodeFromLocaleIdentifier(CFS(i)); }
+ (id)localeIdentifierFromWindowsLocaleCode:(unsigned)code { return AUTO(CFLocaleCreateLocaleIdentifierFromWindowsLocaleCode(NULL, code)); }

- (id)identifier { return [self localeIdentifier]; }
PROPERTY(languageCode, kCFLocaleLanguageCode)
PROPERTY(countryCode, kCFLocaleCountryCode)
PROPERTY(scriptCode, kCFLocaleScriptCode)
PROPERTY(variantCode, kCFLocaleVariantCode)
PROPERTY(exemplarCharacterSet, kCFLocaleExemplarCharacterSet)
PROPERTY(collatorIdentifier, kCFLocaleCollatorIdentifier)
PROPERTY(currencyCode, kCFLocaleCurrencyCode)
PROPERTY(currencySymbol, kCFLocaleCurrencySymbol)
PROPERTY(decimalSeparator, kCFLocaleDecimalSeparator)
PROPERTY(groupingSeparator, kCFLocaleGroupingSeparator)
PROPERTY(quotationBeginDelimiter, kCFLocaleQuotationBeginDelimiterKey)
PROPERTY(quotationEndDelimiter, kCFLocaleQuotationEndDelimiterKey)
PROPERTY(alternateQuotationBeginDelimiter, kCFLocaleAlternateQuotationBeginDelimiterKey)
PROPERTY(alternateQuotationEndDelimiter, kCFLocaleAlternateQuotationEndDelimiterKey)
- (id)regionCode { return value(self, kCFLocaleCountryCode); }
- (BOOL)usesMetricSystem { return CFBooleanGetValue((CFBooleanRef)(const void *)value(self, kCFLocaleUsesMetricSystem)); }
- (id)calendarIdentifier {
    id i = value(self, kCFLocaleCalendarIdentifier);
    if (i) return i;
    CFCalendarRef c = (CFCalendarRef)(const void *)value(self, kCFLocaleCalendar);
    return c ? (id)CFCalendarGetIdentifier(c) : (id)kCFGregorianCalendar;
}
- (id)collationIdentifier {
    id i = value(self, CFSTR("collation"));
    return i ? i : (id)CFSTR("standard");
}
// language[-script]-region
- (id)languageIdentifier {
    CFStringRef language = CFS(value(self, kCFLocaleLanguageCode)), script = CFS(value(self, kCFLocaleScriptCode)), region = CFS(value(self, kCFLocaleCountryCode));
    CFMutableStringRef s = CFStringCreateMutableCopy(NULL, 0, language ? language : CFSTR(""));
    if (script) CFStringAppendFormat(s, NULL, CFSTR("-%@"), script);
    if (region) CFStringAppendFormat(s, NULL, CFSTR("-%@"), region);
    return AUTO(s);
}

DISPLAY(localizedStringForLocaleIdentifier, kCFLocaleIdentifier)
DISPLAY(localizedStringForLanguageCode, kCFLocaleLanguageCode)
DISPLAY(localizedStringForCountryCode, kCFLocaleCountryCode)
DISPLAY(localizedStringForScriptCode, kCFLocaleScriptCode)
DISPLAY(localizedStringForVariantCode, kCFLocaleVariantCode)
DISPLAY(localizedStringForCalendarIdentifier, kCFLocaleCalendarIdentifier)
DISPLAY(localizedStringForCollationIdentifier, CFSTR("collation"))
DISPLAY(localizedStringForCollatorIdentifier, kCFLocaleCollatorIdentifier)
DISPLAY(localizedStringForCurrencyCode, kCFLocaleCurrencyCode)
DISPLAY(localizedStringForCurrencySymbol, kCFLocaleCurrencySymbol)
DISPLAY(localizedStringForDecimalSeparator, kCFLocaleDecimalSeparator)
DISPLAY(localizedStringForGroupingSeparator, kCFLocaleGroupingSeparator)
DISPLAY(localizedStringForQuotationBeginDelimiter, kCFLocaleQuotationBeginDelimiterKey)
DISPLAY(localizedStringForQuotationEndDelimiter, kCFLocaleQuotationEndDelimiterKey)
DISPLAY(localizedStringForAlternateQuotationBeginDelimiter, kCFLocaleAlternateQuotationBeginDelimiterKey)
DISPLAY(localizedStringForAlternateQuotationEndDelimiter, kCFLocaleAlternateQuotationEndDelimiterKey)

// Not CFEqual(self, o): Foundation's locales are subclasses, CFEqual would send isEqual: to them and come back here.
// (Our CF locales are __NSCFLocale, which has its own isEqual:.)
- (BOOL)isEqual:(id)o {
    if (o == self) return 1;
    if (!o || ![o isKindOfClass:[NSLocale class]]) return 0;
    CFStringRef mine = (CFStringRef)[self localeIdentifier], theirs = (CFStringRef)[(NSLocale *)o localeIdentifier];
    return mine && theirs && CFEqual(mine, theirs);
}
- (unsigned long)hash { return CFHash((CFStringRef)[self localeIdentifier]); }
- (void)encodeWithCoder:(id)coder { }
- (id)initWithCoder:(id)coder { [self release]; return nil; }
@end

static CFTimeZoneRef defaultZone(void) { return CFTimeZoneCopyDefault(); }
static double now(void) { return CFAbsoluteTimeGetCurrent(); }

extern CFStringRef __CFTimeZoneCopyDataVersionString(void);
@implementation NSTimeZone (PearZone)
+ (BOOL)supportsSecureCoding { return 1; }
+ (id)timeZoneDataVersion { return AUTO(__CFTimeZoneCopyDataVersionString()); }
+ (id)systemTimeZone { return AUTO(CFTimeZoneCopySystem()); }
+ (id)defaultTimeZone { return AUTO(defaultZone()); }
+ (id)localTimeZone { return AUTO(defaultZone()); }	// Apple's follows later changes of the default
+ (void)setDefaultTimeZone:(id)z { CFTimeZoneSetDefault((CFTimeZoneRef)(const void *)z); }
+ (void)resetSystemTimeZone { CFTimeZoneResetSystem(); }
+ (id)timeZoneWithName:(id)n { return [[[self alloc] initWithName:n] autorelease]; }
+ (id)timeZoneWithName:(id)n data:(id)d { return [[[self alloc] initWithName:n data:d] autorelease]; }
+ (id)timeZoneForSecondsFromGMT:(long)s { return AUTO(CFTimeZoneCreateWithTimeIntervalFromGMT(NULL, s)); }
+ (id)timeZoneWithAbbreviation:(id)a {
    CFDictionaryRef d = CFTimeZoneCopyAbbreviationDictionary();
    CFStringRef n = a ? (CFStringRef)CFDictionaryGetValue(d, a) : NULL;
    id z = n ? [self timeZoneWithName:(id)n] : (a ? [self timeZoneWithName:a] : nil);
    CFRelease(d);
    return z;
}
+ (id)knownTimeZoneNames { return AUTO(CFTimeZoneCopyKnownNames()); }
+ (id)abbreviationDictionary { return AUTO(CFTimeZoneCopyAbbreviationDictionary()); }
+ (void)setAbbreviationDictionary:(id)d { CFTimeZoneSetAbbreviationDictionary((CFDictionaryRef)(const void *)d); }

- (id)init { return self; }
- (id)initWithName:(id)n {
    if (object_getClass(self) != objc_getClass("NSTimeZone")) return self;
    [self release];
    return n ? (id)CFTimeZoneCreateWithName(NULL, CFS(n), true) : nil;
}
- (id)initWithName:(id)n data:(id)d {
    if (!d) return [self initWithName:n];
    if (object_getClass(self) != objc_getClass("NSTimeZone")) return self;
    [self release];
    return n ? (id)CFTimeZoneCreate(NULL, CFS(n), (CFDataRef)(const void *)d) : nil;
}
- (BOOL)isNSTimeZone__ { return 1; }
- (long)secondsFromGMT { return (long)CFTimeZoneGetSecondsFromGMT(TZ, now()); }
- (id)abbreviation { return AUTO(CFTimeZoneCopyAbbreviation(TZ, now())); }
- (BOOL)isDaylightSavingTime { return CFTimeZoneIsDaylightSavingTime(TZ, now()); }
- (double)daylightSavingTimeOffset { return CFTimeZoneGetDaylightSavingTimeOffset(TZ, now()); }
- (id)nextDaylightSavingTimeTransition {
    double t = CFTimeZoneGetNextDaylightSavingTimeTransition(TZ, now());
    return t == 0 ? nil : AUTO(CFDateCreate(NULL, t));
}
- (BOOL)isEqualToTimeZone:(id)o { return o && CFStringCompare(CFS([self name]), CFS([(NSTimeZone *)o name]), 0) == 0 && CFEqual([self data], [(NSTimeZone *)o data]); }
- (BOOL)isEqual:(id)o { return o == self || (o && [o isKindOfClass:[NSTimeZone class]] && [self isEqualToTimeZone:o]); }
- (unsigned long)hash { return CFHash((CFStringRef)[self name]); }
- (id)description {
    CFStringRef a = CFTimeZoneCopyAbbreviation(TZ, now());
    CFStringRef s = CFStringCreateWithFormat(NULL, NULL, CFSTR("%@ (%@) offset %ld%s"), [self name], a, [self secondsFromGMT], [self isDaylightSavingTime] ? " (Daylight)" : "");
    if (a) CFRelease(a);
    return AUTO(s);
}
- (void)encodeWithCoder:(id)coder { }
- (id)initWithCoder:(id)coder { [self release]; return nil; }
@end
