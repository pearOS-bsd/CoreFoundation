// SPDX-License-Identifier: BSD-2-Clause
// Statistical writing directions of attributed strings: strings of left-to-right and right-to-left words in every order.
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

// new in macOS 26: looked up at run time, so the program links on older systems
static bool (*statistical)(CFAttributedStringRef, CFRange, int8_t, uint8_t *, uint8_t *);

static void run(const char *label, const UniChar *text, CFIndex length) {
    CFStringRef s = CFStringCreateWithCharacters(NULL, text, length);
    CFAttributedStringRef a = CFAttributedStringCreate(NULL, s, NULL);
    uint8_t levels[256], resolved[256];
    memset(levels, 9, sizeof levels);
    memset(resolved, 9, sizeof resolved);
    Boolean odd = statistical(a, CFRangeMake(0, length), -1, levels, resolved);
    printf("%s: %d levels ", label, odd);
    for (CFIndex i = 0; i < length; i++) printf("%d", levels[i]);
    printf(" base ");
    for (CFIndex i = 0; i < length; i++) printf("%d", resolved[i]);
    printf("\n");
    CFRelease(a);
    CFRelease(s);
}

// L an English word, R a Hebrew word, A an Arabic word, D digits, N Arabic digits, . punctuation, n newline, P paragraph separator, M left-to-right
// mark, W right-to-left mark, U a URL, H a hashtag, I / J isolate start / end
static CFIndex expand(const char *spec, UniChar *out) {
    CFIndex n = 0;
    for (const char *p = spec; *p; p++) {
        const char *ascii = NULL;
        switch (*p) {
        case 'L': ascii = "ab"; break;
        case 'R': out[n++] = 0x5d0; out[n++] = 0x5d1; break;
        case 'A': out[n++] = 0x627; out[n++] = 0x628; break;
        case 'D': ascii = "12"; break;
        case 'N': out[n++] = 0x661; out[n++] = 0x662; break;
        case 'n': out[n++] = '\n'; break;
        case 'P': out[n++] = 0x2029; break;
        case 'M': out[n++] = 0x200e; break;
        case 'W': out[n++] = 0x200f; break;
        case 'U': ascii = "http://a.b"; break;
        case 'H': ascii = "#ab"; break;
        case 'I': out[n++] = 0x2067; break;
        case 'J': out[n++] = 0x2069; break;
        default: out[n++] = (UniChar)*p;
        }
        while (ascii && *ascii) out[n++] = (UniChar)*ascii++;
    }
    return n;
}

static void spec(const char *s) {
    UniChar text[256];
    CFIndex n = expand(s, text);
    run(s, text, n);
}

int main(void) {
    statistical = dlsym(RTLD_DEFAULT, "CFAttributedStringGetStatisticalWritingDirections");
    if (!statistical) {
        printf("not in this macOS\n");
        return 0;
    }
    // every pair of counts of words up to six, the left-to-right ones first and the right-to-left ones first
    for (int l = 0; l <= 6; l++)
        for (int r = 0; r <= 6; r++) {
            char a[64], b[64];
            int n = 0, m = 0;
            if (!l && !r) continue;
            for (int i = 0; i < l; i++) { a[n++] = 'L'; a[n++] = ' '; }
            for (int i = 0; i < r; i++) { a[n++] = 'R'; a[n++] = ' '; }
            for (int i = 0; i < r; i++) { b[m++] = 'R'; b[m++] = ' '; }
            for (int i = 0; i < l; i++) { b[m++] = 'L'; b[m++] = ' '; }
            a[n - 1] = 0;
            b[m - 1] = 0;
            spec(a);
            spec(b);
        }
    static const char *cases[] = {"D", "N", "D R", "D L", "R D", ". R", "A", "L A", "A L", "L A A", "A L L", "D A L", "R.", "L.", "R L.", "L R.",
        "R R R L L L L", "R L L L L L L L", "L R R R R R R R", "MR R L", "WL L R", "L L L W", "R R R M", "U R", "R U", "U U R", "H R", "R H H",
        "IR RJ L", "L IR R RJ", "IL LJ R", "R LnL R", "L L LnR", "RPL", "R R nL L", "R(L)", "L(R)", "R 12 L", "R L D D D D D D",
        "L R R R R R R R R R R R R R R R R R R R R R R R R R R R R R R", "R L L L L L L L L L L L L L L L L L L L L L L L L L L L L L L",
        "L R R R R R R R R R R R R.", "The R R R R R R R R R R", "", "n", "nR", "L nn R", "U", "R L R L R L", "L A A A A A A A A A n R L L L L L L L L L"};
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) spec(cases[i]);
    return 0;
}
