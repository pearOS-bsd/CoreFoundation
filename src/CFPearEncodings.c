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
