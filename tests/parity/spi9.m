// SPDX-License-Identifier: BSD-2-Clause
// Methods of Apple's CoreFoundation classes that programs call and that were missing: same output with Apple's CoreFoundation and ours.
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <dlfcn.h>
#include <stdio.h>
#include <unistd.h>

typedef struct { unsigned long location, length; } Range;
#define CLASS(n) ((id)objc_getClass(n))
#define SEL_(s) sel_registerName(s)
#define M(type, ...) ((type (*)())objc_msgSend)
#define ID(o, s, ...) M(id)(o, SEL_(s), ##__VA_ARGS__)
#define N(o, s, ...) M(unsigned long)(o, SEL_(s), ##__VA_ARGS__)
#define S(s) ((id)CFSTR(s))

static void print(const char *label, id o) {
    char b[1024] = "(null)";
    if (o) CFStringGetCString((CFStringRef)ID(o, "description"), b, sizeof b, kCFStringEncodingUTF8);
    printf("%s: %s\n", label, b);
}
static const char *utf(id s) {
    static char b[512];
    b[0] = 0;
    CFStringGetCString((CFStringRef)s, b, sizeof b, kCFStringEncodingUTF8);
    return b;
}

int main(void) {
    alarm(60);
    setvbuf(stdout, NULL, _IONBF, 0);
    Dl_info info;
    if (dladdr((void *)CFRetain, &info)) fprintf(stderr, "CoreFoundation in use: %s\n", info.dli_fname);
    id pool = ID(CLASS("NSAutoreleasePool"), "new");

    printf("secure coding: %lu %lu\n", N(CLASS("NSData"), "supportsSecureCoding") & 1, N(CLASS("NSMutableData"), "supportsSecureCoding") & 1);
    printf("time zone data: %d\n", N(ID(CLASS("NSTimeZone"), "timeZoneDataVersion"), "length") >= 5);

    CFMutableAttributedStringRef m = CFAttributedStringCreateMutable(NULL, 0);
    CFAttributedStringReplaceString(m, CFRangeMake(0, 0), CFSTR("hello world"));
    CFAttributedStringSetAttribute(m, CFRangeMake(0, 5), CFSTR("k"), CFSTR("v"));
    CFAttributedStringRef tail = CFAttributedStringCreate(NULL, CFSTR("!?"), NULL);
    id a = (id)m;
    ID(a, "appendAttributedString:", (id)tail);
    ID(a, "insertAttributedString:atIndex:", (id)tail, 5UL);
    printf("edited: %s %lu\n", utf(ID(a, "string")), N(a, "length"));
    ID(a, "deleteCharactersInRange:", (Range){5, 2});
    printf("deleted: %s\n", utf(ID(a, "string")));
    id sub = ID(a, "attributedSubstringFromRange:", (Range){0, 5});
    printf("substring: %s %lu\n", utf(ID(sub, "string")), N(sub, "length"));
    CFAttributedStringRef copy = CFAttributedStringCreateCopy(NULL, m);
    printf("equal: %lu %lu", N(a, "isEqualToAttributedString:", (id)copy) & 1, N(a, "isEqual:", (id)copy) & 1);
    printf(" %lu\n", N(a, "isEqualToAttributedString:", sub) & 1);
    CFAttributedStringRef copy2 = CFAttributedStringCreateCopy(NULL, copy);
    CFAttributedStringRef mutable2 = CFAttributedStringCreateMutableCopy(NULL, 0, copy);
    printf("CFEqual: %d %d %d", CFEqual(m, copy), CFEqual(copy, copy2), CFEqual(m, mutable2));
    printf(" isEqual: %lu %lu %lu\n", N((id)copy, "isEqual:", (id)copy2) & 1, N(a, "isEqual:", (id)mutable2) & 1, N((id)copy, "isEqual:", a) & 1);
    ID(a, "setAttributedString:", (id)tail);
    printf("set: %s\n", utf(ID(a, "string")));

    id cache = ID(CLASS("NSCache"), "new");
    ID(cache, "setObject:forKey:", S("one"), S("a"));
    ID(cache, "setObject:forKey:", S("two"), S("b"));
    id all = ID(cache, "allObjects");
    printf("cache objects: %lu %lu %lu\n", N(all, "count"), N(all, "containsObject:", S("one")) & 1, N(all, "containsObject:", S("two")) & 1);

    const void *keys[] = {CFSTR("x"), CFSTR("y"), CFSTR("x")};
    CFArrayRef list = CFArrayCreate(NULL, keys, 3, &kCFTypeArrayCallBacks);
    id set = ID(CLASS("NSDictionary"), "sharedKeySetForKeys:", (id)list);
    id d = ID(CLASS("NSMutableDictionary"), "dictionaryWithSharedKeySet:", set);
    printf("shared: %d %lu mutable %lu\n", set != NULL, N(d, "count"), N(d, "isKindOfClass:", CLASS("NSMutableDictionary")) & 1);
    ID(d, "setObject:forKey:", S("1"), S("x"));
    ID(d, "setObject:forKey:", S("2"), S("z"));
    printf("values: %lu %s", N(d, "count"), utf(ID(d, "objectForKey:", S("x"))));
    printf(" %s\n", utf(ID(d, "objectForKey:", S("z"))));
    ID(d, "removeObjectForKey:", S("x"));
    printf("after removal: %lu %d\n", N(d, "count"), ID(d, "objectForKey:", S("x")) == NULL);
    (void)pool;
    return 0;
}
