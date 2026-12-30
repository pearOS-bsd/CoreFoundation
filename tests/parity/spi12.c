// SPDX-License-Identifier: BSD-2-Clause
// CFPasteboardBeginGeneration answers two words: the error and the new generation.  AppKit writes with the second one.
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>

typedef struct __CFPasteboard *Pasteboard;
typedef struct { int err; long generation; } Generation;
extern Pasteboard CFPasteboardCreate(CFAllocatorRef allocator, CFStringRef name);
extern Generation CFPasteboardBeginGeneration(Pasteboard pasteboard);
extern long CFPasteboardGetGenerationCount(Pasteboard pasteboard);
extern int CFPasteboardSetData(Pasteboard pasteboard, long generation, long item, CFStringRef flavor, CFDataRef data, long flags);

int main(void) {
    Pasteboard pb = CFPasteboardCreate(NULL, CFSTR("org.pearos.parity.generation"));
    CFDataRef data = CFDataCreate(NULL, (const UInt8 *)"text", 4);
    for (int i = 0; i < 2; i++) {
        Generation g = CFPasteboardBeginGeneration(pb);
        printf("begin %d same as count %d\n", g.err, g.generation == CFPasteboardGetGenerationCount(pb));
        printf("write %d\n", CFPasteboardSetData(pb, g.generation, 1, CFSTR("public.utf8-plain-text"), data, 0));
    }
    return 0;
}
