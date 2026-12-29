// SPDX-License-Identifier: BSD-2-Clause
// _CFStringCompareForHFS over names with case, ignored, composed and supplementary characters; same output with Apple's CoreFoundation and ours.
#include "t.h"
#include <dlfcn.h>

int main(void) {
    alarm(60);
    start();
    CFComparisonResult (*compare)(CFStringRef, CFStringRef, CFOptionFlags) = dlsym(RTLD_DEFAULT, "_CFStringCompareForHFS");
    if (!compare) { printf("missing\n"); return 0; }
    static const char *names[] = {
        "", "a", "A", "b", "B", "ab", "aB", "a b", "abc", "a_", "a~", "a.txt", "A.TXT", "10", "9", "\xc3\xa9", "\xc3\x89", "e\xcc\x81", "E\xcc\x81", "e",
        "f", "a\xe2\x80\x8c" "b", "ab\xe2\x80\x8c", "\xe2\x80\x8c", "a\xcc\x88\xcc\xa3", "a\xcc\xa3\xcc\x88", "\xc3\xa4\xcc\xa3", "\xc3\x86", "\xc3\xa6",
        "\xf0\x9f\x8d\x90", "\xf0\x9f\x8d\x8f", "\xef\xbc\xa1", "\xef\xbd\x81", "\xed\x95\x9c", "\xe1\x84\x92\xe1\x85\xa1\xe1\x86\xab", "a\xcc\x81z", "\xc3\xa1z", "\xc3\xa1y",
    };
    const int count = sizeof names / sizeof *names;
    static const CFOptionFlags flags[] = {0, 1, 16, 17, 512, 513, 529};
    for (unsigned f = 0; f < sizeof flags / sizeof *flags; f++) {
        printf("%3lu:", (unsigned long)flags[f]);
        for (int i = 0; i < count; i++) {
            CFStringRef a = CFStringCreateWithCString(NULL, names[i], kCFStringEncodingUTF8);
            printf(" ");
            for (int j = 0; j < count; j++) {
                CFStringRef b = CFStringCreateWithCString(NULL, names[j], kCFStringEncodingUTF8);
                long r = compare(a, b, flags[f]);
                putchar(r < 0 ? '<' : r > 0 ? '>' : '=');
                CFRelease(b);
            }
            CFRelease(a);
        }
        printf("\n");
    }
    return 0;
}
