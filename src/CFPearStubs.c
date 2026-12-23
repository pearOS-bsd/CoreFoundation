// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// Report of the stubs that tools/build.py adds for the names of Apple's CoreFoundation that nothing here defines yet (stubs/functions.txt minus what
// the sources define; the build writes the rest to stubs.txt).  A stub answers 0 and calls this once on its first call.  PEAR_CF_TRACE=1 prints
// "cf-stub: NAME" on stderr, so a real program shows which of the missing names it needs (the count of stub hits).  A stub is not an implementation:
// the list shrinks as names get real code, and a name that stays on the list is "not done".
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void __CFPearStubHit(const char *name) {
    const char *t = getenv("PEAR_CF_TRACE");
    if (!t || !*t || *t == '0') return;
    char line[256];
    size_t n = 0;
    const char *p = "cf-stub: ";
    while (*p && n < sizeof line - 2) line[n++] = *p++;
    while (*name && n < sizeof line - 2) line[n++] = *name++;
    line[n++] = '\n';
    (void)!write(2, line, n);
}
