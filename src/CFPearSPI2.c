// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// Private interfaces that Apple's Foundation and AppKit import from CoreFoundation and that were stubs.  Behaviour as read from
// CoreFoundation of macOS 26.7.2 and compared with it by tests/parity/spi2.c.  The names in Mach-O carry one more underscore.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreFoundation/CFCharacterSet.h>
#include <dlfcn.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define EXPORT __attribute__((visibility("default")))

// libxpc (no header of it in the tree this is built against)
typedef void *xpc_object_t;
typedef const struct _xpc_type_s *xpc_type_t;
extern const struct _xpc_type_s _xpc_type_null, _xpc_type_bool, _xpc_type_int64, _xpc_type_double, _xpc_type_string, _xpc_type_data, _xpc_type_date, _xpc_type_uuid, _xpc_type_array, _xpc_type_dictionary;
#define XPC_TYPE_NULL (&_xpc_type_null)
#define XPC_TYPE_BOOL (&_xpc_type_bool)
#define XPC_TYPE_INT64 (&_xpc_type_int64)
#define XPC_TYPE_DOUBLE (&_xpc_type_double)
#define XPC_TYPE_STRING (&_xpc_type_string)
#define XPC_TYPE_DATA (&_xpc_type_data)
#define XPC_TYPE_DATE (&_xpc_type_date)
#define XPC_TYPE_UUID (&_xpc_type_uuid)
#define XPC_TYPE_ARRAY (&_xpc_type_array)
#define XPC_TYPE_DICTIONARY (&_xpc_type_dictionary)
#define XPC_ARRAY_APPEND ((size_t)-1)
extern xpc_type_t xpc_get_type(xpc_object_t);
extern void xpc_release(xpc_object_t);
extern _Bool xpc_bool_get_value(xpc_object_t);
extern int64_t xpc_int64_get_value(xpc_object_t), xpc_date_get_value(xpc_object_t);

extern double xpc_double_get_value(xpc_object_t);
extern const char *xpc_string_get_string_ptr(xpc_object_t);
extern const void *xpc_data_get_bytes_ptr(xpc_object_t);
extern size_t xpc_data_get_length(xpc_object_t), xpc_array_get_count(xpc_object_t);
extern const uint8_t *xpc_uuid_get_bytes(xpc_object_t);
extern xpc_object_t xpc_array_get_value(xpc_object_t, size_t);
extern _Bool xpc_dictionary_apply(xpc_object_t, _Bool (^)(const char *, xpc_object_t));
extern xpc_object_t xpc_null_create(void), xpc_bool_create(_Bool), xpc_int64_create(int64_t), xpc_double_create(double), xpc_string_create(const char *);
extern xpc_object_t xpc_data_create(const void *, size_t), xpc_date_create(int64_t), xpc_uuid_create(const unsigned char *);
extern xpc_object_t xpc_array_create(const xpc_object_t *, size_t), xpc_dictionary_create(const char *const *, const xpc_object_t *, size_t);
extern void xpc_array_append_value(xpc_object_t, xpc_object_t), xpc_array_set_string(xpc_object_t, size_t, const char *);
extern void xpc_dictionary_set_value(xpc_object_t, const char *, xpc_object_t);

extern size_t malloc_good_size(size_t);
extern int32_t NSVersionOfLinkTimeLibrary(const char *);
extern uint32_t dyld_get_program_sdk_version(void);
extern void _objc_autoreleasePoolPrint(void);
extern Boolean __CFCharacterSetIsMutable(CFCharacterSetRef);
extern CFStringRef _NSLocaleMeasurementSystem_Metric __asm__("_NSLocaleMeasurementSystemMetric");
extern CFStringRef _NSLocaleMeasurementSystem_US __asm__("_NSLocaleMeasurementSystemUS");
extern CFStringRef _NSLocaleMeasurementSystem_UK __asm__("_NSLocaleMeasurementSystemUK");
extern CFStringRef _NSLocaleTemperature_C __asm__("_NSLocaleTemperatureUnitCelsius");
extern CFStringRef _NSLocaleTemperature_F __asm__("_NSLocaleTemperatureUnitFahrenheit");

// ---------------------------------------------------------------- small ones

EXPORT Boolean _CFBytesInASCII(const uint8_t *bytes, CFIndex n) {
    for (CFIndex i = 0; i < n; i++) if (bytes[i] & 0x80) return false;
    return true;
}
EXPORT Boolean _CFRunLoopCurrentIsMain(void) { return pthread_main_np() != 0; }
EXPORT void _CFAutoreleasePoolPrintPools(void) { _objc_autoreleasePoolPrint(); }
EXPORT Boolean _CFMZEnabled(void) { return false; }	// Mac Catalyst and iOS only
EXPORT Boolean _CFCharacterSetIsMutable(CFCharacterSetRef set) { return __CFCharacterSetIsMutable(set); }
EXPORT Boolean _CFPreferencesIsManaged(void) { return false; }	// no configuration profiles on pearOS
static pthread_t warningThread;
EXPORT void _CFUserNotificationSetWarningThread(pthread_t t) { warningThread = t; }

EXPORT void *_CFCreateArrayStorage(size_t count, Boolean zeroed, size_t *actual) {
    if (count >> 61) return NULL;
    size_t size = malloc_good_size(count * sizeof(void *));
    void *p = zeroed ? calloc(1, size) : malloc(size);
    if (p && actual) *actual = size / sizeof(void *);
    return p;
}

// a format string of another class may carry how its specifiers are to be shown
EXPORT CFDictionaryRef _CFStringGetFormatSpecifierConfiguration(CFStringRef format) {
    SEL s = sel_registerName("formatConfiguration");
    if (!class_respondsToSelector(object_getClass((id)format), s)) return NULL;
    return ((CFDictionaryRef (*)(id, SEL))objc_msgSend)((id)format, s);
}

// ---------------------------------------------------------------- the version of the application and of libraries

static CFStringRef mainID, mainVersion;
static double mainVersionNumber;

static void loadMainInfo(void) {
    CFBundleRef b = CFBundleGetMainBundle();
    CFTypeRef i = b ? CFBundleGetIdentifier(b) : NULL;
    CFTypeRef v = b ? CFBundleGetValueForInfoDictionaryKey(b, CFSTR("CFBundleShortVersionString")) : NULL;
    mainID = i && CFGetTypeID(i) == CFStringGetTypeID() ? CFStringCreateCopy(NULL, i) : CFSTR("");
    mainVersion = v && CFGetTypeID(v) == CFStringGetTypeID() ? CFStringCreateCopy(NULL, v) : CFSTR("");
    mainVersionNumber = CFStringGetDoubleValue(mainVersion);
}
static void mainInfo(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, loadMainInfo);
}

// the running program is `identifier` (in version `version`, when given)
EXPORT Boolean _CFAppVersionCheck(CFStringRef identifier, CFStringRef version) {
    mainInfo();
    return CFEqual(mainID, identifier) && (!version || CFEqual(mainVersion, version));
}
EXPORT Boolean _CFAppVersionLessThan(double version, CFStringRef identifier) {
    mainInfo();
    return CFEqual(mainID, identifier) && (!(version <= mainVersionNumber) || version < 0);
}
// the same, but a program built with the SDK `linked` or a later one does not count
EXPORT Boolean _CFAppVersionCheckLessThan(double version, CFStringRef identifier, int linked) {
    if (linked != -1 && dyld_get_program_sdk_version() >= (uint32_t)linked) return false;
    return _CFAppVersionLessThan(version, identifier);
}

typedef struct { long major, minor, patch; } PearVersion;
EXPORT PearVersion _CFGetExecutableLinkedLibraryVersion(const char *library) {
    PearVersion v = { -1, 0, 0 };
    if (library) {
        uint32_t n = (uint32_t)NSVersionOfLinkTimeLibrary(library);
        if (n != 0xffffffff) v.major = n >> 16, v.minor = (n >> 8) & 0xff, v.patch = n & 0xff;
    }
    return v;
}

// ---------------------------------------------------------------- the user's units (NSLocale)

static CFTypeRef globalValue(CFStringRef key) {
    return CFPreferencesCopyValue(key, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
}
static void globalSet(CFStringRef key, CFTypeRef value) {
    CFPreferencesSetValue(key, value, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
}
static void globalSync(void) { CFPreferencesSynchronize(kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost); }

EXPORT CFStringRef _CFLocaleCopyPreferredMeasurementSystem(void) {
    CFTypeRef metric = globalValue(CFSTR("AppleMetricUnits")), units = globalValue(CFSTR("AppleMeasurementUnits"));
    CFStringRef r = NULL;
    if (units && metric == kCFBooleanTrue && CFEqual(units, CFSTR("Inches"))) r = _NSLocaleMeasurementSystem_UK;
    else if (metric == kCFBooleanFalse) r = _NSLocaleMeasurementSystem_US;
    else if (units && CFEqual(units, CFSTR("Centimeters"))) r = _NSLocaleMeasurementSystem_Metric;
    if (metric) CFRelease(metric);
    if (units) CFRelease(units);
    return r ? CFRetain(r) : NULL;
}

EXPORT void _CFLocaleSetPreferredMeasurementSystem(CFStringRef system) {
    CFTypeRef metric = NULL;
    CFStringRef units = NULL;
    if (system) {
        if (CFEqual(system, _NSLocaleMeasurementSystem_Metric)) metric = kCFBooleanTrue, units = CFSTR("Centimeters");
        else if (CFEqual(system, _NSLocaleMeasurementSystem_US)) metric = kCFBooleanFalse, units = CFSTR("Inches");
        else if (CFEqual(system, _NSLocaleMeasurementSystem_UK)) metric = kCFBooleanTrue, units = CFSTR("Inches");
        else return;
    }
    globalSet(CFSTR("AppleMetricUnits"), metric);
    globalSet(CFSTR("AppleMeasurementUnits"), units);
    globalSync();
}

EXPORT CFStringRef _CFLocaleCopyPreferredTemperatureUnit(void) {
    CFTypeRef v = globalValue(CFSTR("AppleTemperatureUnit"));
    CFStringRef r = NULL;
    if (v && CFGetTypeID(v) == CFStringGetTypeID())
        r = CFEqual(v, CFSTR("Celsius")) ? _NSLocaleTemperature_C : CFEqual(v, CFSTR("Fahrenheit")) ? _NSLocaleTemperature_F : NULL;
    if (v) CFRelease(v);
    return r ? CFRetain(r) : NULL;
}

EXPORT void _CFLocaleSetPreferredTemperatureUnit(CFStringRef unit) {
    if (unit && !CFEqual(unit, CFSTR("Celsius")) && !CFEqual(unit, CFSTR("Fahrenheit"))) return;
    globalSet(CFSTR("AppleTemperatureUnit"), unit);
    globalSync();
}

// ---------------------------------------------------------------- errors and exceptions

static const char callStacks;
EXPORT void _CFErrorSetCallStackReturnAddresses(CFErrorRef error, CFArrayRef addresses) {
    if (addresses) objc_setAssociatedObject((id)error, &callStacks, (id)addresses, OBJC_ASSOCIATION_RETAIN);
}
EXPORT CFArrayRef _CFErrorCopyCallStackReturnAddresses(CFErrorRef error) {
    CFTypeRef a = (CFTypeRef)objc_getAssociatedObject((id)error, &callStacks);
    return a ? CFRetain(a) : NULL;
}
// macOS answers the full debug description here (it redacts nothing on a normal system): "Error Domain=D Code=5 ..."
EXPORT CFStringRef _CFErrorCreateRedactedDescription(CFErrorRef error) {
    CFStringRef all = CFCopyDescription(error);
    CFRange start = CFStringFind(all, CFSTR("contents = \""), 0);
    if (start.location == kCFNotFound) return all;
    CFIndex from = start.location + start.length;
    CFStringRef r = CFStringCreateWithSubstring(NULL, all, CFRangeMake(from, CFStringGetLength(all) - from - 2));
    CFRelease(all);
    return r;
}

typedef void (*UncaughtHandler)(id);
extern void *objc_addExceptionHandler_(void *, void *) __asm__("_objc_addExceptionHandler");
extern void objc_removeExceptionHandler_(void *) __asm__("_objc_removeExceptionHandler");
extern void objc_exception_throw_(void *) __asm__("_objc_exception_throw");
extern void *objc_setExceptionPreprocessor_(void *) __asm__("_objc_setExceptionPreprocessor");
extern UncaughtHandler objc_setUncaughtExceptionHandler_(UncaughtHandler) __asm__("_objc_setUncaughtExceptionHandler");
static UncaughtHandler uncaught;

// the one door of Foundation's NSExceptionHandling calls (NSSetUncaughtExceptionHandler and friends)
EXPORT void *_CFDoExceptionOperation(long operation, void *function, void *context) {
    switch (operation) {
    case 100: return (void *)uncaught;
    case 101: uncaught = (UncaughtHandler)function; objc_setUncaughtExceptionHandler_(uncaught); return NULL;
    case 110: return objc_addExceptionHandler_(function, context);
    case 111: objc_removeExceptionHandler_(function); return NULL;
    case 140: objc_exception_throw_(function); return NULL;
    case 161: if (function) objc_setExceptionPreprocessor_(function); return NULL;
    }
    return NULL;
}

// ---------------------------------------------------------------- CFBundle

static CFArrayRef copyMatching(CFBundleRef bundle, CFArrayRef wanted) {	// the bundle's localizations named in `wanted`, in that order
    CFArrayRef have = CFBundleCopyBundleLocalizations(bundle);
    CFMutableArrayRef r = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (CFIndex i = 0; have && i < CFArrayGetCount(wanted); i++) {
        CFStringRef w = CFArrayGetValueAtIndex(wanted, i);
        if (CFArrayContainsValue(have, CFRangeMake(0, CFArrayGetCount(have)), w)) { CFArrayAppendValue(r, w); continue; }
        CFRange dash = CFStringFind(w, CFSTR("-"), 0);	// fr-CA: fr
        if (dash.location == kCFNotFound) dash = CFStringFind(w, CFSTR("_"), 0);
        if (dash.location != kCFNotFound) {
            CFStringRef l = CFStringCreateWithSubstring(NULL, w, CFRangeMake(0, dash.location));
            if (CFArrayContainsValue(have, CFRangeMake(0, CFArrayGetCount(have)), l)) CFArrayAppendValue(r, l);
            CFRelease(l);
        }
    }
    if (have) CFRelease(have);
    return r;
}

static CFDictionaryRef copyTable(CFBundleRef bundle, CFStringRef table, CFStringRef localization) {
    if (!table || !CFStringGetLength(table)) table = CFSTR("Localizable");
    CFURLRef url = CFBundleCopyResourceURLForLocalization(bundle, table, CFSTR("strings"), NULL, localization);
    if (!url) return NULL;
    CFDictionaryRef r = NULL;
    CFReadStreamRef s = CFReadStreamCreateWithFile(NULL, url);
    if (s && CFReadStreamOpen(s)) {
        CFTypeRef p = CFPropertyListCreateWithStream(NULL, s, 0, kCFPropertyListImmutable, NULL, NULL);
        if (p && CFGetTypeID(p) == CFDictionaryGetTypeID()) r = p;
        else if (p) CFRelease(p);
        CFReadStreamClose(s);
    }
    if (s) CFRelease(s);
    CFRelease(url);
    return r;
}

static CFDictionaryRef emptyDictionary(void) { return CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks); }

// only the localizations asked for: no fallback to the development region
EXPORT CFStringRef _CFBundleCopyLocalizedStringForLocalizations(CFBundleRef bundle, CFStringRef key, CFStringRef value, CFStringRef table, CFArrayRef localizations) {
    if (!localizations) return CFBundleCopyLocalizedString(bundle, key, value, table);
    CFStringRef r = NULL;
    CFArrayRef use = copyMatching(bundle, localizations);
    for (CFIndex i = 0; key && !r && i < CFArrayGetCount(use); i++) {
        CFDictionaryRef t = copyTable(bundle, table, CFArrayGetValueAtIndex(use, i));
        if (!t) continue;
        CFStringRef s = CFDictionaryGetValue(t, key);
        if (s) r = CFRetain(s);
        CFRelease(t);
    }
    CFRelease(use);
    if (r) return r;
    return CFRetain(value && CFStringGetLength(value) ? value : key ? key : CFSTR(""));
}

// the same for the user's preferences: the bundle's localizations that serve them
EXPORT CFStringRef CFBundleCopyLocalizedStringForLocalizations(CFBundleRef bundle, CFStringRef key, CFStringRef value, CFStringRef table, CFArrayRef preferences) {
    CFArrayRef have = CFBundleCopyBundleLocalizations(bundle);
    CFArrayRef use = have && preferences ? CFBundleCopyLocalizationsForPreferences(have, preferences) : NULL;
    CFStringRef r = _CFBundleCopyLocalizedStringForLocalizations(bundle, key, value, table, use);
    if (use) CFRelease(use);
    if (have) CFRelease(have);
    return r;
}

EXPORT CFDictionaryRef CFBundleCopyLocalizedStringTableForLocalization(CFBundleRef bundle, CFStringRef table, CFStringRef localization) {
    CFDictionaryRef r = NULL;
    if (localization) {
        CFArrayRef have = CFBundleCopyBundleLocalizations(bundle);
        if (have && CFArrayContainsValue(have, CFRangeMake(0, CFArrayGetCount(have)), localization)) r = copyTable(bundle, table, localization);
        if (have) CFRelease(have);
    } else
        r = copyTable(bundle, table, NULL);
    return r ? r : emptyDictionary();
}

// { localization: { key: string } } of the keys asked for
EXPORT CFDictionaryRef _CFBundleCopyFilteredLocalizedStringsForAllLocalizations(CFBundleRef bundle, CFStringRef table, CFSetRef keys) {
    CFArrayRef have = CFBundleCopyBundleLocalizations(bundle);
    CFMutableDictionaryRef all = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFIndex n = keys ? CFSetGetCount(keys) : 0;
    const void **k = malloc((n ? n : 1) * sizeof *k);
    if (n) CFSetGetValues(keys, k);
    for (CFIndex i = 0; have && i < CFArrayGetCount(have); i++) {
        CFStringRef l = CFArrayGetValueAtIndex(have, i);
        CFDictionaryRef t = copyTable(bundle, table, l);
        if (!t) continue;
        CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        for (CFIndex j = 0; j < n; j++) {
            const void *v = CFDictionaryGetValue(t, k[j]);
            if (v) CFDictionarySetValue(d, k[j], v);
        }
        if (CFDictionaryGetCount(d)) CFDictionarySetValue(all, l, d);
        CFRelease(d);
        CFRelease(t);
    }
    free(k);
    if (have) CFRelease(have);
    return all;
}

EXPORT CFDictionaryRef _CFBundleCopyFilteredLocalizedStringsForAllLocalizationsForURL(CFURLRef url, CFStringRef table, CFSetRef keys, int options) {
    CFBundleRef b = url ? CFBundleCreate(NULL, url) : NULL;
    if (!b) return emptyDictionary();
    CFDictionaryRef r = _CFBundleCopyFilteredLocalizedStringsForAllLocalizations(b, table, keys);
    CFRelease(b);
    return r;
}

// 0 without an executable; of a fat one, the slice that runs here
EXPORT int _CFBundleGetPreferredExecutableArchitecture(CFBundleRef bundle) {
    CFArrayRef a = CFBundleCopyExecutableArchitectures(bundle);
    int r = 0;
    for (CFIndex i = 0; a && i < CFArrayGetCount(a); i++) {
        int x = 0;
        CFNumberGetValue(CFArrayGetValueAtIndex(a, i), kCFNumberIntType, &x);
        if (!r || x == 0x01000007) r = x;
    }
    if (a) CFRelease(a);
    return r;
}

static Boolean matches(CFStringRef mine, const char *given, Boolean prefix) {
    char m[0x402];
    if (!CFStringGetLength(mine) || !CFStringGetCString(mine, m, sizeof m, kCFStringEncodingUTF8)) return false;
    return !strncmp(given, m, prefix ? strnlen(given, sizeof m) : sizeof m);
}
EXPORT Boolean _CFBundleMainBundleHasCompatibilityIdentifier(const char *identifier) { mainInfo(); return matches(mainID, identifier, false); }
EXPORT Boolean _CFBundleMainBundleHasCompatibilityShortVersion(const char *prefix) { mainInfo(); return matches(mainVersion, prefix, true); }

// the main bundle's languages go to an XPC service with its bootstrap message
EXPORT void _CFBundleSetupXPCBootstrapWithLanguages(xpc_object_t message, CFArrayRef languages) {
    xpc_object_t a = xpc_array_create(NULL, 0);
    for (CFIndex i = 0; i < CFArrayGetCount(languages); i++) {
        char s[0x80];
        if (CFStringGetCString(CFArrayGetValueAtIndex(languages, i), s, sizeof s, kCFStringEncodingUTF8)) xpc_array_set_string(a, XPC_ARRAY_APPEND, s);
    }
    if (xpc_array_get_count(a)) {
        xpc_object_t d = xpc_dictionary_create(NULL, NULL, 0);
        xpc_dictionary_set_value(d, "MainBundleLanguages", a);
        xpc_dictionary_set_value(message, "_NSBundleEntry", d);
        xpc_release(d);
    }
    xpc_release(a);
}
EXPORT void _CFBundleSetupXPCBootstrap(xpc_object_t message) {
    CFBundleRef b = CFBundleGetMainBundle();
    if (!b) return;
    CFArrayRef have = CFBundleCopyBundleLocalizations(b);
    if (!have) return;
    CFArrayRef use = CFBundleCopyPreferredLocalizationsFromArray(have);
    if (use) _CFBundleSetupXPCBootstrapWithLanguages(message, use), CFRelease(use);
    CFRelease(have);
}

// ---------------------------------------------------------------- CFURL

static CFErrorRef cocoaError(CFIndex code) { return CFErrorCreate(NULL, CFSTR("NSCocoaErrorDomain"), code, NULL); }

// the URL and its parents, the root last
EXPORT CFArrayRef _CFURLCreateDisplayPathComponentsArray(CFURLRef url, CFErrorRef *error) {
    CFStringRef scheme = CFURLCopyScheme(url);
    Boolean file = scheme && CFStringCompare(scheme, CFSTR("file"), kCFCompareCaseInsensitive) == 0;
    if (scheme) CFRelease(scheme);
    uint8_t path[1024];
    struct stat st;
    if (!file || !CFURLGetFileSystemRepresentation(url, true, path, sizeof path) || stat((char *)path, &st)) {
        if (error) *error = cocoaError(file ? 260 : 262);
        return NULL;
    }
    CFMutableArrayRef r = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (;;) {
        size_t n = strlen((char *)path);
        while (n > 1 && path[n - 1] == '/') path[--n] = 0;
        CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, path, n, true);
        CFArrayAppendValue(r, u);
        CFRelease(u);
        if (n <= 1) return r;
        char *slash = strrchr((char *)path, '/');
        slash[slash == (char *)path ? 1 : 0] = 0;
    }
}

EXPORT CFDictionaryRef _CFURLCopyResourcePropertiesForKeysFromCache(CFURLRef url, CFArrayRef keys) {
    return CFURLCopyResourcePropertiesForKeys(url, keys, NULL);
}
EXPORT void _CFURLSetPermanentResourcePropertyForKey(CFURLRef url, CFStringRef key, CFTypeRef value) {
    CFURLSetTemporaryResourcePropertyForKey(url, key, value);
}
// a promised item is one whose name is a placeholder's
EXPORT Boolean _CFURLIsItemPromiseAtURL(CFURLRef url) {
    CFStringRef scheme = url ? CFURLCopyScheme(url) : NULL;
    Boolean file = scheme && CFEqual(scheme, CFSTR("file")), promise = false;
    if (scheme) CFRelease(scheme);
    CFStringRef name = NULL;
    if (file && CFURLIsFileReferenceURL(url)) CFURLCopyResourcePropertyForKey(url, CFSTR("NSURLNameKey"), &name, NULL);
    else if (file) name = CFURLCopyLastPathComponent(url);
    if (name) {
        extern Boolean _CFURLIsPromiseName(CFStringRef);
        promise = _CFURLIsPromiseName(name);
        CFRelease(name);
    }
    return promise;
}

// ---------------------------------------------------------------- CF objects in XPC messages

EXPORT CFTypeRef _CFXPCCreateCFObjectFromXPCObject(xpc_object_t o) {
    xpc_type_t t = o ? xpc_get_type(o) : NULL;
    if (t == XPC_TYPE_NULL) return CFRetain(kCFNull);
    if (t == XPC_TYPE_BOOL) return CFRetain(xpc_bool_get_value(o) ? kCFBooleanTrue : kCFBooleanFalse);
    if (t == XPC_TYPE_INT64) { long long v = xpc_int64_get_value(o); return CFNumberCreate(NULL, kCFNumberSInt64Type, &v); }
    if (t == XPC_TYPE_DOUBLE) { double v = xpc_double_get_value(o); return CFNumberCreate(NULL, kCFNumberDoubleType, &v); }
    if (t == XPC_TYPE_STRING) return CFStringCreateWithCString(NULL, xpc_string_get_string_ptr(o), kCFStringEncodingUTF8);
    if (t == XPC_TYPE_DATA) return CFDataCreate(NULL, xpc_data_get_bytes_ptr(o), xpc_data_get_length(o));
    if (t == XPC_TYPE_DATE) return CFDateCreate(NULL, xpc_date_get_value(o) / 1e9 - kCFAbsoluteTimeIntervalSince1970);
    if (t == XPC_TYPE_UUID) {
        CFUUIDBytes b;
        memcpy(&b, xpc_uuid_get_bytes(o), sizeof b);
        return CFUUIDCreateFromUUIDBytes(NULL, b);
    }
    if (t == XPC_TYPE_ARRAY) {
        CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
        for (size_t i = 0; i < xpc_array_get_count(o); i++) {
            CFTypeRef v = _CFXPCCreateCFObjectFromXPCObject(xpc_array_get_value(o, i));
            if (v) CFArrayAppendValue(a, v), CFRelease(v);
        }
        return a;
    }
    if (t == XPC_TYPE_DICTIONARY) {
        CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        xpc_dictionary_apply(o, ^bool(const char *key, xpc_object_t value) {
            CFStringRef k = CFStringCreateWithCString(NULL, key, kCFStringEncodingUTF8);
            CFTypeRef v = _CFXPCCreateCFObjectFromXPCObject(value);
            if (k && v) CFDictionarySetValue(d, k, v);
            if (k) CFRelease(k);
            if (v) CFRelease(v);
            return true;
        });
        return d;
    }
    return NULL;
}

static char *copyUTF8(CFStringRef s) {
    CFIndex max = CFStringGetMaximumSizeForEncoding(CFStringGetLength(s), kCFStringEncodingUTF8) + 1;
    char *c = malloc(max);
    if (!CFStringGetCString(s, c, max, kCFStringEncodingUTF8)) c[0] = 0;
    return c;
}

EXPORT xpc_object_t _CFXPCCreateXPCObjectFromCFObject(CFTypeRef o) {
    if (!o) return NULL;
    CFTypeID t = CFGetTypeID(o);
    if (t == CFNullGetTypeID()) return xpc_null_create();
    if (t == CFBooleanGetTypeID()) return xpc_bool_create(CFBooleanGetValue(o));
    if (t == CFNumberGetTypeID()) {
        if (CFNumberIsFloatType(o)) { double v = 0; CFNumberGetValue(o, kCFNumberDoubleType, &v); return xpc_double_create(v); }
        long long v = 0;
        CFNumberGetValue(o, kCFNumberSInt64Type, &v);
        return xpc_int64_create(v);
    }
    if (t == CFStringGetTypeID()) {
        char *c = copyUTF8(o);
        xpc_object_t x = xpc_string_create(c);
        free(c);
        return x;
    }
    if (t == CFDataGetTypeID()) return xpc_data_create(CFDataGetBytePtr(o), CFDataGetLength(o));
    if (t == CFDateGetTypeID()) return xpc_date_create((int64_t)((CFDateGetAbsoluteTime(o) + kCFAbsoluteTimeIntervalSince1970) * 1e9));
    if (t == CFUUIDGetTypeID()) {
        CFUUIDBytes b = CFUUIDGetUUIDBytes(o);
        return xpc_uuid_create((const unsigned char *)&b);
    }
    if (t == CFArrayGetTypeID()) {
        xpc_object_t a = xpc_array_create(NULL, 0);
        for (CFIndex i = 0; i < CFArrayGetCount(o); i++) {
            xpc_object_t v = _CFXPCCreateXPCObjectFromCFObject(CFArrayGetValueAtIndex(o, i));
            if (v) xpc_array_append_value(a, v), xpc_release(v);
        }
        return a;
    }
    if (t == CFDictionaryGetTypeID()) {
        CFIndex n = CFDictionaryGetCount(o);
        const void **k = malloc((2 * n + 1) * sizeof *k), **v = k + n;
        CFDictionaryGetKeysAndValues(o, k, v);
        xpc_object_t d = xpc_dictionary_create(NULL, NULL, 0);
        for (CFIndex i = 0; i < n; i++) {
            if (CFGetTypeID(k[i]) != CFStringGetTypeID()) continue;
            xpc_object_t x = _CFXPCCreateXPCObjectFromCFObject(v[i]);
            if (!x) continue;
            char *c = copyUTF8(k[i]);
            xpc_dictionary_set_value(d, c, x);
            free(c);
            xpc_release(x);
        }
        free(k);
        return d;
    }
    return NULL;
}

// ---------------------------------------------------------------- _CFStringValidateFormat
// May `format` be used with the arguments `expected` describes?  Every argument it uses must be one of `expected`, of a compatible kind.
// Which kinds are compatible was measured on macOS 26.7.2 (every pair of conversions): integers of any size are one kind; %f %g %a are one;
// a pointer is taken where an integer, a C string or an object is expected.

enum { fmtNone, fmtInt, fmtUniChar, fmtDouble, fmtLongDouble, fmtCString, fmtUniString, fmtObject, fmtPointer, fmtWritten, fmtPlural, fmtOther };
enum { fmtMaxArgs = 128 };

// fills kinds[argument] (and, for the untrusted string, checks each against them); false: more arguments than fit, or a use that does not fit
static Boolean scanFormat(CFStringRef string, uint8_t *kinds, const uint8_t *expected) {
    CFIndex length = CFStringGetLength(string), next = 0;
    CFStringInlineBuffer in;
    CFStringInitInlineBuffer(string, &in, CFRangeMake(0, length));
    #define AT(i) ((i) < length ? CFStringGetCharacterFromInlineBuffer(&in, i) : 0)
    for (CFIndex i = 0; i < length; i++) {
        if (AT(i) != '%') continue;
        ++i;
        if (AT(i) == '%') continue;
        CFIndex position = -1, stars[2], nstars = 0;
        int longDouble = 0;
        uint8_t kind = fmtNone;
        CFIndex number = 0, j = i;
        for (; AT(j) >= '0' && AT(j) <= '9'; j++) number = number * 10 + (AT(j) - '0');
        if (AT(j) == '$' && j > i) position = number - 1, i = j + 1;
        for (; i < length && kind == fmtNone; i++) {
            UniChar c = AT(i);
            if (c == '*') {
                CFIndex k = i + 1, n = 0;
                for (; AT(k) >= '0' && AT(k) <= '9'; k++) n = n * 10 + (AT(k) - '0');
                if (nstars == 2) return false;
                if (AT(k) == '$' && k > i + 1) stars[nstars++] = n - 1, i = k;
                else stars[nstars++] = next++;
            } else if (c == '#' && AT(i + 1) == '@') {	// %#@name@: a plural variable
                for (i += 2; i < length && AT(i) != '@'; i++) {}
                kind = fmtPlural;
                break;
            } else if (c == 'L') longDouble = 1;
            else if (strchr("diouxXcDOU", c) && c) { kind = fmtInt; break; }
            else if (c == 'C') { kind = fmtUniChar; break; }
            else if (strchr("aAeEfFgG", c) && c) { kind = longDouble ? fmtLongDouble : fmtDouble; break; }
            else if (c == 's') { kind = fmtCString; break; }
            else if (c == 'S') { kind = fmtUniString; break; }
            else if (c == '@') { kind = fmtObject; break; }
            else if (c == 'p') { kind = fmtPointer; break; }
            else if (c == 'n') { kind = fmtWritten; break; }
            else if (!(c < 128 && c && strchr("-+ #0123456789.'hlqjzt", c))) { kind = fmtOther; break; }
        }
        if (kind == fmtNone || kind == fmtOther) continue;
        for (int s = 0; s <= nstars; s++) {
            CFIndex arg = s < nstars ? stars[s] : position >= 0 ? position : next++;
            uint8_t k = s < nstars ? fmtInt : kind;
            if (arg < 0 || arg >= fmtMaxArgs) return false;
            if (!expected) { kinds[arg] = k; continue; }
            uint8_t e = expected[arg];
            Boolean fits = e == k
                || (e == fmtInt && (k == fmtUniChar || k == fmtPointer))
                || ((e == fmtCString || e == fmtUniString || e == fmtObject) && k == fmtPointer)
                || (e == fmtPointer && (k == fmtCString || k == fmtUniString));
            if (!fits) return false;
        }
    }
    #undef AT
    return true;
}

extern const CFStringRef kCFErrorDebugDescriptionKey;
Boolean __CFPearValidateFormat(CFStringRef format, CFStringRef expected, CFErrorRef *error) {
    uint8_t kinds[fmtMaxArgs] = {0};
    if (scanFormat(expected, kinds, NULL) && scanFormat(format, NULL, kinds)) return true;
    if (error) {
        CFStringRef text = CFStringCreateWithFormat(NULL, NULL, CFSTR("Format '%@' does not match expected '%@'"), format, expected);
        const void *key = kCFErrorDebugDescriptionKey, *value = text;
        CFDictionaryRef info = CFDictionaryCreate(NULL, &key, &value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        *error = CFErrorCreate(NULL, kCFErrorDomainCocoa, 2048, info);
        CFRelease(info);
        CFRelease(text);
    }
    return false;
}
