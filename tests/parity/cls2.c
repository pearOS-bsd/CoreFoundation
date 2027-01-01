#include <stdio.h>
#include <float.h>
#include <math.h>
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <string.h>
static void p(const char *what, CFTypeRef o) { printf("%-28s %s\n", what, object_getClassName((id)o)); }
int main(void) {
    const void *k[] = {CFSTR("a"), CFSTR("b")}, *v[] = {CFSTR("1"), CFSTR("2")};
    const CFDictionaryKeyCallBacks *K = &kCFTypeDictionaryKeyCallBacks, *S = &kCFCopyStringDictionaryKeyCallBacks;
    const CFDictionaryValueCallBacks *V = &kCFTypeDictionaryValueCallBacks;
    p("d0 type", CFDictionaryCreate(0, k, v, 0, K, V));
    p("d1 type", CFDictionaryCreate(0, k, v, 1, K, V));
    p("d0 copystring", CFDictionaryCreate(0, k, v, 0, S, V));
    p("d1 copystring", CFDictionaryCreate(0, k, v, 1, S, V));
    p("d0 copystring null args", CFDictionaryCreate(0, 0, 0, 0, S, V));
    CFDictionaryRef e = CFDictionaryCreate(0, 0, 0, 0, K, V), o = CFDictionaryCreate(0, k, v, 1, K, V);
    p("copy of d0", CFDictionaryCreateCopy(0, e));
    p("copy of d1", CFDictionaryCreateCopy(0, o));
    p("a0 type", CFArrayCreate(0, 0, 0, &kCFTypeArrayCallBacks));
    p("a1 type", CFArrayCreate(0, k, 1, &kCFTypeArrayCallBacks));
    p("a0 null callbacks", CFArrayCreate(0, 0, 0, 0));
    p("copy of a0", CFArrayCreateCopy(0, CFArrayCreate(0, 0, 0, &kCFTypeArrayCallBacks)));
    p("copy of empty mutable", CFArrayCreateCopy(0, CFArrayCreateMutable(0, 0, &kCFTypeArrayCallBacks)));
    CFTypeRef a = CFArrayCreate(0, 0, 0, &kCFTypeArrayCallBacks), b = CFArrayCreate(0, 0, 0, &kCFTypeArrayCallBacks);
    printf("a0 same %d count %ld rc %ld type %d\n", a == b, CFArrayGetCount(a), CFGetRetainCount(a), CFGetTypeID(a) == CFArrayGetTypeID());
    CFTypeRef c = CFDictionaryCreateCopy(0, CFDictionaryCreateMutable(0, 0, K, V));
    printf("d0 rc %ld type %d get %p\n", CFGetRetainCount(c), CFGetTypeID(c) == CFDictionaryGetTypeID(), CFDictionaryGetValue(c, k[0]));
    double t[] = {0, 1, -1, 0.5, 1e-300, 1e-40, 1e30, 1e40, 7.5e8, -978307200.0, 3600.25, INFINITY, -INFINITY, NAN, -0.0, DBL_MIN, DBL_MAX, 63113904000.0, -63114076800.0};
    for (int i = 0; i < (int)(sizeof t / sizeof *t); i++) {
        CFDateRef d = CFDateCreate(0, t[i]);
        uintptr_t obf = (uintptr_t)d;
        extern uintptr_t objc_debug_taggedpointer_obfuscator;
        printf("date %-16.6g %-18s tagged %d payload %016lx hash %lu rc %ld abs %.17g\n", t[i], object_getClassName((id)d), (int)(obf & 1),
               (obf & 1) ? (obf ^ objc_debug_taggedpointer_obfuscator) : 0UL, (unsigned long)CFHash(d), CFGetRetainCount(d), CFDateGetAbsoluteTime(d));
    }
    CFDateRef x = CFDateCreate(0, 5), y = CFDateCreate(0, 5);
    printf("dates same %d equal %d cmp %ld\n", x == y, CFEqual(x, y), (long)CFDateCompare(x, y, 0));
    CFStringRef s = CFCopyDescription(x);
    char buf[300];
    CFStringGetCString(s, buf, sizeof buf, kCFStringEncodingUTF8);
    printf("desc %s\n", buf);
    CFArrayRef none = CFArrayCreate(0, 0, 0, &kCFTypeArrayCallBacks), one = CFArrayCreate(0, k, 1, &kCFTypeArrayCallBacks);
    CFDictionaryRef dnone = CFDictionaryCreate(0, k, v, 0, S, V), done = CFDictionaryCreate(0, k, v, 1, S, V);
    CFMutableArrayRef more = CFArrayCreateMutableCopy(0, 0, none);
    CFArrayAppendArray(more, one, CFRangeMake(0, 1));
    CFMutableDictionaryRef dmore = CFDictionaryCreateMutableCopy(0, 0, dnone);
    CFDictionaryAddValue(dmore, k[1], v[1]);
    printf("empty %ld %d %ld %d %ld\n", CFArrayGetCount(more), CFArrayContainsValue(none, CFRangeMake(0, 0), k[0]),
           CFArrayGetFirstIndexOfValue(none, CFRangeMake(0, 0), k[0]), CFEqual(none, CFArrayCreateMutable(0, 0, &kCFTypeArrayCallBacks)), CFDictionaryGetCount(dmore));
    printf("one %ld %d %ld %d %d %d\n", CFArrayGetCount(one), CFEqual(CFArrayGetValueAtIndex(one, 0), k[0]), CFDictionaryGetCount(done),
           CFDictionaryContainsKey(done, k[0]), CFDictionaryContainsKey(dnone, k[0]), CFPropertyListIsValid(done, kCFPropertyListXMLFormat_v1_0));
    CFDataRef plist = CFPropertyListCreateData(0, none, kCFPropertyListBinaryFormat_v1_0, 0, 0);
    CFDateRef when = CFDateCreate(0, 12.5);
    CFDataRef date = CFPropertyListCreateData(0, when, kCFPropertyListBinaryFormat_v1_0, 0, 0);
    printf("plist %ld %ld type %d diff %g\n", plist ? CFDataGetLength(plist) : -1, date ? CFDataGetLength(date) : -1,
           CFGetTypeID(when) == CFDateGetTypeID(), CFDateGetTimeIntervalSinceDate(when, x));
    return 0;
}

