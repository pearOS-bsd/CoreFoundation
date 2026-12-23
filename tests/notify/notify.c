// SPDX-License-Identifier: BSD-2-Clause
// The notification centres through the CoreFoundation that dyld gives the process (Apple's, or ours with DYLD_FRAMEWORK_PATH):
// the same lines must come out of both.  No SDK headers, only libSystem: CoreFoundation is opened by path.
extern void *dlopen(const char *path, int mode);
extern void *dlsym(void *handle, const char *name);
extern int printf(const char *, ...);
extern int fflush(void *);
extern int usleep(unsigned int);

typedef const void *Ref;
typedef long Index;
typedef void (*Callback)(Ref center, void *observer, Ref name, const void *object, Ref info);

static Ref (*local)(void), (*distributed)(void), (*darwin)(void);
static void (*add)(Ref, const void *, Callback, Ref, const void *, Index);
static void (*removeOne)(Ref, const void *, Ref, const void *);
static void (*removeEvery)(Ref, const void *);
static void (*post)(Ref, Ref, const void *, Ref, unsigned char);
static void (*postOptions)(Ref, Ref, const void *, Ref, unsigned long);
static Ref (*string)(Ref, const char *, unsigned int);
static unsigned char (*cstring)(Ref, char *, Index, unsigned int);
static Index (*count)(Ref);
static Ref (*value)(Ref, const void *);
static Ref (*dictionary)(Ref, const void **, const void **, Index, const void *, const void *);
static int (*runInMode)(Ref, double, unsigned char);
static const Ref *defaultMode;
static const void *keyCallbacks, *valueCallbacks;

#define S(x) string(0, x, 0x08000100)

static const char *text(Ref s) {
    static char b[4][128];
    static int i;
    i = (i + 1) & 3;
    if (!s) return "(null)";
    return cstring(s, b[i], sizeof(b[i]), 0x08000100) ? b[i] : "?";
}

static void callback(Ref center, void *observer, Ref name, const void *object, Ref info) {
    const char *which = center == local() ? "local" : center == distributed() ? "distributed" : "darwin";
    printf("  %s observer %ld got %s object %s info %ld %s\n", which, (long)observer, text(name),
        object == 0 ? "(null)" : object == (void *)0x1234 ? "0x1234" : text(object), info ? count(info) : -1L, info ? text(value(info, S("k"))) : "");
    fflush(0);
}

// a run loop without a source returns at once: sleep between the turns
static void spin(void) { for (int i = 0; i < 10; i++) { runInMode(*defaultMode, 0.05, 0); usleep(50000); } }

int main(void) {
    void *cf = dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation", 2);
    if (!cf) { printf("no CoreFoundation\n"); return 1; }
#define F(v, n) v = (__typeof__(v))dlsym(cf, n)
    F(local, "CFNotificationCenterGetLocalCenter"); F(distributed, "CFNotificationCenterGetDistributedCenter"); F(darwin, "CFNotificationCenterGetDarwinNotifyCenter");
    F(add, "CFNotificationCenterAddObserver"); F(removeOne, "CFNotificationCenterRemoveObserver"); F(removeEvery, "CFNotificationCenterRemoveEveryObserver");
    F(post, "CFNotificationCenterPostNotification"); F(postOptions, "CFNotificationCenterPostNotificationWithOptions");
    F(string, "CFStringCreateWithCString"); F(cstring, "CFStringGetCString"); F(count, "CFDictionaryGetCount"); F(value, "CFDictionaryGetValue");
    F(dictionary, "CFDictionaryCreate"); F(runInMode, "CFRunLoopRunInMode"); F(defaultMode, "kCFRunLoopDefaultMode");
    keyCallbacks = dlsym(cf, "kCFTypeDictionaryKeyCallBacks"); valueCallbacks = dlsym(cf, "kCFTypeDictionaryValueCallBacks");
    const void *k[1] = { S("k") }, *v[1] = { S("value") };
    Ref info = dictionary(0, k, v, 1, keyCallbacks, valueCallbacks);

    printf("local: order of registration, name and object filters\n");
    add(local(), (void *)1, callback, S("a"), 0, 0);
    add(local(), (void *)2, callback, 0, 0, 0);
    add(local(), (void *)3, callback, S("a"), (void *)0x1234, 0);
    add(local(), (void *)4, callback, 0, (void *)0x1234, 0);
    add(local(), (void *)5, callback, S("b"), 0, 0);
    post(local(), S("a"), 0, 0, 0);
    printf(" with object\n");
    post(local(), S("a"), (void *)0x1234, info, 0);
    printf(" remove observer 2, name a of observer 1, everything of 3\n");
    removeOne(local(), (void *)2, 0, 0);
    removeOne(local(), (void *)1, S("a"), 0);
    removeEvery(local(), (void *)3);
    post(local(), S("a"), (void *)0x1234, 0, 0);
    removeEvery(local(), (void *)4); removeEvery(local(), (void *)5);

    printf("darwin\n");
    add(darwin(), (void *)1, callback, S("org.pearos.test.darwin"), (void *)0x1234, 0);
    post(darwin(), S("org.pearos.test.darwin"), (void *)0x1234, info, 1);
    printf(" before the run loop\n");
    fflush(0);
    spin();
    removeEvery(darwin(), (void *)1);
    post(darwin(), S("org.pearos.test.darwin"), 0, 0, 1);
    spin();

    printf("distributed\n");
    add(distributed(), (void *)1, callback, S("org.pearos.test.d"), 0, 4);
    add(distributed(), (void *)2, callback, S("org.pearos.test.d"), S("obj"), 4);
    add(distributed(), (void *)3, callback, S("org.pearos.test.d"), S("other"), 4);
    add(distributed(), (void *)4, callback, 0, 0, 4);
    post(distributed(), S("org.pearos.test.d"), S("obj"), info, 1);
    printf(" before the run loop\n");
    fflush(0);
    spin();
    printf(" no object\n");
    post(distributed(), S("org.pearos.test.d"), 0, 0, 1);
    spin();
    printf(" after removing observer 1\n");
    removeEvery(distributed(), (void *)1);
    postOptions(distributed(), S("org.pearos.test.d"), S("obj"), 0, 1);
    spin();
    printf("done\n");
    return 0;
}
