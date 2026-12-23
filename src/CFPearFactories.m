// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The class factory methods of the collection classes, which Apple's CoreFoundation defines and programs call (`defaults` calls
// +[NSMutableArray array] first).  They make the CF collections of this library (toll free).  Not done: a subclass outside this library
// that expects an instance of itself gets the CF one.
#include <CoreFoundation/CoreFoundation.h>
#include <stdarg.h>
#include <stdlib.h>

extern id objc_autorelease(id obj);

@interface NSObject
@end
@interface NSArray : NSObject
@end
@interface NSMutableArray : NSArray
@end
@interface NSDictionary : NSObject
@end
@interface NSMutableDictionary : NSDictionary
@end
@interface NSSet : NSObject
@end
@interface NSMutableSet : NSSet
@end

#define AUTO(x) ((id)objc_autorelease((id)(x)))

static id array(const void **objects, CFIndex n) { return AUTO(CFArrayCreate(NULL, objects, n, &kCFTypeArrayCallBacks)); }
static id mutableArray(const void **objects, CFIndex n, CFIndex capacity) {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (CFIndex i = 0; i < n; i++) CFArrayAppendValue(a, objects[i]);
    return AUTO(a);
}
static id dictionary(const void **keys, const void **values, CFIndex n, Boolean mutable) {
    CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFCopyStringDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    for (CFIndex i = 0; i < n; i++) CFDictionarySetValue(d, keys[i], values[i]);
    if (mutable) return AUTO(d);
    CFDictionaryRef copy = CFDictionaryCreateCopy(NULL, d);
    CFRelease(d);
    return AUTO(copy);
}
static id set(const void **objects, CFIndex n, Boolean mutable) {
    CFMutableSetRef s = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
    for (CFIndex i = 0; i < n; i++) CFSetAddValue(s, objects[i]);
    if (mutable) return AUTO(s);
    CFSetRef copy = CFSetCreateCopy(NULL, s);
    CFRelease(s);
    return AUTO(copy);
}

// the objects of a nil terminated argument list
#define LIST(first, make) \
    CFIndex n = 0, capacity = 16; \
    const void **list = (const void **)malloc(capacity * sizeof(void *)); \
    va_list args; \
    va_start(args, first); \
    for (id o = first; o; o = va_arg(args, id)) { \
        if (n == capacity) list = (const void **)realloc(list, (capacity *= 2) * sizeof(void *)); \
        list[n++] = o; \
    } \
    va_end(args); \
    id result = make; \
    free(list); \
    return result;

@implementation NSArray (PearFactories)
+ (id)array { return array(NULL, 0); }
+ (id)arrayWithObject:(id)o { const void *v = o; return array(&v, 1); }
+ (id)arrayWithObjects:(const id *)objects count:(unsigned long)n { return array((const void **)objects, n); }
+ (id)arrayWithObjects:(id)first, ... { LIST(first, array(list, n)) }
+ (id)arrayWithArray:(id)a { return AUTO(CFArrayCreateCopy(NULL, (CFArrayRef)a)); }
@end

@implementation NSMutableArray (PearFactories)
+ (id)array { return mutableArray(NULL, 0, 0); }
+ (id)arrayWithCapacity:(unsigned long)n { return mutableArray(NULL, 0, n); }
+ (id)arrayWithObject:(id)o { const void *v = o; return mutableArray(&v, 1, 0); }
+ (id)arrayWithObjects:(const id *)objects count:(unsigned long)n { return mutableArray((const void **)objects, n, 0); }
+ (id)arrayWithObjects:(id)first, ... { LIST(first, mutableArray(list, n, 0)) }
+ (id)arrayWithArray:(id)a { return AUTO(CFArrayCreateMutableCopy(NULL, 0, (CFArrayRef)a)); }
@end

@implementation NSDictionary (PearFactories)
+ (id)dictionary { return dictionary(NULL, NULL, 0, false); }
+ (id)dictionaryWithObject:(id)o forKey:(id)k { const void *v = o, *key = k; return dictionary(&key, &v, 1, false); }
+ (id)dictionaryWithObjects:(const id *)objects forKeys:(const id *)keys count:(unsigned long)n { return dictionary((const void **)keys, (const void **)objects, n, false); }
+ (id)dictionaryWithDictionary:(id)d { return AUTO(CFDictionaryCreateCopy(NULL, (CFDictionaryRef)d)); }
@end

@implementation NSMutableDictionary (PearFactories)
+ (id)dictionary { return dictionary(NULL, NULL, 0, true); }
+ (id)dictionaryWithCapacity:(unsigned long)n { return dictionary(NULL, NULL, 0, true); }
+ (id)dictionaryWithObject:(id)o forKey:(id)k { const void *v = o, *key = k; return dictionary(&key, &v, 1, true); }
+ (id)dictionaryWithObjects:(const id *)objects forKeys:(const id *)keys count:(unsigned long)n { return dictionary((const void **)keys, (const void **)objects, n, true); }
+ (id)dictionaryWithDictionary:(id)d { return AUTO(CFDictionaryCreateMutableCopy(NULL, 0, (CFDictionaryRef)d)); }
@end

@implementation NSSet (PearFactories)
+ (id)set { return set(NULL, 0, false); }
+ (id)setWithObject:(id)o { const void *v = o; return set(&v, 1, false); }
+ (id)setWithObjects:(const id *)objects count:(unsigned long)n { return set((const void **)objects, n, false); }
+ (id)setWithObjects:(id)first, ... { LIST(first, set(list, n, false)) }
+ (id)setWithSet:(id)s { return AUTO(CFSetCreateCopy(NULL, (CFSetRef)s)); }
@end

@implementation NSMutableSet (PearFactories)
+ (id)set { return set(NULL, 0, true); }
+ (id)setWithCapacity:(unsigned long)n { return set(NULL, 0, true); }
+ (id)setWithObject:(id)o { const void *v = o; return set(&v, 1, true); }
+ (id)setWithObjects:(const id *)objects count:(unsigned long)n { return set((const void **)objects, n, true); }
+ (id)setWithSet:(id)s { return AUTO(CFSetCreateMutableCopy(NULL, 0, (CFSetRef)s)); }
@end
