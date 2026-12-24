// SPDX-License-Identifier: BSD-2-Clause
// Declarations of the collection classes for CFPearCollections*.m (the implementations of the primitives are in NSClasses.m).
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <stdarg.h>
#include <stdlib.h>
#include <limits.h>

typedef struct _NSRange { unsigned long location, length; } NSRange;
typedef long NSComparisonResult;
typedef NSComparisonResult (^NSComparator)(id, id);
typedef NSComparisonResult (*PearCompareFunction)(id, id, void *);
#define NSNotFound LONG_MAX
enum { NSEnumerationConcurrent = 1, NSEnumerationReverse = 2 };
enum { NSSortStable = 16 };
enum { NSBinarySearchingFirstEqual = 1 << 8, NSBinarySearchingLastEqual = 1 << 9, NSBinarySearchingInsertionIndex = 1 << 10 };

extern id objc_retain(id obj);
extern void objc_release(id obj);
extern id objc_autorelease(id obj);
extern id objc_msgSend(id self, SEL op, ...);

@class NSString, NSArray, NSSet, NSIndexSet, NSEnumerator;

// the isa ivar matters: clang folds the ivar offsets of a direct NSObject subclass at compile time
@interface NSObject {
    Class isa;
}
+ (id)alloc;
+ (Class)class;
- (id)init;
- (Class)class;
- (id)retain;
- (void)release;
- (id)autorelease;
- (BOOL)isEqual:(id)o;
- (unsigned long)hash;
- (id)description;
- (BOOL)isKindOfClass:(Class)c;
- (BOOL)respondsToSelector:(SEL)s;
- (id)performSelector:(SEL)s;
- (id)performSelector:(SEL)s withObject:(id)o;
- (void)doesNotRecognizeSelector:(SEL)s;
- (id)copyWithZone:(void *)zone;
- (id)mutableCopyWithZone:(void *)zone;
@end

@interface NSEnumerator : NSObject
- (id)nextObject;
- (id)allObjects;
@end

@interface NSArray : NSObject
- (unsigned long)count;
- (id)objectAtIndex:(unsigned long)i;
- (void)getObjects:(id *)objects range:(NSRange)range;
@end

@interface NSMutableArray : NSArray
- (void)insertObject:(id)o atIndex:(unsigned long)i;
- (void)removeObjectAtIndex:(unsigned long)i;
- (void)replaceObjectAtIndex:(unsigned long)i withObject:(id)o;
- (void)addObject:(id)o;
- (void)removeAllObjects;
- (void)removeLastObject;
@end

@interface NSDictionary : NSObject
- (unsigned long)count;
- (id)objectForKey:(id)key;
- (id)keyEnumerator;
@end

@interface NSMutableDictionary : NSDictionary
- (void)setObject:(id)o forKey:(id)key;
- (void)removeObjectForKey:(id)key;
- (void)removeAllObjects;
@end

@interface NSSet : NSObject
- (unsigned long)count;
- (id)member:(id)o;
- (id)objectEnumerator;
@end

@interface NSMutableSet : NSSet
- (void)addObject:(id)o;
- (void)removeObject:(id)o;
- (void)removeAllObjects;
@end

#define AUTO(x) ((id)objc_autorelease((id)(x)))

// an NSException of the given name
void __CFPearRaise(const char *name, CFStringRef format, ...) __attribute__((noreturn));
// the objects of a collection, in its order, in a malloc'ed list (free it); *n is the count
id *__CFPearObjects(id collection, unsigned long *n);
