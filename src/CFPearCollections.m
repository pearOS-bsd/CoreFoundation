// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The methods of NSArray / NSMutableArray / NSSet / NSMutableSet / NSDictionary / NSMutableDictionary that Apple's CoreFoundation
// defines (names from its Objective-C metadata; the behaviour is the documented one, checked against Apple's by tests/notify/collections.m
// style probes).  Everything is written on the primitive methods, so a subclass of a program's or Foundation's (bridged Swift
// collections) works too.  The classes are abstract: an -init... of exactly NSArray etc. answers a CF collection of this library
// instead of the object that +alloc made (Apple has placeholder classes for that).
#include "CFPearCollections.h"

void __CFPearRaise(const char *name, CFStringRef format, ...) {
    va_list args;
    va_start(args, format);
    CFStringRef reason = CFStringCreateWithFormatAndArguments(NULL, NULL, format, args);
    va_end(args);
    CFStringRef n = CFStringCreateWithCString(NULL, name, kCFStringEncodingUTF8);
    id e = ((id (*)(id, SEL, id, id, id))objc_msgSend)((id)objc_getClass("NSException"), sel_registerName("exceptionWithName:reason:userInfo:"), (id)n, (id)reason, nil);
    ((void (*)(id, SEL))objc_msgSend)(e, sel_registerName("raise"));
    abort();
}

#define RANGE_CHECK(range, count, what) \
    if ((range).location > (count) || (range).length > (count) - (range).location) \
        __CFPearRaise("NSRangeException", CFSTR("*** %s: range {%lu, %lu} extends beyond bounds [0 .. %ld]"), what, (range).location, (range).length, (long)(count) - 1)
#define NIL_CHECK(o, what) if (!(o)) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** %s: object cannot be nil"), what)

id *__CFPearObjects(id c, unsigned long *n) {
    unsigned long count = [c count], i = 0;
    id *list = (id *)malloc((count ? count : 1) * sizeof(id));
    if ([c respondsToSelector:sel_registerName("objectAtIndex:")]) {
        for (; i < count; i++) list[i] = [(NSArray *)c objectAtIndex:i];
    } else {
        id e = [c respondsToSelector:sel_registerName("keyEnumerator")] ? [(NSDictionary *)c keyEnumerator] : [(NSSet *)c objectEnumerator];
        for (id o = [e nextObject]; o && i < count; o = [e nextObject]) list[i++] = o;
    }
    *n = i;
    return list;
}

// the objects of a nil terminated argument list
static id *argumentList(id first, va_list args, unsigned long *n) {
    unsigned long count = 0, capacity = 16;
    id *list = (id *)malloc(capacity * sizeof(id));
    for (id o = first; o; o = va_arg(args, id)) {
        if (count == capacity) list = (id *)realloc(list, (capacity *= 2) * sizeof(id));
        list[count++] = o;
    }
    *n = count;
    return list;
}

// a stable merge sort (NSSortStable is free then)
typedef NSComparisonResult (^Order)(id, id);
static void mergeSort(id *a, id *t, unsigned long n, Order order) {
    if (n < 2) return;
    unsigned long m = n / 2, i = 0, j = m, k = 0;
    mergeSort(a, t, m, order);
    mergeSort(a + m, t, n - m, order);
    memcpy(t, a, m * sizeof(id));
    while (i < m && j < n) a[k++] = order(a[j], t[i]) < 0 ? a[j++] : t[i++];
    while (i < m) a[k++] = t[i++];
}
static void sortObjects(id *a, unsigned long n, Order order) {
    id *t = (id *)malloc((n / 2 + 1) * sizeof(id));
    mergeSort(a, t, n, order);
    free(t);
}
static Order selectorOrder(SEL s) { return [[^NSComparisonResult(id x, id y) { return ((NSComparisonResult (*)(id, SEL, id))objc_msgSend)(x, s, y); } copy] autorelease]; }
static Order functionOrder(PearCompareFunction f, void *context) { return [[^NSComparisonResult(id x, id y) { return f(x, y, context); } copy] autorelease]; }

static id newArray(const id *objects, unsigned long n) { return (id)CFArrayCreate(NULL, (const void **)objects, n, &kCFTypeArrayCallBacks); }
static id newMutableArray(const id *objects, unsigned long n) {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (unsigned long i = 0; i < n; i++) CFArrayAppendValue(a, objects[i]);
    return (id)a;
}
static id arrayOf(const id *objects, unsigned long n) { return AUTO(newArray(objects, n)); }

// CF sets; a dictionary copies its keys (NSCopying), as Apple's
static id newSet(const id *objects, unsigned long n, Boolean mutable) {
    CFMutableSetRef s = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
    for (unsigned long i = 0; i < n; i++) {
        NIL_CHECK(objects[i], "-[NSSet initWithObjects:count:]");
        CFSetAddValue(s, objects[i]);
    }
    if (mutable) return (id)s;
    CFSetRef copy = CFSetCreateCopy(NULL, s);
    CFRelease(s);
    return (id)copy;
}
static void putKey(CFMutableDictionaryRef d, id value, id key) {
    NIL_CHECK(value, "-[NSDictionary setObject:forKey:]");
    NIL_CHECK(key, "-[NSDictionary setObject:forKey:] key");
    id copy = [key copyWithZone:0];
    CFDictionarySetValue(d, copy, value);
    [copy release];
}
static id newDictionary(const id *values, const id *keys, unsigned long n, Boolean mutable) {
    CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    for (unsigned long i = 0; i < n; i++) putKey(d, values[i], keys[i]);
    if (mutable) return (id)d;
    CFDictionaryRef copy = CFDictionaryCreateCopy(NULL, d);
    CFRelease(d);
    return (id)copy;
}

// an -init on exactly the abstract class: the caller's object goes, a CF one (retained) takes its place
#define EXACT(class) (object_getClass((id)self) == objc_getClass(#class))
#define REPLACE(value) do { id made = (value); [self release]; return made; } while (0)

static id indexSet(void) { return [[[objc_getClass("NSMutableIndexSet") alloc] init] autorelease]; }
static void addIndex(id set, unsigned long i) { ((void (*)(id, SEL, unsigned long))objc_msgSend)(set, sel_registerName("addIndex:"), i); }
static unsigned long nextIndex(id set, unsigned long after) {
    return ((unsigned long (*)(id, SEL, unsigned long))objc_msgSend)(set, sel_registerName(after == NSNotFound ? "firstIndex" : "indexGreaterThanIndex:"), after);
}
static unsigned long *indexList(id set, unsigned long *n) {
    unsigned long count = set ? [set count] : 0, i = 0, index = NSNotFound;
    unsigned long *list = (unsigned long *)malloc((count ? count : 1) * sizeof(unsigned long));
    for (; i < count; i++) list[i] = index = nextIndex(set, index);
    *n = count;
    return list;
}

// the objects of a list, each copied when asked to
static id *copies(id *list, unsigned long n, BOOL flag) {
    if (flag) for (unsigned long i = 0; i < n; i++) list[i] = [[list[i] copyWithZone:0] autorelease];
    return list;
}

#pragma mark - NSArray

@interface NSArray (PearCFEnumerator)
- (id)pearEnumeratorReverse:(BOOL)reverse;
@end

@implementation NSArray (PearCF)
+ (id)array { return [[[self alloc] initWithObjects:0 count:0] autorelease]; }
+ (id)arrayWithObject:(id)o { return [[[self alloc] initWithObjects:&o count:1] autorelease]; }
+ (id)arrayWithObjects:(const id *)objects count:(unsigned long)n { return [[[self alloc] initWithObjects:objects count:n] autorelease]; }
+ (id)arrayWithObjects:(id)first, ... {
    va_list args;
    va_start(args, first);
    unsigned long n;
    id *list = argumentList(first, args, &n);
    va_end(args);
    id result = [[[self alloc] initWithObjects:list count:n] autorelease];
    free(list);
    return result;
}
+ (id)arrayWithArray:(id)a { return [[[self alloc] initWithArray:a copyItems:0] autorelease]; }
+ (id)arrayWithArray:(id)a copyItems:(BOOL)flag { return [[[self alloc] initWithArray:a copyItems:flag] autorelease]; }
+ (id)arrayWithArray:(id)a range:(NSRange)r { return [[[self alloc] initWithArray:a range:r copyItems:0] autorelease]; }
+ (id)arrayWithArray:(id)a range:(NSRange)r copyItems:(BOOL)flag { return [[[self alloc] initWithArray:a range:r copyItems:flag] autorelease]; }
+ (id)arrayWithSet:(id)s { return [[[self alloc] initWithSet:s copyItems:0] autorelease]; }
+ (id)arrayWithSet:(id)s copyItems:(BOOL)flag { return [[[self alloc] initWithSet:s copyItems:flag] autorelease]; }
+ (id)arrayWithOrderedSet:(id)s { return [[[self alloc] initWithOrderedSet:s range:(NSRange){0, [s count]} copyItems:0] autorelease]; }
+ (id)arrayWithOrderedSet:(id)s copyItems:(BOOL)flag { return [[[self alloc] initWithOrderedSet:s range:(NSRange){0, [s count]} copyItems:flag] autorelease]; }
+ (id)arrayWithOrderedSet:(id)s range:(NSRange)r { return [[[self alloc] initWithOrderedSet:s range:r copyItems:0] autorelease]; }
+ (id)arrayWithOrderedSet:(id)s range:(NSRange)r copyItems:(BOOL)flag { return [[[self alloc] initWithOrderedSet:s range:r copyItems:flag] autorelease]; }
+ (id)newArrayWithObjects:(const id *)o count:(unsigned long)n { return newArray(o, n); }
+ (BOOL)supportsSecureCoding { return 1; }

- (id)init {
    if (EXACT(NSArray)) REPLACE(newArray(0, 0));
    if (EXACT(NSMutableArray)) REPLACE(newMutableArray(0, 0));
    return self;
}
- (id)initWithObjects:(const id *)objects count:(unsigned long)n {
    for (unsigned long i = 0; i < n; i++) NIL_CHECK(objects[i], "-[NSArray initWithObjects:count:]");
    if (EXACT(NSArray)) REPLACE(newArray(objects, n));
    if (EXACT(NSMutableArray)) REPLACE(newMutableArray(objects, n));
    // a subclass of the mutable class starts with initWithCapacity: and is filled through its primitives, as on macOS
    if ([self isKindOfClass:[NSMutableArray class]] && (self = [(NSMutableArray *)self initWithCapacity:n]))
        for (unsigned long i = 0; i < n; i++) [(NSMutableArray *)self insertObject:objects[i] atIndex:i];
    return self;
}
- (id)initWithObject:(id)o { return [self initWithObjects:&o count:1]; }
// Foundation hands over a malloc'd buffer whose objects it has retained; the array keeps them, the buffer is freed
- (id)_initByAdoptingBuffer:(id *)buffer count:(unsigned long)count size:(unsigned long)size {
    (void)size;
    id result = [self initWithObjects:buffer count:count];
    for (unsigned long i = 0; i < count; i++) [buffer[i] release];
    free(buffer);
    return result;
}
- (id)initWithObjects:(id)first, ... {
    va_list args;
    va_start(args, first);
    unsigned long n;
    id *list = argumentList(first, args, &n);
    va_end(args);
    id result = [self initWithObjects:list count:n];
    free(list);
    return result;
}
- (id)initWithArray:(id)a range:(NSRange)r copyItems:(BOOL)flag {
    unsigned long n;
    id *list = __CFPearObjects(a, &n);
    RANGE_CHECK(r, n, "-[NSArray initWithArray:range:copyItems:]");
    id result = [self initWithObjects:copies(list + r.location, r.length, flag) count:r.length];
    free(list);
    return result;
}
- (id)initWithArray:(id)a { return [self initWithArray:a copyItems:0]; }
- (id)initWithArray:(id)a copyItems:(BOOL)flag { return [self initWithArray:a range:(NSRange){0, [a count]} copyItems:flag]; }
- (id)initWithArray:(id)a range:(NSRange)r { return [self initWithArray:a range:r copyItems:0]; }
- (id)initWithSet:(id)s { return [self initWithSet:s copyItems:0]; }
- (id)initWithSet:(id)s copyItems:(BOOL)flag {
    unsigned long n;
    id *list = __CFPearObjects(s, &n);
    id result = [self initWithObjects:copies(list, n, flag) count:n];
    free(list);
    return result;
}
- (id)initWithOrderedSet:(id)s { return [self initWithOrderedSet:s copyItems:0]; }
- (id)initWithOrderedSet:(id)s copyItems:(BOOL)flag { return [self initWithOrderedSet:s range:(NSRange){0, [s count]} copyItems:flag]; }
- (id)initWithOrderedSet:(id)s range:(NSRange)r { return [self initWithOrderedSet:s range:r copyItems:0]; }
- (id)initWithOrderedSet:(id)s range:(NSRange)r copyItems:(BOOL)flag { return [self initWithArray:s range:r copyItems:flag]; }
- (BOOL)isNSArray__ { return 1; }

- (void)getObjects:(id *)objects { [self getObjects:objects range:(NSRange){0, [self count]}]; }
- (id)firstObject { return [self count] ? [self objectAtIndex:0] : nil; }
- (id)lastObject { unsigned long n = [self count]; return n ? [self objectAtIndex:n - 1] : nil; }
- (id)objectAtIndexedSubscript:(unsigned long)i { return [self objectAtIndex:i]; }
- (id)allObjects { return AUTO([self copyWithZone:0]); }

- (unsigned long)indexOfObject:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSArray indexOfObject:inRange:]");
    for (unsigned long i = r.location; i < r.location + r.length; i++) {
        id x = [self objectAtIndex:i];
        if (x == o || [x isEqual:o]) return i;
    }
    return NSNotFound;
}
- (unsigned long)indexOfObject:(id)o { return [self indexOfObject:o inRange:(NSRange){0, [self count]}]; }
- (unsigned long)indexOfObjectIdenticalTo:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSArray indexOfObjectIdenticalTo:inRange:]");
    for (unsigned long i = r.location; i < r.location + r.length; i++) if ([self objectAtIndex:i] == o) return i;
    return NSNotFound;
}
- (unsigned long)indexOfObjectIdenticalTo:(id)o { return [self indexOfObjectIdenticalTo:o inRange:(NSRange){0, [self count]}]; }
- (BOOL)containsObject:(id)o { return [self indexOfObject:o] != NSNotFound; }
- (BOOL)containsObject:(id)o inRange:(NSRange)r { return [self indexOfObject:o inRange:r] != NSNotFound; }
- (BOOL)containsObjectIdenticalTo:(id)o { return [self indexOfObjectIdenticalTo:o] != NSNotFound; }
- (BOOL)containsObjectIdenticalTo:(id)o inRange:(NSRange)r { return [self indexOfObjectIdenticalTo:o inRange:r] != NSNotFound; }
- (unsigned long)countForObject:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSArray countForObject:inRange:]");
    unsigned long c = 0;
    for (unsigned long i = r.location; i < r.location + r.length; i++) if ([[self objectAtIndex:i] isEqual:o]) c++;
    return c;
}
- (unsigned long)countForObject:(id)o { return [self countForObject:o inRange:(NSRange){0, [self count]}]; }

- (id)indexesOfObject:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSArray indexesOfObject:inRange:]");
    id set = indexSet();
    for (unsigned long i = r.location; i < r.location + r.length; i++) if ([[self objectAtIndex:i] isEqual:o]) addIndex(set, i);
    return set;
}
- (id)indexesOfObject:(id)o { return [self indexesOfObject:o inRange:(NSRange){0, [self count]}]; }
- (id)indexesOfObjectIdenticalTo:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSArray indexesOfObjectIdenticalTo:inRange:]");
    id set = indexSet();
    for (unsigned long i = r.location; i < r.location + r.length; i++) if ([self objectAtIndex:i] == o) addIndex(set, i);
    return set;
}
- (id)indexesOfObjectIdenticalTo:(id)o { return [self indexesOfObjectIdenticalTo:o inRange:(NSRange){0, [self count]}]; }

// enumeration by blocks: NSEnumerationReverse is honoured, concurrent runs one after the other (allowed)
- (void)enumerateObjectsWithOptions:(unsigned long)options usingBlock:(void (^)(id, unsigned long, BOOL *))block {
    unsigned long n = [self count];
    BOOL stop = 0;
    for (unsigned long k = 0; k < n && !stop; k++) {
        unsigned long i = options & NSEnumerationReverse ? n - 1 - k : k;
        block([self objectAtIndex:i], i, &stop);
    }
}
- (void)enumerateObjectsUsingBlock:(void (^)(id, unsigned long, BOOL *))block { [self enumerateObjectsWithOptions:0 usingBlock:block]; }
- (void)enumerateObjectsAtIndexes:(id)indexes options:(unsigned long)options usingBlock:(void (^)(id, unsigned long, BOOL *))block {
    unsigned long n;
    unsigned long *list = indexList(indexes, &n);
    BOOL stop = 0;
    for (unsigned long k = 0; k < n && !stop; k++) {
        unsigned long i = list[options & NSEnumerationReverse ? n - 1 - k : k];
        block([self objectAtIndex:i], i, &stop);
    }
    free(list);
}
- (unsigned long)indexOfObjectWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    __block unsigned long found = NSNotFound;
    [self enumerateObjectsWithOptions:options usingBlock:^(id o, unsigned long i, BOOL *stop) { if (test(o, i, stop)) { found = i; *stop = 1; } }];
    return found;
}
- (unsigned long)indexOfObjectPassingTest:(BOOL (^)(id, unsigned long, BOOL *))test { return [self indexOfObjectWithOptions:0 passingTest:test]; }
- (unsigned long)indexOfObjectAtIndexes:(id)indexes options:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    __block unsigned long found = NSNotFound;
    [self enumerateObjectsAtIndexes:indexes options:options usingBlock:^(id o, unsigned long i, BOOL *stop) { if (test(o, i, stop)) { found = i; *stop = 1; } }];
    return found;
}
- (id)indexesOfObjectsWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    id set = indexSet();
    [self enumerateObjectsWithOptions:options usingBlock:^(id o, unsigned long i, BOOL *stop) { if (test(o, i, stop)) addIndex(set, i); }];
    return set;
}
- (id)indexesOfObjectsPassingTest:(BOOL (^)(id, unsigned long, BOOL *))test { return [self indexesOfObjectsWithOptions:0 passingTest:test]; }
- (id)indexesOfObjectsAtIndexes:(id)indexes options:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    id set = indexSet();
    [self enumerateObjectsAtIndexes:indexes options:options usingBlock:^(id o, unsigned long i, BOOL *stop) { if (test(o, i, stop)) addIndex(set, i); }];
    return set;
}
- (id)objectWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    unsigned long i = [self indexOfObjectWithOptions:options passingTest:test];
    return i == NSNotFound ? nil : [self objectAtIndex:i];
}
- (id)objectPassingTest:(BOOL (^)(id, unsigned long, BOOL *))test { return [self objectWithOptions:0 passingTest:test]; }
- (id)objectAtIndexes:(id)indexes options:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    unsigned long i = [self indexOfObjectAtIndexes:indexes options:options passingTest:test];
    return i == NSNotFound ? nil : [self objectAtIndex:i];
}
- (id)objectsAtIndexes:(id)indexes {
    unsigned long n;
    unsigned long *list = indexList(indexes, &n);
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (unsigned long i = 0; i < n; i++) CFArrayAppendValue(a, [self objectAtIndex:list[i]]);
    free(list);
    return AUTO(a);
}
- (id)objectsWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    [self enumerateObjectsWithOptions:options usingBlock:^(id o, unsigned long i, BOOL *stop) { if (test(o, i, stop)) CFArrayAppendValue(a, o); }];
    return AUTO(a);
}
- (id)objectsPassingTest:(BOOL (^)(id, unsigned long, BOOL *))test { return [self objectsWithOptions:0 passingTest:test]; }
- (id)objectsAtIndexes:(id)indexes options:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    [self enumerateObjectsAtIndexes:indexes options:options usingBlock:^(id o, unsigned long i, BOOL *stop) { if (test(o, i, stop)) CFArrayAppendValue(a, o); }];
    return AUTO(a);
}

- (id)objectEnumerator {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id e = [arrayOf(list, n) pearEnumeratorReverse:0];
    free(list);
    return e;
}
- (id)reverseObjectEnumerator {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id e = [arrayOf(list, n) pearEnumeratorReverse:1];
    free(list);
    return e;
}
- (id)reversedArray {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    for (unsigned long i = 0; i < n / 2; i++) { id t = list[i]; list[i] = list[n - 1 - i]; list[n - 1 - i] = t; }
    id a = arrayOf(list, n);
    free(list);
    return a;
}

- (id)arrayByAddingObject:(id)o {
    NIL_CHECK(o, "-[NSArray arrayByAddingObject:]");
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    list = (id *)realloc(list, (n + 1) * sizeof(id));
    list[n] = o;
    id a = arrayOf(list, n + 1);
    free(list);
    return a;
}
- (id)arrayByAddingObjectsFromArray:(id)other {
    id m = AUTO([self mutableCopyWithZone:0]);
    unsigned long n;
    id *list = __CFPearObjects(other, &n);
    for (unsigned long i = 0; i < n; i++) CFArrayAppendValue((CFMutableArrayRef)m, list[i]);
    free(list);
    return m;
}
- (id)arrayByApplyingSelector:(SEL)s {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (unsigned long i = 0, n = [self count]; i < n; i++) {
        id o = [[self objectAtIndex:i] performSelector:s];
        NIL_CHECK(o, "-[NSArray arrayByApplyingSelector:]");
        CFArrayAppendValue(a, o);
    }
    return AUTO(a);
}
- (id)arrayByExcludingObjectsInArray:(id)other {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (unsigned long i = 0, n = [self count]; i < n; i++) {
        id o = [self objectAtIndex:i];
        if (![other containsObject:o]) CFArrayAppendValue(a, o);
    }
    return AUTO(a);
}
- (id)arrayByExcludingToObjectsInArray:(id)other { return [self arrayByExcludingObjectsInArray:other]; }
- (id)subarrayWithRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSArray subarrayWithRange:]");
    id *list = (id *)malloc((r.length ? r.length : 1) * sizeof(id));
    [self getObjects:list range:r];
    id a = arrayOf(list, r.length);
    free(list);
    return a;
}
- (id)firstObjectCommonWithArray:(id)other {
    for (unsigned long i = 0, n = [self count]; i < n; i++) {
        id o = [self objectAtIndex:i];
        if ([other containsObject:o]) return o;
    }
    return nil;
}
- (BOOL)isEqualToArray:(id)other {
    if (other == self) return 1;
    unsigned long n = [self count];
    if (!other || [other count] != n) return 0;
    for (unsigned long i = 0; i < n; i++) {
        id x = [self objectAtIndex:i], y = [other objectAtIndex:i];
        if (x != y && ![x isEqual:y]) return 0;
    }
    return 1;
}
- (id)componentsJoinedByString:(id)separator {
    CFMutableStringRef s = CFStringCreateMutable(NULL, 0);
    for (unsigned long i = 0, n = [self count]; i < n; i++) {
        if (i) CFStringAppend(s, (CFStringRef)separator);
        id d = [[self objectAtIndex:i] description];
        if (d) CFStringAppend(s, (CFStringRef)d);
    }
    return AUTO(s);
}
- (void)makeObjectsPerformSelector:(SEL)s { for (unsigned long i = 0, n = [self count]; i < n; i++) [[self objectAtIndex:i] performSelector:s]; }
- (void)makeObjectsPerformSelector:(SEL)s withObject:(id)a { for (unsigned long i = 0, n = [self count]; i < n; i++) [[self objectAtIndex:i] performSelector:s withObject:a]; }

- (id)pearSorted:(NSRange)r order:(Order)order {
    RANGE_CHECK(r, [self count], "-[NSArray sortedArrayFromRange:options:usingComparator:]");
    id *list = (id *)malloc((r.length ? r.length : 1) * sizeof(id));
    [self getObjects:list range:r];
    sortObjects(list, r.length, order);
    id a = arrayOf(list, r.length);
    free(list);
    return a;
}
- (id)sortedArrayUsingSelector:(SEL)s { return [self pearSorted:(NSRange){0, [self count]} order:selectorOrder(s)]; }
- (id)sortedArrayUsingComparator:(NSComparator)c { return [self pearSorted:(NSRange){0, [self count]} order:c]; }
- (id)sortedArrayWithOptions:(unsigned long)o usingComparator:(NSComparator)c { return [self pearSorted:(NSRange){0, [self count]} order:c]; }
- (id)sortedArrayFromRange:(NSRange)r options:(unsigned long)o usingComparator:(NSComparator)c { return [self pearSorted:r order:c]; }
- (id)sortedArrayUsingFunction:(PearCompareFunction)f context:(void *)context { return [self pearSorted:(NSRange){0, [self count]} order:functionOrder(f, context)]; }

- (unsigned long)indexOfObject:(id)o inSortedRange:(NSRange)r options:(unsigned long)options usingComparator:(NSComparator)c {
    RANGE_CHECK(r, [self count], "-[NSArray indexOfObject:inSortedRange:options:usingComparator:]");
    unsigned long low = r.location, high = r.location + r.length;
    Boolean last = (options & NSBinarySearchingLastEqual) != 0, insertion = (options & NSBinarySearchingInsertionIndex) != 0;
    while (low < high) {
        unsigned long mid = low + (high - low) / 2;
        NSComparisonResult x = c([self objectAtIndex:mid], o);
        if (x < 0 || (x == 0 && last)) low = mid + 1;
        else high = mid;
    }
    if (insertion) return low;
    unsigned long i = last ? low - 1 : low;
    if ((last && low == r.location) || (!last && low == r.location + r.length)) return NSNotFound;
    return c([self objectAtIndex:i], o) == 0 ? i : NSNotFound;
}
@end

#pragma mark - NSMutableArray

@implementation NSMutableArray (PearCF)
+ (id)arrayWithCapacity:(unsigned long)n { return [[[self alloc] initWithCapacity:n] autorelease]; }
- (id)initWithCapacity:(unsigned long)n {
    if (EXACT(NSMutableArray)) REPLACE(newMutableArray(0, 0));
    return self;
}
- (void)setObject:(id)o atIndexedSubscript:(unsigned long)i {
    if (i == [self count]) [self addObject:o];
    else [self replaceObjectAtIndex:i withObject:o];
}
- (void)addObjects:(const id *)objects count:(unsigned long)n { for (unsigned long i = 0; i < n; i++) [self addObject:objects[i]]; }
- (void)insertObjects:(const id *)objects count:(unsigned long)n atIndex:(unsigned long)at { for (unsigned long i = 0; i < n; i++) [self insertObject:objects[i] atIndex:at + i]; }
- (void)insertObjectsFromArray:(id)a range:(NSRange)r atIndex:(unsigned long)at {
    unsigned long n;
    id *list = __CFPearObjects(a, &n);	// a copy first: a may be self
    RANGE_CHECK(r, n, "-[NSMutableArray insertObjectsFromArray:range:atIndex:]");
    for (unsigned long i = 0; i < n; i++) objc_retain(list[i]);
    [self insertObjects:list + r.location count:r.length atIndex:at];
    for (unsigned long i = 0; i < n; i++) objc_release(list[i]);
    free(list);
}
- (void)insertObjectsFromArray:(id)a atIndex:(unsigned long)at { [self insertObjectsFromArray:a range:(NSRange){0, [a count]} atIndex:at]; }
- (void)insertObjectsFromSet:(id)s atIndex:(unsigned long)at {
    unsigned long n;
    id *list = __CFPearObjects(s, &n);
    [self insertObjects:list count:n atIndex:at];
    free(list);
}
- (void)insertObjectsFromOrderedSet:(id)s atIndex:(unsigned long)at { [self insertObjectsFromArray:s atIndex:at]; }
- (void)insertObjectsFromOrderedSet:(id)s range:(NSRange)r atIndex:(unsigned long)at { [self insertObjectsFromArray:s range:r atIndex:at]; }
- (void)insertObjects:(id)objects atIndexes:(id)indexes {
    unsigned long n;
    unsigned long *list = indexList(indexes, &n);
    if (n != [objects count]) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** -[NSMutableArray insertObjects:atIndexes:]: count of array (%lu) differs from count of index set (%lu)"), [objects count], n);
    for (unsigned long i = 0; i < n; i++) [self insertObject:[objects objectAtIndex:i] atIndex:list[i]];
    free(list);
}
- (void)addObjectsFromArray:(id)a { [self insertObjectsFromArray:a atIndex:[self count]]; }
- (void)addObjectsFromArray:(id)a range:(NSRange)r { [self insertObjectsFromArray:a range:r atIndex:[self count]]; }
- (void)addObjectsFromSet:(id)s { [self insertObjectsFromSet:s atIndex:[self count]]; }
- (void)addObjectsFromOrderedSet:(id)s { [self insertObjectsFromArray:s atIndex:[self count]]; }
- (void)addObjectsFromOrderedSet:(id)s range:(NSRange)r { [self insertObjectsFromArray:s range:r atIndex:[self count]]; }

- (void)removeObjectsInRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSMutableArray removeObjectsInRange:]");
    for (unsigned long i = r.length; i; i--) [self removeObjectAtIndex:r.location + i - 1];
}
- (void)removeFirstObject { if ([self count]) [self removeObjectAtIndex:0]; }
- (void)removeObject:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSMutableArray removeObject:inRange:]");
    objc_retain(o);
    for (unsigned long i = r.location + r.length; i > r.location; i--) {
        id x = [self objectAtIndex:i - 1];
        if (x == o || [x isEqual:o]) [self removeObjectAtIndex:i - 1];
    }
    objc_release(o);
}
- (void)removeObject:(id)o { [self removeObject:o inRange:(NSRange){0, [self count]}]; }
- (void)removeObjectIdenticalTo:(id)o inRange:(NSRange)r {
    RANGE_CHECK(r, [self count], "-[NSMutableArray removeObjectIdenticalTo:inRange:]");
    for (unsigned long i = r.location + r.length; i > r.location; i--) if ([self objectAtIndex:i - 1] == o) [self removeObjectAtIndex:i - 1];
}
- (void)removeObjectIdenticalTo:(id)o { [self removeObjectIdenticalTo:o inRange:(NSRange){0, [self count]}]; }
- (void)removeObjectsAtIndexes:(id)indexes {
    unsigned long n;
    unsigned long *list = indexList(indexes, &n);
    while (n) [self removeObjectAtIndex:list[--n]];
    free(list);
}
- (void)removeObjectsInRange:(NSRange)r inArray:(id)other {
    RANGE_CHECK(r, [self count], "-[NSMutableArray removeObjectsInRange:inArray:]");
    for (unsigned long i = r.location + r.length; i > r.location; i--) if ([other containsObject:[self objectAtIndex:i - 1]]) [self removeObjectAtIndex:i - 1];
}
- (void)removeObjectsInArray:(id)other { [self removeObjectsInRange:(NSRange){0, [self count]} inArray:other == self ? AUTO([other copyWithZone:0]) : other]; }
- (void)removeObjectsInArray:(id)other range:(NSRange)r { [self removeObjectsInRange:(NSRange){0, [self count]} inArray:[other subarrayWithRange:r]]; }
- (void)removeObjectsInRange:(NSRange)r inArray:(id)other range:(NSRange)o { [self removeObjectsInRange:r inArray:[other subarrayWithRange:o]]; }
- (void)removeObjectsInOrderedSet:(id)s { [self removeObjectsInRange:(NSRange){0, [self count]} inArray:s]; }
- (void)removeObjectsInOrderedSet:(id)s range:(NSRange)r { [self removeObjectsInArray:s range:r]; }
- (void)removeObjectsInRange:(NSRange)r inOrderedSet:(id)s { [self removeObjectsInRange:r inArray:s]; }
- (void)removeObjectsInRange:(NSRange)r inOrderedSet:(id)s range:(NSRange)o { [self removeObjectsInRange:r inArray:s range:o]; }
- (void)removeObjectsInSet:(id)s {
    for (unsigned long i = [self count]; i; i--) if ([s member:[self objectAtIndex:i - 1]]) [self removeObjectAtIndex:i - 1];
}
- (void)removeObjectsInRange:(NSRange)r inSet:(id)s {
    RANGE_CHECK(r, [self count], "-[NSMutableArray removeObjectsInRange:inSet:]");
    for (unsigned long i = r.location + r.length; i > r.location; i--) if ([s member:[self objectAtIndex:i - 1]]) [self removeObjectAtIndex:i - 1];
}
- (void)removeObjectsWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test { [self removeObjectsAtIndexes:[self indexesOfObjectsWithOptions:options passingTest:test]]; }
- (void)removeObjectsPassingTest:(BOOL (^)(id, unsigned long, BOOL *))test { [self removeObjectsWithOptions:0 passingTest:test]; }
- (void)removeObjectsAtIndexes:(id)indexes options:(unsigned long)options passingTest:(BOOL (^)(id, unsigned long, BOOL *))test {
    [self removeObjectsAtIndexes:[self indexesOfObjectsAtIndexes:indexes options:options passingTest:test]];
}

- (void)replaceObject:(id)o inRange:(NSRange)r {
    unsigned long i = [self indexOfObject:o inRange:r];
    if (i != NSNotFound) [self replaceObjectAtIndex:i withObject:o];
}
- (void)replaceObject:(id)o { [self replaceObject:o inRange:(NSRange){0, [self count]}]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromArray:(id)a range:(NSRange)from {
    unsigned long n;
    id *list = __CFPearObjects(a, &n);
    RANGE_CHECK(from, n, "-[NSMutableArray replaceObjectsInRange:withObjectsFromArray:range:]");
    for (unsigned long i = 0; i < n; i++) objc_retain(list[i]);
    [self removeObjectsInRange:r];
    [self insertObjects:list + from.location count:from.length atIndex:r.location];
    for (unsigned long i = 0; i < n; i++) objc_release(list[i]);
    free(list);
}
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromArray:(id)a { [self replaceObjectsInRange:r withObjectsFromArray:a range:(NSRange){0, [a count]}]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromOrderedSet:(id)s { [self replaceObjectsInRange:r withObjectsFromArray:s]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromOrderedSet:(id)s range:(NSRange)from { [self replaceObjectsInRange:r withObjectsFromArray:s range:from]; }
- (void)replaceObjectsInRange:(NSRange)r withObjectsFromSet:(id)s {
    unsigned long n;
    id *list = __CFPearObjects(s, &n);
    [self replaceObjectsInRange:r withObjectsFromArray:arrayOf(list, n)];
    free(list);
}
- (void)replaceObjectsAtIndexes:(id)indexes withObjects:(id)objects {
    unsigned long n;
    unsigned long *list = indexList(indexes, &n);
    for (unsigned long i = 0; i < n; i++) [self replaceObjectAtIndex:list[i] withObject:[objects objectAtIndex:i]];
    free(list);
}
- (void)setArray:(id)a { [self replaceObjectsInRange:(NSRange){0, [self count]} withObjectsFromArray:a]; }
- (void)setSet:(id)s { [self replaceObjectsInRange:(NSRange){0, [self count]} withObjectsFromSet:s]; }
- (void)setOrderedSet:(id)s { [self setArray:s]; }
- (void)moveObjectsAtIndexes:(id)indexes toIndex:(unsigned long)to {
    id moved = [self objectsAtIndexes:indexes];
    [self removeObjectsAtIndexes:indexes];
    [self insertObjectsFromArray:moved atIndex:to];
}

- (void)pearSort:(NSRange)r order:(Order)order {
    RANGE_CHECK(r, [self count], "-[NSMutableArray sortRange:options:usingComparator:]");
    id *list = (id *)malloc((r.length ? r.length : 1) * sizeof(id));
    [self getObjects:list range:r];
    for (unsigned long i = 0; i < r.length; i++) objc_retain(list[i]);
    sortObjects(list, r.length, order);
    for (unsigned long i = 0; i < r.length; i++) {
        [self replaceObjectAtIndex:r.location + i withObject:list[i]];
        objc_release(list[i]);
    }
    free(list);
}
- (void)sortUsingSelector:(SEL)s { [self pearSort:(NSRange){0, [self count]} order:selectorOrder(s)]; }
- (void)sortUsingComparator:(NSComparator)c { [self pearSort:(NSRange){0, [self count]} order:c]; }
- (void)sortWithOptions:(unsigned long)o usingComparator:(NSComparator)c { [self pearSort:(NSRange){0, [self count]} order:c]; }
- (void)sortRange:(NSRange)r options:(unsigned long)o usingComparator:(NSComparator)c { [self pearSort:r order:c]; }
- (void)sortUsingFunction:(PearCompareFunction)f context:(void *)context { [self pearSort:(NSRange){0, [self count]} order:functionOrder(f, context)]; }
- (void)sortUsingFunction:(PearCompareFunction)f context:(void *)context range:(NSRange)r { [self pearSort:r order:functionOrder(f, context)]; }
@end

#pragma mark - NSSet, NSMutableSet

@implementation NSSet (PearCF)
+ (id)set { return [[[self alloc] initWithObjects:0 count:0] autorelease]; }
+ (id)setWithObject:(id)o { return [[[self alloc] initWithObjects:&o count:1] autorelease]; }
+ (id)setWithObjects:(const id *)objects count:(unsigned long)n { return [[[self alloc] initWithObjects:objects count:n] autorelease]; }
+ (id)setWithObjects:(id)first, ... {
    va_list args;
    va_start(args, first);
    unsigned long n;
    id *list = argumentList(first, args, &n);
    va_end(args);
    id result = [[[self alloc] initWithObjects:list count:n] autorelease];
    free(list);
    return result;
}
+ (id)setWithSet:(id)s { return [[[self alloc] initWithSet:s copyItems:0] autorelease]; }
+ (id)setWithArray:(id)a { return [[[self alloc] initWithArray:a copyItems:0] autorelease]; }
+ (id)setWithArray:(id)a copyItems:(BOOL)flag { return [[[self alloc] initWithArray:a copyItems:flag] autorelease]; }
+ (id)setWithArray:(id)a range:(NSRange)r { return [[[self alloc] initWithArray:a range:r copyItems:0] autorelease]; }
+ (id)setWithArray:(id)a range:(NSRange)r copyItems:(BOOL)flag { return [[[self alloc] initWithArray:a range:r copyItems:flag] autorelease]; }
+ (id)setWithSet:(id)s copyItems:(BOOL)flag { return [[[self alloc] initWithSet:s copyItems:flag] autorelease]; }
+ (id)setWithOrderedSet:(id)s { return [[[self alloc] initWithArray:s copyItems:0] autorelease]; }
+ (id)setWithOrderedSet:(id)s copyItems:(BOOL)flag { return [[[self alloc] initWithArray:s copyItems:flag] autorelease]; }
+ (id)setWithOrderedSet:(id)s range:(NSRange)r { return [[[self alloc] initWithArray:s range:r copyItems:0] autorelease]; }
+ (id)setWithOrderedSet:(id)s range:(NSRange)r copyItems:(BOOL)flag { return [[[self alloc] initWithArray:s range:r copyItems:flag] autorelease]; }
+ (id)newSetWithObjects:(const id *)o count:(unsigned long)n { return newSet(o, n, 0); }
+ (BOOL)supportsSecureCoding { return 1; }

- (id)init {
    if (EXACT(NSSet)) REPLACE(newSet(0, 0, 0));
    if (EXACT(NSMutableSet)) REPLACE(newSet(0, 0, 1));
    return self;
}
- (id)initWithObjects:(const id *)objects count:(unsigned long)n {
    if (EXACT(NSSet)) REPLACE(newSet(objects, n, 0));
    if (EXACT(NSMutableSet)) REPLACE(newSet(objects, n, 1));
    // a subclass of the mutable class starts with initWithCapacity: and is filled through its primitives, as on macOS
    if ([self isKindOfClass:[NSMutableSet class]] && (self = [(NSMutableSet *)self initWithCapacity:n]))
        for (unsigned long i = 0; i < n; i++) [(NSMutableSet *)self addObject:objects[i]];
    return self;
}
- (id)initWithObject:(id)o { return [self initWithObjects:&o count:1]; }
- (id)initWithObjects:(id)first, ... {
    va_list args;
    va_start(args, first);
    unsigned long n;
    id *list = argumentList(first, args, &n);
    va_end(args);
    id result = [self initWithObjects:list count:n];
    free(list);
    return result;
}
- (id)initWithArray:(id)a range:(NSRange)r copyItems:(BOOL)flag {
    unsigned long n;
    id *list = __CFPearObjects(a, &n);
    RANGE_CHECK(r, n, "-[NSSet initWithArray:range:copyItems:]");
    id result = [self initWithObjects:copies(list + r.location, r.length, flag) count:r.length];
    free(list);
    return result;
}
- (id)initWithArray:(id)a { return [self initWithArray:a copyItems:0]; }
- (id)initWithArray:(id)a copyItems:(BOOL)flag { return [self initWithArray:a range:(NSRange){0, [a count]} copyItems:flag]; }
- (id)initWithArray:(id)a range:(NSRange)r { return [self initWithArray:a range:r copyItems:0]; }
- (id)initWithSet:(id)s copyItems:(BOOL)flag {
    unsigned long n;
    id *list = __CFPearObjects(s, &n);
    id result = [self initWithObjects:copies(list, n, flag) count:n];
    free(list);
    return result;
}
- (id)initWithSet:(id)s { return [self initWithSet:s copyItems:0]; }
- (id)initWithOrderedSet:(id)s { return [self initWithArray:s copyItems:0]; }
- (id)initWithOrderedSet:(id)s copyItems:(BOOL)flag { return [self initWithArray:s copyItems:flag]; }
- (id)initWithOrderedSet:(id)s range:(NSRange)r { return [self initWithArray:s range:r copyItems:0]; }
- (id)initWithOrderedSet:(id)s range:(NSRange)r copyItems:(BOOL)flag { return [self initWithArray:s range:r copyItems:flag]; }
- (BOOL)isNSSet__ { return 1; }

- (id)allObjects {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id a = arrayOf(list, n);
    free(list);
    return a;
}
- (id)anyObject { return [[self objectEnumerator] nextObject]; }
- (void)getObjects:(id *)objects count:(unsigned long)max {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    memcpy(objects, list, (n < max ? n : max) * sizeof(id));
    free(list);
}
- (void)getObjects:(id *)objects range:(NSRange)r {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    RANGE_CHECK(r, n, "-[NSSet getObjects:range:]");
    memcpy(objects, list + r.location, r.length * sizeof(id));
    free(list);
}
- (BOOL)isSubsetOfSet:(id)other {
    if ([self count] > [other count]) return 0;
    for (id e = [self objectEnumerator], o; (o = [e nextObject]);) if (![other member:o]) return 0;
    return 1;
}
- (BOOL)intersectsSet:(id)other {
    for (id e = [self objectEnumerator], o; (o = [e nextObject]);) if ([other member:o]) return 1;
    return 0;
}
- (BOOL)isEqualToSet:(id)other { return other == self || (other && [other count] == [self count] && [self isSubsetOfSet:other]); }
- (BOOL)isSubsetOfOrderedSet:(id)other {
    for (id e = [self objectEnumerator], o; (o = [e nextObject]);) if (![other containsObject:o]) return 0;
    return 1;
}
- (BOOL)intersectsOrderedSet:(id)other {
    for (id e = [self objectEnumerator], o; (o = [e nextObject]);) if ([other containsObject:o]) return 1;
    return 0;
}
- (id)members:(id)objects notFoundMarker:(id)marker {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (unsigned long i = 0, n = [objects count]; i < n; i++) {
        id m = [self member:[objects objectAtIndex:i]];
        CFArrayAppendValue(a, m ? m : marker);
    }
    return AUTO(a);
}
- (id)setByAddingObject:(id)o {
    NIL_CHECK(o, "-[NSSet setByAddingObject:]");
    id m = newSet(0, 0, 1);
    for (id e = [self objectEnumerator], x; (x = [e nextObject]);) CFSetAddValue((CFMutableSetRef)m, x);
    CFSetAddValue((CFMutableSetRef)m, o);
    return AUTO(m);
}
- (id)setByAddingObjectsFromSet:(id)other {
    id m = newSet(0, 0, 1);
    for (id e = [self objectEnumerator], x; (x = [e nextObject]);) CFSetAddValue((CFMutableSetRef)m, x);
    for (id e = [other objectEnumerator], x; (x = [e nextObject]);) CFSetAddValue((CFMutableSetRef)m, x);
    return AUTO(m);
}
- (id)setByAddingObjectsFromArray:(id)other {
    id m = newSet(0, 0, 1);
    for (id e = [self objectEnumerator], x; (x = [e nextObject]);) CFSetAddValue((CFMutableSetRef)m, x);
    for (unsigned long i = 0, n = [other count]; i < n; i++) CFSetAddValue((CFMutableSetRef)m, [other objectAtIndex:i]);
    return AUTO(m);
}
- (void)makeObjectsPerformSelector:(SEL)s { for (id e = [[self allObjects] objectEnumerator], o; (o = [e nextObject]);) [o performSelector:s]; }
- (void)makeObjectsPerformSelector:(SEL)s withObject:(id)a { for (id e = [[self allObjects] objectEnumerator], o; (o = [e nextObject]);) [o performSelector:s withObject:a]; }
- (void)enumerateObjectsWithOptions:(unsigned long)options usingBlock:(void (^)(id, BOOL *))block {
    BOOL stop = 0;
    for (id e = [[self allObjects] objectEnumerator], o; !stop && (o = [e nextObject]);) block(o, &stop);
}
- (void)enumerateObjectsUsingBlock:(void (^)(id, BOOL *))block { [self enumerateObjectsWithOptions:0 usingBlock:block]; }
- (id)objectsWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, BOOL *))test {
    id m = AUTO(newSet(0, 0, 1));
    [self enumerateObjectsWithOptions:options usingBlock:^(id o, BOOL *stop) { if (test(o, stop)) CFSetAddValue((CFMutableSetRef)m, o); }];
    return m;
}
- (id)objectsPassingTest:(BOOL (^)(id, BOOL *))test { return [self objectsWithOptions:0 passingTest:test]; }
- (id)objectWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, BOOL *))test {
    __block id found = nil;
    [self enumerateObjectsWithOptions:options usingBlock:^(id o, BOOL *stop) { if (test(o, stop)) { found = o; *stop = 1; } }];
    return found;
}
- (id)objectPassingTest:(BOOL (^)(id, BOOL *))test { return [self objectWithOptions:0 passingTest:test]; }
- (id)sortedArrayUsingComparator:(NSComparator)c { return [[self allObjects] sortedArrayUsingComparator:c]; }
- (id)sortedArrayWithOptions:(unsigned long)o usingComparator:(NSComparator)c { return [[self allObjects] sortedArrayUsingComparator:c]; }
@end

@implementation NSMutableSet (PearCF)
+ (id)setWithCapacity:(unsigned long)n { return [[[self alloc] initWithCapacity:n] autorelease]; }
- (id)initWithCapacity:(unsigned long)n {
    if (EXACT(NSMutableSet)) REPLACE(newSet(0, 0, 1));
    return self;
}
- (void)addObjects:(const id *)objects count:(unsigned long)n { for (unsigned long i = 0; i < n; i++) [self addObject:objects[i]]; }
- (void)addObjectsFromArray:(id)a range:(NSRange)r {
    RANGE_CHECK(r, [a count], "-[NSMutableSet addObjectsFromArray:range:]");
    for (unsigned long i = r.location; i < r.location + r.length; i++) [self addObject:[a objectAtIndex:i]];
}
- (void)addObjectsFromArray:(id)a { [self addObjectsFromArray:a range:(NSRange){0, [a count]}]; }
- (void)addObjectsFromSet:(id)s { for (id e = [s objectEnumerator], o; (o = [e nextObject]);) [self addObject:o]; }
- (void)addObjectsFromOrderedSet:(id)s { [self addObjectsFromArray:s]; }
- (void)addObjectsFromOrderedSet:(id)s range:(NSRange)r { [self addObjectsFromArray:s range:r]; }
- (void)unionSet:(id)s { if (s != self) [self addObjectsFromSet:s]; }
- (void)unionOrderedSet:(id)s { [self addObjectsFromArray:s]; }
- (void)intersectSet:(id)s { for (id e = [[self allObjects] objectEnumerator], o; (o = [e nextObject]);) if (![s member:o]) [self removeObject:o]; }
- (void)intersectOrderedSet:(id)s { for (id e = [[self allObjects] objectEnumerator], o; (o = [e nextObject]);) if (![s containsObject:o]) [self removeObject:o]; }
- (void)minusSet:(id)s {
    if (s == self) { [self removeAllObjects]; return; }
    for (id e = [s objectEnumerator], o; (o = [e nextObject]);) [self removeObject:o];
}
- (void)minusOrderedSet:(id)s { for (unsigned long i = 0, n = [s count]; i < n; i++) [self removeObject:[s objectAtIndex:i]]; }
- (void)removeObjectsInSet:(id)s { [self minusSet:s]; }
- (void)removeObjectsInArray:(id)a { [self minusOrderedSet:a]; }
- (void)removeObjectsInArray:(id)a range:(NSRange)r { [self minusOrderedSet:[a subarrayWithRange:r]]; }
- (void)removeObjectsInOrderedSet:(id)s { [self minusOrderedSet:s]; }
- (void)removeObjectsInOrderedSet:(id)s range:(NSRange)r {
    RANGE_CHECK(r, [s count], "-[NSMutableSet removeObjectsInOrderedSet:range:]");
    for (unsigned long i = r.location; i < r.location + r.length; i++) [self removeObject:[s objectAtIndex:i]];
}
- (void)removeObjectsWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, BOOL *))test { [self minusSet:[self objectsWithOptions:options passingTest:test]]; }
- (void)removeObjectsPassingTest:(BOOL (^)(id, BOOL *))test { [self removeObjectsWithOptions:0 passingTest:test]; }
- (void)setSet:(id)s {
    if (s == self) return;
    [self removeAllObjects];
    [self addObjectsFromSet:s];
}
- (void)setArray:(id)a { [self removeAllObjects]; [self addObjectsFromArray:a]; }
- (void)setOrderedSet:(id)s { [self setArray:s]; }
@end

#pragma mark - NSDictionary, NSMutableDictionary

@implementation NSDictionary (PearCF)
+ (id)dictionary { return [[[self alloc] initWithObjects:0 forKeys:0 count:0] autorelease]; }
+ (id)dictionaryWithObject:(id)o forKey:(id)k { return [[[self alloc] initWithObjects:&o forKeys:&k count:1] autorelease]; }
+ (id)dictionaryWithObjects:(const id *)o forKeys:(const id *)k count:(unsigned long)n { return [[[self alloc] initWithObjects:o forKeys:k count:n] autorelease]; }
+ (id)dictionaryWithDictionary:(id)d { return [[[self alloc] initWithDictionary:d copyItems:0] autorelease]; }
+ (id)dictionaryWithDictionary:(id)d copyItems:(BOOL)flag { return [[[self alloc] initWithDictionary:d copyItems:flag] autorelease]; }
+ (id)dictionaryWithObjects:(id)values forKeys:(id)keys { return [[[self alloc] initWithObjects:values forKeys:keys] autorelease]; }
+ (id)dictionaryWithObjectsAndKeys:(id)first, ... {
    va_list args;
    va_start(args, first);
    unsigned long n;
    id *list = argumentList(first, args, &n);
    va_end(args);
    id *values = (id *)malloc((n / 2 + 1) * sizeof(id)), *keys = (id *)malloc((n / 2 + 1) * sizeof(id));
    if (n & 1) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** +[NSDictionary dictionaryWithObjectsAndKeys:]: second object of each pair must be non-nil"));
    for (unsigned long i = 0; i < n / 2; i++) { values[i] = list[2 * i]; keys[i] = list[2 * i + 1]; }
    id result = [[[self alloc] initWithObjects:values forKeys:keys count:n / 2] autorelease];
    free(values);
    free(keys);
    free(list);
    return result;
}
+ (id)newDictionaryWithObjects:(const id *)o forKeys:(const id *)k count:(unsigned long)n { return newDictionary(o, k, n, 0); }
+ (BOOL)supportsSecureCoding { return 1; }

- (id)init {
    if (EXACT(NSDictionary)) REPLACE(newDictionary(0, 0, 0, 0));
    if (EXACT(NSMutableDictionary)) REPLACE(newDictionary(0, 0, 0, 1));
    return self;
}
- (id)initWithObjects:(const id *)values forKeys:(const id *)keys count:(unsigned long)n {
    if (EXACT(NSDictionary)) REPLACE(newDictionary(values, keys, n, 0));
    if (EXACT(NSMutableDictionary)) REPLACE(newDictionary(values, keys, n, 1));
    // a subclass of the mutable class starts with initWithCapacity: and is filled through its primitives, as on macOS
    if ([self isKindOfClass:[NSMutableDictionary class]] && (self = [(NSMutableDictionary *)self initWithCapacity:n]))
        for (unsigned long i = 0; i < n; i++) [(NSMutableDictionary *)self setObject:values[i] forKey:keys[i]];
    return self;
}
- (id)initWithObject:(id)o forKey:(id)k { return [self initWithObjects:&o forKeys:&k count:1]; }
- (id)initWithObjects:(id)values forKeys:(id)keys {
    unsigned long n, m;
    id *v = __CFPearObjects(values, &n), *k = __CFPearObjects(keys, &m);
    if (n != m) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** -[NSDictionary initWithObjects:forKeys:]: count of objects (%lu) differs from count of keys (%lu)"), n, m);
    id result = [self initWithObjects:v forKeys:k count:n];
    free(v);
    free(k);
    return result;
}
- (id)initWithObjectsAndKeys:(id)first, ... {
    va_list args;
    va_start(args, first);
    unsigned long n;
    id *list = argumentList(first, args, &n);
    va_end(args);
    if (n & 1) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** -[NSDictionary initWithObjectsAndKeys:]: second object of each pair must be non-nil"));
    id *values = (id *)malloc((n / 2 + 1) * sizeof(id)), *keys = (id *)malloc((n / 2 + 1) * sizeof(id));
    for (unsigned long i = 0; i < n / 2; i++) { values[i] = list[2 * i]; keys[i] = list[2 * i + 1]; }
    id result = [self initWithObjects:values forKeys:keys count:n / 2];
    free(values);
    free(keys);
    free(list);
    return result;
}
- (id)initWithDictionary:(id)d copyItems:(BOOL)flag {
    unsigned long n;
    id *keys = __CFPearObjects(d, &n), *values = (id *)malloc((n ? n : 1) * sizeof(id));
    for (unsigned long i = 0; i < n; i++) values[i] = [d objectForKey:keys[i]];
    id result = [self initWithObjects:copies(values, n, flag) forKeys:keys count:n];
    free(keys);
    free(values);
    return result;
}
- (id)initWithDictionary:(id)d { return [self initWithDictionary:d copyItems:0]; }
- (BOOL)isNSDictionary__ { return 1; }

- (void)getObjects:(id *)values andKeys:(id *)keys count:(unsigned long)max {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    for (unsigned long i = 0; i < n && i < max; i++) {
        if (keys) keys[i] = list[i];
        if (values) values[i] = [self objectForKey:list[i]];
    }
    free(list);
}
- (void)_getObjects:(id *)values andKeys:(id *)keys count:(unsigned long)max { [self getObjects:values andKeys:keys count:max]; }
- (void)getKeys:(id *)keys { [self getObjects:0 andKeys:keys count:[self count]]; }
- (void)getObjects:(id *)values { [self getObjects:values andKeys:0 count:[self count]]; }
- (id)allKeys {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    id a = arrayOf(list, n);
    free(list);
    return a;
}
- (id)allValues {
    unsigned long n;
    id *list = __CFPearObjects(self, &n);
    for (unsigned long i = 0; i < n; i++) list[i] = [self objectForKey:list[i]];
    id a = arrayOf(list, n);
    free(list);
    return a;
}
- (id)allObjects { return [self allValues]; }
- (id)allKeysForObject:(id)o {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (id e = [self keyEnumerator], k; (k = [e nextObject]);) {
        id v = [self objectForKey:k];
        if (v == o || [v isEqual:o]) CFArrayAppendValue(a, k);
    }
    return AUTO(a);
}
- (id)objectEnumerator { return [[self allValues] objectEnumerator]; }
- (id)objectForKeyedSubscript:(id)k { return [self objectForKey:k]; }
- (id)objectsForKeys:(id)keys notFoundMarker:(id)marker {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (unsigned long i = 0, n = [keys count]; i < n; i++) {
        id v = [self objectForKey:[keys objectAtIndex:i]];
        CFArrayAppendValue(a, v ? v : marker);
    }
    return AUTO(a);
}
- (BOOL)isEqualToDictionary:(id)other {
    if (other == self) return 1;
    if (!other || [other count] != [self count]) return 0;
    for (id e = [self keyEnumerator], k; (k = [e nextObject]);) {
        id x = [self objectForKey:k], y = [other objectForKey:k];
        if (x != y && ![x isEqual:y]) return 0;
    }
    return 1;
}
- (id)invertedDictionary {
    id m = AUTO(newDictionary(0, 0, 0, 1));
    for (id e = [self keyEnumerator], k; (k = [e nextObject]);) putKey((CFMutableDictionaryRef)m, k, [self objectForKey:k]);
    return m;
}
- (void)enumerateKeysAndObjectsUsingBlock:(void (^)(id, id, BOOL *))block {
    unsigned long n;
    id *keys = __CFPearObjects(self, &n);
    BOOL stop = 0;
    for (unsigned long i = 0; i < n && !stop; i++) block(keys[i], [self objectForKey:keys[i]], &stop);
    free(keys);
}
- (id)keysOfEntriesWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, id, BOOL *))test {
    id set = AUTO(newSet(0, 0, 1));
    [self enumerateKeysAndObjectsUsingBlock:^(id k, id v, BOOL *stop) { if (test(k, v, stop)) CFSetAddValue((CFMutableSetRef)set, k); }];
    return set;
}
- (id)keysOfEntriesPassingTest:(BOOL (^)(id, id, BOOL *))test { return [self keysOfEntriesWithOptions:0 passingTest:test]; }
- (id)keyOfEntryWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, id, BOOL *))test {
    __block id found = nil;
    [self enumerateKeysAndObjectsUsingBlock:^(id k, id v, BOOL *stop) { if (test(k, v, stop)) { found = k; *stop = 1; } }];
    return found;
}
- (id)keyOfEntryPassingTest:(BOOL (^)(id, id, BOOL *))test { return [self keyOfEntryWithOptions:0 passingTest:test]; }
- (id)keysSortedByValueUsingComparator:(NSComparator)c {
    return [[self allKeys] sortedArrayUsingComparator:^NSComparisonResult(id a, id b) { return c([self objectForKey:a], [self objectForKey:b]); }];
}
- (id)keysSortedByValueWithOptions:(unsigned long)o usingComparator:(NSComparator)c { return [self keysSortedByValueUsingComparator:c]; }
- (id)keysSortedByValueUsingSelector:(SEL)s { return [self keysSortedByValueUsingComparator:selectorOrder(s)]; }
@end

@implementation NSMutableDictionary (PearCF)
+ (id)dictionaryWithCapacity:(unsigned long)n { return [[[self alloc] initWithCapacity:n] autorelease]; }
- (id)initWithCapacity:(unsigned long)n {
    if (EXACT(NSMutableDictionary)) REPLACE(newDictionary(0, 0, 0, 1));
    return self;
}
- (void)setObject:(id)o forKeyedSubscript:(id)k {
    if (o) [self setObject:o forKey:k];
    else [self removeObjectForKey:k];
}
- (void)addObject:(id)o forKey:(id)k { if (![self objectForKey:k]) [self setObject:o forKey:k]; }
- (void)addObjects:(const id *)o forKeys:(const id *)k count:(unsigned long)n { for (unsigned long i = 0; i < n; i++) [self addObject:o[i] forKey:k[i]]; }
- (void)addObjects:(id)o forKeys:(id)k { for (unsigned long i = 0, n = [k count]; i < n; i++) [self addObject:[o objectAtIndex:i] forKey:[k objectAtIndex:i]]; }
- (void)replaceObjects:(const id *)o forKeys:(const id *)k count:(unsigned long)n { for (unsigned long i = 0; i < n; i++) if ([self objectForKey:k[i]]) [self setObject:o[i] forKey:k[i]]; }
- (void)replaceObjects:(id)o forKeys:(id)k {
    for (unsigned long i = 0, n = [k count]; i < n; i++) if ([self objectForKey:[k objectAtIndex:i]]) [self setObject:[o objectAtIndex:i] forKey:[k objectAtIndex:i]];
}
- (void)setObjects:(const id *)o forKeys:(const id *)k count:(unsigned long)n { for (unsigned long i = 0; i < n; i++) [self setObject:o[i] forKey:k[i]]; }
- (void)setObjects:(id)o forKeys:(id)k { for (unsigned long i = 0, n = [k count]; i < n; i++) [self setObject:[o objectAtIndex:i] forKey:[k objectAtIndex:i]]; }
- (void)addEntriesFromDictionary:(id)d { if (d != self) for (id e = [d keyEnumerator], k; (k = [e nextObject]);) [self setObject:[d objectForKey:k] forKey:k]; }
- (void)setEntriesFromDictionary:(id)d { [self addEntriesFromDictionary:d]; }
- (void)setDictionary:(id)d {
    if (d == self) return;
    [self removeAllObjects];
    [self addEntriesFromDictionary:d];
}
- (void)removeObjectsForKeys:(id)keys { for (unsigned long i = 0, n = [keys count]; i < n; i++) [self removeObjectForKey:[keys objectAtIndex:i]]; }
- (void)removeKeysForObject:(id)o { [self removeObjectsForKeys:[self allKeysForObject:o]]; }
- (void)removeEntriesInDictionary:(id)d { for (id e = [d keyEnumerator], k; (k = [e nextObject]);) if ([[self objectForKey:k] isEqual:[d objectForKey:k]]) [self removeObjectForKey:k]; }
- (void)removeEntriesWithOptions:(unsigned long)options passingTest:(BOOL (^)(id, id, BOOL *))test {
    id keys = [self keysOfEntriesWithOptions:options passingTest:test];
    for (id e = [keys objectEnumerator], k; (k = [e nextObject]);) [self removeObjectForKey:k];
}
- (void)removeEntriesPassingTest:(BOOL (^)(id, id, BOOL *))test { [self removeEntriesWithOptions:0 passingTest:test]; }
- (void)invert {
    id inverted = [self invertedDictionary];
    [self setDictionary:inverted];
}
@end

#pragma mark - the enumerator of -objectEnumerator / -reverseObjectEnumerator of an array

@interface __CFPearArrayEnumerator : NSEnumerator {
  @public
    id array;
    unsigned long next, count;
    BOOL reverse;
}
@end

@implementation __CFPearArrayEnumerator
- (id)nextObject {
    if (next >= count) return nil;
    unsigned long i = next++;
    return [array objectAtIndex:reverse ? count - 1 - i : i];
}
- (void)dealloc {
    [array release];
    [super dealloc];
}
@end

@implementation NSArray (PearCFEnumerator)
- (id)pearEnumeratorReverse:(BOOL)reverse {
    __CFPearArrayEnumerator *e = [[__CFPearArrayEnumerator alloc] init];
    e->array = [self retain];
    e->count = [self count];
    e->reverse = reverse;
    return [e autorelease];
}
@end

#pragma mark - the protocols the classes adopt (from Apple's metadata; NSXPCEncoder and NSKeyedArchiver ask for NSSecureCoding)

@protocol NSCopying - (id)copyWithZone:(void *)zone; @end
@protocol NSMutableCopying - (id)mutableCopyWithZone:(void *)zone; @end
@protocol NSCoding
- (void)encodeWithCoder:(id)coder;
- (id)initWithCoder:(id)coder;
@end
@protocol NSSecureCoding <NSCoding>
+ (BOOL)supportsSecureCoding;
@end
@protocol NSFastEnumeration @end

// the coding methods themselves are Foundation's categories (Apple's CoreFoundation has empty ones)
#pragma clang diagnostic ignored "-Wprotocol"
@interface NSArray (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding, NSFastEnumeration> @end
@implementation NSArray (PearProtocols) @end
@interface NSSet (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding, NSFastEnumeration> @end
@implementation NSSet (PearProtocols) @end
@interface NSDictionary (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding, NSFastEnumeration> @end
@implementation NSDictionary (PearProtocols) @end
@interface NSDate : NSObject @end
@interface NSNull : NSObject @end
@interface NSDate (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSDate (PearProtocols) @end
@interface NSNull (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSNull (PearProtocols) @end
// the other classes of Apple's CoreFoundation that adopt them (without these NSXPCDecoder refuses the class: the Finder's first LaunchServices reply carries an NSURL)
@interface NSURL : NSObject @end
@interface NSURL (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSURL (PearProtocols) @end
@interface NSLocale : NSObject @end
@interface NSLocale (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSLocale (PearProtocols) @end
@interface NSCalendar : NSObject @end
@interface NSCalendar (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSCalendar (PearProtocols) @end
@interface NSDateComponents : NSObject @end
@interface NSDateComponents (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSDateComponents (PearProtocols) @end
@interface NSTimeZone : NSObject @end
@interface NSTimeZone (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSTimeZone (PearProtocols) @end
@interface NSException : NSObject @end
@interface NSException (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSException (PearProtocols) @end
@interface NSFileSecurity : NSObject @end
@interface NSFileSecurity (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation NSFileSecurity (PearProtocols) @end
@interface __NSCFLocale : NSObject @end
@interface __NSCFLocale (PearProtocols) <NSCopying, NSSecureCoding> @end
@implementation __NSCFLocale (PearProtocols) @end
@interface NSData : NSObject @end
@interface NSData (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding> @end
@implementation NSData (PearProtocols)
+ (BOOL)supportsSecureCoding { return 1; }
@end
@interface __NSCFData : NSObject @end
@interface __NSCFData (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding> @end
@implementation __NSCFData (PearProtocols) @end
@interface __NSCFAttributedString : NSObject @end
@interface __NSCFAttributedString (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding> @end
@implementation __NSCFAttributedString (PearProtocols) @end
@interface NSOrderedSet : NSObject @end
@interface NSOrderedSet (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding, NSFastEnumeration> @end
@implementation NSOrderedSet (PearProtocols) @end
@interface NSMutableOrderedSet : NSObject @end
@interface NSMutableOrderedSet (PearProtocols) <NSCopying, NSMutableCopying, NSSecureCoding, NSFastEnumeration> @end
@implementation NSMutableOrderedSet (PearProtocols) @end
@interface NSPort : NSObject @end
@interface NSPort (PearProtocols) <NSCopying, NSCoding> @end
@implementation NSPort (PearProtocols) @end
@interface NSMachPort : NSObject @end
@interface NSMachPort (PearProtocols) <NSCopying, NSCoding> @end
@implementation NSMachPort (PearProtocols) @end
@interface NSBlock : NSObject @end
@interface NSBlock (PearProtocols) <NSCopying> @end
@implementation NSBlock (PearProtocols) @end
@interface NSEnumerator (PearProtocols) <NSFastEnumeration> @end
@implementation NSEnumerator (PearProtocols) @end

// -[NSEnumerator allObjects] is CoreFoundation's: the objects not yet returned
@interface NSEnumerator (PearAllObjects) @end
@implementation NSEnumerator (PearAllObjects)
- (id)allObjects {
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (id o; (o = [(id)self nextObject]);) CFArrayAppendValue(a, (const void *)o);
    return (id)CFAutorelease(a);
}
@end

// ---- shared key sets: the public way in is +[NSDictionary sharedKeySetForKeys:] and +dictionaryWithSharedKeySet:.  Apple's also shares
// the keys' storage between the dictionaries made from a set; ours are ordinary mutable dictionaries (the same behaviour, more memory).

__attribute__((visibility("default")))
@interface NSSharedKeySet : NSObject {
@public	// the instance variables of Apple's, in order; only _numKey and _keys are used
    char *_g; unsigned char _select; void *_rankTable; unsigned int _M, _factor, _numKey; unsigned int *_seeds; id *_keys; NSSharedKeySet *_subSharedKeySet; unsigned char _algorithmType;
}
@end

@implementation NSSharedKeySet
- (id)initWithKeys:(const id *)keys count:(unsigned long)n {
    if ((self = [super init])) {
        _keys = (id *)calloc(n ? n : 1, sizeof(id));
        CFMutableSetRef seen = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
        for (unsigned long i = 0; i < n; i++) {
            if (CFSetContainsValue(seen, keys[i])) continue;
            CFSetAddValue(seen, keys[i]);
            _keys[_numKey++] = [keys[i] copy];
        }
        CFRelease(seen);
    }
    return self;
}
- (void)dealloc {
    for (unsigned int i = 0; i < _numKey; i++) [_keys[i] release];
    free(_keys);
    [super dealloc];
}
+ (id)keySetWithKeys:(id)keys {
    unsigned long n;
    id *list = __CFPearObjects(keys, &n);
    id set = [[[self alloc] initWithKeys:list count:n] autorelease];
    free(list);
    return set;
}
- (unsigned long)count { return _numKey; }
- (BOOL)isEmpty { return _numKey == 0; }
- (id)allKeys { return [(id)CFArrayCreate(NULL, (const void **)_keys, _numKey, &kCFTypeArrayCallBacks) autorelease]; }
- (unsigned long)indexForKey:(id)key {
    for (unsigned int i = 0; key && i < _numKey; i++) if (CFEqual(_keys[i], key)) return i;
    return 0x7fffffffffffffffUL;
}
- (id)keyAtIndex:(unsigned long)i { return i < _numKey ? _keys[i] : nil; }
- (id *)keys { return _keys; }
- (unsigned long)countByEnumeratingWithState:(void *)opaque objects:(id *)objects count:(unsigned long)len {
    struct { unsigned long state; id *itemsPtr; unsigned long *mutationsPtr; unsigned long extra[5]; } *state = opaque;
    if (state->state) return 0;
    state->state = 1;
    state->itemsPtr = _keys;
    state->mutationsPtr = &state->extra[0];
    return _numKey;
}
// a key set archived by Apple's: the keys are the array "NS.keys" (ours do not write one: the rank table is not ours)
- (id)initWithCoder:(id)coder {
    id keys = ((id (*)(id, SEL, id))objc_msgSend)(coder, sel_registerName("decodeObjectForKey:"), (id)CFSTR("NS.keys"));
    unsigned long n;
    id *list = __CFPearObjects(keys, &n);
    self = [self initWithKeys:list count:n];
    free(list);
    return self;
}
- (id)copyWithZone:(struct _NSZone *)zone { return [self retain]; }
@end

@interface NSDictionary (PearSharedKeys) @end
@implementation NSDictionary (PearSharedKeys)
+ (id)sharedKeySetForKeys:(id)keys {
    if (!keys) __CFPearRaise("NSInvalidArgumentException", CFSTR("*** +[NSDictionary sharedKeySetForKeys:]: keys cannot be nil"));
    return [NSSharedKeySet keySetWithKeys:keys];
}
@end
@interface NSMutableDictionary (PearSharedKeys) @end
@implementation NSMutableDictionary (PearSharedKeys)
+ (id)dictionaryWithSharedKeySet:(id)set {
    if (!set || ![set isKindOfClass:objc_getClass("NSSharedKeySet")])
        __CFPearRaise("NSInvalidArgumentException", CFSTR("*** +[NSDictionary dictionaryWithSharedKeySet:]: a key set is needed"));
    return [[[NSMutableDictionary alloc] initWithObjects:0 forKeys:0 count:0] autorelease];
}
@end
