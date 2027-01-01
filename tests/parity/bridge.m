// SPDX-License-Identifier: BSD-2-Clause
// _CFRuntimeBridgeClasses: the instances of a CF type are objects of the named class.  Same output with Apple's CoreFoundation and ours.
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <dlfcn.h>
#include <stdio.h>
#include <unistd.h>

typedef struct {
    CFIndex version;
    const char *className;
    void (*init)(CFTypeRef);
    CFTypeRef (*copy)(CFAllocatorRef, CFTypeRef);
    void (*finalize)(CFTypeRef);
    Boolean (*equal)(CFTypeRef, CFTypeRef);
    CFHashCode (*hash)(CFTypeRef);
    CFStringRef (*copyFormattingDesc)(CFTypeRef, CFDictionaryRef);
    CFStringRef (*copyDebugDesc)(CFTypeRef);
    void (*reclaim)(int, CFTypeRef);
    uint32_t (*refcount)(intptr_t, CFTypeRef);
    uintptr_t requiredAlignment;
} RuntimeClass;
extern CFTypeID _CFRuntimeRegisterClass(const RuntimeClass *);
extern CFTypeRef _CFRuntimeCreateInstance(CFAllocatorRef, CFTypeID, CFIndex, unsigned char *);
extern void _CFRuntimeBridgeClasses(CFTypeID, const char *);
extern id objc_retain(id);
extern void objc_release(id);

static int finalized;
static void finalize(CFTypeRef o) { finalized++; }
static const RuntimeClass one = { 0, "PearOne", NULL, NULL, finalize }, two = { 0, "PearTwo", NULL, NULL, finalize };

@interface PearRoot : NSObject
- (int)answer;
@end
@implementation PearRoot
- (id)retain { return (id)CFRetain(self); }
- (oneway void)release { CFRelease(self); }
- (NSUInteger)retainCount { return CFGetRetainCount(self); }
- (void)dealloc { if (0) [super dealloc]; }
- (int)answer { return 42; }
@end

int main(void) {
    alarm(60);
    setvbuf(stdout, NULL, _IONBF, 0);
    Dl_info info;
    if (dladdr((void *)CFRetain, &info)) fprintf(stderr, "CoreFoundation in use: %s\n", info.dli_fname);

    CFTypeID a = _CFRuntimeRegisterClass(&one), b = _CFRuntimeRegisterClass(&two);
    CFTypeRef before = _CFRuntimeCreateInstance(NULL, a, 8, NULL);
    printf("unbridged: %s\n", object_getClassName((id)before));
    CFRelease(before);
    printf("finalized: %d\n", finalized);

    // a class that is loaded
    _CFRuntimeBridgeClasses(a, "PearRoot");
    CFTypeRef o = _CFRuntimeCreateInstance(NULL, a, 8, NULL);
    printf("bridged: %s %d\n", object_getClassName((id)o), object_getClass((id)o) == [PearRoot class]);
    printf("same type: %d, message: %d\n", CFGetTypeID(o) == a, [(PearRoot *)o answer]);
    objc_retain((id)o);
    CFRetain(o);
    printf("retain count: %ld %lu\n", CFGetRetainCount(o), (unsigned long)[(id)o retainCount]);
    objc_release((id)o);
    CFRelease(o);
    CFRelease(o);
    printf("finalized: %d\n", finalized);

    // a class that no image has yet: the future class of that name
    _CFRuntimeBridgeClasses(b, "PearLater");
    CFTypeRef p = _CFRuntimeCreateInstance(NULL, b, 8, NULL);
    printf("future: %s, visible: %d\n", class_getName(object_getClass((id)p)), objc_lookUpClass("PearLater") != Nil);
    printf("same type: %d\n", CFGetTypeID(p) == b);
    // the class of a date, whatever it is, makes dates (Foundation's methods go through it)
    CFDateRef date = CFDateCreate(NULL, 1000);
    CFDateRef made = (CFDateRef)[[object_getClass((id)date) alloc] initWithTimeIntervalSinceReferenceDate:4725.0];
    printf("date of a date's class: %.1f\n", CFDateGetAbsoluteTime(made));
    return 0;
}
