// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The "platform" string encoding converters.  CoreFoundation of macOS asks CarbonCore's Text Encoding Converter first and ICU only for
// what it refuses (Mac Japanese, Chinese, Korean, EUC, ISO 2022 ... have no ICU converter that gives the same bytes).  CarbonCore is
// looked up when it is needed, and the NoInit entry points are called, as Apple's does (they substitute where the others transliterate); without it ICU serves what it can.  From __CFStringEncodingGetExternalConverter,
// __CFStringEncodingPlatformUnicodeToBytes, ...BytesToUnicode and ...CreateListOfAvailablePlatformConverters of macOS 26.7.2.
#include <dlfcn.h>
#include <stdint.h>
#include <dispatch/dispatch.h>
#include "CFBase.h"

// CarbonCore of the system, loaded when first asked for (also CFPearBundle.c's Resource Manager calls)
CF_PRIVATE void *__CFPearCarbon(const char *name) {
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ handle = dlopen("/System/Library/Frameworks/CoreServices.framework/Versions/A/Frameworks/CarbonCore.framework/Versions/A/CarbonCore", RTLD_LAZY); });
    return handle ? dlsym(handle, name) : NULL;
}

typedef int32_t OSStatus;
typedef struct { uint32_t unicodeEncoding, otherEncoding; int32_t mappingVersion; } UnicodeMapping;

#define kUnicodeBMP 0x100u
#define kUnicodeUseLatestMapping (-1)
#define kUnicodeHFSPlusMapping 4
#define kTECUsedFallbacksStatus (-8783)
#define kTECOutputBufferFullStatus (-8785)
#define CHUNK 0x400

// the results of the converters (CFStringEncodingConverter.h)
enum { kSuccess, kInvalidInput, kInsufficientBuffer, kUnavailable };

typedef OSStatus (*CreateInfo)(const UnicodeMapping *, void **);
typedef OSStatus (*DisposeInfo)(void **);
typedef OSStatus (*Convert)(void *, unsigned long, const void *, uint32_t, unsigned long, const unsigned long *, unsigned long *, unsigned long *,
                            unsigned long, unsigned long *, unsigned long *, void *);

static struct {
    CreateInfo createToUnicode, createFromUnicode;
    DisposeInfo disposeToUnicode, disposeFromUnicode;
    Convert toUnicode, fromUnicode;
    OSStatus (*count)(uint32_t, const UnicodeMapping *, unsigned long *);
    OSStatus (*query)(uint32_t, const UnicodeMapping *, unsigned long, unsigned long *, UnicodeMapping *);
    uint32_t (*base)(uint32_t);
} tec;

static Boolean load(void) {
    static dispatch_once_t once;
    static Boolean ok;
    dispatch_once(&once, ^{
        tec.createToUnicode = (CreateInfo)__CFPearCarbon("CreateTextToUnicodeInfoNoInit");
        tec.createFromUnicode = (CreateInfo)__CFPearCarbon("CreateUnicodeToTextInfoNoInit");
        tec.disposeToUnicode = (DisposeInfo)__CFPearCarbon("DisposeTextToUnicodeInfoNoInit");
        tec.disposeFromUnicode = (DisposeInfo)__CFPearCarbon("DisposeUnicodeToTextInfoNoInit");
        tec.toUnicode = (Convert)__CFPearCarbon("ConvertFromTextToUnicodeNoInit");
        tec.fromUnicode = (Convert)__CFPearCarbon("ConvertFromUnicodeToTextNoInit");
        tec.count = (OSStatus (*)(uint32_t, const UnicodeMapping *, unsigned long *))__CFPearCarbon("CountUnicodeMappingsNoInit");
        tec.query = (OSStatus (*)(uint32_t, const UnicodeMapping *, unsigned long, unsigned long *, UnicodeMapping *))__CFPearCarbon("QueryUnicodeMappingsNoInit");
        tec.base = (uint32_t (*)(uint32_t))__CFPearCarbon("GetTextEncodingBase");
        ok = tec.createToUnicode && tec.createFromUnicode && tec.disposeToUnicode && tec.disposeFromUnicode && tec.toUnicode && tec.fromUnicode;
    });
    return ok;
}

CF_PRIVATE Boolean __CFPearTECAvailable(uint32_t encoding) {
    if (!load()) return false;
    UnicodeMapping mapping = {kUnicodeBMP, encoding, kUnicodeUseLatestMapping};
    void *info;
    if (tec.createToUnicode(&mapping, &info) != 0) return false;
    tec.disposeToUnicode(&info);
    return true;
}

// `in` bytes to at most `capacity` bytes of `out`; with no capacity only the sizes are wanted, and the work goes through a buffer
static CFIndex convert(Convert call, void *info, const uint8_t *in, unsigned long length, uint32_t control, unsigned long capacity, uint8_t *out,
                       unsigned long *consumed, unsigned long *produced) {
    unsigned long read = 0, written = 0;
    if (capacity > 0) {
        OSStatus status = call(info, length, in, control, 0, NULL, NULL, NULL, capacity, &read, &written, out);
        *consumed = read;
        *produced = written;
        if (status == 0 || status == kTECUsedFallbacksStatus) return kSuccess;
        return status == kTECOutputBufferFullStatus ? kInsufficientBuffer : kInvalidInput;
    }
    uint8_t buffer[CHUNK * 2];
    unsigned long size = call == tec.toUnicode ? CHUNK * 2 : CHUNK;
    OSStatus status;
    *consumed = *produced = 0;
    do {
        read = written = 0;
        status = call(info, length - *consumed, in + *consumed, control, 0, NULL, NULL, NULL, size, &read, &written, buffer);
        *consumed += call == tec.fromUnicode && status == kTECOutputBufferFullStatus ? read & ~1UL : read;
        *produced += written;
    } while (status == kTECOutputBufferFullStatus);
    return status != 0 && status != kTECUsedFallbacksStatus ? kInvalidInput : kSuccess;
}

// The encodings for which CoreFoundation of macOS has tables of its own (CFStringEncodingConverterFindBootstrap).  Their lossy
// conversion is CF's: no transliteration, one loss byte for each UniChar the encoding lacks (a surrogate pair gets two).
static Boolean hasOwnTables(uint32_t e) {
    static const uint16_t list[] = {1, 2, 3, 6, 7, 0x19, 0x1d, 0x23, 0x98, 0x202, 0x205, 0x206, 0x207, 0x208, 0x209, 0x20a, 0x20b, 0x20d, 0x20e, 0x20f,
                                    0x400, 0x405, 0x406, 0x410, 0x412, 0x414, 0x416, 0x41b, 0x41d, 0x420, 0x422, 0x501, 0x502, 0x503, 0x504, 0x505, 0x506,
                                    0x507, 0x508, 0x820, 0x840, 0x920, 0x930, 0x940, 0xa01, 0xa02, 0xa03, 0xa04, 0xa05, 0xbf0, 0xbf1, 0xbf2, 0xbf4};
    for (unsigned i = 0; i < sizeof list / sizeof *list; i++)
        if (list[i] == e) return true;
    return false;
}

static CFIndex lossyToBytes(void *info, uint32_t control, uint8_t lossByte, const UniChar *characters, unsigned long numChars, unsigned long capacity,
                            uint8_t *bytes, unsigned long *usedChars, unsigned long *usedBytes) {
    unsigned long done = 0, written = 0;
    CFIndex result = kSuccess;
    while (done < numChars) {
        if (capacity && written >= capacity) {
            result = kInsufficientBuffer;
            break;
        }
        unsigned long consumed = 0, produced = 0;
        CFIndex r = convert(tec.fromUnicode, info, (const uint8_t *)(characters + done), (numChars - done) * 2, control,
                            capacity ? capacity - written : 0, capacity ? bytes + written : NULL, &consumed, &produced);
        done += consumed / 2;
        written += produced;
        if (r == kSuccess) break;
        if (r == kInsufficientBuffer || (capacity && written >= capacity)) {
            result = kInsufficientBuffer;
            break;
        }
        if (capacity) {
            // the converter stopped at the end of the buffer with another status: the character fits a larger one
            uint8_t scratch[16];
            unsigned long one = 0, size = 0;
            if (capacity - written < sizeof scratch && characters[done] >= 0x80 &&
                convert(tec.fromUnicode, info, (const uint8_t *)(characters + done), 2, control, sizeof scratch, scratch, &one, &size) == kSuccess) {
                result = kInsufficientBuffer;
                break;
            }
            bytes[written] = lossByte;
        }
        written++;
        done++;
    }
    *usedChars = done;
    *usedBytes = written;
    return result;
}

CF_PRIVATE CFIndex __CFPearTECToBytes(uint32_t encoding, uint32_t flags, const UniChar *characters, CFIndex numChars, CFIndex *usedCharLen,
                                      uint8_t *bytes, CFIndex maxByteLen, CFIndex *usedByteLen) {
    if (!load()) return kUnavailable;
    UnicodeMapping mapping = {kUnicodeBMP, encoding, kUnicodeUseLatestMapping};
    void *info;
    if (tec.createFromUnicode(&mapping, &info) != 0) return kUnavailable;
    uint32_t control = (((flags & 1) | ((flags >> 1) & 0x200)) + (flags & 6) * 2) + 0x20;
    unsigned long consumed = 0, produced = 0, capacity = maxByteLen > 0 ? (unsigned long)maxByteLen : 0;
    CFIndex result;
    if (flags >> 24 && hasOwnTables(encoding)) {
        unsigned long chars = 0;
        result = lossyToBytes(info, control & ~1u, (uint8_t)(flags >> 24), characters, (unsigned long)numChars, capacity, bytes, &chars, &produced);
        consumed = chars * 2;
    } else {
        result = convert(tec.fromUnicode, info, (const uint8_t *)characters, (unsigned long)numChars * 2, control, capacity, bytes, &consumed, &produced);
    }
    tec.disposeFromUnicode(&info);
    if (usedCharLen) *usedCharLen = (CFIndex)(consumed / 2);
    if (usedByteLen) *usedByteLen = (CFIndex)produced;
    return result;
}

CF_PRIVATE CFIndex __CFPearTECToUnicode(uint32_t encoding, uint32_t flags, const uint8_t *bytes, CFIndex numBytes, CFIndex *usedByteLen,
                                        UniChar *characters, CFIndex maxCharLen, CFIndex *usedCharLen) {
    if (!load()) return kUnavailable;
    UnicodeMapping mapping = {kUnicodeBMP, encoding, flags & 0xc0 ? kUnicodeHFSPlusMapping : kUnicodeUseLatestMapping};
    void *info;
    if (tec.createToUnicode(&mapping, &info) != 0) return kUnavailable;
    uint32_t control = (flags & 1 ? 0x21 : 0) | (((flags >> 1) & 0x200) + (flags & 0x10) * 2);
    unsigned long consumed = 0, produced = 0;
    CFIndex result = convert(tec.toUnicode, info, bytes, (unsigned long)numBytes, control, maxCharLen > 0 ? (unsigned long)maxCharLen * 2 : 0,
                             (uint8_t *)characters, &consumed, &produced);
    tec.disposeToUnicode(&info);
    if (usedByteLen) *usedByteLen = (CFIndex)consumed;
    if (usedCharLen) *usedCharLen = (CFIndex)(produced / 2);
    return result;
}

// The base encodings of the mappings to Unicode that CarbonCore has, but none of Unicode itself; *number of them, in `list` when not NULL.
CF_PRIVATE CFIndex __CFPearTECEncodings(CFStringEncoding *list, CFIndex capacity) {
    if (!load() || !tec.count || !tec.query || !tec.base) return 0;
    UnicodeMapping filter = {kUnicodeBMP, 0, 0};
    unsigned long count = 0;
    if (tec.count(0x37, &filter, &count) != 0 || !count) return 0;
    if (!list) return (CFIndex)count;
    UnicodeMapping *mappings = (UnicodeMapping *)CFAllocatorAllocate(kCFAllocatorSystemDefault, count * sizeof *mappings, 0);
    unsigned long actual = 0;
    CFIndex n = 0;
    if (tec.query(0x37, &filter, count, &actual, mappings) == 0) {
        for (unsigned long i = 0; i < actual && n < capacity; i++) {
            uint32_t base = tec.base(mappings[i].otherEncoding);
            if ((base & 0xf00) != 0x100) list[n++] = base;
        }
    }
    CFAllocatorDeallocate(kCFAllocatorSystemDefault, mappings);
    return n;
}
