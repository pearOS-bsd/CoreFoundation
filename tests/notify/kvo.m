// SPDX-License-Identifier: BSD-2-Clause
// NSUserDefaults with the CoreFoundation that dyld gives the process: key-value observation of changes made by this process and by
// another one (run `defaults write org.pearos.kvo ...` while it waits), registered defaults, volatile and persistent domains.
typedef struct objc_selector *SEL;
extern void *objc_getClass(const char *);
extern SEL sel_registerName(const char *);
extern void *dlopen(const char *, int);
extern int printf(const char *, ...);
extern int fflush(void *);
extern int usleep(unsigned);
extern void *dlsym(void *, const char *);

__attribute__((objc_root_class))
@interface Root
@end

@interface NSObject
+ (id)alloc; - (id)init; - (id)description; - (const char *)UTF8String; + (id)stringWithUTF8String:(const char *)s;
+ (id)dictionaryWithObjectsAndKeys:(id)a, ...; - (id)objectForKey:(id)k; + (id)numberWithInt:(int)i;
- (id)initWithSuiteName:(id)n; - (void)addObserver:(id)o forKeyPath:(id)k options:(unsigned long)opt context:(void *)c;
- (void)removeObserver:(id)o forKeyPath:(id)k; - (void)setObject:(id)o forKey:(id)k; - (void)removeObjectForKey:(id)k;
- (void)registerDefaults:(id)d; - (long)integerForKey:(id)k; - (id)stringForKey:(id)k; - (id)persistentDomainForName:(id)n;
- (void)setPersistentDomain:(id)d forName:(id)n; - (void)removePersistentDomainForName:(id)n; - (char)synchronize;
- (id)dictionaryRepresentation; - (id)volatileDomainForName:(id)n;
@end

#define C(n) ((id)objc_getClass(n))
static id S(const char *s) { return [C("NSString") stringWithUTF8String:s]; }
static const char *text(id o) { return o ? [[o description] UTF8String] : "(nil)"; }

static int callbacks;

@interface Observer : NSObject
@end
@implementation Observer
- (void)observeValueForKeyPath:(id)key ofObject:(id)object change:(id)change context:(void *)context {
    callbacks++;
    printf("observed %s: old %s new %s\n", text(key), text([change objectForKey:S("old")]), text([change objectForKey:S("new")]));
    fflush(0);
}
@end

int main(void) {
    dlopen("/System/Library/Frameworks/Foundation.framework/Foundation", 2);
    id suite = [[C("NSUserDefaults") alloc] initWithSuiteName:S("org.pearos.kvo")];
    [suite removePersistentDomainForName:S("org.pearos.kvo")];
    [suite registerDefaults:[C("NSDictionary") dictionaryWithObjectsAndKeys:S("registered"), S("name"), [C("NSNumber") numberWithInt:7], S("count"), (id)0]];
    printf("registered: %s %ld\n", text([suite stringForKey:S("name")]), [suite integerForKey:S("count")]);
    id observer = [[Observer alloc] init];
    [suite addObserver:observer forKeyPath:S("name") options:3 context:0];	// new and old
    printf("set here\n"); fflush(0);
    [suite setObject:S("mine") forKey:S("name")];
    [suite synchronize];
    printf("now %s\n", text([suite stringForKey:S("name")]));
    printf("waiting\n"); fflush(0);
    // the main run loop turns while it waits (a change of another process is delivered through it, if anywhere)
    int (*run)(void *, double, char) = dlsym((void *)-2, "CFRunLoopRunInMode");
    void **mode = dlsym((void *)-2, "kCFRunLoopDefaultMode");
    for (int i = 0; i < 100 && !(callbacks >= 2); i++) { run(*mode, 0.05, 0); usleep(50000); }
    for (int i = 0; i < 6; i++) { run(*mode, 0.05, 0); usleep(50000); }
    printf("after the other process: %s\n", text([suite stringForKey:S("name")]));
    [suite removeObjectForKey:S("name")];
    printf("removed: %s\n", text([suite stringForKey:S("name")]));
    [suite removeObserver:observer forKeyPath:S("name")];
    [suite setPersistentDomain:[C("NSDictionary") dictionaryWithObjectsAndKeys:S("x"), S("only"), (id)0] forName:S("org.pearos.kvo")];
    printf("persistent: %s\n", text([suite persistentDomainForName:S("org.pearos.kvo")]));
    [suite removePersistentDomainForName:S("org.pearos.kvo")];
    printf("persistent after removal: %s, callbacks %d\n", text([suite persistentDomainForName:S("org.pearos.kvo")]), callbacks);
    return 0;
}
