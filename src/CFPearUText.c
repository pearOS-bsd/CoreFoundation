// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// ICU UText over CF strings and attributed strings (CFStringOpenUText and its siblings): a provider that reads the characters in chunks; the
// mutable ones can replace and copy.  Native indices are UTF-16 indices.  tests/parity/spi3.c compares it with Apple's.
#include <CoreFoundation/CoreFoundation.h>
#include "CFAttributedString.h"
#include <_foundation_unicode/utext.h>
#include <string.h>

#define EXPORT __attribute__((visibility("default")))
enum { kChunk = 64, kAttributed = 16, kWritable = 1 << UTEXT_PROVIDER_WRITABLE };

static CFStringRef stringOf(const UText *t) {
    return (t->providerProperties & kAttributed) ? CFAttributedStringGetString((CFAttributedStringRef)t->context) : (CFStringRef)t->context;
}
static int64_t pinned(int64_t i, int64_t length) { return i < 0 ? 0 : i > length ? length : i; }

static int64_t U_CALLCONV nativeLength(UText *t) { return CFStringGetLength(stringOf(t)); }

static void forget(UText *t) { t->chunkNativeStart = t->chunkNativeLimit = 0; t->chunkLength = t->chunkOffset = t->nativeIndexingLimit = 0; }

static UBool U_CALLCONV chunk(UText *t, int64_t index, UBool forward) {
    CFStringRef s = stringOf(t);
    int64_t length = CFStringGetLength(s);
    index = pinned(index, length);
    int64_t start = forward ? index : index - kChunk;
    if (start > length - kChunk) start = length - kChunk;
    if (start < 0) start = 0;
    int64_t limit = start + kChunk > length ? length : start + kChunk;
    UniChar *buffer = (UniChar *)t->pExtra;
    CFStringGetCharacters(s, CFRangeMake(start, limit - start), buffer);
    t->chunkContents = (const UChar *)buffer;
    t->chunkNativeStart = start;
    t->chunkNativeLimit = limit;
    t->chunkLength = t->nativeIndexingLimit = (int32_t)(limit - start);
    t->chunkOffset = (int32_t)(index - start);
    return forward ? index < length : index > 0;
}

static int32_t U_CALLCONV extract(UText *t, int64_t from, int64_t to, UChar *out, int32_t capacity, UErrorCode *error) {
    if (U_FAILURE(*error)) return 0;
    if (capacity < 0 || (!out && capacity > 0) || from > to) { *error = U_ILLEGAL_ARGUMENT_ERROR; return 0; }
    CFStringRef s = stringOf(t);
    int64_t length = CFStringGetLength(s);
    from = pinned(from, length);
    to = pinned(to, length);
    // a surrogate pair is not cut in two: an end inside one moves back to its start
    if (from > 0 && from < length && CFStringIsSurrogateLowCharacter(CFStringGetCharacterAtIndex(s, from)) && CFStringIsSurrogateHighCharacter(CFStringGetCharacterAtIndex(s, from - 1))) from--;
    if (to > 0 && to < length && CFStringIsSurrogateLowCharacter(CFStringGetCharacterAtIndex(s, to)) && CFStringIsSurrogateHighCharacter(CFStringGetCharacterAtIndex(s, to - 1))) to--;
    int32_t n = (int32_t)(to - from), copy = n < capacity ? n : capacity;
    if (copy > 0) CFStringGetCharacters(s, CFRangeMake(from, copy), (UniChar *)out);
    chunk(t, from + copy, true);
    if (n < capacity) out[n] = 0;
    else if (n == capacity) *error = U_STRING_NOT_TERMINATED_WARNING;
    else *error = U_BUFFER_OVERFLOW_ERROR;
    return n;
}

static void replaceRange(const UText *t, CFRange r, CFStringRef with) {
    if (t->providerProperties & kAttributed) CFAttributedStringReplaceString((CFMutableAttributedStringRef)t->context, r, with);
    else CFStringReplace((CFMutableStringRef)t->context, r, with);
}

static int32_t U_CALLCONV replace(UText *t, int64_t from, int64_t to, const UChar *text, int32_t n, UErrorCode *error) {
    if (U_FAILURE(*error)) return 0;
    if (!(t->providerProperties & kWritable)) { *error = U_NO_WRITE_PERMISSION; return 0; }
    if (!text && n != 0) { *error = U_ILLEGAL_ARGUMENT_ERROR; return 0; }
    if (from > to) { *error = U_INDEX_OUTOFBOUNDS_ERROR; return 0; }
    int64_t length = CFStringGetLength(stringOf(t));
    from = pinned(from, length);
    to = pinned(to, length);
    if (n < 0) for (n = 0; text[n]; n++) {}
    CFStringRef with = CFStringCreateWithCharacters(NULL, (const UniChar *)text, n);
    replaceRange(t, CFRangeMake(from, to - from), with);
    CFRelease(with);
    forget(t);
    chunk(t, from + n, true);
    return (int32_t)(n - (to - from));
}

static void U_CALLCONV copy(UText *t, int64_t from, int64_t to, int64_t dest, UBool move, UErrorCode *error) {
    if (U_FAILURE(*error)) return;
    if (!(t->providerProperties & kWritable)) { *error = U_NO_WRITE_PERMISSION; return; }
    int64_t length = CFStringGetLength(stringOf(t));
    from = pinned(from, length);
    to = pinned(to, length);
    dest = pinned(dest, length);
    if (from > to || (dest > from && dest < to)) { *error = U_INDEX_OUTOFBOUNDS_ERROR; return; }
    CFStringRef piece = CFStringCreateWithSubstring(NULL, stringOf(t), CFRangeMake(from, to - from));
    int64_t n = to - from;
    replaceRange(t, CFRangeMake(dest, 0), piece);
    if (move) {
        replaceRange(t, CFRangeMake(dest <= from ? from + n : from, n), CFSTR(""));
        if (dest > from) dest -= n;
    }
    CFRelease(piece);
    forget(t);
    chunk(t, dest + n, true);
}

static UText *U_CALLCONV clone(UText *dest, const UText *src, UBool deep, UErrorCode *error);
static void U_CALLCONV closeText(UText *t) {
    if (t->context) CFRelease(t->context);
    t->context = NULL;
}

static const UTextFuncs funcs = {
    sizeof(UTextFuncs), 0, 0, 0, clone, nativeLength, chunk, extract, replace, copy, NULL, NULL, closeText, NULL, NULL, NULL,
};

static UText *openProvider(CFTypeRef string, int32_t properties, UText *t, UErrorCode *error) {
    t = utext_setup(t, kChunk * sizeof(UniChar), error);
    if (!t || U_FAILURE(*error)) return NULL;
    t->providerProperties = properties;
    t->context = CFRetain(string);
    t->pFuncs = &funcs;
    forget(t);
    return t;
}

static UText *U_CALLCONV clone(UText *dest, const UText *src, UBool deep, UErrorCode *error) {
    if (U_FAILURE(*error)) return NULL;
    CFTypeRef string = src->context;
    CFTypeRef own = NULL;
    if (deep) own = (src->providerProperties & kAttributed) ? (CFTypeRef)CFAttributedStringCreateMutableCopy(NULL, 0, string)
                                                             : (CFTypeRef)CFStringCreateMutableCopy(NULL, 0, string);
    int64_t at = utext_getNativeIndex(src);
    UText *t = openProvider(own ? own : string, src->providerProperties, dest, error);
    if (own) CFRelease(own);
    if (t) chunk(t, at, true);
    return t;
}

static UText *openText(UText *t, CFTypeRef string, int32_t properties) {
    UErrorCode error = U_ZERO_ERROR;
    return string ? openProvider(string, properties, t, &error) : NULL;
}

// the UText comes first (NULL: ICU makes one)
EXPORT UText *CFStringOpenUText(UText *t, CFStringRef s) { return openText(t, s, 0); }
EXPORT UText *CFMutableStringOpenUText(UText *t, CFMutableStringRef s) { return openText(t, s, kWritable); }
EXPORT UText *CFAttributedStringOpenUText(UText *t, CFAttributedStringRef s) { return openText(t, s, kAttributed); }
EXPORT UText *CFMutableAttributedStringOpenUText(UText *t, CFMutableAttributedStringRef s) { return openText(t, s, kAttributed | kWritable); }
