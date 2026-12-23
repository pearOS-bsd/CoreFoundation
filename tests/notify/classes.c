// SPDX-License-Identifier: BSD-2-Clause
// The class chain of CF numbers and booleans in a process with Foundation, with the CoreFoundation that dyld gives it.
extern void *dlopen(const char *, int);
extern void *dlsym(void *, const char *);
extern void *object_getClass(void *);
extern void *class_getSuperclass(void *);
extern void *objc_getClass(const char *);
extern const char *class_getName(void *);
extern int printf(const char *, ...);

int main(void) {
    extern char *getenv(const char *);
    dlopen(getenv("NOFOUNDATION") ? "/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation" : "/System/Library/Frameworks/Foundation.framework/Foundation", 2);
    void *(*create)(void *, long, const void *) = dlsym((void *)-2, "CFNumberCreate");
    void **truth = dlsym((void *)-2, "kCFBooleanTrue");
    int value = 100000;
    void *objects[2] = { create(0, 9, &value), *truth };
    for (int i = 0; i < 2; i++) {
        printf("%s:", i ? "boolean" : "number");
        for (void *c = object_getClass(objects[i]); c; c = class_getSuperclass(c)) printf(" %s%s", class_getName(c), c == objc_getClass("NSNumber") ? "*" : "");
        unsigned char (*isNumber)(const void *) = dlsym((void *)-2, "_NSIsNSNumber");
        printf(" _NSIsNSNumber %d objc_getClass %s\n", isNumber(objects[i]), objc_getClass("NSNumber") ? "found" : "nil");
    }
    return 0;
}
