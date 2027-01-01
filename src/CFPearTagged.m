// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Tagged NSNumbers.  Apple's Foundation makes numbers that fit as tagged pointers on its own (+[NSNumber numberWithInt:] of macOS 26:
// ((value << 8) | 0x27) ^ objc_debug_taggedpointer_obfuscator: tag 3, payload value << 4 | type, type 0..5 = SInt8, SInt16, SInt32,
// SInt64, Float32, Float64) and counts on CoreFoundation to have registered the class of tag 3.  Without it every message to such a
// number crashes.  CoreFoundation's own functions send messages to tagged pointers (CF_IS_OBJC), so these methods answer them without
// calling back into the CF function.  Ours does not make tagged numbers itself.
#include "CFPearCollections.h"

extern void _objc_registerTaggedPointerClass(uint16_t tag, Class cls);
extern uintptr_t objc_debug_taggedpointer_obfuscator;

@interface NSNumber : NSObject
@end
@interface __NSCFNumber : NSNumber
@end

static long long taggedValue(id self, int *type) {
    long long bits = (long long)((uintptr_t)self ^ objc_debug_taggedpointer_obfuscator);
    *type = (int)((bits >> 4) & 0xf) + 1;	// CFNumberType
    return bits >> 8;
}

// the same number as an object of CoreFoundation (+1)
static CFNumberRef heapNumber(id self) {
    int type;
    long long v = taggedValue(self, &type);
    if (type == kCFNumberFloat32Type || type == kCFNumberFloat64Type) {
        double d = (double)v;
        float f = (float)v;
        return CFNumberCreate(NULL, (CFNumberType)type, type == kCFNumberFloat32Type ? (const void *)&f : (const void *)&d);
    }
    SInt8 a = (SInt8)v; SInt16 b = (SInt16)v; SInt32 c = (SInt32)v; SInt64 d = v;
    return CFNumberCreate(NULL, (CFNumberType)type, type == 1 ? (const void *)&a : type == 2 ? (const void *)&b : type == 3 ? (const void *)&c : (const void *)&d);
}

@interface __CFPearTaggedNumber : __NSCFNumber
@end

@implementation __CFPearTaggedNumber
- (Class)class { return objc_getClass("__NSCFNumber"); }
- (id)retain { return self; }
- (oneway void)release {}
- (id)autorelease { return self; }
- (unsigned long)retainCount { return LONG_MAX; }
- (BOOL)allowsWeakReference { return 1; }
- (BOOL)retainWeakReference { return 1; }
- (BOOL)_tryRetain { return 1; }
- (BOOL)_isDeallocating { return 0; }
- (id)copyWithZone:(void *)zone { return self; }
- (unsigned long)_cfTypeID { return CFNumberGetTypeID(); }
- (long)_cfNumberType { int t; taggedValue(self, &t); return t; }
- (const char *)objCType {
    int t;
    taggedValue(self, &t);
    return t == kCFNumberSInt8Type ? "c" : t == kCFNumberSInt16Type ? "s" : t == kCFNumberSInt32Type ? "i" : t == kCFNumberFloat32Type ? "f" : t == kCFNumberFloat64Type ? "d" : "q";
}
- (BOOL)_getValue:(void *)p forType:(long)type {
    int t;
    long long v = taggedValue(self, &t);
    switch (type) {
    case kCFNumberSInt8Type: *(SInt8 *)p = (SInt8)v; return 1;
    case kCFNumberSInt16Type: *(SInt16 *)p = (SInt16)v; return 1;
    case kCFNumberSInt32Type: *(SInt32 *)p = (SInt32)v; return 1;
    case kCFNumberSInt64Type: *(SInt64 *)p = v; return 1;
    case kCFNumberFloat32Type: *(Float32 *)p = (Float32)v; return 1;
    case kCFNumberFloat64Type: *(Float64 *)p = (Float64)v; return 1;
    }
    CFNumberRef n = heapNumber(self);	// the other C types
    BOOL r = CFNumberGetValue(n, (CFNumberType)type, p);
    CFRelease(n);
    return r;
}
- (void)getValue:(void *)p { int t; taggedValue(self, &t); [self _getValue:p forType:t]; }
- (char)charValue { int t; return (char)taggedValue(self, &t); }
- (BOOL)boolValue { int t; return taggedValue(self, &t) != 0; }
- (short)shortValue { int t; return (short)taggedValue(self, &t); }
- (int)intValue { int t; return (int)taggedValue(self, &t); }
- (long)longValue { int t; return (long)taggedValue(self, &t); }
- (long)integerValue { int t; return (long)taggedValue(self, &t); }
- (long long)longLongValue { int t; return taggedValue(self, &t); }
- (unsigned char)unsignedCharValue { int t; return (unsigned char)taggedValue(self, &t); }
- (unsigned short)unsignedShortValue { int t; return (unsigned short)taggedValue(self, &t); }
- (unsigned int)unsignedIntValue { int t; return (unsigned int)taggedValue(self, &t); }
- (unsigned long)unsignedLongValue { int t; return (unsigned long)taggedValue(self, &t); }
- (unsigned long)unsignedIntegerValue { int t; return (unsigned long)taggedValue(self, &t); }
- (unsigned long long)unsignedLongLongValue { int t; return (unsigned long long)taggedValue(self, &t); }
- (float)floatValue { int t; return (float)taggedValue(self, &t); }
- (double)doubleValue { int t; return (double)taggedValue(self, &t); }
- (unsigned long)hash {
    CFNumberRef n = heapNumber(self);
    unsigned long h = CFHash(n);
    CFRelease(n);
    return h;
}
- (long)compare:(id)other {
    CFNumberRef a = heapNumber(self);
    long r = other == self ? 0 : CFNumberCompare(a, (CFNumberRef)other, NULL);	// `other` may be tagged: CF sends it messages
    CFRelease(a);
    return r;
}
- (long)_reverseCompare:(id)other { return -[self compare:other]; }
- (BOOL)isEqualToNumber:(id)other { return other == self || (other && [self compare:other] == 0); }
- (BOOL)isEqual:(id)other {
    if (other == self) return 1;
    if (!other || CFGetTypeID(other) != CFNumberGetTypeID()) return 0;
    return [self compare:other] == 0;
}
- (BOOL)isNSNumber__ { return 1; }
- (id)stringValue { int t; return AUTO(CFStringCreateWithFormat(NULL, NULL, CFSTR("%lld"), taggedValue(self, &t))); }
- (id)description { return [self stringValue]; }
- (id)descriptionWithLocale:(id)locale {
    if (!locale) return [self stringValue];
    CFNumberFormatterRef f = CFNumberFormatterCreate(NULL, (CFLocaleRef)(const void *)locale, kCFNumberFormatterDecimalStyle);
    CFNumberRef n = heapNumber(self);
    CFStringRef s = CFNumberFormatterCreateStringWithNumber(NULL, f, n);
    CFRelease(n);
    CFRelease(f);
    return AUTO(s);
}
@end

__attribute__((constructor)) static void __CFPearRegisterTaggedNumbers(void) {
    _objc_registerTaggedPointerClass(3 /* OBJC_TAG_NSNumber */, objc_getClass("__CFPearTaggedNumber"));
}

// Tagged dates.  macOS answers a tagged pointer (tag 6, class __NSTaggedDate) for a time whose binary exponent is -80 ... 47:
// ((payload << 4) | 0xd) ^ objc_debug_taggedpointer_obfuscator.  The payload is the sign (bit 59), the exponent minus 0x3ef as a
// 7 bit signed number (bits 52-58) and the 52 bits of the fraction; 0 is +0.0 and all ones is -0.0 (which reads back as
// -0x1.fffffffffffffp-17, as on macOS).  From CFDateCreate and decodeTaggedTimeInterval of macOS 26.7.2.
@interface NSDate : NSObject
@end
@interface __NSTaggedDate : NSDate
@end

static Boolean __CFPearTaggedDates;

__attribute__((visibility("hidden"))) uintptr_t __CFPearDateClass;

CF_PRIVATE void __CFPearSetDateClass(CFTypeRef cf) {
    if (__CFPearDateClass) *(uintptr_t *)cf = __CFPearDateClass;
}

// +[NSDate distantPast] and distantFuture are two constant objects on macOS, which CFDateCreate answers for their times.
@interface NSConstantDate : NSDate
@end
static struct { Class isa; double time; } distantPast = {0, -63114076800.0}, distantFuture = {0, 63113904000.0};

static double decodeTime(uint64_t v) {
    if (v == 0) return 0.0;
    union { uint64_t u; double d; } r;
    if (v == UINT64_MAX) { r.u = 0xbeefffffffffffffULL; return r.d; }
    uint64_t low = (v & ((1ULL << 52) - 1)) | ((v << 4) & 0x8000000000000000ULL);
    uint64_t exponent = (uint64_t)((int64_t)(v << 5) >> 5) & 0xfff0000000000000ULL;
    r.u = exponent + low + 0x3ef0000000000000ULL;
    return r.d;
}

CF_PRIVATE CFTypeRef __CFPearTaggedDate(CFAbsoluteTime at) {
    if (!__CFPearTaggedDates) return NULL;
    if (at == distantPast.time) return (CFTypeRef)&distantPast;
    if (at == distantFuture.time) return (CFTypeRef)&distantFuture;
    union { uint64_t u; double d; } t = {.d = at};
    uint64_t v = 0;
    if (t.u == 0x8000000000000000ULL) {
        v = UINT64_MAX;
    } else if (t.u != 0) {
        int exponent = (int)((t.u >> 52) & 0x7ff) - 0x3ef;
        if (exponent < -64 || exponent > 63) return NULL;
        v = ((t.u >> 4) & 0x0800000000000000ULL) | ((uint64_t)(exponent & 0x7f) << 52) | (t.u & ((1ULL << 52) - 1));
        if (v == 0) return NULL;
    }
    return (CFTypeRef)(uintptr_t)(((v << 4) | 0xd) ^ objc_debug_taggedpointer_obfuscator);
}

@implementation __NSTaggedDate
- (double)timeIntervalSinceReferenceDate { return decodeTime((uint64_t)((uintptr_t)self ^ objc_debug_taggedpointer_obfuscator) >> 4); }
- (id)retain { return self; }
- (oneway void)release {}
- (id)autorelease { return self; }
- (unsigned long)retainCount { return LONG_MAX; }
- (BOOL)allowsWeakReference { return 1; }
- (BOOL)retainWeakReference { return 1; }
- (BOOL)_tryRetain { return 1; }
- (BOOL)_isDeallocating { return 0; }
- (id)copyWithZone:(void *)zone { return self; }
- (Class)classForCoder { return objc_getClass("NSDate"); }
@end

@implementation NSConstantDate
- (double)timeIntervalSinceReferenceDate { return ((double *)(void *)self)[1]; }
- (id)retain { return self; }
- (oneway void)release {}
- (id)autorelease { return self; }
- (unsigned long)retainCount { return ULONG_MAX; }
- (id)copyWithZone:(void *)zone { return self; }
- (Class)classForCoder { return objc_getClass("NSDate"); }
@end

__attribute__((constructor)) static void __CFPearRegisterTaggedDates(void) {
    distantPast.isa = distantFuture.isa = objc_getClass("NSConstantDate");
    _objc_registerTaggedPointerClass(6 /* OBJC_TAG_NSDate */, objc_getClass("__NSTaggedDate"));
    __CFPearTaggedDates = 1;
}
