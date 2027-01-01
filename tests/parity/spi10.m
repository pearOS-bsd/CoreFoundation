// SPDX-License-Identifier: BSD-2-Clause
// What Apple's frameworks need from CoreFoundation to start a Cocoa program: same output with Apple's CoreFoundation and ours.
#import <Foundation/Foundation.h>
#include <spawn.h>
#include <sys/wait.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <dlfcn.h>
#include <unistd.h>

// looked up at run time: not every SDK lets a program link against them
static CFOptionFlags (*CFRunLoopGetRunOptions_)(void);
static SInt32 (*CFRunLoopRunInModeWithOptions_)(CFStringRef mode, CFTimeInterval seconds, CFOptionFlags options);
extern id objc_initWeak(id *location, id value);
extern id objc_loadWeakRetained(id *location);
extern void objc_destroyWeak(id *location);

static void timer(CFRunLoopTimerRef t, void *info) { printf("%s options: %lu\n", (const char *)info, CFRunLoopGetRunOptions_() & 3); }
static void addTimer(const char *label) {
    CFRunLoopTimerContext c = { 0, (void *)label };
    CFRunLoopTimerRef t = CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent() + 0.01, 0, 0, 0, timer, &c);
    CFRunLoopAddTimer(CFRunLoopGetCurrent(), t, kCFRunLoopDefaultMode);
    CFRelease(t);
}

// a string, an array and an attributed string that are not CoreFoundation's own
@interface Items : NSArray @end
@implementation Items
- (NSUInteger)count { return 2; }
- (id)objectAtIndex:(NSUInteger)i { return i ? @"second" : @"first"; }
@end

@interface Text : NSAttributedString @end
@implementation Text
- (NSString *)string { return @"hello world"; }
- (NSDictionary *)attributesAtIndex:(NSUInteger)i effectiveRange:(NSRangePointer)r {
    if (r) *r = NSMakeRange(0, 11);
    return @{ @"key" : @"value" };
}
@end

@interface Stand : NSProxy @end
@implementation Stand
+ (id)make { return NSAllocateObject(self, 0, NULL); }
@end

static int deallocated;
@interface Watched : NSObject @end
@implementation Watched
- (void)dealloc { deallocated++; [super dealloc]; }
@end

static void weakTo(const char *label, CFTypeRef o) {
    static char key;
    id weak = nil;
    int before = deallocated;
    @autoreleasepool {
        id value = [Watched new];
        objc_setAssociatedObject((id)o, &key, value, OBJC_ASSOCIATION_RETAIN);
        [value release];
        objc_initWeak(&weak, (id)o);
        id strong = objc_loadWeakRetained(&weak);
        printf("%s weak while alive: %d\n", label, strong == (id)o);
        [strong release];
        CFRelease(o);
    }
    id after = objc_loadWeakRetained(&weak);
    printf("%s weak after release: %d, associated object freed: %d\n", label, after == nil, deallocated - before);
    objc_destroyWeak(&weak);
}

// NSUserDefaults' volatile domains: the command line (run again with arguments, in a child) and the two lazy ones
static int arguments(void) {
    NSDictionary *a = [[NSUserDefaults standardUserDefaults] volatileDomainForName:NSArgumentDomain];
    for (NSString *key in [[a allKeys] sortedArrayUsingSelector:@selector(compare:)])
        printf("argument [%s] %s\n", [key UTF8String], [[[a[key] description] stringByReplacingOccurrencesOfString:@"\n" withString:@" "] UTF8String]);
    return 0;
}
extern char **environ;

int main(int argc, char **argv) {
    if (argc > 1) @autoreleasepool { return arguments(); }
    char *child[] = {argv[0], "-a", "1", "-b", "(x, y)", "-c", "<true/>", "-d", "-e", "foo", "-l", "(bad", "plain", "-m", "3", "--o", "5", "-", "6", "-p", "-1", "-y", "z", "-y", "w", "-t", NULL};
    pid_t pid;
    fflush(stdout);
    if (!posix_spawn(&pid, argv[0], NULL, NULL, child, environ)) waitpid(pid, NULL, 0);
    alarm(60);
    setvbuf(stdout, NULL, _IONBF, 0);
    Dl_info info;
    if (dladdr((void *)CFRetain, &info)) fprintf(stderr, "CoreFoundation in use: %s\n", info.dli_fname);
    CFRunLoopGetRunOptions_ = dlsym(RTLD_DEFAULT, "CFRunLoopGetRunOptions");
    CFRunLoopRunInModeWithOptions_ = dlsym(RTLD_DEFAULT, "CFRunLoopRunInModeWithOptions");
    @autoreleasepool {
        printf("outside options: %lu\n", CFRunLoopGetRunOptions_() & 3);
        addTimer("RunInMode");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        for (unsigned long o = 0; o < 4; o++) {
            addTimer("RunInModeWithOptions");
            CFRunLoopRunInModeWithOptions_(kCFRunLoopDefaultMode, 0.05, o);
        }

        NSRunLoop *loop = [NSRunLoop currentRunLoop];
        printf("run loop: %d %d %d\n", [loop getCFRunLoop] == CFRunLoopGetCurrent(), loop == [NSRunLoop currentRunLoop], loop == [NSRunLoop mainRunLoop]);
        printf("run loop size: %zu\n", class_getInstanceSize([NSRunLoop class]));

        Items *items = [Items new];
        printf("array: %ld %s\n", CFArrayGetCount((CFArrayRef)items), [(id)CFArrayGetValueAtIndex((CFArrayRef)items, 1) UTF8String]);

        CFAttributedStringRef text = (CFAttributedStringRef)[Text new];
        CFAttributedStringRef copy = CFAttributedStringCreateCopy(NULL, text);
        CFAttributedStringRef part = CFAttributedStringCreateWithSubstring(NULL, text, CFRangeMake(6, 5));
        CFMutableAttributedStringRef mutable = CFAttributedStringCreateMutableCopy(NULL, 0, text);
        CFAttributedStringRef all[] = { copy, part, mutable };
        for (int i = 0; i < 3; i++)
            printf("attributed %d: %s %s\n", i, [(NSString *)CFAttributedStringGetString(all[i]) UTF8String],
                [[(NSDictionary *)CFAttributedStringGetAttributes(all[i], 0, NULL) objectForKey:@"key"] UTF8String]);

        weakTo("array", CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks));
        weakTo("string", CFStringCreateMutable(NULL, 0));
        weakTo("uuid", CFUUIDCreate(NULL));

        @autoreleasepool { [[Stand make] autorelease]; }
        printf("proxy autorelease: done\n");

        NSCache *cache = [NSCache new];
        ((void (*)(id, SEL, NSUInteger))objc_msgSend)(cache, sel_registerName("setMinimumObjectCount:"), 5);
        printf("cache: %lu\n", ((NSUInteger (*)(id, SEL))objc_msgSend)(cache, sel_registerName("minimumObjectCount")));

        id date = ((id (*)(id, SEL, id))objc_msgSend)([NSDate class], sel_registerName("dateWithString:"), @"2020-03-04 05:06:07 +0200");
        printf("date: %.0f\n", [date timeIntervalSince1970]);
        NSLocale *us = [NSLocale localeWithLocaleIdentifier:@"en_US"];
        printf("locale: %d %d %d\n", CFEqual((CFTypeRef)us, (CFTypeRef)[NSLocale localeWithLocaleIdentifier:@"en_US"]),
            CFEqual((CFTypeRef)us, (CFTypeRef)[NSLocale localeWithLocaleIdentifier:@"fr_FR"]),
            CFEqual((CFTypeRef)[NSLocale autoupdatingCurrentLocale], (CFTypeRef)[NSLocale autoupdatingCurrentLocale]));
        CFMutableDictionaryRef dict = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CFDictionarySetValue(dict, CFSTR("a"), CFSTR("b"));
        const void *found;
        printf("NULL key: %d %d %d\n", CFDictionaryGetValue(dict, NULL) == NULL, CFDictionaryContainsKey(dict, NULL), CFDictionaryGetValueIfPresent(dict, NULL, &found));
        // a .loctable: how Apple's frameworks carry their localized strings
        NSString *dir = [NSTemporaryDirectory() stringByAppendingPathComponent:[NSString stringWithFormat:@"spi10-%d.bundle", getpid()]];
        NSString *resources = [dir stringByAppendingPathComponent:@"Contents/Resources"];
        [[NSFileManager defaultManager] createDirectoryAtPath:resources withIntermediateDirectories:YES attributes:nil error:NULL];
        [@{ @"en" : @{ @"key" : @"value in English" }, @"fr" : @{ @"key" : @"valeur" }, @"LocProvenance" : @{} }
            writeToFile:[resources stringByAppendingPathComponent:@"Words.loctable"] atomically:NO];
        CFURLRef url = (CFURLRef)[NSURL fileURLWithPath:dir];
        CFBundleRef bundle = CFBundleCreate(NULL, url);
        CFStringRef a = CFBundleCopyLocalizedString(bundle, CFSTR("key"), CFSTR("none"), CFSTR("Words"));
        CFStringRef b = CFBundleCopyLocalizedString(bundle, CFSTR("absent"), CFSTR("none"), CFSTR("Words"));
        printf("loctable: %s, %s\n", [(NSString *)a UTF8String], [(NSString *)b UTF8String]);
        // InfoPlist.loctable localizes the Info.plist (the document type names of TextEdit)
        [@{ @"en" : @{ @"TypeKey" : @"Rich Text" } } writeToFile:[resources stringByAppendingPathComponent:@"InfoPlist.loctable"] atomically:NO];
        CFBundleRef second = CFBundleCreate(NULL, (CFURLRef)[NSURL fileURLWithPath:[dir stringByAppendingPathComponent:@""]]);
        printf("InfoPlist.loctable: %s\n", [[(id)CFBundleGetValueForInfoDictionaryKey(second, CFSTR("TypeKey")) description] UTF8String]);
        [[NSFileManager defaultManager] removeItemAtPath:dir error:NULL];
        // the block that NSXPCConnection makes for a reply: the caller owns it, one release frees it
        void *(*forward)(const char *, void (^)(NSInvocation *)) = dlsym(RTLD_DEFAULT, "__NSMakeSpecialForwardingCaptureBlock");
        int freed = deallocated;
        id reply;
        @autoreleasepool {
            reply = (id)forward("v@?i", ^(NSInvocation *invocation) {});
            static char mark;
            id watched = [Watched new];
            objc_setAssociatedObject(reply, &mark, watched, OBJC_ASSOCIATION_RETAIN);
            [watched release];
        }
        printf("reply block after the pool: %d", deallocated - freed);
        [reply release];
        printf(", after release: %d\n", deallocated - freed);
        // a system framework whose executable is only in the dyld shared cache
        CFBundleRef cached = CFBundleCreate(NULL, (CFURLRef)[NSURL fileURLWithPath:@"/System/Library/Frameworks/Security.framework"]);
        CFURLRef executable = CFBundleCopyExecutableURL(cached);
        printf("cached framework: %d %d\n", executable != NULL, CFBundleLoadExecutable(cached));
        // a CFDictionary without key callbacks holds numbers as keys (AppKit's drag manager): enumerating it must not retain them
        CFMutableDictionaryRef raw = CFDictionaryCreateMutable(NULL, 0, NULL, &kCFTypeDictionaryValueCallBacks);
        CFDictionarySetValue(raw, (const void *)5, CFSTR("five"));
        [(NSDictionary *)raw enumerateKeysAndObjectsUsingBlock:^(id key, id value, BOOL *stop) { printf("raw key: %lu %s\n", (unsigned long)key, [value UTF8String]); }];
        NSUInteger numbers = 0;
        for (id key in (NSDictionary *)raw) numbers += (NSUInteger)key;
        printf("raw keys: %lu\n", (unsigned long)numbers);
        CFRelease(raw);
        NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
        printf("unknown domain: %d\n", [defaults volatileDomainForName:@"nothing"] != nil);
        printf("argument domain: %d %d\n", [defaults volatileDomainForName:NSArgumentDomain] != nil, [[defaults volatileDomainNames] containsObject:NSArgumentDomain]);
        printf("registration domain: %d %d\n", [defaults volatileDomainForName:NSRegistrationDomain] != nil, [[defaults volatileDomainNames] containsObject:NSRegistrationDomain]);
        // Foundation's NSMachPort counts its owners through methods of CoreFoundation
        @autoreleasepool {
            NSMachPort *port = [[NSMachPort alloc] init];
            [port retain];
            printf("mach port: %lu", (unsigned long)[port retainCount]);
            [port release];
            printf(" %lu %d\n", (unsigned long)[port retainCount], [port isValid]);
            [port release];
            CFMachPortRef native = CFMachPortCreate(NULL, NULL, NULL, NULL);
            printf("CFMachPort: %s %d", object_getClassName((id)native), [(NSMachPort *)native isValid]);
            [(id)native retain];
            printf(" %ld\n", (long)CFGetRetainCount(native));
            [(id)native release];
            CFRelease(native);
        }
        // a CF attributed string has Foundation's methods (TextEdit enumerates the text it saves)
        CFAttributedStringRef bridged = CFAttributedStringCreate(NULL, CFSTR("text"), (CFDictionaryRef)@{@"k": @"v"});
        [(NSAttributedString *)bridged enumerateAttributesInRange:NSMakeRange(0, 4) options:0 usingBlock:^(NSDictionary *a, NSRange r, BOOL *stop) {
            printf("run: %lu %lu %s\n", (unsigned long)r.location, (unsigned long)r.length, [a[@"k"] UTF8String]); }];
        printf("attributed: %d %d\n", [(id)bridged isKindOfClass:[NSAttributedString class]], [(id)bridged isEqual:[[NSAttributedString alloc] initWithString:@"text" attributes:@{@"k": @"v"}]]);
        CFRelease(bridged);
        NSMutableCharacterSet *set = [[NSCharacterSet decimalDigitCharacterSet] mutableCopy];
        printf("character set: %d %d\n", [set characterIsMember:'7'], [set isSupersetOfSet:[NSCharacterSet characterSetWithCharactersInString:@"123"]]);
    }
    return 0;
}
