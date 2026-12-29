// SPDX-License-Identifier: BSD-2-Clause
// Private names that Apple's libraries and programs other than Foundation and AppKit import (src/CFPearSPI5.c and others); every line
// printed must be the same with Apple's CoreFoundation and with ours.  The functions are looked up by name (the SDK has no stubs for all).
#include "t.h"
#include <dlfcn.h>
#include <mach/mach.h>
#include <malloc/malloc.h>
#include <sys/xattr.h>
#include <sys/stat.h>
#include <unistd.h>

#define F(type, name, ...) type (*name)(__VA_ARGS__) = dlsym(RTLD_DEFAULT, #name); if (!name) printf("missing " #name "\n")

static void print(const char *label, CFTypeRef o) {
    if (!o) { printf("%s: (null)\n", label); return; }
    char b[2048];
    if (CFGetTypeID(o) == CFStringGetTypeID()) {
        CFStringGetCString(o, b, sizeof b, kCFStringEncodingUTF8);
        printf("%s: %s\n", label, b);
        return;
    }
    CFDataRef d = CFPropertyListCreateData(NULL, o, kCFPropertyListXMLFormat_v1_0, 0, NULL);
    if (!d) { printf("%s: type %lu\n", label, CFGetTypeID(o)); return; }
    printf("%s: %.*s", label, (int)CFDataGetLength(d), CFDataGetBytePtr(d));
    CFRelease(d);
}

int main(void) {
    alarm(60);
    setvbuf(stdout, NULL, _IONBF, 0);
    start();
    {	// allocator of a zone
        F(CFAllocatorRef, CFAllocatorCreateWithZone, CFAllocatorRef, malloc_zone_t *);
        malloc_zone_t *zone = malloc_create_zone(0, 0);
        CFAllocatorRef a = CFAllocatorCreateWithZone(NULL, zone);
        void *p = CFAllocatorAllocate(a, 100, 0);
        p = CFAllocatorReallocate(a, p, 5000, 0);
        printf("zone allocator: %d %d\n", a != NULL, malloc_zone_from_ptr(p) == zone);
        CFAllocatorDeallocate(a, p);
    }
    {	// mutability
        F(Boolean, __CFStringIsMutable, CFStringRef);
        F(Boolean, __CFDataMtbl, CFDataRef);
        CFMutableStringRef m = CFStringCreateMutable(NULL, 0);
        CFStringRef i = CFStringCreateWithCString(NULL, "an immutable string that is long enough", kCFStringEncodingUTF8);
        printf("string mutable: %d %d %d\n", __CFStringIsMutable(m), __CFStringIsMutable(i), __CFStringIsMutable(CFSTR("x")));
        CFMutableDataRef md = CFDataCreateMutable(NULL, 0);
        CFDataRef id = CFDataCreate(NULL, (const UInt8 *)"abc", 3);
        printf("data mutable: %d %d\n", __CFDataMtbl(md), __CFDataMtbl(id));
    }
    {	// system version
        F(CFDictionaryRef, _CFCopySupplementalVersionDictionary, void);
        CFDictionaryRef d = _CFCopySupplementalVersionDictionary();
        print("product", d ? CFDictionaryGetValue(d, CFSTR("ProductName")) : NULL);
        print("version", d ? CFDictionaryGetValue(d, CFSTR("ProductVersion")) : NULL);
        print("build", d ? CFDictionaryGetValue(d, CFSTR("ProductBuildVersion")) : NULL);
    }
    {	// XPC
        F(void *, _CFXPCCreateXPCMessageWithCFObject, CFTypeRef);
        F(CFTypeRef, _CFXPCCreateCFObjectFromXPCMessage, void *);
        const void *k = CFSTR("k"), *v = CFSTR("v");
        CFDictionaryRef d = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        void *m = _CFXPCCreateXPCMessageWithCFObject(d);
        CFTypeRef back = m ? _CFXPCCreateCFObjectFromXPCMessage(m) : NULL;
        printf("xpc: %d %d\n", m != NULL, back && CFEqual(back, d));
    }
    {	// Mach ports
        F(int, _CFMachPortSetOptions, CFMachPortRef, CFOptionFlags);
        F(int, _CFMessagePortSetOptions, CFMessagePortRef, CFOptionFlags);
        F(CFTypeRef, _CFMachPortCopyCurrentBoost, void);
        F(CFMachPortRef, _CFMachPortCreateReply, CFAllocatorRef, CFMachPortCallBack, CFMachPortContext *, Boolean *);
        Boolean freeInfo = false;
        CFMachPortRef p = CFMachPortCreate(NULL, NULL, NULL, NULL);
        printf("port options: %d %d\n", _CFMachPortSetOptions(p, 0), _CFMachPortSetOptions(p, 0x40));
        CFMessagePortRef mp = CFMessagePortCreateLocal(NULL, NULL, NULL, NULL, NULL);
        printf("message port options: %d\n", _CFMessagePortSetOptions(mp, 0));
        printf("current boost: %d\n", _CFMachPortCopyCurrentBoost() != NULL);
        CFMachPortRef r = _CFMachPortCreateReply(NULL, NULL, NULL, &freeInfo);
        mach_port_t port = r ? CFMachPortGetPort(r) : 0;
        mach_port_type_t type = 0;
        mach_port_type(mach_task_self(), port, &type);
        printf("reply port: %d valid %d freeInfo %d rights %x\n", r != NULL, r && CFMachPortIsValid(r), freeInfo, type & 0x1f0000);
        if (r) CFMachPortInvalidate(r);
        type = 0;
        kern_return_t after = mach_port_type(mach_task_self(), port, &type);
        printf("reply port after invalidate: %d %x\n", after == KERN_SUCCESS, type & 0x1f0000);
    }
    {	// promise names
        F(Boolean, _CFURLIsPromiseName, CFStringRef);
        F(Boolean, _CFURLCStringIsPromiseName, const char *);
        F(CFStringRef, _CFURLCopyPromiseNameOfLogicalURL, CFURLRef);
        F(CFURLRef, _CFURLCopyPromiseURLOfLogicalURL, CFURLRef);
        F(CFStringRef, _CFURLCopyLogicalNameOfPromiseAtURL, CFURLRef, CFErrorRef *);
        const char *names[] = {".a.icloud", "a.icloud", ".icloud", ".a.ICLOUD", ".x.txt.icloud", "", "plain"};
        for (int i = 0; i < 7; i++) {
            CFStringRef s = CFStringCreateWithCString(NULL, names[i], kCFStringEncodingUTF8);
            printf("promise name '%s': %d %d\n", names[i], _CFURLIsPromiseName(s), _CFURLCStringIsPromiseName(names[i]));
        }
        const char *paths[] = {"/tmp/x/report.pdf", "/tmp/x/archive.tar.gz", "/tmp/x/noext", "/tmp/x/.hidden",
            "/tmp/x/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.pdf"};
        for (int i = 0; i < 5; i++) {
            CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)paths[i], strlen(paths[i]), false);
            CFStringRef n = _CFURLCopyPromiseNameOfLogicalURL(u);
            print("promise of", n);
            printf("length %ld\n", n ? CFStringGetLength(n) : -1);
            CFURLRef p = _CFURLCopyPromiseURLOfLogicalURL(u);
            print("promise url", p ? CFURLGetString(p) : NULL);
        }
        CFErrorRef e = NULL;
        CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)"/etc/hosts", 10, false);
        print("logical name of a plain file", _CFURLCopyLogicalNameOfPromiseAtURL(u, &e));
        printf("error %ld\n", e ? CFErrorGetCode(e) : 0);
    }
    {	// URL as a property list
        F(CFDictionaryRef, _CFURLCopyExtendedPropertyListPrimitive, CFURLRef, void *);
        F(CFDataRef, _CFURLCopyAliasFromPropertyListRepresentation, CFTypeRef);
        CFURLRef base = CFURLCreateWithString(NULL, CFSTR("http://example.org/a/"), NULL);
        CFURLRef u = CFURLCreateWithString(NULL, CFSTR("b?c"), base);
        print("plist of relative", _CFURLCopyExtendedPropertyListPrimitive(u, NULL));
        print("plist of absolute", _CFURLCopyExtendedPropertyListPrimitive(base, NULL));
        const void *k = CFSTR("_CFURLAliasData"), *v = CFDataCreate(NULL, (const UInt8 *)"al", 2);
        CFDictionaryRef d = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        print("alias", _CFURLCopyAliasFromPropertyListRepresentation(d));
        print("alias of a string", _CFURLCopyAliasFromPropertyListRepresentation(CFSTR("x")));
    }
    {	// protected folders
        F(Boolean, _CFURLIsProtectedDirectory, CFURLRef);
        const char *home = getenv("HOME");
        const char *suffixes[] = {"", "/Desktop", "/Documents", "/Library/Fonts", "/Library/Caches", "/nothing"};
        for (int i = 0; i < 6; i++) {
            char p[1024];
            snprintf(p, sizeof p, "%s%s", home, suffixes[i]);
            CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)p, strlen(p), true);
            printf("protected ~%s: %d\n", suffixes[i], _CFURLIsProtectedDirectory(u));
        }
        const char *paths[] = {"/", "/Applications", "/System", "/Users", "/private", "/tmp", "/usr/bin", "/System/Volumes/Data", "/System/Volumes/Preboot", "/System/Cryptexes/OS"};
        for (int i = 0; i < 10; i++) {
            CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)paths[i], strlen(paths[i]), true);
            printf("protected %s: %d\n", paths[i], _CFURLIsProtectedDirectory(u));
        }
    }
    {	// bidirectional classes
        F(void, CFUniCharGetBidiCategory, const UniChar *, CFIndex, uint8_t *);
        F(CFIndex, CFUniCharGetFirstBidiParagraphLength, uint8_t *, CFIndex);
        UniChar text[] = {'a', '1', ' ', '.', 0x5d0, 0x627, 0x661, '\t', 0xd834, 0xdd1e, 0xd83d, 0xde00, 0x202b, 0x202c, '\n', 'b', 0x2029, '+', '%', 0x300, 0x2066};
        uint8_t c[32];
        CFUniCharGetBidiCategory(text, 21, c);
        printf("bidi:");
        for (int i = 0; i < 21; i++) printf(" %d", c[i]);
        CFIndex n = CFUniCharGetFirstBidiParagraphLength(c, 21);
        printf("\nparagraph %ld:", n);
        for (int i = 0; i < n; i++) printf(" %d", c[i]);
        printf("\n");
    }
    {	// colours and images need AppKit
        F(CFTypeRef, _NSURLCreateNSColorWithRGBAValues, float, float, float, float);
        printf("colour without AppKit: %d\n", _NSURLCreateNSColorWithRGBAValues(1, 0, 0, 1) != NULL);
    }
    {	// self test log
        F(void, CFLogTest, Boolean, CFStringRef, ...);
        CFLogTest(false, CFSTR("value %d %@"), 7, CFSTR("seven"));
        char p[1024], line[256] = "";
        snprintf(p, sizeof p, "%s/Library/Logs/spi5_%d.selftest.txt", getenv("HOME"), getpid());
        FILE *f = fopen(p, "r");
        if (f) { fgets(line, sizeof line, f); fclose(f); unlink(p); }
        printf("log: %d %s", f != NULL, strlen(line) > 20 ? line + 20 : "\n");
    }
    return 0;
}
