#include <stdio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
static void p(const char *what, CFTypeRef o) { printf("%-28s %s\n", what, object_getClassName((id)o)); }
int main(void) {
    const void *k[] = {CFSTR("a"), CFSTR("b")};
    const void *v[] = {CFSTR("1"), CFSTR("2")};
    const CFDictionaryKeyCallBacks *K = &kCFTypeDictionaryKeyCallBacks, *S = &kCFCopyStringDictionaryKeyCallBacks;
    const CFDictionaryValueCallBacks *V = &kCFTypeDictionaryValueCallBacks;
    p("dict empty", CFDictionaryCreate(0, 0, 0, 0, K, V));
    p("dict one", CFDictionaryCreate(0, k, v, 1, K, V));
    p("dict two", CFDictionaryCreate(0, k, v, 2, K, V));
    p("dict two copystring", CFDictionaryCreate(0, k, v, 2, S, V));
    p("dict two null callbacks", CFDictionaryCreate(0, k, v, 2, 0, 0));
    CFMutableDictionaryRef m = CFDictionaryCreateMutable(0, 0, K, V);
    p("mutable", m);
    p("mutable capacity 4", CFDictionaryCreateMutable(0, 4, K, V));
    p("mutable null callbacks", CFDictionaryCreateMutable(0, 0, 0, 0));
    p("copy of mutable", CFDictionaryCreateCopy(0, m));
    p("mutable copy", CFDictionaryCreateMutableCopy(0, 0, m));
    p("array empty", CFArrayCreate(0, 0, 0, &kCFTypeArrayCallBacks));
    p("array two", CFArrayCreate(0, k, 2, &kCFTypeArrayCallBacks));
    p("mutable array", CFArrayCreateMutable(0, 0, &kCFTypeArrayCallBacks));
    p("set two", CFSetCreate(0, k, 2, &kCFTypeSetCallBacks));
    p("mutable set", CFSetCreateMutable(0, 0, &kCFTypeSetCallBacks));
    p("data", CFDataCreate(0, (const UInt8 *)"x", 1));
    p("mutable data", CFDataCreateMutable(0, 0));
    p("string", CFStringCreateWithCString(0, "a long enough string to not be tagged", kCFStringEncodingUTF8));
    p("mutable string", CFStringCreateMutable(0, 0));
    int one = 1;
    p("number", CFNumberCreate(0, kCFNumberIntType, &one));
    p("date", CFDateCreate(0, 1));
    p("url", CFURLCreateWithString(0, CFSTR("file:///tmp"), 0));
    return 0;
}
