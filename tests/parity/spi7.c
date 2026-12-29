// SPDX-License-Identifier: BSD-2-Clause
// Private bundle, run loop, format and notification calls Apple's libraries import; same output with Apple's CoreFoundation and ours.
#include "t.h"
#include <dlfcn.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <mach/machine.h>

#define F(type, name, ...) type (*name)(__VA_ARGS__) = dlsym(RTLD_DEFAULT, #name); if (!name) printf("missing " #name "\n")

static int fired;
static void observer(CFRunLoopObserverRef o, CFRunLoopActivity a, void *info) {
    if (++fired < 4) CFRunLoopRunInMode(CFSTR("spi7"), 0, false);
}
static void timer(CFRunLoopTimerRef t, void *info) {}

static CFStringRef format(CFTypeRef (*call)(CFAllocatorRef, CFDictionaryRef, CFStringRef, CFStringRef, va_list, CFErrorRef *), CFStringRef expected, CFStringRef f, ...) {
    va_list a;
    va_start(a, f);
    CFStringRef s = call(NULL, NULL, expected, f, a, NULL);
    va_end(a);
    return s;
}
static void print(const char *label, CFTypeRef o) {
    char b[1024] = "(null)";
    if (o && CFGetTypeID(o) == CFStringGetTypeID()) CFStringGetCString(o, b, sizeof b, kCFStringEncodingUTF8);
    else if (o && CFGetTypeID(o) == CFDictionaryGetTypeID()) {
        CFStringRef v = CFDictionaryGetValue(o, CFSTR("Name"));
        if (v) CFStringGetCString(v, b, sizeof b, kCFStringEncodingUTF8);
    }
    printf("%s: %s\n", label, b);
}

// a resource fork with one 'plst' resource, id 0
static void writeFork(const char *path, const char *plist) {
    unsigned char fork[2048] = {0};
    size_t n = strlen(plist), data = 256, mapAt = data + 4 + n, map = 28 + 2 + 8 + 12;
    #define PUT32(at, v) (fork[at] = (v) >> 24, fork[(at) + 1] = (v) >> 16, fork[(at) + 2] = (v) >> 8, fork[(at) + 3] = (v))
    #define PUT16(at, v) (fork[at] = (v) >> 8, fork[(at) + 1] = (v))
    PUT32(0, data); PUT32(4, mapAt); PUT32(8, 4 + n); PUT32(12, map);
    PUT32(data, n); memcpy(fork + data + 4, plist, n);
    memcpy(fork + mapAt, fork, 16);
    PUT16(mapAt + 24, 28); PUT16(mapAt + 26, map);
    PUT16(mapAt + 28, 0); memcpy(fork + mapAt + 30, "plst", 4); PUT16(mapAt + 34, 0); PUT16(mapAt + 36, 10);
    PUT16(mapAt + 38, 0); PUT16(mapAt + 40, 0xffff); PUT32(mapAt + 42, 0);
    FILE *f = fopen(path, "w");
    fclose(f);
    setxattr(path, "com.apple.ResourceFork", fork, mapAt + map, 0, 0);
}

int main(void) {
    alarm(60);
    setvbuf(stdout, NULL, _IONBF, 0);
    start();
    F(Boolean, CFBundleIsArchitectureLoadable, cpu_type_t);
    F(cpu_type_t, _CFBundleGetPreferredExecutableArchitectureForURL, CFURLRef);
    F(CFBundleRef, _CFBundleCreateUniqueWithOptions, CFAllocatorRef, CFURLRef, CFOptionFlags);
    F(CFArrayRef, _CFBundleCopyBundleLocalizationsAddingDevelopmentLocalization, CFBundleRef);
    F(CFDictionaryRef, _CFBundleCopyInfoDictionaryInResourceFork, CFURLRef);
    F(void, _CFBundleSetMainBundle, CFBundleRef);
    F(void, _CFRunLoopObserverSetRecursive, CFRunLoopObserverRef, Boolean);
    F(CFTypeRef, CFStringCreateStringWithValidatedFormatAndArguments, CFAllocatorRef, CFDictionaryRef, CFStringRef, CFStringRef, va_list, CFErrorRef *);
    F(void, _CFXNotificationResetSessionForTask, CFNotificationCenterRef);

    printf("loadable: x86_64 %d i386 %d arm64 %d ppc %d\n", CFBundleIsArchitectureLoadable(CPU_TYPE_X86_64), CFBundleIsArchitectureLoadable(CPU_TYPE_X86),
           CFBundleIsArchitectureLoadable(CPU_TYPE_ARM64), CFBundleIsArchitectureLoadable(CPU_TYPE_POWERPC));
    CFURLRef ls = CFURLCreateWithFileSystemPath(NULL, CFSTR("/bin/ls"), kCFURLPOSIXPathStyle, false);
    printf("preferred: %x\n", _CFBundleGetPreferredExecutableArchitectureForURL(ls));
    CFURLRef app = CFURLCreateWithFileSystemPath(NULL, CFSTR("/System/Library/CoreServices/Finder.app"), kCFURLPOSIXPathStyle, true);
    CFBundleRef a = CFBundleCreate(NULL, app), u = _CFBundleCreateUniqueWithOptions(NULL, app, 0);
    printf("unique: %d %d\n", u != NULL, u != a);
    print("unique identifier", u ? CFBundleGetIdentifier(u) : NULL);
    CFArrayRef l = _CFBundleCopyBundleLocalizationsAddingDevelopmentLocalization(a);
    CFArrayRef m = CFBundleCopyBundleLocalizations(a);
    printf("localizations same: %d\n", l && m && CFEqual(l, m));

    writeFork("/tmp/spi7fork", "<?xml version=\"1.0\"?><plist version=\"1.0\"><dict><key>Name</key><string>from the fork</string></dict></plist>");
    CFURLRef file = CFURLCreateWithFileSystemPath(NULL, CFSTR("/tmp/spi7fork"), kCFURLPOSIXPathStyle, false);
    print("plst", _CFBundleCopyInfoDictionaryInResourceFork(file));
    print("plst of a plain file", _CFBundleCopyInfoDictionaryInResourceFork(ls));
    unlink("/tmp/spi7fork");

    _CFBundleSetMainBundle(a);
    print("main bundle", CFBundleGetIdentifier(CFBundleGetMainBundle()));

    CFRunLoopObserverRef o = CFRunLoopObserverCreate(NULL, kCFRunLoopEntry, true, 0, observer, NULL);
    CFRunLoopTimerRef t = CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent() + 100, 0, 0, 0, timer, NULL);
    CFRunLoopAddTimer(CFRunLoopGetCurrent(), t, CFSTR("spi7"));
    CFRunLoopAddObserver(CFRunLoopGetCurrent(), o, CFSTR("spi7"));
    CFRunLoopRunInMode(CFSTR("spi7"), 0, false);
    printf("observer, not recursive: %d\n", fired);
    fired = 0;
    _CFRunLoopObserverSetRecursive(o, true);
    CFRunLoopRunInMode(CFSTR("spi7"), 0, false);
    printf("observer, recursive: %d\n", fired);

    print("validated", format(CFStringCreateStringWithValidatedFormatAndArguments, CFSTR("%d %@"), CFSTR("n=%d s=%@"), 4, CFSTR("x")));
    print("validated, not matching", format(CFStringCreateStringWithValidatedFormatAndArguments, CFSTR("%d"), CFSTR("s=%@"), CFSTR("x")));

    _CFXNotificationResetSessionForTask(CFNotificationCenterGetDistributedCenter());
    printf("session reset\n");
    return 0;
}
