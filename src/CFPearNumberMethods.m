// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The NSNumber methods of __NSCFNumber and __NSCFBoolean, which Apple's classes implement themselves.  Under Apple's Foundation the
// superclass is Foundation's abstract NSNumber: without these a getter calls itself for ever (the Finder's first LaunchServices query
// spun in -[NSNumber unsignedLongLongValue]).
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <objc/message.h>

typedef signed char PearBOOL;
#define SEND(type, obj, name) (((type (*)(id, SEL))objc_msgSend)(obj, sel_registerName(name)))

@interface __NSCFNumber
@end
@interface __NSCFBoolean
@end

static long long asInt(CFTypeRef n) {
    if (CFNumberIsFloatType((CFNumberRef)n)) { double d = 0; CFNumberGetValue((CFNumberRef)n, kCFNumberDoubleType, &d); return (long long)d; }
    struct { long long high; unsigned long long low; } wide = {0, 0};
    CFNumberGetValue((CFNumberRef)n, (CFNumberType)17 /* kCFNumberSInt128Type */, &wide);
    return (long long)wide.low;
}
static unsigned long long asUnsigned(CFTypeRef n) {
    if (CFNumberIsFloatType((CFNumberRef)n)) { double d = 0; CFNumberGetValue((CFNumberRef)n, kCFNumberDoubleType, &d); return d < 0 ? (unsigned long long)(long long)d : (unsigned long long)d; }
    return (unsigned long long)asInt(n);
}

#define NUMBER (CFTypeRef)(void *)self
@implementation __NSCFNumber (PearNumberValues)
- (char)charValue { return (char)asInt(NUMBER); }
- (unsigned char)unsignedCharValue { return (unsigned char)asInt(NUMBER); }
- (short)shortValue { return (short)asInt(NUMBER); }
- (unsigned short)unsignedShortValue { return (unsigned short)asInt(NUMBER); }
- (int)intValue { return (int)asInt(NUMBER); }
- (unsigned int)unsignedIntValue { return (unsigned int)asInt(NUMBER); }
- (long)longValue { return (long)asInt(NUMBER); }
- (unsigned long)unsignedLongValue { return (unsigned long)asUnsigned(NUMBER); }
- (unsigned long long)unsignedLongLongValue { return asUnsigned(NUMBER); }
- (long)integerValue { return (long)asInt(NUMBER); }
- (unsigned long)unsignedIntegerValue { return (unsigned long)asUnsigned(NUMBER); }
- (float)floatValue { double d = 0; CFNumberGetValue((CFNumberRef)NUMBER, kCFNumberDoubleType, &d); return (float)d; }
- (PearBOOL)boolValue { double d = 0; CFNumberGetValue((CFNumberRef)NUMBER, kCFNumberDoubleType, &d); return d != 0; }
- (PearBOOL)isEqualToNumber:(id)other { return other && CFNumberCompare((CFNumberRef)NUMBER, (CFNumberRef)(void *)other, NULL) == kCFCompareEqualTo; }
- (PearBOOL)isEqual:(id)other {
    if (other == (id)self) return 1;
    if (!other || (CFGetTypeID((CFTypeRef)(void *)other) != CFNumberGetTypeID() && CFGetTypeID((CFTypeRef)(void *)other) != CFBooleanGetTypeID())) return 0;
    return SEND(PearBOOL, other, "boolValue") == [self boolValue] && SEND(double, other, "doubleValue") == SEND(double, (id)self, "doubleValue");
}
- (id)copyWithZone:(void *)zone { return (id)(void *)CFRetain(NUMBER); }
- (id)descriptionWithLocale:(id)locale {
    if (!locale) return SEND(id, (id)self, "description");
    CFNumberFormatterRef f = CFNumberFormatterCreate(NULL, (CFLocaleRef)(void *)locale, kCFNumberFormatterDecimalStyle);
    CFStringRef s = f ? CFNumberFormatterCreateStringWithNumber(NULL, f, (CFNumberRef)NUMBER) : NULL;
    if (f) CFRelease(f);
    return s ? (id)(void *)CFAutorelease(s) : SEND(id, (id)self, "description");
}
- (id)stringValue { return SEND(id, (id)self, "description"); }
@end

#define TRUTH (CFBooleanGetValue((CFBooleanRef)(void *)self) ? 1 : 0)
@implementation __NSCFBoolean (PearNumberValues)
- (char)charValue { return TRUTH; }
- (unsigned char)unsignedCharValue { return TRUTH; }
- (short)shortValue { return TRUTH; }
- (unsigned short)unsignedShortValue { return TRUTH; }
- (int)intValue { return TRUTH; }
- (unsigned int)unsignedIntValue { return TRUTH; }
- (long)longValue { return TRUTH; }
- (unsigned long)unsignedLongValue { return TRUTH; }
- (long long)longLongValue { return TRUTH; }
- (unsigned long long)unsignedLongLongValue { return TRUTH; }
- (long)integerValue { return TRUTH; }
- (unsigned long)unsignedIntegerValue { return TRUTH; }
- (float)floatValue { return TRUTH; }
- (double)doubleValue { return TRUTH; }
- (PearBOOL)isEqualToNumber:(id)other { return other && SEND(double, other, "doubleValue") == TRUTH; }
- (PearBOOL)isEqual:(id)other { return other == (id)self; }
- (long)compare:(id)other { double o = SEND(double, other, "doubleValue"); return TRUTH < o ? -1 : TRUTH > o; }
- (id)copyWithZone:(void *)zone { return (id)self; }
- (id)stringValue { return SEND(id, (id)self, "description"); }
- (id)descriptionWithLocale:(id)locale { return SEND(id, (id)self, "description"); }
@end
