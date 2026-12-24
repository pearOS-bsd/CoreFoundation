// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// NSOrderedSet and NSMutableOrderedSet: class names of Apple's CoreFoundation (__NSOrderedSetI, __NSOrderedSetM,
// __NSFrozenOrderedSetM for the copy of a mutable one).  The abstract classes work on -count / -objectAtIndex: / -indexOfObject:
// and, to change, -insertObject:atIndex: / -removeObjectAtIndex: / -replaceObjectAtIndex:withObject:, so Core Data's and other
// subclasses get the rest.  Compared with macOS 26 by tests/parity/classes.m.
#include "CFPearCollections.h"

@class NSOrderedSet;
extern id __CFPearListDescription(id collection, id locale, unsigned long level, CFStringRef open, CFStringRef close);
typedef BOOL (^Test)(id, unsigned long, BOOL *);
typedef void (^Visit)(id, unsigned long, BOOL *);

@interface NSArray (PearOrderedUse)
+ (id)arrayWithObjects:(const id *)o count:(unsigned long)n;
- (id)objectEnumerator;
- (id)reverseObjectEnumerator;
- (id)objectsAtIndexes:(id)indexes;
- (id)subarrayWithRange:(NSRange)r;
- (id)sortedArrayUsingComparator:(NSComparator)c;
- (id)sortedArrayWithOptions:(unsigned long)o usingComparator:(NSComparator)c;
- (unsigned long)indexOfObject:(id)o inSortedRange:(NSRange)r options:(unsigned long)o2 usingComparator:(NSComparator)c;
- (void)enumerateObjectsWithOptions:(unsigned long)o usingBlock:(Visit)b;
- (void)enumerateObjectsAtIndexes:(id)i options:(unsigned long)o usingBlock:(Visit)b;
- (unsigned long)indexOfObjectWithOptions:(unsigned long)o passingTest:(Test)t;
- (unsigned long)indexOfObjectAtIndexes:(id)i options:(unsigned long)o passingTest:(Test)t;
- (id)indexesOfObjectsWithOptions:(unsigned long)o passingTest:(Test)t;
- (id)indexesOfObjectsAtIndexes:(id)i options:(unsigned long)o passingTest:(Test)t;
@end

@interface NSObject (PearIndexSet)
- (unsigned long)firstIndex;
- (unsigned long)lastIndex;
- (unsigned long)indexGreaterThanIndex:(unsigned long)i;
- (unsigned long)indexLessThanIndex:(unsigned long)i;
- (unsigned long)count;
- (id)descriptionWithLocale:(id)l indent:(unsigned long)n;
@end

__attribute__((visibility("default"))) @interface NSOrderedSet : NSObject @end
__attribute__((visibility("default"))) @interface NSMutableOrderedSet : NSOrderedSet @end

// the abstract classes' methods that subclasses must give
@interface NSOrderedSet (PearPrimitives)
- (unsigned long)count;
- (id)objectAtIndex:(unsigned long)i;
- (unsigned long)indexOfObject:(id)o;
@end
@interface NSMutableOrderedSet (PearPrimitives)
- (void)insertObject:(id)o atIndex:(unsigned long)i;
- (void)removeObjectAtIndex:(unsigned long)i;
- (void)replaceObjectAtIndex:(unsigned long)i withObject:(id)o;
@end

#define STORAGE { @public CFMutableArrayRef _array; CFMutableSetRef _set; }
@interface __NSOrderedSetI : NSOrderedSet STORAGE @end
@interface __NSOrderedSetM : NSMutableOrderedSet STORAGE @end
@interface __NSFrozenOrderedSetM : __NSOrderedSetI @end

// the live views -array and -set give
@interface __NSOrderedSetArrayProxy : NSArray { @public NSOrderedSet *_of; } @end
@interface __NSOrderedSetSetProxy : NSSet { @public NSOrderedSet *_of; } @end

static void range(unsigned long at, unsigned long count, const char *what) {
    if (at >= count) __CFPearRaise("NSRangeException", CFSTR("*** %s: index %lu beyond bounds [0 .. %ld]"), what, at, (long)count - 1);
}

// a concrete set with the objects of a list, without duplicates
static id make(Class cls, const id *objects, unsigned long n, BOOL copyItems) {
    __NSOrderedSetI *s = [cls alloc];	// not -init: that is the abstract class's, which comes back here
    s->_array = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    s->_set = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
    for (unsigned long i = 0; i < n; i++) {
        if (!objects[i]) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** -[__NSPlaceholderOrderedSet initWithObjects:count:]: attempt to insert nil object from objects[%lu]"), i);
        if (CFSetContainsValue(s->_set, objects[i])) continue;
        id o = copyItems ? [[objects[i] copyWithZone:0] autorelease] : objects[i];
        CFArrayAppendValue(s->_array, o);
        CFSetAddValue(s->_set, o);
    }
    return s;
}
static BOOL isMutableClass(id self) { return [self isKindOfClass:[NSMutableOrderedSet class]]; }

// the objects of any collection (ordered sets by index)
static id *objectsOf(id c, unsigned long *n) {
    if (!c) { *n = 0; return (id *)malloc(sizeof(id)); }
    return __CFPearObjects(c, n);
}
static id initFrom(id self, const id *objects, unsigned long n, BOOL copyItems) {
    extern Class object_getClass(id);
    Class cls = object_getClass(self);
    if (cls == [NSOrderedSet class]) cls = [__NSOrderedSetI class];
    else if (cls == [NSMutableOrderedSet class]) cls = [__NSOrderedSetM class];
    else {	// a subclass: it stores the objects itself
        for (unsigned long i = 0; i < n && isMutableClass(self); i++)
            if ([self indexOfObject:objects[i]] == NSNotFound) [(NSMutableOrderedSet *)self insertObject:objects[i] atIndex:[self count]];
        return self;
    }
    [self release];
    return make(cls, objects, n, copyItems);
}
static id initWithCollection(id self, id c, NSRange r, BOOL whole, BOOL copyItems) {
    unsigned long n;
    id *list = objectsOf(c, &n);
    if (!whole && (r.location > n || r.length > n - r.location)) __CFPearRaise("NSRangeException", CFSTR("*** -[NSOrderedSet initWithArray:range:copyItems:]: range {%lu, %lu} extends beyond bounds"), r.location, r.length);
    id result = initFrom(self, whole ? list : list + r.location, whole ? n : r.length, copyItems);
    free(list);
    return result;
}

@implementation NSOrderedSet
+ (BOOL)supportsSecureCoding { return 1; }

+ (id)orderedSet { return [[[self alloc] initWithObjects:0 count:0] autorelease]; }
+ (id)orderedSetWithObject:(id)o { return [[[self alloc] initWithObjects:&o count:1] autorelease]; }
+ (id)orderedSetWithObjects:(const id *)o count:(unsigned long)n { return [[[self alloc] initWithObjects:o count:n] autorelease]; }
+ (id)newOrderedSetWithObjects:(const id *)o count:(unsigned long)n { return [[self alloc] initWithObjects:o count:n]; }
+ (id)orderedSetWithObjects:(id)first, ... {
    va_list args, again;
    unsigned long n = 0;
    va_start(args, first);
    va_copy(again, args);
    for (id o = first; o; o = va_arg(args, id)) n++;
    id *list = (id *)malloc((n + 1) * sizeof(id));
    if (n) list[0] = first;
    for (unsigned long i = 1; i < n; i++) list[i] = va_arg(again, id);
    va_end(args);
    va_end(again);
    id result = [[[self alloc] initWithObjects:list count:n] autorelease];
    free(list);
    return result;
}
+ (id)orderedSetWithArray:(id)a { return [[[self alloc] initWithArray:a] autorelease]; }
+ (id)orderedSetWithArray:(id)a copyItems:(BOOL)c { return [[[self alloc] initWithArray:a copyItems:c] autorelease]; }
+ (id)orderedSetWithArray:(id)a range:(NSRange)r { return [[[self alloc] initWithArray:a range:r copyItems:0] autorelease]; }
+ (id)orderedSetWithArray:(id)a range:(NSRange)r copyItems:(BOOL)c { return [[[self alloc] initWithArray:a range:r copyItems:c] autorelease]; }
+ (id)orderedSetWithOrderedSet:(id)a { return [[[self alloc] initWithOrderedSet:a] autorelease]; }
+ (id)orderedSetWithOrderedSet:(id)a copyItems:(BOOL)c { return [[[self alloc] initWithOrderedSet:a copyItems:c] autorelease]; }
+ (id)orderedSetWithOrderedSet:(id)a range:(NSRange)r { return [[[self alloc] initWithOrderedSet:a range:r copyItems:0] autorelease]; }
+ (id)orderedSetWithOrderedSet:(id)a range:(NSRange)r copyItems:(BOOL)c { return [[[self alloc] initWithOrderedSet:a range:r copyItems:c] autorelease]; }
+ (id)orderedSetWithSet:(id)a { return [[[self alloc] initWithSet:a] autorelease]; }
+ (id)orderedSetWithSet:(id)a copyItems:(BOOL)c { return [[[self alloc] initWithSet:a copyItems:c] autorelease]; }

- (id)init { return [self initWithObjects:0 count:0]; }
- (id)initWithObjects:(const id *)o count:(unsigned long)n { return initFrom(self, o, n, 0); }
- (id)initWithObject:(id)o { return [self initWithObjects:&o count:1]; }
- (id)initWithObjects:(id)first, ... {
    va_list args, again;
    unsigned long n = 0;
    va_start(args, first);
    va_copy(again, args);
    for (id o = first; o; o = va_arg(args, id)) n++;
    id *list = (id *)malloc((n + 1) * sizeof(id));
    if (n) list[0] = first;
    for (unsigned long i = 1; i < n; i++) list[i] = va_arg(again, id);
    va_end(args);
    va_end(again);
    id result = [self initWithObjects:list count:n];
    free(list);
    return result;
}
- (id)initWithArray:(id)a { return initWithCollection(self, a, (NSRange){0, 0}, 1, 0); }
- (id)initWithArray:(id)a copyItems:(BOOL)c { return initWithCollection(self, a, (NSRange){0, 0}, 1, c); }
- (id)initWithArray:(id)a range:(NSRange)r { return initWithCollection(self, a, r, 0, 0); }
- (id)initWithArray:(id)a range:(NSRange)r copyItems:(BOOL)c { return initWithCollection(self, a, r, 0, c); }
- (id)initWithOrderedSet:(id)a { return initWithCollection(self, a, (NSRange){0, 0}, 1, 0); }
- (id)initWithOrderedSet:(id)a copyItems:(BOOL)c { return initWithCollection(self, a, (NSRange){0, 0}, 1, c); }
- (id)initWithOrderedSet:(id)a range:(NSRange)r { return initWithCollection(self, a, r, 0, 0); }
- (id)initWithOrderedSet:(id)a range:(NSRange)r copyItems:(BOOL)c { return initWithCollection(self, a, r, 0, c); }
- (id)initWithSet:(id)a { return initWithCollection(self, a, (NSRange){0, 0}, 1, 0); }
- (id)initWithSet:(id)a copyItems:(BOOL)c { return initWithCollection(self, a, (NSRange){0, 0}, 1, c); }
- (void)encodeWithCoder:(id)coder { }
- (id)initWithCoder:(id)coder { [self release]; return nil; }

- (BOOL)isNSOrderedSet__ { return 1; }
- (unsigned long)indexOfObject:(id)o {
    for (unsigned long i = 0, n = [self count]; i < n; i++)
        if ([[self objectAtIndex:i] isEqual:o]) return i;
    return NSNotFound;
}
- (BOOL)containsObject:(id)o { return o && [self indexOfObject:o] != NSNotFound; }
- (BOOL)containsObject:(id)o inRange:(NSRange)r {
    unsigned long i = o ? [self indexOfObject:o] : NSNotFound;
    return i != NSNotFound && i >= r.location && i - r.location < r.length;
}
- (unsigned long)countForObject:(id)o { return [self containsObject:o] ? 1 : 0; }
- (unsigned long)countForObject:(id)o inRange:(NSRange)r { return [self containsObject:o inRange:r] ? 1 : 0; }
- (unsigned long)indexOfObject:(id)o inRange:(NSRange)r {
    return [self containsObject:o inRange:r] ? [self indexOfObject:o] : NSNotFound;
}
- (id)objectAtIndexedSubscript:(unsigned long)i { return [self objectAtIndex:i]; }
- (id)firstObject { return [self count] ? [self objectAtIndex:0] : nil; }
- (id)lastObject { return [self count] ? [self objectAtIndex:[self count] - 1] : nil; }
- (void)getObjects:(id *)objects range:(NSRange)r {
    for (unsigned long i = 0; i < r.length; i++) objects[i] = [self objectAtIndex:r.location + i];
}
- (void)getObjects:(id *)objects { [self getObjects:objects range:(NSRange){0, [self count]}]; }

- (id)array {
    __NSOrderedSetArrayProxy *p = [[__NSOrderedSetArrayProxy alloc] init];
    p->_of = [self retain];
    return [p autorelease];
}
- (id)set {
    __NSOrderedSetSetProxy *p = [[__NSOrderedSetSetProxy alloc] init];
    p->_of = [self retain];
    return [p autorelease];
}
// a fixed copy of the objects, for the calls arrays already have
- (id)pearSnapshot {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    CFArrayRef a = CFArrayCreate(NULL, (const void **)list, n, &kCFTypeArrayCallBacks);
    free(list);
    return AUTO(a);
}
- (id)allObjects { return [self pearSnapshot]; }
- (id)objectEnumerator { return [[self array] objectEnumerator]; }
- (id)reverseObjectEnumerator { return [[self array] reverseObjectEnumerator]; }
- (id)reversedOrderedSet {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    for (unsigned long i = 0; i < n / 2; i++) { id t = list[i]; list[i] = list[n - 1 - i]; list[n - 1 - i] = t; }
    id result = [[[NSOrderedSet alloc] initWithObjects:list count:n] autorelease];
    free(list);
    return result;
}
- (unsigned long)countByEnumeratingWithState:(struct { unsigned long state; id *items; unsigned long *mutations; unsigned long extra[5]; } *)state objects:(id *)buffer count:(unsigned long)length {
    static unsigned long unchanged;
    unsigned long n = [self count], i = state->state, k = 0;
    for (; i < n && k < length; i++, k++) buffer[k] = [self objectAtIndex:i];
    state->state = i;
    state->items = buffer;
    state->mutations = &unchanged;
    return k;
}

- (id)objectsAtIndexes:(id)indexes { return [[self pearSnapshot] objectsAtIndexes:indexes]; }
- (void)enumerateObjectsUsingBlock:(Visit)b { [[self pearSnapshot] enumerateObjectsWithOptions:0 usingBlock:b]; }
- (void)enumerateObjectsWithOptions:(unsigned long)o usingBlock:(Visit)b { [[self pearSnapshot] enumerateObjectsWithOptions:o usingBlock:b]; }
- (void)enumerateObjectsAtIndexes:(id)i options:(unsigned long)o usingBlock:(Visit)b { [[self pearSnapshot] enumerateObjectsAtIndexes:i options:o usingBlock:b]; }
- (unsigned long)indexOfObjectPassingTest:(Test)t { return [[self pearSnapshot] indexOfObjectWithOptions:0 passingTest:t]; }
- (unsigned long)indexOfObjectWithOptions:(unsigned long)o passingTest:(Test)t { return [[self pearSnapshot] indexOfObjectWithOptions:o passingTest:t]; }
- (unsigned long)indexOfObjectAtIndexes:(id)i options:(unsigned long)o passingTest:(Test)t { return [[self pearSnapshot] indexOfObjectAtIndexes:i options:o passingTest:t]; }
- (id)indexesOfObjectsPassingTest:(Test)t { return [[self pearSnapshot] indexesOfObjectsWithOptions:0 passingTest:t]; }
- (id)indexesOfObjectsWithOptions:(unsigned long)o passingTest:(Test)t { return [[self pearSnapshot] indexesOfObjectsWithOptions:o passingTest:t]; }
- (id)indexesOfObjectsAtIndexes:(id)i options:(unsigned long)o passingTest:(Test)t { return [[self pearSnapshot] indexesOfObjectsAtIndexes:i options:o passingTest:t]; }
- (id)objectPassingTest:(Test)t { return [self objectWithOptions:0 passingTest:t]; }
- (id)objectWithOptions:(unsigned long)o passingTest:(Test)t {
    unsigned long i = [self indexOfObjectWithOptions:o passingTest:t];
    return i == NSNotFound ? nil : [self objectAtIndex:i];
}
- (id)objectAtIndexes:(id)indexes options:(unsigned long)o passingTest:(Test)t {
    unsigned long i = [self indexOfObjectAtIndexes:indexes options:o passingTest:t];
    return i == NSNotFound ? nil : [self objectAtIndex:i];
}
- (id)objectsPassingTest:(Test)t { return [self objectsAtIndexes:[self indexesOfObjectsPassingTest:t]]; }
- (id)objectsWithOptions:(unsigned long)o passingTest:(Test)t { return [self objectsAtIndexes:[self indexesOfObjectsWithOptions:o passingTest:t]]; }
- (id)objectsAtIndexes:(id)indexes options:(unsigned long)o passingTest:(Test)t { return [self objectsAtIndexes:[self indexesOfObjectsAtIndexes:indexes options:o passingTest:t]]; }
- (id)sortedArrayUsingComparator:(NSComparator)c { return [[self pearSnapshot] sortedArrayUsingComparator:c]; }
- (id)sortedArrayWithOptions:(unsigned long)o usingComparator:(NSComparator)c { return [[self pearSnapshot] sortedArrayWithOptions:o usingComparator:c]; }
- (id)sortedArrayFromRange:(NSRange)r options:(unsigned long)o usingComparator:(NSComparator)c { return [[[self pearSnapshot] subarrayWithRange:r] sortedArrayWithOptions:o usingComparator:c]; }
- (unsigned long)indexOfObject:(id)o inSortedRange:(NSRange)r options:(unsigned long)options usingComparator:(NSComparator)c {
    return [[self pearSnapshot] indexOfObject:o inSortedRange:r options:options usingComparator:c];
}

- (BOOL)isEqualToOrderedSet:(id)other {
    unsigned long n = [self count];
    if (!other || [(NSOrderedSet *)other count] != n) return 0;
    for (unsigned long i = 0; i < n; i++)
        if (![[self objectAtIndex:i] isEqual:[(NSOrderedSet *)other objectAtIndex:i]]) return 0;
    return 1;
}
- (BOOL)isEqual:(id)o { return o == self || (o && [o isKindOfClass:[NSOrderedSet class]] && [self isEqualToOrderedSet:o]); }
- (unsigned long)hash { return [self count]; }
- (BOOL)intersectsOrderedSet:(id)other {
    for (unsigned long i = 0, n = [self count]; i < n; i++)
        if ([(NSOrderedSet *)other containsObject:[self objectAtIndex:i]]) return 1;
    return 0;
}
- (BOOL)intersectsSet:(id)other {
    for (unsigned long i = 0, n = [self count]; i < n; i++)
        if ([(NSSet *)other member:[self objectAtIndex:i]]) return 1;
    return 0;
}
- (BOOL)isSubsetOfOrderedSet:(id)other {
    for (unsigned long i = 0, n = [self count]; i < n; i++)
        if (![(NSOrderedSet *)other containsObject:[self objectAtIndex:i]]) return 0;
    return 1;
}
- (BOOL)isSubsetOfSet:(id)other {
    for (unsigned long i = 0, n = [self count]; i < n; i++)
        if (![(NSSet *)other member:[self objectAtIndex:i]]) return 0;
    return 1;
}

- (id)description { return [self descriptionWithLocale:nil indent:0]; }
- (id)descriptionWithLocale:(id)locale { return [self descriptionWithLocale:locale indent:0]; }
- (id)descriptionWithLocale:(id)locale indent:(unsigned long)level {
    // a set's text, in this order
    return __CFPearListDescription(self, locale, level, CFSTR("{(\n"), CFSTR(")}"));
}
- (id)copyWithZone:(void *)zone {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id result = make([__NSOrderedSetI class], list, n, 0);
    free(list);
    return result;
}
- (id)mutableCopyWithZone:(void *)zone {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id result = make([__NSOrderedSetM class], list, n, 0);
    free(list);
    return result;
}
@end

@implementation NSMutableOrderedSet
+ (id)orderedSetWithCapacity:(unsigned long)n { return [[[self alloc] initWithCapacity:n] autorelease]; }
- (id)initWithCapacity:(unsigned long)n { return [self initWithObjects:0 count:0]; }
- (id)init { return [self initWithObjects:0 count:0]; }
- (id)initWithObjects:(const id *)o count:(unsigned long)n { return initFrom(self, o, n, 0); }
- (Class)classForCoder { return [NSMutableOrderedSet class]; }

- (void)addObject:(id)o { [self insertObject:o atIndex:[self count]]; }
- (void)addObjects:(const id *)o count:(unsigned long)n { for (unsigned long i = 0; i < n; i++) [self addObject:o[i]]; }
- (void)addObjectsFromArray:(id)a {
    unsigned long n;
    id *list = objectsOf(a, &n);
    [self addObjects:list count:n];
    free(list);
}
- (void)addObjectsFromArray:(id)a range:(NSRange)r { [self addObjectsFromArray:[(NSArray *)a subarrayWithRange:r]]; }
- (void)addObjectsFromSet:(id)s { [self addObjectsFromArray:s]; }
- (void)addObjectsFromOrderedSet:(id)s { [self addObjectsFromArray:s]; }
- (void)addObjectsFromOrderedSet:(id)s range:(NSRange)r { [self addObjectsFromArray:[s array] range:r]; }
- (void)insertObjects:(const id *)o count:(unsigned long)n atIndex:(unsigned long)at {
    for (unsigned long i = 0; i < n; i++) {
        if ([self containsObject:o[i]]) continue;
        [self insertObject:o[i] atIndex:at++];
    }
}
- (void)insertObjectsFromArray:(id)a atIndex:(unsigned long)at {
    unsigned long n;
    id *list = objectsOf(a, &n);
    [self insertObjects:list count:n atIndex:at];
    free(list);
}
- (void)insertObjectsFromArray:(id)a range:(NSRange)r atIndex:(unsigned long)at { [self insertObjectsFromArray:[(NSArray *)a subarrayWithRange:r] atIndex:at]; }
- (void)insertObjectsFromSet:(id)s atIndex:(unsigned long)at { [self insertObjectsFromArray:s atIndex:at]; }
- (void)insertObjectsFromOrderedSet:(id)s atIndex:(unsigned long)at { [self insertObjectsFromArray:s atIndex:at]; }
- (void)insertObjectsFromOrderedSet:(id)s range:(NSRange)r atIndex:(unsigned long)at { [self insertObjectsFromArray:[s array] range:r atIndex:at]; }
- (void)insertObjects:(id)objects atIndexes:(id)indexes {
    unsigned long k = 0;
    for (unsigned long i = [indexes firstIndex]; i != NSNotFound; i = [indexes indexGreaterThanIndex:i], k++)
        [self insertObject:[(NSArray *)objects objectAtIndex:k] atIndex:i];
}

- (void)removeObject:(id)o {
    unsigned long i = o ? [self indexOfObject:o] : NSNotFound;
    if (i != NSNotFound) [self removeObjectAtIndex:i];
}
- (void)removeObject:(id)o inRange:(NSRange)r {
    if ([self containsObject:o inRange:r]) [self removeObject:o];
}
- (void)removeAllObjects { for (unsigned long n = [self count]; n; n--) [self removeObjectAtIndex:n - 1]; }
- (void)removeFirstObject { if ([self count]) [self removeObjectAtIndex:0]; }
- (void)removeLastObject { if ([self count]) [self removeObjectAtIndex:[self count] - 1]; }
- (void)removeObjectsInRange:(NSRange)r { for (unsigned long i = r.length; i; i--) [self removeObjectAtIndex:r.location + i - 1]; }
- (void)removeObjectsAtIndexes:(id)indexes {
    for (unsigned long i = [indexes lastIndex]; i != NSNotFound; i = [indexes indexLessThanIndex:i]) [self removeObjectAtIndex:i];
}
// removes the objects in (or, with `keep`, not in) a list, within a range
- (void)pearRemove:(id)list inRange:(NSRange)r keeping:(BOOL)keep {
    CFMutableSetRef s = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
    unsigned long n;
    id *o = objectsOf(list, &n);
    for (unsigned long i = 0; i < n; i++) CFSetAddValue(s, o[i]);
    free(o);
    for (unsigned long i = r.location + r.length; i > r.location; i--)
        if ((CFSetContainsValue(s, [self objectAtIndex:i - 1]) != 0) != keep) [self removeObjectAtIndex:i - 1];
    CFRelease(s);
}
- (void)removeObjectsInArray:(id)a { [self pearRemove:a inRange:(NSRange){0, [self count]} keeping:0]; }
- (void)removeObjectsInSet:(id)a { [self removeObjectsInArray:a]; }
- (void)removeObjectsInOrderedSet:(id)a { [self removeObjectsInArray:a]; }
- (void)removeObjectsInArray:(id)a range:(NSRange)r { [self removeObjectsInArray:[(NSArray *)a subarrayWithRange:r]]; }
- (void)removeObjectsInOrderedSet:(id)a range:(NSRange)r { [self removeObjectsInArray:[[a array] subarrayWithRange:r]]; }
- (void)removeObjectsInRange:(NSRange)r inArray:(id)a { [self pearRemove:a inRange:r keeping:0]; }
- (void)removeObjectsInRange:(NSRange)r inSet:(id)a { [self pearRemove:a inRange:r keeping:0]; }
- (void)removeObjectsInRange:(NSRange)r inOrderedSet:(id)a { [self pearRemove:a inRange:r keeping:0]; }
- (void)removeObjectsInRange:(NSRange)r inArray:(id)a range:(NSRange)ar { [self pearRemove:[(NSArray *)a subarrayWithRange:ar] inRange:r keeping:0]; }
- (void)removeObjectsInRange:(NSRange)r inOrderedSet:(id)a range:(NSRange)ar { [self pearRemove:[[a array] subarrayWithRange:ar] inRange:r keeping:0]; }
- (void)removeObjectsPassingTest:(Test)t { [self removeObjectsAtIndexes:[self indexesOfObjectsPassingTest:t]]; }
- (void)removeObjectsWithOptions:(unsigned long)o passingTest:(Test)t { [self removeObjectsAtIndexes:[self indexesOfObjectsWithOptions:o passingTest:t]]; }
- (void)removeObjectsAtIndexes:(id)i options:(unsigned long)o passingTest:(Test)t { [self removeObjectsAtIndexes:[self indexesOfObjectsAtIndexes:i options:o passingTest:t]]; }

- (void)minusOrderedSet:(id)s { [self removeObjectsInArray:s]; }
- (void)minusSet:(id)s { [self removeObjectsInArray:s]; }
- (void)intersectOrderedSet:(id)s { [self pearRemove:s inRange:(NSRange){0, [self count]} keeping:1]; }
- (void)intersectSet:(id)s { [self pearRemove:s inRange:(NSRange){0, [self count]} keeping:1]; }
- (void)unionOrderedSet:(id)s { [self addObjectsFromArray:s]; }
- (void)unionSet:(id)s { [self addObjectsFromArray:s]; }
- (void)setArray:(id)a {
    unsigned long n;
    id *list = objectsOf(a, &n);
    for (unsigned long i = 0; i < n; i++) [list[i] retain];
    [self removeAllObjects];
    [self addObjects:list count:n];
    for (unsigned long i = 0; i < n; i++) [list[i] release];
    free(list);
}
- (void)setSet:(id)s { [self setArray:s]; }
- (void)setOrderedSet:(id)s { [self setArray:s]; }

- (void)setObject:(id)o atIndex:(unsigned long)i {
    if ([self containsObject:o]) return;
    if (i == [self count]) [self addObject:o];
    else [self replaceObjectAtIndex:i withObject:o];
}
- (void)setObject:(id)o atIndexedSubscript:(unsigned long)i { [self setObject:o atIndex:i]; }
- (void)setObject:(id)o { [self addObject:o]; }
- (void)replaceObject:(id)o { [self replaceObject:o inRange:(NSRange){0, [self count]}]; }
- (void)replaceObject:(id)o inRange:(NSRange)r {
    unsigned long i = [self indexOfObject:o];
    if (i != NSNotFound && i >= r.location && i - r.location < r.length) [self replaceObjectAtIndex:i withObject:o];
}
- (void)replaceObjectsInRange:(NSRange)r withObjects:(const id *)o count:(unsigned long)n {
    [self removeObjectsInRange:r];
    [self insertObjects:o count:n atIndex:r.location];
}
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromArray:(id)a {
    unsigned long n;
    id *list = objectsOf(a, &n);
    [self replaceObjectsInRange:r withObjects:list count:n];
    free(list);
}
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromArray:(id)a range:(NSRange)ar { [self replaceObjectsInRange:r withObjectsFromArray:[(NSArray *)a subarrayWithRange:ar]]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromSet:(id)a { [self replaceObjectsInRange:r withObjectsFromArray:a]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromOrderedSet:(id)a { [self replaceObjectsInRange:r withObjectsFromArray:a]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromOrderedSet:(id)a range:(NSRange)ar { [self replaceObjectsInRange:r withObjectsFromArray:[a array] range:ar]; }
- (void)replaceObjectsAtIndexes:(id)indexes withObjects:(id)objects {
    unsigned long k = 0;
    for (unsigned long i = [indexes firstIndex]; i != NSNotFound; i = [indexes indexGreaterThanIndex:i], k++)
        [self replaceObjectAtIndex:i withObject:[(NSArray *)objects objectAtIndex:k]];
}
- (void)exchangeObjectAtIndex:(unsigned long)i withObjectAtIndex:(unsigned long)j {
    range(i, [self count], "-[NSMutableOrderedSet exchangeObjectAtIndex:withObjectAtIndex:]");
    range(j, [self count], "-[NSMutableOrderedSet exchangeObjectAtIndex:withObjectAtIndex:]");
    if (i == j) return;
    if (i > j) { unsigned long t = i; i = j; j = t; }
    id a = [[self objectAtIndex:i] retain], b = [[self objectAtIndex:j] retain];
    [self removeObjectAtIndex:j];
    [self removeObjectAtIndex:i];
    [self insertObject:b atIndex:i];
    [self insertObject:a atIndex:j];
    [a release];
    [b release];
}
- (void)moveObjectsAtIndexes:(id)indexes toIndex:(unsigned long)to {
    id moved = [self objectsAtIndexes:indexes];
    [self removeObjectsAtIndexes:indexes];
    [self insertObjectsFromArray:moved atIndex:to];
}
- (void)sortRange:(NSRange)r options:(unsigned long)o usingComparator:(NSComparator)c {
    id sorted = [self sortedArrayFromRange:r options:o usingComparator:c];
    [self removeObjectsInRange:r];
    [self insertObjectsFromArray:sorted atIndex:r.location];
}
- (void)sortUsingComparator:(NSComparator)c { [self sortRange:(NSRange){0, [self count]} options:0 usingComparator:c]; }
- (void)sortWithOptions:(unsigned long)o usingComparator:(NSComparator)c { [self sortRange:(NSRange){0, [self count]} options:o usingComparator:c]; }
@end

#define PRIMITIVES \
    - (unsigned long)count { return CFArrayGetCount(_array); } \
    - (id)objectAtIndex:(unsigned long)i { range(i, CFArrayGetCount(_array), "-[__NSOrderedSet objectAtIndex:]"); return (id)CFArrayGetValueAtIndex(_array, i); } \
    - (unsigned long)indexOfObject:(id)o { \
        if (!o || !CFSetContainsValue(_set, o)) return NSNotFound; \
        CFIndex i = CFArrayGetFirstIndexOfValue(_array, CFRangeMake(0, CFArrayGetCount(_array)), o); \
        return i < 0 ? NSNotFound : (unsigned long)i; \
    } \
    - (void)dealloc { if (_array) CFRelease(_array); if (_set) CFRelease(_set); [super dealloc]; }

@implementation __NSOrderedSetI
PRIMITIVES
- (id)copyWithZone:(void *)zone { return [self retain]; }
@end

@implementation __NSFrozenOrderedSetM
@end

@implementation __NSOrderedSetM
PRIMITIVES
- (id)copyWithZone:(void *)zone {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id result = make([__NSFrozenOrderedSetM class], list, n, 0);
    free(list);
    return result;
}
- (void)insertObject:(id)o atIndex:(unsigned long)i {
    if (!o) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** -[__NSOrderedSetM insertObject:atIndex:]: object cannot be nil"));
    if (i > (unsigned long)CFArrayGetCount(_array)) range(i, CFArrayGetCount(_array), "-[__NSOrderedSetM insertObject:atIndex:]");
    if (CFSetContainsValue(_set, o)) return;
    CFSetAddValue(_set, o);
    CFArrayInsertValueAtIndex(_array, i, o);
}
- (void)removeObjectAtIndex:(unsigned long)i {
    range(i, CFArrayGetCount(_array), "-[__NSOrderedSetM removeObjectAtIndex:]");
    CFSetRemoveValue(_set, CFArrayGetValueAtIndex(_array, i));
    CFArrayRemoveValueAtIndex(_array, i);
}
- (void)replaceObjectAtIndex:(unsigned long)i withObject:(id)o {
    range(i, CFArrayGetCount(_array), "-[__NSOrderedSetM replaceObjectAtIndex:withObject:]");
    if (!o) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** -[__NSOrderedSetM replaceObjectAtIndex:withObject:]: object cannot be nil"));
    if (CFSetContainsValue(_set, o) && ![(id)CFArrayGetValueAtIndex(_array, i) isEqual:o]) return;
    CFSetRemoveValue(_set, CFArrayGetValueAtIndex(_array, i));
    CFSetAddValue(_set, o);
    CFArraySetValueAtIndex(_array, i, o);
}
- (void)removeAllObjects {
    CFArrayRemoveAllValues(_array);
    CFSetRemoveAllValues(_set);
}
@end

@implementation __NSOrderedSetArrayProxy
- (unsigned long)count { return [_of count]; }
- (id)objectAtIndex:(unsigned long)i { return [_of objectAtIndex:i]; }
- (id)copyWithZone:(void *)zone { return [[_of pearSnapshot] retain]; }
- (void)dealloc { [_of release]; [super dealloc]; }
@end

@implementation __NSOrderedSetSetProxy
- (unsigned long)count { return [_of count]; }
- (id)member:(id)o {
    unsigned long i = o ? [_of indexOfObject:o] : NSNotFound;
    return i == NSNotFound ? nil : [_of objectAtIndex:i];
}
- (id)objectEnumerator { return [_of objectEnumerator]; }
- (void)dealloc { [_of release]; [super dealloc]; }
@end
