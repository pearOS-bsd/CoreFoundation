// SPDX-License-Identifier: BSD-2-Clause
// Names of time zones: what UTC and its aliases are called, by name and as the system zone through TZ.
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static const char *text(CFStringRef s) {
    static char b[4][256];
    static int n;
    n = (n + 1) & 3;
    if (!s || !CFStringGetCString(s, b[n], 256, kCFStringEncodingUTF8)) return "(null)";
    return b[n];
}

static void show(const char *label, CFTimeZoneRef z) {
    if (!z) { printf("%s: (null)\n", label); return; }
    CFStringRef abbreviation = CFTimeZoneCopyAbbreviation(z, 0);
    printf("%s: name %s abbreviation %s offset %.0f data %ld\n", label, text(CFTimeZoneGetName(z)), text(abbreviation),
           CFTimeZoneGetSecondsFromGMT(z, 0), CFTimeZoneGetData(z) ? (long)(CFDataGetLength(CFTimeZoneGetData(z)) > 0) : 0);
    if (abbreviation) CFRelease(abbreviation);
}

int main(void) {
    static const char *names[] = {"UTC", "GMT", "Etc/UTC", "Etc/GMT", "UCT", "Zulu", "Etc/Zulu", "Universal", "Greenwich", "GMT0", "GMT+0", "Etc/GMT+1", "GMT+0100", "Europe/London", "utc", "GMT-0", "GMT+1", "GMT-5", "GMT+01", "GMT+12:30", "UTC+1", "UTC+0", "GMT+0000", "GMT-0000", "GMT+15", "GMT+1400", "gmt"};
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
        CFStringRef name = CFStringCreateWithCString(NULL, names[i], kCFStringEncodingUTF8);
        CFTimeZoneRef z = CFTimeZoneCreateWithName(NULL, name, false);
        show(names[i], z);
        if (z) CFRelease(z);
        setenv("TZ", names[i], 1);
        CFTimeZoneResetSystem();
        z = CFTimeZoneCopySystem();
        char label[64];
        snprintf(label, sizeof label, "system TZ=%s", names[i]);
        show(label, z);
        CFRelease(z);
    }
    CFTimeZoneRef z = CFTimeZoneCreateWithTimeIntervalFromGMT(NULL, 0);
    show("interval 0", z);
    return 0;
}
