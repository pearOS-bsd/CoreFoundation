// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The rest of the private names Foundation and AppKit import: binary property list strings, forwarding of URL calls to CoreServicesInternal,
// part of speech of a token, the predicate policy, preference leftovers.  As CoreFoundation of macOS 26.7.2 (decompiled);
// tests/parity/spi3.c compares.  The names in Mach-O carry one more underscore.
#include <CoreFoundation/CoreFoundation.h>
typedef struct __CFStringTokenizer *CFStringTokenizerRef;
extern CFRange CFStringTokenizerGetCurrentTokenRange(CFStringTokenizerRef);
#include <os/lock.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <string.h>

#define EXPORT __attribute__((visibility("default")))

// ---------------------------------------------------------------- strings of a binary property list

typedef CFTypeRef (^Characters)(const void *bytes, uint64_t count);

// the count after a marker byte 0x.F, and the first byte of the characters; NULL when it does not fit
static const uint8_t *counted(const uint8_t *end, const uint8_t *marker, uint64_t *count) {
    const uint8_t *p = marker + 1;
    uint64_t n = *marker & 0xf;
    if (n == 0xf) {
        if (p > end || (*p & 0xf0) != 0x10) return NULL;
        unsigned power = *p & 0xf;
        uint64_t size = 1ULL << power;
        const uint8_t *digits = marker + 2;
        p = digits + size;
        if (p - 1 > end) return NULL;
        n = 0;
        if (power < 8) for (uint64_t i = 0; i < size; i++) n = n << 8 | digits[i];
        if (size == 8 && (int64_t)n < 0) return NULL;
    }
    *count = n;
    return p;
}

EXPORT CFTypeRef __CFBinaryPlistParseASCIIString(const uint8_t *data, uint64_t length, const uint8_t *marker, Characters make) {
    if (marker == (const uint8_t *)-1) return NULL;
    const uint8_t *end = data + length;
    uint64_t n;
    const uint8_t *p = counted(end, marker, &n);
    if (!p || n > UINT64_MAX - (uintptr_t)p || p + (n - 1) > end) return NULL;
    return make(p, n);
}

EXPORT CFTypeRef __CFBinaryPlistParseUnicode16String(const uint8_t *data, uint64_t length, const uint8_t *marker, Characters make) {
    if (marker == (const uint8_t *)-1) return NULL;
    const uint8_t *end = data + length;
    uint64_t n;
    const uint8_t *p = counted(end, marker, &n);
    if (!p || n > (UINT64_MAX - (uintptr_t)p) / 2 || p + (n - 1) + n > end) return NULL;
    return make(p, n);
}

// ---------------------------------------------------------------- mapped string tables

// The tables of localized strings that are kept mapped and referred to by number.  Apple's CoreFoundation adds one when it reads a binary
// .strings file lazily; the reader here makes ordinary dictionaries, so the list stays empty and no such number is ever handed out.
static os_unfair_lock mappedLock = OS_UNFAIR_LOCK_INIT;
static CFMutableArrayRef mapped;

EXPORT CFTypeRef _CFBundleGetMappedStringsFile(CFIndex index) {
    os_unfair_lock_lock(&mappedLock);
    CFTypeRef table = mapped && index >= 0 && index < CFArrayGetCount(mapped) ? CFArrayGetValueAtIndex(mapped, index) : NULL;
    os_unfair_lock_unlock(&mappedLock);
    return table;
}

// ---------------------------------------------------------------- URL calls that are CoreServicesInternal's

static void *internal(const char *name) {
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ handle = dlopen("/System/Library/PrivateFrameworks/CoreServicesInternal.framework/Versions/A/CoreServicesInternal", RTLD_LAZY); });
    return handle ? dlsym(handle, name) : NULL;
}

// the arguments go over as they are (integers and pointers; up to eight of them)
typedef long W;
#define FORWARD(mine, theirs) \
    EXPORT W pear##mine(W a, W b, W c, W d, W e, W f, W g, W h) __asm__("_" #mine); \
    EXPORT W pear##mine(W a, W b, W c, W d, W e, W f, W g, W h) { \
        static W (*call)(W, W, W, W, W, W, W, W); \
        if (!call) call = internal(theirs); \
        return call ? call(a, b, c, d, e, f, g, h) : 0; \
    }
FORWARD(_CFURLBookmarkDataCompare, "_CFURLCompareBookmarkData")
FORWARD(_CFURLCreateByResolvingAliasFile, "_URLCreateByResolvingAliasFile")
FORWARD(_CFURLReplaceObject, "_URLReplaceObject")

EXPORT CFStringRef __CFURLCreatePathForFileID(int64_t volume, int64_t file) {
    CFStringRef (*call)(CFAllocatorRef, int64_t, int64_t, CFErrorRef *) = internal("_FSCreatePathForFileID");
    return call ? call(kCFAllocatorDefault, volume, file, NULL) : NULL;
}

EXPORT void pearNoteMoved(CFURLRef, CFURLRef) __asm__("__CFURLNoteSecurityScopedResourceMoved");
EXPORT void pearNoteMoved(CFURLRef from, CFURLRef to) {
    void (*call)(CFURLRef, CFURLRef) = internal("_FSURLNoteSecurityScopedResourceMoved");
    if (call) call(from, to);
}

// Foundation hands over a string it has already parsed, with the ranges of its parts; the URL objects here parse for themselves
EXPORT CFURLRef _CFURLCreateWithRangesAndFlags(CFStringRef string, const CFRange *ranges, uint8_t count, uint32_t flags, CFURLRef base) {
    (void)ranges, (void)count, (void)flags;
    return CFURLCreateWithString(NULL, string, base);
}

// ---------------------------------------------------------------- the language tokenizer

// The tokenizer here has no language model.  On macOS these calls are one line each: CoreNLP's function of the same name on the
// NLStringTokenizer that CoreFoundation's object wraps, with the other arguments as they came.  Without CoreNLP they answer 0.
extern CFTypeRef __CFPearTokenizerLanguage(CFStringTokenizerRef, CFTypeRef (*)(CFAllocatorRef, CFStringRef, CFRange, CFOptionFlags, CFLocaleRef), long (*)(CFTypeRef, CFIndex));

static void *naturalLanguage(const char *name) {
    static void *library;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ library = dlopen("/System/Library/PrivateFrameworks/CoreNLP.framework/Versions/A/CoreNLP", RTLD_LAZY); });
    return library ? dlsym(library, name) : NULL;
}

static CFTypeRef languageTokenizer(CFStringTokenizerRef tokenizer) {
    return __CFPearTokenizerLanguage(tokenizer, naturalLanguage("NLStringTokenizerCreate"), naturalLanguage("NLStringTokenizerGoToTokenAtIndex"));
}

// eight words after the tokenizer, registers and stack: the longest of these (GetDerivedTokens) has nine arguments
#define FORWARD(name, call) \
    EXPORT long name(CFStringTokenizerRef tokenizer, long a, long b, long c, long d, long e, long f_, long g, long h) { \
        long (*f)(CFTypeRef, long, long, long, long, long, long, long, long) = naturalLanguage(call); \
        CFTypeRef language = f ? languageTokenizer(tokenizer) : NULL; \
        return language ? f(language, a, b, c, d, e, f_, g, h) : 0; \
    }
FORWARD(_CFStringTokenizerTokenize, "_NLStringTokenizerTokenize")
FORWARD(_CFStringTokenizerTokenizeCompoundWord, "_NLStringTokenizerTokenizeCompoundWord")
FORWARD(_CFStringTokenizerTokenizeWithTranscriptions, "_NLStringTokenizerTokenizeWithTranscriptions")
FORWARD(_CFStringTokenizerCreateNamePartsArrayWithString, "_NLStringTokenizerCreateNamePartsArrayWithString")
FORWARD(_CFStringTokenizerGetDerivedTokens, "_NLStringTokenizerGetDerivedTokens")
FORWARD(_CFStringTokenizerCreateCurrentTokenLemma, "_NLStringTokenizerCreateCurrentTokenLemma")
FORWARD(_CFStringTokenizerGetCurrentTokenPartOfSpeech, "_NLStringTokenizerGetCurrentTokenPartOfSpeech")

// ---------------------------------------------------------------- preferences

// Foundation says that the program has a standard user defaults object
static Boolean standardUserDefaults;
EXPORT void _CFPreferencesRegisterStandardUserDefaultsExists(void) { standardUserDefaults = true; }
