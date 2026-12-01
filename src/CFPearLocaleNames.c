// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// The display names of locales (patches/CFLocale.c.patch), from ICU, where macOS' CoreFoundation takes them too.  Reef's own tables are data cut out of its
// binary and are not part of this repository.
#include <_foundation_unicode/uloc.h>

int32_t __reefLocaleDisplayName(const char *locale, const char *display, UChar *result, int32_t capacity, UErrorCode *status) { return uloc_getDisplayName(locale, display, result, capacity, status); }
int32_t __reefLocaleDisplayLanguage(const char *locale, const char *display, UChar *result, int32_t capacity, UErrorCode *status) { return uloc_getDisplayLanguage(locale, display, result, capacity, status); }
int32_t __reefLocaleDisplayScript(const char *locale, const char *display, UChar *result, int32_t capacity, UErrorCode *status) { return uloc_getDisplayScript(locale, display, result, capacity, status); }
int32_t __reefLocaleDisplayCountry(const char *locale, const char *display, UChar *result, int32_t capacity, UErrorCode *status) { return uloc_getDisplayCountry(locale, display, result, capacity, status); }
int32_t __reefLocaleDisplayVariant(const char *locale, const char *display, UChar *result, int32_t capacity, UErrorCode *status) { return uloc_getDisplayVariant(locale, display, result, capacity, status); }
