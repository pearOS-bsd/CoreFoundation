// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// CFNotificationCenter as Apple's CoreFoundation does it (CF of macOS 26, decompiled with Ghidra; the client messages were also
// captured on the Mac, research/docs/OPENDIRECTORY-DISTNOTED-WIRE.md):
//  - one implementation for CFNotificationCenter and for Foundation's NSNotificationCenter / NSDistributedNotificationCenter, which
//    call the _CFXNotification* functions below (signatures read from their call sites);
//  - a center is a local, distributed or Darwin center (configuration type 0, 1, 2); a registration is named by a token
//    (sequence << 32 | slot);
//  - the distributed center speaks to distnoted over XPC ("register", "unregister", "post", "suspend", "unsuspend"; "post_token" back);
//  - the Darwin center is notify(3): notify_register_dispatch and notify_post.
// The handler of a registration is two words, what they hold depends on the option bits (HandlerCopy and the call out of Apple's):
//   0x20000 {block, NSOperationQueue}   0x40000 {selector, 0}   0x80000 {CFNotificationCallback, 0}
// Not done: the registrar as separate functions (_CFXNotificationRegistrar*, used by no image but distnoted), the sandbox checks, the
// "deliver immediately" preference of the process.
#include <CoreFoundation/CoreFoundation.h>
#include "CFInternal.h"
#include "CFRuntime_Internal.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <dispatch/dispatch.h>

extern Class objc_getClass(const char *name);
extern Class object_getClass(id obj);
extern Class objc_allocateClassPair(Class superclass, const char *name, size_t extraBytes);
extern void objc_registerClassPair(Class cls);
extern signed char class_addMethod(Class cls, SEL name, void *imp, const char *types);
extern signed char class_addIvar(Class cls, const char *name, size_t size, uint8_t alignment, const char *types);
extern void *class_getInstanceVariable(Class cls, const char *name);
extern ptrdiff_t ivar_getOffset(void *ivar);
extern id class_createInstance(Class cls, size_t extraBytes);
extern signed char class_isMetaClass(Class cls);
extern SEL sel_registerName(const char *name);
extern id objc_msgSend(id self, SEL op, ...);
extern id objc_msgSendSuper(void *super, SEL op, ...);
extern Class class_getSuperclass(Class cls);
extern id objc_retain(id obj);
extern void objc_release(id obj);
extern id objc_storeWeak(id *location, id obj);
extern id objc_loadWeakRetained(id *location);
extern void objc_destroyWeak(id *location);
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *pool);
extern void *_Block_copy(const void *block);
extern void _Block_release(const void *block);

extern uint32_t notify_post(const char *name);
extern uint32_t notify_register_dispatch(const char *name, int *out_token, dispatch_queue_t queue, void (^handler)(int token));
extern uint32_t notify_cancel(int token);
extern void *vproc_swap_string(void *vp, int key, const char *in, char **out);
extern const char *_CFProcessPath(void);

typedef void *xpc_t;
extern xpc_t xpc_dictionary_create(const char *const *keys, const xpc_t *values, size_t count);
extern void xpc_dictionary_set_string(xpc_t d, const char *key, const char *value);
extern void xpc_dictionary_set_uint64(xpc_t d, const char *key, uint64_t value);
extern void xpc_dictionary_set_value(xpc_t d, const char *key, xpc_t value);
extern const char *xpc_dictionary_get_string(xpc_t d, const char *key);
extern uint64_t xpc_dictionary_get_uint64(xpc_t d, const char *key);
extern xpc_t xpc_dictionary_get_value(xpc_t d, const char *key);
extern xpc_t xpc_array_create(const xpc_t *objects, size_t count);
extern void xpc_array_set_uint64(xpc_t a, size_t index, uint64_t value);
extern xpc_t xpc_data_create(const void *bytes, size_t length);
extern const void *xpc_data_get_bytes_ptr(xpc_t d);
extern size_t xpc_data_get_length(xpc_t d);
extern void *xpc_get_type(xpc_t o);
extern const struct _xpc_type_s _xpc_type_dictionary;
extern void xpc_release(xpc_t o);
extern xpc_t xpc_connection_create_mach_service(const char *name, dispatch_queue_t queue, uint64_t flags);
extern void xpc_connection_set_event_handler(xpc_t c, void (^handler)(xpc_t));
extern void xpc_connection_activate(xpc_t c);
extern void xpc_connection_cancel(xpc_t c);
extern void xpc_connection_send_message(xpc_t c, xpc_t message);

#define kAnyIndex ((CFIndex)-1)
enum { kTypeLocal = 0, kTypeDistributed = 1, kTypeDarwin = 2 };
enum {
    kOptImmediate = 1, kOptWeakObserver = 0x400, kOptPostDeliverLocally = 0x100000,
    kOptAsync = 0x10000, kOptBlock = 0x20000, kOptSelector = 0x40000, kOptFunction = 0x80000,
};

struct _CFXNotificationHandler { const void *first; const void *second; };

struct _CFXNotificationConfiguration {
    int type;
    int standard;
    Boolean pinned;	// the choice between the two names below is made by the caller
    Boolean system;
    const char *name[2];	// system session, user session
    void *endpoint[2];
};

#define CONFIGURATION const struct _CFXNotificationConfiguration
CF_EXPORT CONFIGURATION _kCFXNotificationConfigurationStandardLocalConfiguration = { kTypeLocal, 1 };
CF_EXPORT CONFIGURATION _kCFXNotificationConfigurationStandardDistributedConfiguration = {
    kTypeDistributed, 1, false, false, { "com.apple.distributed_notifications@1v3", "com.apple.distributed_notifications@Uv3" } };
CF_EXPORT CONFIGURATION _kCFXNotificationConfigurationStandardDarwinConfiguration = { kTypeDarwin, 1 };
CF_EXPORT CONFIGURATION _kCFXNotificationConfigurationCustomLocalConfiguration = { kTypeLocal, 0 };
CF_EXPORT CONFIGURATION _kCFXNotificationConfigurationCustomDistributedConfiguration = {
    kTypeDistributed, 0, false, false, { "com.apple.distributed_notifications@1v3", "com.apple.distributed_notifications@Uv3" } };
CF_EXPORT CONFIGURATION _kCFXNotificationConfigurationCustomDarwinConfiguration = { kTypeDarwin, 0 };

CF_EXPORT const CFStringRef kCFNotificationAnyName = CFSTR("kCFNotificationAnyName");
CF_EXPORT const CFStringRef kCFNotificationAnyObject = CFSTR("kCFNotificationAnyObject");
CF_EXPORT const CFStringRef kCFNotificationAnyObserver = CFSTR("kCFNotificationAnyObserver");
CF_EXPORT const void *const _kCFXNotificationPlaceholderObserver = CFSTR("kCFXNotificationPlaceholderObserver");

struct registration {
    uint64_t token;	// 0: the slot is free
    CFStringRef name;	// NULL: any
    const void *object;	// NULL: any
    const void *observer;	// not used when kOptWeakObserver is set
    id weak;
    uint64_t options;
    struct _CFXNotificationHandler handler;
    int notify;	// the notify(3) token of a Darwin registration, -1 else
};

struct __CFNotificationCenter {
    CFRuntimeBase _base;
    int type;
    Boolean suspended;
    pthread_mutex_t lock;
    struct registration **slots;
    CFIndex count, capacity;
    uint32_t sequence;
    xpc_t connection;
};
typedef struct __CFNotificationCenter *center_t;

static CFTypeID centerTypeID;
static pthread_once_t typeOnce = PTHREAD_ONCE_INIT;
static const CFRuntimeClass centerClass = { 0, "CFNotificationCenter", NULL, NULL, NULL, NULL, NULL, NULL, NULL };

static void registerType(void) {
    extern CFTypeID __CFRuntimeSetFixedClass(CFTypeID, const CFRuntimeClass * const);
    centerTypeID = __CFRuntimeSetFixedClass(52 /* _kCFRuntimeIDCFNotificationCenter */, &centerClass);
}

CFTypeID CFNotificationCenterGetTypeID(void) {
    pthread_once(&typeOnce, registerType);
    return centerTypeID;
}

// ---- __CFNotification: the NSNotification that CoreFoundation itself makes ----

static Class notificationClass;
static pthread_once_t notificationOnce = PTHREAD_ONCE_INIT;
static ptrdiff_t ivarName, ivarObject, ivarUserInfo, ivarFoundation;
#define IVAR(o, off, type) (*(type *)((char *)(o) + (off)))

static CFStringRef noteName(id self, SEL op) { return IVAR(self, ivarName, CFStringRef); }
static const void *noteObject(id self, SEL op) { return IVAR(self, ivarObject, const void *); }
static CFDictionaryRef noteUserInfo(id self, SEL op) { return IVAR(self, ivarUserInfo, CFDictionaryRef); }

static void noteDealloc(id self, SEL op) {
    // made by -createNotification: from the wire, everything is retained; for a post of CoreFoundation's the object is not (Apple's
    // -[__CFNotification initWithName:object:userInfo:foundation:])
    if (IVAR(self, ivarName, CFStringRef)) CFRelease(IVAR(self, ivarName, CFStringRef));
    if (IVAR(self, ivarFoundation, uintptr_t) && IVAR(self, ivarObject, const void *)) objc_release((id)IVAR(self, ivarObject, const void *));
    if (IVAR(self, ivarUserInfo, CFDictionaryRef)) CFRelease(IVAR(self, ivarUserInfo, CFDictionaryRef));
    struct { id receiver; Class super_class; } super = { self, class_getSuperclass(notificationClass) };
    ((void (*)(void *, SEL))objc_msgSendSuper)(&super, op);
}

static void makeNotificationClass(void) {
    Class base = objc_getClass("NSNotification");	// Foundation's; without it the root class of this library
    if (!base) base = objc_getClass("NSObject");
    Class c = objc_allocateClassPair(base, "__CFNotification", 0);
    if (!c) { notificationClass = objc_getClass("__CFNotification"); return; }
    class_addIvar(c, "_name", sizeof(void *), 3, "@");
    class_addIvar(c, "_object", sizeof(void *), 3, "@");
    class_addIvar(c, "_userInfo", sizeof(void *), 3, "@");
    class_addIvar(c, "_foundation", sizeof(void *), 3, "Q");
    class_addMethod(c, sel_registerName("name"), (void *)noteName, "@@:");
    class_addMethod(c, sel_registerName("object"), (void *)noteObject, "@@:");
    class_addMethod(c, sel_registerName("userInfo"), (void *)noteUserInfo, "@@:");
    class_addMethod(c, sel_registerName("dealloc"), (void *)noteDealloc, "v@:");
    objc_registerClassPair(c);
    ivarName = ivar_getOffset(class_getInstanceVariable(c, "_name"));
    ivarObject = ivar_getOffset(class_getInstanceVariable(c, "_object"));
    ivarUserInfo = ivar_getOffset(class_getInstanceVariable(c, "_userInfo"));
    ivarFoundation = ivar_getOffset(class_getInstanceVariable(c, "_foundation"));
    notificationClass = c;
}

// foundation: the notification of a message of distnoted, which owns its object; else of a CFNotificationCenterPostNotification,
// whose object is the poster's pointer and need not be an object at all
static id createNotification(CFStringRef name, const void *object, CFDictionaryRef userInfo, Boolean foundation) {
    pthread_once(&notificationOnce, makeNotificationClass);
    id n = class_createInstance(notificationClass, 0);
    IVAR(n, ivarName, CFStringRef) = name ? CFStringCreateCopy(kCFAllocatorSystemDefault, name) : NULL;
    IVAR(n, ivarObject, const void *) = object && foundation ? (const void *)objc_retain((id)object) : object;
    IVAR(n, ivarUserInfo, CFDictionaryRef) = userInfo ? (CFDictionaryRef)CFRetain(userInfo) : NULL;
    IVAR(n, ivarFoundation, uintptr_t) = foundation;
    return n;
}

static id noteGet(id note, const char *selector) { return ((id (*)(id, SEL))objc_msgSend)(note, sel_registerName(selector)); }

// ---- registrations ----

// a C string of a CFString in UTF-8 (free() it)
static char *cString(CFStringRef s) {
    CFIndex length = CFStringGetLength(s), used = 0;
    CFStringGetBytes(s, CFRangeMake(0, length), kCFStringEncodingUTF8, 0, false, NULL, 0, &used);
    char *c = (char *)malloc(used + 1);
    CFStringGetBytes(s, CFRangeMake(0, length), kCFStringEncodingUTF8, 0, false, (UInt8 *)c, used, &used);
    c[used] = 0;
    return c;
}

static dispatch_queue_t darwinQueue(void) {
    static dispatch_queue_t q;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ q = dispatch_queue_create("com.apple.notification_center.darwin", NULL); });
    return q;
}

// the slot of a live token, NULL if it was removed; the lock is held
static struct registration *findToken(center_t c, uint64_t token) {
    CFIndex slot = (uint32_t)token;
    if (!token || slot >= c->count) return NULL;
    struct registration *r = c->slots[slot];
    return r->token == token ? r : NULL;
}

// the registration goes; the lock is held
static void disposeLocked(center_t c, struct registration *r) {
    if (!r->token) return;
    r->token = 0;
    if (r->notify != -1) notify_cancel(r->notify);
    if (r->name) CFRelease(r->name);
    if (r->object && c->type != kTypeLocal) CFRelease(r->object);
    if (r->options & kOptWeakObserver) objc_destroyWeak(&r->weak);
    if (r->options & kOptBlock) {
        if (r->handler.first) _Block_release(r->handler.first);
        if (r->handler.second) CFRelease(r->handler.second);
    }
    memset(r, 0, sizeof(*r));
    r->notify = -1;
}

static void sendUnregister(center_t c, const uint64_t *tokens, CFIndex n) {
    if (!c->connection || !n) return;
    xpc_t m = xpc_dictionary_create(NULL, NULL, 0), a = xpc_array_create(NULL, 0);
    for (CFIndex i = 0; i < n; i++) xpc_array_set_uint64(a, (size_t)-1 /* XPC_ARRAY_APPEND */, tokens[i]);
    xpc_dictionary_set_string(m, "method", "unregister");
    xpc_dictionary_set_uint64(m, "version", 1);
    xpc_dictionary_set_value(m, "tokens", a);
    xpc_connection_send_message(c->connection, m);
    xpc_release(a);
    xpc_release(m);
}

// ---- the call out ----

typedef void (*CFNotificationCallback_t)(CFNotificationCenterRef, void *, CFStringRef, const void *, CFDictionaryRef);

struct callout {
    center_t center;
    uint64_t token;
    uint64_t options;
    struct _CFXNotificationHandler handler;	// retained
    const void *observer;
    id strong;	// the loaded weak observer
    id note;
    Boolean validate;
};

static __attribute__((noinline)) void __CFNOTIFICATIONCENTER_IS_CALLING_OUT_TO_AN_OBSERVER__(struct callout *o) {
    const void *observer = o->observer == _kCFXNotificationPlaceholderObserver ? NULL : o->observer;
    if (o->options & kOptBlock) {
        ((void (^)(id))o->handler.first)(o->note);
    } else if (o->options & kOptSelector) {
        if (observer) ((void (*)(const void *, const void *, id))objc_msgSend)(observer, o->handler.first, o->note);
    } else if (o->options & kOptFunction) {
        Boolean darwin = o->center->type == kTypeDarwin;
        ((CFNotificationCallback_t)o->handler.first)((CFNotificationCenterRef)o->center, (void *)observer, (CFStringRef)noteGet(o->note, "name"),
            darwin ? (const void *)kCFNotificationAnyObject : (const void *)noteGet(o->note, "object"), darwin ? NULL : (CFDictionaryRef)noteGet(o->note, "userInfo"));
    }
}

static void calloutDo(struct callout *o) {
    Boolean live = true;
    if (o->validate) {
        pthread_mutex_lock(&o->center->lock);
        live = findToken(o->center, o->token) != NULL;
        pthread_mutex_unlock(&o->center->lock);
    }
    if (live) __CFNOTIFICATIONCENTER_IS_CALLING_OUT_TO_AN_OBSERVER__(o);
}

static void calloutRelease(struct callout *o) {
    if (o->options & kOptBlock) {
        if (o->handler.first) _Block_release(o->handler.first);
    }
    if (o->strong) objc_release(o->strong);
    if (o->note) objc_release(o->note);
    CFRelease(o->center);
}

// copies what the call out needs out of the registration; the lock is held.  false: a weak observer that is gone
static Boolean calloutPrepare(struct callout *o, center_t c, struct registration *r) {
    memset(o, 0, sizeof(*o));
    o->observer = r->observer;
    if (r->options & kOptWeakObserver) {
        o->strong = objc_loadWeakRetained(&r->weak);
        if (!o->strong) return false;
        o->observer = o->strong;
    }
    o->center = (center_t)CFRetain(c);
    o->token = r->token;
    o->options = r->options;
    o->handler = r->handler;
    if (r->options & kOptBlock) o->handler.first = _Block_copy(r->handler.first);
    return true;
}

// Delivers one prepared call out: on the registration's operation queue, on a dispatch queue, or here.  Returns an operation
// that the caller waits for (posts are synchronous), NULL else.  fromServer: distnoted or notify(3), not a post of this process.
static id deliver(struct callout *o, const void *queue, Boolean fromServer) {
    __block struct callout copy = *o;
    if (queue) {
        Class opq = objc_getClass("NSOperationQueue"), bop = objc_getClass("NSBlockOperation");
        id current = ((id (*)(id, SEL))objc_msgSend)((id)opq, sel_registerName("currentQueue"));
        if (current != (id)queue && !(pthread_main_np() == 1 && ((id (*)(id, SEL))objc_msgSend)((id)opq, sel_registerName("mainQueue")) == (id)queue)) {
            id op = ((id (*)(id, SEL, void (^)(void)))objc_msgSend)((id)bop, sel_registerName("blockOperationWithBlock:"), ^{ calloutDo(&copy); calloutRelease(&copy); });
            objc_retain(op);
            ((void (*)(id, SEL, id))objc_msgSend)((id)queue, sel_registerName("addOperation:"), op);
            return op;
        }
    } else if (o->options & kOptAsync) {
        dispatch_async(dispatch_get_global_queue(qos_class_main(), 2 /* overcommit */), ^{ calloutDo(&copy); calloutRelease(&copy); });
        return nil;
    } else if (fromServer) {
        dispatch_async(dispatch_get_main_queue(), ^{ calloutDo(&copy); calloutRelease(&copy); });
        return nil;
    }
    calloutDo(o);
    calloutRelease(o);
    return nil;
}

// a token that distnoted or notify(3) named; name/object/userInfo of the message, NULL when the server sent none
static void postToken(center_t c, uint64_t token, CFStringRef name, const void *object, CFDictionaryRef userInfo) {
    struct callout o;
    pthread_mutex_lock(&c->lock);
    struct registration *r = findToken(c, token);
    Boolean ok = r && calloutPrepare(&o, c, r);
    CFStringRef registered = ok && r->name ? (CFStringRef)CFRetain(r->name) : NULL;
    const void *queue = ok && (r->options & kOptBlock) && r->handler.second ? CFRetain(r->handler.second) : NULL;
    pthread_mutex_unlock(&c->lock);
    if (!ok) return;
    void *pool = objc_autoreleasePoolPush();
    o.note = createNotification(name ? name : registered, object, userInfo, true);
    o.validate = true;
    id op = deliver(&o, queue, true);
    if (op) objc_release(op);
    objc_autoreleasePoolPop(pool);
    if (registered) CFRelease(registered);
    if (queue) CFRelease(queue);
}

// ---- the connection to distnoted ----

static void connectionEvent(center_t c, xpc_t event) {
    if (xpc_get_type(event) != (void *)&_xpc_type_dictionary) return;	// interrupted, invalid: nothing to do (Apple's only logs other errors)
    const char *method = xpc_dictionary_get_string(event, "method");
    if (!method || strcmp(method, "post_token") || xpc_dictionary_get_uint64(event, "version") != 1) return;
    const char *name = xpc_dictionary_get_string(event, "name"), *object = xpc_dictionary_get_string(event, "object");
    if (!name) return;
    CFStringRef n = CFStringCreateWithCString(kCFAllocatorSystemDefault, name, kCFStringEncodingUTF8);
    CFStringRef o = object && strcmp(object, "kCFNotificationAnyObject") ? CFStringCreateWithCString(kCFAllocatorSystemDefault, object, kCFStringEncodingUTF8) : NULL;
    CFPropertyListRef info = NULL;
    xpc_t data = xpc_dictionary_get_value(event, "userinfo");
    if (data) {
        CFDataRef d = CFDataCreate(kCFAllocatorSystemDefault, (const UInt8 *)xpc_data_get_bytes_ptr(data), xpc_data_get_length(data));
        info = CFPropertyListCreateWithData(kCFAllocatorSystemDefault, d, kCFPropertyListImmutable, NULL, NULL);
        CFRelease(d);
    }
    postToken(c, xpc_dictionary_get_uint64(event, "token"), n, o, (CFDictionaryRef)info);
    if (info) CFRelease(info);
    if (o) CFRelease(o);
    if (n) CFRelease(n);
}

static void setupConnection(center_t c, CONFIGURATION *config) {
    Boolean system = config->system;
    if (!config->pinned) {
        char *manager = NULL;
        if (!vproc_swap_string(NULL, 6 /* VPROC_GSK_MGR_NAME */, NULL, &manager) && manager) {
            system = !strcmp(manager, "System") || !strcmp(manager, "LoginWindow");
            free(manager);
        }
    }
    const char *service = config->name[system ? 0 : 1];
    if (!service) return;
    dispatch_queue_t q = dispatch_queue_create("com.apple.notification_center.server_conn", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, qos_class_main(), 0));
    c->connection = xpc_connection_create_mach_service(service, q, system ? 2 /* privileged */ : 0);
    dispatch_release(q);
    xpc_connection_set_event_handler(c->connection, ^(xpc_t event) { connectionEvent(c, event); });
    xpc_connection_activate(c->connection);
}

// ---- the _CFX interface (Foundation's) ----

CFNotificationCenterRef _CFXNotificationCenterCreate(CFAllocatorRef allocator, CONFIGURATION *config) {
    CFNotificationCenterGetTypeID();
    center_t c = (center_t)_CFRuntimeCreateInstance(allocator, centerTypeID, sizeof(struct __CFNotificationCenter) - sizeof(CFRuntimeBase), NULL);
    if (!c) return NULL;
    memset((char *)c + sizeof(CFRuntimeBase), 0, sizeof(*c) - sizeof(CFRuntimeBase));
    c->type = config->type;
    pthread_mutex_init(&c->lock, NULL);
    if (c->type == kTypeDistributed) setupConnection(c, config);
    return (CFNotificationCenterRef)c;
}

#define STANDARD_CENTER(function, config) \
    CFNotificationCenterRef function(void) { \
        static CFNotificationCenterRef center; \
        static dispatch_once_t once; \
        dispatch_once(&once, ^{ center = _CFXNotificationCenterCreate(kCFAllocatorSystemDefault, &config); }); \
        return center; \
    }
STANDARD_CENTER(CFNotificationCenterGetLocalCenter, _kCFXNotificationConfigurationStandardLocalConfiguration)
STANDARD_CENTER(CFNotificationCenterGetDistributedCenter, _kCFXNotificationConfigurationStandardDistributedConfiguration)
STANDARD_CENTER(CFNotificationCenterGetDarwinNotifyCenter, _kCFXNotificationConfigurationStandardDarwinConfiguration)

CFNotificationCenterRef _CFXNotificationGetTaskCenter(void) { return CFNotificationCenterGetLocalCenter(); }
CFNotificationCenterRef _CFXNotificationGetHostCenter(void) { return CFNotificationCenterGetDistributedCenter(); }

void _CFNotificationCenterInitializeDependentNotificationIfNecessary(CFStringRef name);

static void sendRegister(center_t c, CFStringRef name, const void *object, uint64_t options, uint64_t token) {
    if (!object || CFGetTypeID(object) != CFStringGetTypeID()) return;
    char *n = cString(name), *o = cString((CFStringRef)object);
    xpc_t m = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_string(m, "method", "register");
    xpc_dictionary_set_uint64(m, "version", 1);
    xpc_dictionary_set_string(m, "name", n);
    xpc_dictionary_set_string(m, "object", o);
    xpc_dictionary_set_uint64(m, "options", options & ~(uint64_t)(0x2000 | kOptWeakObserver));
    xpc_dictionary_set_uint64(m, "token", token);
    const char *path = _CFProcessPath();
    xpc_dictionary_set_string(m, "pn", path ? path : "");
    xpc_connection_send_message(c->connection, m);
    xpc_release(m);
    free(o);
    free(n);
}

// the session changed (loginwindow): a new connection to its distnoted, every registration made again, preferences read again
void _CFXNotificationResetSessionForTask(CFNotificationCenterRef center) {
    center_t c = (center_t)center;
    if (!c || c->type != kTypeDistributed) return;
    pthread_mutex_lock(&c->lock);
    xpc_t old = c->connection;
    c->connection = NULL;
    setupConnection(c, &_kCFXNotificationConfigurationStandardDistributedConfiguration);
    for (CFIndex i = 0; c->connection && i < c->count; i++) {
        struct registration *r = c->slots[i];
        if (r->token) sendRegister(c, r->name ? r->name : kCFNotificationAnyName, r->object ? r->object : kCFNotificationAnyObject, r->options, r->token);
    }
    pthread_mutex_unlock(&c->lock);
    if (old) {
        xpc_connection_cancel(old);
        xpc_release(old);
    }
    extern void CFPreferencesFlushCaches(void);
    CFPreferencesFlushCaches();
}

uint64_t _CFXNotificationRegisterObserver(CFNotificationCenterRef center, CFStringRef name, const void *object, uint64_t options, const void *observer, struct _CFXNotificationHandler handler) {
    center_t c = (center_t)center;
    if (!c || !name || !object || !(options & (kOptBlock | kOptSelector | kOptFunction))) HALT;
    Boolean anyName = name == kCFNotificationAnyName || CFEqual(name, kCFNotificationAnyName);
    Boolean anyObject = object == kCFNotificationAnyObject || (c->type != kTypeLocal && CFEqual(object, kCFNotificationAnyObject));
    if ((options & kOptWeakObserver) && class_isMetaClass(object_getClass((id)observer))) options &= ~(uint64_t)kOptWeakObserver;	// a class is never deallocated
    _CFNotificationCenterInitializeDependentNotificationIfNecessary(name);

    pthread_mutex_lock(&c->lock);
    CFIndex slot = 0;
    while (slot < c->count && c->slots[slot]->token) slot++;
    if (slot == c->count) {
        if (c->count == c->capacity) {
            c->capacity = c->capacity ? c->capacity * 2 : 16;
            c->slots = (struct registration **)realloc(c->slots, c->capacity * sizeof(*c->slots));
        }
        c->slots[c->count++] = (struct registration *)calloc(1, sizeof(struct registration));
    }
    struct registration *r = c->slots[slot];
    uint64_t token = ((uint64_t)++c->sequence << 32) | (uint64_t)slot;
    r->token = token;
    r->options = options;
    r->notify = -1;
    r->name = anyName ? NULL : CFStringCreateCopy(kCFAllocatorSystemDefault, name);
    r->object = anyObject ? NULL : (c->type == kTypeLocal ? object : CFRetain(object));
    r->observer = observer;
    if (options & kOptWeakObserver) { r->observer = NULL; r->weak = nil; objc_storeWeak(&r->weak, (id)observer); }
    r->handler = handler;
    if (options & kOptBlock) {
        r->handler.first = _Block_copy(handler.first);
        r->handler.second = handler.second ? CFRetain(handler.second) : NULL;
    }
    pthread_mutex_unlock(&c->lock);

    void *pool = objc_autoreleasePoolPush();
    if (c->type == kTypeDarwin) {
        char *n = cString(name);
        int nt = -1;
        uint32_t status = notify_register_dispatch(n, &nt, darwinQueue(), ^(int t) { postToken(c, token, NULL, NULL, NULL); });
        free(n);
        pthread_mutex_lock(&c->lock);
        struct registration *again = findToken(c, token);
        if (again && !status) again->notify = nt;
        if (again && status) disposeLocked(c, again);
        pthread_mutex_unlock(&c->lock);
        if (status) token = 0;
    } else if (c->type == kTypeDistributed && c->connection) {
        sendRegister(c, anyName ? kCFNotificationAnyName : name, object, options, token);
    }
    objc_autoreleasePoolPop(pool);
    return token;
}

void _CFXNotificationRemoveObservers(CFNotificationCenterRef center, CFStringRef name, const void *object, const void *observer) {
    center_t c = (center_t)center;
    if (!c || !name || !object || !observer) HALT;
    Boolean anyName = name == kCFNotificationAnyName || CFEqual(name, kCFNotificationAnyName);
    Boolean anyObject = c->type == kTypeDarwin || object == kCFNotificationAnyObject || (c->type != kTypeLocal && CFEqual(object, kCFNotificationAnyObject));
    void *pool = objc_autoreleasePoolPush();
    pthread_mutex_lock(&c->lock);
    uint64_t *gone = (uint64_t *)malloc((c->count + 1) * sizeof(uint64_t));
    CFIndex n = 0;
    for (CFIndex i = 0; i < c->count; i++) {
        struct registration *r = c->slots[i];
        if (!r->token) continue;
        if (r->options & kOptWeakObserver) {
            id o = objc_loadWeakRetained(&r->weak);
            Boolean match = o == (id)observer;
            if (o) objc_release(o);
            if (!match && o) continue;
            if (!match) { gone[n++] = r->token; disposeLocked(c, r); continue; }	// the observer is gone
        } else if (r->observer != observer) continue;
        if (!anyName && (!r->name || !CFEqual(r->name, name))) continue;
        if (!anyObject && (!r->object || (c->type == kTypeLocal ? r->object != object : !CFEqual(r->object, object)))) continue;
        gone[n++] = r->token;
        disposeLocked(c, r);
    }
    pthread_mutex_unlock(&c->lock);
    if (c->type == kTypeDistributed) sendUnregister(c, gone, n);
    free(gone);
    objc_autoreleasePoolPop(pool);
}

void _CFXNotificationCancelToken(CFNotificationCenterRef center, uint64_t token) {
    center_t c = (center_t)center;
    pthread_mutex_lock(&c->lock);
    struct registration *r = findToken(c, token);
    if (r) disposeLocked(c, r);
    pthread_mutex_unlock(&c->lock);
    if (r && c->type == kTypeDistributed) sendUnregister(c, &token, 1);
}

static int bySequence(const void *a, const void *b) {
    uint32_t x = (uint32_t)(((const struct callout *)a)->token >> 32), y = (uint32_t)(((const struct callout *)b)->token >> 32);
    return x < y ? -1 : x > y;
}

// posts inside this process, in the order of registration
static void postLocal(center_t c, id note) {
    CFStringRef name = (CFStringRef)noteGet(note, "name");
    const void *object = noteGet(note, "object");
    pthread_mutex_lock(&c->lock);
    struct callout *list = (struct callout *)malloc((c->count + 1) * sizeof(*list));
    const void **queues = (const void **)malloc((c->count + 1) * sizeof(*queues));
    CFIndex n = 0;
    for (CFIndex i = 0; i < c->count; i++) {
        struct registration *r = c->slots[i];
        if (!r->token || (r->name && !CFEqual(r->name, name))) continue;
        if (r->object && (!object || (c->type == kTypeLocal ? r->object != object : !CFEqual(r->object, object)))) continue;
        if (!calloutPrepare(&list[n], c, r)) { disposeLocked(c, r); continue; }
        n++;
    }
    qsort(list, n, sizeof(*list), bySequence);
    for (CFIndex i = 0; i < n; i++) {
        struct registration *r = findToken(c, list[i].token);
        queues[i] = (list[i].options & kOptBlock) && r->handler.second ? CFRetain(r->handler.second) : NULL;
    }
    pthread_mutex_unlock(&c->lock);
    id *operations = (id *)calloc(n + 1, sizeof(id));
    for (CFIndex i = 0; i < n; i++) {
        list[i].note = objc_retain(note);
        list[i].validate = true;
        operations[i] = deliver(&list[i], queues[i], false);
    }
    for (CFIndex i = 0; i < n; i++) {
        if (operations[i]) {
            ((void (*)(id, SEL))objc_msgSend)(operations[i], sel_registerName("waitUntilFinished"));
            objc_release(operations[i]);
        }
        if (queues[i]) CFRelease(queues[i]);
    }
    free(operations);
    free(queues);
    free(list);
}

void _CFXNotificationPost(CFNotificationCenterRef center, id note, uint64_t options) {
    center_t c = (center_t)center;
    if (!c || !note) HALT;
    CFStringRef name = (CFStringRef)noteGet(note, "name");
    if (!name) HALT;
    void *pool = objc_autoreleasePoolPush();
    if (!(options & kOptPostDeliverLocally) && c->type == kTypeDarwin) {
        char *n = cString(name);
        notify_post(n);
        free(n);
    } else if (!(options & kOptPostDeliverLocally) && c->type == kTypeDistributed) {
        const void *object = noteGet(note, "object");
        CFDictionaryRef info = (CFDictionaryRef)noteGet(note, "userInfo");
        CFDataRef data = info ? CFPropertyListCreateData(kCFAllocatorSystemDefault, info, kCFPropertyListBinaryFormat_v1_0, 0, NULL) : NULL;
        if ((!info || data) && c->connection && (!object || CFGetTypeID(object) == CFStringGetTypeID())) {
            char *n = cString(name), *o = cString(object ? (CFStringRef)object : kCFNotificationAnyObject);
            xpc_t m = xpc_dictionary_create(NULL, NULL, 0), d = data ? xpc_data_create(CFDataGetBytePtr(data), CFDataGetLength(data)) : NULL;
            xpc_dictionary_set_string(m, "method", "post");
            xpc_dictionary_set_uint64(m, "version", 1);
            xpc_dictionary_set_string(m, "name", n);
            xpc_dictionary_set_string(m, "object", o);
            if (d) xpc_dictionary_set_value(m, "userinfo", d);
            xpc_dictionary_set_uint64(m, "options", options);
            xpc_connection_send_message(c->connection, m);
            if (d) xpc_release(d);
            xpc_release(m);
            free(n);
            free(o);
        }
        if (data) CFRelease(data);
    } else {
        postLocal(c, note);
    }
    objc_autoreleasePoolPop(pool);
}

Boolean _CFXNotificationCenterIsEmpty(CFNotificationCenterRef center) {
    center_t c = (center_t)center;
    Boolean empty = true;
    pthread_mutex_lock(&c->lock);
    for (CFIndex i = 0; i < c->count; i++) if (c->slots[i]->token) empty = false;
    pthread_mutex_unlock(&c->lock);
    return empty;
}

CFStringRef _CFXNotificationCenterCopyDebugInfo(CFNotificationCenterRef center) {
    center_t c = (center_t)center;
    CFMutableStringRef s = CFStringCreateMutable(kCFAllocatorSystemDefault, 0);
    pthread_mutex_lock(&c->lock);
    for (CFIndex i = 0; i < c->count; i++) {
        struct registration *r = c->slots[i];
        if (r->token) CFStringAppendFormat(s, NULL, CFSTR("name = %@, object = %p, observer = %p, options = 0x%llx\n"), r->name ? r->name : kCFNotificationAnyName, r->object, r->observer, (unsigned long long)r->options);
    }
    pthread_mutex_unlock(&c->lock);
    return s;
}

Boolean _CFXNotificationGetSuspended(CFNotificationCenterRef center) {
    if (((center_t)center)->type != kTypeDistributed) HALT;
    return ((center_t)center)->suspended;
}

void _CFXNotificationSetSuspended(CFNotificationCenterRef center, Boolean suspended) {
    center_t c = (center_t)center;
    if (c->type != kTypeDistributed) HALT;
    if (c->suspended == !!suspended) return;
    c->suspended = !!suspended;
    if (!c->connection) return;
    xpc_t m = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_string(m, "method", suspended ? "suspend" : "unsuspend");
    xpc_dictionary_set_uint64(m, "version", 1);
    xpc_connection_send_message(c->connection, m);
    xpc_release(m);
}

// ---- dependent notifications: lists that other libraries hand over; the first observer of a name starts their sources ----

struct dependent {
    const CFStringRef *name;	// an observer of this name starts it (the address of the constant: __dependentNotificationEqual reads through it twice)
    dispatch_once_t *once;
    void (*initialize)(void);
    void (*callback)(CFNotificationCenterRef, void *, CFStringRef, const void *, CFDictionaryRef);
    CFIndex behavior;
    uint8_t count;
    const struct dependency { CFStringRef name; uint8_t type; } *dependencies;	// 0 local, 1 distributed, 2 Darwin observer, 3 notify(3)
};

static const struct dependent *const *dependentLists[8];
static pthread_mutex_t dependentLock = PTHREAD_MUTEX_INITIALIZER;

void _CFNotificationCenterRegisterDependentNotificationList(const struct dependent *const *list) {
    pthread_mutex_lock(&dependentLock);
    CFIndex i = 0;
    while (i < 8 && dependentLists[i]) i++;
    if (i == 8) HALT;
    dependentLists[i] = list;
    pthread_mutex_unlock(&dependentLock);
}

static void startDependent(const struct dependent *d) {
    if (d->initialize) d->initialize();
    for (uint8_t i = 0; i < d->count; i++) {
        const struct dependency *p = &d->dependencies[i];
        CFNotificationCenterRef c = p->type == 0 ? CFNotificationCenterGetLocalCenter() : p->type == 1 ? CFNotificationCenterGetDistributedCenter() : CFNotificationCenterGetDarwinNotifyCenter();
        if (p->type < 3) {
            CFNotificationCenterAddObserver(c, (const void *)0x7b, d->callback, p->name, NULL, d->behavior);
        } else {
            char *n = cString(p->name);
            int token;
            notify_register_dispatch(n, &token, dispatch_get_main_queue(), ^(int t) { d->callback(CFNotificationCenterGetDarwinNotifyCenter(), NULL, p->name, NULL, NULL); });
            free(n);
        }
    }
}

void _CFNotificationCenterInitializeDependentNotificationIfNecessary(CFStringRef name) {
    const struct dependent *found = NULL;
    pthread_mutex_lock(&dependentLock);
    for (CFIndex i = 0; i < 8 && dependentLists[i] && !found; i++)
        for (const struct dependent *const *d = dependentLists[i]; *d; d++)
            if (CFEqual(*(*d)->name, name)) { found = *d; break; }
    pthread_mutex_unlock(&dependentLock);
    if (found) dispatch_once(found->once, ^{ startDependent(found); });
}

// ---- the public interface ----

void CFNotificationCenterAddObserver(CFNotificationCenterRef center, const void *observer, CFNotificationCallback callBack, CFStringRef name, const void *object, CFNotificationSuspensionBehavior suspensionBehavior) {
    __CFGenericValidateType(center, CFNotificationCenterGetTypeID());
    center_t c = (center_t)center;
    uint64_t behavior = suspensionBehavior, options;
    switch (behavior & 0xf) {
        case CFNotificationSuspensionBehaviorDrop: options = 2; break;
        case CFNotificationSuspensionBehaviorHold: options = 8; break;
        case CFNotificationSuspensionBehaviorDeliverImmediately: options = 1; break;
        case 0xe: options = 0x10001; break;
        default: options = 4; break;
    }
    if (behavior & kOptWeakObserver) options |= kOptWeakObserver;
    struct _CFXNotificationHandler handler = { (const void *)callBack, NULL };
    _CFXNotificationRegisterObserver(center, name ? name : kCFNotificationAnyName, (c->type == kTypeDarwin || !object) ? kCFNotificationAnyObject : object,
        options | kOptFunction, observer ? observer : _kCFXNotificationPlaceholderObserver, handler);
}

void CFNotificationCenterRemoveObserver(CFNotificationCenterRef center, const void *observer, CFStringRef name, const void *object) {
    __CFGenericValidateType(center, CFNotificationCenterGetTypeID());
    center_t c = (center_t)center;
    if (c->type == kTypeDistributed && ((name && CFGetTypeID(name) != CFStringGetTypeID()) || (object && CFGetTypeID(object) != CFStringGetTypeID()))) {
        CFLog(kCFLogLevelWarning, CFSTR("CFNotificationCenterRemoveObserver: the name and object of a distributed notification must be strings"));
        return;
    }
    _CFXNotificationRemoveObservers(center, name ? name : kCFNotificationAnyName, (c->type == kTypeDarwin || !object) ? kCFNotificationAnyObject : object,
        observer ? observer : _kCFXNotificationPlaceholderObserver);
}

void CFNotificationCenterRemoveEveryObserver(CFNotificationCenterRef center, const void *observer) {
    CFNotificationCenterRemoveObserver(center, observer, NULL, NULL);
}

void CFNotificationCenterPostNotificationWithOptions(CFNotificationCenterRef center, CFStringRef name, const void *object, CFDictionaryRef userInfo, CFOptionFlags options) {
    __CFGenericValidateType(center, CFNotificationCenterGetTypeID());
    Boolean darwin = ((center_t)center)->type == kTypeDarwin;
    void *pool = objc_autoreleasePoolPush();
    id note = createNotification(name, darwin ? NULL : object, darwin ? NULL : userInfo, false);
    _CFXNotificationPost(center, note, options);
    objc_release(note);
    objc_autoreleasePoolPop(pool);
}

void CFNotificationCenterPostNotification(CFNotificationCenterRef center, CFStringRef name, const void *object, CFDictionaryRef userInfo, Boolean deliverImmediately) {
    CFNotificationCenterPostNotificationWithOptions(center, name, object, userInfo, deliverImmediately ? kOptImmediate : 0);
}

void CFNotificationCenterSetSuspended(CFNotificationCenterRef center, Boolean suspended) {
    _CFXNotificationSetSuspended(center, suspended);
}

Boolean CFNotificationCenterIsSuspended(CFNotificationCenterRef center) {
    return _CFXNotificationGetSuspended(center);
}
