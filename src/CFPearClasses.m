// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// Classes that macOS 26's CoreFoundation defines (their class symbols are exported by it) and that the open sources lack.  Foundation and about
// forty other images of the system bind these symbols or subclass them (CoreData's _PFFetchedResultOrderedSetWrapper : NSOrderedSet, SFMachPort :
// NSMachPort ...); without the class the Objective-C runtime stops the process at load ("Superclass of X ... is set to 0xbad4007").
// Source of the shapes: the Objective-C metadata of Apple's CoreFoundation (names, superclass, instance variables in order, method names).
// What is here: the classes with that layout, and the methods whose behaviour is certain.  NOT done (an unrecognized selector, never an invented
// answer): the methods of NSOrderedSet / NSMutableOrderedSet (154), NSDateComponents (59), NSSharedKeySet (37), the tagged pointer strings,
// NSBlock performAfterDelay: / debugDescription, NSFileSecurity coding, NSConstantData / NSConstantDate (the compiler's constant objects),
// __NSFastEnumerationEnumerator.  See docs development/COREFOUNDATION.md.
#import <objc/NSObject.h>
#include <stdint.h>

@interface NSData : NSObject @end
@interface NSDate : NSObject @end
@interface NSString : NSObject @end
@interface NSEnumerator : NSObject @end
@interface NSInvocation : NSObject @end

extern void *_Block_copy(const void *);

__attribute__((visibility("default"))) @interface NSOrderedSet : NSObject @end
@implementation NSOrderedSet @end
__attribute__((visibility("default"))) @interface NSMutableOrderedSet : NSOrderedSet @end
@implementation NSMutableOrderedSet @end

__attribute__((visibility("default"))) @interface NSDateComponents : NSObject @end
@implementation NSDateComponents @end

__attribute__((visibility("default"))) @interface NSConstantData : NSData { @public unsigned long _length; const void *_bytes; } @end
@implementation NSConstantData @end

__attribute__((visibility("default"))) @interface NSConstantDate : NSDate { @public double _ti; } @end
@implementation NSConstantDate @end

__attribute__((visibility("default"))) @interface NSSharedKeySet : NSObject {
    @public
    char *_g; unsigned char _select; void *_rankTable; unsigned int _M, _factor, _numKey; unsigned int *_seeds; id *_keys; NSSharedKeySet *_subSharedKeySet; unsigned char _algorithmType;
} @end
@implementation NSSharedKeySet @end

__attribute__((visibility("default"))) @interface __NSFastEnumerationEnumerator : NSEnumerator {
    @public
    id _obj; id _origObj; unsigned long _index, _count, _mut; id _objects[16];
    struct { unsigned long state; id *itemsPtr; unsigned long *mutationsPtr; unsigned long extra[5]; } _state;
} @end
@implementation __NSFastEnumerationEnumerator @end

__attribute__((visibility("default"))) @interface NSTaggedPointerString : NSObject @end
// Apple: calls __CFStringInitializeTaggedStrings (registers the tagged pointer class with the runtime).  Ours makes no tagged strings
// (_CFStringCreateTaggedPointerString is a stub that answers NULL, so Foundation falls back to heap strings): nothing to register yet.
@implementation NSTaggedPointerString
+ (void)_setAsTaggedStringClass { }
@end
__attribute__((visibility("default"))) @interface NSIndirectTaggedPointerString : NSString @end
@implementation NSIndirectTaggedPointerString @end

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
@end
