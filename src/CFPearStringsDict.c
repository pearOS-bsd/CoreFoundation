// pearOS: localized strings of a .stringsdict (or .loctable) entry.  CoreFoundation of macOS answers a string that
// keeps the entry, and formatting replaces each %#@variable@ with the variant of that variable's rule.  The open CF
// source has neither (CFString.c only parses the key).  Rules: plural (ICU's categories, "zero" for 0 in every
// language) and device ("mac").  Width variants are not done.
#include "CFInternal.h"
#include "CFLocale.h"
extern void objc_msgSend(void);    // declared here: the Linux build has no objc/message.h
extern SEL sel_registerName(const char *name);
extern Class object_getClass(id object);
extern Class objc_getClass(const char *name);
extern BOOL class_respondsToSelector(Class type, SEL selector);
#include <objc/runtime.h>
#include <stdarg.h>
#include <string.h>

typedef struct UPluralRules UPluralRules;
extern UPluralRules *uplrules_open(const char *locale, int *status);
extern int32_t uplrules_select(const UPluralRules *rules, double number, UniChar *keyword, int32_t capacity, int *status);
extern void uplrules_close(UPluralRules *rules);

// What CFBundle hands out for an entry of a string table: the entry itself when it is a string.
CF_PRIVATE CFTypeRef __CFPearCopyLocalizedEntry(CFTypeRef entry) {
    if (!entry || CFGetTypeID(entry) != CFDictionaryGetTypeID()) return entry ? CFRetain(entry) : NULL;
    CFDictionaryRef device = CFDictionaryGetValue(entry, CFSTR("NSStringDeviceSpecificRuleType"));
    if (device) {
        CFTypeRef variant = CFDictionaryGetValue(device, CFSTR("mac"));
        if (!variant) variant = CFDictionaryGetValue(device, CFSTR("other"));
        return __CFPearCopyLocalizedEntry(variant);
    }
    CFStringRef format = CFDictionaryGetValue(entry, CFSTR("NSStringLocalizedFormatKey"));
    if (!format) return CFRetain(entry);
    Class type = objc_getClass("__NSLocalizedFormatString");    // Foundation's; without it the format itself
    if (!type) return CFRetain(format);
    id string = ((id (*)(Class, SEL))objc_msgSend)(type, sel_registerName("alloc"));
    return ((id (*)(id, SEL, CFStringRef, CFDictionaryRef))objc_msgSend)(string, sel_registerName("_initWithFormat:configuration:"), format, entry);
}

// one conversion of a format: where it is, which argument it takes, and its variable if it is %#@variable@
struct spec { CFIndex start, end, argument; Boolean isDouble, positional; CFStringRef variable; };

static Boolean nextSpec(CFStringRef format, CFIndex *at, CFIndex *automatic, CFDictionaryRef config, struct spec *spec) {
    CFIndex length = CFStringGetLength(format), i = *at;
#define CHAR(k) ((k) < length ? CFStringGetCharacterAtIndex(format, (k)) : 0)
    for (; i < length; i++) {
        if (CHAR(i) != '%') continue;
        CFIndex k = i + 1, number = 0, position = 0;
        if (CHAR(k) == '%') { i = k; continue; }
        for (; CHAR(k) >= '0' && CHAR(k) <= '9'; k++) number = number * 10 + CHAR(k) - '0';
        if (CHAR(k) == '$') { position = number; k++; }
        while (CHAR(k) && CHAR(k) < 128 && strchr("-+ 0123456789.'hlLqjzt", CHAR(k))) k++;
        *spec = (struct spec){.start = i};
        if (CHAR(k) == '#' && CHAR(k + 1) == '@') {
            CFIndex end = k + 2;
            while (end < length && CHAR(end) != '@') end++;
            if (end >= length) break;
            spec->variable = CFStringCreateWithSubstring(NULL, format, CFRangeMake(k + 2, end - k - 2));
            CFDictionaryRef rule = CFDictionaryGetValue(config, spec->variable);
            CFStringRef type = rule ? CFDictionaryGetValue(rule, CFSTR("NSStringFormatValueTypeKey")) : NULL;
            spec->isDouble = type && (CFStringHasSuffix(type, CFSTR("f")) || CFStringHasSuffix(type, CFSTR("g")) || CFStringHasSuffix(type, CFSTR("e")));
            k = end;
        } else {
            UniChar c = CHAR(k);
            if (!c || c >= 128) continue;
            spec->isDouble = strchr("aAeEfFgG", c) != NULL;
        }
        spec->end = k + 1;
        spec->positional = position != 0;
        spec->argument = position ? position - 1 : (*automatic)++;
        *at = spec->end;
        return true;
    }
    *at = length;
    return false;
#undef CHAR
}

#define MAXIMUM_ARGUMENTS 32

// Gives every conversion without a position one: `argument`, or the next one in order when it is negative.  A variant
// may then leave its number out without moving the later arguments.
static CFStringRef copyPositional(CFStringRef text, CFIndex argument, CFDictionaryRef config) {
    CFMutableStringRef result = CFStringCreateMutableCopy(NULL, 0, text);
    CFIndex at = 0, automatic = 0, shift = 0;
    struct spec spec;
    while (nextSpec(text, &at, &automatic, config, &spec)) {
        if (!spec.positional) {
            CFStringRef position = CFStringCreateWithFormat(NULL, NULL, CFSTR("%ld$"), (long)(argument < 0 ? spec.argument : argument) + 1);
            CFStringInsert(result, spec.start + 1 + shift, position);
            shift += CFStringGetLength(position);
            CFRelease(position);
        }
        if (spec.variable) CFRelease(spec.variable);
    }
    return result;
}

// The format with every variable replaced; NULL when the string has no entry.  The arguments are only read.
CF_PRIVATE CFStringRef __CFPearCopyVariantFormat(CFStringRef string, CFDictionaryRef locale, va_list arguments) {
    SEL ask = sel_registerName("_localizedFormatConfiguration");
    if (!class_respondsToSelector(object_getClass((id)string), ask)) return NULL;
    CFDictionaryRef config = ((CFDictionaryRef (*)(id, SEL))objc_msgSend)((id)string, ask);
    if (!config) return NULL;

    // which arguments are floating point: those of the format, then those the variants name by position
    Boolean isDouble[MAXIMUM_ARGUMENTS] = {false};
    CFIndex count = 0, at = 0, automatic = 0;
    struct spec spec;
    while (nextSpec(string, &at, &automatic, config, &spec)) {
        if (spec.argument >= 0 && spec.argument < MAXIMUM_ARGUMENTS) {
            isDouble[spec.argument] = spec.isDouble;
            if (spec.argument >= count) count = spec.argument + 1;
        }
        if (spec.variable) CFRelease(spec.variable);
    }
    union { long long integer; double real; } values[MAXIMUM_ARGUMENTS];
    va_list copy;
    va_copy(copy, arguments);
    for (CFIndex i = 0; i < count; i++) {
        if (isDouble[i]) values[i].real = va_arg(copy, double);
        else values[i].integer = va_arg(copy, long long);    // one general register or stack slot on x86_64, whatever the size
    }
    va_end(copy);

    char language[64] = "en";
    CFLocaleRef current = locale && CFGetTypeID(locale) == CFLocaleGetTypeID() ? (CFLocaleRef)CFRetain(locale) : CFLocaleCopyCurrent();
    if (current) {
        CFStringGetCString(CFLocaleGetIdentifier(current), language, sizeof(language), kCFStringEncodingUTF8);
        CFRelease(current);
    }

    CFStringRef numbered = copyPositional(string, -1, config);
    CFMutableStringRef result = CFStringCreateMutableCopy(NULL, 0, numbered);
    CFRelease(numbered);
    for (int depth = 0; depth < 8; depth++) {    // a variant may hold variables again
        Boolean replaced = false;
        CFStringRef round = CFStringCreateCopy(NULL, result);
        CFIndex shift = 0;
        at = 0;
        automatic = 0;
        while (nextSpec(round, &at, &automatic, config, &spec)) {
            if (!spec.variable) continue;
            CFDictionaryRef rule = CFDictionaryGetValue(config, spec.variable);
            CFStringRef variant = NULL;
            if (rule && spec.argument >= 0 && spec.argument < count) {
                double number = isDouble[spec.argument] ? values[spec.argument].real : (double)(int)values[spec.argument].integer;
                CFStringRef type = CFDictionaryGetValue(rule, CFSTR("NSStringFormatValueTypeKey"));
                if (!isDouble[spec.argument] && type && (CFStringHasPrefix(type, CFSTR("l")) || CFStringHasPrefix(type, CFSTR("q")) || CFStringHasPrefix(type, CFSTR("z")))) number = (double)values[spec.argument].integer;
                if (number == 0) variant = CFDictionaryGetValue(rule, CFSTR("zero"));
                if (!variant) {
                    int status = 0;
                    UPluralRules *rules = uplrules_open(language, &status);
                    if (rules && status <= 0) {
                        UniChar keyword[16];
                        int32_t n = uplrules_select(rules, number, keyword, 16, &status);
                        if (status <= 0 && n > 0) {
                            CFStringRef category = CFStringCreateWithCharacters(NULL, keyword, n);
                            variant = CFDictionaryGetValue(rule, category);
                            CFRelease(category);
                        }
                    }
                    if (rules) uplrules_close(rules);
                }
                if (!variant) variant = CFDictionaryGetValue(rule, CFSTR("other"));
            }
            CFStringRef text = copyPositional(variant ? variant : CFSTR(""), spec.argument, config);
            CFStringReplace(result, CFRangeMake(spec.start + shift, spec.end - spec.start), text);
            shift += CFStringGetLength(text) - (spec.end - spec.start);
            CFRelease(text);
            CFRelease(spec.variable);
            replaced = true;
        }
        CFRelease(round);
        if (!replaced) break;
    }

    // an argument no variant names is still there to be skipped: %n takes one and writes nothing
    Boolean named[MAXIMUM_ARGUMENTS] = {false};
    at = 0;
    automatic = 0;
    while (nextSpec(result, &at, &automatic, config, &spec)) {
        if (spec.argument >= 0 && spec.argument < MAXIMUM_ARGUMENTS) named[spec.argument] = true;
        if (spec.variable) CFRelease(spec.variable);
    }
    for (CFIndex i = count - 1; i >= 0; i--) {
        if (named[i] || isDouble[i]) continue;
        CFStringRef skip = CFStringCreateWithFormat(NULL, NULL, CFSTR("%%%ld$n"), (long)i + 1);
        CFStringInsert(result, 0, skip);
        CFRelease(skip);
    }
    return result;
}
