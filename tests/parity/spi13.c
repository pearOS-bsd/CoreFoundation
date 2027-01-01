// SPDX-License-Identifier: BSD-2-Clause
// -[NSBlock performAfterDelay:], the Cocoa domain's error texts without an NSError made by the caller, and zone names' spelling.
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <objc/message.h>
#include <stdio.h>

static const char *text(CFStringRef s) {
    static char b[512];
    if (!s || !CFStringGetCString(s, b, sizeof b, kCFStringEncodingUTF8)) return "(null)";
    return b;
}

int main(void) {
    static const double delays[] = {0, -1, 0.05};
    for (int i = 0; i < 3; i++) {
        dispatch_semaphore_t done = dispatch_semaphore_create(0);
        void (^block)(void) = ^{ dispatch_semaphore_signal(done); };
        ((void (*)(id, SEL, double))objc_msgSend)((id)block, sel_registerName("performAfterDelay:"), delays[i]);
        printf("performAfterDelay %g: %s\n", delays[i], dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 5000000000LL)) ? "never" : "ran");
    }
    static const CFIndex codes[] = {4, 260, 513, 640, 3840, 4099, 12345};
    for (unsigned i = 0; i < sizeof codes / sizeof *codes; i++) {
        CFErrorRef e = CFErrorCreate(NULL, CFSTR("NSCocoaErrorDomain"), codes[i], NULL);
        CFStringRef d = CFErrorCopyDescription(e), r = CFErrorCopyFailureReason(e), s = CFErrorCopyRecoverySuggestion(e);
        printf("cocoa %ld: %s", (long)codes[i], text(d));
        printf(" | %s", text(r));
        printf(" | %s\n", text(s));
    }
    static const char *names[] = {"europe/london", "Europe/London", "Europe//London", "est", "EST", "PST", "pst", "posixrules", "etc/utc", "Etc/UTC", "utc", "gmt", "Utc"};
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
        CFStringRef n = CFStringCreateWithCString(NULL, names[i], kCFStringEncodingUTF8);
        CFTimeZoneRef z = CFTimeZoneCreateWithName(NULL, n, false), a = CFTimeZoneCreateWithName(NULL, n, true);
        printf("zone %s: %s", names[i], z ? text(CFTimeZoneGetName(z)) : "(null)");
        printf(" | with abbreviations %s\n", a ? text(CFTimeZoneGetName(a)) : "(null)");
    }
    return 0;
}
