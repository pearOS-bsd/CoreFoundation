// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// CFStringGetMaximumSizeForEncoding for the encodings that are not Unicode: macOS answers with the largest number of bytes one UTF-16 unit can take in that
// encoding.  The open sources answer 1 for all of them, so a buffer made from the answer was too small and conversions to Shift JIS, EUC-JP, GB 18030 ...
// stopped after the first character that did not fit.  The values are not computed from ICU (ICU says 1 for ISO Latin 3 where macOS says 6): they are what
// macOS 15 answers, taken for every available encoding by tests/parity/encodings.c (the same program runs with Apple's library and with ours).
#include "CFInternal.h"

CF_PRIVATE CFIndex __CFPearEncodingMaxSize(CFIndex length, CFStringEncoding encoding) {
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
    return (length > (LONG_MAX / per)) ? kCFNotFound : (length * per);
}
