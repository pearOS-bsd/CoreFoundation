// SPDX-License-Identifier: BSD-2-Clause
// The collection methods of CoreFoundation's classes in a process with Foundation: the same lines with Apple's CoreFoundation and ours.
typedef struct objc_selector *SEL;
extern void *objc_getClass(const char *);
extern SEL sel_registerName(const char *);
extern void *dlopen(const char *, int);
extern int printf(const char *, ...);
extern int fflush(void *);

typedef struct { unsigned long location, length; } Range;
@interface NSObject
+ (id)array; + (id)set; + (id)dictionary;
+ (id)arrayWithObjects:(id)a, ...; + (id)arrayWithArray:(id)a; + (id)setWithObjects:(id)a, ...; + (id)setWithArray:(id)a;
+ (id)dictionaryWithObjectsAndKeys:(id)a, ...; + (id)stringWithUTF8String:(const char *)s; + (id)numberWithInt:(int)i; + (id)null;
+ (id)alloc; - (id)init; - (id)initWithObjects:(id)a, ...; - (id)initWithArray:(id)a;
- (unsigned long)count; - (const char *)UTF8String; - (id)description; - (id)mutableCopy;
- (id)objectAtIndex:(unsigned long)i; - (id)firstObject; - (id)lastObject; - (unsigned long)indexOfObject:(id)o; - (char)containsObject:(id)o;
- (id)componentsJoinedByString:(id)s; - (id)subarrayWithRange:(Range)r; - (id)arrayByAddingObject:(id)o; - (id)arrayByAddingObjectsFromArray:(id)a;
- (id)sortedArrayUsingSelector:(SEL)s; - (id)sortedArrayUsingComparator:(long (^)(id, id))c; - (id)objectEnumerator; - (id)reverseObjectEnumerator; - (id)nextObject;
- (void)enumerateObjectsUsingBlock:(void (^)(id, unsigned long, char *))b; - (unsigned long)indexOfObjectPassingTest:(char (^)(id, unsigned long, char *))t;
- (char)isEqualToArray:(id)a; - (void)addObject:(id)o; - (void)removeObject:(id)o; - (void)removeAllObjects; - (void)insertObject:(id)o atIndex:(unsigned long)i;
- (void)addObjectsFromArray:(id)a; - (void)replaceObjectsInRange:(Range)r withObjectsFromArray:(id)a; - (void)sortUsingSelector:(SEL)s; - (void)setArray:(id)a;
- (id)allObjects; - (id)member:(id)o; - (char)isSubsetOfSet:(id)s; - (char)intersectsSet:(id)s; - (char)isEqualToSet:(id)s; - (void)unionSet:(id)s; - (void)minusSet:(id)s; - (void)intersectSet:(id)s;
- (id)allKeys; - (id)allValues; - (id)objectForKey:(id)k; - (id)allKeysForObject:(id)o; - (id)keysSortedByValueUsingSelector:(SEL)s; - (char)isEqualToDictionary:(id)d;
- (void)setObject:(id)o forKey:(id)k; - (void)addEntriesFromDictionary:(id)d; - (void)removeObjectsForKeys:(id)k;
- (long)compare:(id)o; - (id)setByAddingObject:(id)o; - (id)objectsForKeys:(id)k notFoundMarker:(id)m;
@end

#define C(n) ((id)objc_getClass(n))
static id S(const char *s) { return [C("NSString") stringWithUTF8String:s]; }
static void show(const char *what, id o) { printf("%s: %s\n", what, o ? [[o description] UTF8String] : "(nil)"); fflush(0); }
static void flag(const char *what, long v) { printf("%s: %ld\n", what, v); fflush(0); }
// the elements in order, with their own -UTF8String, so the lines do not depend on -description of the collection
static void items(const char *what, id a) {
    printf("%s:", what);
    for (unsigned long i = 0; i < [a count]; i++) printf(" %s", [[a objectAtIndex:i] UTF8String]);
    printf("\n"); fflush(0);
}

int main(void) {
    dlopen("/System/Library/Frameworks/Foundation.framework/Foundation", 2);
    id b = S("b"), a = S("a"), c = S("c"), d = S("d");
    id array = [C("NSArray") arrayWithObjects:b, a, c, (id)0];
    items("array", array);
    flag("index of a", [array indexOfObject:a]);
    flag("contains d", [array containsObject:d]);
    show("first", [array firstObject]); show("last", [array lastObject]);
    show("joined", [array componentsJoinedByString:S(", ")]);
    items("sorted", [array sortedArrayUsingSelector:sel_registerName("compare:")]);
    items("sorted down", [array sortedArrayUsingComparator:^long(id x, id y) { return [y compare:x]; }]);
    items("sub", [array subarrayWithRange:(Range){1, 2}]);
    items("adding", [array arrayByAddingObject:d]);
    items("adding array", [array arrayByAddingObjectsFromArray:array]);
    for (id e = [array reverseObjectEnumerator], o; (o = [e nextObject]);) show("reverse", o);
    [array enumerateObjectsUsingBlock:^(id o, unsigned long i, char *stop) { printf("block %lu %s\n", i, [o UTF8String]); *stop = i == 1; }];
    flag("passing c", [array indexOfObjectPassingTest:^char(id o, unsigned long i, char *stop) { return [o compare:c] == 0; }]);
    flag("copy equal", [array isEqualToArray:[C("NSArray") arrayWithArray:array]]);
    id m = [array mutableCopy];
    [m insertObject:d atIndex:0];
    [m removeObject:a];
    [m addObjectsFromArray:array];
    items("mutable", m);
    [m replaceObjectsInRange:(Range){0, 3} withObjectsFromArray:array];
    [m sortUsingSelector:sel_registerName("compare:")];
    items("mutable sorted", m);
    [m setArray:array];
    items("set array", m);
    items("alloc init", [[C("NSArray") alloc] initWithObjects:a, b, (id)0]);
    flag("alloc empty", [[[C("NSMutableArray") alloc] init] count]);

    id one = [C("NSSet") setWithObjects:a, b, (id)0], two = [C("NSSet") setWithArray:array];
    flag("set count", [two count]);
    flag("subset", [one isSubsetOfSet:two]); flag("superset", [two isSubsetOfSet:one]); flag("intersects", [one intersectsSet:two]);
    flag("member d", [one member:d] != 0);
    flag("adding", [[one setByAddingObject:d] count]);
    id ms = [two mutableCopy];
    [ms minusSet:one];
    flag("minus", [ms count]); show("left", [[ms allObjects] firstObject]);
    [ms unionSet:two];
    flag("union", [ms isEqualToSet:two]);
    [ms intersectSet:one];
    flag("intersection", [ms count]);

    id dict = [C("NSDictionary") dictionaryWithObjectsAndKeys:c, a, a, b, b, c, (id)0];
    flag("dict count", [dict count]);
    show("a", [dict objectForKey:a]);
    items("keys sorted", [[dict allKeys] sortedArrayUsingSelector:sel_registerName("compare:")]);
    items("values sorted", [[dict allValues] sortedArrayUsingSelector:sel_registerName("compare:")]);
    items("keys for b", [dict allKeysForObject:b]);
    items("keys by value", [dict keysSortedByValueUsingSelector:sel_registerName("compare:")]);
    items("for keys", [dict objectsForKeys:[C("NSArray") arrayWithObjects:a, d, (id)0] notFoundMarker:d]);
    id md = [dict mutableCopy];
    [md setObject:d forKey:d];
    [md removeObjectsForKeys:[C("NSArray") arrayWithObjects:a, b, (id)0]];
    items("mutable keys", [[md allKeys] sortedArrayUsingSelector:sel_registerName("compare:")]);
    [md addEntriesFromDictionary:dict];
    flag("merged", [md count]);
    flag("dict equal", [dict isEqualToDictionary:[dict mutableCopy]]);

    // an immutable collection is no kind of the mutable class
    const char *kinds[3][2] = {{"NSArray", "NSMutableArray"}, {"NSDictionary", "NSMutableDictionary"}, {"NSSet", "NSMutableSet"}};
    id immutable[] = {array, [C("NSArray") arrayWithObjects:a, (id)0], dict, [C("NSDictionary") dictionaryWithObjectsAndKeys:a, b, (id)0], one};
    for (unsigned i = 0; i < sizeof(immutable) / sizeof(*immutable); i++) {
        unsigned k = i / 2;
        flag("immutable kind", (signed char)(long)[immutable[i] isKindOfClass:C(kinds[k][0])]);
        flag("mutable kind", (signed char)(long)[immutable[i] isKindOfClass:C(kinds[k][1])]);
        flag("copy is mutable kind", (signed char)(long)[[immutable[i] mutableCopy] isKindOfClass:C(kinds[k][1])]);
    }

    show("description array", array);
    show("description dict", dict);
    show("description empty", [C("NSArray") array]);
    show("description set", one);
    show("number", [C("NSNumber") numberWithInt:5]);
    show("null", [C("NSNull") null]);
    show("description nested", [C("NSDictionary") dictionaryWithObjectsAndKeys:array, S("key with space"), [C("NSNumber") numberWithInt:5], S("n"), S("x.y/z_1"), S("plain"), S("\"q\"\n"), S("quote"), [C("NSDictionary") dictionary], S("Z"), (id)0]);
    printf("done\n");
    return 0;
}
