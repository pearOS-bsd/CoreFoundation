// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 pearOS contributors
//
// _CFStringCompareForHFS as CoreFoundation of macOS 26.7.2 does it (disassembled): the order of names on an HFS Plus volume (Apple's
// technical note 1150, table from Apple's hfs sources).  Flags: kCFCompareCaseInsensitive folds with the table, kCFCompareNonliteral
// compares decomposed clusters, kCFCompareForcedOrdering orders names that are equal otherwise.  Compared with Apple's by tests/parity/spi8.c.
#include <CoreFoundation/CoreFoundation.h>
#include <string.h>
#include "CFUniChar.h"

typedef uint16_t UInt16Table;
#include "../upstream/hfs/CaseFolding.h"

extern CFIndex _CFPearFoldCluster(UTF32Char, CFStringInlineBuffer *, CFIndex, UTF32Char *, CFIndex, CFIndex *);

struct side {
    CFStringInlineBuffer buffer;
    CFIndex length, at;
};

// the next character that the volume does not ignore (0 at the end); *raw is it unfolded
static UniChar next(struct side *s, UniChar *raw) {
    UniChar c, folded;
    do {
        c = CFStringGetCharacterFromInlineBuffer(&s->buffer, s->at++);
        UniChar table = gLowerCaseTable[c >> 8];
        folded = table ? gLowerCaseTable[table + (c & 0xff)] : c;
    } while (!folded && s->at < s->length);
    *raw = c;
    return folded;
}

static Boolean inSet(uint32_t set, UTF32Char c) {
    const uint8_t *bitmap = CFUniCharGetBitmapPtrForPlane(set, c >> 16);
    return bitmap && (bitmap[(c & 0xffff) >> 3] & (1 << (c & 7)));
}

static UTF32Char pair(struct side *s, UTF32Char c, CFIndex at) {
    if ((c & 0xfc00) != 0xd800 || at >= s->length) return c;
    UniChar low = CFStringGetCharacterFromInlineBuffer(&s->buffer, at);
    return (low & 0xfc00) == 0xdc00 ? (c << 10) + low + 0xfca02400 : c;
}

// two characters that differ may still spell the same cluster, composed and decomposed
static Boolean sameCluster(struct side *a, struct side *b, UTF32Char x, UTF32Char y) {
    UTF32Char one[16], two[16];
    CFIndex used = 0, other = 0;
    CFIndex n = _CFPearFoldCluster(x, &a->buffer, a->at - 1, one, 16, &used);
    CFIndex m = _CFPearFoldCluster(y, &b->buffer, b->at - 1, two, 16, &other);
    if (n && n == m) {
        if (memcmp(one, two, (size_t)n * sizeof *one)) return false;
    } else if (!(n == 0 && m == 1 && two[0] == x) && !(m == 0 && n == 1 && one[0] == y)) {
        return false;
    }
    a->at += (n ? used : x < 0x10000 ? 1 : 2) - 1;
    b->at += (m ? other : y < 0x10000 ? 1 : 2) - 1;
    return true;
}

CF_EXPORT CFComparisonResult _CFStringCompareForHFS(CFStringRef one, CFStringRef two, CFOptionFlags flags) {
    struct side a = {.length = CFStringGetLength(one)}, b = {.length = CFStringGetLength(two)};
    CFStringInitInlineBuffer(one, &a.buffer, CFRangeMake(0, a.length));
    CFStringInitInlineBuffer(two, &b.buffer, CFRangeMake(0, b.length));
    Boolean clusters = (flags & kCFCompareNonliteral) && !(CFStringGetCStringPtr(one, kCFStringEncodingASCII) && CFStringGetCStringPtr(two, kCFStringEncodingASCII));
    while (a.at < a.length && b.at < b.length) {
        UniChar rawX, rawY, foldedX = next(&a, &rawX), foldedY = next(&b, &rawY);
        UTF32Char x = (flags & kCFCompareCaseInsensitive) ? foldedX : rawX, y = (flags & kCFCompareCaseInsensitive) ? foldedY : rawY;
        if (x == y) continue;
        if (!clusters || (x <= 0x7f && y < 0x80)) return x < y ? kCFCompareLessThan : kCFCompareGreaterThan;
        x = pair(&a, x, a.at);
        y = pair(&b, y, b.at);
        CFComparisonResult plain = x < y ? kCFCompareLessThan : kCFCompareGreaterThan;
        if (!inSet(kCFUniCharCanonicalDecomposableCharacterSet, x) && !inSet(kCFUniCharCanonicalDecomposableCharacterSet, y)
            && !(inSet(kCFUniCharNonBaseCharacterSet, x) && inSet(kCFUniCharNonBaseCharacterSet, y))) return plain;
        if (!sameCluster(&a, &b, x, y)) return plain;
    }
    if (a.at < a.length) return kCFCompareGreaterThan;
    if (b.at < b.length) return kCFCompareLessThan;
    if (flags & kCFCompareForcedOrdering) {
        for (CFIndex i = 0; i < a.length && i < b.length; i++) {
            UniChar x = CFStringGetCharacterFromInlineBuffer(&a.buffer, i), y = CFStringGetCharacterFromInlineBuffer(&b.buffer, i);
            if (x != y) return x < y ? kCFCompareLessThan : kCFCompareGreaterThan;
        }
    }
    return kCFCompareEqualTo;
}
