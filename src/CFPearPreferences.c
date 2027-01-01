// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// CFPreferences as Apple's CoreFoundation does it: a client of cfprefsd (ours is d/darwin/cfprefsd, wire compatible with Apple's;
// the protocol and the decompiled evidence: research/docs/CFPREFSD-WIRE.md).
//  - a source is one plist (domain, user, host, container); it is read with operation 1 and cached until its counter in the shared
//    memory of cfprefsd changes; a write is operation 1 with Key and Value; observed sources (operation 7) are pushed to us
//  - an application's value is searched in: NSArgumentDomain, its domain (this host, any host), the suites, the global domain, the
//    any-user domains, NSRegistrationDomain
//  - NSUserDefaults instances that are key-value observed get willChange/didChange for every key whose value changes, in this process
//    or in another one
// Not done: managed (MDM) sources, cloud sources, sandbox containers looked up by identifier, direct mode, the batched multi-message.
#include <CoreFoundation/CoreFoundation.h>
#include "CFInternal.h"
#include "CFRuntime_Internal.h"
#include <dispatch/dispatch.h>
#include <pthread.h>
#include <pwd.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <dirent.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <mach/message.h>
extern CFStringRef _CFPreferencesGetByHostIdentifierString(void);

typedef void *xpc_t;
extern xpc_t xpc_dictionary_create(const char *const *, const xpc_t *, size_t);
extern xpc_t xpc_dictionary_create_reply(xpc_t);
extern void xpc_dictionary_set_string(xpc_t, const char *, const char *);
extern void xpc_dictionary_set_int64(xpc_t, const char *, int64_t);
extern void xpc_dictionary_set_bool(xpc_t, const char *, _Bool);
extern void xpc_dictionary_set_value(xpc_t, const char *, xpc_t);
extern const char *xpc_dictionary_get_string(xpc_t, const char *);
extern int64_t xpc_dictionary_get_int64(xpc_t, const char *);
extern uint64_t xpc_dictionary_get_uint64(xpc_t, const char *);
extern xpc_t xpc_dictionary_get_value(xpc_t, const char *);
extern int xpc_dictionary_dup_fd(xpc_t, const char *);
extern xpc_t xpc_string_create(const char *);
extern xpc_t xpc_bool_create(_Bool);
extern xpc_t xpc_null_create(void);
extern xpc_t xpc_data_create(const void *, size_t);
extern const void *xpc_data_get_bytes_ptr(xpc_t);
extern size_t xpc_data_get_length(xpc_t);
extern const char *xpc_string_get_string_ptr(xpc_t);
extern _Bool xpc_bool_get_value(xpc_t);
extern int64_t xpc_int64_get_value(xpc_t);
extern double xpc_double_get_value(xpc_t);
extern size_t xpc_array_get_count(xpc_t);
extern xpc_t xpc_array_get_value(xpc_t, size_t);
extern const char *xpc_array_get_string(xpc_t, size_t);
extern void *xpc_get_type(xpc_t);
extern const struct _xpc_type_s _xpc_type_dictionary, _xpc_type_array, _xpc_type_string, _xpc_type_bool, _xpc_type_data, _xpc_type_null, _xpc_type_int64, _xpc_type_double;
extern void xpc_release(xpc_t);
extern xpc_t xpc_connection_create_mach_service(const char *, dispatch_queue_t, uint64_t);
extern void xpc_connection_set_event_handler(xpc_t, void (^)(xpc_t));
extern void xpc_connection_activate(xpc_t);
extern void xpc_connection_send_message(xpc_t, xpc_t);
extern xpc_t xpc_connection_send_message_with_reply_sync(xpc_t, xpc_t);
extern int shm_open(const char *, int, ...);

extern id objc_msgSend(id self, SEL op, ...);
extern SEL sel_registerName(const char *);
extern id objc_storeWeak(id *location, id obj);
extern id objc_loadWeakRetained(id *location);
extern void objc_release(id);
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *);

#define EXPORT __attribute__((visibility("default")))

EXPORT const CFStringRef kCFPreferencesAnyApplication = CFSTR("kCFPreferencesAnyApplication");
EXPORT const CFStringRef kCFPreferencesCurrentApplication = CFSTR("kCFPreferencesCurrentApplication");
EXPORT const CFStringRef kCFPreferencesAnyHost = CFSTR("kCFPreferencesAnyHost");
EXPORT const CFStringRef kCFPreferencesCurrentHost = CFSTR("kCFPreferencesCurrentHost");
EXPORT const CFStringRef kCFPreferencesAnyUser = CFSTR("kCFPreferencesAnyUser");
EXPORT const CFStringRef kCFPreferencesCurrentUser = CFSTR("kCFPreferencesCurrentUser");

enum { kRoleAgent = 0, kRoleDaemon = 1 };

struct source {
    struct source *next;
    CFStringRef domain, user, container;	// container may be NULL
    Boolean byHost, anyUser;
    int role;
    CFMutableDictionaryRef dict;	// NULL: not read
    int64_t index;	// of the shared memory counter, -1 unknown
    uint32_t state;
    uint32_t *slot;
    Boolean observed;
    int protectionClass;	// data protection class of the file; 0: none asked for
    Boolean noDaemonCache, restricted;	// asked for by _CFPreferencesSetDaemonCacheEnabled / _CFPreferencesSetAccessRestricted
};

static pthread_mutex_t lock;
static struct source *sources;
static xpc_t connections[2];
static uint32_t *shmems[2];
static dispatch_queue_t eventQueue;
static Boolean forceReadOnly, forceDirect;	// _CFPrefsSetReadOnly, _CFPrefsSetDirectModeEnabled
static CFStringRef impersonated;
static CFMutableDictionaryRef volatiles;	// name -> dictionary
static CFMutableDictionaryRef suites;	// application identifier -> array of suite names

extern int *_NSGetArgc(void);
extern char ***_NSGetArgv(void);

// NSArgumentDomain, as macOS reads the command line: "-key value" pairs; a value that starts with - is the next key, one that starts
// like a property list is parsed (and dropped when it does not parse), the rest are strings; the last of a key wins
static CFDictionaryRef argumentDomain(void) {
    CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    int argc = *_NSGetArgc();
    char **argv = *_NSGetArgv();
    for (int i = 1; i + 1 < argc; i++) {
        const char *k = argv[i], *v = argv[i + 1];
        if (k[0] != '-' || v[0] == '-') continue;
        i++;
        CFStringRef key = CFStringCreateWithCString(NULL, k + 1, kCFStringEncodingUTF8);
        CFPropertyListRef value = NULL;
        if (v[0] && strchr("<({\"", v[0])) {
            CFDataRef bytes = CFDataCreate(NULL, (const UInt8 *)v, (CFIndex)strlen(v));
            value = CFPropertyListCreateWithData(NULL, bytes, kCFPropertyListImmutable, NULL, NULL);
            CFRelease(bytes);
        } else value = CFStringCreateWithCString(NULL, v, kCFStringEncodingUTF8);
        if (key && value) CFDictionarySetValue(d, key, value);
        if (key) CFRelease(key);
        if (value) CFRelease(value);
    }
    return d;
}

// What macOS 26.7.2 keeps in NSRegistrationDomain from the start, with no Foundation loaded and whatever the user's settings are (observed with
// _CFXPreferencesCopyDictionaryForNamedVolatileSource, tests/parity/spi11.c): the language and locale of a user who has set none.
static void registerBuiltins(void) {
    const void *languages[1] = { CFSTR("en-001") };
    CFArrayRef list = CFArrayCreate(NULL, languages, 1, &kCFTypeArrayCallBacks);
    const void *keys[4] = { CFSTR("AppleLanguages"), CFSTR("AppleLocale"), CFSTR("NSInterfaceStyle"), CFSTR("NSLanguages") };
    const void *values[4] = { list, CFSTR("en_001"), CFSTR("macintosh"), list };
    CFDictionaryRef d = CFDictionaryCreate(NULL, keys, values, 4, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(volatiles, CFSTR("NSRegistrationDomain"), d);
    CFRelease(d);
    CFRelease(list);
}

static void initialise(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        pthread_mutexattr_t a;
        pthread_mutexattr_init(&a);
        pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&lock, &a);
        eventQueue = dispatch_queue_create("com.apple.CFPreferences.events", NULL);
        volatiles = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        suites = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CFDictionaryRef arguments = argumentDomain();
        if (CFDictionaryGetCount(arguments)) CFDictionarySetValue(volatiles, CFSTR("NSArgumentDomain"), arguments);
        CFRelease(arguments);
        registerBuiltins();
    });
}
#define LOCK() do { initialise(); pthread_mutex_lock(&lock); } while (0)
#define UNLOCK() pthread_mutex_unlock(&lock)

static char *cString(CFStringRef s) {
    CFIndex size = CFStringGetMaximumSizeForEncoding(CFStringGetLength(s), kCFStringEncodingUTF8) + 1;
    char *c = (char *)malloc(size);
    if (!CFStringGetCString(s, c, size, kCFStringEncodingUTF8)) c[0] = 0;
    return c;
}
static void setString(xpc_t m, const char *key, CFStringRef value) {
    char *c = cString(value);
    xpc_dictionary_set_string(m, key, c);
    free(c);
}
static CFStringRef string(const char *c) { return c ? CFStringCreateWithCString(NULL, c, kCFStringEncodingUTF8) : NULL; }

// the application's own domain: the bundle identifier of the main bundle, else the name of the program
static CFStringRef ownIdentifier(void) {
    if (impersonated) return impersonated;
    static CFStringRef identifier;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        CFBundleRef main = CFBundleGetMainBundle();
        CFStringRef bundle = main ? CFBundleGetIdentifier(main) : NULL;
        identifier = bundle ? CFStringCreateCopy(NULL, bundle) : string(*_CFGetProgname());
    });
    return identifier;
}

static CFStringRef fixedDomain(CFStringRef d) {
    if (!d || CFEqual(d, kCFPreferencesCurrentApplication)) return ownIdentifier();
    if (CFEqual(d, CFSTR("Apple Global Domain")) || CFEqual(d, CFSTR(".GlobalPreferences")) || CFEqual(d, CFSTR("NSGlobalDomain"))) return kCFPreferencesAnyApplication;
    return d;
}

// ---- property lists and XPC ----

static CFDictionaryRef dictionaryFromBytes(const void *bytes, size_t length) {
    CFDataRef data = CFDataCreate(NULL, (const UInt8 *)bytes, (CFIndex)length);
    CFPropertyListRef p = CFPropertyListCreateWithData(NULL, data, kCFPropertyListMutableContainers, NULL, NULL);
    CFRelease(data);
    if (p && CFGetTypeID(p) != CFDictionaryGetTypeID()) { CFRelease(p); p = NULL; }
    return (CFDictionaryRef)p;
}

static CFPropertyListRef valueFromXPC(xpc_t v) {
    void *t = xpc_get_type(v);
    if (t == (void *)&_xpc_type_string) return string(xpc_string_get_string_ptr(v));
    if (t == (void *)&_xpc_type_bool) return CFRetain(xpc_bool_get_value(v) ? kCFBooleanTrue : kCFBooleanFalse);
    if (t == (void *)&_xpc_type_int64) { int64_t i = xpc_int64_get_value(v); return CFNumberCreate(NULL, kCFNumberSInt64Type, &i); }
    if (t == (void *)&_xpc_type_double) { double d = xpc_double_get_value(v); return CFNumberCreate(NULL, kCFNumberDoubleType, &d); }
    if (t == (void *)&_xpc_type_data) {
        CFDataRef data = CFDataCreate(NULL, (const UInt8 *)xpc_data_get_bytes_ptr(v), (CFIndex)xpc_data_get_length(v));
        CFPropertyListRef p = CFPropertyListCreateWithData(NULL, data, kCFPropertyListImmutable, NULL, NULL);
        CFRelease(data);
        return p;
    }
    return NULL;
}

// strings and booleans go as they are, everything else as a binary property list; NULL deletes
static xpc_t xpcFromValue(CFPropertyListRef v) {
    if (!v) return xpc_null_create();
    if (CFGetTypeID(v) == CFStringGetTypeID()) {
        char *c = cString((CFStringRef)v);
        xpc_t x = xpc_string_create(c);
        free(c);
        return x;
    }
    if (CFGetTypeID(v) == CFBooleanGetTypeID()) return xpc_bool_create(CFBooleanGetValue((CFBooleanRef)v));
    CFDataRef data = CFPropertyListCreateData(NULL, v, kCFPropertyListBinaryFormat_v1_0, 0, NULL);
    if (!data) return NULL;
    xpc_t x = xpc_data_create(CFDataGetBytePtr(data), (size_t)CFDataGetLength(data));
    CFRelease(data);
    return x;
}

// ---- the connections ----

static void preferencesChanged(CFStringRef domain);

// cfprefsd of this role went away: what came from it is read and observed again
static void forgetRole(int role) {
    LOCK();
    for (struct source *s = sources; s; s = s->next)
        if (s->role == role) {
            if (s->dict) CFRelease(s->dict);
            s->dict = NULL;
            s->observed = false;
            s->index = -1;
            s->slot = NULL;
        }
    UNLOCK();
}

static xpc_t connection(int role) {
    if (connections[role]) return connections[role];
    const char *name = role == kRoleDaemon ? (getenv("__CFPreferencesTestDaemon") ? "com.apple.cfprefsd.daemon.test" : "com.apple.cfprefsd.daemon")
                                           : (getenv("__CFPreferencesTestDaemon") ? "com.apple.cfprefsd.agent.test" : "com.apple.cfprefsd.agent");
    xpc_t c = xpc_connection_create_mach_service(name, NULL, role == kRoleDaemon && !getenv("__CFPreferencesTestDaemon") ? 2 /* privileged */ : 0);
    xpc_connection_set_event_handler(c, ^(xpc_t event) {
        if (xpc_get_type(event) != (void *)&_xpc_type_dictionary) {	// cfprefsd went away: read again, observe again
            // never block here: load() holds the lock over a synchronous send, and that send can only be answered
            // (or failed) after this handler has returned
            dispatch_async(dispatch_get_global_queue(0, 0), ^{ forgetRole(role); });
            return;
        }
        const char *domain = xpc_dictionary_get_string(event, "CFPreferencesDomain");
        xpc_t reply = xpc_dictionary_create_reply(event);	// cfprefsd sends the next one when this one is answered
        if (reply) {
            xpc_connection_send_message(c, reply);
            xpc_release(reply);
        }
        CFStringRef d = string(domain);
        if (d) {
            // on the main queue: Apple delivers a change of another process only to a process whose main run loop turns (seen on macOS)
            dispatch_async(dispatch_get_main_queue(), ^{ preferencesChanged(d); CFRelease(d); });
        }
    });
    xpc_connection_activate(c);
    return connections[role] = c;
}

static xpc_t message(struct source *s, int64_t operation) {
    xpc_t m = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_int64(m, "CFPreferencesOperation", operation);
    setString(m, "CFPreferencesDomain", s->domain);
    if (!s->anyUser) setString(m, "CFPreferencesUser", s->user);
    // for any user Apple sends true (captured: com.apple.loginwindow is "Domain not found" with false)
    xpc_dictionary_set_bool(m, "CFPreferencesIsByHost", s->byHost || s->anyUser);
    // as Apple's message (captured): the bundle of the program always, the flags only when they are true
    setString(m, "CFPreferencesHostBundleIdentifier", ownIdentifier());
    if (CFEqual(s->domain, ownIdentifier())) xpc_dictionary_set_bool(m, "CFPreferencesCurrentApplicationDomain", true);
    if (s->container) setString(m, "CFPreferencesContainer", s->container);
    if (s->noDaemonCache) xpc_dictionary_set_bool(m, "CFPreferencesAvoidCache", true);
    if (s->restricted) xpc_dictionary_set_bool(m, "CFPreferencesRestrictedReadability", true);
    return m;
}

static void rememberShmem(struct source *s, xpc_t reply) {
    const char *name = xpc_dictionary_get_string(reply, "CFPreferencesShmemName");
    int64_t index = xpc_dictionary_get_int64(reply, "CFPreferencesShmemIndex");
    if (!name || index <= 0 || index >= 4096) return;
    if (!shmems[s->role]) {
        int fd = shm_open(name, O_RDONLY, 0);
        if (fd >= 0) {
            void *p = mmap(NULL, 16384, PROT_READ, MAP_SHARED, fd, 0);
            if (p != MAP_FAILED) shmems[s->role] = (uint32_t *)p;
            close(fd);
        }
    }
    s->index = index;
    s->slot = shmems[s->role] ? shmems[s->role] + index : NULL;
}

// makes the directory of `path` (0700), as the client of cfprefsd does when it answers "Directory needed"
static void makeDirectory(const char *path) {
    char *p = strdup(path), *slash = strrchr(p, '/');
    if (slash) {
        *slash = 0;
        for (char *q = p + 1; *q; q++)
            if (*q == '/') {
                *q = 0;
                mkdir(p, 0700);
                *q = '/';
            }
        mkdir(p, 0700);
    }
    free(p);
}

// sends `m` (not released here) and answers the reply, NULL for an error
static xpc_t request(struct source *s, xpc_t m) {
    for (int attempt = 0; attempt < 3; attempt++) {
        xpc_t reply = xpc_connection_send_message_with_reply_sync(connection(s->role), m);
        if (!reply) return NULL;
        if (xpc_get_type(reply) != (void *)&_xpc_type_dictionary) { xpc_release(reply); return NULL; }
        const char *error = xpc_dictionary_get_string(reply, "CFPreferencesErrorDescription");
        if (!error) return reply;
        if (xpc_dictionary_get_int64(reply, "CFPreferencesErrorType") == 4 && xpc_dictionary_get_string(reply, "CFPreferencesUncanonicalizedPath")) {
            makeDirectory(xpc_dictionary_get_string(reply, "CFPreferencesUncanonicalizedPath"));
            xpc_release(reply);
            continue;
        }
        CFLog(kCFLogLevelError, CFSTR("Couldn't access preferences domain %@ of user %@: %s"), s->domain, s->user, error);
        xpc_release(reply);
        return NULL;
    }
    return NULL;
}

// the file of a source, as cfprefsd names it: what a process in direct mode reads and writes itself
static void addAll(const void *key, const void *value, void *into);
static Boolean filePath(struct source *s, char *path, size_t size) {
    char folder[1024] = "", domain[512] = "", host[64] = "";
    if (s->anyUser) folder[0] = 0;
    else {
        struct passwd *p = NULL;
        if (CFEqual(s->user, kCFPreferencesCurrentUser)) p = getpwuid(geteuid());
        else {
            char *u = cString(s->user);
            p = getpwnam(u);
            free(u);
        }
        if (!p) return false;
        if (s->container) {
            char *c = cString(s->container);
            snprintf(folder, sizeof folder, "%s", c);
            free(c);
        } else snprintf(folder, sizeof folder, "%s", p->pw_dir);
    }
    if (CFEqual(s->domain, kCFPreferencesAnyApplication)) strcpy(domain, ".GlobalPreferences");
    else if (!CFStringGetCString(s->domain, domain, sizeof domain, kCFStringEncodingUTF8)) return false;
    if (domain[0] == '/') return snprintf(path, size, "%s.plist", domain) < (int)size;
    if (s->byHost) {
        char *h = cString(_CFPreferencesGetByHostIdentifierString());
        snprintf(host, sizeof host, ".%s", h);
        free(h);
    }
    return snprintf(path, size, "%s/Library/Preferences%s/%s%s.plist", folder, s->byHost ? "/ByHost" : "", domain, host) < (int)size;
}

static void loadFile(struct source *s) {
    char path[1024];
    if (s->dict) CFRelease(s->dict);
    s->dict = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    s->slot = NULL;
    int fd = filePath(s, path, sizeof path) ? open(path, O_RDONLY) : -1;
    struct stat st;
    if (fd >= 0 && !fstat(fd, &st) && st.st_size > 0) {
        void *p = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
        if (p != MAP_FAILED) {
            CFDictionaryRef d = dictionaryFromBytes(p, (size_t)st.st_size);
            if (d) {
                CFRelease(s->dict);
                s->dict = CFDictionaryCreateMutableCopy(NULL, 0, d);
                CFRelease(d);
            }
            munmap(p, (size_t)st.st_size);
        }
    }
    if (fd >= 0) close(fd);
}

static void load(struct source *s, Boolean synchronize) {
    if (forceDirect) {
        loadFile(s);
        return;
    }
    xpc_t m = message(s, 1);
    if (synchronize) {
        xpc_dictionary_set_bool(m, "CFPreferencesShouldWriteSynchronously", true);
        xpc_dictionary_set_bool(m, "CFPreferencesAvoidCache", true);
    }
    xpc_t reply = request(s, m);
    xpc_release(m);
    if (s->dict) CFRelease(s->dict);
    s->dict = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!reply) {	// no cfprefsd (or refused): empty, asked again the next time
        s->slot = NULL;
        return;
    }
    rememberShmem(s, reply);
    s->state = (uint32_t)xpc_dictionary_get_uint64(reply, "CFPreferencesShmemState");
    CFDictionaryRef base = NULL;
    xpc_t data = xpc_dictionary_get_value(reply, "CFPreferencesPropertyList");
    if (data && xpc_get_type(data) == (void *)&_xpc_type_data) base = dictionaryFromBytes(xpc_data_get_bytes_ptr(data), xpc_data_get_length(data));
    else if (xpc_dictionary_get_value(reply, "PlistFD")) {
        int fd = xpc_dictionary_dup_fd(reply, "PlistFD");
        struct stat st;
        if (fd >= 0 && !fstat(fd, &st) && st.st_size > 0) {
            void *p = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
            if (p != MAP_FAILED) {
                base = dictionaryFromBytes(p, (size_t)st.st_size);
                munmap(p, (size_t)st.st_size);
            }
        }
        if (fd >= 0) close(fd);
    }
    if (base) {
        CFRelease(s->dict);
        s->dict = CFDictionaryCreateMutableCopy(NULL, 0, base);
        CFRelease(base);
    }
    xpc_t diff = xpc_dictionary_get_value(reply, "PlistDiff");	// [key, value, ...] not yet written; null removes
    if (diff && xpc_get_type(diff) == (void *)&_xpc_type_array)
        for (size_t i = 0; i + 1 < xpc_array_get_count(diff); i += 2) {
            CFStringRef k = string(xpc_array_get_string(diff, i));
            if (!k) continue;
            xpc_t v = xpc_array_get_value(diff, i + 1);
            CFPropertyListRef value = xpc_get_type(v) == (void *)&_xpc_type_null ? NULL : valueFromXPC(v);
            if (value) { CFDictionarySetValue(s->dict, k, value); CFRelease(value); }
            else CFDictionaryRemoveValue(s->dict, k);
            CFRelease(k);
        }
    xpc_release(reply);
}

// the current contents (not retained); the lock is held
static CFDictionaryRef contents(struct source *s) {
    if (!s->dict || !s->slot || (*s->slot != UINT32_MAX && *s->slot != s->state)) load(s, false);
    return s->dict;
}

static void observe(struct source *s) {
    if (s->observed) return;
    xpc_t m = message(s, 7);
    xpc_t reply = request(s, m);
    xpc_release(m);
    if (reply) {
        s->observed = true;
        xpc_release(reply);
    }
}

// ---- sources ----

// the lock is held
static struct source *source(CFStringRef domain, CFStringRef user, CFStringRef host, CFStringRef container) {
    domain = fixedDomain(domain);
    Boolean anyUser = user && CFEqual(user, kCFPreferencesAnyUser);
    Boolean byHost = host && !CFEqual(host, kCFPreferencesAnyHost) && !anyUser;
    if (!user) user = kCFPreferencesCurrentUser;
    for (struct source *s = sources; s; s = s->next)
        if (s->byHost == byHost && CFEqual(s->domain, domain) && CFEqual(s->user, user) &&
            (s->container == container || (s->container && container && CFEqual(s->container, container))))
            return s;
    struct source *s = (struct source *)calloc(1, sizeof(*s));
    s->domain = CFStringCreateCopy(NULL, domain);
    s->user = CFStringCreateCopy(NULL, user);
    s->container = container ? CFStringCreateCopy(NULL, container) : NULL;
    s->byHost = byHost;
    s->anyUser = anyUser;
    s->index = -1;
    s->role = anyUser ? kRoleDaemon : kRoleAgent;
    if (!anyUser && geteuid() == 0) {
        if (CFEqual(user, kCFPreferencesCurrentUser)) s->role = kRoleDaemon;
        else {
            char *c = cString(user);
            struct passwd *p = getpwnam(c);
            if (p && p->pw_uid < 501) s->role = kRoleDaemon;
            free(c);
        }
    }
    s->next = sources;
    sources = s;
    return s;
}

#define MAX_LIST 64
// the sources an application's value is looked for in, in order; the lock is held
static int searchList(CFStringRef application, CFStringRef container, struct source **list) {
    CFStringRef domain = fixedDomain(application);
    int n = 0;
    list[n++] = source(domain, kCFPreferencesCurrentUser, kCFPreferencesCurrentHost, container);
    list[n++] = source(domain, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, container);
    CFArrayRef extra = (CFArrayRef)CFDictionaryGetValue(suites, domain);
    for (CFIndex i = 0; extra && i < CFArrayGetCount(extra) && n < MAX_LIST - 8; i++) {
        CFStringRef suite = (CFStringRef)CFArrayGetValueAtIndex(extra, i);
        list[n++] = source(suite, kCFPreferencesCurrentUser, kCFPreferencesCurrentHost, NULL);
        list[n++] = source(suite, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, NULL);
    }
    if (!CFEqual(domain, kCFPreferencesAnyApplication)) {
        list[n++] = source(kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesCurrentHost, NULL);
        list[n++] = source(kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, NULL);
    }
    list[n++] = source(domain, kCFPreferencesAnyUser, kCFPreferencesAnyHost, NULL);
    if (!CFEqual(domain, kCFPreferencesAnyApplication)) list[n++] = source(kCFPreferencesAnyApplication, kCFPreferencesAnyUser, kCFPreferencesAnyHost, NULL);
    return n;
}

static void addAll(const void *key, const void *value, void *into) { CFDictionarySetValue((CFMutableDictionaryRef)into, key, value); }

// ---- the old values that a key-value observer sees between -willChange and -didChange ----
static __thread CFDictionaryRef oldValues;
static __thread CFStringRef oldDomain;

// every value the application sees (+1)
static CFMutableDictionaryRef merged(CFStringRef application, CFStringRef container) {
    CFMutableDictionaryRef all = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    LOCK();
    struct source *list[MAX_LIST];
    int n = searchList(application, container, list);
    CFDictionaryRef registered = (CFDictionaryRef)CFDictionaryGetValue(volatiles, CFSTR("NSRegistrationDomain"));
    if (registered) CFDictionaryApplyFunction(registered, addAll, all);
    while (n--) CFDictionaryApplyFunction(contents(list[n]), addAll, all);
    CFDictionaryRef arguments = (CFDictionaryRef)CFDictionaryGetValue(volatiles, CFSTR("NSArgumentDomain"));
    if (arguments) CFDictionaryApplyFunction(arguments, addAll, all);
    UNLOCK();
    return all;
}

static CFPropertyListRef copyApplicationValue(CFStringRef key, CFStringRef application, CFStringRef container) {
    if (!key) return NULL;
    LOCK();
    CFPropertyListRef v = NULL;
    if (oldValues && CFEqual(oldDomain, fixedDomain(application))) v = CFDictionaryGetValue(oldValues, key);
    else {
        CFDictionaryRef arguments = (CFDictionaryRef)CFDictionaryGetValue(volatiles, CFSTR("NSArgumentDomain"));
        if (arguments) v = CFDictionaryGetValue(arguments, key);
        if (!v) {
            struct source *list[MAX_LIST];
            int n = searchList(application, container, list);
            for (int i = 0; i < n && !v; i++) v = CFDictionaryGetValue(contents(list[i]), key);
        }
        if (!v) {
            CFDictionaryRef registered = (CFDictionaryRef)CFDictionaryGetValue(volatiles, CFSTR("NSRegistrationDomain"));
            if (registered) v = CFDictionaryGetValue(registered, key);
        }
    }
    if (v) CFRetain(v);
    UNLOCK();
    return v;
}

// ---- NSUserDefaults instances under key-value observation ----

struct observed {
    struct observed *next;
    id instance;	// weak
    void *pointer;	// to unregister
    CFStringRef domain, container;
    CFMutableDictionaryRef values;	// what it last saw
};
static struct observed *observedList;

static id msg0(id o, const char *s) { return ((id (*)(id, SEL))objc_msgSend)(o, sel_registerName(s)); }

// the keys that differ between two states
static CFArrayRef changedKeys(CFDictionaryRef before, CFDictionaryRef after) {
    CFMutableSetRef keys = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
    CFDictionaryRef both[2] = { before, after };
    for (int k = 0; k < 2; k++) {
        CFIndex n = CFDictionaryGetCount(both[k]);
        const void **names = (const void **)malloc((n ? n : 1) * sizeof(*names));
        CFDictionaryGetKeysAndValues(both[k], names, NULL);
        for (CFIndex i = 0; i < n; i++) {
            const void *x = CFDictionaryGetValue(before, names[i]), *y = CFDictionaryGetValue(after, names[i]);
            if (!x || !y || !CFEqual(x, y)) CFSetAddValue(keys, names[i]);
        }
        free(names);
    }
    CFIndex n = CFSetGetCount(keys);
    const void **list = (const void **)malloc((n ? n : 1) * sizeof(*list));
    CFSetGetValues(keys, list);
    CFArrayRef result = CFArrayCreate(NULL, list, n, &kCFTypeArrayCallBacks);
    free(list);
    CFRelease(keys);
    return result;
}

// something was written (here or elsewhere): tell the observed instances which keys changed
static void preferencesChanged(CFStringRef domain) {
    LOCK();
    for (struct source *s = sources; s; s = s->next)	// read again at the next use, whatever the counter says
        if (CFEqual(s->domain, domain)) s->slot = NULL;
    int count = 0;
    for (struct observed *o = observedList; o; o = o->next) count++;
    id *instances = (id *)calloc(count + 1, sizeof(id));
    struct observed **entries = (struct observed **)calloc(count + 1, sizeof(*entries));
    count = 0;
    for (struct observed *o = observedList; o; o = o->next) {
        if ((instances[count] = objc_loadWeakRetained(&o->instance))) entries[count++] = o;
    }
    UNLOCK();
    void *pool = objc_autoreleasePoolPush();
    for (int i = 0; i < count; i++) {
        struct observed *o = entries[i];
        CFMutableDictionaryRef now = merged(o->domain, o->container);
        LOCK();
        CFMutableDictionaryRef before = (CFMutableDictionaryRef)CFRetain(o->values);
        CFRelease(o->values);
        o->values = (CFMutableDictionaryRef)CFRetain(now);
        UNLOCK();
        CFArrayRef keys = changedKeys(before, now);
        for (CFIndex k = 0; k < CFArrayGetCount(keys); k++) {
            CFStringRef key = (CFStringRef)CFArrayGetValueAtIndex(keys, k);
            oldValues = before;
            oldDomain = fixedDomain(o->domain);
            ((void (*)(id, SEL, CFStringRef))objc_msgSend)(instances[i], sel_registerName("willChangeValueForKey:"), key);
            oldValues = NULL;
            oldDomain = NULL;
            ((void (*)(id, SEL, CFStringRef))objc_msgSend)(instances[i], sel_registerName("didChangeValueForKey:"), key);
        }
        CFRelease(keys);
        CFRelease(before);
        CFRelease(now);
        objc_release(instances[i]);
    }
    objc_autoreleasePoolPop(pool);
    free(instances);
    free(entries);
}

EXPORT void _CFPrefsRegisterUserDefaultsInstanceWithCloudConfigurationURL(id instance, CFURLRef cloud) {
    CFStringRef domain = (CFStringRef)msg0(instance, "_identifier"), container = (CFStringRef)msg0(instance, "_container");
    LOCK();
    struct observed *o = (struct observed *)calloc(1, sizeof(*o));
    objc_storeWeak(&o->instance, instance);
    o->pointer = instance;
    o->domain = CFStringCreateCopy(NULL, fixedDomain(domain));
    o->container = container ? CFStringCreateCopy(NULL, container) : NULL;
    o->values = merged(o->domain, o->container);
    struct source *list[MAX_LIST];
    int n = searchList(o->domain, o->container, list);
    for (int i = 0; i < n; i++) observe(list[i]);
    o->next = observedList;
    observedList = o;
    UNLOCK();
}
EXPORT void _CFPrefsRegisterUserDefaultsInstance(id instance) { _CFPrefsRegisterUserDefaultsInstanceWithCloudConfigurationURL(instance, NULL); }
EXPORT void _CFPrefsUnregisterUserDefaultsInstance(id instance) {
    LOCK();
    for (struct observed *o = observedList; o; o = o->next)
        if (o->pointer == instance) {	// the entry stays (a change may be on its way to it), without an instance
            objc_storeWeak(&o->instance, NULL);
            o->pointer = NULL;
        }
    UNLOCK();
}

// ---- reading and writing one source ----

static void writeFile(struct source *s, CFDictionaryRef set, CFArrayRef remove) {
    char path[1024];
    if (!filePath(s, path, sizeof path)) return;
    loadFile(s);
    if (set) CFDictionaryApplyFunction(set, addAll, s->dict);
    for (CFIndex i = 0; remove && i < CFArrayGetCount(remove); i++) CFDictionaryRemoveValue(s->dict, CFArrayGetValueAtIndex(remove, i));
    CFDataRef data = CFPropertyListCreateData(NULL, s->dict, kCFPropertyListBinaryFormat_v1_0, 0, NULL);
    if (!data) return;
    makeDirectory(path);
    char temporary[1100];
    snprintf(temporary, sizeof temporary, "%s.XXXXXX", path);
    int fd = mkstemp(temporary);
    if (fd >= 0) {
        Boolean whole = write(fd, CFDataGetBytePtr(data), (size_t)CFDataGetLength(data)) == CFDataGetLength(data);
        close(fd);
        if (!whole || rename(temporary, path)) unlink(temporary);
    }
    CFRelease(data);
}

static void writeKeys(struct source *s, CFDictionaryRef set, CFArrayRef remove) {	// the lock is held
    CFIndex n = set ? CFDictionaryGetCount(set) : 0, r = remove ? CFArrayGetCount(remove) : 0;
    if (forceReadOnly) return;
    if (forceDirect) {
        writeFile(s, set, remove);
        return;
    }
    const void **keys = (const void **)malloc((n + r + 1) * sizeof(*keys)), **values = (const void **)calloc(n + r + 1, sizeof(*values));
    if (set) CFDictionaryGetKeysAndValues(set, keys, values);
    for (CFIndex i = 0; i < r; i++) keys[n + i] = CFArrayGetValueAtIndex(remove, i);
    for (CFIndex i = 0; i < n + r; i++) {
        xpc_t value = xpcFromValue(values[i]);
        if (!value) {
            CFLog(kCFLogLevelError, CFSTR("Attempt to set a non-property-list object as a value for key %@ of %@"), keys[i], s->domain);
            continue;
        }
        xpc_t m = message(s, 1);
        setString(m, "Key", (CFStringRef)keys[i]);
        xpc_dictionary_set_value(m, "Value", value);
        if (s->protectionClass) xpc_dictionary_set_int64(m, "CFPreferencesFileProtectionClass", s->protectionClass);
        xpc_release(value);
        xpc_t reply = request(s, m);
        xpc_release(m);
        if (reply) {
            rememberShmem(s, reply);
            xpc_release(reply);
        }
    }
    free(keys);
    free(values);
    s->slot = NULL;	// read again at the next use
}

static void notifyLocalChange(CFStringRef domain) {
    LOCK();
    Boolean any = observedList != NULL;
    UNLOCK();
    if (any) preferencesChanged(domain);
}

static void setValue(CFStringRef key, CFPropertyListRef value, CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container) {
    if (!key) return;
    CFDictionaryRef set = value ? CFDictionaryCreate(NULL, (const void **)&key, (const void **)&value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks) : NULL;
    CFArrayRef remove = value ? NULL : CFArrayCreate(NULL, (const void **)&key, 1, &kCFTypeArrayCallBacks);
    LOCK();
    writeKeys(source(application, user, host, container), set, remove);
    CFStringRef domain = fixedDomain(application);
    UNLOCK();
    if (set) CFRelease(set);
    if (remove) CFRelease(remove);
    notifyLocalChange(domain);
}

// ---- the public interface ----

EXPORT CFPropertyListRef _CFPreferencesCopyValueWithContainer(CFStringRef key, CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container) {
    if (!key || !application || !user || !host) return NULL;
    LOCK();
    CFPropertyListRef v = CFDictionaryGetValue(contents(source(application, user, host, container)), key);
    if (v) CFRetain(v);
    UNLOCK();
    return v;
}
EXPORT CFPropertyListRef CFPreferencesCopyValue(CFStringRef key, CFStringRef application, CFStringRef user, CFStringRef host) {
    return _CFPreferencesCopyValueWithContainer(key, application, user, host, NULL);
}
EXPORT CFArrayRef _CFPreferencesCopyKeyListWithContainer(CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container) {
    LOCK();
    CFDictionaryRef d = contents(source(application, user, host, container));
    CFIndex n = CFDictionaryGetCount(d);
    CFArrayRef a = NULL;
    if (n) {
        const void **keys = (const void **)malloc(n * sizeof(*keys));
        CFDictionaryGetKeysAndValues(d, keys, NULL);
        a = CFArrayCreate(NULL, keys, n, &kCFTypeArrayCallBacks);
        free(keys);
    }
    UNLOCK();
    return a;
}
EXPORT CFArrayRef CFPreferencesCopyKeyList(CFStringRef application, CFStringRef user, CFStringRef host) {
    return _CFPreferencesCopyKeyListWithContainer(application, user, host, NULL);
}
EXPORT CFDictionaryRef CFPreferencesCopyMultiple(CFArrayRef keys, CFStringRef application, CFStringRef user, CFStringRef host) {
    CFMutableDictionaryRef result = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    LOCK();
    CFDictionaryRef d = contents(source(application, user, host, NULL));
    if (!keys) CFDictionaryApplyFunction(d, addAll, result);
    else for (CFIndex i = 0; i < CFArrayGetCount(keys); i++) {
        const void *k = CFArrayGetValueAtIndex(keys, i), *v = CFDictionaryGetValue(d, k);
        if (v) CFDictionarySetValue(result, k, v);
    }
    UNLOCK();
    return result;
}
EXPORT CFDictionaryRef _CFPreferencesCopyMultipleWithContainer(CFArrayRef keys, CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container) {
    return CFPreferencesCopyMultiple(keys, application, user, host);
}
EXPORT void _CFPreferencesSetValueWithContainer(CFStringRef key, CFPropertyListRef value, CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container) {
    setValue(key, value, application, user, host, container);
}
EXPORT void CFPreferencesSetValue(CFStringRef key, CFPropertyListRef value, CFStringRef application, CFStringRef user, CFStringRef host) {
    setValue(key, value, application, user, host, NULL);
}
EXPORT void CFPreferencesSetMultiple(CFDictionaryRef set, CFArrayRef remove, CFStringRef application, CFStringRef user, CFStringRef host) {
    LOCK();
    writeKeys(source(application, user, host, NULL), set, remove);
    CFStringRef domain = fixedDomain(application);
    UNLOCK();
    notifyLocalChange(domain);
}
EXPORT Boolean _CFPreferencesSynchronizeWithContainer(CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container) {
    LOCK();
    struct source *s = source(application, user, host, container);
    load(s, true);
    Boolean ok = s->slot != NULL;
    UNLOCK();
    return ok;
}
EXPORT Boolean CFPreferencesSynchronize(CFStringRef application, CFStringRef user, CFStringRef host) {
    return _CFPreferencesSynchronizeWithContainer(application, user, host, NULL);
}

EXPORT CFPropertyListRef _CFPreferencesCopyAppValueWithContainerAndConfiguration(CFStringRef key, CFStringRef application, CFStringRef container, CFURLRef configuration) {
    return copyApplicationValue(key, application, container);
}
EXPORT CFPropertyListRef _CFPreferencesCopyAppValueWithContainer(CFStringRef key, CFStringRef application, CFStringRef container) {
    return copyApplicationValue(key, application, container);
}
EXPORT CFPropertyListRef CFPreferencesCopyAppValue(CFStringRef key, CFStringRef application) {
    return copyApplicationValue(key, application, NULL);
}
EXPORT void _CFPreferencesSetAppValueWithContainerAndConfiguration(CFStringRef key, CFPropertyListRef value, CFStringRef application, CFStringRef container, CFURLRef configuration) {
    setValue(key, value, application, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, container);
}
EXPORT void _CFPreferencesSetAppValueWithContainer(CFStringRef key, CFPropertyListRef value, CFStringRef application, CFStringRef container) {
    setValue(key, value, application, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, container);
}
EXPORT void CFPreferencesSetAppValue(CFStringRef key, CFPropertyListRef value, CFStringRef application) {
    setValue(key, value, application, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, NULL);
}
EXPORT Boolean _CFPreferencesAppSynchronizeWithContainer(CFStringRef application, CFStringRef container) {
    return _CFPreferencesSynchronizeWithContainer(application, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, container);
}
EXPORT Boolean CFPreferencesAppSynchronize(CFStringRef application) { return _CFPreferencesAppSynchronizeWithContainer(application, NULL); }

// "YES"/"true"/"NO"/"false" strings and numbers count as booleans
EXPORT Boolean _CFPreferencesGetBooleanValueWithValue(CFPropertyListRef value, Boolean *valid) {
    Boolean result = false, ok = false;
    if (value) {
        if (CFGetTypeID(value) == CFBooleanGetTypeID()) { result = CFBooleanGetValue((CFBooleanRef)value); ok = true; }
        else if (CFGetTypeID(value) == CFNumberGetTypeID()) {
            SInt32 i = 0;
            if (!CFNumberIsFloatType((CFNumberRef)value) && CFNumberGetValue((CFNumberRef)value, kCFNumberSInt32Type, &i)) { result = i != 0; ok = true; }
        } else if (CFGetTypeID(value) == CFStringGetTypeID()) {
            CFStringRef s = (CFStringRef)value;
            if (!CFStringCompare(s, CFSTR("true"), kCFCompareCaseInsensitive) || !CFStringCompare(s, CFSTR("YES"), kCFCompareCaseInsensitive)) { result = true; ok = true; }
            else if (!CFStringCompare(s, CFSTR("false"), kCFCompareCaseInsensitive) || !CFStringCompare(s, CFSTR("NO"), kCFCompareCaseInsensitive)) ok = true;
        }
    }
    if (valid) *valid = ok;
    return result;
}
EXPORT Boolean _CFPreferencesGetAppBooleanValueWithContainer(CFStringRef key, CFStringRef application, CFStringRef container, Boolean *valid) {
    CFPropertyListRef v = copyApplicationValue(key, application, container);
    Boolean r = _CFPreferencesGetBooleanValueWithValue(v, valid);
    if (v) CFRelease(v);
    return r;
}
EXPORT Boolean CFPreferencesGetAppBooleanValue(CFStringRef key, CFStringRef application, Boolean *valid) {
    return _CFPreferencesGetAppBooleanValueWithContainer(key, application, NULL, valid);
}
EXPORT CFIndex _CFPreferencesGetAppIntegerValueWithContainer(CFStringRef key, CFStringRef application, CFStringRef container, Boolean *valid) {
    CFPropertyListRef v = copyApplicationValue(key, application, container);
    CFIndex r = 0;
    Boolean ok = false;
    if (v) {
        if (CFGetTypeID(v) == CFNumberGetTypeID()) ok = !CFNumberIsFloatType((CFNumberRef)v) && CFNumberGetValue((CFNumberRef)v, kCFNumberCFIndexType, &r);
        else if (CFGetTypeID(v) == CFStringGetTypeID()) {
            char *c = cString((CFStringRef)v), *end = c;
            r = strtol(c, &end, 10);
            ok = end != c && !*end;
            if (!ok) r = 0;
            free(c);
        }
        CFRelease(v);
    }
    if (valid) *valid = ok;
    return r;
}
EXPORT CFIndex CFPreferencesGetAppIntegerValue(CFStringRef key, CFStringRef application, Boolean *valid) {
    return _CFPreferencesGetAppIntegerValueWithContainer(key, application, NULL, valid);
}
EXPORT Boolean CFPreferencesAppValueIsForced(CFStringRef key, CFStringRef application) { return false; }

EXPORT void _CFPreferencesAddSuitePreferencesToAppWithContainer(CFStringRef application, CFStringRef suite, CFStringRef container) {
    if (!suite) return;
    LOCK();
    CFStringRef domain = fixedDomain(application);
    CFArrayRef old = (CFArrayRef)CFDictionaryGetValue(suites, domain);
    CFMutableArrayRef a = old ? CFArrayCreateMutableCopy(NULL, 0, old) : CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    if (!CFArrayContainsValue(a, CFRangeMake(0, CFArrayGetCount(a)), suite)) CFArrayAppendValue(a, suite);
    CFDictionarySetValue(suites, domain, a);
    CFRelease(a);
    UNLOCK();
}
EXPORT void _CFPreferencesRemoveSuitePreferencesFromAppWithContainer(CFStringRef application, CFStringRef suite, CFStringRef container) {
    LOCK();
    CFStringRef domain = fixedDomain(application);
    CFArrayRef old = (CFArrayRef)CFDictionaryGetValue(suites, domain);
    if (old) {
        CFMutableArrayRef a = CFArrayCreateMutableCopy(NULL, 0, old);
        CFIndex i = CFArrayGetFirstIndexOfValue(a, CFRangeMake(0, CFArrayGetCount(a)), suite);
        if (i >= 0) CFArrayRemoveValueAtIndex(a, i);
        CFDictionarySetValue(suites, domain, a);
        CFRelease(a);
    }
    UNLOCK();
}
EXPORT void CFPreferencesAddSuitePreferencesToApp(CFStringRef application, CFStringRef suite) { _CFPreferencesAddSuitePreferencesToAppWithContainer(application, suite, NULL); }
EXPORT void CFPreferencesRemoveSuitePreferencesFromApp(CFStringRef application, CFStringRef suite) { _CFPreferencesRemoveSuitePreferencesFromAppWithContainer(application, suite, NULL); }

// the domains with a file in the user's (or everybody's) preferences folder
EXPORT CFArrayRef CFPreferencesCopyApplicationList(CFStringRef user, CFStringRef host) {
    char path[1024];
    Boolean anyUser = user && CFEqual(user, kCFPreferencesAnyUser), byHost = host && !CFEqual(host, kCFPreferencesAnyHost) && !anyUser;
    struct passwd *p = getpwuid(geteuid());
    snprintf(path, sizeof path, "%s/Library/Preferences%s", anyUser ? "" : p ? p->pw_dir : "/var/empty", byHost ? "/ByHost" : "");
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    DIR *d = opendir(path);
    for (struct dirent *e; d && (e = readdir(d));) {
        size_t n = strlen(e->d_name);
        if (n <= 6 || strcmp(e->d_name + n - 6, ".plist")) continue;
        char name[1024];
        snprintf(name, sizeof name, "%.*s", (int)(n - 6), e->d_name);
        if (byHost) { char *dot = strrchr(name, '.'); if (dot) *dot = 0; }
        CFStringRef s = strcmp(name, ".GlobalPreferences") ? string(name) : (CFStringRef)CFRetain(kCFPreferencesAnyApplication);
        if (s) { CFArrayAppendValue(a, s); CFRelease(s); }
    }
    if (d) closedir(d);
    if (!CFArrayGetCount(a)) { CFRelease(a); return NULL; }
    return a;
}

// ---- what Foundation's NSUserDefaults calls ----

static CFMutableDictionaryRef copyOf(CFDictionaryRef d) {
    return d ? CFDictionaryCreateMutableCopy(NULL, 0, d) : CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
}

EXPORT CFDictionaryRef _CFPrefsCopyAppDictionaryWithContainer(CFStringRef application, CFStringRef container) { return merged(application, container); }
EXPORT CFDictionaryRef _CFPrefsCopyAppDictionary(CFStringRef application) { return merged(application, NULL); }
EXPORT CFDictionaryRef __CFXPreferencesCopyCurrentApplicationStateWithDeadlockAvoidance(void) { return merged(kCFPreferencesCurrentApplication, NULL); }
EXPORT CFDictionaryRef __CFXPreferencesCopyCurrentApplicationState(void) { return merged(kCFPreferencesCurrentApplication, NULL); }

EXPORT void _CFXPreferencesRegisterDefaultValues(CFDictionaryRef values) {
    if (!values) return;
    LOCK();
    CFMutableDictionaryRef d = copyOf((CFDictionaryRef)CFDictionaryGetValue(volatiles, CFSTR("NSRegistrationDomain")));
    CFDictionaryApplyFunction(values, addAll, d);
    CFDictionarySetValue(volatiles, CFSTR("NSRegistrationDomain"), d);
    CFRelease(d);
    UNLOCK();
}
EXPORT void _CFXPreferencesReplaceValuesInNamedVolatileSource(CFStringRef name, CFDictionaryRef values) {
    if (!name) return;
    LOCK();
    CFMutableDictionaryRef d = copyOf(values);
    CFDictionarySetValue(volatiles, name, d);
    CFRelease(d);
    UNLOCK();
}
EXPORT CFDictionaryRef _CFXPreferencesCopyDictionaryForNamedVolatileSource(CFStringRef name) {
    if (!name) return NULL;
    LOCK();
    CFDictionaryRef d = (CFDictionaryRef)CFDictionaryGetValue(volatiles, name);
    if (d) CFRetain(d);
    else {
        // macOS answers an empty dictionary for any name; the argument and registration domains exist from then on
        d = CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        if (CFEqual(name, CFSTR("NSArgumentDomain")) || CFEqual(name, CFSTR("NSRegistrationDomain"))) CFDictionarySetValue(volatiles, name, d);
    }
    UNLOCK();
    return d;
}
EXPORT void _CFXPreferencesRemoveNamedVolatileSource(CFStringRef name) {
    if (!name) return;
    LOCK();
    CFDictionaryRemoveValue(volatiles, name);
    UNLOCK();
}
EXPORT CFArrayRef _CFXPreferencesCopyVolatileSourceNames(void) {
    LOCK();
    CFIndex n = CFDictionaryGetCount(volatiles);
    const void **keys = (const void **)malloc((n ? n : 1) * sizeof(*keys));
    CFDictionaryGetKeysAndValues(volatiles, keys, NULL);
    CFArrayRef a = n ? CFArrayCreate(NULL, keys, n, &kCFTypeArrayCallBacks) : NULL;
    free(keys);
    UNLOCK();
    return a;
}
// -persistentDomainForName: the current user's, any host
EXPORT CFDictionaryRef _CFXPreferencesCopyDictionaryForSourceWithBundleID(CFStringRef application) {
    LOCK();
    CFDictionaryRef d = contents(source(application, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, NULL));
    CFDictionaryRef copy = CFDictionaryGetCount(d) ? CFDictionaryCreateCopy(NULL, d) : NULL;
    UNLOCK();
    return copy;
}
// -setPersistentDomain:forName: the domain becomes exactly these values
EXPORT void _CFXPreferencesReplaceValuesInSourceWithBundleIDWithContainer(CFStringRef application, CFDictionaryRef values, CFStringRef user, CFStringRef host, CFStringRef container) {
    LOCK();
    struct source *s = source(application, user, host, container);
    CFDictionaryRef old = contents(s);
    CFIndex n = CFDictionaryGetCount(old);
    const void **keys = (const void **)malloc((n ? n : 1) * sizeof(*keys));
    CFDictionaryGetKeysAndValues(old, keys, NULL);
    CFMutableArrayRef gone = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (CFIndex i = 0; i < n; i++) if (!values || !CFDictionaryContainsKey(values, keys[i])) CFArrayAppendValue(gone, keys[i]);
    free(keys);
    writeKeys(s, values, gone);
    CFRelease(gone);
    CFStringRef domain = fixedDomain(application);
    UNLOCK();
    notifyLocalChange(domain);
}
EXPORT void _CFXPreferencesReplaceValuesInSourceWithBundleID(CFStringRef application, CFDictionaryRef values, CFStringRef user, CFStringRef host) {
    _CFXPreferencesReplaceValuesInSourceWithBundleIDWithContainer(application, values, user, host, NULL);
}

EXPORT void _CFPrefsSynchronizeForProcessTermination(void) {}	// every write is sent when it is made
EXPORT void _CFPreferencesFlushCachesForIdentifier(CFStringRef application, CFStringRef user) {
    LOCK();
    CFStringRef domain = fixedDomain(application);
    for (struct source *s = sources; s; s = s->next) if (CFEqual(s->domain, domain)) s->slot = NULL;
    UNLOCK();
}

// the class goes with every write of this domain (cfprefsd gives it to the file)
EXPORT void _CFPreferencesSetFileProtectionClass(CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container, int protectionClass) {
    if (!application || CFEqual(application, kCFPreferencesAnyApplication)) {
        CFLog(kCFLogLevelError, CFSTR("Setting a file protection class for any application is not allowed"));
        return;
    }
    LOCK();
    source(application, user, host, container)->protectionClass = protectionClass;
    UNLOCK();
}

// the name of this host's ByHost files: the uuid of the machine (the last 12 characters in lower case for the old form made from the
// network address)
extern int gethostuuid(unsigned char *uuid, const struct timespec *wait);
EXPORT CFStringRef _CFPreferencesGetByHostIdentifierString(void) {
    static CFStringRef identifier;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        unsigned char u[16];
        struct timespec wait = { 30, 0 };
        if (gethostuuid(u, &wait)) { identifier = CFSTR("00000000-0000-0000-0000-000000000000"); return; }
        char t[37];
        snprintf(t, sizeof t, "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X", u[0], u[1], u[2], u[3], u[4], u[5], u[6], u[7], u[8], u[9], u[10], u[11], u[12], u[13], u[14], u[15]);
        if (!strncmp(t, "00000000-0000-1000-8000-", 24)) for (char *p = t + 24; *p; p++) if (*p >= 'A') *p += 'a' - 'A';
        identifier = CFStringCreateWithCString(NULL, strncmp(t, "00000000-0000-1000-8000-", 24) ? t : t + 24, kCFStringEncodingUTF8);
    });
    return identifier;
}
EXPORT CFStringRef _CFXPreferencesGetByHostIdentifierString(void) { return _CFPreferencesGetByHostIdentifierString(); }

// ---------------------------------------------------------------- modes of a process

// every value is read again at its next use
static void reset(void) {
    LOCK();
    for (struct source *s = sources; s; s = s->next) {
        if (s->dict) CFRelease(s->dict);
        s->dict = NULL;
        s->slot = NULL;
    }
    UNLOCK();
}
EXPORT void CFPreferencesFlushCaches(void) { reset(); }
EXPORT void _CFPrefsSetReadOnly(Boolean readOnly) { forceReadOnly = readOnly; }
EXPORT void _CFPrefsSetDirectModeEnabled(Boolean direct) {
    forceDirect = direct;
    reset();
}
// the program answers for another application from here on (ViewBridge): its domain is the current application's
EXPORT void _CFPrefsImpersonateApplicationWithIdentifierAndContainerDataPath(CFStringRef identifier, CFStringRef container) {
    LOCK();
    impersonated = identifier ? CFStringCreateCopy(NULL, identifier) : NULL;	// the old one may still be in use
    UNLOCK();
    reset();
}
EXPORT void _CFPrefsImpersonateApplicationWithIdentifierAndAuditToken(CFStringRef identifier, audit_token_t token) {
    _CFPrefsImpersonateApplicationWithIdentifierAndContainerDataPath(identifier, NULL);
}

EXPORT CFPropertyListRef _CFPreferencesCopyValueNoCache(CFStringRef key, CFStringRef application, CFStringRef user, CFStringRef host) {
    return _CFPreferencesCopyValueWithContainer(key, application, user, host, NULL);
}

// a value that is not merely registered
EXPORT Boolean _CFPreferencesHasAppValue(CFStringRef key, CFStringRef application, CFStringRef container, CFURLRef configuration) {
    if (!key) return false;
    LOCK();
    CFDictionaryRef arguments = (CFDictionaryRef)CFDictionaryGetValue(volatiles, CFSTR("NSArgumentDomain"));
    Boolean found = arguments && CFDictionaryContainsKey(arguments, key);
    if (!found) {
        struct source *list[MAX_LIST];
        int n = searchList(application, container, list);
        for (int i = 0; i < n && !found; i++) found = CFDictionaryContainsKey(contents(list[i]), key);
    }
    UNLOCK();
    return found;
}

EXPORT void _CFPreferencesSetDaemonCacheEnabled(CFStringRef application, CFStringRef user, CFStringRef host, CFStringRef container, Boolean enabled) {
    LOCK();
    struct source *s = source(application, user, host, container);
    s->noDaemonCache = !enabled;
    s->slot = NULL;
    UNLOCK();
}

EXPORT void _CFPreferencesSetAccessRestricted(CFStringRef application, Boolean restricted) {
    if (!application) return;
    if (CFEqual(application, kCFPreferencesAnyApplication)) {
        CFLog(kCFLogLevelError, CFSTR("Restricting access to any application is not allowed"));
        return;
    }
    LOCK();
    source(application, kCFPreferencesCurrentUser, kCFPreferencesAnyHost, NULL)->restricted = restricted;
    source(application, kCFPreferencesCurrentUser, kCFPreferencesCurrentHost, NULL)->restricted = restricted;
    UNLOCK();
}

// cfprefsd is told before a user's account goes away (operation 6)
EXPORT void _CFPreferencesNotifyOfImpendingUserDeletion(CFStringRef user) {
    if (!user) return;
    LOCK();
    xpc_t m = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_int64(m, "CFPreferencesOperation", 6);
    setString(m, "CFPreferencesUser", user);
    xpc_t reply = xpc_connection_send_message_with_reply_sync(connection(kRoleAgent), m);
    xpc_release(m);
    if (reply) xpc_release(reply);
    UNLOCK();
}

// ---------------------------------------------------------------- notifications about changes made behind cfprefsd's back

extern uint32_t notify_post(const char *);
static void externalNotification(CFArrayRef domains, CFStringRef key, CFStringRef name, CFStringRef object, CFOptionFlags options) {
    reset();
    if (!domains) return;
    const void *k = key, *v = domains;
    CFDictionaryRef info = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFNotificationCenterPostNotificationWithOptions(CFNotificationCenterGetDistributedCenter(), name, object, info, options);
    CFRelease(info);
}
EXPORT void _CFPreferencesPostValuesChangedInDomains(CFArrayRef domains) {
    externalNotification(domains, CFSTR("com.apple.CFPreferences.changedDomains"), CFSTR(""), CFSTR("com.apple.CFPreferences"), 1);
    notify_post("com.apple.CFPreferences._domainsChangedExternally");
}
EXPORT void _CFPreferencesManagementStatusChangedForDomains(CFArrayRef domains) {
    externalNotification(domains, CFSTR("com.apple.MCX.changedDomains"), CFSTR("com.apple.MCX._managementStatusChangedForDomains"), CFSTR("com.apple.MCX"), 3);
    notify_post("com.apple.MCX._managementStatusChangedForDomains");
    _CFPreferencesPostValuesChangedInDomains(domains);
}

// ---------------------------------------------------------------- managed preferences and lists of domains

static Boolean managedPath(CFStringRef domain, CFStringRef user, Boolean byHost, char *path, size_t size) {
    if (byHost) return false;
    char name[512] = "", who[256] = "";
    if (domain) {
        if (CFEqual(domain, kCFPreferencesAnyApplication)) strcpy(name, ".GlobalPreferences");
        else if (!CFStringGetCString(fixedDomain(domain), name, sizeof name, kCFStringEncodingUTF8)) return false;
    }
    if (user && CFEqual(user, kCFPreferencesCurrentUser)) {
        struct passwd *p = getpwuid(geteuid());
        if (!p) return false;
        snprintf(who, sizeof who, "%s", p->pw_name);
    } else if (user && !CFEqual(user, kCFPreferencesAnyUser) && !CFStringGetCString(user, who, sizeof who, kCFStringEncodingUTF8)) return false;
    int n = snprintf(path, size, "/Library/Managed Preferences%s%s%s%s%s", *who ? "/" : "", who, *name ? "/" : "", name, *name ? ".plist" : "");
    return n < (int)size;
}
EXPORT CFStringRef _CFPreferencesCopyPathForManagedDomain(CFStringRef domain, CFStringRef user, Boolean byHost) {
    char path[1024];
    return managedPath(domain, user, byHost, path, sizeof path) ? CFStringCreateWithFileSystemRepresentation(NULL, path) : NULL;
}

// <folder>/<domain>.plist becomes these values; no values: the file and the folder (when empty) go
EXPORT Boolean _CFPreferencesWriteDomainDictionaryToPath(CFDictionaryRef values, CFStringRef folder, CFStringRef domain) {
    if (!values) return false;
    char path[1024];
    CFStringRef full = CFStringCreateWithFormat(NULL, NULL, CFSTR("%@/%@%@"), folder, domain, CFSTR(".plist"));
    Boolean ok = CFStringGetFileSystemRepresentation(full, path, sizeof path);
    CFRelease(full);
    if (ok && CFDictionaryGetCount(values)) {
        CFDataRef data = CFPropertyListCreateData(NULL, values, kCFPropertyListBinaryFormat_v1_0, 0, NULL);
        ok = false;
        if (data) {
            int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) {
                ok = write(fd, CFDataGetBytePtr(data), (size_t)CFDataGetLength(data)) == CFDataGetLength(data);
                close(fd);
            }
            CFRelease(data);
        }
    } else if (ok) {
        ok = !unlink(path);
        char *slash = strrchr(path, '/');
        if (slash) {
            *slash = 0;
            rmdir(path);
        }
    }
    CFArrayRef domains = CFArrayCreate(NULL, (const void **)&domain, 1, &kCFTypeArrayCallBacks);
    _CFPreferencesManagementStatusChangedForDomains(domains);
    CFRelease(domains);
    return ok;
}
EXPORT Boolean _CFPreferencesWriteManagedDomain(CFDictionaryRef values, CFStringRef user, Boolean byHost, CFStringRef domain) {
    char folder[1024];
    if (!managedPath(NULL, user, byHost, folder, sizeof folder)) return false;
    CFStringRef f = CFStringCreateWithFileSystemRepresentation(NULL, folder);
    Boolean ok = _CFPreferencesWriteDomainDictionaryToPath(values, f, domain);
    CFRelease(f);
    return ok;
}
EXPORT Boolean _CFPreferencesWriteManagedDomainForUser(CFDictionaryRef values, CFStringRef user, CFStringRef domain) {
    return _CFPreferencesWriteManagedDomain(values, user, false, domain);
}

// the domain names of the files of a folder that end as asked
static void domainsIn(const char *folder, const char *suffix, void (^found)(CFStringRef)) {
    DIR *d = opendir(folder);
    for (struct dirent *e; d && (e = readdir(d));) {
        size_t n = strlen(e->d_name), end = strlen(suffix);
        if (n <= end || strcmp(e->d_name + n - end, suffix)) continue;
        char name[1024];
        snprintf(name, sizeof name, "%.*s", (int)(n - end), e->d_name);
        CFStringRef s = strcmp(name, ".GlobalPreferences") ? string(name) : (CFStringRef)CFRetain(kCFPreferencesAnyApplication);
        if (s) {
            found(s);
            CFRelease(s);
        }
    }
    if (d) closedir(d);
}

// the current user's domains: name -> the preferences folders (of the containers and the ordinary one) that have a file of it
EXPORT CFDictionaryRef _CFPreferencesCopyApplicationMap(CFStringRef user, CFStringRef host) {
    struct passwd *p = getpwuid(geteuid());
    if (!p || !user || !CFEqual(user, kCFPreferencesCurrentUser)) return NULL;
    Boolean any = CFEqual(host, kCFPreferencesAnyHost), current = CFEqual(host, kCFPreferencesCurrentHost);
    const char *tail = any ? "Library/Preferences" : "Library/Preferences/ByHost";
    char suffix[80] = ".plist";
    if (current) {
        char *h = cString(_CFPreferencesGetByHostIdentifierString());
        snprintf(suffix, sizeof suffix, ".%s.plist", h);
        free(h);
    }
    CFMutableDictionaryRef map = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    const char *ending = suffix;
    void (^take)(const char *) = ^(const char *folder) {
        CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)folder, (CFIndex)strlen(folder), true);
        domainsIn(folder, ending, ^(CFStringRef domain) {
            CFMutableArrayRef a = (CFMutableArrayRef)CFDictionaryGetValue(map, domain);
            if (!a) {
                a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
                CFDictionarySetValue(map, domain, a);
                CFRelease(a);
            }
            CFArrayAppendValue(a, url);
        });
        CFRelease(url);
    };
    char folder[1024];
    if (any || current) {
        char containers[1024];
        snprintf(containers, sizeof containers, "%s/Library/Containers", p->pw_dir);
        DIR *d = opendir(containers);
        for (struct dirent *e; d && (e = readdir(d));)
            if (e->d_name[0] != '.') {
                snprintf(folder, sizeof folder, "%s/%s/Data/%s", containers, e->d_name, tail);
                take(folder);
            }
        if (d) closedir(d);
    }
    snprintf(folder, sizeof folder, "%s/%s", p->pw_dir, tail);
    take(folder);
    return map;
}

// the preferences folder of an application's container, when the application has its file there
EXPORT CFURLRef _CFPreferencesCopyInUseContainerURLMatchingApplication(CFStringRef application, CFStringRef user, CFStringRef host) {
    struct passwd *p = getpwuid(geteuid());
    if (!p || !user || !CFEqual(user, kCFPreferencesCurrentUser) || !application || CFEqual(application, kCFPreferencesCurrentApplication) ||
        CFEqual(application, kCFPreferencesAnyApplication) || CFStringHasPrefix(application, CFSTR("/")))
        return NULL;
    Boolean current = CFEqual(host, kCFPreferencesCurrentHost);
    char name[512], folder[1100], file[1700], suffix[80] = ".plist";
    if (!CFStringGetCString(application, name, sizeof name, kCFStringEncodingUTF8)) return NULL;
    if (current) {
        char *h = cString(_CFPreferencesGetByHostIdentifierString());
        snprintf(suffix, sizeof suffix, ".%s.plist", h);
        free(h);
    }
    snprintf(folder, sizeof folder, "%s/Library/Containers/%s/Data/Library/Preferences%s", p->pw_dir, name, current ? "/ByHost" : "");
    snprintf(file, sizeof file, "%s/%s%s", folder, name, suffix);
    if (access(file, F_OK)) return NULL;
    return CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)folder, (CFIndex)strlen(folder), true);
}

// the slot of the runtime's class table that the 6.0 base gives its preference domains; no object of it is made here
const CFRuntimeClass __CFPreferencesDomainClass = { 0, "CFPreferencesDomain", NULL, NULL, NULL, NULL, NULL, NULL, NULL };
