// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// Classes that macOS 26's CoreFoundation defines (their class symbols are exported by it) and that the open sources lack.  Foundation and about
// forty other images of the system bind these symbols or subclass them (CoreData's _PFFetchedResultOrderedSetWrapper : NSOrderedSet, SFMachPort :
// NSMachPort ...); without the class the Objective-C runtime stops the process at load ("Superclass of X ... is set to 0xbad4007").
// Source of the shapes: the Objective-C metadata of Apple's CoreFoundation (names, superclass, instance variables in order, method names).
// What is here: the classes with that layout, and the methods whose behaviour is certain.  NOT done (an unrecognized selector, never an invented
// answer): NSBlock debugDescription, NSFileSecurity coding, NSConstantData (the compiler's constant object),
// __NSFastEnumerationEnumerator.  See docs development/COREFOUNDATION.md.
#import <objc/NSObject.h>
#include <os/lock.h>
#include <dispatch/dispatch.h>
#include <pthread/qos.h>
#include <stdint.h>
#include <objc/runtime.h>
#include "CFBase.h"
#include "CFString.h"
#include "CFURL.h"
#include "CFPreferences.h"

@interface NSData : NSObject @end
@interface NSDate : NSObject @end
@interface NSString : NSObject @end
@interface NSEnumerator : NSObject @end
@interface NSInvocation : NSObject @end

extern void *_Block_copy(const void *);



__attribute__((visibility("default"))) @interface NSConstantData : NSData { @public unsigned long _length; const void *_bytes; } @end
@implementation NSConstantData @end

__attribute__((visibility("default"))) @interface NSConstantDate : NSDate { @public double _ti; } @end
@implementation NSConstantDate
// the constant objects: distantPast and distantFuture (CFPearTagged.m)
- (double)timeIntervalSinceReferenceDate { return _ti; }
- (id)retain { return self; }
- (oneway void)release {}
- (id)autorelease { return self; }
- (NSUInteger)retainCount { return NSUIntegerMax; }
- (id)copyWithZone:(void *)zone { return self; }
- (Class)classForCoder { return objc_getClass("NSDate"); }
@end

__attribute__((visibility("default"))) @interface __NSFastEnumerationEnumerator : NSEnumerator {
    @public
    id _obj; id _origObj; unsigned long _index, _count, _mut; id _objects[16];
    struct { unsigned long state; id *itemsPtr; unsigned long *mutationsPtr; unsigned long extra[5]; } _state;
} @end
@implementation __NSFastEnumerationEnumerator @end

__attribute__((visibility("default"))) @interface NSFileSecurity : NSObject @end
@implementation NSFileSecurity @end

__attribute__((visibility("default"))) @interface NSBlockInvocation : NSInvocation @end
@implementation NSBlockInvocation @end

// the superclass of every block class: -copy is Block_copy, -invoke calls the block
__attribute__((visibility("default"))) @interface NSBlock : NSObject @end
@implementation NSBlock
- (id)copy { return (id)_Block_copy(self); }
- (id)copyWithZone:(void *)zone { return (id)_Block_copy(self); }
- (void)invoke { ((void (^)(void))self)(); }
// Apple's: on a global queue of the caller's quality of service, 2 ns at least (decompiled, macOS 26.7.2)
- (void)performAfterDelay:(double)seconds {
    double ns = seconds * 1000.0 * 1000.0 * 1000.0;
    uint64_t delta = ns > 2 ? (ns < 0x1p63 ? (uint64_t)ns : UINT64_MAX >> 1) : 2;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)delta), dispatch_get_global_queue(qos_class_self(), 0), (void (^)(void))self);
}
@end

// The runtime's block classes go under NSBlock, as Apple's ___CFMakeNSBlockClasses does at start (decompiled: class_setSuperclass for
// classes that exist, else the class is built in libclosure's array of that name; -copy and -invoke of a block come from NSBlock then).  In a
// root with no shared cache none of them exists: the arrays are zero, and any message to a block crashed.
extern Class class_setSuperclass(Class cls, Class superclass);
extern Class objc_initializeClassPair(Class superclass, const char *name, Class cls, Class metacls);
extern void objc_registerClassPair(Class cls);
extern BOOL class_addMethod(Class cls, SEL name, void (*imp)(void), const char *types);
extern void _Block_release(const void *);
extern BOOL _Block_tryRetain(const void *), _Block_isDeallocating(const void *);
extern void *_NSConcreteStackBlock[], *_NSConcreteMallocBlock[], *_NSConcreteAutoBlock[], *_NSConcreteFinalizingBlock[], *_NSConcreteGlobalBlock[], *_NSConcreteWeakBlockVariable[];

// reference counting of blocks is libclosure's, not the runtime's: a heap block counts, the other kinds live as long as they live
static id blockRetain(id self, SEL _cmd) { return (id)_Block_copy(self); }
static void blockRelease(id self, SEL _cmd) { _Block_release(self); }
static BOOL blockTryRetain(id self, SEL _cmd) { return _Block_tryRetain(self); }
static BOOL blockDeallocating(id self, SEL _cmd) { return _Block_isDeallocating(self); }
static id foreverRetain(id self, SEL _cmd) { return self; }
static void foreverRelease(id self, SEL _cmd) {}
static BOOL foreverTryRetain(id self, SEL _cmd) { return 1; }
static BOOL foreverDeallocating(id self, SEL _cmd) { return 0; }
static unsigned long blockRetainCount(id self, SEL _cmd) { return 1; }

// libclosure's hooks into the Objective-C runtime, as Apple's __CFMakeNSBlockClasses sets them: without the destructor a freed block keeps
// its associated objects and weak references
extern void _Block_use_RR2(const void *callbacks);
extern id objc_retain(id);
extern void *objc_destructInstance(id);
extern void objc_release(id);
static const struct { unsigned long size; void *retain, *release, *destructInstance; } blockCallbacks = {
    sizeof blockCallbacks, (void *)objc_retain, (void *)objc_release, (void *)objc_destructInstance };

__attribute__((constructor)) static void __CFPearMakeBlockClasses(void) {
    _Block_use_RR2(&blockCallbacks);
    static void *meta[6][32];
    static const struct { const char *name; void **isa; BOOL counted; } classes[6] = {
        { "__NSStackBlock__", _NSConcreteStackBlock, 0 }, { "__NSMallocBlock__", _NSConcreteMallocBlock, 1 },
        { "__NSAutoBlock__", _NSConcreteAutoBlock, 0 }, { "__NSFinalizingBlock__", _NSConcreteFinalizingBlock, 0 },
        { "__NSGlobalBlock__", _NSConcreteGlobalBlock, 0 }, { "__NSBlockVariable__", _NSConcreteWeakBlockVariable, 0 } };
    for (unsigned i = 0; i < 6; i++) {
        Class c = objc_lookUpClass(classes[i].name);
        if (c) {
            if (c != [NSBlock class]) class_setSuperclass(c, [NSBlock class]);
            continue;
        }
        c = objc_initializeClassPair([NSBlock class], classes[i].name, (Class)(void *)classes[i].isa, (Class)(void *)meta[i]);
        if (!c) continue;
        BOOL counted = classes[i].counted;
        class_addMethod(c, sel_registerName("retain"), (void (*)(void))(counted ? blockRetain : foreverRetain), "@@:");
        class_addMethod(c, sel_registerName("release"), (void (*)(void))(counted ? blockRelease : foreverRelease), "v@:");
        class_addMethod(c, sel_registerName("retainCount"), (void (*)(void))blockRetainCount, "Q@:");
        class_addMethod(c, sel_registerName("_tryRetain"), (void (*)(void))(counted ? blockTryRetain : foreverTryRetain), "B@:");
        class_addMethod(c, sel_registerName("_isDeallocating"), (void (*)(void))(counted ? blockDeallocating : foreverDeallocating), "B@:");
        objc_registerClassPair(c);
    }
}

#ifdef PEAR_APPLE_FOUNDATION
extern id objc_msgSend(id, SEL, ...);
extern unsigned long CFMachPortGetTypeID(void);
extern void _CFRuntimeBridgeTypeToClass(unsigned long, const void *);
// -[NSMachPort retain] and release are Foundation's, their counting is here: a category of Apple's CoreFoundation on Foundation's class.
// The count is the word at offset 40 of the object (0 means one owner, -1 never freed); bodies as in macOS 26.7.2 (read with Zword)
static void machPortRetain(id self, SEL _cmd, os_unfair_lock_t lock) {
    long *count = (long *)(void *)self + 5;
    os_unfair_lock_lock(lock);
    if (*count != -1) (*count)++;
    os_unfair_lock_unlock(lock);
}
static void machPortRelease(id self, SEL _cmd, os_unfair_lock_t lock, void (^last)(void)) {
    long *count = (long *)(void *)self + 5;
    os_unfair_lock_lock(lock);
    long n = *count;
    if (n == 0) {
        os_unfair_lock_unlock(lock);
        last();
        os_unfair_lock_lock(lock);
        n = *count;
    }
    if (n != 0 && n != -1) {
        *count = n - 1;
        os_unfair_lock_unlock(lock);
        return;
    }
    os_unfair_lock_unlock(lock);
    if (n == 0) ((void (*)(id, SEL))objc_msgSend)(self, sel_registerName("dealloc"));
}
__attribute__((constructor)) static void __CFPearMachPortCounting(void) {
    Class port = objc_lookUpClass("NSMachPort");
    if (!port) return;
    _CFRuntimeBridgeTypeToClass(CFMachPortGetTypeID(), port);	// every CFMachPort is an NSMachPort, as on a Mac
    class_addMethod(port, sel_registerName("_increaseRetainCountWithLock:"), (void (*)(void))machPortRetain, "v24@0:8^{os_unfair_lock_s=I}16");
    class_addMethod(port, sel_registerName("_decreaseRetainCountAndMaybeDeallocWithLock:andPerformWhenZero:"), (void (*)(void))machPortRelease, "v32@0:8^{os_unfair_lock_s=I}16@?24");
}

// NSMutableAttributedString is Foundation's class, so CoreFoundation cannot name it at link time; on a Mac it is the superclass of the
// bridged one, and Foundation's methods (enumerateAttributesInRange:options:usingBlock: ...) are inherited from there
__attribute__((constructor)) static void __CFPearBridgeAttributedString(void) {
    Class bridged = objc_lookUpClass("__NSCFAttributedString"), abstract = objc_lookUpClass("NSMutableAttributedString");
    if (bridged && abstract) class_setSuperclass(bridged, abstract);
}
#endif

// NSUserDefaults: the part CoreFoundation owns (the rest is Foundation's categories).  Layout and bodies from Apple's CoreFoundation, macOS 26.7.2
// (rea/Ghidra: -[NSUserDefaults _setContainer:] 0x7ff802ef569c, _setIdentifier: 0x7ff802ef56e6, _identifier, _container, _observingCFPreferences, _kvo,
// _setKVO:, volatileDomainNames = objc_getProperty(self, _cmd, 0x20, atomic)).  A nil identifier is stored as the 32-character string at 0x7ff84031d878,
// which is kCFPreferencesCurrentApplication.
extern id objc_getProperty(id, SEL, long, BOOL);

__attribute__((visibility("default")))
@interface NSUserDefaults : NSObject {
    @public
    id _kvo_;
    CFStringRef _identifier_;
    CFStringRef _container_;
    id _volatileDomainNames;
}
- (void)_setIdentifier:(CFStringRef)identifier;
- (CFStringRef)_identifier;
- (void)_setContainer:(CFURLRef)container;
- (CFStringRef)_container;
- (BOOL)_observingCFPreferences;
- (id)_kvo;
- (void)_setKVO:(id)kvo;
- (id)volatileDomainNames;
@end

@implementation NSUserDefaults
- (void)_setIdentifier:(CFStringRef)identifier {
    if (_identifier_) CFRelease(_identifier_);
    _identifier_ = CFStringCreateCopy(kCFAllocatorSystemDefault, identifier ? identifier : kCFPreferencesCurrentApplication);
}
- (CFStringRef)_identifier { return _identifier_; }
- (void)_setContainer:(CFURLRef)container {
    if (!container) {
        if (!_container_) return;
        CFRelease(_container_);
        _container_ = NULL;
        return;
    }
    if (_container_) CFRelease(_container_);
    _container_ = CFURLCopyFileSystemPath(container, kCFURLPOSIXPathStyle);
}
- (CFStringRef)_container { return _container_; }
- (BOOL)_observingCFPreferences { return _kvo_ != nil; }
- (id)_kvo { return _kvo_; }
- (void)_setKVO:(id)kvo { _kvo_ = kvo; }
- (id)volatileDomainNames { return objc_getProperty(self, _cmd, 0x20, YES); }
@end
