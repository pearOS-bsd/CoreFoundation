// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Tagged pointer strings, as CoreFoundation of macOS 26 (x86_64) makes them (read from its code, checked with tests/parity/spi2.c).
//   tag 2 (OBJC_TAG_NSString): pointer = (payload << 8 | length << 4 | 5) ^ objc_debug_taggedpointer_obfuscator
//       length 0..7: the ASCII bytes; 8, 9: 6 bits a character (index in the table below); 10, 11: 5 bits (the first 32 of the table);
//       the first character is in the highest bits
//   tag 0 (indirect): pointer = (length << 51 | address << 4 | 1) ^ obfuscator: a longer ASCII buffer that outlives the string
#include "CFPearCollections.h"

typedef unsigned long NSUInteger;
typedef unsigned short unichar;

extern void _objc_registerTaggedPointerClass(uint16_t tag, Class cls);
extern uintptr_t objc_debug_taggedpointer_obfuscator;

#define EXPORT __attribute__((visibility("default")))
static const char sixBit[65] = "eilotrm.apdnsIc ufkMShjTRxgC4013bDNvwyUL2O856P-B79AFKEWV_zGJ/HYX";
static BOOL registered;

static int sixIndex(uint8_t c) {
    for (int i = 0; i < 64; i++) if ((uint8_t)sixBit[i] == c) return i;
    return 0xff;
}

EXPORT CFStringRef _CFStringCreateTaggedPointerString(const uint8_t *bytes, CFIndex n) {
    if (n == 0) return CFSTR("");
    if (!registered || n < 0 || n > 11) return NULL;
    uint64_t payload = 0;
    if (n < 8) {
        for (CFIndex i = 0; i < n; i++) {
            if (bytes[i] & 0x80) return NULL;
            payload |= (uint64_t)bytes[i] << (8 * i);
        }
    } else {
        int bits = n < 10 ? 6 : 5;
        for (CFIndex i = 0; i < n; i++) {
            int x = sixIndex(bytes[i]);
            if (x >= 1 << bits) return NULL;
            payload = payload << bits | x;
        }
    }
    return (CFStringRef)(uintptr_t)((payload << 8 | (uint64_t)n << 4 | 5) ^ objc_debug_taggedpointer_obfuscator);
}

EXPORT CFStringRef _CFStringCreateIndirectASCIITaggedPointerString(const uint8_t *bytes, CFIndex n) {
    CFStringRef s = _CFStringCreateTaggedPointerString(bytes, n);
    if (s) return s;
    uintptr_t address = (uintptr_t)bytes;
    if (!registered || (address & 0x0f00000000000000ull) || (unsigned long)n >= 0x2000) return NULL;
    return (CFStringRef)(uintptr_t)(((uint64_t)(address & 0x7fffffffffffull) << 4 | (uint64_t)n << 51 | 1) ^ objc_debug_taggedpointer_obfuscator);
}

EXPORT const uint8_t *_CFIndirectTaggedPointerStringGetContents(CFStringRef s, uint16_t *length) {
    uint64_t p = (uintptr_t)s ^ objc_debug_taggedpointer_obfuscator;
    int shift = (p & 0xe) == 0xe ? 12 : 4;
    if (length) *length = (uint16_t)(p >> shift >> 47);
    return (const uint8_t *)(uintptr_t)((p >> shift) & 0x7fffffffffffull);
}

EXPORT CFIndex _NSTaggedPointerStringGetBytes(CFStringRef s, uint8_t *out) {
    uint64_t p = (uintptr_t)s ^ objc_debug_taggedpointer_obfuscator;
    p >>= (p & 0xe) == 0xe ? 12 : 4;
    unsigned n = p & 0xf;
    p >>= 4;
    if (n < 8) {
        memcpy(out, &p, 8);
        return n;
    }
    int bits = n < 10 ? 6 : 5;
    for (unsigned i = n; i; i--, p >>= bits) out[i - 1] = sixBit[p & ((1 << bits) - 1)];
    return n;
}

// the characters of either kind; buffer holds a direct string
static const uint8_t *contents(id self, uint8_t *buffer, NSUInteger *length) {
    uint64_t p = (uintptr_t)self ^ objc_debug_taggedpointer_obfuscator;
    if ((p & 7) == 1) {
        *length = p >> 51;
        return (const uint8_t *)(uintptr_t)((p >> 4) & 0x7fffffffffffull);
    }
    *length = (p >> 4) & 0xf;
    _NSTaggedPointerStringGetBytes((CFStringRef)self, buffer);
    return buffer;
}

// the same characters as a CF string that is not tagged (+1): for the functions that look into a string
static CFStringRef heapString(id self) {
    uint8_t b[16];
    NSUInteger n;
    const uint8_t *c = contents(self, b, &n);
    CFMutableStringRef m = CFStringCreateMutable(NULL, 0);
    for (NSUInteger i = 0; i < n; i++) {
        UniChar u = c[i];
        CFStringAppendCharacters(m, &u, 1);
    }
    return m;
}

@interface NSString : NSObject
@end
@interface NSException : NSObject
+ (void)raise:(NSString *)name format:(NSString *)format, ...;
@end
extern NSString *const NSRangeException;
#define NSMakeRange(l, n) ((NSRange){ (l), (n) })

#define TAGGED_METHODS \
+ (void)_setAsTaggedStringClass { } \
- (Class)classForCoder { return objc_getClass("NSString"); } \
- (id)retain { return self; } \
- (oneway void)release {} \
- (id)autorelease { return self; } \
- (unsigned long)retainCount { return LONG_MAX; } \
- (BOOL)allowsWeakReference { return 1; } \
- (BOOL)retainWeakReference { return 1; } \
- (BOOL)_tryRetain { return 1; } \
- (BOOL)_isDeallocating { return 0; } \
- (id)copy { return self; } \
- (id)copyWithZone:(void *)zone { return self; } \
- (id)mutableCopyWithZone:(void *)zone { \
    CFStringRef h = heapString(self); \
    CFMutableStringRef m = CFStringCreateMutableCopy(NULL, 0, h); \
    CFRelease(h); \
    return (id)m; \
} \
- (unsigned long)_cfTypeID { return CFStringGetTypeID(); } \
- (BOOL)isNSString__ { return 1; } \
- (NSUInteger)length { uint8_t b[16]; NSUInteger n; contents(self, b, &n); return n; } \
- (unichar)characterAtIndex:(NSUInteger)i { \
    uint8_t b[16]; NSUInteger n; const uint8_t *c = contents(self, b, &n); \
    if (i >= n) [NSException raise:NSRangeException format:@"-[NSTaggedPointerString characterAtIndex:]: Range or index out of bounds"]; \
    return c[i]; \
} \
- (void)getCharacters:(unichar *)out range:(NSRange)r { \
    uint8_t b[16]; NSUInteger n; const uint8_t *c = contents(self, b, &n); \
    if (r.location > n || r.length > n - r.location) [NSException raise:NSRangeException format:@"-[NSTaggedPointerString getCharacters:range:]: Range or index out of bounds"]; \
    for (NSUInteger i = 0; i < r.length; i++) out[i] = c[r.location + i]; \
} \
- (void)getCharacters:(unichar *)out { [self getCharacters:out range:NSMakeRange(0, [self length])]; } \
- (const unichar *)_fastCharacterContents { return NULL; } \
- (const char *)_fastCStringContents:(BOOL)terminated { return NULL; } \
- (CFStringEncoding)_fastestEncodingInCFStringEncoding { return kCFStringEncodingASCII; } \
- (CFStringEncoding)_smallestEncodingInCFStringEncoding { return kCFStringEncodingASCII; } \
- (BOOL)_encodingCantBeStoredInEightBitCFString { return 0; } \
- (BOOL)_getCString:(char *)out maxLength:(NSUInteger)max encoding:(CFStringEncoding)encoding { \
    CFStringRef h = heapString(self); \
    BOOL r = CFStringGetCString(h, out, max + 1, encoding); \
    CFRelease(h); \
    return r; \
} \
- (unsigned long)hash { CFStringRef h = heapString(self); unsigned long x = CFHash(h); CFRelease(h); return x; } \
- (BOOL)isEqualToString:(id)other { \
    if (other == self) return 1; \
    if (!other) return 0; \
    CFStringRef h = heapString(self); \
    BOOL r = CFStringCompare(h, (CFStringRef)other, 0) == kCFCompareEqualTo; \
    CFRelease(h); \
    return r; \
} \
- (BOOL)isEqual:(id)other { \
    if (other == self) return 1; \
    if (!other || CFGetTypeID((CFTypeRef)other) != CFStringGetTypeID()) return 0; \
    return [self isEqualToString:other]; \
} \
- (id)description { return self; }

EXPORT @interface NSTaggedPointerString : NSString
@end
@implementation NSTaggedPointerString
TAGGED_METHODS
@end

EXPORT @interface NSIndirectTaggedPointerString : NSString
@end
@implementation NSIndirectTaggedPointerString
TAGGED_METHODS
@end

__attribute__((constructor)) static void __CFPearRegisterTaggedStrings(void) {
    _objc_registerTaggedPointerClass(2 /* OBJC_TAG_NSString */, objc_getClass("NSTaggedPointerString"));
    _objc_registerTaggedPointerClass(0 /* OBJC_TAG_NSAtom, the indirect strings */, objc_getClass("NSIndirectTaggedPointerString"));
    registered = 1;
}
