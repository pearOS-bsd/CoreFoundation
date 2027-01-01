// SPDX-License-Identifier: BSD-2-Clause
// What the initializers a collection inherits call on a subclass of a mutable collection: same output as Apple's.
#import <Foundation/Foundation.h>
static char path[400];
static void note(const char *s) { strlcat(path, s, sizeof path); strlcat(path, " ", sizeof path); }
#define COMMON(Name, Super, PRIM) \
@interface Name : Super @end @implementation Name PRIM \
- (id)init { note("init"); return [super init]; } @end
@interface MA : NSMutableArray @end
@implementation MA
- (id)initWithCapacity:(NSUInteger)c { note("initWithCapacity"); return [super init]; }
- (NSUInteger)count { return 0; } - (id)objectAtIndex:(NSUInteger)i { return nil; }
- (void)insertObject:(id)o atIndex:(NSUInteger)i {} - (void)removeObjectAtIndex:(NSUInteger)i {} - (void)addObject:(id)o { note("add"); } - (void)removeLastObject {} - (void)replaceObjectAtIndex:(NSUInteger)i withObject:(id)o {}
@end
@interface MD : NSMutableDictionary @end
@implementation MD
- (id)initWithCapacity:(NSUInteger)c { note("initWithCapacity"); return [super init]; }
- (NSUInteger)count { return 0; } - (id)objectForKey:(id)k { return nil; } - (NSEnumerator *)keyEnumerator { return [@[] objectEnumerator]; }
- (void)setObject:(id)o forKey:(id<NSCopying>)k { note("set"); } - (void)removeObjectForKey:(id)k {}
@end
@interface MS : NSMutableSet @end
@implementation MS
- (id)initWithCapacity:(NSUInteger)c { note("initWithCapacity"); return [super init]; }
- (NSUInteger)count { return 0; } - (id)member:(id)o { return nil; } - (NSEnumerator *)objectEnumerator { return [@[] objectEnumerator]; }
- (void)addObject:(id)o { note("add"); } - (void)removeObject:(id)o {}
@end
#define T(...) do { path[0] = 0; @try { id x = (__VA_ARGS__); printf("%s -> %s\n", #__VA_ARGS__, path); } @catch (NSException *e) { printf("%s raises %s\n", #__VA_ARGS__, e.name.UTF8String); } } while (0)
int main(void) {
    T([[MA alloc] init]); T([MA new]); T([MA array]); T([[MA alloc] initWithCapacity:3]); T([MA arrayWithCapacity:3]); T([[MA alloc] initWithArray:@[@1]]); T([MA arrayWithObject:@1]);
    T([[MD alloc] init]); T([MD dictionary]); T([MD dictionaryWithCapacity:3]); T([[MD alloc] initWithDictionary:@{@1:@2}]);
    T([[MS alloc] init]); T([[MS alloc] initWithArray:@[@1]]); T([[MA alloc] initWithObjects:@1, @2, nil]); T([NSMutableArray array]); T([[MA alloc] initWithArray:@[@1] copyItems:NO]); T([[MD alloc] initWithObjectsAndKeys:@1, @2, nil]); T([MS set]); T([MS setWithCapacity:3]);
    return 0;
}
