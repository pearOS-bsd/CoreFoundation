// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// CFStringGetMaximumSizeForEncoding for the encodings that are not Unicode: macOS answers with the largest number of bytes one UTF-16 unit can take in that
// encoding.  The open sources answer 1 for all of them, so a buffer made from the answer was too small and conversions to Shift JIS, EUC-JP, GB 18030 ...
// stopped after the first character that did not fit.  The values are not computed from ICU (ICU says 1 for ISO Latin 3 where macOS says 6): they are what
// macOS 15 answers, taken for every available encoding by tests/parity/encodings.c (the same program runs with Apple's library and with ours).
#include "CFInternal.h"
#include "CFStringEncodingConverter.h"
#include "CFUniChar.h"
#include <string.h>

static CFIndex __CFPearEncodingBytesPerChar(CFStringEncoding encoding) {
    CFIndex per;
    switch (encoding & 0xFFF) {
        // one byte
        case 0x000: case 0x006: case 0x007: case 0x015: case 0x01d: case 0x021: case 0x022: case 0x023: case 0x024: case 0x025: case 0x026: case 0x098:
        case 0x201: case 0x202: case 0x205: case 0x206: case 0x207: case 0x208: case 0x209: case 0x20a: case 0x20b: case 0x20d: case 0x20e: case 0x20f:
        case 0x400: case 0x405: case 0x406: case 0x410: case 0x412: case 0x414: case 0x416: case 0x41b: case 0x41d:
        case 0x500: case 0x501: case 0x502: case 0x503: case 0x504: case 0x505: case 0x506: case 0x507: case 0x508:
        case 0x600: case 0xa02: case 0xa04: case 0xb01:
            per = 1;
            break;
        // two bytes
        case 0x001: case 0x002: case 0x003: case 0x019: case 0x420: case 0x422: case 0x930: case 0x940: case 0xa01: case 0xa03:
            per = 2;
            break;
        case 0x920:     // EUC-JP
            per = 3;
            break;
        case 0x840: case 0xa05:     // ISO 2022-KR ...
            per = 4;
            break;
        case 0x820:     // ISO 2022-JP
            per = 9;
            break;
        default:        // converters of ICU (largest character, with room for escape sequences): 6
            per = 6;
            break;
    }
    return per;
}

CF_PRIVATE CFIndex __CFPearEncodingMaxSize(CFIndex length, CFStringEncoding encoding) {
    CFIndex per = __CFPearEncodingBytesPerChar(encoding);
    return (length > (LONG_MAX / per)) ? kCFNotFound : (length * per);
}

// Conversion to an encoding that macOS serves with a table of its own (every size above except 6) when a character has to be replaced: macOS writes the
// replacement once for each UTF-16 unit, ICU once for each code point (an emoji gives "??" there, "?" here).  Only a surrogate pair needs this: no such
// encoding has a character outside the BMP.  A pair is turned into two units ICU cannot map, so the replacement comes twice.
CF_PRIVATE CFIndex __CFStringEncodingICUToBytes(const char *icuName, uint32_t flags, const UniChar *characters, CFIndex numChars, CFIndex *usedCharLen, uint8_t *bytes, CFIndex maxByteLen, CFIndex *usedByteLen);

CF_PRIVATE CFIndex __CFPearICUToBytes(CFStringEncoding encoding, const char *icuName, uint32_t flags, const UniChar *characters, CFIndex numChars, CFIndex *usedCharLen, uint8_t *bytes, CFIndex maxByteLen, CFIndex *usedByteLen) {
    Boolean lossy = (0 != (flags & kCFStringEncodingAllowLossyConversion)) || (0 != CFStringEncodingMaskToLossyByte(flags));
    if (lossy && (encoding & 0xFFF) != 0x100 && __CFPearEncodingBytesPerChar(encoding) != 6) {
        CFIndex idx, pairs = 0;
        for (idx = 0; idx + 1 < numChars; idx++) {
            if (CFUniCharIsSurrogateHighCharacter(characters[idx]) && CFUniCharIsSurrogateLowCharacter(characters[idx + 1])) { pairs++; idx++; }
        }
        if (pairs > 0) {
            UniChar *copy = (UniChar *)CFAllocatorAllocate(kCFAllocatorSystemDefault, sizeof(UniChar) * numChars, 0);
            CFIndex result;
            memcpy(copy, characters, sizeof(UniChar) * numChars);
            for (idx = 0; idx + 1 < numChars; idx++) {
                if (CFUniCharIsSurrogateHighCharacter(copy[idx]) && CFUniCharIsSurrogateLowCharacter(copy[idx + 1])) { copy[idx] = 0xFFFF; copy[idx + 1] = 0xFFFF; idx++; }
            }
            result = __CFStringEncodingICUToBytes(icuName, flags, copy, numChars, usedCharLen, bytes, maxByteLen, usedByteLen);
            CFAllocatorDeallocate(kCFAllocatorSystemDefault, copy);
            return result;
        }
    }
    return __CFStringEncodingICUToBytes(icuName, flags, characters, numChars, usedCharLen, bytes, maxByteLen, usedByteLen);
}

// 8-bit encodings that are served from tables (src/CFPearEightBitTables.c, made by tools/gen-eightbit-tables.py) instead of ICU: neither a Mac's ICU nor ours opens them.
#include "CFPearEightBit.h"
#include "CFStringEncodingConverterExt.h"

#define PEAR_EIGHT_BIT(N, I) \
    static bool __CFPearTo##N(uint32_t flags, UniChar c, uint8_t *b) { return CFStringEncodingUnicodeTo8BitEncoding(__CFPearEightBitTables[I].fromUnicode, __CFPearEightBitTables[I].count, c, b) ? true : false; } \
    static bool __CFPearFrom##N(uint32_t flags, uint8_t b, UniChar *c) { uint16_t u = __CFPearEightBitTables[I].toUnicode[b]; if (0xFFFF == u) return false; *c = u; return true; } \
    static const CFStringEncodingConverter __CFPearConverter##N = { (void *)__CFPearTo##N, (void *)__CFPearFrom##N, 1, 1, kCFStringEncodingConverterCheapEightBit, NULL, NULL, NULL, NULL, NULL, NULL };

PEAR_EIGHT_BIT(MacArabic, 0)
PEAR_EIGHT_BIT(MacHebrew, 1)
PEAR_EIGHT_BIT(MacDevanagari, 2)
PEAR_EIGHT_BIT(MacGurmukhi, 3)
PEAR_EIGHT_BIT(MacGujarati, 4)
PEAR_EIGHT_BIT(MacThai, 5)
PEAR_EIGHT_BIT(MacSymbol, 6)
PEAR_EIGHT_BIT(MacDingbats, 7)
PEAR_EIGHT_BIT(MacCroatian, 8)
PEAR_EIGHT_BIT(MacIcelandic, 9)
PEAR_EIGHT_BIT(MacRomanian, 10)
PEAR_EIGHT_BIT(MacCeltic, 11)
PEAR_EIGHT_BIT(MacGaelic, 12)
PEAR_EIGHT_BIT(MacFarsi, 13)
PEAR_EIGHT_BIT(MacUkrainian, 14)
PEAR_EIGHT_BIT(MacInuit, 15)
PEAR_EIGHT_BIT(ISO885911, 16)
PEAR_EIGHT_BIT(ISO885914, 17)
PEAR_EIGHT_BIT(ISO885916, 18)

CF_PRIVATE const CFStringEncodingConverter *__CFPearEightBitConverter(uint32_t encoding) {
    switch (encoding) {
        case 0x004: return &__CFPearConverterMacArabic;
        case 0x005: return &__CFPearConverterMacHebrew;
        case 0x009: return &__CFPearConverterMacDevanagari;
        case 0x00A: return &__CFPearConverterMacGurmukhi;
        case 0x00B: return &__CFPearConverterMacGujarati;
        case 0x015: return &__CFPearConverterMacThai;
        case 0x021: return &__CFPearConverterMacSymbol;
        case 0x022: return &__CFPearConverterMacDingbats;
        case 0x024: return &__CFPearConverterMacCroatian;
        case 0x025: return &__CFPearConverterMacIcelandic;
        case 0x026: return &__CFPearConverterMacRomanian;
        case 0x027: return &__CFPearConverterMacCeltic;
        case 0x028: return &__CFPearConverterMacGaelic;
        case 0x08C: return &__CFPearConverterMacFarsi;
        case 0x098: return &__CFPearConverterMacUkrainian;
        case 0x0EC: return &__CFPearConverterMacInuit;
        case 0x20B: return &__CFPearConverterISO885911;
        case 0x20E: return &__CFPearConverterISO885914;
        case 0x210: return &__CFPearConverterISO885916;
    }
    return NULL;
}

// the encodings of the tables, for CFStringGetListOfAvailableEncodings
CF_PRIVATE CFStringEncoding *__CFPearEightBitEncodings(CFAllocatorRef allocator, CFIndex *number) {
    static const CFStringEncoding list[] = { 0x004, 0x005, 0x009, 0x00A, 0x00B, 0x015, 0x021, 0x022, 0x024, 0x025, 0x026, 0x027, 0x028, 0x08C, 0x098, 0x0EC, 0x20B, 0x20E, 0x210 };
    CFStringEncoding *copy = (CFStringEncoding *)CFAllocatorAllocate(allocator, sizeof list, 0);
    memcpy(copy, list, sizeof list);
    *number = sizeof list / sizeof *list;
    return copy;
}
