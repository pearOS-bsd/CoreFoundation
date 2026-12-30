// SPDX-License-Identifier: BSD-2-Clause
// What CoreFoundation alone answers for the user's language and locale: the built-in registration domain.  The lines that depend on the
// account of the machine are not printed, so the output is the same on any Mac.
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>

extern CFDictionaryRef _CFXPreferencesCopyDictionaryForNamedVolatileSource(CFStringRef name);

static void show(const char *what, CFTypeRef value) {
    char text[512] = "nil";
    if (value && CFGetTypeID(value) == CFArrayGetTypeID()) value = CFStringCreateByCombiningStrings(NULL, (CFArrayRef)value, CFSTR(","));
    if (value) CFStringGetCString((CFStringRef)value, text, sizeof text, kCFStringEncodingUTF8);
    printf("%s %s\n", what, text);
}

int main(void) {
    CFDictionaryRef d = _CFXPreferencesCopyDictionaryForNamedVolatileSource(CFSTR("NSRegistrationDomain"));
    printf("registration %ld\n", d ? (long)CFDictionaryGetCount(d) : -1L);
    const void *keys[4] = { CFSTR("AppleLanguages"), CFSTR("AppleLocale"), CFSTR("NSInterfaceStyle"), CFSTR("NSLanguages") };
    const char *names[4] = { "AppleLanguages", "AppleLocale", "NSInterfaceStyle", "NSLanguages" };
    for (int i = 0; i < 4; i++) show(names[i], d ? CFDictionaryGetValue(d, keys[i]) : NULL);
    return 0;
}
