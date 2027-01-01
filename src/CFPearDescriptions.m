// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// -description of the collections, in the text of Apple's CoreFoundation (the old property list style), from
// -[NSDictionary descriptionWithLocale:indent:], -[NSArray ...] and -[NSSet ...] of macOS 26 (decompiled): four spaces per level (at
// most 100); a dictionary's keys sorted by -compare: when all of them are strings; strings (and the -description of other objects) in
// their property list spelling (-_stringRepresentation of Foundation's NSString); nested collections one level deeper.
#include "CFPearCollections.h"

@interface NSObject (PearDescription)
- (id)_stringRepresentation;
- (id)descriptionWithLocale:(id)locale;
- (id)descriptionWithLocale:(id)locale indent:(unsigned long)level;
- (long)compare:(id)other;
@end

extern Boolean _NSIsNSString(const void *), _NSIsNSDictionary(const void *), _NSIsNSArray(const void *), _NSIsNSData(const void *);

static id quoted(id s) { return s && [s respondsToSelector:sel_registerName("_stringRepresentation")] ? [s _stringRepresentation] : s; }

static id text(id o, id locale, unsigned long level) {
    id s;
    if (_NSIsNSString(o)) s = quoted(o);
    else if (_NSIsNSDictionary(o) || _NSIsNSArray(o)) s = [o descriptionWithLocale:locale indent:level + 1];
    else if (_NSIsNSData(o)) s = [o description];
    else s = quoted([o description]);
    return s ? s : (id)CFSTR("(null)");
}

static void indentation(CFMutableStringRef s, unsigned long level) {
    for (unsigned long i = 0; i < level; i++) CFStringAppend(s, CFSTR("    "));
}

// the elements of an array or a set between `open` and `close`
static id list(id collection, id locale, unsigned long level, CFStringRef open, CFStringRef close) {
    if (level > 100) level = 100;
    CFMutableStringRef out = CFStringCreateMutable(NULL, 0);
    unsigned long n;
    id *objects = __CFPearObjects(collection, &n);
    indentation(out, level);
    CFStringAppend(out, open);
    for (unsigned long i = 0; i < n; i++) {
        indentation(out, level + 1);
        CFStringAppend(out, (CFStringRef)text(objects[i], locale, level));
        CFStringAppend(out, i + 1 < n ? CFSTR(",\n") : CFSTR("\n"));
    }
    indentation(out, level);
    CFStringAppend(out, close);
    free(objects);
    return AUTO(out);
}

id __CFPearListDescription(id collection, id locale, unsigned long level, CFStringRef open, CFStringRef close) { return list(collection, locale, level, open, close); }

@implementation NSArray (PearDescription)
- (id)description { return [self descriptionWithLocale:nil indent:0]; }
- (id)descriptionWithLocale:(id)locale { return [self descriptionWithLocale:locale indent:0]; }
- (id)descriptionWithLocale:(id)locale indent:(unsigned long)level { return list(self, locale, level, CFSTR("(\n"), CFSTR(")")); }
@end

@implementation NSSet (PearDescription)
- (id)description { return [self descriptionWithLocale:nil indent:0]; }
- (id)descriptionWithLocale:(id)locale { return [self descriptionWithLocale:locale indent:0]; }
- (id)descriptionWithLocale:(id)locale indent:(unsigned long)level { return list(self, locale, level, CFSTR("{(\n"), CFSTR(")}")); }
@end

@implementation NSDictionary (PearDescription)
- (id)description { return [self descriptionWithLocale:nil indent:0]; }
- (id)descriptionWithLocale:(id)locale { return [self descriptionWithLocale:locale indent:0]; }
- (id)descriptionWithLocale:(id)locale indent:(unsigned long)level {
    if (level > 100) level = 100;
    unsigned long n, i;
    id *keys = __CFPearObjects(self, &n);
    for (i = 0; i < n && _NSIsNSString(keys[i]) && [keys[i] respondsToSelector:sel_registerName("compare:")]; i++) {}
    if (i == n && n > 1) {
        CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
        for (i = 0; i < n; i++) CFArrayAppendValue(a, keys[i]);
        id sorted = [(NSArray *)a sortedArrayUsingSelector:sel_registerName("compare:")];
        for (i = 0; i < n; i++) keys[i] = [sorted objectAtIndex:i];
        CFRelease(a);
    }
    CFMutableStringRef out = CFStringCreateMutable(NULL, 0);
    indentation(out, level);
    CFStringAppend(out, CFSTR("{\n"));
    for (i = 0; i < n; i++) {
        indentation(out, level + 1);
        CFStringAppend(out, (CFStringRef)text(keys[i], locale, level));
        CFStringAppend(out, CFSTR(" = "));
        CFStringAppend(out, (CFStringRef)text([self objectForKey:keys[i]], locale, level));
        CFStringAppend(out, CFSTR(";\n"));
    }
    indentation(out, level);
    CFStringAppend(out, CFSTR("}"));
    free(keys);
    return AUTO(out);
}
@end

// On macOS the arrays and dictionaries of CF objects and the dates are objects to CoreFoundation too: CFCopyDescription and %@ answer
// their -description.  Here they are CF objects under those class names, so CFRuntime.c asks this first; NULL: describe as CF.
extern __attribute__((visibility("hidden"))) uintptr_t __CFPearConcreteClass[2][2];
__attribute__((visibility("hidden"))) CFStringRef __CFPearCopyObjectDescription(CFTypeRef cf, CFDictionaryRef options) {
    CFTypeID type = CFGetTypeID(cf);
    uintptr_t isa = *(const uintptr_t *)cf;
    if (type != CFDateGetTypeID() && isa != __CFPearConcreteClass[0][0] && isa != __CFPearConcreteClass[0][1] && isa != __CFPearConcreteClass[1][0] && isa != __CFPearConcreteClass[1][1]) return NULL;
    id o = (id)cf;
    id s = options && [o respondsToSelector:@selector(descriptionWithLocale:)] ? [o descriptionWithLocale:(id)options] : [o description];
    return (CFStringRef)[s copy];
}
