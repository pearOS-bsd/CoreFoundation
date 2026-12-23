// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The private format calls with the arguments that Apple's Foundation of macOS 26 passes (read from the call sites and from Apple's
// CoreFoundation): one configuration dictionary more than in the 6.0 base.  The 6.0 functions are compiled under __CFPear6_* names
// (tools/build.py), these carry Apple's names.
#include <CoreFoundation/CoreFoundation.h>
#include <stdarg.h>

typedef CFStringRef (*CopyDescription)(void *, const void *);
typedef CFStringRef (*ContextDescription)(void *, const void *, const void *, Boolean, Boolean *);

extern CFStringRef __CFPear6_CreateMetadata(CFAllocatorRef, CopyDescription, ContextDescription, CFDictionaryRef, CFDictionaryRef, CFStringRef, CFArrayRef *, va_list);

#define EXPORT __attribute__((visibility("default")))

EXPORT CFStringRef PearCreateMetadata(CFAllocatorRef alloc, CopyDescription description, ContextDescription context, CFDictionaryRef options, CFDictionaryRef reserved,
    CFDictionaryRef configuration, CFStringRef format, CFArrayRef *metadata, va_list args) __asm__("__CFStringCreateWithFormatAndArgumentsReturningMetadata");
EXPORT CFStringRef PearCreateMetadata(CFAllocatorRef alloc, CopyDescription description, ContextDescription context, CFDictionaryRef options, CFDictionaryRef reserved,
    CFDictionaryRef configuration, CFStringRef format, CFArrayRef *metadata, va_list args) {
    return __CFPear6_CreateMetadata(alloc, description, context, options, configuration, format, metadata, args);
}

EXPORT CFStringRef PearCreateAux2(CFAllocatorRef alloc, CopyDescription description, ContextDescription context, CFDictionaryRef options, CFDictionaryRef configuration,
    CFStringRef format, va_list args) __asm__("__CFStringCreateWithFormatAndArgumentsAux2");
EXPORT CFStringRef PearCreateAux2(CFAllocatorRef alloc, CopyDescription description, ContextDescription context, CFDictionaryRef options, CFDictionaryRef configuration,
    CFStringRef format, va_list args) {
    return __CFPear6_CreateMetadata(alloc, description, context, options, configuration, format, NULL, args);
}

EXPORT void PearAppendAux2(CFMutableStringRef output, CopyDescription description, ContextDescription context, CFDictionaryRef options, CFDictionaryRef configuration,
    CFStringRef format, va_list args) __asm__("__CFStringAppendFormatAndArgumentsAux2");
EXPORT void PearAppendAux2(CFMutableStringRef output, CopyDescription description, ContextDescription context, CFDictionaryRef options, CFDictionaryRef configuration,
    CFStringRef format, va_list args) {
    CFStringRef s = __CFPear6_CreateMetadata(kCFAllocatorSystemDefault, description, context, options, configuration, format, NULL, args);
    if (s) {
        CFStringAppend(output, s);
        CFRelease(s);
    }
}

// Foundation binds this one too; the 6.0 base has it hidden (decompiled: true for the two malloc allocators)
EXPORT Boolean PearRespectsHint(CFAllocatorRef allocator) __asm__("___CFAllocatorRespectsHintZeroWhenAllocating");
EXPORT Boolean PearRespectsHint(CFAllocatorRef allocator) {
    return allocator == kCFAllocatorSystemDefault || allocator == kCFAllocatorMallocZone;
}
