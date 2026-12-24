// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The services menu (CFServiceController*) and the preferred web services (_CFWebServices*), as CoreFoundation of macOS 26.7.2 does them
// (decompiled): a provider listens on the message port "<name>.ServiceProvider", requests and replies are XML property lists, the list of
// services is the preference NSServices of com.apple.ServicesMenu.Services, written by pbs.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreFoundation/CFMessagePort.h>
#include <os/lock.h>
#include <dispatch/dispatch.h>
#include <mach/mach.h>

#define EXPORT __attribute__((visibility("default")))

typedef void *xpc_object_t;
extern xpc_object_t xpc_connection_create_mach_service(const char *, dispatch_queue_t, uint64_t);
extern void xpc_connection_set_event_handler(xpc_object_t, void (^)(xpc_object_t));
extern void xpc_connection_send_message(xpc_object_t, xpc_object_t);
extern void xpc_connection_activate(xpc_object_t);
extern xpc_object_t xpc_dictionary_create(const char *const *, const xpc_object_t *, size_t);
extern void xpc_dictionary_set_value(xpc_object_t, const char *, xpc_object_t);
extern void xpc_release(xpc_object_t);
extern xpc_object_t _CFXPCCreateXPCObjectFromCFObject(CFTypeRef);
extern CFStringRef _CFProcessNameString(void);
extern void _CFPreferencesFlushCachesForIdentifier(CFStringRef, CFStringRef);
extern kern_return_t bootstrap_look_up2(mach_port_t, const char *, mach_port_t *, pid_t, uint64_t);

typedef Boolean (*Provider)(CFStringRef provider, CFStringRef message, CFStringRef pasteboard, CFStringRef userData, Boolean activate, CFStringRef *error);

#define SERVICES CFSTR("com.apple.ServicesMenu.Services")

static os_unfair_lock providersLock = OS_UNFAIR_LOCK_INIT;
static CFMutableDictionaryRef providers;
static Provider defaultProvider;
static CFMessagePortRef providerPort;

static CFDataRef xml(CFTypeRef key, CFTypeRef value) {
    CFDictionaryRef d = CFDictionaryCreate(NULL, &key, &value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDataRef data = CFPropertyListCreateData(NULL, d, kCFPropertyListXMLFormat_v1_0, 0, NULL);
    CFRelease(d);
    return data;
}

static CFDataRef requestReceived(CFMessagePortRef port, SInt32 msgid, CFDataRef data, void *info) {
    if (!data) return xml(CFSTR("Result"), kCFBooleanTrue);
    CFPropertyListRef plist = CFPropertyListCreateWithData(NULL, data, 0, NULL, NULL);
    CFStringRef error = CFSTR("Bad request.");
    Boolean done = false;
    if (plist && CFGetTypeID(plist) == CFDictionaryGetTypeID()) {
        static const char *const names[] = {"Provider", "Message", "Pasteboard", "UserData"};
        CFStringRef field[4];
        Boolean fine = true;
        for (int i = 0; i < 4; i++) {
            CFStringRef key = CFStringCreateWithCString(NULL, names[i], kCFStringEncodingASCII);
            field[i] = CFDictionaryGetValue(plist, key);
            CFRelease(key);
            if (!field[i]) field[i] = CFSTR("");
            fine = fine && CFGetTypeID(field[i]) == CFStringGetTypeID();
        }
        CFTypeRef activate = CFDictionaryGetValue(plist, CFSTR("Activate"));
        if (!activate) activate = kCFBooleanFalse;
        if (fine && CFGetTypeID(activate) == CFBooleanGetTypeID()) {
            os_unfair_lock_lock(&providersLock);
            Provider call = providers ? (Provider)CFDictionaryGetValue(providers, field[0]) : NULL;
            if (!call) call = defaultProvider;
            os_unfair_lock_unlock(&providersLock);
            if (!call) error = CFSTR("No provider.");
            else {
                CFStringRef said = NULL;
                Boolean ok = call(field[0], field[1], field[2], field[3], CFBooleanGetValue(activate), &said);
                done = ok || !said;
                error = said;
            }
        }
    }
    CFDataRef answer = done ? xml(CFSTR("Result"), kCFBooleanTrue) : xml(CFSTR("Error"), error);
    if (plist) CFRelease(plist);
    return answer;
}

// the port of this program's services: "<bundle identifier or process name>.ServiceProvider", on the main run loop, unless somebody has it
static void initialize(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        providers = CFDictionaryCreateMutable(NULL, 0, &kCFCopyStringDictionaryKeyCallBacks, NULL);
        CFBundleRef bundle = CFBundleGetMainBundle();
        CFStringRef identifier = bundle ? CFBundleGetIdentifier(bundle) : NULL;
        if (!identifier) identifier = _CFProcessNameString();
        CFStringRef name = CFStringCreateWithFormat(NULL, NULL, CFSTR("%@.ServiceProvider"), identifier);
        char bytes[256];
        mach_port_t bootstrap = MACH_PORT_NULL, existing = MACH_PORT_NULL;
        Boolean taken = false;
        if (CFStringGetCString(name, bytes, sizeof bytes, kCFStringEncodingUTF8)) {
            task_get_special_port(mach_task_self(), TASK_BOOTSTRAP_PORT, &bootstrap);
            if (bootstrap_look_up2(bootstrap, bytes, &existing, 0, 0) == 0) {
                mach_port_deallocate(mach_task_self(), existing);
                taken = true;
            }
        }
        if (!taken) providerPort = CFMessagePortCreateLocal(NULL, name, requestReceived, NULL, NULL);
        if (providerPort) {
            CFRunLoopSourceRef source = CFMessagePortCreateRunLoopSource(NULL, providerPort, 0);
            if (source) {
                CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopDefaultMode);
                CFRelease(source);
            }
        }
        CFRelease(name);
    });
}

EXPORT void CFServiceControllerRegisterProvider(CFStringRef name, Provider provider) {
    initialize();
    os_unfair_lock_lock(&providersLock);
    if (!name) defaultProvider = provider;
    else CFDictionarySetValue(providers, name, (const void *)provider);
    os_unfair_lock_unlock(&providersLock);
}

EXPORT Provider CFServiceControllerGetRegisteredProvider(CFStringRef name) {
    os_unfair_lock_lock(&providersLock);
    Provider provider = !name ? defaultProvider : providers ? (Provider)CFDictionaryGetValue(providers, name) : NULL;
    os_unfair_lock_unlock(&providersLock);
    return provider;
}

EXPORT Boolean CFServiceControllerPerformService(CFStringRef port, CFStringRef provider, CFStringRef message, CFStringRef pasteboard, CFStringRef userData,
                                                 Boolean wait, Boolean activate, CFStringRef *error, CFTimeInterval sendTimeout, CFTimeInterval receiveTimeout) {
    CFStringRef name = CFStringCreateWithFormat(NULL, NULL, CFSTR("%@.ServiceProvider"), port);
    CFMessagePortRef remote = CFMessagePortCreateRemote(NULL, name);
    CFRelease(name);
    initialize();
    if (!remote) {
        if (error) *error = CFRetain(CFSTR("can't locate port"));
        return false;
    }
    const void *keys[5] = {CFSTR("Provider"), CFSTR("Message"), CFSTR("Pasteboard"), CFSTR("UserData"), CFSTR("Activate")};
    const void *values[5] = {provider ? provider : CFSTR(""), message ? message : CFSTR(""), pasteboard ? pasteboard : CFSTR(""),
                             userData ? userData : CFSTR(""), activate ? kCFBooleanTrue : kCFBooleanFalse};
    CFDictionaryRef request = CFDictionaryCreate(NULL, keys, values, 5, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDataRef data = CFPropertyListCreateData(NULL, request, kCFPropertyListXMLFormat_v1_0, 0, NULL), reply = NULL;
    CFRelease(request);
    CFStringRef failure = NULL;
    CFPropertyListRef answer = NULL;
    CFErrorRef parse = NULL;
    Boolean done = false;
    if (!data) failure = CFSTR("internal error");
    else if (CFMessagePortSendRequest(remote, 0, data, sendTimeout, receiveTimeout, wait ? kCFRunLoopDefaultMode : NULL, &reply) != kCFMessagePortSuccess)
        failure = CFSTR("timed out");
    else {
        done = true;
        if (reply) {
            answer = CFPropertyListCreateWithData(NULL, reply, 0, NULL, &parse);
            if (answer && CFGetTypeID(answer) == CFDictionaryGetTypeID()) {
                failure = CFDictionaryGetValue(answer, CFSTR("Error"));
                done = failure == NULL;
            }
            CFRelease(reply);
        }
    }
    if (data) CFRelease(data);
    CFMessagePortInvalidate(remote);
    CFRelease(remote);
    if (error) {
        *error = failure ? CFRetain(failure) : NULL;
        if (!failure && parse) *error = CFErrorCopyDescription(parse);
    }
    if (answer) CFRelease(answer);
    if (parse) CFRelease(parse);
    return done;
}

static CFPropertyListRef servicesList(void) {
    CFPropertyListRef list = CFPreferencesCopyAppValue(CFSTR("NSServices"), SERVICES);
    _CFPreferencesFlushCachesForIdentifier(SERVICES, kCFPreferencesCurrentUser);
    return list;
}

static CFArrayRef copyLoadedLocalizations(CFPropertyListRef list) {
    if (CFGetTypeID(list) != CFDictionaryGetTypeID()) return NULL;
    CFTypeRef value = CFDictionaryGetValue(list, CFSTR("CFPrincipalLocalizations"));
    return value ? CFRetain(value) : NULL;
}

static void askForServices(CFArrayRef localizations) {
    xpc_object_t connection = xpc_connection_create_mach_service("com.apple.pbs.fetch_services", dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), 0);
    xpc_connection_set_event_handler(connection, ^(xpc_object_t event) { (void)event; });
    xpc_object_t message = xpc_dictionary_create(NULL, NULL, 0);
    if (localizations) {
        xpc_object_t value = _CFXPCCreateXPCObjectFromCFObject(localizations);
        xpc_dictionary_set_value(message, "localizations", value);
        xpc_release(value);
    }
    xpc_connection_activate(connection);
    xpc_connection_send_message(connection, message);
    xpc_release(message);
    xpc_release(connection);
}

EXPORT CFArrayRef CFServiceControllerCopyServicesEntriesForLocalizations(CFArrayRef localizations, Boolean update) {
    CFPropertyListRef list = servicesList();
    CFArrayRef entries = NULL;
    if (list && CFGetTypeID(list) == CFArrayGetTypeID()) entries = CFRetain(list);
    else if (list && CFGetTypeID(list) == CFDictionaryGetTypeID()) {
        CFTypeRef value = CFDictionaryGetValue(list, CFSTR("CFVendedServices"));
        if (value) entries = CFRetain(value);
    }
    if (update) {	// pbs is asked to make the list again unless it was made for the first of these languages
        CFArrayRef loaded = localizations && list && CFArrayGetCount(localizations) > 0 ? copyLoadedLocalizations(list) : NULL;
        Boolean fits = false;
        if (loaded) {
            CFTypeRef first = CFArrayGetValueAtIndex(localizations, 0);
            fits = CFArrayContainsValue(loaded, CFRangeMake(0, CFArrayGetCount(loaded)), first);
            if (!fits) {
                const void *wanted[2] = {CFSTR("__FAKE"), first};
                CFArrayRef order = CFArrayCreate(NULL, wanted, 2, &kCFTypeArrayCallBacks);
                CFArrayRef chosen = CFBundleCopyLocalizationsForPreferences(order, loaded);
                if (chosen) {
                    fits = CFArrayContainsValue(chosen, CFRangeMake(0, CFArrayGetCount(chosen)), first);
                    CFRelease(chosen);
                }
                CFRelease(order);
            }
            CFRelease(loaded);
        }
        if (!fits) askForServices(localizations);
    }
    if (list) CFRelease(list);
    return entries;
}

EXPORT CFArrayRef CFServiceControllerCopyServicesEntries(void) {
    CFArrayRef languages = NULL;
    CFBundleRef bundle = CFBundleGetMainBundle();
    CFArrayRef own = bundle ? CFBundleCopyBundleLocalizations(bundle) : NULL;
    if (own) {
        languages = CFBundleCopyPreferredLocalizationsFromArray(own);
        CFRelease(own);
    }
    if (!languages) languages = CFPreferencesCopyAppValue(CFSTR("AppleLanguages"), kCFPreferencesCurrentApplication);
    if (!languages) {
        const void *english = CFSTR("English");
        languages = CFArrayCreate(NULL, &english, 1, &kCFTypeArrayCallBacks);
    }
    CFArrayRef entries = CFServiceControllerCopyServicesEntriesForLocalizations(languages, true);
    CFRelease(languages);
    return entries;
}

EXPORT CFArrayRef CFServiceControllerCopyLoadedLocalizations(void) {
    CFPropertyListRef list = servicesList();
    if (!list) return NULL;
    CFArrayRef loaded = copyLoadedLocalizations(list);
    CFRelease(list);
    return loaded;
}

// 0 when the list is the same or was saved, -1 when it could not be saved
EXPORT int CFServiceControllerSetServicesEntries(CFPropertyListRef entries) {
    CFPropertyListRef old = servicesList();
    int result = 0;
    if (old != entries && !(old && entries && CFEqual(old, entries))) {
        CFPreferencesSetAppValue(CFSTR("NSServices"), entries, SERVICES);
        Boolean saved = CFPreferencesAppSynchronize(SERVICES);
        CFNotificationCenterPostNotification(CFNotificationCenterGetDistributedCenter(), CFSTR("NSServicesChangedNotification"), NULL, NULL, false);
        result = saved ? 0 : -1;
    }
    if (old) CFRelease(old);
    return result;
}

EXPORT Boolean CFServiceControllerSynchronizeServiceEntries(void) { return CFPreferencesAppSynchronize(SERVICES); }

// ---------------------------------------------------------------- web services

extern const CFStringRef pearProviderKey __asm__("_kCFWebServicesProviderIdentifierKey");

static Boolean isServiceType(CFStringRef type) {
    return type && (CFEqual(type, CFSTR("NSWebServicesProviderImageSearch")) || CFEqual(type, CFSTR("NSWebServicesProviderMap")) ||
                    CFEqual(type, CFSTR("NSWebServicesProviderWebSearch")));
}

static CFDictionaryRef copyProvider(CFStringRef type, CFStringRef preference) {
    if (!isServiceType(type)) {
        CFLog(kCFLogLevelError, CFSTR("Invalid web service type %@"), type);
        return NULL;
    }
    CFPropertyListRef all = CFPreferencesCopyValue(preference, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
    if (!all) return NULL;
    CFDictionaryRef result = NULL;
    CFTypeRef one = CFGetTypeID(all) == CFDictionaryGetTypeID() ? CFDictionaryGetValue(all, type) : NULL;
    if (one && CFGetTypeID(one) == CFDictionaryGetTypeID()) result = CFRetain(one);
    else if (one && CFGetTypeID(one) == CFStringGetTypeID()) {
        const void *key = pearProviderKey, *value = one;
        result = CFDictionaryCreate(NULL, &key, &value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    }
    CFRelease(all);
    return result;
}

// userSet: whether the person chose it (NSPreferredWebServices) and not the system's default
EXPORT CFDictionaryRef _CFWebServicesCopyProviderInfo(CFStringRef type, Boolean *userSet) {
    CFDictionaryRef info = copyProvider(type, CFSTR("NSPreferredWebServices"));
    Boolean chosen = info != NULL;
    if (!info) info = copyProvider(type, CFSTR("NSDefaultWebServices"));
    if (userSet) *userSet = chosen;
    return info;
}

EXPORT void _CFWebServicesSetProviderInfo(CFStringRef type, CFTypeRef info, Boolean userSet) {
    if (!isServiceType(type)) {
        CFLog(kCFLogLevelError, CFSTR("Invalid web service type %@"), type);
        return;
    }
    CFStringRef preference = userSet ? CFSTR("NSPreferredWebServices") : CFSTR("NSDefaultWebServices");
    CFPropertyListRef all = CFPreferencesCopyValue(preference, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
    CFTypeRef old = all ? CFDictionaryGetValue(all, type) : NULL;
    if (all && (old == info || (old && info && CFEqual(old, info)))) {
        CFRelease(all);
        return;
    }
    CFMutableDictionaryRef changed = all ? CFDictionaryCreateMutableCopy(NULL, 0, all)
                                         : CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (info) CFDictionarySetValue(changed, type, info);
    else {
        CFDictionaryRemoveValue(changed, type);
        CFDictionaryRemoveValue(changed, CFSTR("NSWebServicesProviderCommon"));
    }
    CFPreferencesSetValue(preference, changed, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
    CFPreferencesSynchronize(kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
    CFNotificationCenterPostNotification(CFNotificationCenterGetDarwinNotifyCenter(), CFSTR("com.apple.CFPreferences.WebServices._didChange"), NULL, NULL, false);
    CFRelease(changed);
    if (all) CFRelease(all);
}

EXPORT CFStringRef _CFPreferencesWebServicesCopyProvider(CFStringRef type, CFStringRef *name) {
    CFDictionaryRef info = _CFWebServicesCopyProviderInfo(type, NULL);
    CFStringRef display = NULL;
    if (info) {
        display = CFDictionaryGetValue(info, CFSTR("NSDefaultDisplayName"));
        if (display) CFRetain(display);
        CFRelease(info);
    }
    if (name) *name = NULL;
    return display;
}

EXPORT void _CFPreferencesWebServicesSetProvider(CFStringRef type, CFStringRef provider) {
    if (!provider) {
        _CFWebServicesSetProviderInfo(type, NULL, true);
        return;
    }
    const void *key = pearProviderKey, *value = provider;
    CFDictionaryRef info = CFDictionaryCreate(NULL, &key, &value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    _CFWebServicesSetProviderInfo(type, info, true);
    CFRelease(info);
}
