// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// __NSMessageBuilder, as CoreFoundation of macOS 26.7.2 has it (decompiled): _NSMessageBuilder(target, &invocation) gives an object; the message
// sent to it is not performed, it is stored as an invocation aimed at the target.
#import <objc/runtime.h>
#import <objc/message.h>

extern id objc_retain(id);
extern id objc_autorelease(id);

__attribute__((objc_root_class))
@interface __NSMessageBuilder {
    @public
    Class isa;
    id _target;
    id *_addr;
}
@end

@implementation __NSMessageBuilder
+ (void)initialize {}
- (id)methodSignatureForSelector:(SEL)selector {
    return ((id (*)(id, SEL, SEL))objc_msgSend)(_target, sel_registerName("methodSignatureForSelector:"), selector);
}
- (void)forwardInvocation:(id)invocation {
    ((void (*)(id, SEL, id))objc_msgSend)(invocation, sel_registerName("setTarget:"), _target);
    if (_addr) *_addr = objc_autorelease(objc_retain(invocation));
}
- (void)finalize {}
@end

__attribute__((visibility("default"))) id _NSMessageBuilder(id target, id *invocation) {
    __NSMessageBuilder *builder = class_createInstance(objc_getClass("__NSMessageBuilder"), 0);
    builder->_target = target;
    builder->_addr = invocation;
    return builder;
}
