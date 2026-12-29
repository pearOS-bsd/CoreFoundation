// SPDX-License-Identifier: BSD-2-Clause
// The private preference calls Apple's daemons and programs import, against cfprefsd; same output with Apple's CoreFoundation and ours.
// Only a domain of its own (org.pearos.parity.spi6) is written.  Looked up by name.
#include "t.h"
#include <dlfcn.h>
#include <pwd.h>
#include <sys/stat.h>

#define F(type, name, ...) type (*name)(__VA_ARGS__) = dlsym(RTLD_DEFAULT, #name); if (!name) printf("missing " #name "\n")
#define APP CFSTR("org.pearos.parity.spi6")
#define BOX CFSTR("org.pearos.parity.spi6box")

static void print(const char *label, CFTypeRef o) {
    char b[2048] = "(null)";
    if (o && CFGetTypeID(o) == CFStringGetTypeID()) CFStringGetCString(o, b, sizeof b, kCFStringEncodingUTF8);
    else if (o && CFGetTypeID(o) == CFURLGetTypeID()) CFStringGetCString(CFURLGetString(o), b, sizeof b, kCFStringEncodingUTF8);
    else if (o && CFGetTypeID(o) == CFNumberGetTypeID()) { long n; CFNumberGetValue(o, kCFNumberLongType, &n); snprintf(b, sizeof b, "%ld", n); }
    const char *home = getpwuid(getuid())->pw_dir;
    char *h = strstr(b, home);
    printf("%s: %s%s\n", label, h ? "~" : "", h ? h + strlen(home) : b);
}

int main(void) {
    alarm(60);
    setvbuf(stdout, NULL, _IONBF, 0);
    start();
    F(Boolean, _CFPreferencesHasAppValue, CFStringRef, CFStringRef, CFStringRef, CFURLRef);
    F(CFTypeRef, _CFPreferencesCopyValueNoCache, CFStringRef, CFStringRef, CFStringRef, CFStringRef);
    F(void, _CFPreferencesSetDaemonCacheEnabled, CFStringRef, CFStringRef, CFStringRef, CFStringRef, Boolean);
    F(void, _CFPreferencesSetAccessRestricted, CFStringRef, Boolean);
    F(void, _CFPrefsSetReadOnly, Boolean);
    F(void, _CFPrefsSetDirectModeEnabled, Boolean);
    F(void, CFPreferencesFlushCaches, void);
    F(CFDictionaryRef, _CFPreferencesCopyApplicationMap, CFStringRef, CFStringRef);
    F(CFStringRef, _CFPreferencesCopyPathForManagedDomain, CFStringRef, CFStringRef, Boolean);
    F(CFURLRef, _CFPreferencesCopyInUseContainerURLMatchingApplication, CFStringRef, CFStringRef, CFStringRef);
    F(Boolean, _CFPreferencesWriteDomainDictionaryToPath, CFDictionaryRef, CFStringRef, CFStringRef);
    F(void, _CFPreferencesPostValuesChangedInDomains, CFArrayRef);
    F(void, _CFPreferencesManagementStatusChangedForDomains, CFArrayRef);

    int one = 1;
    CFNumberRef n = CFNumberCreate(NULL, kCFNumberIntType, &one);
    CFPreferencesSetAppValue(CFSTR("k"), n, APP);
    printf("sync %d\n", CFPreferencesAppSynchronize(APP));
    printf("has: %d %d\n", _CFPreferencesHasAppValue(CFSTR("k"), APP, NULL, NULL), _CFPreferencesHasAppValue(CFSTR("no"), APP, NULL, NULL));
    print("no cache", _CFPreferencesCopyValueNoCache(CFSTR("k"), APP, kCFPreferencesCurrentUser, kCFPreferencesAnyHost));
    _CFPreferencesSetDaemonCacheEnabled(APP, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, NULL, false);
    print("without daemon cache", CFPreferencesCopyAppValue(CFSTR("k"), APP));
    _CFPreferencesSetAccessRestricted(APP, true);
    print("restricted, own read", CFPreferencesCopyAppValue(CFSTR("k"), APP));
    _CFPreferencesSetAccessRestricted(APP, false);
    CFPreferencesFlushCaches();
    print("after flush", CFPreferencesCopyAppValue(CFSTR("k"), APP));

    print("managed path any", _CFPreferencesCopyPathForManagedDomain(APP, kCFPreferencesAnyUser, false));
    CFStringRef mine = _CFPreferencesCopyPathForManagedDomain(APP, kCFPreferencesCurrentUser, false);
    CFStringRef who = CFStringCreateWithCString(NULL, getpwuid(getuid())->pw_name, kCFStringEncodingUTF8);
    printf("managed path of the user ends with the name: %d\n", mine && CFStringFind(mine, who, 0).location != kCFNotFound);
    print("managed path named", _CFPreferencesCopyPathForManagedDomain(APP, CFSTR("nobody"), false));
    print("managed path global", _CFPreferencesCopyPathForManagedDomain(kCFPreferencesAnyApplication, kCFPreferencesAnyUser, false));

    CFDictionaryRef map = _CFPreferencesCopyApplicationMap(kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
    CFArrayRef folders = map ? CFDictionaryGetValue(map, APP) : NULL;
    printf("map: %d has domain %d folders %ld\n", map != NULL, folders != NULL, folders ? CFArrayGetCount(folders) : -1);
    if (folders) print("map folder", CFArrayGetValueAtIndex(folders, 0));
    printf("map of another user: %d\n", _CFPreferencesCopyApplicationMap(kCFPreferencesAnyUser, kCFPreferencesAnyHost) != NULL);

    char box[1024];
    const char *home = getpwuid(getuid())->pw_dir;
    printf("container none: %d\n", _CFPreferencesCopyInUseContainerURLMatchingApplication(BOX, kCFPreferencesCurrentUser, kCFPreferencesAnyHost) != NULL);
    snprintf(box, sizeof box, "%s/Library/Containers/org.pearos.parity.spi6box", home); mkdir(box, 0700);
    snprintf(box, sizeof box, "%s/Library/Containers/org.pearos.parity.spi6box/Data", home); mkdir(box, 0700);
    snprintf(box, sizeof box, "%s/Library/Containers/org.pearos.parity.spi6box/Data/Library", home); mkdir(box, 0700);
    snprintf(box, sizeof box, "%s/Library/Containers/org.pearos.parity.spi6box/Data/Library/Preferences", home); mkdir(box, 0700);
    snprintf(box, sizeof box, "%s/Library/Containers/org.pearos.parity.spi6box/Data/Library/Preferences/org.pearos.parity.spi6box.plist", home);
    FILE *f = fopen(box, "w");
    if (f) { fputs("{}", f); fclose(f); }
    print("container url", _CFPreferencesCopyInUseContainerURLMatchingApplication(BOX, kCFPreferencesCurrentUser, kCFPreferencesAnyHost));
    unlink(box);

    const void *k = CFSTR("a"), *v = CFSTR("b");
    CFDictionaryRef d = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    printf("write to a missing folder: %d\n", _CFPreferencesWriteDomainDictionaryToPath(d, CFSTR("/private/tmp/spi6missing"), CFSTR("dom")));
    mkdir("/private/tmp/spi6out", 0700);
    printf("write to path: %d\n", _CFPreferencesWriteDomainDictionaryToPath(d, CFSTR("/private/tmp/spi6out"), CFSTR("dom")));
    f = fopen("/private/tmp/spi6out/dom.plist", "r");
    char magic[9] = "";
    if (f) { fread(magic, 1, 8, f); fclose(f); }
    printf("written: %s\n", magic);
    CFDictionaryRef empty = CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    printf("write empty: %d", _CFPreferencesWriteDomainDictionaryToPath(empty, CFSTR("/private/tmp/spi6out"), CFSTR("dom")));
    printf(" left %d\n", access("/private/tmp/spi6out", F_OK) == 0);
    CFArrayRef domains = CFArrayCreate(NULL, (const void **)&k, 1, &kCFTypeArrayCallBacks);
    _CFPreferencesPostValuesChangedInDomains(domains);
    _CFPreferencesManagementStatusChangedForDomains(domains);
    printf("posted\n");

    _CFPrefsSetReadOnly(true);
    CFPreferencesSetAppValue(CFSTR("ro"), n, APP);
    CFPreferencesAppSynchronize(APP);
    CFPreferencesFlushCaches();
    print("read only write", CFPreferencesCopyAppValue(CFSTR("ro"), APP));
    _CFPrefsSetReadOnly(false);
    CFPreferencesAppSynchronize(APP);
    // what direct mode reads depends on when the daemon wrote the file, so only its own write is read back
    _CFPrefsSetDirectModeEnabled(true);
    CFPreferencesSetAppValue(CFSTR("direct"), n, APP);
    CFPreferencesAppSynchronize(APP);
    print("direct mode", CFPreferencesCopyAppValue(CFSTR("direct"), APP));
    CFPreferencesSetAppValue(CFSTR("direct"), NULL, APP);
    CFPreferencesAppSynchronize(APP);
    _CFPrefsSetDirectModeEnabled(false);
    CFPreferencesSetAppValue(CFSTR("k"), NULL, APP);
    CFPreferencesSetAppValue(CFSTR("ro"), NULL, APP);
    CFPreferencesAppSynchronize(APP);
    return 0;
}
