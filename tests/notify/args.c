// SPDX-License-Identifier: BSD-2-Clause
// What Foundation makes of the command line with the CoreFoundation that dyld gives the process (same lines with Apple's and ours).
extern void *dlopen(const char *, int);
extern void *objc_getClass(const char *);
extern void *sel_registerName(const char *);
extern void *objc_msgSend(void *, void *, ...);
extern void *dlsym(void *, const char *);
extern int printf(const char *, ...);
extern int fflush(void *);

#define msg(o, s, ...) objc_msgSend(o, sel_registerName(s), ##__VA_ARGS__)
#define str(s) ((const char *)msg(s, "UTF8String"))

int main(void) {
    if (!dlopen("/System/Library/Frameworks/Foundation.framework/Foundation", 2)) return 1;
    void *a = msg(msg(objc_getClass("NSProcessInfo"), "processInfo"), "arguments");
    long n = (long)msg(a, "count");
    void *read = msg(objc_getClass("NSString"), "stringWithUTF8String:", "read");
    printf("count %ld\n", n);
    {
        void *(*create)(void *, long) = dlsym((void *)-2, "CFStringCreateMutable");
        void (*replaceAll)(void *, void *) = dlsym((void *)-2, "CFStringReplaceAll");
        long (*length)(void *) = dlsym((void *)-2, "CFStringGetLength");
        void *s = msg(a, "objectAtIndex:", 1L), *m = create(0, 0);
        printf("class of an argument %s, CFStringGetLength %ld\n", str(msg(msg(s, "class"), "description")), length(s));
        replaceAll(m, s);
        printf("after CFStringReplaceAll %ld [%s] class %s\n", length(m), str(m), str(msg(msg(m, "class"), "description")));
        fflush(0);
    }
    for (long i = 1; i < n; i++) {
        void *s = msg(a, "objectAtIndex:", i);
        printf("%ld %s length %ld equal-read %d lower %s hash-equal %d\n", i, str(s), (long)msg(s, "length"), (int)(char)(long)msg(s, "isEqualToString:", read),
            str(msg(s, "lowercaseString")), (long)msg(s, "hash") == (long)msg(read, "hash"));
        fflush(0);
    }
    printf("class %s\n", str(msg(msg(a, "class"), "description"))); fflush(0);
    void *m = msg(a, "mutableCopy");
    msg(m, "removeObjectAtIndex:", 0L);
    printf("after remove: count %ld first %s contains %d\n", (long)msg(m, "count"), str(msg(m, "objectAtIndex:", 0L)), (int)(char)(long)msg(m, "containsObject:", read));
    return 0;
}
