// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Bidirectional levels of an attributed string (CFAttributedStringGetBidiLevels...), as CoreFoundation of macOS 26.7.2 does it (decompiled), with
// the ICU of the system: per paragraph; NSWritingDirection attributes become embedding / override / isolate controls and a link whose text is a URL
// is isolated; compared with Apple's by tests/parity/spi3.c.
#include <CoreFoundation/CoreFoundation.h>
#include "CFAttributedString.h"
#include <_foundation_unicode/uchar.h>
#include <_foundation_unicode/ubidi.h>
#include <stdlib.h>
#include <string.h>

#define EXPORT __attribute__((visibility("default")))

// calls of Apple's ICU that its public headers do not declare
extern void ubidi_setParaWithControls(UBiDi *, const UChar *, int32_t length, UBiDiLevel, const int32_t *offsets, int32_t count, const int32_t *, const UChar *const *strings, UErrorCode *);
extern void ubidi_setContext(UBiDi *, const UChar *prologue, int32_t proLength, const UChar *epilogue, int32_t epiLength, UErrorCode *);

enum { kDepth = 9 };

static UChar openingControl(long value) {	// NSWritingDirection (NSLink is 8, a first-strong isolate) -> control character
    static const UChar table[10] = {0x202a, 0x202b, 0x202d, 0x202e, 0x202c, 0x2066, 0x2067, 0, 0x2068, 0x2069};
    return value >= 0 && value < 10 ? table[value] : 0;
}
static UChar closingControl(UChar open) {
    if (open >= 0x202a && open <= 0x202e) return 0x202c;
    return open >= 0x2066 && open <= 0x2068 ? 0x2069 : 0;
}

// a link's text is isolated when it is one word that is more than a scheme's characters and parses as a URL
static Boolean linkText(const UChar *text, CFIndex length) {
    for (CFIndex i = 0; i < length; i++) {
        UChar c = text[i];
        if (c == ' ' || (c >= 9 && c <= 13)) return false;
        if (c < 0x80 && ((c | 32) >= 'a' && (c | 32) <= 'z')) continue;
        if ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.') continue;
        CFStringRef s = CFStringCreateWithCharacters(NULL, text, length);
        CFURLRef url = s ? CFURLCreateWithString(NULL, s, NULL) : NULL;
        if (s) CFRelease(s);
        if (url) CFRelease(url);
        return url != NULL;
    }
    return false;
}

struct inserts { int32_t *offsets; UChar **strings; int32_t count, size; };

static void insert(struct inserts *in, int32_t offset, const UChar *controls, int n) {
    if (n <= 0) return;
    if (in->count == in->size) {
        in->size = in->size ? in->size * 2 : 8;
        in->offsets = realloc(in->offsets, in->size * sizeof *in->offsets);
        in->strings = realloc(in->strings, in->size * sizeof *in->strings);
    }
    UChar *s = calloc(n + 1, sizeof *s);
    memcpy(s, controls, n * sizeof *s);
    in->offsets[in->count] = offset;
    in->strings[in->count++] = s;
}

// text: the whole range asked for; start / length: the paragraph inside the attributed string; base: its index in text
static void paragraph(UBiDi *bidi, CFAttributedStringRef string, const UChar *text, CFIndex start, CFIndex length, int8_t direction,
                      uint8_t *levels, uint8_t *resolved) {
    UBiDiLevel level = (UBiDiLevel)direction;
    if (direction == -1) level = resolved && resolved[0] == 1 ? UBIDI_DEFAULT_RTL : UBIDI_DEFAULT_LTR;
    struct inserts in = {0};
    UChar open[kDepth];
    int depth = 0;
    CFRange whole = CFRangeMake(start, length);
    for (CFIndex at = start, next; at < start + length; at = next) {
        CFRange link = {0, 0}, effective = {0, 0};
        CFTypeRef attribute = CFAttributedStringGetAttributeAndLongestEffectiveRange(string, at, CFSTR("NSLink"), whole, &link);
        next = link.location + link.length;
        UChar wanted[kDepth];
        int n = 0;
        if (attribute && next > at && linkText(text + (at - start), next - at)) {
            wanted[n++] = openingControl(8);
        } else {
            CFTypeRef value = CFAttributedStringGetAttributeAndLongestEffectiveRange(string, at, CFSTR("NSWritingDirection"), whole, &effective);
            if (effective.location + effective.length < next) next = effective.location + effective.length;
            if (value && CFGetTypeID(value) == CFArrayGetTypeID()) {
                for (CFIndex i = 0; i < CFArrayGetCount(value) && n < 1; i++) {	// only the first one counts (measured: macOS 26.7.2)
                    CFNumberRef number = CFArrayGetValueAtIndex(value, i);
                    long v = 0;
                    if (CFGetTypeID(number) == CFNumberGetTypeID()) CFNumberGetValue(number, kCFNumberLongType, &v);
                    UChar c = openingControl(v);
                    if (c) wanted[n++] = c;
                }
            }
        }
        if (next <= at) next = at + 1;
        int common = 0;
        while (common < depth && common < n && open[common] == wanted[common]) common++;
        UChar close[kDepth];
        int closing = 0;
        while (depth > common) close[closing++] = closingControl(open[--depth]);
        insert(&in, (int32_t)(at - start), close, closing);
        insert(&in, (int32_t)(at - start), wanted + common, n - common);
        while (depth < n) open[depth] = wanted[depth], depth++;
    }
    UErrorCode error = U_ZERO_ERROR;
    UChar tail[kDepth + 1];
    if (depth) {
        int closing = 0;
        while (depth) tail[closing++] = closingControl(open[--depth]);
        tail[closing] = 0;
        ubidi_setContext(bidi, NULL, 0, tail, closing, &error);
        if (U_FAILURE(error)) CFLog(kCFLogLevelError, CFSTR("ubidi_setContext() failed with errorCode: %d"), error);
    }
    if (U_SUCCESS(error)) {
        ubidi_setParaWithControls(bidi, text, (int32_t)length, level, in.offsets, in.count, NULL, (const UChar *const *)in.strings, &error);
        if (U_FAILURE(error)) CFLog(kCFLogLevelError, CFSTR("ubidi_setParaWithControls() failed with errorCode: %d"), error);
    }
    if (U_SUCCESS(error)) {
        const UBiDiLevel *result = ubidi_getLevels(bidi, &error);
        if (U_FAILURE(error)) CFLog(kCFLogLevelError, CFSTR("ubidi_getLevels() failed with errorCode: %d"), error);
        else {
            if (result) memcpy(levels, result, length);
            if (resolved) memset(resolved, ubidi_getParaLevel(bidi), length);
        }
    }
    for (int32_t i = 0; i < in.count; i++) free(in.strings[i]);
    free(in.strings);
    free(in.offsets);
}

EXPORT Boolean CFAttributedStringGetBidiLevelsAndResolvedDirections(CFAttributedStringRef string, CFRange range, int8_t direction, uint8_t *levels, uint8_t *resolved) {
    if (!string) { CFLog(kCFLogLevelError, CFSTR("attributedString cannot be NULL")); return false; }
    if (!levels) { CFLog(kCFLogLevelError, CFSTR("bidiLevels cannot be NULL")); return false; }
    if (range.length < 1) return false;
    UBiDi *bidi = ubidi_open();
    if (!bidi) { CFLog(kCFLogLevelError, CFSTR("ubidi_open return NULL object")); return false; }
    UChar *text = malloc(range.length * sizeof *text);
    CFStringGetCharacters(CFAttributedStringGetString(string), range, text);
    CFIndex from = 0;
    for (CFIndex i = 0; i < range.length; ) {
        UChar32 c = text[i++];
        if ((c & 0xfc00) == 0xd800 && i < range.length && (text[i] & 0xfc00) == 0xdc00) c = 0x10000 + ((c - 0xd800) << 10) + (text[i++] - 0xdc00);
        if (i == range.length || u_charDirection(c) == U_BLOCK_SEPARATOR) {
            paragraph(bidi, string, text + from, range.location + from, i - from, direction, levels + from, resolved ? resolved + from : NULL);
            from = i;
        }
    }
    free(text);
    ubidi_close(bidi);
    for (CFIndex i = 0; i < range.length; i++) if (levels[i] & 1) return true;
    return false;
}

// The statistical direction of a paragraph, as macOS 26.7.2 answers it for the cases of tests/parity/spi3.c (its language-aware rules are behind
// feature flags that are off): the first strong character outside isolates, where an embedding or override counts as one; none is left to right.
static int8_t statisticalDirection(const UChar *text, CFIndex length) {
    int isolates = 0;
    for (CFIndex i = 0; i < length; ) {
        UChar32 c = text[i++];
        if ((c & 0xfc00) == 0xd800 && i < length && (text[i] & 0xfc00) == 0xdc00) c = 0x10000 + ((c - 0xd800) << 10) + (text[i++] - 0xdc00);
        UCharDirection d = u_charDirection(c);
        if (d == U_LEFT_TO_RIGHT_ISOLATE || d == U_RIGHT_TO_LEFT_ISOLATE || d == U_FIRST_STRONG_ISOLATE) isolates++;
        else if (d == U_POP_DIRECTIONAL_ISOLATE) { if (isolates) isolates--; }
        else if (isolates) continue;
        else if (d == U_LEFT_TO_RIGHT || d == U_LEFT_TO_RIGHT_EMBEDDING || d == U_LEFT_TO_RIGHT_OVERRIDE) return 0;
        else if (d == U_RIGHT_TO_LEFT || d == U_RIGHT_TO_LEFT_ARABIC || d == U_RIGHT_TO_LEFT_EMBEDDING || d == U_RIGHT_TO_LEFT_OVERRIDE) return 1;
    }
    return 0;
}

// levels and resolved (which may be NULL) are for range; a line takes its direction from all of its text
EXPORT Boolean CFAttributedStringGetStatisticalWritingDirections(CFAttributedStringRef string, CFRange range, int8_t direction, uint8_t *levels, uint8_t *resolved) {
    if (direction != -1) return CFAttributedStringGetBidiLevelsAndResolvedDirections(string, range, direction, levels, resolved);
    if (!string) { CFLog(kCFLogLevelError, CFSTR("attributedString cannot be NULL")); return false; }
    if (!levels) { CFLog(kCFLogLevelError, CFSTR("bidiLevels cannot be NULL")); return false; }
    if (range.length < 1) return false;
    UBiDi *bidi = ubidi_open();
    if (!bidi) { CFLog(kCFLogLevelError, CFSTR("ubidi_open return NULL object")); return false; }
    CFStringRef s = CFAttributedStringGetString(string);
    for (CFIndex at = range.location, next; at < range.location + range.length; at = next) {
        CFIndex begin = 0, end = 0;
        CFStringGetLineBounds(s, CFRangeMake(at, 1), &begin, &end, NULL);	// U+2028 ends one too, as on the Mac
        next = end < range.location + range.length ? end : range.location + range.length;
        UChar *text = malloc((end - begin) * sizeof *text);
        CFStringGetCharacters(s, CFRangeMake(begin, end - begin), text);
        paragraph(bidi, string, text + (at - begin), at, next - at, statisticalDirection(text, end - begin), levels + (at - range.location),
                  resolved ? resolved + (at - range.location) : NULL);
        free(text);
    }
    ubidi_close(bidi);
    for (CFIndex i = 0; i < range.length; i++) if (levels[i] & 1) return true;
    return false;
}

EXPORT Boolean CFAttributedStringGetBidiLevels(CFAttributedStringRef string, CFRange range, int8_t direction, uint8_t *levels) {
    return CFAttributedStringGetBidiLevelsAndResolvedDirections(string, range, direction, levels, NULL);
}

// The levels with the paragraph directions found from the text (the macOS 26 call; base direction -1).  Measured on 26.7.2: the directions are
// those of the natural (first strong) rule, paragraph by paragraph (tests/parity/statdir.c).
EXPORT Boolean CFAttributedStringGetStatisticalWritingDirections(CFAttributedStringRef string, CFRange range, int8_t direction, uint8_t *levels, uint8_t *resolved) {
    if (direction != -1) return CFAttributedStringGetBidiLevelsAndResolvedDirections(string, range, direction, levels, resolved);
    if (!string || !levels || !range.length) return false;
    if (resolved) memset(resolved, 0, range.length);	// output only here; the other call reads resolved[0] as the default
    return CFAttributedStringGetBidiLevelsAndResolvedDirections(string, range, -1, levels, resolved);
}

// The older call that takes character classes (kCFUniCharBiDiProperty...) instead of text, which UIFoundation imports: each class is given to ICU as
// one character of that class.  Segment separators and white space count as neutrals here (no line reset), as in Apple's code.
EXPORT void CFUniCharApplyUnicodeBidiAlgorithm(uint8_t baseLevel, uint8_t *classes, uint8_t *levels, CFIndex length) {
    static const UChar sample[19] = {'!', 'a', 0x5d0, 0x661, '1', 0x627, 0x300, ',', '+', '#', 0x200b, '!', '!', 0x2029, 0x202e, 0x202b, 0x202d, 0x202a, 0x202c};
    if (length <= 0) return;
    UBiDi *bidi = ubidi_open();
    UChar *text = malloc(length * sizeof *text);
    for (CFIndex i = 0; i < length; i++) text[i] = classes[i] < 19 ? sample[classes[i]] : '!';
    for (CFIndex from = 0, i = 0; i < length; ) {
        if (classes[i++] == 13 || i == length) {
            UErrorCode error = U_ZERO_ERROR;
            ubidi_setPara(bidi, text + from, (int32_t)(i - from), baseLevel & 1, NULL, &error);
            const UBiDiLevel *found = U_SUCCESS(error) ? ubidi_getLevels(bidi, &error) : NULL;
            if (found && U_SUCCESS(error)) memcpy(levels + from, found, i - from);
            from = i;
        }
    }
    free(text);
    ubidi_close(bidi);
}
