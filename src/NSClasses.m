// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause
//
// Reconstructed from the published binary.
// CoreFoundation.

#import "NSBase.h"
#include "CFAttributedString.h"

// The info word of a Core Foundation object (the second word): the lowest bits tell mutable from immutable collections and strings.
#define REEF_INFO(object) (__c11_atomic_load((_Atomic(unsigned long) *)((char *)(object) + 8), __ATOMIC_RELAXED))

@class NSDictionary, NSString, CacheEntry, ReefFrame, ReefSignature;

extern long reefCall_CFArrayGetCount(long) __asm__("_CFArrayGetCount");
extern long reefCall_CFArrayGetTypeID(void) __asm__("_CFArrayGetTypeID");
extern long reefCall_CFAttributedStringBeginEditing(long) __asm__("_CFAttributedStringBeginEditing");
extern long reefCall_CFAttributedStringEndEditing(long) __asm__("_CFAttributedStringEndEditing");
extern long reefCall_CFAttributedStringGetLength(long) __asm__("_CFAttributedStringGetLength");
extern long reefCall_CFAttributedStringGetString(long) __asm__("_CFAttributedStringGetString");
extern long reefCall_CFCalendarGetTypeID(void) __asm__("_CFCalendarGetTypeID");
extern long reefCall_CFCharacterSetAddCharactersInString(long, long) __asm__("_CFCharacterSetAddCharactersInString");
extern long reefCall_CFCharacterSetGetTypeID(void) __asm__("_CFCharacterSetGetTypeID");
extern long reefCall_CFCharacterSetIntersect(long, long) __asm__("_CFCharacterSetIntersect");
extern long reefCall_CFCharacterSetInvert(long) __asm__("_CFCharacterSetInvert");
extern long reefCall_CFCharacterSetRemoveCharactersInString(long, long) __asm__("_CFCharacterSetRemoveCharactersInString");
extern long reefCall_CFCharacterSetUnion(long, long) __asm__("_CFCharacterSetUnion");
extern long reefCall_CFDataAppendBytes(long, long, long) __asm__("_CFDataAppendBytes");
extern long reefCall_CFDataGetBytePtr(long) __asm__("_CFDataGetBytePtr");
extern long reefCall_CFDataGetLength(long) __asm__("_CFDataGetLength");
extern long reefCall_CFDataGetMutableBytePtr(long) __asm__("_CFDataGetMutableBytePtr");
extern long reefCall_CFDataGetTypeID(void) __asm__("_CFDataGetTypeID");
extern long reefCall_CFDataIncreaseLength(long, long) __asm__("_CFDataIncreaseLength");
extern long reefCall_CFDataSetLength(long, long) __asm__("_CFDataSetLength");
extern long reefCall_CFDateGetTypeID(void) __asm__("_CFDateGetTypeID");
extern long reefCall_CFDictionaryGetCount(long) __asm__("_CFDictionaryGetCount");
extern long reefCall_CFDictionaryGetCountOfKey(long, long) __asm__("_CFDictionaryGetCountOfKey");
extern long reefCall_CFDictionaryGetCountOfValue(long, long) __asm__("_CFDictionaryGetCountOfValue");
extern long reefCall_CFDictionaryGetKeysAndValues(long, long, long) __asm__("_CFDictionaryGetKeysAndValues");
extern long reefCall_CFDictionaryGetTypeID(void) __asm__("_CFDictionaryGetTypeID");
extern long reefCall_CFErrorGetCode(long) __asm__("_CFErrorGetCode");
extern long reefCall_CFErrorGetDomain(long) __asm__("_CFErrorGetDomain");
extern long reefCall_CFErrorGetTypeID(void) __asm__("_CFErrorGetTypeID");
extern long reefCall_CFGetRetainCount(long) __asm__("_CFGetRetainCount");
extern long reefCall_CFGetTypeID(long) __asm__("_CFGetTypeID");
extern long reefCall_CFHash(long) __asm__("_CFHash");
extern long reefCall_CFLocaleGetIdentifier(long) __asm__("_CFLocaleGetIdentifier");
extern long reefCall_CFLocaleGetTypeID(void) __asm__("_CFLocaleGetTypeID");
extern long reefCall_CFLocaleGetValue(long, long) __asm__("_CFLocaleGetValue");
extern long reefCall_CFNumberCompare(long, long, long) __asm__("_CFNumberCompare");
extern long reefCall_CFNumberGetTypeID(void) __asm__("_CFNumberGetTypeID");
extern long reefCall_CFReadStreamClose(long) __asm__("_CFReadStreamClose");
extern long reefCall_CFReadStreamGetError(long) __asm__("_CFReadStreamGetError");
extern long reefCall_CFReadStreamGetStatus(long) __asm__("_CFReadStreamGetStatus");
extern long reefCall_CFReadStreamGetTypeID(void) __asm__("_CFReadStreamGetTypeID");
extern long reefCall_CFReadStreamOpen(long) __asm__("_CFReadStreamOpen");
extern long reefCall_CFReadStreamRead(long, long, long) __asm__("_CFReadStreamRead");
extern long reefCall_CFRelease(long) __asm__("_CFRelease");
extern long reefCall_CFRetain(long) __asm__("_CFRetain");
extern long reefCall_CFRunLoopTimerGetTypeID(void) __asm__("_CFRunLoopTimerGetTypeID");
extern long reefCall_CFRunLoopTimerInvalidate(long) __asm__("_CFRunLoopTimerInvalidate");
extern long reefCall_CFSetGetCount(long) __asm__("_CFSetGetCount");
extern long reefCall_CFSetGetCountOfValue(long, long) __asm__("_CFSetGetCountOfValue");
extern long reefCall_CFSetGetTypeID(void) __asm__("_CFSetGetTypeID");
extern long reefCall_CFSetGetValues(long, long) __asm__("_CFSetGetValues");
extern long reefCall_CFStringAppend(long, long) __asm__("_CFStringAppend");
extern long reefCall_CFStringGetCharacterAtIndex(long, long) __asm__("_CFStringGetCharacterAtIndex");
extern long reefCall_CFStringGetLength(long) __asm__("_CFStringGetLength");
extern long reefCall_CFStringGetTypeID(void) __asm__("_CFStringGetTypeID");
extern long reefCall_CFStringReplaceAll(long, long) __asm__("_CFStringReplaceAll");
extern long reefCall_CFTimeZoneGetData(long) __asm__("_CFTimeZoneGetData");
extern long reefCall_CFTimeZoneGetName(long) __asm__("_CFTimeZoneGetName");
extern long reefCall_CFTimeZoneGetTypeID(void) __asm__("_CFTimeZoneGetTypeID");
extern long reefCall_CFURLGetBaseURL(long) __asm__("_CFURLGetBaseURL");
extern long reefCall_CFURLGetString(long) __asm__("_CFURLGetString");
extern long reefCall_CFWriteStreamClose(long) __asm__("_CFWriteStreamClose");
extern long reefCall_CFWriteStreamGetError(long) __asm__("_CFWriteStreamGetError");
extern long reefCall_CFWriteStreamGetStatus(long) __asm__("_CFWriteStreamGetStatus");
extern long reefCall_CFWriteStreamGetTypeID(void) __asm__("_CFWriteStreamGetTypeID");
extern long reefCall_CFWriteStreamOpen(long) __asm__("_CFWriteStreamOpen");
extern long reefCall_CFWriteStreamWrite(long, long, long) __asm__("_CFWriteStreamWrite");
extern long reefCall__CFNumberGetType2(long) __asm__("__CFNumberGetType2");
extern long reefCall__CFSetWeaklyReferenced(long) __asm__("__CFSetWeaklyReferenced");
extern long reefCall__CFIsDeallocating(long) __asm__("__CFIsDeallocating");
extern long reefCall__CFTryRetain(long) __asm__("__CFTryRetain");
extern long reefCall_CFEqual(long, long) __asm__("_CFEqual");

static CFStringRef copyFormatDescription(void *object, const void *locale) {
    id description = [(id)object description];
    if (description) return CFStringCreateCopy(kCFAllocatorSystemDefault, (CFStringRef)description);
    return CFSTR("(null)");
}

__attribute__((objc_exception, visibility("default")))
@interface NSException : NSObject
{
    NSString * _name;
    NSString * _reason;
    NSDictionary * _userInfo;
    struct __CFArray * _callStack;
}
+ (id)exceptionWithName:(id)a0 reason:(id)a1 userInfo:(id)a2;
+ (void)raise:(id)a0 format:(id)a1, ...;
+ (void)raise:(id)a0 format:(id)a1 arguments:(void *)a2;
- (id)initWithName:(id)a0 reason:(id)a1 userInfo:(id)a2;
- (void)dealloc;
- (void)raise;
- (id)name;
- (id)reason;
- (id)userInfo;
- (void)_recordCallStack;
- (id)callStackReturnAddresses;
- (id)callStackSymbols;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)description;
@end
extern void __reefRaiseImmutable(id, SEL) __attribute__((noreturn));
extern void __reefRaiseNil(id, SEL, const char *) __attribute__((noreturn));
extern void __reefRaiseIndex(id, SEL, unsigned long, unsigned long) __attribute__((noreturn));
extern unsigned long _CFArrayFastEnumeration(id, NSFastEnumerationState *, id *, unsigned long);
extern unsigned long _CFDictionaryFastEnumeration(id, NSFastEnumerationState *, id *, unsigned long);
extern unsigned long _CFSetFastEnumeration(id, NSFastEnumerationState *, id *, unsigned long);
extern id objc_autorelease(id);
extern id objc_retain(id);
extern void objc_release(id);
#include <stdarg.h>
#include <dlfcn.h>
#include <string.h>
#include <stdlib.h>
#include "ReefForwarding.h"
extern void *_Block_copy(const void *);
extern void _Block_release(const void *);
#include <pthread.h>
extern void *pthread_get_stackaddr_np(pthread_t);
extern void objc_exception_throw(id) __attribute__((noreturn));
extern NSString *const NSInvalidArgumentException;
extern const void *const kCFLocaleIdentifierKey;
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *);
#include <dispatch/dispatch.h>
#include <objc/runtime.h>
@class __NSPlaceholderInputStream, __NSPlaceholderOutputStream;
extern id class_createInstance(Class, unsigned long);
static char delegateKey;

// The client callbacks of the Core Foundation streams: the events go to the delegate of the stream (the stream itself without one).
static void readCallback(CFReadStreamRef stream, CFStreamEventType event, void *info) {
    id delegate = objc_getAssociatedObject((id)stream, &delegateKey);
    if (delegate == nil) delegate = (id)stream;
    if ([delegate respondsToSelector:@selector(stream:handleEvent:)]) [delegate stream:(id)stream handleEvent:event];
}

static void writeCallback(CFWriteStreamRef stream, CFStreamEventType event, void *info) {
    id delegate = objc_getAssociatedObject((id)stream, &delegateKey);
    if (delegate == nil) delegate = (id)stream;
    if ([delegate respondsToSelector:@selector(stream:handleEvent:)]) [delegate stream:(id)stream handleEvent:event];
}
extern CFHashCode _CFHashDouble(double);
extern long _CFNumberGetType2(CFNumberRef);
extern const char *object_getClassName(id);
extern NSString *const NSRangeException;
extern Class objc_lookUpClass(const char *);
extern const char *sel_getName(SEL);
static void reefOutOfBounds(id object, SEL selector) __attribute__((noreturn));
static void reefOutOfBounds(id object, SEL selector) {
    [NSException raise:NSRangeException format:CFSTR("%s %s: Out of bounds"), object_getClassName(object), sel_getName(selector)];
    __builtin_trap();
}


@interface __NSCFType : NSObject
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (id)description;
@end

@implementation __NSCFType
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (id)description
{
    id result = (id)CFCopyDescription((CFTypeRef)self);
    return result ? objc_autorelease(result) : nil;
}

@end

@interface NSEnumerator : NSObject
- (id)nextObject;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
@end

@implementation NSEnumerator
- (id)nextObject
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    if (a0->state == 0) {
        a0->state = 1;
        a0->mutationsPtr = (unsigned long *)&a0->extra[0];
    }
    id next = [self nextObject];
    if (next == nil) return 0;
    *a1 = next;
    a0->itemsPtr = a1;
    return 1;
}

@end

@interface __NSCFSnapshotEnumerator : NSEnumerator
{
    struct __CFArray * _objects;
    long _next;
}
- (id)initWithSnapshot:(struct __CFArray *)a0;
- (void)dealloc;
- (id)nextObject;
@end

@implementation __NSCFSnapshotEnumerator
- (id)initWithSnapshot:(struct __CFArray *)a0
{
    self = [super init];
    if (self) _objects = (struct __CFArray *)CFRetain(a0);
    return self;
}

- (void)dealloc
{
    CFRelease(_objects);
    [super dealloc];
}

- (id)nextObject
{
    if (_next < CFArrayGetCount(_objects)) return (id)CFArrayGetValueAtIndex(_objects, _next++);
    return nil;
}

@end

@interface NSNull : NSObject
+ (id)null;
+ (id)allocWithZone:(struct _NSZone *)a0;
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (id)description;
@end

@implementation NSNull
+ (id)null
{
    return (id)kCFNull;
}

+ (id)allocWithZone:(struct _NSZone *)a0
{
    return (id)kCFNull;
}

- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (id)description
{
    return (id)CFSTR("<null>");
}

@end


// The entries of an NSCache: a list from the newest to the oldest, also indexed by key in a dictionary.
struct CacheEntry {
    id key;
    id value;
    unsigned long cost;
    struct CacheEntry *newer;
    struct CacheEntry *older;
};

@interface NSCache : NSObject
{
@public
    pthread_mutex_t _lock;
    struct __CFDictionary * _entries;
    struct CacheEntry * _newest;
    struct CacheEntry * _oldest;
    unsigned long _totalCost;
    unsigned long _totalCostLimit;
    unsigned long _countLimit;
    BOOL _evictsObjectsWithDiscardedContent;
    NSString * _name;
    id _delegate;
}
- (id)init;
- (void)dealloc;
- (id)objectForKey:(id)a0;
- (void)setObject:(id)a0 forKey:(id)a1;
- (void)setObject:(id)a0 forKey:(id)a1 cost:(unsigned long)a2;
- (void)removeObjectForKey:(id)a0;
- (void)removeAllObjects;
- (id)allObjects;
- (void)__apply:(void (^)(id, id, BOOL *))block;
- (unsigned long)minimumObjectCount;
- (void)setMinimumObjectCount:(unsigned long)count;
- (BOOL)evictsObjectsWhenApplicationEntersBackground;
- (void)setEvictsObjectsWhenApplicationEntersBackground:(BOOL)evicts;
- (unsigned long)totalCostLimit;
- (void)setTotalCostLimit:(unsigned long)a0;
- (unsigned long)countLimit;
- (void)setCountLimit:(unsigned long)a0;
- (BOOL)evictsObjectsWithDiscardedContent;
- (void)setEvictsObjectsWithDiscardedContent:(BOOL)a0;
- (id)name;
- (void)setName:(id)a0;
- (id)delegate;
- (void)setDelegate:(id)a0;
@end

static void reefCacheUnlink(NSCache *cache, struct CacheEntry *entry) {
    if (entry->newer) entry->newer->older = entry->older; else cache->_newest = entry->older;
    if (entry->older) entry->older->newer = entry->newer; else cache->_oldest = entry->newer;
    entry->newer = NULL;
    entry->older = NULL;
}

static void reefCacheInsert(NSCache *cache, struct CacheEntry *entry) {
    entry->older = cache->_newest;
    entry->newer = NULL;
    if (cache->_newest) cache->_newest->newer = entry;
    cache->_newest = entry;
    if (cache->_oldest == NULL) cache->_oldest = entry;
}

// Removes the oldest entries while a limit is exceeded; returns them as a list (by `older`), still to be discarded after the lock is dropped.
static struct CacheEntry *reefCacheTrim(NSCache *cache) {
    struct CacheEntry *evicted = NULL;
    while (cache->_oldest) {
        BOOL over = (cache->_countLimit != 0 && (unsigned long)CFDictionaryGetCount(cache->_entries) > cache->_countLimit) || (cache->_totalCostLimit != 0 && cache->_totalCost > cache->_totalCostLimit);
        if (!over) break;
        struct CacheEntry *entry = cache->_oldest;
        reefCacheUnlink(cache, entry);
        CFDictionaryRemoveValue(cache->_entries, entry->key);
        cache->_totalCost -= entry->cost;
        entry->older = evicted;
        evicted = entry;
    }
    return evicted;
}

// Tells the delegate about each entry of the list (cache:willEvictObject:), then frees it.
static void reefCacheDiscard(NSCache *cache, struct CacheEntry *entry) {
    while (entry) {
        struct CacheEntry *next = entry->older;
        id delegate = cache->_delegate;
        if (delegate && [delegate respondsToSelector:@selector(cache:willEvictObject:)]) [delegate cache:cache willEvictObject:entry->value];
        objc_release(entry->value);
        objc_release(entry->key);
        free(entry);
        entry = next;
    }
}

@implementation NSCache
- (id)init
{
    self = [super init];
    if (self) {
        pthread_mutexattr_t attributes;
        pthread_mutexattr_init(&attributes);
        pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&_lock, &attributes);
        pthread_mutexattr_destroy(&attributes);
        _entries = (struct __CFDictionary *)CFDictionaryCreateMutable(kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, NULL);
        _evictsObjectsWithDiscardedContent = YES;
        _name = (NSString *)CFRetain(CFSTR(""));
    }
    return self;
}

- (void)dealloc
{
    for (struct CacheEntry *entry = _newest; entry != NULL;) {
        struct CacheEntry *older = entry->older;
        objc_release(entry->value);
        objc_release(entry->key);
        free(entry);
        entry = older;
    }
    CFRelease(_entries);
    pthread_mutex_destroy(&_lock);
    objc_release((id)_name);
    [super dealloc];
}

- (id)objectForKey:(id)a0
{
    if (a0 == nil) return nil;
    pthread_mutex_lock(&_lock);
    struct CacheEntry *entry = (struct CacheEntry *)CFDictionaryGetValue(_entries, a0);
    id result = nil;
    if (entry) {
        if (_evictsObjectsWithDiscardedContent && [entry->value respondsToSelector:@selector(isContentDiscarded)] && [entry->value isContentDiscarded]) {
            reefCacheUnlink(self, entry);
            CFDictionaryRemoveValue(_entries, entry->key);
            _totalCost -= entry->cost;
            pthread_mutex_unlock(&_lock);
            reefCacheDiscard(self, entry);
            return nil;
        }
        reefCacheUnlink(self, entry);
        reefCacheInsert(self, entry);
        result = objc_autorelease(objc_retain(entry->value));
    }
    pthread_mutex_unlock(&_lock);
    return result;
}

- (void)setObject:(id)a0 forKey:(id)a1
{
    [self setObject:a0 forKey:a1 cost:0];
}

- (void)setObject:(id)a0 forKey:(id)a1 cost:(unsigned long)a2
{
    if (a1 == nil) return;
    if (a0 == nil) {
        [self removeObjectForKey:a1];
        return;
    }
    pthread_mutex_lock(&_lock);
    struct CacheEntry *entry = (struct CacheEntry *)CFDictionaryGetValue(_entries, a1);
    struct CacheEntry *replaced = NULL;
    if (entry && entry->value == a0) {
        _totalCost = _totalCost + a2 - entry->cost;
        entry->cost = a2;
        reefCacheUnlink(self, entry);
        reefCacheInsert(self, entry);
    } else {
        if (entry) {
            reefCacheUnlink(self, entry);
            CFDictionaryRemoveValue(_entries, entry->key);
            _totalCost -= entry->cost;
            replaced = entry;
        }
        entry = calloc(1, sizeof(struct CacheEntry));
        entry->key = objc_retain(a1);
        entry->value = objc_retain(a0);
        entry->cost = a2;
        reefCacheInsert(self, entry);
        CFDictionarySetValue(_entries, a1, entry);
        _totalCost += a2;
    }
    struct CacheEntry *evicted = reefCacheTrim(self);
    pthread_mutex_unlock(&_lock);
    reefCacheDiscard(self, replaced);
    reefCacheDiscard(self, evicted);
}

- (void)removeObjectForKey:(id)a0
{
    if (a0 == nil) return;
    pthread_mutex_lock(&_lock);
    struct CacheEntry *entry = (struct CacheEntry *)CFDictionaryGetValue(_entries, a0);
    if (entry) {
        reefCacheUnlink(self, entry);
        CFDictionaryRemoveValue(_entries, entry->key);
        _totalCost -= entry->cost;
    }
    pthread_mutex_unlock(&_lock);
    reefCacheDiscard(self, entry);
}

- (void)removeAllObjects
{
    pthread_mutex_lock(&_lock);
    struct CacheEntry *removed = NULL;
    while (_oldest) {
        struct CacheEntry *entry = _oldest;
        reefCacheUnlink(self, entry);
        CFDictionaryRemoveValue(_entries, entry->key);
        _totalCost -= entry->cost;
        entry->older = removed;
        removed = entry;
    }
    pthread_mutex_unlock(&_lock);
    reefCacheDiscard(self, removed);
}

// the newest first
- (id)allObjects
{
    CFMutableArrayRef all = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    pthread_mutex_lock(&_lock);
    for (struct CacheEntry *entry = _newest; entry; entry = entry->older) CFArrayAppendValue(all, entry->value);
    pthread_mutex_unlock(&_lock);
    return objc_autorelease((id)all);
}

- (void)__apply:(void (^)(id, id, BOOL *))block
{
    BOOL stop = NO;
    pthread_mutex_lock(&_lock);
    for (struct CacheEntry *entry = _newest; entry && !stop; entry = entry->older) block(entry->key, entry->value, &stop);
    pthread_mutex_unlock(&_lock);
}

// macOS 26.7.2 keeps neither of these two settings: it answers 0 and NO after they are set
- (unsigned long)minimumObjectCount
{
    return 0;
}

- (void)setMinimumObjectCount:(unsigned long)count
{
}

- (BOOL)evictsObjectsWhenApplicationEntersBackground
{
    return NO;
}

- (void)setEvictsObjectsWhenApplicationEntersBackground:(BOOL)evicts
{
}

- (unsigned long)totalCostLimit
{
    return _totalCostLimit;
}

- (void)setTotalCostLimit:(unsigned long)a0
{
    pthread_mutex_lock(&_lock);
    _totalCostLimit = a0;
    struct CacheEntry *evicted = reefCacheTrim(self);
    pthread_mutex_unlock(&_lock);
    reefCacheDiscard(self, evicted);
}

- (unsigned long)countLimit
{
    return _countLimit;
}

- (void)setCountLimit:(unsigned long)a0
{
    pthread_mutex_lock(&_lock);
    _countLimit = a0;
    struct CacheEntry *evicted = reefCacheTrim(self);
    pthread_mutex_unlock(&_lock);
    reefCacheDiscard(self, evicted);
}

- (BOOL)evictsObjectsWithDiscardedContent
{
    return _evictsObjectsWithDiscardedContent;
}

- (void)setEvictsObjectsWithDiscardedContent:(BOOL)a0
{
    _evictsObjectsWithDiscardedContent = a0;
}

- (id)name
{
    pthread_mutex_lock(&_lock);
    id name = objc_autorelease(objc_retain((id)_name));
    pthread_mutex_unlock(&_lock);
    return name;
}

- (void)setName:(id)a0
{
    NSString *name = a0 ? (NSString *)CFStringCreateCopy(kCFAllocatorDefault, (CFStringRef)a0) : (NSString *)CFRetain(CFSTR(""));
    pthread_mutex_lock(&_lock);
    NSString *old = _name;
    _name = name;
    pthread_mutex_unlock(&_lock);
    objc_release((id)old);
}

- (id)delegate
{
    return _delegate;
}

- (void)setDelegate:(id)a0
{
    _delegate = a0;
}

@end

@interface NSArray : NSObject
- (unsigned long)count;
- (id)objectAtIndex:(unsigned long)a0;
- (void)getObjects:(id *)a0 range:(NSRange)a1;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
@end

@implementation NSArray
- (unsigned long)count
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)objectAtIndex:(unsigned long)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)getObjects:(id *)a0 range:(NSRange)a1
{
    for (unsigned long idx = 0; idx < a1.length; idx++) a0[idx] = [self objectAtIndex:a1.location + idx];
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFArrayCreateCopy(kCFAllocatorSystemDefault, (void *)self);
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFArrayCreateMutableCopy(kCFAllocatorSystemDefault, 0, (void *)self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (a0 == nil) return 0;
    if (![a0 isKindOfClass:[NSArray class]]) return 0;
    unsigned long count = [self count];
    if ([a0 count] != count) return 0;
    for (unsigned long idx = 0; idx < count; idx++) {
        if (![[self objectAtIndex:idx] isEqual:[a0 objectAtIndex:idx]]) return 0;
    }
    return 1;
}

- (unsigned long)hash
{
    return [self count];
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFArrayGetTypeID();
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    unsigned long count = [self count];
    unsigned long position = a0->state;
    if (position == 0) a0->mutationsPtr = (unsigned long *)&a0->extra[0];
    if (count <= position) return 0;
    unsigned long n = count - position;
    if (n > a2) n = a2;
    [self getObjects:a1 range:NSMakeRange(position, n)];
    a0->itemsPtr = a1;
    a0->state += n;
    return n;
}

@end

@interface NSMutableArray : NSArray
- (void)insertObject:(id)a0 atIndex:(unsigned long)a1;
- (void)removeObjectAtIndex:(unsigned long)a0;
- (void)replaceObjectAtIndex:(unsigned long)a0 withObject:(id)a1;
- (void)addObject:(id)a0;
- (void)removeLastObject;
- (void)setObject:(id)a0 atIndex:(unsigned long)a1;
- (void)exchangeObjectAtIndex:(unsigned long)a0 withObjectAtIndex:(unsigned long)a1;
- (void)removeAllObjects;
- (void)replaceObjectsInRange:(NSRange)a0 withObjects:(id *)a1 count:(unsigned long)a2;
@end

@implementation NSMutableArray
- (void)insertObject:(id)a0 atIndex:(unsigned long)a1
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeObjectAtIndex:(unsigned long)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)replaceObjectAtIndex:(unsigned long)a0 withObject:(id)a1
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)addObject:(id)a0
{
    [self insertObject:a0 atIndex:[self count]];
}

- (void)removeLastObject
{
    unsigned long count = [self count];
    if (count != 0) [self removeObjectAtIndex:count - 1];
}

- (void)setObject:(id)a0 atIndex:(unsigned long)a1
{
    if ([self count] == a1) [self addObject:a0];
    else [self replaceObjectAtIndex:a1 withObject:a0];
}

- (void)exchangeObjectAtIndex:(unsigned long)a0 withObjectAtIndex:(unsigned long)a1
{
    id first = objc_retain([self objectAtIndex:a0]);
    [self replaceObjectAtIndex:a0 withObject:[self objectAtIndex:a1]];
    [self replaceObjectAtIndex:a1 withObject:first];
    objc_release(first);
}

- (void)removeAllObjects
{
    unsigned long count = [self count];
    for (unsigned long idx = count; idx != 0; idx--) [self removeObjectAtIndex:idx - 1];
}

- (void)replaceObjectsInRange:(NSRange)a0 withObjects:(id *)a1 count:(unsigned long)a2
{
    for (unsigned long n = a0.length; n != 0; n--) [self removeObjectAtIndex:a0.location + n - 1];
    for (unsigned long idx = 0; idx < a2; idx++) [self insertObject:a1[idx] atIndex:a0.location + idx];
}

@end

@interface __NSCFArray : NSMutableArray
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (unsigned long)count;
- (id)objectAtIndex:(unsigned long)a0;
- (void)getObjects:(id *)a0 range:(NSRange)a1;
- (void)insertObject:(id)a0 atIndex:(unsigned long)a1;
- (void)removeObjectAtIndex:(unsigned long)a0;
- (void)replaceObjectAtIndex:(unsigned long)a0 withObject:(id)a1;
- (void)addObject:(id)a0;
- (void)setObject:(id)a0 atIndex:(unsigned long)a1;
- (void)exchangeObjectAtIndex:(unsigned long)a0 withObjectAtIndex:(unsigned long)a1;
- (void)removeAllObjects;
- (void)replaceObjectsInRange:(NSRange)a0 withObjects:(id *)a1 count:(unsigned long)a2;
- (void)removeLastObject;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFArray

// An immutable one is no kind of the mutable class (on macOS its class is a subclass of the immutable class only):
// code keeps what passes this test as its mutable storage (CoreSpotlight's attribute sets).
- (BOOL)isKindOfClass:(Class)aClass
{
    if (!(REEF_INFO(self) & 3) && (aClass == [NSMutableArray class] || aClass == [__NSCFArray class])) return NO;
    return [super isKindOfClass:aClass];
}
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [(REEF_INFO(self) & 3 ? [NSMutableArray class] : [NSArray class]) class];
}

- (unsigned long)count
{
    return (unsigned long)reefCall_CFArrayGetCount(self);
}

- (id)objectAtIndex:(unsigned long)a0
{
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count <= a0) __reefRaiseIndex(self, _cmd, a0, count);
    return (id)CFArrayGetValueAtIndex((CFArrayRef)self, a0);
}

- (void)getObjects:(id *)a0 range:(NSRange)a1
{
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count < a1.location || count - a1.location < a1.length) {
        [NSException raise:NSRangeException format:CFSTR("*** -[%s getObjects:range:]: range {%lu, %lu} extends beyond bounds [0 .. %ld]"), object_getClassName(self), a1.location, a1.length, count - 1];
    }
    CFArrayGetValues((CFArrayRef)self, CFRangeMake(a1.location, a1.length), (const void **)a0);
}

- (void)insertObject:(id)a0 atIndex:(unsigned long)a1
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "object");
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count < a1) __reefRaiseIndex(self, _cmd, a1, count + 1);
    CFArrayInsertValueAtIndex((CFMutableArrayRef)self, a1, a0);
}

- (void)removeObjectAtIndex:(unsigned long)a0
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count <= a0) __reefRaiseIndex(self, _cmd, a0, count);
    CFArrayRemoveValueAtIndex((CFMutableArrayRef)self, a0);
}

- (void)replaceObjectAtIndex:(unsigned long)a0 withObject:(id)a1
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    if (a1 == 0) __reefRaiseNil(self, _cmd, "object");
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count <= a0) __reefRaiseIndex(self, _cmd, a0, count);
    CFArraySetValueAtIndex((CFMutableArrayRef)self, a0, a1);
}

- (void)addObject:(id)a0
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "object");
    CFArrayAppendValue((CFMutableArrayRef)self, a0);
}

- (void)setObject:(id)a0 atIndex:(unsigned long)a1
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "object");
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count < a1) __reefRaiseIndex(self, _cmd, a1, count + 1);
    CFArraySetValueAtIndex((CFMutableArrayRef)self, a1, a0);
}

- (void)exchangeObjectAtIndex:(unsigned long)a0 withObjectAtIndex:(unsigned long)a1
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count <= a0) __reefRaiseIndex(self, _cmd, a0, count);
    if (count <= a1) __reefRaiseIndex(self, _cmd, a1, count);
    CFArrayExchangeValuesAtIndices((CFMutableArrayRef)self, a0, a1);
}

- (void)removeAllObjects
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    CFArrayRemoveAllValues((CFMutableArrayRef)self);
}

- (void)replaceObjectsInRange:(NSRange)a0 withObjects:(id *)a1 count:(unsigned long)a2
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count < a0.location || count - a0.location < a0.length) {
        [NSException raise:NSRangeException format:CFSTR("*** -[%s replaceObjectsInRange:withObjects:count:]: range {%lu, %lu} extends beyond bounds [0 .. %ld]"), object_getClassName(self), a0.location, a0.length, count - 1];
    }
    for (unsigned long idx = 0; idx < a2; idx++) {
        if (a1[idx] == 0) __reefRaiseNil(self, _cmd, "object");
    }
    CFArrayReplaceValues((CFMutableArrayRef)self, CFRangeMake(a0.location, a0.length), (const void **)a1, a2);
}

- (void)removeLastObject
{
    if (!(REEF_INFO(self) & 3)) __reefRaiseImmutable(self, _cmd);
    unsigned long count = CFArrayGetCount((CFArrayRef)self);
    if (count != 0) CFArrayRemoveValueAtIndex((CFMutableArrayRef)self, count - 1);
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    if (a0->state == 0) a0->mutationsPtr = (unsigned long *)&a0->extra[0];
    return _CFArrayFastEnumeration(self, a0, a1, a2);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFArrayCreateCopy(kCFAllocatorSystemDefault, (CFArrayRef)self);
}

@end

@interface NSDictionary : NSObject
- (unsigned long)count;
- (id)objectForKey:(id)a0;
- (id)keyEnumerator;
- (void)getObjects:(id *)a0 andKeys:(id *)a1;
- (BOOL)containsKey:(id)a0;
- (unsigned long)countForKey:(id)a0;
- (unsigned long)countForObject:(id)a0;
- (BOOL)containsObject:(id)a0;
- (BOOL)__getValue:(id *)a0 forKey:(id)a1;
- (void)__apply:(void (*)(id, id, void *))a0 context:(void *)a1;
- (void)enumerateKeysAndObjectsWithOptions:(unsigned long)a0 usingBlock:(void (^)(id, id, BOOL *))a1;
- (id)_cfMutableCopy;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
@end

@implementation NSDictionary
- (unsigned long)count
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)objectForKey:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)keyEnumerator
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)getObjects:(id *)a0 andKeys:(id *)a1
{
    id enumerator = [self keyEnumerator];
    unsigned long idx = 0;
    for (id key = [enumerator nextObject]; key != nil; key = [enumerator nextObject], idx++) {
        if (a1) a1[idx] = key;
        if (a0) a0[idx] = [self objectForKey:key];
    }
}

- (BOOL)containsKey:(id)a0
{
    return [self objectForKey: a0] != 0;
}

- (unsigned long)countForKey:(id)a0
{
    return [self objectForKey:a0] != nil;
}

- (unsigned long)countForObject:(id)a0
{
    unsigned long count = 0;
    id enumerator = [self keyEnumerator];
    for (id key = [enumerator nextObject]; key != nil; key = [enumerator nextObject]) {
        if ([[self objectForKey:key] isEqual:a0]) count++;
    }
    return count;
}

- (BOOL)containsObject:(id)a0
{
    return [self countForObject: a0] != 0;
}

- (BOOL)__getValue:(id *)a0 forKey:(id)a1
{
    id value = [self objectForKey:a1];
    if (a0) *a0 = value;
    return value != nil;
}

- (void)__apply:(void (*)(id, id, void *))a0 context:(void *)a1
{
    id enumerator = [self keyEnumerator];
    for (id key = [enumerator nextObject]; key != nil; key = [enumerator nextObject]) a0(key, [self objectForKey:key], a1);
}

- (void)enumerateKeysAndObjectsWithOptions:(unsigned long)a0 usingBlock:(void (^)(id, id, BOOL *))a1
{
    BOOL stop = NO;
    id enumerator = [self keyEnumerator];
    for (id key = [enumerator nextObject]; key != nil; key = [enumerator nextObject]) {
        a1(key, [self objectForKey:key], &stop);
        if (stop) break;
    }
}

- (id)_cfMutableCopy
{
    CFMutableDictionaryRef copy = CFDictionaryCreateMutable(kCFAllocatorSystemDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    id enumerator = [self keyEnumerator];
    for (id key = [enumerator nextObject]; key != nil; key = [enumerator nextObject]) CFDictionarySetValue(copy, key, [self objectForKey:key]);
    return (id)copy;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    id mutableCopy = [self _cfMutableCopy];
    CFDictionaryRef copy = CFDictionaryCreateCopy(kCFAllocatorSystemDefault, (CFDictionaryRef)mutableCopy);
    CFRelease(mutableCopy);
    return (id)copy;
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return [self _cfMutableCopy];
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (a0 == nil) return 0;
    if (![a0 isKindOfClass:[NSDictionary class]]) return 0;
    if ([a0 count] != [self count]) return 0;
    id enumerator = [self keyEnumerator];
    for (id key = [enumerator nextObject]; key != nil; key = [enumerator nextObject]) {
        if (![[self objectForKey:key] isEqual:[a0 objectForKey:key]]) return 0;
    }
    return 1;
}

- (unsigned long)hash
{
    return [self count];
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFDictionaryGetTypeID();
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    CFArrayRef snapshot;
    if (a0->state == 0) {
        id enumerator = [self keyEnumerator];
        CFMutableArrayRef objects = CFArrayCreateMutable(kCFAllocatorSystemDefault, 0, &kCFTypeArrayCallBacks);
        for (id object = [enumerator nextObject]; object != nil; object = [enumerator nextObject]) CFArrayAppendValue(objects, object);
        if (objects) objc_autorelease((id)objects);
        snapshot = objects;
        a0->mutationsPtr = (unsigned long *)&a0->extra[0];
        a0->extra[1] = (unsigned long)snapshot;
    } else {
        snapshot = (CFArrayRef)a0->extra[1];
    }
    long remaining = CFArrayGetCount(snapshot) - (long)a0->state;
    if (remaining <= 0) return 0;
    unsigned long n = remaining < (long)a2 ? remaining : a2;
    CFArrayGetValues(snapshot, CFRangeMake(a0->state, n), (const void **)a1);
    a0->itemsPtr = a1;
    a0->state += n;
    return n;
}

@end

@interface NSMutableDictionary : NSDictionary
- (void)setObject:(id)a0 forKey:(id)a1;
- (void)removeObjectForKey:(id)a0;
- (void)removeAllObjects;
- (void)replaceObject:(id)a0 forKey:(id)a1;
- (void)__addObject:(id)a0 forKey:(id)a1;
- (void)__setObject:(id)a0 forKey:(id)a1;
@end

@implementation NSMutableDictionary
- (void)setObject:(id)a0 forKey:(id)a1
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeObjectForKey:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeAllObjects
{
    unsigned long count = [self count];
    id *keys = malloc(count * sizeof(id) + 1);
    [self getObjects:NULL andKeys:keys];
    for (unsigned long idx = 0; idx < count; idx++) [self removeObjectForKey:keys[idx]];
    free(keys);
}

- (void)replaceObject:(id)a0 forKey:(id)a1
{
    if ([self objectForKey:a1]) [self setObject:a0 forKey:a1];
}

- (void)__addObject:(id)a0 forKey:(id)a1
{
    if ([self objectForKey:a1]) return;
    [self setObject:a0 forKey:a1];
}

- (void)__setObject:(id)a0 forKey:(id)a1
{
    [self setObject:a0 forKey:a1];
}

@end

@interface __NSCFDictionary : NSMutableDictionary
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (unsigned long)count;
- (id)objectForKey:(id)a0;
- (id)keyEnumerator;
- (void)getObjects:(id *)a0 andKeys:(id *)a1;
- (BOOL)containsKey:(id)a0;
- (BOOL)containsObject:(id)a0;
- (unsigned long)countForKey:(id)a0;
- (unsigned long)countForObject:(id)a0;
- (void)setObject:(id)a0 forKey:(id)a1;
- (void)__setObject:(id)a0 forKey:(id)a1;
- (void)__addObject:(id)a0 forKey:(id)a1;
- (void)replaceObject:(id)a0 forKey:(id)a1;
- (void)removeObjectForKey:(id)a0;
- (void)removeAllObjects;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFDictionary

// An immutable one is no kind of the mutable class (on macOS its class is a subclass of the immutable class only):
// code keeps what passes this test as its mutable storage (CoreSpotlight's attribute sets).
- (BOOL)isKindOfClass:(Class)aClass
{
    if ((REEF_INFO(self) & 0x40) && (aClass == [NSMutableDictionary class] || aClass == [__NSCFDictionary class])) return NO;
    return [super isKindOfClass:aClass];
}
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [(REEF_INFO(self) & 0x40 ? [NSDictionary class] : [NSMutableDictionary class]) class];
}

- (unsigned long)count
{
    return (unsigned long)reefCall_CFDictionaryGetCount(self);
}

- (id)objectForKey:(id)a0
{
    if (a0 == 0) return 0;
    return (id)CFDictionaryGetValue((CFDictionaryRef)self, a0);
}

- (id)keyEnumerator
{
    CFIndex count = CFDictionaryGetCount((CFDictionaryRef)self);
    const void **items = malloc(count * sizeof(void *) + 1);
    CFDictionaryGetKeysAndValues((CFDictionaryRef)self, items, NULL);
    CFArrayRef snapshot = CFArrayCreate(kCFAllocatorSystemDefault, items, count, NULL);	// no retain: a CFDictionary may hold keys that are no objects
    id enumerator = [[__NSCFSnapshotEnumerator alloc] initWithSnapshot:(id)snapshot];
    CFRelease(snapshot);
    id result = objc_autorelease(enumerator);
    free(items);
    return result;
}

// Apple hands the raw keys and values to the block (CFDictionaryApplyFunction underneath): AppKit's drag manager keeps window numbers as keys
- (void)enumerateKeysAndObjectsUsingBlock:(void (^)(id, id, BOOL *))block
{
    CFIndex count = CFDictionaryGetCount((CFDictionaryRef)self);
    const void **keys = malloc(2 * count * sizeof(void *) + 1);
    CFDictionaryGetKeysAndValues((CFDictionaryRef)self, keys, keys + count);
    BOOL stop = 0;
    for (CFIndex i = 0; i < count && !stop; i++) block((id)keys[i], (id)keys[count + i], &stop);
    free(keys);
}

- (void)enumerateKeysAndObjectsWithOptions:(unsigned long)options usingBlock:(void (^)(id, id, BOOL *))block
{
    [self enumerateKeysAndObjectsUsingBlock:block];
}

- (void)getObjects:(id *)a0 andKeys:(id *)a1
{
    reefCall_CFDictionaryGetKeysAndValues(self, a1, a0);
}

- (BOOL)containsKey:(id)a0
{
    return (BOOL)CFDictionaryContainsKey((CFDictionaryRef)self, a0);
}

- (BOOL)containsObject:(id)a0
{
    if (a0 == 0) return 0;
    return CFDictionaryContainsValue((CFDictionaryRef)self, a0) != 0;
}

- (unsigned long)countForKey:(id)a0
{
    return (unsigned long)reefCall_CFDictionaryGetCountOfKey(self, a0);
}

- (unsigned long)countForObject:(id)a0
{
    return (unsigned long)reefCall_CFDictionaryGetCountOfValue(self, a0);
}

- (void)setObject:(id)a0 forKey:(id)a1
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "object");
    if (a1 == 0) __reefRaiseNil(self, _cmd, "key");
    id key = [a1 copy];
    CFDictionarySetValue((CFMutableDictionaryRef)self, key, a0);
    objc_release(key);
}

- (void)__setObject:(id)a0 forKey:(id)a1
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFDictionarySetValue((CFMutableDictionaryRef)self, a1, a0);
}

- (void)__addObject:(id)a0 forKey:(id)a1
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFDictionaryAddValue((CFMutableDictionaryRef)self, a1, a0);
}

- (void)replaceObject:(id)a0 forKey:(id)a1
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFDictionaryReplaceValue((CFMutableDictionaryRef)self, a1, a0);
}

- (void)removeObjectForKey:(id)a0
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "key");
    CFDictionaryRemoveValue((CFMutableDictionaryRef)self, a0);
}

- (void)removeAllObjects
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFDictionaryRemoveAllValues((CFMutableDictionaryRef)self);
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    if (a0->state == 0) a0->mutationsPtr = (unsigned long *)&a0->extra[0];
    return _CFDictionaryFastEnumeration(self, a0, a1, a2);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFDictionaryCreateCopy(kCFAllocatorSystemDefault, (CFDictionaryRef)self);
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFDictionaryCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFDictionaryRef)self);
}

@end

@interface NSSet : NSObject
- (unsigned long)count;
- (id)member:(id)a0;
- (id)objectEnumerator;
- (BOOL)containsObject:(id)a0;
- (unsigned long)countForObject:(id)a0;
- (void)getObjects:(id *)a0;
- (BOOL)__getValue:(id *)a0 forObj:(id)a1;
- (void)__applyValues:(void (*)(id, void *))a0 context:(void *)a1;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
@end

@implementation NSSet
- (unsigned long)count
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)member:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)objectEnumerator
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (BOOL)containsObject:(id)a0
{
    return [self member: a0] != 0;
}

- (unsigned long)countForObject:(id)a0
{
    return [self member:a0] != nil;
}

- (void)getObjects:(id *)a0
{
    id enumerator = [self objectEnumerator];
    for (id object = [enumerator nextObject]; object != nil; object = [enumerator nextObject]) *a0++ = object;
}

- (BOOL)__getValue:(id *)a0 forObj:(id)a1
{
    id value = [self member:a1];
    if (a0) *a0 = value;
    return value != nil;
}

- (void)__applyValues:(void (*)(id, void *))a0 context:(void *)a1
{
    id enumerator = [self objectEnumerator];
    for (id object = [enumerator nextObject]; object != nil; object = [enumerator nextObject]) a0(object, a1);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    CFMutableSetRef mutableCopy = CFSetCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFSetRef)self);
    CFSetRef copy = CFSetCreateCopy(kCFAllocatorSystemDefault, mutableCopy);
    CFRelease(mutableCopy);
    return (id)copy;
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFSetCreateMutableCopy(kCFAllocatorSystemDefault, 0, (void *)self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (a0 == nil) return 0;
    if (![a0 isKindOfClass:[NSSet class]]) return 0;
    if ([a0 count] != [self count]) return 0;
    id enumerator = [self objectEnumerator];
    id member = nil;
    for (id object = [enumerator nextObject]; object != nil; object = [enumerator nextObject]) {
        member = [a0 member:object];
        if (member == nil) return 0;
    }
    return 1;
}

- (unsigned long)hash
{
    return [self count];
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFSetGetTypeID();
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    CFArrayRef snapshot;
    if (a0->state == 0) {
        id enumerator = [self objectEnumerator];
        CFMutableArrayRef objects = CFArrayCreateMutable(kCFAllocatorSystemDefault, 0, &kCFTypeArrayCallBacks);
        for (id object = [enumerator nextObject]; object != nil; object = [enumerator nextObject]) CFArrayAppendValue(objects, object);
        if (objects) objc_autorelease((id)objects);
        snapshot = objects;
        a0->mutationsPtr = (unsigned long *)&a0->extra[0];
        a0->extra[1] = (unsigned long)snapshot;
    } else {
        snapshot = (CFArrayRef)a0->extra[1];
    }
    long remaining = CFArrayGetCount(snapshot) - (long)a0->state;
    if (remaining <= 0) return 0;
    unsigned long n = remaining < (long)a2 ? remaining : a2;
    CFArrayGetValues(snapshot, CFRangeMake(a0->state, n), (const void **)a1);
    a0->itemsPtr = a1;
    a0->state += n;
    return n;
}

@end

@interface NSMutableSet : NSSet
- (void)addObject:(id)a0;
- (void)removeObject:(id)a0;
- (void)removeAllObjects;
- (void)replaceObject:(id)a0;
- (void)setObject:(id)a0;
@end

@implementation NSMutableSet
- (void)addObject:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeObject:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeAllObjects
{
    unsigned long count = [self count];
    id *objects = malloc(count * sizeof(id) + 1);
    [self getObjects:objects];
    for (unsigned long idx = 0; idx < count; idx++) [self removeObject:objects[idx]];
    free(objects);
}

- (void)replaceObject:(id)a0
{
    if ([self member:a0]) {
        [self removeObject:a0];
        [self addObject:a0];
    }
}

- (void)setObject:(id)a0
{
    [self removeObject:a0];
    [self addObject:a0];
}

@end

@interface __NSCFSet : NSMutableSet
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (unsigned long)count;
- (id)member:(id)a0;
- (id)objectEnumerator;
- (void)getObjects:(id *)a0;
- (BOOL)containsObject:(id)a0;
- (unsigned long)countForObject:(id)a0;
- (void)addObject:(id)a0;
- (void)removeObject:(id)a0;
- (void)removeAllObjects;
- (void)replaceObject:(id)a0;
- (void)setObject:(id)a0;
- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFSet

// An immutable one is no kind of the mutable class (on macOS its class is a subclass of the immutable class only):
// code keeps what passes this test as its mutable storage (CoreSpotlight's attribute sets).
- (BOOL)isKindOfClass:(Class)aClass
{
    if ((REEF_INFO(self) & 0x40) && (aClass == [NSMutableSet class] || aClass == [__NSCFSet class])) return NO;
    return [super isKindOfClass:aClass];
}
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [(REEF_INFO(self) & 0x40 ? [NSSet class] : [NSMutableSet class]) class];
}

- (unsigned long)count
{
    return (unsigned long)reefCall_CFSetGetCount(self);
}

- (id)member:(id)a0
{
    const void *value = NULL;
    if (a0 == 0 || !CFSetGetValueIfPresent((CFSetRef)self, a0, &value)) return 0;
    return (id)value;
}

- (id)objectEnumerator
{
    CFIndex count = CFSetGetCount((CFSetRef)self);
    const void **items = malloc(count * sizeof(void *) + 1);
    CFSetGetValues((CFSetRef)self, items);
    CFArrayRef snapshot = CFArrayCreate(kCFAllocatorSystemDefault, items, count, &kCFTypeArrayCallBacks);
    id enumerator = [[__NSCFSnapshotEnumerator alloc] initWithSnapshot:(id)snapshot];
    CFRelease(snapshot);
    id result = objc_autorelease(enumerator);
    free(items);
    return result;
}

- (void)getObjects:(id *)a0
{
    reefCall_CFSetGetValues(self, a0);
}

- (BOOL)containsObject:(id)a0
{
    if (a0 == 0) return 0;
    return CFSetContainsValue((CFSetRef)self, a0) != 0;
}

- (unsigned long)countForObject:(id)a0
{
    return (unsigned long)reefCall_CFSetGetCountOfValue(self, a0);
}

- (void)addObject:(id)a0
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "object");
    CFSetAddValue((CFMutableSetRef)self, a0);
}

- (void)removeObject:(id)a0
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    if (a0 == 0) __reefRaiseNil(self, _cmd, "object");
    CFSetRemoveValue((CFMutableSetRef)self, a0);
}

- (void)removeAllObjects
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFSetRemoveAllValues((CFMutableSetRef)self);
}

- (void)replaceObject:(id)a0
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFSetReplaceValue((CFMutableSetRef)self, a0);
}

- (void)setObject:(id)a0
{
    if (REEF_INFO(self) & 0x40) __reefRaiseImmutable(self, _cmd);
    CFSetSetValue((CFMutableSetRef)self, a0);
}

- (unsigned long)countByEnumeratingWithState:(NSFastEnumerationState *)a0 objects:(id *)a1 count:(unsigned long)a2
{
    if (a0->state == 0) a0->mutationsPtr = (unsigned long *)&a0->extra[0];
    return _CFSetFastEnumeration(self, a0, a1, a2);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFSetCreateCopy(kCFAllocatorSystemDefault, (CFSetRef)self);
}

@end

// The classes macOS gives to dictionaries and arrays of CF objects; the behaviour is the one of the classes of the types.
@interface __NSDictionaryI : __NSCFDictionary
@end
@implementation __NSDictionaryI
@end
@interface __NSDictionaryM : __NSCFDictionary
@end
@implementation __NSDictionaryM
@end
@interface __NSArrayI : __NSCFArray
@end
@implementation __NSArrayI
@end
@interface __NSArrayM : __NSCFArray
@end
@implementation __NSArrayM
@end
@interface __NSSingleEntryDictionaryI : __NSCFDictionary
@end
@implementation __NSSingleEntryDictionaryI
@end
@interface __NSSingleObjectArrayI : __NSCFArray
@end
@implementation __NSSingleObjectArrayI
@end

// The empty array and dictionary singletons: two objects of one word (the isa, the classes below) and the exported pointers to them.
extern struct { Class isa; } __NSArray0__struct __asm__("___NSArray0__struct");
__asm__(".section __DATA,__const\n"
        ".globl ___NSArray0__\n.p2align 3\n___NSArray0__: .quad ___NSArray0__struct\n"
        ".globl ___NSDictionary0__\n___NSDictionary0__: .quad ___NSDictionary0__struct\n"
        ".section __DATA,__data\n"
        ".globl ___NSArray0__struct\n.p2align 3\n___NSArray0__struct: .quad _OBJC_CLASS_$___NSArray0\n"
        ".globl ___NSDictionary0__struct\n___NSDictionary0__struct: .quad _OBJC_CLASS_$___NSDictionary0\n"
        ".text\n");

@interface __NSArray0 : NSArray
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (unsigned long)count;
- (id)objectAtIndex:(unsigned long)a0;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSArray0
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (unsigned long)count
{
    return 0;
}

- (id)objectAtIndex:(unsigned long)a0
{
    __reefRaiseIndex(self, _cmd, a0, 0);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

@end

@interface __NSDictionary0 : NSDictionary
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (unsigned long)count;
- (id)objectForKey:(id)a0;
- (id)keyEnumerator;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSDictionary0
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (unsigned long)count
{
    return 0;
}

- (id)objectForKey:(id)a0
{
    return nil;
}

- (id)keyEnumerator
{
    // The snapshot is the static empty array object (___NSArray0__struct, an object whose isa is the class __NSArray0).
    return objc_autorelease([[__NSCFSnapshotEnumerator alloc] initWithSnapshot:(id)&__NSArray0__struct]);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

@end

@interface NSConstantArray : NSArray
{
    unsigned long _count;
    id * _objects;
}
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (unsigned long)count;
- (id)objectAtIndex:(unsigned long)a0;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation NSConstantArray
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (unsigned long)count
{
    return _count;
}

- (id)objectAtIndex:(unsigned long)a0
{
    if (_count <= a0) __reefRaiseIndex(self, _cmd, a0, _count);
    return _objects[a0];
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

@end

@interface NSConstantDictionary : NSDictionary
{
    unsigned long _options;
    unsigned long _count;
    id * _keys;
    id * _objects;
}
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (unsigned long)count;
- (id)objectForKey:(id)a0;
- (id)keyEnumerator;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation NSConstantDictionary
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (unsigned long)count
{
    return _count;
}

- (id)objectForKey:(id)a0
{
    if (a0 == nil) return nil;
    for (unsigned long idx = 0; idx < _count; idx++) {
        if (_keys[idx] == a0 || [_keys[idx] isEqual:a0]) return _objects[idx];
    }
    return nil;
}

- (id)keyEnumerator
{
    CFArrayRef keys = CFArrayCreate(kCFAllocatorSystemDefault, (const void **)_keys, _count, &kCFTypeArrayCallBacks);
    id enumerator = objc_autorelease([[__NSCFSnapshotEnumerator alloc] initWithSnapshot:(id)keys]);
    CFRelease(keys);
    return enumerator;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

@end

#ifndef CF_APPLE_PATHS	// on the Mac paths src/CFPearClasses.m defines the class of macOS 26's CoreFoundation
@interface NSUserDefaults : NSObject
{
    id _suite;
    id _registration;
    id _volatile;
}

@end

@implementation NSUserDefaults
@end
#endif

@interface NSDate : NSObject
- (double)timeIntervalSinceReferenceDate;
- (double)timeIntervalSinceDate:(id)a0;
- (long)compare:(id)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (id)copyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

@implementation NSDate
- (double)timeIntervalSinceReferenceDate
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (double)timeIntervalSinceDate:(id)a0
{
    double mine = [self timeIntervalSinceReferenceDate];
    return mine - [a0 timeIntervalSinceReferenceDate];
}

- (long)compare:(id)a0
{
    double mine = [self timeIntervalSinceReferenceDate];
    double other = [a0 timeIntervalSinceReferenceDate];
    if (mine < other) return -1;
    return mine > other;
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (![a0 isKindOfClass:[NSDate class]]) return 0;
    return [self timeIntervalSinceReferenceDate] == [a0 timeIntervalSinceReferenceDate];
}

- (unsigned long)hash
{
    double t = [self timeIntervalSinceReferenceDate];
    return t != t ? 0 : _CFHashDouble(t);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFDateGetTypeID();
}

@end

@interface __NSCFDate : NSDate
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (double)timeIntervalSinceReferenceDate;
@end

@implementation __NSCFDate
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [NSDate class];
}

- (double)timeIntervalSinceReferenceDate
{
    return CFDateGetAbsoluteTime((CFDateRef)self);
}

@end

// A date that does not fit in a tagged pointer has this class on macOS.
@interface __NSDate : __NSCFDate
@end
@implementation __NSDate
@end

@interface NSURL : NSObject {
    // Apple's instance variables, whose offset symbols Foundation binds (8, 16, 24, 32 in its CoreFoundation).  A CFURL of this library has
    // its own layout and does not use them; they are there for Foundation's code on its own NSURL subclasses.
    @public
    id _urlString;
    id _baseURL;
    void *_clients;
    void *_reserved;
}
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (struct __CFURL *)_cfurl;
- (struct __CFString *)_reefPath;
- (id)baseURL;
- (id)absoluteURL;
- (id)relativeString;
- (id)scheme;
- (id)host;
- (id)port;
- (id)user;
- (id)password;
- (id)query;
- (id)fragment;
- (BOOL)isFileReferenceURL;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)description;
@end

@implementation NSURL
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (struct __CFURL *)_cfurl
{
    return self;
}

- (struct __CFString *)_reefPath
{
    return (id)CFURLCopyFileSystemPath((CFURLRef)self, kCFURLPOSIXPathStyle);
}

- (id)baseURL
{
    return (id)reefCall_CFURLGetBaseURL(self);
}

- (id)absoluteURL
{
    id result = (id)CFURLCopyAbsoluteURL((CFURLRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)relativeString
{
    return (id)reefCall_CFURLGetString(self);
}

- (id)scheme
{
    id result = (id)CFURLCopyScheme((CFURLRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)host
{
    id result = (id)CFURLCopyHostName((CFURLRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)port
{
    int port = CFURLGetPortNumber((CFURLRef)self);
    if (port < 0) return nil;
    id number = (id)CFNumberCreate(kCFAllocatorSystemDefault, kCFNumberSInt32Type, &port);
    return number ? objc_autorelease(number) : nil;
}

- (id)user
{
    id result = (id)CFURLCopyUserName((CFURLRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)password
{
    id result = (id)CFURLCopyPassword((CFURLRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)query
{
    id result = (id)CFURLCopyQueryString((CFURLRef)self, NULL);
    return result ? objc_autorelease(result) : nil;
}

- (id)fragment
{
    id result = (id)CFURLCopyFragment((CFURLRef)self, NULL);
    return result ? objc_autorelease(result) : nil;
}

- (BOOL)isFileReferenceURL
{
    id s = [self absoluteString];
    return s && CFStringHasPrefix((CFStringRef)(const void *)s, CFSTR("file:///.file/id="));
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (id)description
{
    CFURLRef base = CFURLGetBaseURL((CFURLRef)self);
    if (base) {
        id text = (id)CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%@ -- %@"), CFURLGetString((CFURLRef)self), base);
        return text ? objc_autorelease(text) : nil;
    }
    return (id)CFURLGetString((CFURLRef)self);
}

@end


@implementation NSException
+ (id)exceptionWithName:(id)a0 reason:(id)a1 userInfo:(id)a2
{
    id exception = [[self alloc] initWithName:a0 reason:a1 userInfo:a2];
    return objc_autorelease(exception);
}

+ (void)raise:(id)a0 format:(id)a1, ...
{
    va_list arguments;
    va_start(arguments, a1);
    [self raise:a0 format:a1 arguments:arguments];
    va_end(arguments);
}

+ (void)raise:(id)a0 format:(id)a1 arguments:(void *)a2
{
    CFStringRef text = _CFStringCreateWithFormatAndArgumentsAux2(kCFAllocatorSystemDefault, copyFormatDescription, NULL, NULL, (CFStringRef)a1, a2);
    id reason = text ? objc_autorelease((id)text) : nil;
    [[self exceptionWithName:a0 reason:reason userInfo:nil] raise];
}

- (id)initWithName:(id)a0 reason:(id)a1 userInfo:(id)a2
{
    self = [super init];
    if (self) {
        _name = [a0 copy];
        _reason = [a1 copy];
        _userInfo = objc_retain(a2);
    }
    return self;
}

- (void)dealloc
{
    objc_release(_name);
    objc_release(_reason);
    objc_release(_userInfo);
    if (_callStack) CFRelease(_callStack);
    [super dealloc];
}

- (void)raise
{
    objc_exception_throw(self);
}

- (id)name
{
    return _name;
}

- (id)reason
{
    return _reason;
}

- (id)userInfo
{
    return _userInfo;
}

- (void)_recordCallStack
{
    if (_callStack) return;
    CFAllocatorRef allocator = kCFAllocatorSystemDefault;
    CFMutableArrayRef stack = CFArrayCreateMutable(allocator, 0, &kCFTypeArrayCallBacks);
    void *top = pthread_get_stackaddr_np(pthread_self());
    unsigned long *frame = (unsigned long *)__builtin_frame_address(0);
    int budget = 127;
    while ((top == NULL || (void *)(frame + 2) <= top) && frame[1] != 0) {
        unsigned long address = frame[1];
        CFNumberRef number = CFNumberCreate(allocator, kCFNumberLongType, &address);
        CFArrayAppendValue(stack, number);
        CFRelease(number);
        unsigned long *next = (unsigned long *)(frame[0] & 0xefffffffffffffffUL);
        if (next <= frame) break;
        frame = next;
        if (budget-- == 0) break;
    }
    _callStack = (struct __CFArray *)stack;
}

- (id)callStackReturnAddresses
{
    if (_callStack) return (id)_callStack;
    id empty = (id)CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks);
    return empty ? objc_autorelease(empty) : nil;
}

- (id)callStackSymbols
{
    CFAllocatorRef allocator = kCFAllocatorSystemDefault;
    CFMutableArrayRef symbols = CFArrayCreateMutable(allocator, 0, &kCFTypeArrayCallBacks);
    CFIndex count = _callStack ? CFArrayGetCount(_callStack) : 0;
    for (CFIndex idx = 0; idx < count; idx++) {
        unsigned long address = 0;
        CFNumberGetValue((CFNumberRef)CFArrayGetValueAtIndex(_callStack, idx), kCFNumberLongType, &address);
        Dl_info info;
        const char *image = "???";
        CFStringRef line;
        if (dladdr((void *)address, &info) && info.dli_fname) {
            const char *slash = strrchr(info.dli_fname, '/');
            image = slash ? slash + 1 : info.dli_fname;
            if (info.dli_sname) {
                line = CFStringCreateWithFormat(allocator, NULL, CFSTR("%-4ld%-35s 0x%016lx %s + %lu"), idx, image, address, info.dli_sname, address - (unsigned long)info.dli_saddr);
            } else {
                line = CFStringCreateWithFormat(allocator, NULL, CFSTR("%-4ld%-35s 0x%016lx 0x0 + %lu"), idx, image, address, address - (unsigned long)info.dli_fbase);
            }
        } else {
            line = CFStringCreateWithFormat(allocator, NULL, CFSTR("%-4ld%-35s 0x%016lx 0x0 + %lu"), idx, image, address, address);
        }
        CFArrayAppendValue(symbols, line);
        CFRelease(line);
    }
    return symbols ? objc_autorelease((id)symbols) : nil;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (id)description
{
    return _reason ? _reason : _name;
}

@end

@interface NSLocale : NSObject
- (id)objectForKey:(id)a0;
- (id)displayNameForKey:(id)a0 value:(id)a1;
- (id)localeIdentifier;
- (struct __CFString *)_copyDisplayNameForKey:(id)a0 value:(id)a1;
- (struct __CFDictionary *)_prefs;
- (BOOL)_doesNotRequireSpecialCaseHandling;
- (void)_setDoesNotRequireSpecialCaseHandling;
- (id)copyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

@implementation NSLocale
- (id)objectForKey:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)displayNameForKey:(id)a0 value:(id)a1
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)localeIdentifier
{
    return [self objectForKey:(id)kCFLocaleIdentifierKey];
}

- (struct __CFString *)_copyDisplayNameForKey:(id)a0 value:(id)a1
{
    id name = [self displayNameForKey:a0 value:a1];
    return name ? (id)CFRetain(name) : nil;
}

- (struct __CFDictionary *)_prefs
{
    return 0;
}

- (BOOL)_doesNotRequireSpecialCaseHandling
{
    return NO;
}

- (void)_setDoesNotRequireSpecialCaseHandling
{

}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFLocaleGetTypeID();
}

@end

@interface __NSCFLocale : NSLocale
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (id)objectForKey:(id)a0;
- (id)displayNameForKey:(id)a0 value:(id)a1;
- (id)localeIdentifier;
@end

@implementation __NSCFLocale
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [NSLocale class];
}

- (id)objectForKey:(id)a0
{
    return (id)reefCall_CFLocaleGetValue(self, a0);
}

- (id)displayNameForKey:(id)a0 value:(id)a1
{
    id result = (id)CFLocaleCopyDisplayNameForPropertyValue((CFLocaleRef)self, (CFStringRef)a0, (CFStringRef)a1);
    return result ? objc_autorelease(result) : nil;
}

- (id)localeIdentifier
{
    return (id)reefCall_CFLocaleGetIdentifier(self);
}

@end

@interface NSTimeZone : NSObject
- (id)name;
- (id)data;
- (long)secondsFromGMTForDate:(id)a0;
- (id)abbreviationForDate:(id)a0;
- (BOOL)isDaylightSavingTimeForDate:(id)a0;
- (double)daylightSavingTimeOffsetForDate:(id)a0;
- (id)nextDaylightSavingTimeTransitionAfterDate:(id)a0;
- (id)localizedName:(long)a0 locale:(id)a1;
- (double)_daylightSavingTimeOffsetForAbsoluteTime:(double)a0;
- (double)_nextDaylightSavingTimeTransitionAfterAbsoluteTime:(double)a0;
- (id)copyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

@implementation NSTimeZone
- (id)name
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)data
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (long)secondsFromGMTForDate:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (id)abbreviationForDate:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (BOOL)isDaylightSavingTimeForDate:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (double)daylightSavingTimeOffsetForDate:(id)a0
{
    if ([self isDaylightSavingTimeForDate:a0]) return 3600.0;
    return 0.0;
}

- (id)nextDaylightSavingTimeTransitionAfterDate:(id)a0
{
    return nil;
}

- (id)localizedName:(long)a0 locale:(id)a1
{
    return nil;
}

- (double)_daylightSavingTimeOffsetForAbsoluteTime:(double)a0
{
    CFDateRef date = CFDateCreate(kCFAllocatorSystemDefault, a0);
    double offset = [self daylightSavingTimeOffsetForDate:(id)date];
    CFRelease(date);
    return offset;
}

- (double)_nextDaylightSavingTimeTransitionAfterAbsoluteTime:(double)a0
{
    CFDateRef date = CFDateCreate(kCFAllocatorSystemDefault, a0);
    id next = [self nextDaylightSavingTimeTransitionAfterDate:(id)date];
    CFRelease(date);
    if (next == nil) return 0.0;
    return CFDateGetAbsoluteTime((CFDateRef)next);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFTimeZoneGetTypeID();
}

@end

@interface __NSCFTimeZone : NSTimeZone
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (id)name;
- (id)data;
- (long)secondsFromGMTForDate:(id)a0;
- (id)abbreviationForDate:(id)a0;
- (BOOL)isDaylightSavingTimeForDate:(id)a0;
- (double)daylightSavingTimeOffsetForDate:(id)a0;
- (id)nextDaylightSavingTimeTransitionAfterDate:(id)a0;
- (id)localizedName:(long)a0 locale:(id)a1;
@end

@implementation __NSCFTimeZone
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [NSTimeZone class];
}

- (id)name
{
    return (id)reefCall_CFTimeZoneGetName(self);
}

- (id)data
{
    return (id)reefCall_CFTimeZoneGetData(self);
}

- (long)secondsFromGMTForDate:(id)a0
{
    return (long)CFTimeZoneGetSecondsFromGMT((CFTimeZoneRef)self, CFDateGetAbsoluteTime((CFDateRef)a0));
}

- (id)abbreviationForDate:(id)a0
{
    id result = (id)CFTimeZoneCopyAbbreviation((CFTimeZoneRef)self, CFDateGetAbsoluteTime((CFDateRef)a0));
    return result ? objc_autorelease(result) : nil;
}

- (BOOL)isDaylightSavingTimeForDate:(id)a0
{
    return CFTimeZoneIsDaylightSavingTime((CFTimeZoneRef)self, CFDateGetAbsoluteTime((CFDateRef)a0));
}

- (double)daylightSavingTimeOffsetForDate:(id)a0
{
    return CFTimeZoneGetDaylightSavingTimeOffset((CFTimeZoneRef)self, CFDateGetAbsoluteTime((CFDateRef)a0));
}

- (id)nextDaylightSavingTimeTransitionAfterDate:(id)a0
{
    CFAbsoluteTime next = CFTimeZoneGetNextDaylightSavingTimeTransition((CFTimeZoneRef)self, CFDateGetAbsoluteTime((CFDateRef)a0));
    if (next == 0) return nil;
    id result = (id)CFDateCreate(kCFAllocatorSystemDefault, next);
    return result ? objc_autorelease(result) : nil;
}

- (id)localizedName:(long)a0 locale:(id)a1
{
    id result = (id)CFTimeZoneCopyLocalizedName((CFTimeZoneRef)self, (CFTimeZoneNameStyle)a0, (CFLocaleRef)a1);
    return result ? objc_autorelease(result) : nil;
}

@end

@interface NSCalendar : NSObject
- (id)copyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

@implementation NSCalendar
- (id)copyWithZone:(struct _NSZone *)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFCalendarGetTypeID();
}

@end

@interface __NSCFCalendar : NSCalendar
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation __NSCFCalendar
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [NSCalendar class];
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    CFAllocatorRef allocator = kCFAllocatorSystemDefault;
    CFCalendarRef copy = CFCalendarCreateWithIdentifier(allocator, CFCalendarGetIdentifier((CFCalendarRef)self));
    CFLocaleRef locale = CFCalendarCopyLocale((CFCalendarRef)self);
    CFTimeZoneRef timeZone = CFCalendarCopyTimeZone((CFCalendarRef)self);
    CFCalendarSetLocale(copy, locale);
    CFCalendarSetTimeZone(copy, timeZone);
    CFCalendarSetFirstWeekday(copy, CFCalendarGetFirstWeekday((CFCalendarRef)self));
    CFCalendarSetMinimumDaysInFirstWeek(copy, CFCalendarGetMinimumDaysInFirstWeek((CFCalendarRef)self));
    CFRelease(locale);
    CFRelease(timeZone);
    return (id)copy;
}

@end
#endif

@interface NSRunLoop : NSObject
{
    // Apple's instance variables, in order: Foundation's methods on this class read them
    struct __CFRunLoop * _rl;
    id _dperf;
    id _perft;
    id _info;
    id _ports;
    id _currentMode;
}
- (id)_initWithRl:(struct __CFRunLoop *)rl dperf:(id)dperf perft:(id)perft info:(id)info ports:(id)ports;
- (id)_dperf;
- (id)_perft;
- (id)_info;
- (id)_ports;
- (void)_deallocHelper;
+ (id)runLoopFor:(struct __CFRunLoop *)a0;
+ (id)currentRunLoop;
+ (id)mainRunLoop;
- (id)currentMode;
- (struct __CFRunLoop *)getCFRunLoop;
- (void)addTimer:(id)a0 forMode:(id)a1;
- (void)addPort:(id)a0 forMode:(id)a1;
- (void)removePort:(id)a0 forMode:(id)a1;
- (id)limitDateForMode:(id)a0;
- (void)acceptInputForMode:(id)a0 beforeDate:(id)a1;
- (void)run;
- (void)runUntilDate:(id)a0;
- (BOOL)runMode:(id)a0 beforeDate:(id)a1;
- (void)performInModes:(id)a0 block:(void (^)(void))a1;
- (void)performBlock:(void (^)(void))a0;
- (id)description;
@end

@implementation NSRunLoop
+ (id)runLoopFor:(struct __CFRunLoop *)a0
{
    static pthread_mutex_t runLoopsLock = PTHREAD_MUTEX_INITIALIZER;
    static CFMutableDictionaryRef runLoops;
    pthread_mutex_lock(&runLoopsLock);
    if (!runLoops) runLoops = CFDictionaryCreateMutable(kCFAllocatorSystemDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    NSRunLoop *loop = (NSRunLoop *)CFDictionaryGetValue(runLoops, a0);
    if (!loop) {
        loop = [NSRunLoop alloc];
        loop->_rl = (struct __CFRunLoop *)CFRetain(a0);
        CFDictionarySetValue(runLoops, a0, loop);
        objc_release(loop);
    }
    pthread_mutex_unlock(&runLoopsLock);
    return loop;
}

+ (id)currentRunLoop
{
    return [self runLoopFor:CFRunLoopGetCurrent()];
}

+ (id)mainRunLoop
{
    return [self runLoopFor:CFRunLoopGetMain()];
}

- (id)currentMode
{
    id mode = (id)CFRunLoopCopyCurrentMode(_rl);
    return mode ? objc_autorelease(mode) : nil;
}

- (struct __CFRunLoop *)getCFRunLoop
{
    return _rl;
}

// Foundation's +[NSRunLoop _new:]: the run loop is retained, the collections are handed over
- (id)_initWithRl:(struct __CFRunLoop *)rl dperf:(id)dperf perft:(id)perft info:(id)info ports:(id)ports
{
    _rl = (struct __CFRunLoop *)CFRetain(rl);
    _dperf = dperf;
    _perft = perft;
    _info = info;
    _ports = ports;
    return self;
}

- (id)_dperf { return _dperf; }
- (id)_perft { return _perft; }
- (id)_info { return _info; }
- (id)_ports { return _ports; }

- (void)_deallocHelper
{
    struct __CFRunLoop *rl = _rl;
    id dperf = _dperf, perft = _perft, info = _info, ports = _ports;
    _rl = NULL;
    _dperf = _perft = _info = _ports = nil;
    if (rl) CFRelease(rl);
    objc_release(dperf);
    objc_release(perft);
    objc_release(info);
    objc_release(ports);
}

- (void)addTimer:(id)a0 forMode:(id)a1
{
    CFRunLoopAddTimer(_rl, (CFRunLoopTimerRef)(void *)a0, (CFStringRef)a1);
}

- (void)addPort:(id)a0 forMode:(id)a1
{
    [a0 scheduleInRunLoop:self forMode:a1];
}

- (void)removePort:(id)a0 forMode:(id)a1
{
    [a0 removeFromRunLoop:self forMode:a1];
}

- (id)limitDateForMode:(id)a0
{
    CFAbsoluteTime next = CFRunLoopGetNextTimerFireDate(_rl, (CFStringRef)a0);
    if (next == 0) return nil;
    id date = (id)CFDateCreate(kCFAllocatorSystemDefault, next);
    return date ? objc_autorelease(date) : nil;
}

- (void)acceptInputForMode:(id)a0 beforeDate:(id)a1
{
    double timeout = 0;
    if (a1) timeout = CFDateGetAbsoluteTime((CFDateRef)a1) - CFAbsoluteTimeGetCurrent();
    CFRunLoopRunInMode((CFStringRef)a0, timeout > 0 ? timeout : 0, true);
}

- (void)run
{
    while ([self runMode:(id)kCFRunLoopDefaultMode beforeDate:nil]) {}
}

- (void)runUntilDate:(id)a0
{
    if (a0 == nil) return;
    while (CFDateGetAbsoluteTime((CFDateRef)a0) > CFAbsoluteTimeGetCurrent() && [self runMode:(id)kCFRunLoopDefaultMode beforeDate:a0]) {}
}

- (BOOL)runMode:(id)a0 beforeDate:(id)a1
{
    if (_rl != CFRunLoopGetCurrent()) return 0;
    double timeout = 10000000000.0;
    if (a1) timeout = CFDateGetAbsoluteTime((CFDateRef)a1) - CFAbsoluteTimeGetCurrent();
    void *pool = objc_autoreleasePoolPush();
    SInt32 result = CFRunLoopRunInMode((CFStringRef)a0, timeout > 0 ? timeout : 0, true);
    objc_autoreleasePoolPop(pool);
    return result != kCFRunLoopRunFinished;
}

- (void)performInModes:(id)a0 block:(void (^)(void))a1
{
    CFRunLoopPerformBlock(_rl, (CFTypeRef)a0, a1);
    CFRunLoopWakeUp(_rl);
}

- (void)performBlock:(void (^)(void))a0
{
    CFRunLoopPerformBlock(_rl, kCFRunLoopDefaultMode, a0);
    CFRunLoopWakeUp(_rl);
}

- (id)description
{
    id text = (id)CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("<%s: %p> %@"), object_getClassName(self), self, _rl);
    return text ? objc_autorelease(text) : nil;
}

@end

// The end of a stream error as the CFStreamError the Core Foundation stream functions return (domain 1 is POSIX).
typedef struct { long domain; int error; } ReefStreamError;

@interface NSStream : NSObject
+ (void)getStreamsToHostWithName:(id)a0 port:(long)a1 inputStream:(id *)a2 outputStream:(id *)a3;
+ (void)getStreamsToHost:(id)a0 port:(long)a1 inputStream:(id *)a2 outputStream:(id *)a3;
+ (void)getBoundStreamsWithBufferSize:(unsigned long)a0 inputStream:(id *)a1 outputStream:(id *)a2;
- (void)open;
- (void)close;
- (id)delegate;
- (void)setDelegate:(id)a0;
- (id)propertyForKey:(id)a0;
- (BOOL)setProperty:(id)a0 forKey:(id)a1;
- (void)scheduleInRunLoop:(id)a0 forMode:(id)a1;
- (void)removeFromRunLoop:(id)a0 forMode:(id)a1;
- (unsigned long)streamStatus;
- (id)streamError;
- (ReefStreamError)_cfStreamError;
@end

@implementation NSStream
+ (void)getStreamsToHostWithName:(id)a0 port:(long)a1 inputStream:(id *)a2 outputStream:(id *)a3
{
    CFReadStreamRef readStream = NULL;
    CFWriteStreamRef writeStream = NULL;
    CFStreamCreatePairWithSocketToHost(kCFAllocatorDefault, (CFStringRef)a0, (UInt32)a1, a2 ? &readStream : NULL, a3 ? &writeStream : NULL);
    if (a2) *a2 = readStream ? objc_autorelease((id)readStream) : nil;
    if (a3) *a3 = writeStream ? objc_autorelease((id)writeStream) : nil;
}

+ (void)getStreamsToHost:(id)a0 port:(long)a1 inputStream:(id *)a2 outputStream:(id *)a3
{
    id name = [a0 name];
    if (name == nil) name = [a0 address];
    [self getStreamsToHostWithName:name port:a1 inputStream:a2 outputStream:a3];
}

+ (void)getBoundStreamsWithBufferSize:(unsigned long)a0 inputStream:(id *)a1 outputStream:(id *)a2
{
    CFReadStreamRef readStream = NULL;
    CFWriteStreamRef writeStream = NULL;
    CFStreamCreateBoundPair(kCFAllocatorDefault, &readStream, &writeStream, a0);
    if (a1) *a1 = readStream ? objc_autorelease((id)readStream) : nil;
    else if (readStream) CFRelease(readStream);
    if (a2) *a2 = writeStream ? objc_autorelease((id)writeStream) : nil;
    else if (writeStream) CFRelease(writeStream);
}

- (void)open
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)close
{
    [self doesNotRecognizeSelector:_cmd];
}

- (id)delegate
{
    id delegate = objc_getAssociatedObject(self, &delegateKey);
    return delegate ? delegate : self;
}

- (void)setDelegate:(id)a0
{
    objc_setAssociatedObject(self, &delegateKey, a0 == self ? nil : a0, OBJC_ASSOCIATION_ASSIGN);
}

- (id)propertyForKey:(id)a0
{
    return nil;
}

- (BOOL)setProperty:(id)a0 forKey:(id)a1
{
    return NO;
}

- (void)scheduleInRunLoop:(id)a0 forMode:(id)a1
{

}

- (void)removeFromRunLoop:(id)a0 forMode:(id)a1
{

}

- (unsigned long)streamStatus
{
    return 0;
}

- (id)streamError
{
    return nil;
}

- (ReefStreamError)_cfStreamError
{
    id error = [self streamError];
    ReefStreamError result = {0, 0};
    if (error) {
        result.domain = 1;
        result.error = (int)[error code];
    }
    return result;
}

@end

@interface NSInputStream : NSStream
+ (id)allocWithZone:(struct _NSZone *)a0;
+ (id)inputStreamWithData:(id)a0;
+ (id)inputStreamWithFileAtPath:(id)a0;
+ (id)inputStreamWithURL:(id)a0;
- (id)initWithData:(id)a0;
- (id)initWithURL:(id)a0;
- (id)initWithFileAtPath:(id)a0;
- (long)read:(char *)a0 maxLength:(unsigned long)a1;
- (BOOL)getBuffer:(char * *)a0 length:(unsigned long *)a1;
- (BOOL)hasBytesAvailable;
- (unsigned long)_cfTypeID;
@end

@implementation NSInputStream
+ (id)allocWithZone:(struct _NSZone *)a0
{
    if ([NSInputStream class] != self) return [super allocWithZone:a0];
    static dispatch_once_t once;
    static id placeholder;
    dispatch_once(&once, ^{ placeholder = class_createInstance([__NSPlaceholderInputStream class], 0); });
    return placeholder;
}

+ (id)inputStreamWithData:(id)a0
{
    return objc_autorelease([[self alloc] initWithData:a0]);
}

+ (id)inputStreamWithFileAtPath:(id)a0
{
    return objc_autorelease([[self alloc] initWithFileAtPath:a0]);
}

+ (id)inputStreamWithURL:(id)a0
{
    return objc_autorelease([[self alloc] initWithURL:a0]);
}

- (id)initWithData:(id)a0
{
    return [super init];
}

- (id)initWithURL:(id)a0
{
    return [super init];
}

- (id)initWithFileAtPath:(id)a0
{
    return [self initWithURL:objc_autorelease((id)CFURLCreateWithFileSystemPath(kCFAllocatorDefault, (CFStringRef)a0, kCFURLPOSIXPathStyle, false))];
}

- (long)read:(char *)a0 maxLength:(unsigned long)a1
{
    [self doesNotRecognizeSelector:_cmd];
    return -1;
}

- (BOOL)getBuffer:(char * *)a0 length:(unsigned long *)a1
{
    return NO;
}

- (BOOL)hasBytesAvailable
{
    return NO;
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFReadStreamGetTypeID();
}

@end

@interface NSOutputStream : NSStream
+ (id)allocWithZone:(struct _NSZone *)a0;
+ (id)outputStreamToMemory;
+ (id)outputStreamToBuffer:(char *)a0 capacity:(unsigned long)a1;
+ (id)outputStreamToFileAtPath:(id)a0 append:(BOOL)a1;
+ (id)outputStreamWithURL:(id)a0 append:(BOOL)a1;
- (id)initToMemory;
- (id)initToBuffer:(char *)a0 capacity:(unsigned long)a1;
- (id)initWithURL:(id)a0 append:(BOOL)a1;
- (id)initToFileAtPath:(id)a0 append:(BOOL)a1;
- (long)write:(char *)a0 maxLength:(unsigned long)a1;
- (BOOL)hasSpaceAvailable;
- (unsigned long)_cfTypeID;
@end

@implementation NSOutputStream
+ (id)allocWithZone:(struct _NSZone *)a0
{
    if ([NSOutputStream class] != self) return [super allocWithZone:a0];
    static dispatch_once_t once;
    static id placeholder;
    dispatch_once(&once, ^{ placeholder = class_createInstance([__NSPlaceholderOutputStream class], 0); });
    return placeholder;
}

+ (id)outputStreamToMemory
{
    return objc_autorelease([[self alloc] initToMemory]);
}

+ (id)outputStreamToBuffer:(char *)a0 capacity:(unsigned long)a1
{
    return objc_autorelease([[self alloc] initToBuffer:a0 capacity:a1]);
}

+ (id)outputStreamToFileAtPath:(id)a0 append:(BOOL)a1
{
    return objc_autorelease([[self alloc] initToFileAtPath:a0 append:a1]);
}

+ (id)outputStreamWithURL:(id)a0 append:(BOOL)a1
{
    return objc_autorelease([[self alloc] initWithURL:a0 append:a1]);
}

- (id)initToMemory
{
    return [super init];
}

- (id)initToBuffer:(char *)a0 capacity:(unsigned long)a1
{
    return [super init];
}

- (id)initWithURL:(id)a0 append:(BOOL)a1
{
    return [super init];
}

- (id)initToFileAtPath:(id)a0 append:(BOOL)a1
{
    return [self initWithURL:objc_autorelease((id)CFURLCreateWithFileSystemPath(kCFAllocatorDefault, (CFStringRef)a0, kCFURLPOSIXPathStyle, false)) append:a1];
}

- (long)write:(char *)a0 maxLength:(unsigned long)a1
{
    [self doesNotRecognizeSelector:_cmd];
    return -1;
}

- (BOOL)hasSpaceAvailable
{
    return NO;
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFWriteStreamGetTypeID();
}

@end

@interface __NSPlaceholderInputStream : NSInputStream
- (id)retain;
- (void)release;
- (id)initWithData:(id)a0;
- (id)initWithURL:(id)a0;
- (id)initWithFileAtPath:(id)a0;
@end

@implementation __NSPlaceholderInputStream
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)initWithData:(id)a0
{
    return (id)CFReadStreamCreateWithData(kCFAllocatorDefault, (CFDataRef)(void *)objc_autorelease([a0 copy]));
}

- (id)initWithURL:(id)a0
{
    return (id)CFReadStreamCreateWithFile(kCFAllocatorDefault, (CFURLRef)a0);
}

- (id)initWithFileAtPath:(id)a0
{
    return [self initWithURL:objc_autorelease((id)CFURLCreateWithFileSystemPath(kCFAllocatorDefault, (CFStringRef)a0, kCFURLPOSIXPathStyle, false))];
}

@end

@interface __NSPlaceholderOutputStream : NSOutputStream
- (id)retain;
- (void)release;
- (id)initToMemory;
- (id)initToBuffer:(char *)a0 capacity:(unsigned long)a1;
- (id)initWithURL:(id)a0 append:(BOOL)a1;
- (id)initToFileAtPath:(id)a0 append:(BOOL)a1;
@end

@implementation __NSPlaceholderOutputStream
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)initToMemory
{
    return (id)CFWriteStreamCreateWithAllocatedBuffers(kCFAllocatorDefault, kCFAllocatorDefault);
}

- (id)initToBuffer:(char *)a0 capacity:(unsigned long)a1
{
    return (id)CFWriteStreamCreateWithBuffer(kCFAllocatorDefault, a0, a1);
}

- (id)initWithURL:(id)a0 append:(BOOL)a1
{
    CFWriteStreamRef stream = CFWriteStreamCreateWithFile(kCFAllocatorDefault, (CFURLRef)a0);
    if (stream && a1) CFWriteStreamSetProperty(stream, kCFStreamPropertyAppendToFile, kCFBooleanTrue);
    return (id)stream;
}

- (id)initToFileAtPath:(id)a0 append:(BOOL)a1
{
    return [self initWithURL:objc_autorelease((id)CFURLCreateWithFileSystemPath(kCFAllocatorDefault, (CFStringRef)a0, kCFURLPOSIXPathStyle, false)) append:a1];
}

@end

@interface __NSCFInputStream : NSInputStream
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (void)open;
- (void)close;
- (void)setDelegate:(id)a0;
- (id)propertyForKey:(id)a0;
- (BOOL)setProperty:(id)a0 forKey:(id)a1;
- (void)scheduleInRunLoop:(id)a0 forMode:(id)a1;
- (void)removeFromRunLoop:(id)a0 forMode:(id)a1;
- (unsigned long)streamStatus;
- (id)streamError;
- (void *)_cfStreamError;
- (long)read:(char *)a0 maxLength:(unsigned long)a1;
- (BOOL)getBuffer:(char * *)a0 length:(unsigned long *)a1;
- (BOOL)hasBytesAvailable;
@end

@implementation __NSCFInputStream
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (void)open
{
    reefCall_CFReadStreamOpen(self);
}

- (void)close
{
    reefCall_CFReadStreamClose(self);
}

- (void)setDelegate:(id)a0
{
    [super setDelegate:a0];
    CFStreamClientContext context = {0};
    CFReadStreamSetClient((CFReadStreamRef)self, 0x1f, readCallback, &context);
}

- (id)propertyForKey:(id)a0
{
    id result = (id)CFReadStreamCopyProperty((CFReadStreamRef)self, (CFStringRef)a0);
    return result ? objc_autorelease(result) : nil;
}

- (BOOL)setProperty:(id)a0 forKey:(id)a1
{
    return CFReadStreamSetProperty((CFReadStreamRef)self, (CFStringRef)a1, (CFTypeRef)a0);
}

- (void)scheduleInRunLoop:(id)a0 forMode:(id)a1
{
    CFRunLoopRef loop = (CFRunLoopRef)[a0 getCFRunLoop];
    CFStreamClientContext context = {0};
    CFReadStreamSetClient((CFReadStreamRef)self, 0x1f, readCallback, &context);
    CFReadStreamScheduleWithRunLoop((CFReadStreamRef)self, loop, (CFStringRef)a1);
}

- (void)removeFromRunLoop:(id)a0 forMode:(id)a1
{
    CFReadStreamUnscheduleFromRunLoop((CFReadStreamRef)self, (CFRunLoopRef)[a0 getCFRunLoop], (CFStringRef)a1);
}

- (unsigned long)streamStatus
{
    return (unsigned long)reefCall_CFReadStreamGetStatus(self);
}

- (id)streamError
{
    id result = (id)CFReadStreamCopyError((CFReadStreamRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (void *)_cfStreamError
{
    return (void *)reefCall_CFReadStreamGetError(self);
}

- (long)read:(char *)a0 maxLength:(unsigned long)a1
{
    return (long)reefCall_CFReadStreamRead(self, a0, a1);
}

- (BOOL)getBuffer:(char * *)a0 length:(unsigned long *)a1
{
    CFIndex length = 0;
    const UInt8 *buffer = CFReadStreamGetBuffer((CFReadStreamRef)self, 0, &length);
    BOOL result = 0;
    if (buffer != NULL && length > 0) {
        if (a0) *a0 = (uint8_t *)buffer;
        result = 1;
        if (a1) *a1 = length;
    }
    return result;
}

- (BOOL)hasBytesAvailable
{
    return CFReadStreamHasBytesAvailable((CFReadStreamRef)self);
}

@end

@interface __NSCFOutputStream : NSOutputStream
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (void)open;
- (void)close;
- (void)setDelegate:(id)a0;
- (id)propertyForKey:(id)a0;
- (BOOL)setProperty:(id)a0 forKey:(id)a1;
- (void)scheduleInRunLoop:(id)a0 forMode:(id)a1;
- (void)removeFromRunLoop:(id)a0 forMode:(id)a1;
- (unsigned long)streamStatus;
- (id)streamError;
- (void *)_cfStreamError;
- (long)write:(char *)a0 maxLength:(unsigned long)a1;
- (BOOL)hasSpaceAvailable;
@end

@implementation __NSCFOutputStream
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (void)open
{
    reefCall_CFWriteStreamOpen(self);
}

- (void)close
{
    reefCall_CFWriteStreamClose(self);
}

- (void)setDelegate:(id)a0
{
    [super setDelegate:a0];
    CFStreamClientContext context = {0};
    CFWriteStreamSetClient((CFWriteStreamRef)self, 0x1f, writeCallback, &context);
}

- (id)propertyForKey:(id)a0
{
    id result = (id)CFWriteStreamCopyProperty((CFWriteStreamRef)self, (CFStringRef)a0);
    return result ? objc_autorelease(result) : nil;
}

- (BOOL)setProperty:(id)a0 forKey:(id)a1
{
    return CFWriteStreamSetProperty((CFWriteStreamRef)self, (CFStringRef)a1, (CFTypeRef)a0);
}

- (void)scheduleInRunLoop:(id)a0 forMode:(id)a1
{
    CFRunLoopRef loop = (CFRunLoopRef)[a0 getCFRunLoop];
    CFStreamClientContext context = {0};
    CFWriteStreamSetClient((CFWriteStreamRef)self, 0x1f, writeCallback, &context);
    CFWriteStreamScheduleWithRunLoop((CFWriteStreamRef)self, loop, (CFStringRef)a1);
}

- (void)removeFromRunLoop:(id)a0 forMode:(id)a1
{
    CFWriteStreamUnscheduleFromRunLoop((CFWriteStreamRef)self, (CFRunLoopRef)[a0 getCFRunLoop], (CFStringRef)a1);
}

- (unsigned long)streamStatus
{
    return (unsigned long)reefCall_CFWriteStreamGetStatus(self);
}

- (id)streamError
{
    id result = (id)CFWriteStreamCopyError((CFWriteStreamRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (void *)_cfStreamError
{
    return (void *)reefCall_CFWriteStreamGetError(self);
}

- (long)write:(char *)a0 maxLength:(unsigned long)a1
{
    return (long)reefCall_CFWriteStreamWrite(self, a0, a1);
}

- (BOOL)hasSpaceAvailable
{
    return CFWriteStreamCanAcceptBytes((CFWriteStreamRef)self);
}

@end

// The beginning, end and end of the contents of the line or paragraph around a range of a string, from its characters (any NSString subclass).
static unsigned short reefCharacterAt(id string, long length, long index) {
    return index < 0 || index >= length ? 0 : CFStringGetCharacterAtIndex((CFStringRef)string, index);
}

static int reefIsLineSeparator(unsigned short ch, BOOL lineEndings) {
    if (ch > 0x0d && ch < 0x85) return 0;
    return ch == 0x0a || ch == 0x0d || ch == 0x2029 || (lineEndings && (ch == 0x85 || ch == 0x2028));
}

static void reefLineBounds(id string, long location, long length, long *start, long *end, unsigned long *contentsEnd, BOOL lineEndings) {
    long count = (long)[string length];
    if (start) {
        long first;
        if (location == 0) first = 0;
        else {
            long index = location;
            unsigned short ch = reefCharacterAt(string, count, index);
            index--;
            if (ch == 0x0a && reefCharacterAt(string, count, index) == 0x0d) index--;
            for (;;) {
                if (index < 0) { first = 0; break; }
                if (reefIsLineSeparator(reefCharacterAt(string, count, index), lineEndings)) { first = index + 1; break; }
                index--;
            }
        }
        *start = first;
    }
    if (end || contentsEnd) {
        long endOfContents, separatorLength = 1;
        long index = location + length - (length ? 1 : 0);
        unsigned short ch = reefCharacterAt(string, count, index);
        if (ch == 0x0a) {
            endOfContents = index;
            index--;
            if (reefCharacterAt(string, count, index) == 0x0d) { separatorLength = 2; endOfContents--; }
        } else {
            for (;;) {
                if (reefIsLineSeparator(ch, lineEndings)) {
                    endOfContents = index;
                    index++;
                    if (ch == 0x0d && reefCharacterAt(string, count, index) == 0x0a) separatorLength = 2;
                    break;
                }
                if (index >= count) { endOfContents = count; separatorLength = 0; break; }
                index++;
                ch = reefCharacterAt(string, count, index);
            }
        }
        if (contentsEnd) *contentsEnd = endOfContents;
        if (end) *end = endOfContents + separatorLength;
    }
}

@interface NSString : NSObject
- (unsigned long)length;
- (unsigned short)characterAtIndex:(unsigned long)a0;
- (void)getCharacters:(unsigned short *)a0 range:(NSRange)a1;
- (id)description;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (unsigned short *)_fastCharacterContents;
- (char *)_fastCStringContents:(BOOL)a0;
- (unsigned int)_fastestEncodingInCFStringEncoding;
- (unsigned int)_smallestEncodingInCFStringEncoding;
- (BOOL)_encodingCantBeStoredInEightBitCFString;
- (BOOL)_getCString:(char *)a0 maxLength:(unsigned long)a1 encoding:(unsigned int)a2;
- (struct __CFString *)_createSubstringWithRange:(NSRange)a0;
- (void)getLineStart:(unsigned long *)a0 end:(unsigned long *)a1 contentsEnd:(unsigned long *)a2 forRange:(NSRange)a3;
- (void)getParagraphStart:(unsigned long *)a0 end:(unsigned long *)a1 contentsEnd:(unsigned long *)a2 forRange:(NSRange)a3;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSString
- (unsigned long)length
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (unsigned short)characterAtIndex:(unsigned long)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)getCharacters:(unsigned short *)a0 range:(NSRange)a1
{
    for (unsigned long idx = 0; idx < a1.length; idx++) a0[idx] = [self characterAtIndex:a1.location + idx];
}

- (id)description
{
    return self;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    CFAllocatorRef allocator = kCFAllocatorSystemDefault;
    CFMutableStringRef mutableCopy = CFStringCreateMutableCopy(allocator, 0, (CFStringRef)self);
    CFStringRef copy = CFStringCreateCopy(allocator, mutableCopy);
    CFRelease(mutableCopy);
    return (id)copy;
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (void *)self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (a0 == nil) return 0;
    if (![a0 isKindOfClass:[NSString class]]) return 0;
    return CFStringCompare((CFStringRef)self, (CFStringRef)a0, 0) == 0;
}

- (unsigned long)hash
{
    CFAllocatorRef allocator = kCFAllocatorSystemDefault;
    CFMutableStringRef mutableCopy = CFStringCreateMutableCopy(allocator, 0, (CFStringRef)self);
    CFStringRef copy = CFStringCreateCopy(allocator, mutableCopy);
    CFRelease(mutableCopy);
    unsigned long hash = CFHash(copy);
    CFRelease(copy);
    return hash;
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFStringGetTypeID();
}

- (unsigned short *)_fastCharacterContents
{
    return 0;
}

- (char *)_fastCStringContents:(BOOL)a0
{
    return 0;
}

- (unsigned int)_fastestEncodingInCFStringEncoding
{
    return 0x100;
}

- (unsigned int)_smallestEncodingInCFStringEncoding
{
    unsigned long length = [self length];
    for (unsigned long idx = 0; idx < length; idx++) {
        if ([self characterAtIndex:idx] >= 0x80) return 0x100;
    }
    return 0x600;
}

- (BOOL)_encodingCantBeStoredInEightBitCFString
{
    return [self _smallestEncodingInCFStringEncoding] != 0x600;
}

- (BOOL)_getCString:(char *)a0 maxLength:(unsigned long)a1 encoding:(unsigned int)a2
{
    CFAllocatorRef allocator = kCFAllocatorSystemDefault;
    CFMutableStringRef mutableCopy = CFStringCreateMutableCopy(allocator, 0, (CFStringRef)self);
    CFStringRef copy = CFStringCreateCopy(allocator, mutableCopy);
    CFRelease(mutableCopy);
    Boolean result = CFStringGetCString(copy, a0, a1 + 1, a2);
    CFRelease(copy);
    return result;
}

- (struct __CFString *)_createSubstringWithRange:(NSRange)a0
{
    unichar *buffer = malloc(a0.length * 2 + 1);
    [self getCharacters:buffer range:a0];
    CFStringRef substring = CFStringCreateWithCharacters(kCFAllocatorSystemDefault, buffer, a0.length);
    free(buffer);
    return (id)substring;
}

- (void)getLineStart:(unsigned long *)a0 end:(unsigned long *)a1 contentsEnd:(unsigned long *)a2 forRange:(NSRange)a3
{
    reefLineBounds(self, a3.location, a3.length, (long *)a0, (long *)a1, (unsigned long *)a2, YES);
}

- (void)getParagraphStart:(unsigned long *)a0 end:(unsigned long *)a1 contentsEnd:(unsigned long *)a2 forRange:(NSRange)a3
{
    reefLineBounds(self, a3.location, a3.length, (long *)a0, (long *)a1, (unsigned long *)a2, NO);
}

@end
#endif

@interface NSMutableString : NSString
- (void)replaceCharactersInRange:(NSRange)a0 withString:(id)a1;
- (void)appendString:(id)a0;
- (void)insertString:(id)a0 atIndex:(unsigned long)a1;
- (void)deleteCharactersInRange:(NSRange)a0;
- (void)setString:(id)a0;
- (void)appendCharacters:(unsigned short *)a0 length:(unsigned long)a1;
- (void)_cfAppendCString:(char *)a0 length:(long)a1;
- (unsigned long)replaceOccurrencesOfString:(id)a0 withString:(id)a1 options:(unsigned long)a2 range:(NSRange)a3;
- (void)_cfLowercase:(void *)a0;
- (void)_cfUppercase:(void *)a0;
- (void)_cfCapitalize:(void *)a0;
- (void)_cfNormalize:(long)a0;
- (void)_cfPad:(struct __CFString *)a0 length:(unsigned int)a1 padIndex:(unsigned int)a2;
- (void)_cfTrim:(struct __CFString *)a0;
- (void)_cfTrimWS;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSMutableString
- (void)replaceCharactersInRange:(NSRange)a0 withString:(id)a1
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)appendString:(id)a0
{
    [self replaceCharactersInRange:NSMakeRange([self length], 0) withString:a0];
}

- (void)insertString:(id)a0 atIndex:(unsigned long)a1
{
    [self replaceCharactersInRange:NSMakeRange(a1, 0) withString:a0];
}

- (void)deleteCharactersInRange:(NSRange)a0
{
    [self replaceCharactersInRange:a0 withString:(id)CFSTR("")];
}

- (void)setString:(id)a0
{
    [self replaceCharactersInRange:NSMakeRange(0, [self length]) withString:a0];
}

- (void)appendCharacters:(unsigned short *)a0 length:(unsigned long)a1
{
    CFStringRef string = CFStringCreateWithCharacters(kCFAllocatorSystemDefault, a0, a1);
    [self appendString:(id)string];
    CFRelease(string);
}

- (void)_cfAppendCString:(char *)a0 length:(long)a1
{
    CFStringRef string = CFStringCreateWithBytes(kCFAllocatorSystemDefault, (const UInt8 *)a0, a1, 0x600, false);
    [self appendString:(id)string];
    CFRelease(string);
}

- (unsigned long)replaceOccurrencesOfString:(id)a0 withString:(id)a1 options:(unsigned long)a2 range:(NSRange)a3
{
    if (a2 & 0x400) return [self _reefReplaceMatchesOfPattern:a0 withTemplate:a1 options:a2 range:a3];
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    unsigned long count = CFStringFindAndReplace(copy, (CFStringRef)a0, (CFStringRef)a1, CFRangeMake(a3.location, a3.length), a2);
    if (count) [self setString:(id)copy];
    CFRelease(copy);
    return count;
}

- (void)_cfLowercase:(void *)a0
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringLowercase(copy, (CFLocaleRef)a0);
    [self setString:(id)copy];
    CFRelease(copy);
}

- (void)_cfUppercase:(void *)a0
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringUppercase(copy, (CFLocaleRef)a0);
    [self setString:(id)copy];
    CFRelease(copy);
}

- (void)_cfCapitalize:(void *)a0
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringCapitalize(copy, (CFLocaleRef)a0);
    [self setString:(id)copy];
    CFRelease(copy);
}

- (void)_cfNormalize:(long)a0
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringNormalize(copy, a0);
    [self setString:(id)copy];
    CFRelease(copy);
}

- (void)_cfPad:(struct __CFString *)a0 length:(unsigned int)a1 padIndex:(unsigned int)a2
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringPad(copy, (CFStringRef)a0, a1, a2);
    [self setString:(id)copy];
    CFRelease(copy);
}

- (void)_cfTrim:(struct __CFString *)a0
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringTrim(copy, (CFStringRef)a0);
    [self setString:(id)copy];
    CFRelease(copy);
}

- (void)_cfTrimWS
{
    CFMutableStringRef copy = CFStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (CFStringRef)self);
    CFStringTrimWhitespace(copy);
    [self setString:(id)copy];
    CFRelease(copy);
}

@end
#endif

@interface __NSCFString : NSMutableString
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (unsigned long)length;
- (unsigned short)characterAtIndex:(unsigned long)a0;
- (void)getCharacters:(unsigned short *)a0 range:(NSRange)a1;
- (void)replaceCharactersInRange:(NSRange)a0 withString:(id)a1;
- (void)appendString:(id)a0;
- (void)setString:(id)a0;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFString
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [(REEF_INFO(self) & 1 ? [NSMutableString class] : [NSString class]) class];
}

- (unsigned long)length
{
    return (unsigned long)reefCall_CFStringGetLength(self);
}

- (unsigned short)characterAtIndex:(unsigned long)a0
{
    return (unsigned short)reefCall_CFStringGetCharacterAtIndex(self, a0);
}

- (void)getCharacters:(unsigned short *)a0 range:(NSRange)a1
{
    CFStringGetCharacters((CFStringRef)self, CFRangeMake(a1.location, a1.length), a0);
}

- (void)replaceCharactersInRange:(NSRange)a0 withString:(id)a1
{
    CFStringReplace((CFMutableStringRef)self, CFRangeMake(a0.location, a0.length), (CFStringRef)a1);
}

- (void)appendString:(id)a0
{
    reefCall_CFStringAppend(self, a0);
}

- (void)setString:(id)a0
{
    reefCall_CFStringReplaceAll(self, a0);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFStringCreateCopy(kCFAllocatorSystemDefault, (CFStringRef)self);
}

@end

@interface __NSCFConstantString : __NSCFString
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFConstantString
- (id)retain
{
    return self;
}

- (void)release
{

}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

@end

@interface __NSCFAttributedString : NSObject
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (id)string;
- (unsigned long)length;
- (id)attributesAtIndex:(unsigned long)a0 effectiveRange:(NSRange *)a1;
- (id)attribute:(id)a0 atIndex:(unsigned long)a1 effectiveRange:(NSRange *)a2;
- (id)attributesAtIndex:(unsigned long)a0 longestEffectiveRange:(NSRange *)a1 inRange:(NSRange)a2;
- (id)attribute:(id)a0 atIndex:(unsigned long)a1 longestEffectiveRange:(NSRange *)a2 inRange:(NSRange)a3;
- (struct __CFAttributedString *)_createAttributedSubstringWithRange:(NSRange)a0;
- (void)replaceCharactersInRange:(NSRange)a0 withString:(id)a1;
- (void)replaceCharactersInRange:(NSRange)a0 withAttributedString:(id)a1;
- (void)setAttributes:(id)a0 range:(NSRange)a1;
- (void)addAttributes:(id)a0 range:(NSRange)a1;
- (void)addAttribute:(id)a0 value:(id)a1 range:(NSRange)a2;
- (void)removeAttribute:(id)a0 range:(NSRange)a1;
- (void)beginEditing;
- (void)endEditing;
- (void)_beginHoldingEdits;
- (void)_endHoldingEdits;
- (void)appendAttributedString:(id)a0;
- (void)insertAttributedString:(id)a0 atIndex:(unsigned long)a1;
- (void)deleteCharactersInRange:(NSRange)a0;
- (void)setAttributedString:(id)a0;
- (id)attributedSubstringFromRange:(NSRange)a0;
- (BOOL)isEqualToAttributedString:(id)a0;
@end

@implementation __NSCFAttributedString
- (void)appendAttributedString:(id)a0
{
    [self replaceCharactersInRange:(NSRange){[self length], 0} withAttributedString:a0];
}

- (void)insertAttributedString:(id)a0 atIndex:(unsigned long)a1
{
    [self replaceCharactersInRange:(NSRange){a1, 0} withAttributedString:a0];
}

- (void)deleteCharactersInRange:(NSRange)a0
{
    [self replaceCharactersInRange:a0 withString:(id)CFSTR("")];
}

- (void)setAttributedString:(id)a0
{
    [self replaceCharactersInRange:(NSRange){0, [self length]} withAttributedString:a0];
}

- (id)attributedSubstringFromRange:(NSRange)a0
{
    return [(id)[self _createAttributedSubstringWithRange:a0] autorelease];
}

// the other string may be a subclass of Foundation's or a program's: only its methods are used
- (BOOL)isEqualToAttributedString:(id)a0
{
    if (a0 == self) return 1;
    unsigned long length = [self length];
    if (!a0 || [a0 length] != length || !CFEqual((CFStringRef)[self string], (CFStringRef)[a0 string])) return 0;
    for (unsigned long at = 0; at < length; ) {
        NSRange mine, other;
        id one = [self attributesAtIndex:at effectiveRange:&mine], two = [a0 attributesAtIndex:at effectiveRange:&other];
        if (!CFEqual((CFTypeRef)one, (CFTypeRef)two)) return 0;
        unsigned long a = mine.location + mine.length, b = other.location + other.length;
        at = a < b ? a : b;
    }
    return 1;
}

- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    // a CF one is not a kind of Foundation's NSAttributedString by its superclasses
    if (![a0 respondsToSelector:@selector(attributesAtIndex:effectiveRange:)]) return 0;
    return [self isEqualToAttributedString:a0] != 0;
}

- (Class)classForCoder
{
    return objc_lookUpClass(REEF_INFO(self) & 1 ? "NSAttributedString" : "NSMutableAttributedString");
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFAttributedStringCreateCopy(kCFAllocatorSystemDefault, (void *)self);
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFAttributedStringCreateMutableCopy(kCFAllocatorSystemDefault, 0, (void *)self);
}

- (id)string
{
    return (id)reefCall_CFAttributedStringGetString(self);
}

- (unsigned long)length
{
    return (unsigned long)reefCall_CFAttributedStringGetLength(self);
}

- (id)attributesAtIndex:(unsigned long)a0 effectiveRange:(NSRange *)a1
{
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) <= a0) reefOutOfBounds(self, _cmd);
    CFRange range;
    CFDictionaryRef attributes = CFAttributedStringGetAttributes((CFAttributedStringRef)(void *)self, a0, &range);
    if (a1) *(CFRange *)a1 = range;
    return (id)attributes;
}

- (id)attribute:(id)a0 atIndex:(unsigned long)a1 effectiveRange:(NSRange *)a2
{
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) <= a1) reefOutOfBounds(self, _cmd);
    CFRange range;
    CFTypeRef value = CFAttributedStringGetAttribute((CFAttributedStringRef)(void *)self, a1, (CFStringRef)a0, &range);
    if (a2) *(CFRange *)a2 = range;
    return (id)value;
}

- (id)attributesAtIndex:(unsigned long)a0 longestEffectiveRange:(NSRange *)a1 inRange:(NSRange)a2
{
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) <= a0) reefOutOfBounds(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a2.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a2.location < a2.length) reefOutOfBounds(self, _cmd);
    CFRange range;
    CFDictionaryRef attributes = CFAttributedStringGetAttributesAndLongestEffectiveRange((CFAttributedStringRef)(void *)self, a0, CFRangeMake(a2.location, a2.length), &range);
    if (a1) *(CFRange *)a1 = range;
    return (id)attributes;
}

- (id)attribute:(id)a0 atIndex:(unsigned long)a1 longestEffectiveRange:(NSRange *)a2 inRange:(NSRange)a3
{
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) <= a1) reefOutOfBounds(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a3.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a3.location < a3.length) reefOutOfBounds(self, _cmd);
    CFRange range;
    CFTypeRef value = CFAttributedStringGetAttributeAndLongestEffectiveRange((CFAttributedStringRef)(void *)self, a1, (CFStringRef)a0, CFRangeMake(a3.location, a3.length), &range);
    if (a2) *(CFRange *)a2 = range;
    return (id)value;
}

- (struct __CFAttributedString *)_createAttributedSubstringWithRange:(NSRange)a0
{
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a0.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a0.location < a0.length) reefOutOfBounds(self, _cmd);
    return (id)CFAttributedStringCreateWithSubstring(kCFAllocatorSystemDefault, (CFAttributedStringRef)(void *)self, CFRangeMake(a0.location, a0.length));
}

- (void)replaceCharactersInRange:(NSRange)a0 withString:(id)a1
{
    if (REEF_INFO(self) & 1) __reefRaiseImmutable(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a0.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a0.location < a0.length) reefOutOfBounds(self, _cmd);
    if (a1 == nil) __reefRaiseNil(self, _cmd, "string");
    CFAttributedStringReplaceString((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a0.location, a0.length), (CFStringRef)a1);
}

- (void)replaceCharactersInRange:(NSRange)a0 withAttributedString:(id)a1
{
    if (REEF_INFO(self) & 1) __reefRaiseImmutable(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a0.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a0.location < a0.length) reefOutOfBounds(self, _cmd);
    if (a1 == nil) __reefRaiseNil(self, _cmd, "attributed string");
    CFAttributedStringReplaceAttributedString((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a0.location, a0.length), (CFAttributedStringRef)(void *)a1);
}

- (void)setAttributes:(id)a0 range:(NSRange)a1
{
    if (REEF_INFO(self) & 1) __reefRaiseImmutable(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a1.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a1.location < a1.length) reefOutOfBounds(self, _cmd);
    if (a0) {
        CFAttributedStringSetAttributes((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a1.location, a1.length), (CFDictionaryRef)a0, true);
    } else {
        CFDictionaryRef empty = CFDictionaryCreate(kCFAllocatorSystemDefault, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CFAttributedStringSetAttributes((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a1.location, a1.length), empty, true);
        if (empty) CFRelease(empty);
    }
}

- (void)addAttributes:(id)a0 range:(NSRange)a1
{
    if (REEF_INFO(self) & 1) __reefRaiseImmutable(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a1.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a1.location < a1.length) reefOutOfBounds(self, _cmd);
    if (a0 == nil) __reefRaiseNil(self, _cmd, "attributes");
    CFAttributedStringSetAttributes((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a1.location, a1.length), (CFDictionaryRef)a0, false);
}

- (void)addAttribute:(id)a0 value:(id)a1 range:(NSRange)a2
{
    if (REEF_INFO(self) & 1) __reefRaiseImmutable(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a2.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a2.location < a2.length) reefOutOfBounds(self, _cmd);
    if (a1 == nil) __reefRaiseNil(self, _cmd, "value");
    CFAttributedStringSetAttribute((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a2.location, a2.length), (CFStringRef)a0, (CFTypeRef)a1);
}

- (void)removeAttribute:(id)a0 range:(NSRange)a1
{
    if (REEF_INFO(self) & 1) __reefRaiseImmutable(self, _cmd);
    if (CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) < a1.location || CFAttributedStringGetLength((CFAttributedStringRef)(void *)self) - a1.location < a1.length) reefOutOfBounds(self, _cmd);
    CFAttributedStringRemoveAttribute((CFMutableAttributedStringRef)(void *)self, CFRangeMake(a1.location, a1.length), (CFStringRef)a0);
}

- (void)beginEditing
{
    reefCall_CFAttributedStringBeginEditing(self);
}

- (void)endEditing
{
    reefCall_CFAttributedStringEndEditing(self);
}

- (void)_beginHoldingEdits
{

}

- (void)_endHoldingEdits
{
    
}

@end

@interface NSTimer : NSObject
- (void)invalidate;
- (BOOL)isValid;
- (double)timeInterval;
- (double)tolerance;
- (void)setTolerance:(double)a0;
- (double)_cffireTime;
- (id)fireDate;
- (void)setFireDate:(id)a0;
- (id)userInfo;
- (void)fire;
- (unsigned long)_cfTypeID;
@end

@implementation NSTimer
- (void)invalidate
{
    [self doesNotRecognizeSelector:_cmd];
}

- (BOOL)isValid
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (double)timeInterval
{
    return 0.0;
}

- (double)tolerance
{
    return 0.0;
}

- (void)setTolerance:(double)a0
{

}

- (double)_cffireTime
{
    return [[self fireDate] timeIntervalSinceReferenceDate];
}

- (id)fireDate
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)setFireDate:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (id)userInfo
{
    return nil;
}

- (void)fire
{

}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFRunLoopTimerGetTypeID();
}

@end

@interface __NSCFTimer : NSTimer
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (void)invalidate;
- (BOOL)isValid;
- (double)timeInterval;
- (double)tolerance;
- (void)setTolerance:(double)a0;
- (double)_cffireTime;
- (id)fireDate;
- (void)setFireDate:(id)a0;
- (id)userInfo;
- (void)fire;
@end

@implementation __NSCFTimer
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (void)invalidate
{
    reefCall_CFRunLoopTimerInvalidate(self);
}

- (BOOL)isValid
{
    return CFRunLoopTimerIsValid((CFRunLoopTimerRef)self);
}

- (double)timeInterval
{
    return CFRunLoopTimerGetInterval((CFRunLoopTimerRef)self);
}

- (double)tolerance
{
    return CFRunLoopTimerGetTolerance((CFRunLoopTimerRef)self);
}

- (void)setTolerance:(double)a0
{
    CFRunLoopTimerSetTolerance((CFRunLoopTimerRef)self, a0);
}

- (double)_cffireTime
{
    return CFRunLoopTimerGetNextFireDate((CFRunLoopTimerRef)self);
}

- (id)fireDate
{
    id date = (id)CFDateCreate(kCFAllocatorSystemDefault, CFRunLoopTimerGetNextFireDate((CFRunLoopTimerRef)self));
    return date ? objc_autorelease(date) : nil;
}

- (void)setFireDate:(id)a0
{
    CFRunLoopTimerSetNextFireDate((CFRunLoopTimerRef)self, [a0 timeIntervalSinceReferenceDate]);
}

- (id)userInfo
{
    CFRunLoopTimerContext context = {0};
    CFRunLoopTimerGetContext((CFRunLoopTimerRef)self, &context);
    id info = (id)context.info;
    if ([info respondsToSelector:@selector(_reefUserInfo)]) return [info _reefUserInfo];
    return nil;
}

- (void)fire
{
    if (CFRunLoopTimerIsValid((CFRunLoopTimerRef)self)) {
        CFRunLoopTimerContext context = {0};
        CFRunLoopTimerGetContext((CFRunLoopTimerRef)self, &context);
        id info = objc_retain((id)context.info);
        if ([info respondsToSelector:@selector(_reefFireTimer:)]) [info _reefFireTimer:self];
        objc_release(info);
        if (!(CFRunLoopTimerGetInterval((CFRunLoopTimerRef)self) > 0)) CFRunLoopTimerInvalidate((CFRunLoopTimerRef)self);
    }
}

@end

@interface NSData : NSObject
- (unsigned long)length;
- (void *)bytes;
- (void)getBytes:(void *)a0 range:(NSRange)a1;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
@end

@implementation NSData
- (unsigned long)length
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void *)bytes
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)getBytes:(void *)a0 range:(NSRange)a1
{
    memmove(a0, (const char *)[self bytes] + a1.location, a1.length);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFDataCreate(kCFAllocatorSystemDefault, [self bytes], [self length]);
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFDataCreateMutableCopy(kCFAllocatorSystemDefault, 0, (void *)self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (a0 == nil) return 0;
    if (![a0 isKindOfClass:[NSData class]]) return 0;
    if ([a0 length] != [self length]) return 0;
    return memcmp([self bytes], [a0 bytes], [self length]) == 0;
}

- (unsigned long)hash
{
    CFDataRef copy = CFDataCreate(kCFAllocatorSystemDefault, [self bytes], [self length]);
    unsigned long hash = CFHash(copy);
    CFRelease(copy);
    return hash;
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFDataGetTypeID();
}

@end

@interface NSMutableData : NSData
- (void *)mutableBytes;
- (void)setLength:(unsigned long)a0;
- (void *)bytes;
- (void)increaseLengthBy:(unsigned long)a0;
- (void)appendBytes:(void *)a0 length:(unsigned long)a1;
- (void)replaceBytesInRange:(NSRange)a0 withBytes:(void *)a1 length:(unsigned long)a2;
@end

@implementation NSMutableData
- (void *)mutableBytes
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)setLength:(unsigned long)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void *)bytes
{
    return [self mutableBytes];
}

- (void)increaseLengthBy:(unsigned long)a0
{
    [self setLength:[self length] + a0];
}

- (void)appendBytes:(void *)a0 length:(unsigned long)a1
{
    unsigned long length = [self length];
    [self setLength:length + a1];
    memmove((char *)[self mutableBytes] + length, a0, a1);
}

- (void)replaceBytesInRange:(NSRange)a0 withBytes:(void *)a1 length:(unsigned long)a2
{
    unsigned long length = [self length];
    unsigned long tail = length - a0.length - a0.location;
    if (a2 > a0.length) [self setLength:length + (a2 - a0.length)];
    char *base = (char *)[self mutableBytes] + a0.location;
    memmove(base + a2, base + a0.length, tail);
    if (a1) memmove(base, a1, a2);
    else memset(base, 0, a2);
    if (a2 < a0.length) [self setLength:a2 - a0.length + length];
}

@end

@interface __NSCFData : NSMutableData
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (unsigned long)length;
- (void *)bytes;
- (void)getBytes:(void *)a0 range:(NSRange)a1;
- (void *)mutableBytes;
- (void)setLength:(unsigned long)a0;
- (void)increaseLengthBy:(unsigned long)a0;
- (void)appendBytes:(void *)a0 length:(unsigned long)a1;
- (void)replaceBytesInRange:(NSRange)a0 withBytes:(void *)a1 length:(unsigned long)a2;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFData
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [(REEF_INFO(self) & 1 ? [NSMutableData class] : [NSData class]) class];
}

- (unsigned long)length
{
    return (unsigned long)reefCall_CFDataGetLength(self);
}

- (void *)bytes
{
    return (void *)reefCall_CFDataGetBytePtr(self);
}

- (void)getBytes:(void *)a0 range:(NSRange)a1
{
    CFDataGetBytes((CFDataRef)self, CFRangeMake(a1.location, a1.length), a0);
}

- (void *)mutableBytes
{
    return (void *)reefCall_CFDataGetMutableBytePtr(self);
}

- (void)setLength:(unsigned long)a0
{
    reefCall_CFDataSetLength(self, a0);
}

- (void)increaseLengthBy:(unsigned long)a0
{
    reefCall_CFDataIncreaseLength(self, a0);
}

- (void)appendBytes:(void *)a0 length:(unsigned long)a1
{
    reefCall_CFDataAppendBytes(self, a0, a1);
}

- (void)replaceBytesInRange:(NSRange)a0 withBytes:(void *)a1 length:(unsigned long)a2
{
    CFDataReplaceBytes((CFMutableDataRef)self, CFRangeMake(a0.location, a0.length), a1, a2);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFDataCreateCopy(kCFAllocatorSystemDefault, (CFDataRef)self);
}

@end

@interface NSValue : NSObject
- (char *)objCType;
- (void)getValue:(void *)a0;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSValue
- (char *)objCType
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (void)getValue:(void *)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

@end
#endif


// The value of an NSNumber by its Objective-C type: the kind is 0 for a signed integer, 1 for an unsigned one and 2 for a floating point number.
typedef struct {
    int kind;
    union { long long s; unsigned long long u; double d; } value;
} ReefNumberValue;

static ReefNumberValue reefNumberValue(id number) {
    ReefNumberValue result = {0, {0}};
    const char *type = [number objCType];
    union { long long s; unsigned long long u; float f; double d; } raw = {0};
    [number getValue:&raw];
    if (type == NULL) return result;
    switch (*type) {
    case 'B': result.value.s = *(char *)&raw != 0; break;
    case 'C': result.value.s = *(unsigned char *)&raw; break;
    case 'c': result.value.s = *(signed char *)&raw; break;
    case 'S': result.value.s = *(unsigned short *)&raw; break;
    case 's': result.value.s = *(short *)&raw; break;
    case 'I': result.value.s = *(unsigned int *)&raw; break;
    case 'i': result.value.s = *(int *)&raw; break;
    case 'L': case 'l': case 'q': result.value.s = raw.s; break;
    case 'Q': result.kind = 1; result.value.u = raw.u; break;
    case 'f': result.kind = 2; result.value.d = raw.f; break;
    case 'd': result.kind = 2; result.value.d = raw.d; break;
    default: break;
    }
    return result;
}

@interface NSNumber : NSValue
- (BOOL)charValue;
- (int)intValue;
- (long)longValue;
- (long)longLongValue;
- (long)integerValue;
- (unsigned int)unsignedIntValue;
- (unsigned long)unsignedLongLongValue;
- (unsigned long)unsignedIntegerValue;
- (float)floatValue;
- (double)doubleValue;
- (BOOL)boolValue;
- (id)description;
- (long)_cfNumberType;
- (BOOL)_getValue:(void *)a0 forType:(long)a1;
- (long)compare:(id)a0;
- (long)_reverseCompare:(id)a0;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (id)copyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSNumber
- (BOOL)charValue
{
    ReefNumberValue v = reefNumberValue(self);
    return (char)(v.kind == 2 ? (long long)v.value.d : v.value.s);
}

- (int)intValue
{
    ReefNumberValue v = reefNumberValue(self);
    return (int)(v.kind == 2 ? (long long)v.value.d : v.value.s);
}

- (long)longValue
{
    ReefNumberValue v = reefNumberValue(self);
    return v.kind == 2 ? (long long)v.value.d : v.value.s;
}

- (long)longLongValue
{
    ReefNumberValue v = reefNumberValue(self);
    return v.kind == 2 ? (long long)v.value.d : v.value.s;
}

- (long)integerValue
{
    ReefNumberValue v = reefNumberValue(self);
    return v.kind == 2 ? (long long)v.value.d : v.value.s;
}

- (unsigned int)unsignedIntValue
{
    ReefNumberValue v = reefNumberValue(self);
    return (unsigned int)(v.kind == 2 ? (long long)v.value.d : v.value.s);
}

- (unsigned long)unsignedLongLongValue
{
    ReefNumberValue v = reefNumberValue(self);
    return v.kind == 2 ? (unsigned long long)v.value.d : v.value.u;
}

- (unsigned long)unsignedIntegerValue
{
    return [self unsignedLongLongValue];
}

- (float)floatValue
{
    ReefNumberValue v = reefNumberValue(self);
    double d = v.kind == 1 ? (double)v.value.u : v.kind == 2 ? v.value.d : (double)v.value.s;
    return (float)d;
}

- (double)doubleValue
{
    ReefNumberValue v = reefNumberValue(self);
    double d = v.kind == 1 ? (double)v.value.u : v.kind == 2 ? v.value.d : (double)v.value.s;
    return d;
}

- (BOOL)boolValue
{
    ReefNumberValue v = reefNumberValue(self);
    double d = v.kind == 1 ? (double)v.value.u : v.kind == 2 ? v.value.d : (double)v.value.s;
    return d != 0;
}

- (id)description
{
    const char *type = [self objCType];
    ReefNumberValue v = reefNumberValue(self);
    CFStringRef text;
    if (v.kind == 1) text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%llu"), v.value.u);
    else if (v.kind == 2) text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, type && *type == 'f' ? CFSTR("%.7g") : CFSTR("%.16g"), v.value.d);
    else text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%lld"), v.value.s);
    return text ? objc_autorelease((id)text) : nil;
}

- (long)_cfNumberType
{
    const char *type = [self objCType];
    if (type) {
        switch (*type) {
        case 'B': case 'C': case 'c': return 7;
        case 'S': case 's': return 8;
        case 'I': case 'i': return 9;
        case 'L': case 'l': return 10;
        case 'f': return 12;
        case 'd': return 13;
        }
    }
    return 11;
}

- (BOOL)_getValue:(void *)a0 forType:(long)a1
{
    if (a1 < 1 || a1 > 6) return NO;
    ReefNumberValue v = reefNumberValue(self);
    long long integer = v.kind == 2 ? (long long)v.value.d : v.value.s;
    double real = v.kind == 1 ? (double)v.value.u : v.kind == 2 ? v.value.d : (double)v.value.s;
    switch (a1) {
    case 1: *(char *)a0 = integer; break;
    case 2: *(short *)a0 = integer; break;
    case 3: *(int *)a0 = integer; break;
    case 4: *(long long *)a0 = integer; break;
    case 5: *(float *)a0 = (float)real; break;
    case 6: *(double *)a0 = real; break;
    }
    return YES;
}

- (long)compare:(id)a0
{
    double mine = [self doubleValue];
    double other = [a0 doubleValue];
    if (mine < other) return -1;
    return mine > other;
}

- (long)_reverseCompare:(id)a0
{
    return -[self compare:a0];
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (a0 == nil) return 0;
    if (![a0 isKindOfClass:[NSNumber class]]) return 0;
    return [self compare:a0] == 0;
}

- (unsigned long)hash
{
    ReefNumberValue v = reefNumberValue(self);
    double d = v.kind == 1 ? (double)v.value.u : v.kind == 2 ? v.value.d : (double)v.value.s;
    return _CFHashDouble(d);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFNumberGetTypeID();
}

@end
#endif

@interface __NSCFNumber : NSNumber
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (Class)classForCoder;
- (char *)objCType;
- (void)getValue:(void *)a0;
- (long)longLongValue;
- (double)doubleValue;
- (long)_cfNumberType;
- (BOOL)_getValue:(void *)a0 forType:(long)a1;
- (long)compare:(id)a0;
- (id)description;
@end

@implementation __NSCFNumber
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (Class)classForCoder
{
    return [NSNumber class];
}

- (char *)objCType
{
    switch (_CFNumberGetType2((CFNumberRef)self)) {
    case 1: case 7: return "c";
    case 2: case 8: return "s";
    case 3: case 9: return "i";
    case 5: case 12: return "f";
    case 6: case 13: case 16: return "d";
    case 17: return "Q";
    default: return "q";
    }
}

- (void)getValue:(void *)a0
{
    CFNumberType type = _CFNumberGetType2((CFNumberRef)self);
    if (type == 17) {
        unsigned long long wide[2] = {0, 0};
        CFNumberGetValue((CFNumberRef)self, 17, wide);
        *(unsigned long long *)a0 = wide[1];
        return;
    }
    if ((type & ~4L) == 10 || type == 15) type = 4;
    CFNumberGetValue((CFNumberRef)self, type, a0);
}

- (long)longLongValue
{
    long long value = 0;
    CFNumberGetValue((CFNumberRef)self, kCFNumberLongLongType, &value);
    return value;
}

- (double)doubleValue
{
    double value = 0;
    CFNumberGetValue((CFNumberRef)self, kCFNumberDoubleType, &value);
    return value;
}

- (long)_cfNumberType
{
    return (long)reefCall__CFNumberGetType2(self);
}

- (BOOL)_getValue:(void *)a0 forType:(long)a1
{
    return CFNumberGetValue((CFNumberRef)self, a1, a0);
}

- (long)compare:(id)a0
{
    return (long)reefCall_CFNumberCompare(self, a0, a0);
}

- (id)description
{
    long type = _CFNumberGetType2((CFNumberRef)self);
    CFStringRef text;
    if (type == 17) {
        unsigned long long value = 0;
        [self getValue:&value];
        text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%llu"), value);
    } else if (CFNumberIsFloatType((CFNumberRef)self)) {
        double value = 0;
        CFNumberGetValue((CFNumberRef)self, kCFNumberDoubleType, &value);
        if (type == 5 || type == 12) text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%0.7g"), (double)(float)value);
        else text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%0.16g"), value);
    } else {
        long long value = 0;
        CFNumberGetValue((CFNumberRef)self, kCFNumberLongLongType, &value);
        text = CFStringCreateWithFormat(kCFAllocatorSystemDefault, NULL, CFSTR("%lld"), value);
    }
    return text ? objc_autorelease((id)text) : nil;
}

@end

@interface __NSCFBoolean : NSNumber
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (Class)classForCoder;
- (char *)objCType;
- (void)getValue:(void *)a0;
- (BOOL)boolValue;
- (long)_cfNumberType;
- (id)description;
@end

@implementation __NSCFBoolean
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (Class)classForCoder
{
    return [NSNumber class];
}

- (char *)objCType
{
    return "c";
}

- (void)getValue:(void *)a0
{
    *(char *)a0 = CFBooleanGetValue((CFBooleanRef)self);
}

- (BOOL)boolValue
{
    return CFBooleanGetValue((CFBooleanRef)self);
}

- (long)_cfNumberType
{
    return 7;
}

- (id)description
{
    return (id)(CFBooleanGetValue((CFBooleanRef)self) ? CFSTR("1") : CFSTR("0"));
}

@end

@interface NSCharacterSet : NSObject
- (BOOL)characterIsMember:(unsigned short)a0;
- (BOOL)longCharacterIsMember:(unsigned int)a0;
- (BOOL)hasMemberInPlane:(unsigned char)a0;
- (id)invertedSet;
- (struct __CFCharacterSet *)_expandedCFCharacterSet;
- (struct __CFData *)_retainedBitmapRepresentation;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)mutableCopyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSCharacterSet
- (BOOL)characterIsMember:(unsigned short)a0
{
    [self doesNotRecognizeSelector:_cmd];
    return 0;
}

- (BOOL)longCharacterIsMember:(unsigned int)a0
{
    if (a0 > 0xffff) return 0;
    return [self characterIsMember:(unichar)a0] != 0;
}

- (BOOL)hasMemberInPlane:(unsigned char)a0
{
    return a0 == 0;
}

- (id)invertedSet
{
    id result = (id)CFCharacterSetCreateInvertedSet(kCFAllocatorSystemDefault, (CFCharacterSetRef)[self _expandedCFCharacterSet]);
    return result ? objc_autorelease(result) : nil;
}

- (struct __CFCharacterSet *)_expandedCFCharacterSet
{
    id bitmap = [self _retainedBitmapRepresentation];
    id set = (id)CFCharacterSetCreateWithBitmapRepresentation(kCFAllocatorSystemDefault, (CFDataRef)bitmap);
    CFRelease(bitmap);
    return set ? objc_autorelease(set) : nil;
}

- (struct __CFData *)_retainedBitmapRepresentation
{
    CFMutableDataRef data = CFDataCreateMutable(kCFAllocatorSystemDefault, 0x2000);
    CFDataSetLength(data, 0x2000);
    UInt8 *bytes = CFDataGetMutableBytePtr(data);
    for (unsigned int character = 0; character != 0x10000; character++) {
        if ([self characterIsMember:(unichar)character]) bytes[character >> 3] |= (UInt8)(1 << (character & 7));
    }
    return (id)data;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFCharacterSetCreateCopy(kCFAllocatorSystemDefault, (CFCharacterSetRef)[self _expandedCFCharacterSet]);
}

- (id)mutableCopyWithZone:(struct _NSZone *)a0
{
    return (id)CFCharacterSetCreateMutableCopy(kCFAllocatorSystemDefault, (CFCharacterSetRef)[self _expandedCFCharacterSet]);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFCharacterSetGetTypeID();
}

@end
#endif

@interface NSMutableCharacterSet : NSCharacterSet
- (void)addCharactersInRange:(NSRange)a0;
- (void)removeCharactersInRange:(NSRange)a0;
- (void)addCharactersInString:(id)a0;
- (void)removeCharactersInString:(id)a0;
- (void)formUnionWithCharacterSet:(id)a0;
- (void)formIntersectionWithCharacterSet:(id)a0;
- (void)invert;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSMutableCharacterSet
- (void)addCharactersInRange:(NSRange)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeCharactersInRange:(NSRange)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)addCharactersInString:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)removeCharactersInString:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)formUnionWithCharacterSet:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)formIntersectionWithCharacterSet:(id)a0
{
    [self doesNotRecognizeSelector:_cmd];
}

- (void)invert
{
    [self doesNotRecognizeSelector:_cmd];
}

@end
#endif

@interface __NSCFCharacterSet : NSMutableCharacterSet
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (BOOL)characterIsMember:(unsigned short)a0;
- (BOOL)longCharacterIsMember:(unsigned int)a0;
- (BOOL)hasMemberInPlane:(unsigned char)a0;
- (id)invertedSet;
- (struct __CFCharacterSet *)_expandedCFCharacterSet;
- (struct __CFData *)_retainedBitmapRepresentation;
- (void)addCharactersInRange:(NSRange)a0;
- (void)removeCharactersInRange:(NSRange)a0;
- (void)addCharactersInString:(id)a0;
- (void)removeCharactersInString:(id)a0;
- (void)formUnionWithCharacterSet:(id)a0;
- (void)formIntersectionWithCharacterSet:(id)a0;
- (void)invert;
- (id)copyWithZone:(struct _NSZone *)a0;
@end

@implementation __NSCFCharacterSet
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [(REEF_INFO(self) & 1 ? [NSMutableCharacterSet class] : [NSCharacterSet class]) class];
}

- (BOOL)characterIsMember:(unsigned short)a0
{
    return CFCharacterSetIsCharacterMember((CFCharacterSetRef)self, a0);
}

- (BOOL)longCharacterIsMember:(unsigned int)a0
{
    return CFCharacterSetIsLongCharacterMember((CFCharacterSetRef)self, a0);
}

- (BOOL)hasMemberInPlane:(unsigned char)a0
{
    return CFCharacterSetHasMemberInPlane((CFCharacterSetRef)self, a0);
}

- (id)invertedSet
{
    id result = (id)CFCharacterSetCreateInvertedSet(kCFAllocatorSystemDefault, (CFCharacterSetRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (struct __CFCharacterSet *)_expandedCFCharacterSet
{
    return self;
}

- (struct __CFData *)_retainedBitmapRepresentation
{
    return (id)CFCharacterSetCreateBitmapRepresentation(kCFAllocatorSystemDefault, (CFCharacterSetRef)self);
}

- (void)addCharactersInRange:(NSRange)a0
{
    CFCharacterSetAddCharactersInRange((CFMutableCharacterSetRef)self, CFRangeMake(a0.location, a0.length));
}

- (void)removeCharactersInRange:(NSRange)a0
{
    CFCharacterSetRemoveCharactersInRange((CFMutableCharacterSetRef)self, CFRangeMake(a0.location, a0.length));
}

- (void)addCharactersInString:(id)a0
{
    reefCall_CFCharacterSetAddCharactersInString(self, a0);
}

- (void)removeCharactersInString:(id)a0
{
    reefCall_CFCharacterSetRemoveCharactersInString(self, a0);
}

- (void)formUnionWithCharacterSet:(id)a0
{
    reefCall_CFCharacterSetUnion(self, a0);
}

- (void)formIntersectionWithCharacterSet:(id)a0
{
    reefCall_CFCharacterSetIntersect(self, a0);
}

- (void)invert
{
    reefCall_CFCharacterSetInvert(self);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return (id)CFCharacterSetCreateCopy(kCFAllocatorSystemDefault, (CFCharacterSetRef)self);
}

@end

@interface NSError : NSObject
{
    void * _reserved;
    long _code;
    NSString * _domain;
    NSDictionary * _userInfo;
}
+ (id)errorWithDomain:(id)a0 code:(long)a1 userInfo:(id)a2;
- (id)initWithDomain:(id)a0 code:(long)a1 userInfo:(id)a2;
- (void)dealloc;
- (id)domain;
- (long)code;
- (id)userInfo;
- (id)localizedDescription;
- (id)localizedFailureReason;
- (id)localizedRecoverySuggestion;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (id)copyWithZone:(struct _NSZone *)a0;
- (unsigned long)_cfTypeID;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSError
+ (id)errorWithDomain:(id)a0 code:(long)a1 userInfo:(id)a2
{
    id error = [[self alloc] initWithDomain:a0 code:a1 userInfo:a2];
    return objc_autorelease(error);
}

- (id)initWithDomain:(id)a0 code:(long)a1 userInfo:(id)a2
{
    if (a0 == nil) [NSException raise:NSInvalidArgumentException format:CFSTR("*** -[NSError initWithDomain:code:userInfo:]: nil domain")];
    self = [super init];
    if (self) {
        _domain = [a0 copy];
        _code = a1;
        _userInfo = a2 ? (NSDictionary *)CFDictionaryCreateCopy(kCFAllocatorSystemDefault, (CFDictionaryRef)a2) : nil;
    }
    return self;
}

- (void)dealloc
{
    objc_release((id)_domain);
    objc_release((id)_userInfo);
    [super dealloc];
}

- (id)domain
{
    return _domain;
}

- (long)code
{
    return _code;
}

- (id)userInfo
{
    if (_userInfo) return (id)_userInfo;
    id empty = (id)CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    return empty ? objc_autorelease(empty) : nil;
}

- (id)localizedDescription
{
    id key = (id)kCFErrorLocalizedDescriptionKey;
    id description = [[self userInfo] objectForKey:key];
    if (description) return description;
    void *block = CFErrorCopyCallBackBlockForDomain([self domain]);
    if (block) {
        id (^callback)(id, id) = block;
        description = callback(self, key);
        objc_release(block);
        if (description) return description;
    }
    CFErrorRef error = CFErrorCreate(kCFAllocatorSystemDefault, (CFStringRef)[self domain], [self code], (CFDictionaryRef)[self userInfo]);
    CFStringRef text = CFErrorCopyDescription(error);
    id result = text ? objc_autorelease((id)text) : nil;
    CFRelease(error);
    return result;
}

- (id)localizedFailureReason
{
    id key = (id)kCFErrorLocalizedFailureReasonKey;
    id value = [[self userInfo] objectForKey:key];
    if (value) return value;
    void *block = CFErrorCopyCallBackBlockForDomain([self domain]);
    if (block) {
        id (^callback)(id, id) = block;
        value = callback(self, key);
        objc_release(block);
    }
    return value;
}

- (id)localizedRecoverySuggestion
{
    id key = (id)kCFErrorLocalizedRecoverySuggestionKey;
    id value = [[self userInfo] objectForKey:key];
    if (value) return value;
    void *block = CFErrorCopyCallBackBlockForDomain([self domain]);
    if (block) {
        id (^callback)(id, id) = block;
        value = callback(self, key);
        objc_release(block);
    }
    return value;
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return 1;
    if (![a0 isKindOfClass:[NSError class]]) return 0;
    if ([self code] != [a0 code]) return 0;
    if (!CFEqual((CFTypeRef)[self domain], (CFTypeRef)[a0 domain])) return 0;
    return CFEqual((CFTypeRef)[self userInfo], (CFTypeRef)[a0 userInfo]) != 0;
}

- (unsigned long)hash
{
    return [self code] ^ CFHash((CFTypeRef)[self domain]);
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFErrorGetTypeID();
}

@end
#endif

@interface __NSCFError : NSError
- (id)retain;
- (void)release;
- (unsigned long)retainCount;
- (BOOL)allowsWeakReference;
- (BOOL)retainWeakReference;
- (void)_setWeaklyReferenced;
- (unsigned long)hash;
- (unsigned long)_cfTypeID;
- (BOOL)isEqual:(id)a0;
- (Class)classForCoder;
- (id)copyWithZone:(struct _NSZone *)a0;
- (id)domain;
- (long)code;
- (id)userInfo;
- (id)localizedDescription;
- (id)localizedFailureReason;
- (id)localizedRecoverySuggestion;
@end

@implementation __NSCFError
- (id)retain
{
    return (id)reefCall_CFRetain(self);
}

- (void)release
{
    reefCall_CFRelease(self);
}

- (unsigned long)retainCount
{
    return (unsigned long)reefCall_CFGetRetainCount(self);
}

- (BOOL)allowsWeakReference
{
    return !(unsigned char)reefCall__CFIsDeallocating((long)self);
}

- (BOOL)retainWeakReference
{
    return reefCall__CFTryRetain((long)self) != 0;
}

- (void)_setWeaklyReferenced
{
    reefCall__CFSetWeaklyReferenced(self);
}

- (unsigned long)hash
{
    return (unsigned long)reefCall_CFHash(self);
}

- (unsigned long)_cfTypeID
{
    return (unsigned long)reefCall_CFGetTypeID(self);
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == 0) return 0;
    return (BOOL)reefCall_CFEqual((long)self, (long)a0);
}

- (Class)classForCoder
{
    return [NSError class];
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return objc_retain(self);
}

- (id)domain
{
    return (id)reefCall_CFErrorGetDomain(self);
}

- (long)code
{
    return (long)reefCall_CFErrorGetCode(self);
}

- (id)userInfo
{
    id result = (id)CFErrorCopyUserInfo((CFErrorRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)localizedDescription
{
    id result = (id)CFErrorCopyDescription((CFErrorRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)localizedFailureReason
{
    id result = (id)CFErrorCopyFailureReason((CFErrorRef)self);
    return result ? objc_autorelease(result) : nil;
}

- (id)localizedRecoverySuggestion
{
    id result = (id)CFErrorCopyRecoverySuggestion((CFErrorRef)self);
    return result ? objc_autorelease(result) : nil;
}

@end

@interface NSConstantIntegerNumber : NSNumber
{
    char * _encoding;
    long _value;
}
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (id)copyWithZone:(struct _NSZone *)a0;
- (char *)objCType;
- (void)getValue:(void *)a0;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSConstantIntegerNumber
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

- (char *)objCType
{
    return _encoding;
}

- (void)getValue:(void *)a0
{
    switch (*_encoding) {
    case 'B': case 'C': case 'c': *(char *)a0 = (char)_value; break;
    case 'S': case 's': *(short *)a0 = (short)_value; break;
    case 'I': case 'i': *(int *)a0 = (int)_value; break;
    case 'L': case 'Q': case 'l': case 'q': *(long *)a0 = _value; break;
    default: break;
    }
}

@end
#endif

@interface NSConstantFloatNumber : NSNumber
{
    float _value;
}
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (id)copyWithZone:(struct _NSZone *)a0;
- (char *)objCType;
- (void)getValue:(void *)a0;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSConstantFloatNumber
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

- (char *)objCType
{
    return "f";
}

- (void)getValue:(void *)a0
{
    *(float *)a0 = _value;
}

@end
#endif

@interface NSConstantDoubleNumber : NSNumber
{
    double _value;
}
- (id)retain;
- (void)release;
- (id)autorelease;
- (unsigned long)retainCount;
- (id)copyWithZone:(struct _NSZone *)a0;
- (char *)objCType;
- (void)getValue:(void *)a0;
@end

#ifndef PEAR_APPLE_FOUNDATION	// Apple's Foundation defines this class; with it in the process ours must not
@implementation NSConstantDoubleNumber
- (id)retain
{
    return self;
}

- (void)release
{

}

- (id)autorelease
{
    return self;
}

- (unsigned long)retainCount
{
    return 0xffffffffffffffff;
}

- (id)copyWithZone:(struct _NSZone *)a0
{
    return self;
}

- (char *)objCType
{
    return "d";
}

- (void)getValue:(void *)a0
{
    *(double *)a0 = _value;
}

@end
#endif

@interface NSMethodSignature : NSObject
{
    struct ReefSignature * _signature;
}
+ (id)signatureWithObjCTypes:(char *)a0;
- (void)dealloc;
- (struct ReefSignature *)_reefSignature;
- (unsigned long)numberOfArguments;
- (char *)getArgumentTypeAtIndex:(unsigned long)a0;
- (unsigned long)frameLength;
- (BOOL)isOneway;
- (char *)methodReturnType;
- (unsigned long)methodReturnLength;
- (BOOL)isEqual:(id)a0;
- (unsigned long)hash;
- (id)description;
@end

@implementation NSMethodSignature
+ (id)signatureWithObjCTypes:(char *)a0
{
    struct ReefSignature *signature = reefSignatureCreate(a0);
    if (signature) {
        NSMethodSignature *object = [[self alloc] init];
        object->_signature = signature;
        return [object autorelease];
    }
    [NSException raise:NSInvalidArgumentException format:CFSTR("+[NSMethodSignature signatureWithObjCTypes:]: unsupported type encoding spec '%s'"), a0 ? a0 : "(null)"];
    return nil;
}

- (void)dealloc
{
    reefSignatureDestroy(_signature);
    [super dealloc];
}

- (struct ReefSignature *)_reefSignature
{
    return _signature;
}

- (unsigned long)numberOfArguments
{
    return _signature->argumentCount;
}

- (char *)getArgumentTypeAtIndex:(unsigned long)a0
{
    if (a0 >= _signature->argumentCount) {
        [NSException raise:NSInvalidArgumentException format:CFSTR("-[NSMethodSignature getArgumentTypeAtIndex:]: index (%lu) out of bounds [0, %u]"), a0, _signature->argumentCount ? _signature->argumentCount - 1 : 0];
    }
    return _signature->arguments[a0].type;
}

- (unsigned long)frameLength
{
    return _signature->frameLength + 0x110;
}

- (BOOL)isOneway
{
    return (_signature->result.qualifiers >> 6) & 1;
}

- (char *)methodReturnType
{
    return _signature->result.type;
}

- (unsigned long)methodReturnLength
{
    return _signature->result.size;
}

- (BOOL)isEqual:(id)a0
{
    if (a0 == self) return YES;
    if (![a0 isKindOfClass:[NSMethodSignature class]]) return NO;
    struct ReefSignature *other = ((NSMethodSignature *)a0)->_signature;
    if (other->argumentCount != _signature->argumentCount) return NO;
    if (strcmp(other->result.type, _signature->result.type) != 0) return NO;
    for (unsigned i = 0; i < other->argumentCount; i++) {
        if (strcmp(other->arguments[i].type, _signature->arguments[i].type) != 0) return NO;
    }
    return YES;
}

- (unsigned long)hash
{
    return ((unsigned long)_signature->result.size << 8) ^ _signature->argumentCount;
}

- (id)description
{
    CFStringRef string = CFStringCreateWithFormat(0, 0, CFSTR("<NSMethodSignature: %p> %s"), self, _signature->types);
    return string ? [(id)string autorelease] : nil;
}

@end

@interface NSInvocation : NSObject
{
    NSMethodSignature * _signature;
    struct ReefFrame * _frame;
    void * _result;
    void * * _indirect;
    BOOL _retained;
}
+ (id)invocationWithMethodSignature:(id)a0;
- (id)_initWithMethodSignature:(id)a0 frame:(struct ReefFrame *)a1;
- (void)dealloc;
- (id)methodSignature;
- (void)_checkIndex:(long)a0;
- (void)getArgument:(void *)a0 atIndex:(long)a1;
- (void)setArgument:(void *)a0 atIndex:(long)a1;
- (id)target;
- (void)setTarget:(id)a0;
- (SEL)selector;
- (void)setSelector:(SEL)a0;
- (void)getReturnValue:(void *)a0;
- (void)setReturnValue:(void *)a0;
- (BOOL)argumentsRetained;
- (void)retainArguments;
- (void)invoke;
- (void)invokeWithTarget:(id)a0;
- (void)invokeUsingIMP:(void * *)a0;
- (void)_invokeUsingIMP:(void * *)a0;
- (void)_storeResultInFrame:(struct ReefFrame *)a0;
- (id)description;
@end

extern void objc_msgSend_stret(void);
extern id objc_msgSend(id, SEL, ...);

@implementation NSInvocation
+ (id)invocationWithMethodSignature:(id)a0
{
    if (a0 == nil) {
        [NSException raise:NSInvalidArgumentException format:CFSTR("+[NSInvocation invocationWithMethodSignature:]: method signature argument cannot be nil")];
    }
    return [[[self alloc] _initWithMethodSignature:a0 frame:NULL] autorelease];
}

- (id)_initWithMethodSignature:(id)a0 frame:(struct ReefFrame *)a1
{
    self = [super init];
    if (self == nil) return nil;
    _signature = [a0 retain];
    struct ReefSignature *layout = [a0 _reefSignature];
    posix_memalign((void **)&_frame, 16, sizeof(struct ReefFrame));
    memset(_frame, 0, sizeof(struct ReefFrame));
    _frame->stack = calloc(1, layout->frameLength + 0x10);
    _indirect = calloc(layout->argumentCount + 1, 8);
    if (layout->result.size != 0) {
        posix_memalign(&_result, 16, layout->result.size + 0x10);
        memset(_result, 0, layout->result.size + 0x10);
    }
    if (a1 == NULL) {
        _frame->vectorCount = 8;
    } else {
        memcpy(_frame->integers, a1->integers, sizeof a1->integers);
        _frame->vectorCount = a1->vectorCount;
        memcpy(_frame->vectors, a1->vectors, sizeof a1->vectors);
        memcpy(_frame->stack, a1->stack, layout->frameLength);
    }
    if (layout->resultKind == 1) _frame->integers[0] = (unsigned long)_result;
    for (unsigned i = 0; i < layout->argumentCount; i++) {
        struct ReefValue *argument = &layout->arguments[i];
        if (argument->indirect == 1) {
            _indirect[i] = calloc(1, argument->size);
            if (a1 != NULL) reefFrameGetValue(a1, argument, _indirect[i]);
            if (argument->pieces[0].where == 0) _frame->integers[argument->pieces[0].index] = (unsigned long)_indirect[i];
            else *(void **)(_frame->stack + argument->pieces[0].index) = _indirect[i];
        }
    }
    return self;
}

- (void)dealloc
{
    struct ReefSignature *layout = [_signature _reefSignature];
    if (_retained) {
        for (unsigned i = 0; i < layout->argumentCount; i++) {
            const char *type = layout->arguments[i].type;
            void *value = NULL;
            if (type[0] == '@' || type[0] == '*') {
                reefFrameGetValue(_frame, &layout->arguments[i], &value);
                if (type[0] == '*') free(value);
                else if (type[1] == '?') _Block_release(value);
                else objc_release(value);
            }
        }
    }
    for (unsigned i = 0; i < layout->argumentCount; i++) free(_indirect[i]);
    free(_indirect);
    free(_frame->stack);
    free(_frame);
    free(_result);
    [_signature release];
    [super dealloc];
}

- (id)methodSignature
{
    return _signature;
}

- (void)_checkIndex:(long)a0
{
    struct ReefSignature *layout = [_signature _reefSignature];
    if (a0 < 0 || layout->argumentCount <= a0) {
        [NSException raise:NSInvalidArgumentException format:CFSTR("-[NSInvocation getArgument:atIndex:]: index (%ld) out of bounds [-1, %u]"), a0, layout->argumentCount - 1];
    }
}

- (void)getArgument:(void *)a0 atIndex:(long)a1
{
    if (a1 == -1) {
        [self getReturnValue:a0];
        return;
    }
    [self _checkIndex:a1];
    reefFrameGetValue(_frame, &[_signature _reefSignature]->arguments[a1], a0);
}

- (void)setArgument:(void *)a0 atIndex:(long)a1
{
    if (a1 == -1) {
        [self setReturnValue:a0];
        return;
    }
    [self _checkIndex:a1];
    struct ReefValue *argument = &[_signature _reefSignature]->arguments[a1];
    if (!_retained || (argument->type[0] != '@' && argument->type[0] != '*')) {
        reefFrameSetValue(_frame, argument, a0);
        return;
    }
    void *old = NULL;
    reefFrameGetValue(_frame, argument, &old);
    char *new = *(char **)a0;
    if (argument->type[0] == '*') {
        new = new ? strdup(new) : NULL;
        free(old);
    } else if (argument->type[1] == '?') {
        new = _Block_copy(new);
        _Block_release(old);
    } else {
        objc_retain(new);
        objc_release(old);
    }
    reefFrameSetValue(_frame, argument, &new);
}

- (id)target
{
    id target = nil;
    [self getArgument:&target atIndex:0];
    return target;
}

- (void)setTarget:(id)a0
{
    [self setArgument:&a0 atIndex:0];
}

- (SEL)selector
{
    SEL selector = 0;
    [self getArgument:&selector atIndex:1];
    return selector;
}

- (void)setSelector:(SEL)a0
{
    [self setArgument:&a0 atIndex:1];
}

- (void)getReturnValue:(void *)a0
{
    reefFrameGetResult(_frame, [_signature _reefSignature], a0);
}

- (void)setReturnValue:(void *)a0
{
    reefFrameSetResult(_frame, [_signature _reefSignature], a0);
}

- (BOOL)argumentsRetained
{
    return _retained;
}

- (void)retainArguments
{
    if (_retained) return;
    struct ReefSignature *layout = [_signature _reefSignature];
    for (unsigned i = 0; i < layout->argumentCount; i++) {
        struct ReefValue *argument = &layout->arguments[i];
        if (argument->type[0] == '@' || argument->type[0] == '*') {
            char *value = NULL;
            reefFrameGetValue(_frame, argument, &value);
            if (argument->type[0] == '*') value = value ? strdup(value) : NULL;
            else if (argument->type[1] == '?') value = _Block_copy(value);
            else objc_retain(value);
            reefFrameSetValue(_frame, argument, &value);
        }
    }
    _retained = YES;
}

- (void)invoke
{
    [self _invokeUsingIMP:NULL];
}

- (void)invokeWithTarget:(id)a0
{
    [self setTarget:a0];
    [self invoke];
}

- (void)invokeUsingIMP:(void * *)a0
{
    [self _invokeUsingIMP:a0];
}

- (void)_invokeUsingIMP:(void * *)a0
{
    struct ReefSignature *layout = [_signature _reefSignature];
    // pearOS: a block's signature (@? first) calls the block's function, with the block itself (the target) as the first argument
    int block = a0 == NULL && layout->argumentCount > 0 && layout->arguments[0].type[0] == '@' && layout->arguments[0].type[1] == '?';
    if (!block && layout->argumentCount < (a0 == NULL) + 1) {
        [NSException raise:NSInvalidArgumentException format:CFSTR("-[NSInvocation invoke]: the method signature has no target and selector")];
    }
    if ([self target] == nil) {
        if (layout->result.size == 0) return;
        void *zero = calloc(1, layout->result.size);
        [self setReturnValue:zero];
        free(zero);
        return;
    }
    void *function = layout->resultKind == 1 ? (void *)objc_msgSend_stret : (void *)objc_msgSend;
    if (a0 != NULL) function = a0;
    if (block) {
        struct { void *isa; int flags, reserved; void *invoke; } *literal = (void *)[self target];
        function = literal->invoke;
    }
    reefFrameCall(_frame, layout->frameLength, function, layout->resultKind);
}

- (void)_storeResultInFrame:(struct ReefFrame *)a0
{
    struct ReefSignature *layout = [_signature _reefSignature];
    if (layout->resultKind == 2) {
        memcpy(a0->resultX87, _frame->resultX87, 10);
        a0->x87 = 2;
    } else if (layout->resultKind == 1) {
        a0->resultIntegers[0] = a0->integers[0];
        memcpy((void *)a0->integers[0], _result, layout->result.size);
    } else {
        memcpy(a0->resultIntegers, _frame->resultIntegers, sizeof a0->resultIntegers);
        memcpy(a0->resultVectors, _frame->resultVectors, sizeof a0->resultVectors);
    }
}

- (id)description
{
    CFStringRef string = CFStringCreateWithFormat(0, 0, CFSTR("<NSInvocation: %p>"), self);
    return string ? [(id)string autorelease] : nil;
}

@end

NSString *const reefConstant_NSDefaultRunLoopMode __asm__("_NSDefaultRunLoopMode") = @"kCFRunLoopDefaultMode";
NSString *const reefConstant_NSRunLoopCommonModes __asm__("_NSRunLoopCommonModes") = @"kCFRunLoopCommonModes";
#ifndef CF_APPLE_PATHS	// on the Mac paths CFSocketStream.c defines these
NSString *const reefConstant_kCFStreamPropertyShouldCloseNativeSocket __asm__("_kCFStreamPropertyShouldCloseNativeSocket") = @"kCFStreamPropertyShouldCloseNativeSocket";
NSString *const reefConstant_kCFStreamPropertyAutoErrorOnSystemChange __asm__("_kCFStreamPropertyAutoErrorOnSystemChange") = @"kCFStreamPropertyAutoErrorOnSystemChange";
NSString *const reefConstant_NSStreamSOCKSProxyConfigurationKey __asm__("_NSStreamSOCKSProxyConfigurationKey") = @"kCFStreamPropertySOCKSProxy";
NSString *const reefConstant_kCFStreamPropertySOCKSProxy __asm__("_kCFStreamPropertySOCKSProxy") = @"kCFStreamPropertySOCKSProxy";
NSString *const reefConstant_NSStreamSOCKSProxyHostKey __asm__("_NSStreamSOCKSProxyHostKey") = @"SOCKSProxy";
NSString *const reefConstant_kCFStreamPropertySOCKSProxyHost __asm__("_kCFStreamPropertySOCKSProxyHost") = @"SOCKSProxy";
NSString *const reefConstant_NSStreamSOCKSProxyPortKey __asm__("_NSStreamSOCKSProxyPortKey") = @"SOCKSPort";
NSString *const reefConstant_kCFStreamPropertySOCKSProxyPort __asm__("_kCFStreamPropertySOCKSProxyPort") = @"SOCKSPort";
NSString *const reefConstant_NSStreamSOCKSProxyVersionKey __asm__("_NSStreamSOCKSProxyVersionKey") = @"kCFStreamPropertySOCKSVersion";
NSString *const reefConstant_kCFStreamPropertySOCKSVersion __asm__("_kCFStreamPropertySOCKSVersion") = @"kCFStreamPropertySOCKSVersion";
NSString *const reefConstant_NSStreamSOCKSProxyVersion4 __asm__("_NSStreamSOCKSProxyVersion4") = @"kCFStreamSocketSOCKSVersion4";
NSString *const reefConstant_kCFStreamSocketSOCKSVersion4 __asm__("_kCFStreamSocketSOCKSVersion4") = @"kCFStreamSocketSOCKSVersion4";
NSString *const reefConstant_NSStreamSOCKSProxyVersion5 __asm__("_NSStreamSOCKSProxyVersion5") = @"kCFStreamSocketSOCKSVersion5";
NSString *const reefConstant_kCFStreamSocketSOCKSVersion5 __asm__("_kCFStreamSocketSOCKSVersion5") = @"kCFStreamSocketSOCKSVersion5";
NSString *const reefConstant_NSStreamSOCKSProxyUserKey __asm__("_NSStreamSOCKSProxyUserKey") = @"kCFStreamPropertySOCKSUser";
NSString *const reefConstant_kCFStreamPropertySOCKSUser __asm__("_kCFStreamPropertySOCKSUser") = @"kCFStreamPropertySOCKSUser";
NSString *const reefConstant_NSStreamSOCKSProxyPasswordKey __asm__("_NSStreamSOCKSProxyPasswordKey") = @"kCFStreamPropertySOCKSPassword";
NSString *const reefConstant_kCFStreamPropertySOCKSPassword __asm__("_kCFStreamPropertySOCKSPassword") = @"kCFStreamPropertySOCKSPassword";
NSString *const reefConstant_NSStreamSocketSecurityLevelKey __asm__("_NSStreamSocketSecurityLevelKey") = @"kCFStreamPropertySocketSecurityLevel";
NSString *const reefConstant_kCFStreamPropertySocketSecurityLevel __asm__("_kCFStreamPropertySocketSecurityLevel") = @"kCFStreamPropertySocketSecurityLevel";
NSString *const reefConstant_NSStreamSocketSecurityLevelNone __asm__("_NSStreamSocketSecurityLevelNone") = @"kCFStreamSocketSecurityLevelNone";
NSString *const reefConstant_kCFStreamSocketSecurityLevelNone __asm__("_kCFStreamSocketSecurityLevelNone") = @"kCFStreamSocketSecurityLevelNone";
NSString *const reefConstant_NSStreamSocketSecurityLevelSSLv2 __asm__("_NSStreamSocketSecurityLevelSSLv2") = @"kCFStreamSocketSecurityLevelSSLv2";
NSString *const reefConstant_kCFStreamSocketSecurityLevelSSLv2 __asm__("_kCFStreamSocketSecurityLevelSSLv2") = @"kCFStreamSocketSecurityLevelSSLv2";
NSString *const reefConstant_NSStreamSocketSecurityLevelSSLv3 __asm__("_NSStreamSocketSecurityLevelSSLv3") = @"kCFStreamSocketSecurityLevelSSLv3";
NSString *const reefConstant_kCFStreamSocketSecurityLevelSSLv3 __asm__("_kCFStreamSocketSecurityLevelSSLv3") = @"kCFStreamSocketSecurityLevelSSLv3";
NSString *const reefConstant_NSStreamSocketSecurityLevelTLSv1 __asm__("_NSStreamSocketSecurityLevelTLSv1") = @"kCFStreamSocketSecurityLevelTLSv1";
NSString *const reefConstant_kCFStreamSocketSecurityLevelTLSv1 __asm__("_kCFStreamSocketSecurityLevelTLSv1") = @"kCFStreamSocketSecurityLevelTLSv1";
NSString *const reefConstant_NSStreamSocketSecurityLevelNegotiatedSSL __asm__("_NSStreamSocketSecurityLevelNegotiatedSSL") = @"kCFStreamSocketSecurityLevelNegotiatedSSL";
NSString *const reefConstant_kCFStreamSocketSecurityLevelNegotiatedSSL __asm__("_kCFStreamSocketSecurityLevelNegotiatedSSL") = @"kCFStreamSocketSecurityLevelNegotiatedSSL";
#endif
NSString *const reefConstant_NSGenericException __asm__("_NSGenericException") = @"NSGenericException";
NSString *const reefConstant_NSRangeException __asm__("_NSRangeException") = @"NSRangeException";
NSString *const reefConstant_NSInvalidArgumentException __asm__("_NSInvalidArgumentException") = @"NSInvalidArgumentException";
NSString *const reefConstant_NSInternalInconsistencyException __asm__("_NSInternalInconsistencyException") = @"NSInternalInconsistencyException";
NSString *const reefConstant_NSMallocException __asm__("_NSMallocException") = @"NSMallocException";
NSString *const reefConstant_NSObjectInaccessibleException __asm__("_NSObjectInaccessibleException") = @"NSObjectInaccessibleException";
NSString *const reefConstant_NSObjectNotAvailableException __asm__("_NSObjectNotAvailableException") = @"NSObjectNotAvailableException";
NSString *const reefConstant_NSDestinationInvalidException __asm__("_NSDestinationInvalidException") = @"NSDestinationInvalidException";
NSString *const reefConstant_NSPortTimeoutException __asm__("_NSPortTimeoutException") = @"NSPortTimeoutException";
NSString *const reefConstant_NSInvalidSendPortException __asm__("_NSInvalidSendPortException") = @"NSInvalidSendPortException";
NSString *const reefConstant_NSInvalidReceivePortException __asm__("_NSInvalidReceivePortException") = @"NSInvalidReceivePortException";
NSString *const reefConstant_NSPortSendException __asm__("_NSPortSendException") = @"NSPortSendException";
NSString *const reefConstant_NSPortReceiveException __asm__("_NSPortReceiveException") = @"NSPortReceiveException";
NSString *const reefConstant_NSCharacterConversionException __asm__("_NSCharacterConversionException") = @"NSCharacterConversionException";
NSString *const reefConstant_NSFileHandleOperationException __asm__("_NSFileHandleOperationException") = @"NSFileHandleOperationException";
NSString *const reefConstant_NSStreamSocketSSLErrorDomain __asm__("_NSStreamSocketSSLErrorDomain") = @"NSStreamSocketSSLErrorDomain";
NSString *const reefConstant_NSStreamSOCKSErrorDomain __asm__("_NSStreamSOCKSErrorDomain") = @"NSStreamSOCKSErrorDomain";
NSString *const reefConstant_NSStreamNetworkServiceType __asm__("_NSStreamNetworkServiceType") = @"kCFStreamNetworkServiceType";
NSString *const reefConstant_NSStreamNetworkServiceTypeVoIP __asm__("_NSStreamNetworkServiceTypeVoIP") = @"kCFStreamNetworkServiceTypeVoIP";
NSString *const reefConstant_NSStreamNetworkServiceTypeVideo __asm__("_NSStreamNetworkServiceTypeVideo") = @"kCFStreamNetworkServiceTypeVideo";
NSString *const reefConstant_NSStreamNetworkServiceTypeBackground __asm__("_NSStreamNetworkServiceTypeBackground") = @"kCFStreamNetworkServiceTypeBackground";
NSString *const reefConstant_NSStreamNetworkServiceTypeVoice __asm__("_NSStreamNetworkServiceTypeVoice") = @"kCFStreamNetworkServiceTypeVoice";
NSString *const reefConstant_NSStreamNetworkServiceTypeCallSignaling __asm__("_NSStreamNetworkServiceTypeCallSignaling") = @"kCFStreamNetworkServiceTypeCallSignaling";
NSString *const reefConstant_NSURLNameKey __asm__("_NSURLNameKey") = @"NSURLNameKey";
NSString *const reefConstant_kCFURLNameKey __asm__("_kCFURLNameKey") = @"NSURLNameKey";
NSString *const reefConstant_NSURLLocalizedNameKey __asm__("_NSURLLocalizedNameKey") = @"NSURLLocalizedNameKey";
NSString *const reefConstant_kCFURLLocalizedNameKey __asm__("_kCFURLLocalizedNameKey") = @"NSURLLocalizedNameKey";
NSString *const reefConstant_NSURLIsRegularFileKey __asm__("_NSURLIsRegularFileKey") = @"NSURLIsRegularFileKey";
NSString *const reefConstant_kCFURLIsRegularFileKey __asm__("_kCFURLIsRegularFileKey") = @"NSURLIsRegularFileKey";
NSString *const reefConstant_NSURLIsDirectoryKey __asm__("_NSURLIsDirectoryKey") = @"NSURLIsDirectoryKey";
NSString *const reefConstant_kCFURLIsDirectoryKey __asm__("_kCFURLIsDirectoryKey") = @"NSURLIsDirectoryKey";
NSString *const reefConstant_NSURLIsSymbolicLinkKey __asm__("_NSURLIsSymbolicLinkKey") = @"NSURLIsSymbolicLinkKey";
NSString *const reefConstant_kCFURLIsSymbolicLinkKey __asm__("_kCFURLIsSymbolicLinkKey") = @"NSURLIsSymbolicLinkKey";
NSString *const reefConstant_NSURLIsVolumeKey __asm__("_NSURLIsVolumeKey") = @"NSURLIsVolumeKey";
NSString *const reefConstant_kCFURLIsVolumeKey __asm__("_kCFURLIsVolumeKey") = @"NSURLIsVolumeKey";
NSString *const reefConstant_NSURLIsPackageKey __asm__("_NSURLIsPackageKey") = @"NSURLIsPackageKey";
NSString *const reefConstant_kCFURLIsPackageKey __asm__("_kCFURLIsPackageKey") = @"NSURLIsPackageKey";
NSString *const reefConstant_NSURLIsApplicationKey __asm__("_NSURLIsApplicationKey") = @"_NSURLIsApplicationKey";
NSString *const reefConstant_kCFURLIsApplicationKey __asm__("_kCFURLIsApplicationKey") = @"_NSURLIsApplicationKey";
NSString *const reefConstant_NSURLApplicationIsScriptableKey __asm__("_NSURLApplicationIsScriptableKey") = @"NSURLApplicationIsScriptableKey";
NSString *const reefConstant_kCFURLApplicationIsScriptableKey __asm__("_kCFURLApplicationIsScriptableKey") = @"NSURLApplicationIsScriptableKey";
NSString *const reefConstant_NSURLIsSystemImmutableKey __asm__("_NSURLIsSystemImmutableKey") = @"NSURLIsSystemImmutableKey";
NSString *const reefConstant_kCFURLIsSystemImmutableKey __asm__("_kCFURLIsSystemImmutableKey") = @"NSURLIsSystemImmutableKey";
NSString *const reefConstant_NSURLIsUserImmutableKey __asm__("_NSURLIsUserImmutableKey") = @"NSURLIsUserImmutableKey";
NSString *const reefConstant_kCFURLIsUserImmutableKey __asm__("_kCFURLIsUserImmutableKey") = @"NSURLIsUserImmutableKey";
NSString *const reefConstant_NSURLIsHiddenKey __asm__("_NSURLIsHiddenKey") = @"NSURLIsHiddenKey";
NSString *const reefConstant_kCFURLIsHiddenKey __asm__("_kCFURLIsHiddenKey") = @"NSURLIsHiddenKey";
NSString *const reefConstant_NSURLHasHiddenExtensionKey __asm__("_NSURLHasHiddenExtensionKey") = @"NSURLHasHiddenExtensionKey";
NSString *const reefConstant_kCFURLHasHiddenExtensionKey __asm__("_kCFURLHasHiddenExtensionKey") = @"NSURLHasHiddenExtensionKey";
NSString *const reefConstant_NSURLCreationDateKey __asm__("_NSURLCreationDateKey") = @"NSURLCreationDateKey";
NSString *const reefConstant_kCFURLCreationDateKey __asm__("_kCFURLCreationDateKey") = @"NSURLCreationDateKey";
NSString *const reefConstant_NSURLContentAccessDateKey __asm__("_NSURLContentAccessDateKey") = @"NSURLContentAccessDateKey";
NSString *const reefConstant_kCFURLContentAccessDateKey __asm__("_kCFURLContentAccessDateKey") = @"NSURLContentAccessDateKey";
NSString *const reefConstant_NSURLContentModificationDateKey __asm__("_NSURLContentModificationDateKey") = @"NSURLContentModificationDateKey";
NSString *const reefConstant_kCFURLContentModificationDateKey __asm__("_kCFURLContentModificationDateKey") = @"NSURLContentModificationDateKey";
NSString *const reefConstant_NSURLAttributeModificationDateKey __asm__("_NSURLAttributeModificationDateKey") = @"NSURLAttributeModificationDateKey";
NSString *const reefConstant_kCFURLAttributeModificationDateKey __asm__("_kCFURLAttributeModificationDateKey") = @"NSURLAttributeModificationDateKey";
NSString *const reefConstant_NSURLLinkCountKey __asm__("_NSURLLinkCountKey") = @"NSURLLinkCountKey";
NSString *const reefConstant_kCFURLLinkCountKey __asm__("_kCFURLLinkCountKey") = @"NSURLLinkCountKey";
NSString *const reefConstant_NSURLParentDirectoryURLKey __asm__("_NSURLParentDirectoryURLKey") = @"NSURLParentDirectoryURLKey";
NSString *const reefConstant_kCFURLParentDirectoryURLKey __asm__("_kCFURLParentDirectoryURLKey") = @"NSURLParentDirectoryURLKey";
NSString *const reefConstant_NSURLVolumeURLKey __asm__("_NSURLVolumeURLKey") = @"NSURLVolumeURLKey";
NSString *const reefConstant_kCFURLVolumeURLKey __asm__("_kCFURLVolumeURLKey") = @"NSURLVolumeURLKey";
NSString *const reefConstant_NSURLTypeIdentifierKey __asm__("_NSURLTypeIdentifierKey") = @"NSURLTypeIdentifierKey";
NSString *const reefConstant_kCFURLTypeIdentifierKey __asm__("_kCFURLTypeIdentifierKey") = @"NSURLTypeIdentifierKey";
NSString *const reefConstant_NSURLLocalizedTypeDescriptionKey __asm__("_NSURLLocalizedTypeDescriptionKey") = @"NSURLLocalizedTypeDescriptionKey";
NSString *const reefConstant_kCFURLLocalizedTypeDescriptionKey __asm__("_kCFURLLocalizedTypeDescriptionKey") = @"NSURLLocalizedTypeDescriptionKey";
NSString *const reefConstant_NSURLLabelNumberKey __asm__("_NSURLLabelNumberKey") = @"NSURLLabelNumberKey";
NSString *const reefConstant_kCFURLLabelNumberKey __asm__("_kCFURLLabelNumberKey") = @"NSURLLabelNumberKey";
NSString *const reefConstant_NSURLLabelColorKey __asm__("_NSURLLabelColorKey") = @"NSURLLabelColorKey";
NSString *const reefConstant_kCFURLLabelColorKey __asm__("_kCFURLLabelColorKey") = @"kCFURLLabelColorKey";
NSString *const reefConstant_NSURLLocalizedLabelKey __asm__("_NSURLLocalizedLabelKey") = @"NSURLLocalizedLabelKey";
NSString *const reefConstant_kCFURLLocalizedLabelKey __asm__("_kCFURLLocalizedLabelKey") = @"NSURLLocalizedLabelKey";
NSString *const reefConstant_NSURLEffectiveIconKey __asm__("_NSURLEffectiveIconKey") = @"NSURLEffectiveIconKey";
NSString *const reefConstant_kCFURLEffectiveIconKey __asm__("_kCFURLEffectiveIconKey") = @"kCFURLEffectiveIconKey";
NSString *const reefConstant_NSURLCustomIconKey __asm__("_NSURLCustomIconKey") = @"NSURLCustomIconKey";
NSString *const reefConstant_kCFURLCustomIconKey __asm__("_kCFURLCustomIconKey") = @"kCFURLCustomIconKey";
NSString *const reefConstant_NSURLFileResourceIdentifierKey __asm__("_NSURLFileResourceIdentifierKey") = @"NSURLFileResourceIdentifierKey";
NSString *const reefConstant_kCFURLFileResourceIdentifierKey __asm__("_kCFURLFileResourceIdentifierKey") = @"NSURLFileResourceIdentifierKey";
NSString *const reefConstant_NSURLVolumeIdentifierKey __asm__("_NSURLVolumeIdentifierKey") = @"NSURLVolumeIdentifierKey";
NSString *const reefConstant_kCFURLVolumeIdentifierKey __asm__("_kCFURLVolumeIdentifierKey") = @"NSURLVolumeIdentifierKey";
NSString *const reefConstant_NSURLPreferredIOBlockSizeKey __asm__("_NSURLPreferredIOBlockSizeKey") = @"NSURLPreferredIOBlockSizeKey";
NSString *const reefConstant_kCFURLPreferredIOBlockSizeKey __asm__("_kCFURLPreferredIOBlockSizeKey") = @"NSURLPreferredIOBlockSizeKey";
NSString *const reefConstant_NSURLIsReadableKey __asm__("_NSURLIsReadableKey") = @"NSURLIsReadableKey";
NSString *const reefConstant_kCFURLIsReadableKey __asm__("_kCFURLIsReadableKey") = @"NSURLIsReadableKey";
NSString *const reefConstant_NSURLIsWritableKey __asm__("_NSURLIsWritableKey") = @"NSURLIsWritableKey";
NSString *const reefConstant_kCFURLIsWritableKey __asm__("_kCFURLIsWritableKey") = @"NSURLIsWritableKey";
NSString *const reefConstant_NSURLIsExecutableKey __asm__("_NSURLIsExecutableKey") = @"NSURLIsExecutableKey";
NSString *const reefConstant_kCFURLIsExecutableKey __asm__("_kCFURLIsExecutableKey") = @"NSURLIsExecutableKey";
NSString *const reefConstant_NSURLFileSecurityKey __asm__("_NSURLFileSecurityKey") = @"NSURLFileSecurityKey";
NSString *const reefConstant_kCFURLFileSecurityKey __asm__("_kCFURLFileSecurityKey") = @"NSURLFileSecurityKey";
NSString *const reefConstant_NSURLIsExcludedFromBackupKey __asm__("_NSURLIsExcludedFromBackupKey") = @"NSURLIsExcludedFromBackupKey";
NSString *const reefConstant_kCFURLIsExcludedFromBackupKey __asm__("_kCFURLIsExcludedFromBackupKey") = @"NSURLIsExcludedFromBackupKey";
NSString *const reefConstant_NSURLTagNamesKey __asm__("_NSURLTagNamesKey") = @"NSURLTagNamesKey";
NSString *const reefConstant_kCFURLTagNamesKey __asm__("_kCFURLTagNamesKey") = @"NSURLTagNamesKey";
NSString *const reefConstant_NSURLPathKey __asm__("_NSURLPathKey") = @"_NSURLPathKey";
NSString *const reefConstant_kCFURLPathKey __asm__("_kCFURLPathKey") = @"_NSURLPathKey";
NSString *const reefConstant_NSURLCanonicalPathKey __asm__("_NSURLCanonicalPathKey") = @"NSURLCanonicalPathKey";
NSString *const reefConstant_kCFURLCanonicalPathKey __asm__("_kCFURLCanonicalPathKey") = @"NSURLCanonicalPathKey";
NSString *const reefConstant_NSURLIsMountTriggerKey __asm__("_NSURLIsMountTriggerKey") = @"NSURLIsMountTriggerKey";
NSString *const reefConstant_kCFURLIsMountTriggerKey __asm__("_kCFURLIsMountTriggerKey") = @"NSURLIsMountTriggerKey";
NSString *const reefConstant_NSURLGenerationIdentifierKey __asm__("_NSURLGenerationIdentifierKey") = @"NSURLGenerationIdentifierKey";
NSString *const reefConstant_kCFURLGenerationIdentifierKey __asm__("_kCFURLGenerationIdentifierKey") = @"NSURLGenerationIdentifierKey";
NSString *const reefConstant_NSURLDocumentIdentifierKey __asm__("_NSURLDocumentIdentifierKey") = @"NSURLDocumentIdentifierKey";
NSString *const reefConstant_kCFURLDocumentIdentifierKey __asm__("_kCFURLDocumentIdentifierKey") = @"NSURLDocumentIdentifierKey";
NSString *const reefConstant_NSURLAddedToDirectoryDateKey __asm__("_NSURLAddedToDirectoryDateKey") = @"NSURLAddedToDirectoryDateKey";
NSString *const reefConstant_kCFURLAddedToDirectoryDateKey __asm__("_kCFURLAddedToDirectoryDateKey") = @"NSURLAddedToDirectoryDateKey";
NSString *const reefConstant_NSURLQuarantinePropertiesKey __asm__("_NSURLQuarantinePropertiesKey") = @"NSURLQuarantinePropertiesKey";
NSString *const reefConstant_kCFURLQuarantinePropertiesKey __asm__("_kCFURLQuarantinePropertiesKey") = @"NSURLQuarantinePropertiesKey";
NSString *const reefConstant_NSURLFileResourceTypeKey __asm__("_NSURLFileResourceTypeKey") = @"NSURLFileResourceTypeKey";
NSString *const reefConstant_kCFURLFileResourceTypeKey __asm__("_kCFURLFileResourceTypeKey") = @"NSURLFileResourceTypeKey";
NSString *const reefConstant_NSURLFileResourceTypeNamedPipe __asm__("_NSURLFileResourceTypeNamedPipe") = @"NSURLFileResourceTypeNamedPipe";
NSString *const reefConstant_kCFURLFileResourceTypeNamedPipe __asm__("_kCFURLFileResourceTypeNamedPipe") = @"NSURLFileResourceTypeNamedPipe";
NSString *const reefConstant_NSURLFileResourceTypeCharacterSpecial __asm__("_NSURLFileResourceTypeCharacterSpecial") = @"NSURLFileResourceTypeCharacterSpecial";
NSString *const reefConstant_kCFURLFileResourceTypeCharacterSpecial __asm__("_kCFURLFileResourceTypeCharacterSpecial") = @"NSURLFileResourceTypeCharacterSpecial";
NSString *const reefConstant_NSURLFileResourceTypeDirectory __asm__("_NSURLFileResourceTypeDirectory") = @"NSURLFileResourceTypeDirectory";
NSString *const reefConstant_kCFURLFileResourceTypeDirectory __asm__("_kCFURLFileResourceTypeDirectory") = @"NSURLFileResourceTypeDirectory";
NSString *const reefConstant_NSURLFileResourceTypeBlockSpecial __asm__("_NSURLFileResourceTypeBlockSpecial") = @"NSURLFileResourceTypeBlockSpecial";
NSString *const reefConstant_kCFURLFileResourceTypeBlockSpecial __asm__("_kCFURLFileResourceTypeBlockSpecial") = @"NSURLFileResourceTypeBlockSpecial";
NSString *const reefConstant_NSURLFileResourceTypeRegular __asm__("_NSURLFileResourceTypeRegular") = @"NSURLFileResourceTypeRegular";
NSString *const reefConstant_kCFURLFileResourceTypeRegular __asm__("_kCFURLFileResourceTypeRegular") = @"NSURLFileResourceTypeRegular";
NSString *const reefConstant_NSURLFileResourceTypeSymbolicLink __asm__("_NSURLFileResourceTypeSymbolicLink") = @"NSURLFileResourceTypeSymbolicLink";
NSString *const reefConstant_kCFURLFileResourceTypeSymbolicLink __asm__("_kCFURLFileResourceTypeSymbolicLink") = @"NSURLFileResourceTypeSymbolicLink";
NSString *const reefConstant_NSURLFileResourceTypeSocket __asm__("_NSURLFileResourceTypeSocket") = @"NSURLFileResourceTypeSocket";
NSString *const reefConstant_kCFURLFileResourceTypeSocket __asm__("_kCFURLFileResourceTypeSocket") = @"NSURLFileResourceTypeSocket";
NSString *const reefConstant_NSURLFileResourceTypeUnknown __asm__("_NSURLFileResourceTypeUnknown") = @"NSURLFileResourceTypeUnknown";
NSString *const reefConstant_kCFURLFileResourceTypeUnknown __asm__("_kCFURLFileResourceTypeUnknown") = @"NSURLFileResourceTypeUnknown";
NSString *const reefConstant_NSURLFileSizeKey __asm__("_NSURLFileSizeKey") = @"NSURLFileSizeKey";
NSString *const reefConstant_kCFURLFileSizeKey __asm__("_kCFURLFileSizeKey") = @"NSURLFileSizeKey";
NSString *const reefConstant_NSURLFileAllocatedSizeKey __asm__("_NSURLFileAllocatedSizeKey") = @"NSURLFileAllocatedSizeKey";
NSString *const reefConstant_kCFURLFileAllocatedSizeKey __asm__("_kCFURLFileAllocatedSizeKey") = @"NSURLFileAllocatedSizeKey";
NSString *const reefConstant_NSURLTotalFileSizeKey __asm__("_NSURLTotalFileSizeKey") = @"NSURLTotalFileSizeKey";
NSString *const reefConstant_kCFURLTotalFileSizeKey __asm__("_kCFURLTotalFileSizeKey") = @"NSURLTotalFileSizeKey";
NSString *const reefConstant_NSURLTotalFileAllocatedSizeKey __asm__("_NSURLTotalFileAllocatedSizeKey") = @"NSURLTotalFileAllocatedSizeKey";
NSString *const reefConstant_kCFURLTotalFileAllocatedSizeKey __asm__("_kCFURLTotalFileAllocatedSizeKey") = @"NSURLTotalFileAllocatedSizeKey";
NSString *const reefConstant_NSURLIsAliasFileKey __asm__("_NSURLIsAliasFileKey") = @"NSURLIsAliasFileKey";
NSString *const reefConstant_kCFURLIsAliasFileKey __asm__("_kCFURLIsAliasFileKey") = @"NSURLIsAliasFileKey";
NSString *const reefConstant_NSURLFileProtectionKey __asm__("_NSURLFileProtectionKey") = @"NSURLFileProtectionKey";
NSString *const reefConstant_kCFURLFileProtectionKey __asm__("_kCFURLFileProtectionKey") = @"NSURLFileProtectionKey";
NSString *const reefConstant_NSURLFileProtectionNone __asm__("_NSURLFileProtectionNone") = @"NSURLFileProtectionNone";
NSString *const reefConstant_kCFURLFileProtectionNone __asm__("_kCFURLFileProtectionNone") = @"NSURLFileProtectionNone";
NSString *const reefConstant_NSURLFileProtectionComplete __asm__("_NSURLFileProtectionComplete") = @"NSURLFileProtectionComplete";
NSString *const reefConstant_kCFURLFileProtectionComplete __asm__("_kCFURLFileProtectionComplete") = @"NSURLFileProtectionComplete";
NSString *const reefConstant_NSURLFileProtectionCompleteUnlessOpen __asm__("_NSURLFileProtectionCompleteUnlessOpen") = @"NSURLFileProtectionCompleteUnlessOpen";
NSString *const reefConstant_kCFURLFileProtectionCompleteUnlessOpen __asm__("_kCFURLFileProtectionCompleteUnlessOpen") = @"NSURLFileProtectionCompleteUnlessOpen";
NSString *const reefConstant_NSURLFileProtectionCompleteUntilFirstUserAuthentication __asm__("_NSURLFileProtectionCompleteUntilFirstUserAuthentication") = @"NSURLFileProtectionCompleteUntilFirstUserAuthentication";
NSString *const reefConstant_kCFURLFileProtectionCompleteUntilFirstUserAuthentication __asm__("_kCFURLFileProtectionCompleteUntilFirstUserAuthentication") = @"NSURLFileProtectionCompleteUntilFirstUserAuthentication";
NSString *const reefConstant_NSURLVolumeLocalizedFormatDescriptionKey __asm__("_NSURLVolumeLocalizedFormatDescriptionKey") = @"NSURLVolumeLocalizedFormatDescriptionKey";
NSString *const reefConstant_kCFURLVolumeLocalizedFormatDescriptionKey __asm__("_kCFURLVolumeLocalizedFormatDescriptionKey") = @"NSURLVolumeLocalizedFormatDescriptionKey";
NSString *const reefConstant_NSURLVolumeTotalCapacityKey __asm__("_NSURLVolumeTotalCapacityKey") = @"NSURLVolumeTotalCapacityKey";
NSString *const reefConstant_kCFURLVolumeTotalCapacityKey __asm__("_kCFURLVolumeTotalCapacityKey") = @"NSURLVolumeTotalCapacityKey";
NSString *const reefConstant_NSURLVolumeAvailableCapacityKey __asm__("_NSURLVolumeAvailableCapacityKey") = @"NSURLVolumeAvailableCapacityKey";
NSString *const reefConstant_kCFURLVolumeAvailableCapacityKey __asm__("_kCFURLVolumeAvailableCapacityKey") = @"NSURLVolumeAvailableCapacityKey";
NSString *const reefConstant_NSURLVolumeAvailableCapacityForImportantUsageKey __asm__("_NSURLVolumeAvailableCapacityForImportantUsageKey") = @"NSURLVolumeAvailableCapacityForImportantUsageKey";
NSString *const reefConstant_kCFURLVolumeAvailableCapacityForImportantUsageKey __asm__("_kCFURLVolumeAvailableCapacityForImportantUsageKey") = @"NSURLVolumeAvailableCapacityForImportantUsageKey";
NSString *const reefConstant_NSURLVolumeAvailableCapacityForOpportunisticUsageKey __asm__("_NSURLVolumeAvailableCapacityForOpportunisticUsageKey") = @"NSURLVolumeAvailableCapacityForOpportunisticUsageKey";
NSString *const reefConstant_kCFURLVolumeAvailableCapacityForOpportunisticUsageKey __asm__("_kCFURLVolumeAvailableCapacityForOpportunisticUsageKey") = @"NSURLVolumeAvailableCapacityForOpportunisticUsageKey";
NSString *const reefConstant_NSURLVolumeResourceCountKey __asm__("_NSURLVolumeResourceCountKey") = @"NSURLVolumeResourceCountKey";
NSString *const reefConstant_kCFURLVolumeResourceCountKey __asm__("_kCFURLVolumeResourceCountKey") = @"NSURLVolumeResourceCountKey";
NSString *const reefConstant_NSURLVolumeSupportsPersistentIDsKey __asm__("_NSURLVolumeSupportsPersistentIDsKey") = @"NSURLVolumeSupportsPersistentIDsKey";
NSString *const reefConstant_kCFURLVolumeSupportsPersistentIDsKey __asm__("_kCFURLVolumeSupportsPersistentIDsKey") = @"NSURLVolumeSupportsPersistentIDsKey";
NSString *const reefConstant_NSURLVolumeSupportsSymbolicLinksKey __asm__("_NSURLVolumeSupportsSymbolicLinksKey") = @"NSURLVolumeSupportsSymbolicLinksKey";
NSString *const reefConstant_kCFURLVolumeSupportsSymbolicLinksKey __asm__("_kCFURLVolumeSupportsSymbolicLinksKey") = @"NSURLVolumeSupportsSymbolicLinksKey";
NSString *const reefConstant_NSURLVolumeSupportsHardLinksKey __asm__("_NSURLVolumeSupportsHardLinksKey") = @"NSURLVolumeSupportsHardLinksKey";
NSString *const reefConstant_kCFURLVolumeSupportsHardLinksKey __asm__("_kCFURLVolumeSupportsHardLinksKey") = @"NSURLVolumeSupportsHardLinksKey";
NSString *const reefConstant_NSURLVolumeSupportsJournalingKey __asm__("_NSURLVolumeSupportsJournalingKey") = @"NSURLVolumeSupportsJournalingKey";
NSString *const reefConstant_kCFURLVolumeSupportsJournalingKey __asm__("_kCFURLVolumeSupportsJournalingKey") = @"NSURLVolumeSupportsJournalingKey";
NSString *const reefConstant_NSURLVolumeIsJournalingKey __asm__("_NSURLVolumeIsJournalingKey") = @"NSURLVolumeIsJournalingKey";
NSString *const reefConstant_kCFURLVolumeIsJournalingKey __asm__("_kCFURLVolumeIsJournalingKey") = @"NSURLVolumeIsJournalingKey";
NSString *const reefConstant_NSURLVolumeSupportsSparseFilesKey __asm__("_NSURLVolumeSupportsSparseFilesKey") = @"NSURLVolumeSupportsSparseFilesKey";
NSString *const reefConstant_kCFURLVolumeSupportsSparseFilesKey __asm__("_kCFURLVolumeSupportsSparseFilesKey") = @"NSURLVolumeSupportsSparseFilesKey";
NSString *const reefConstant_NSURLVolumeSupportsZeroRunsKey __asm__("_NSURLVolumeSupportsZeroRunsKey") = @"NSURLVolumeSupportsZeroRunsKey";
NSString *const reefConstant_kCFURLVolumeSupportsZeroRunsKey __asm__("_kCFURLVolumeSupportsZeroRunsKey") = @"NSURLVolumeSupportsZeroRunsKey";
NSString *const reefConstant_NSURLVolumeSupportsCaseSensitiveNamesKey __asm__("_NSURLVolumeSupportsCaseSensitiveNamesKey") = @"NSURLVolumeSupportsCaseSensitiveNamesKey";
NSString *const reefConstant_kCFURLVolumeSupportsCaseSensitiveNamesKey __asm__("_kCFURLVolumeSupportsCaseSensitiveNamesKey") = @"NSURLVolumeSupportsCaseSensitiveNamesKey";
NSString *const reefConstant_NSURLVolumeSupportsCasePreservedNamesKey __asm__("_NSURLVolumeSupportsCasePreservedNamesKey") = @"NSURLVolumeSupportsCasePreservedNamesKey";
NSString *const reefConstant_kCFURLVolumeSupportsCasePreservedNamesKey __asm__("_kCFURLVolumeSupportsCasePreservedNamesKey") = @"NSURLVolumeSupportsCasePreservedNamesKey";
NSString *const reefConstant_NSURLVolumeSupportsRootDirectoryDatesKey __asm__("_NSURLVolumeSupportsRootDirectoryDatesKey") = @"NSURLVolumeSupportsRootDirectoryDatesKey";
NSString *const reefConstant_kCFURLVolumeSupportsRootDirectoryDatesKey __asm__("_kCFURLVolumeSupportsRootDirectoryDatesKey") = @"NSURLVolumeSupportsRootDirectoryDatesKey";
NSString *const reefConstant_NSURLVolumeSupportsVolumeSizesKey __asm__("_NSURLVolumeSupportsVolumeSizesKey") = @"NSURLVolumeSupportsVolumeSizesKey";
NSString *const reefConstant_kCFURLVolumeSupportsVolumeSizesKey __asm__("_kCFURLVolumeSupportsVolumeSizesKey") = @"NSURLVolumeSupportsVolumeSizesKey";
NSString *const reefConstant_NSURLVolumeSupportsRenamingKey __asm__("_NSURLVolumeSupportsRenamingKey") = @"NSURLVolumeSupportsRenamingKey";
NSString *const reefConstant_kCFURLVolumeSupportsRenamingKey __asm__("_kCFURLVolumeSupportsRenamingKey") = @"NSURLVolumeSupportsRenamingKey";
NSString *const reefConstant_NSURLVolumeSupportsAdvisoryFileLockingKey __asm__("_NSURLVolumeSupportsAdvisoryFileLockingKey") = @"NSURLVolumeSupportsAdvisoryFileLockingKey";
NSString *const reefConstant_kCFURLVolumeSupportsAdvisoryFileLockingKey __asm__("_kCFURLVolumeSupportsAdvisoryFileLockingKey") = @"NSURLVolumeSupportsAdvisoryFileLockingKey";
NSString *const reefConstant_NSURLVolumeSupportsExtendedSecurityKey __asm__("_NSURLVolumeSupportsExtendedSecurityKey") = @"NSURLVolumeSupportsExtendedSecurityKey";
NSString *const reefConstant_kCFURLVolumeSupportsExtendedSecurityKey __asm__("_kCFURLVolumeSupportsExtendedSecurityKey") = @"NSURLVolumeSupportsExtendedSecurityKey";
NSString *const reefConstant_NSURLVolumeIsBrowsableKey __asm__("_NSURLVolumeIsBrowsableKey") = @"NSURLVolumeIsBrowsableKey";
NSString *const reefConstant_kCFURLVolumeIsBrowsableKey __asm__("_kCFURLVolumeIsBrowsableKey") = @"NSURLVolumeIsBrowsableKey";
NSString *const reefConstant_NSURLVolumeMaximumFileSizeKey __asm__("_NSURLVolumeMaximumFileSizeKey") = @"NSURLVolumeMaximumFileSizeKey";
NSString *const reefConstant_kCFURLVolumeMaximumFileSizeKey __asm__("_kCFURLVolumeMaximumFileSizeKey") = @"NSURLVolumeMaximumFileSizeKey";
NSString *const reefConstant_NSURLVolumeIsEjectableKey __asm__("_NSURLVolumeIsEjectableKey") = @"NSURLVolumeIsEjectableKey";
NSString *const reefConstant_kCFURLVolumeIsEjectableKey __asm__("_kCFURLVolumeIsEjectableKey") = @"NSURLVolumeIsEjectableKey";
NSString *const reefConstant_NSURLVolumeIsRemovableKey __asm__("_NSURLVolumeIsRemovableKey") = @"NSURLVolumeIsRemovableKey";
NSString *const reefConstant_kCFURLVolumeIsRemovableKey __asm__("_kCFURLVolumeIsRemovableKey") = @"NSURLVolumeIsRemovableKey";
NSString *const reefConstant_NSURLVolumeIsInternalKey __asm__("_NSURLVolumeIsInternalKey") = @"NSURLVolumeIsInternalKey";
NSString *const reefConstant_kCFURLVolumeIsInternalKey __asm__("_kCFURLVolumeIsInternalKey") = @"NSURLVolumeIsInternalKey";
NSString *const reefConstant_NSURLVolumeIsAutomountedKey __asm__("_NSURLVolumeIsAutomountedKey") = @"NSURLVolumeIsAutomountedKey";
NSString *const reefConstant_kCFURLVolumeIsAutomountedKey __asm__("_kCFURLVolumeIsAutomountedKey") = @"NSURLVolumeIsAutomountedKey";
NSString *const reefConstant_NSURLVolumeSupportsBrowsingKey __asm__("_NSURLVolumeSupportsBrowsingKey") = @"NSURLVolumeSupportsBrowsingKey";
NSString *const reefConstant_kCFURLVolumeSupportsBrowsingKey __asm__("_kCFURLVolumeSupportsBrowsingKey") = @"NSURLVolumeSupportsBrowsingKey";
NSString *const reefConstant_NSURLVolumeIsLocalKey __asm__("_NSURLVolumeIsLocalKey") = @"NSURLVolumeIsLocalKey";
NSString *const reefConstant_kCFURLVolumeIsLocalKey __asm__("_kCFURLVolumeIsLocalKey") = @"NSURLVolumeIsLocalKey";
NSString *const reefConstant_NSURLVolumeIsReadOnlyKey __asm__("_NSURLVolumeIsReadOnlyKey") = @"NSURLVolumeIsReadOnlyKey";
NSString *const reefConstant_kCFURLVolumeIsReadOnlyKey __asm__("_kCFURLVolumeIsReadOnlyKey") = @"NSURLVolumeIsReadOnlyKey";
NSString *const reefConstant_NSURLVolumeCreationDateKey __asm__("_NSURLVolumeCreationDateKey") = @"NSURLVolumeCreationDateKey";
NSString *const reefConstant_kCFURLVolumeCreationDateKey __asm__("_kCFURLVolumeCreationDateKey") = @"NSURLVolumeCreationDateKey";
NSString *const reefConstant_NSURLVolumeURLForRemountingKey __asm__("_NSURLVolumeURLForRemountingKey") = @"NSURLVolumeURLForRemountingKey";
NSString *const reefConstant_kCFURLVolumeURLForRemountingKey __asm__("_kCFURLVolumeURLForRemountingKey") = @"NSURLVolumeURLForRemountingKey";
NSString *const reefConstant_NSURLVolumeUUIDStringKey __asm__("_NSURLVolumeUUIDStringKey") = @"NSURLVolumeUUIDStringKey";
NSString *const reefConstant_kCFURLVolumeUUIDStringKey __asm__("_kCFURLVolumeUUIDStringKey") = @"NSURLVolumeUUIDStringKey";
NSString *const reefConstant_NSURLVolumeNameKey __asm__("_NSURLVolumeNameKey") = @"NSURLVolumeNameKey";
NSString *const reefConstant_kCFURLVolumeNameKey __asm__("_kCFURLVolumeNameKey") = @"NSURLVolumeNameKey";
NSString *const reefConstant_NSURLVolumeLocalizedNameKey __asm__("_NSURLVolumeLocalizedNameKey") = @"NSURLVolumeLocalizedNameKey";
NSString *const reefConstant_kCFURLVolumeLocalizedNameKey __asm__("_kCFURLVolumeLocalizedNameKey") = @"NSURLVolumeLocalizedNameKey";
NSString *const reefConstant_NSURLVolumeIsEncryptedKey __asm__("_NSURLVolumeIsEncryptedKey") = @"NSURLVolumeIsEncryptedKey";
NSString *const reefConstant_kCFURLVolumeIsEncryptedKey __asm__("_kCFURLVolumeIsEncryptedKey") = @"NSURLVolumeIsEncryptedKey";
NSString *const reefConstant_NSURLVolumeIsRootFileSystemKey __asm__("_NSURLVolumeIsRootFileSystemKey") = @"NSURLVolumeIsRootFileSystemKey";
NSString *const reefConstant_kCFURLVolumeIsRootFileSystemKey __asm__("_kCFURLVolumeIsRootFileSystemKey") = @"NSURLVolumeIsRootFileSystemKey";
NSString *const reefConstant_NSURLVolumeSupportsCompressionKey __asm__("_NSURLVolumeSupportsCompressionKey") = @"NSURLVolumeSupportsCompressionKey";
NSString *const reefConstant_kCFURLVolumeSupportsCompressionKey __asm__("_kCFURLVolumeSupportsCompressionKey") = @"NSURLVolumeSupportsCompressionKey";
NSString *const reefConstant_NSURLVolumeSupportsFileCloningKey __asm__("_NSURLVolumeSupportsFileCloningKey") = @"NSURLVolumeSupportsFileCloningKey";
NSString *const reefConstant_kCFURLVolumeSupportsFileCloningKey __asm__("_kCFURLVolumeSupportsFileCloningKey") = @"NSURLVolumeSupportsFileCloningKey";
NSString *const reefConstant_NSURLVolumeSupportsSwapRenamingKey __asm__("_NSURLVolumeSupportsSwapRenamingKey") = @"NSURLVolumeSupportsSwapRenamingKey";
NSString *const reefConstant_kCFURLVolumeSupportsSwapRenamingKey __asm__("_kCFURLVolumeSupportsSwapRenamingKey") = @"NSURLVolumeSupportsSwapRenamingKey";
NSString *const reefConstant_NSURLVolumeSupportsExclusiveRenamingKey __asm__("_NSURLVolumeSupportsExclusiveRenamingKey") = @"NSURLVolumeSupportsExclusiveRenamingKey";
NSString *const reefConstant_kCFURLVolumeSupportsExclusiveRenamingKey __asm__("_kCFURLVolumeSupportsExclusiveRenamingKey") = @"NSURLVolumeSupportsExclusiveRenamingKey";
NSString *const reefConstant_NSURLVolumeSupportsImmutableFilesKey __asm__("_NSURLVolumeSupportsImmutableFilesKey") = @"NSURLVolumeSupportsImmutableFilesKey";
NSString *const reefConstant_kCFURLVolumeSupportsImmutableFilesKey __asm__("_kCFURLVolumeSupportsImmutableFilesKey") = @"NSURLVolumeSupportsImmutableFilesKey";
NSString *const reefConstant_NSURLVolumeSupportsAccessPermissionsKey __asm__("_NSURLVolumeSupportsAccessPermissionsKey") = @"NSURLVolumeSupportsAccessPermissionsKey";
NSString *const reefConstant_kCFURLVolumeSupportsAccessPermissionsKey __asm__("_kCFURLVolumeSupportsAccessPermissionsKey") = @"NSURLVolumeSupportsAccessPermissionsKey";
NSString *const reefConstant_NSURLVolumeSupportsFileProtectionKey __asm__("_NSURLVolumeSupportsFileProtectionKey") = @"NSURLVolumeSupportsFileProtectionKey";
NSString *const reefConstant_kCFURLVolumeSupportsFileProtectionKey __asm__("_kCFURLVolumeSupportsFileProtectionKey") = @"NSURLVolumeSupportsFileProtectionKey";
NSString *const reefConstant_NSURLIsUbiquitousItemKey __asm__("_NSURLIsUbiquitousItemKey") = @"NSURLIsUbiquitousItemKey";
NSString *const reefConstant_kCFURLIsUbiquitousItemKey __asm__("_kCFURLIsUbiquitousItemKey") = @"NSURLIsUbiquitousItemKey";
NSString *const reefConstant_NSURLUbiquitousItemHasUnresolvedConflictsKey __asm__("_NSURLUbiquitousItemHasUnresolvedConflictsKey") = @"NSURLUbiquitousItemHasUnresolvedConflictsKey";
NSString *const reefConstant_kCFURLUbiquitousItemHasUnresolvedConflictsKey __asm__("_kCFURLUbiquitousItemHasUnresolvedConflictsKey") = @"NSURLUbiquitousItemHasUnresolvedConflictsKey";
NSString *const reefConstant_NSURLUbiquitousItemIsDownloadedKey __asm__("_NSURLUbiquitousItemIsDownloadedKey") = @"NSURLUbiquitousItemIsDownloadedKey";
NSString *const reefConstant_kCFURLUbiquitousItemIsDownloadedKey __asm__("_kCFURLUbiquitousItemIsDownloadedKey") = @"NSURLUbiquitousItemIsDownloadedKey";
NSString *const reefConstant_NSURLUbiquitousItemDownloadingStatusKey __asm__("_NSURLUbiquitousItemDownloadingStatusKey") = @"NSURLUbiquitousItemDownloadingStatusKey";
NSString *const reefConstant_kCFURLUbiquitousItemDownloadingStatusKey __asm__("_kCFURLUbiquitousItemDownloadingStatusKey") = @"NSURLUbiquitousItemDownloadingStatusKey";
NSString *const reefConstant_NSURLUbiquitousItemIsDownloadingKey __asm__("_NSURLUbiquitousItemIsDownloadingKey") = @"NSURLUbiquitousItemIsDownloadingKey";
NSString *const reefConstant_kCFURLUbiquitousItemIsDownloadingKey __asm__("_kCFURLUbiquitousItemIsDownloadingKey") = @"NSURLUbiquitousItemIsDownloadingKey";
NSString *const reefConstant_NSURLUbiquitousItemIsUploadedKey __asm__("_NSURLUbiquitousItemIsUploadedKey") = @"NSURLUbiquitousItemIsUploadedKey";
NSString *const reefConstant_kCFURLUbiquitousItemIsUploadedKey __asm__("_kCFURLUbiquitousItemIsUploadedKey") = @"NSURLUbiquitousItemIsUploadedKey";
NSString *const reefConstant_NSURLUbiquitousItemIsUploadingKey __asm__("_NSURLUbiquitousItemIsUploadingKey") = @"NSURLUbiquitousItemIsUploadingKey";
NSString *const reefConstant_kCFURLUbiquitousItemIsUploadingKey __asm__("_kCFURLUbiquitousItemIsUploadingKey") = @"NSURLUbiquitousItemIsUploadingKey";
NSString *const reefConstant_NSURLUbiquitousItemPercentDownloadedKey __asm__("_NSURLUbiquitousItemPercentDownloadedKey") = @"NSURLUbiquitousItemPercentDownloadedKey";
NSString *const reefConstant_kCFURLUbiquitousItemPercentDownloadedKey __asm__("_kCFURLUbiquitousItemPercentDownloadedKey") = @"NSURLUbiquitousItemPercentDownloadedKey";
NSString *const reefConstant_NSURLUbiquitousItemPercentUploadedKey __asm__("_NSURLUbiquitousItemPercentUploadedKey") = @"NSURLUbiquitousItemPercentUploadedKey";
NSString *const reefConstant_kCFURLUbiquitousItemPercentUploadedKey __asm__("_kCFURLUbiquitousItemPercentUploadedKey") = @"NSURLUbiquitousItemPercentUploadedKey";
NSString *const reefConstant_NSURLUbiquitousItemDownloadingErrorKey __asm__("_NSURLUbiquitousItemDownloadingErrorKey") = @"NSURLUbiquitousItemDownloadingErrorKey";
NSString *const reefConstant_kCFURLUbiquitousItemDownloadingErrorKey __asm__("_kCFURLUbiquitousItemDownloadingErrorKey") = @"NSURLUbiquitousItemDownloadingErrorKey";
NSString *const reefConstant_NSURLUbiquitousItemUploadingErrorKey __asm__("_NSURLUbiquitousItemUploadingErrorKey") = @"NSURLUbiquitousItemUploadingErrorKey";
NSString *const reefConstant_kCFURLUbiquitousItemUploadingErrorKey __asm__("_kCFURLUbiquitousItemUploadingErrorKey") = @"NSURLUbiquitousItemUploadingErrorKey";
NSString *const reefConstant_NSURLUbiquitousItemIsExcludedFromSyncKey __asm__("_NSURLUbiquitousItemIsExcludedFromSyncKey") = @"NSURLUbiquitousItemIsExcludedFromSyncKey";
NSString *const reefConstant_kCFURLUbiquitousItemIsExcludedFromSyncKey __asm__("_kCFURLUbiquitousItemIsExcludedFromSyncKey") = @"NSURLUbiquitousItemIsExcludedFromSyncKey";
NSString *const reefConstant_NSURLUbiquitousItemDownloadingStatusNotDownloaded __asm__("_NSURLUbiquitousItemDownloadingStatusNotDownloaded") = @"NSURLUbiquitousItemDownloadingStatusNotDownloaded";
NSString *const reefConstant_kCFURLUbiquitousItemDownloadingStatusNotDownloaded __asm__("_kCFURLUbiquitousItemDownloadingStatusNotDownloaded") = @"NSURLUbiquitousItemDownloadingStatusNotDownloaded";
NSString *const reefConstant_NSURLUbiquitousItemDownloadingStatusDownloaded __asm__("_NSURLUbiquitousItemDownloadingStatusDownloaded") = @"NSURLUbiquitousItemDownloadingStatusDownloaded";
NSString *const reefConstant_kCFURLUbiquitousItemDownloadingStatusDownloaded __asm__("_kCFURLUbiquitousItemDownloadingStatusDownloaded") = @"NSURLUbiquitousItemDownloadingStatusDownloaded";
NSString *const reefConstant_NSURLUbiquitousItemDownloadingStatusCurrent __asm__("_NSURLUbiquitousItemDownloadingStatusCurrent") = @"NSURLUbiquitousItemDownloadingStatusCurrent";
NSString *const reefConstant_kCFURLUbiquitousItemDownloadingStatusCurrent __asm__("_kCFURLUbiquitousItemDownloadingStatusCurrent") = @"NSURLUbiquitousItemDownloadingStatusCurrent";
NSString *const reefConstant_NSURLContentTypeKey __asm__("_NSURLContentTypeKey") = @"NSURLContentTypeKey";
NSString *const reefConstant_kCFURLContentTypeKey __asm__("_kCFURLContentTypeKey") = @"NSURLContentTypeKey";
NSString *const reefConstant_NSURLKeysOfUnsetValuesKey __asm__("_NSURLKeysOfUnsetValuesKey") = @"NSURLKeysOfUnsetValuesKey";
NSString *const reefConstant_kCFURLKeysOfUnsetValuesKey __asm__("_kCFURLKeysOfUnsetValuesKey") = @"NSURLKeysOfUnsetValuesKey";
NSString *const reefConstant_NSURLVolumeTypeNameKey __asm__("_NSURLVolumeTypeNameKey") = @"NSURLVolumeTypeNameKey";
NSString *const reefConstant_kCFURLVolumeTypeNameKey __asm__("_kCFURLVolumeTypeNameKey") = @"NSURLVolumeTypeNameKey";

// The compiler's name for the class of the constant strings is the class itself (the object of a constant string has it as its isa).
__asm__(".globl ___CFConstantStringClassReference\n\t.set ___CFConstantStringClassReference, _OBJC_CLASS_$___NSCFConstantString");
