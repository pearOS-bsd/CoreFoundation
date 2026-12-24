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
};

static pthread_mutex_t lock;
static struct source *sources;
static xpc_t connections[2];
static uint32_t *shmems[2];
static dispatch_queue_t eventQueue;
static CFMutableDictionaryRef volatiles;	// name -> dictionary
static CFMutableDictionaryRef suites;	// application identifier -> array of suite names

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

static xpc_t connection(int role) {
    if (connections[role]) return connections[role];
    const char *name = role == kRoleDaemon ? (getenv("__CFPreferencesTestDaemon") ? "com.apple.cfprefsd.daemon.test" : "com.apple.cfprefsd.daemon")
                                           : (getenv("__CFPreferencesTestDaemon") ? "com.apple.cfprefsd.agent.test" : "com.apple.cfprefsd.agent");
    xpc_t c = xpc_connection_create_mach_service(name, NULL, role == kRoleDaemon && !getenv("__CFPreferencesTestDaemon") ? 2 /* privileged */ : 0);
    xpc_connection_set_event_handler(c, ^(xpc_t event) {
        if (xpc_get_type(event) != (void *)&_xpc_type_dictionary) {	// cfprefsd went away: read again, observe again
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

static void load(struct source *s, Boolean synchronize) {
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

static void writeKeys(struct source *s, CFDictionaryRef set, CFArrayRef remove) {	// the lock is held
    CFIndex n = set ? CFDictionaryGetCount(set) : 0, r = remove ? CFArrayGetCount(remove) : 0;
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
    CFArrayRef a = CFArrayCreate(NULL, keys, n, &kCFTypeArrayCallBacks);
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

// the slot of the runtime's class table that the 6.0 base gives its preference domains; no object of it is made here
const CFRuntimeClass __CFPreferencesDomainClass = { 0, "CFPreferencesDomain", NULL, NULL, NULL, NULL, NULL, NULL, NULL };
