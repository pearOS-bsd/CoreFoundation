// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// The private methods of NSMethodSignature that Foundation uses (NSXPCInterface reads -_argInfo: of every method of a protocol).
// The record that -_argInfo: answers has the layout of Apple's (decompiled: _parseFrameArgumentInfo and the readers):
//   +0x00 the record of the pointed type / class name / protocols   +0x08 the next record   +0x10 size   +0x14 offset
//   +0x22 flags (0x0001 in, 0x0002 out, 0x0003 inout, 0x0004 bycopy, 0x0008 byref, 0x0010 const, 0x0020 oneway, 0x0040 hidden struct
//         return; byte +0x23: 0x01 integer, 0x02 floating point, 0x04 struct, 0x20 object, 0x40 C string, 0x80 block)
//   +0x24 the type character   +0x25 the type encoding
// The signature itself stays the one of NSClasses.m (reef); the records are made from its type string on first use.
// Not done: the records of the members of structs and arrays.
#include "CFPearCollections.h"
#include <string.h>

struct ReefValueHead { char *type; uint32_t size; };
struct ReefSignatureHead { char *types; };

@interface NSMethodSignature : NSObject
- (struct ReefSignatureHead *)_reefSignature;
- (unsigned long)numberOfArguments;
- (const char *)getArgumentTypeAtIndex:(unsigned long)i;
- (const char *)methodReturnType;
- (unsigned long)methodReturnLength;
+ (id)signatureWithObjCTypes:(const char *)types;
@end

extern const char *NSGetSizeAndAlignment(const char *typePtr, unsigned long *sizep, unsigned long *alignp);
extern id objc_getAssociatedObject(id object, const void *key);
extern void objc_setAssociatedObject(id object, const void *key, id value, uintptr_t policy);
extern Class objc_getClass(const char *);
extern id objc_getProtocol(const char *);

struct argInfo {
    struct argInfo *sub, *next;
    uint32_t size, offset;
    uint8_t pad[10];
    uint16_t flags;
    char type;
    char string[1];
};

// one past the end of the type at `p`
static const char *skipType(const char *p) {
    while (*p && strchr("rnNoORVA", *p)) p++;
    switch (*p) {
    case '{': case '(': case '[': {
        char open = *p, close = open == '{' ? '}' : open == '(' ? ')' : ']';
        int depth = 0;
        for (; *p; p++) {
            if (*p == '"') { p = strchr(p + 1, '"'); if (!p) return ""; continue; }
            if (*p == open) depth++;
            else if (*p == close && !--depth) return p + 1;
        }
        return p;
    }
    case '^': return skipType(p + 1);
    case 'b': for (p++; *p >= '0' && *p <= '9'; p++) {} return p;
    case '@':
        p++;
        if (*p == '"') { const char *e = strchr(p + 1, '"'); return e ? e + 1 : p; }
        if (*p == '?') {
            p++;
            if (*p == '<') for (int depth = 0; *p; p++) { if (*p == '<') depth++; else if (*p == '>' && !--depth) return p + 1; }
        }
        return p;
    default: return *p ? p + 1 : p;
    }
}

static struct argInfo *record(const char *from, size_t length) {
    struct argInfo *r = (struct argInfo *)calloc(1, sizeof(struct argInfo) + length + 1);
    memcpy(r->string, from, length);
    return r;
}

static struct argInfo *parse(const char *type, const char *end) {
    struct argInfo *r = record(type, (size_t)(end - type));
    const char *p = type;
    for (;; p++) {
        if (*p == 'r') r->flags |= 0x10;
        else if (*p == 'n') r->flags |= 0x01;
        else if (*p == 'o') r->flags |= 0x02;
        else if (*p == 'N') r->flags |= 0x03;
        else if (*p == 'O') r->flags |= 0x04;
        else if (*p == 'R') r->flags |= 0x08;
        else if (*p == 'V') r->flags |= 0x20;
        else if (*p != 'A') break;
    }
    r->type = *p;
    unsigned long size = 0, alignment = 0;
    if (*p && *p != 'v') NSGetSizeAndAlignment(p, &size, &alignment);
    r->size = (uint32_t)size;
    if (strchr("cislqtCISLQTB", *p)) r->flags |= 0x0100;
    else if (strchr("fdD", *p)) r->flags |= 0x0200;
    else if (*p == '*') r->flags |= 0x4000;
    else if (*p == '{') r->flags |= 0x0400;
    else if (*p == '#') r->flags |= 0x2000;
    else if (*p == '@') {
        r->flags |= 0x2000;
        if (p[1] == '?') r->flags |= 0x8000;
        else if (p[1] == '"') {	// @"Class<Protocol><Protocol>": a record for the class, or a chain of protocol records
            const char *name = p + 2, *quote = strchr(name, '"');
            if (quote) {
                struct argInfo **link = &r->sub;
                const char *bracket = memchr(name, '<', (size_t)(quote - name));
                if (bracket != name) {
                    *link = record(name, (size_t)((bracket ? bracket : quote) - name));
                    (*link)->flags = 0x2000;
                    link = &(*link)->next;
                    if (bracket) link = &r->sub->next;
                }
                while (bracket && bracket < quote) {
                    const char *close = memchr(bracket + 1, '>', (size_t)(quote - bracket - 1));
                    if (!close) break;
                    *link = record(bracket + 1, (size_t)(close - bracket - 1));
                    link = &(*link)->next;
                    bracket = close + 1 < quote && close[1] == '<' ? close + 1 : NULL;
                }
            }
        }
    }
    return r;
}

// the records of a signature: the return type first, then the arguments; kept as long as the signature
static struct argInfo **records(NSMethodSignature *signature, unsigned long *count) {
    static const char key;
    CFDataRef data = (CFDataRef)(const void *)objc_getAssociatedObject(signature, &key);
    if (!data) {
        const char *p = [signature _reefSignature]->types;
        unsigned long n = [signature numberOfArguments] + 1;
        struct argInfo **list = (struct argInfo **)calloc(n, sizeof(*list));
        uint32_t offset = 0;
        for (unsigned long i = 0; i < n && *p; i++) {
            const char *end = skipType(p);
            list[i] = parse(p, end);
            if (i) {
                list[i]->offset = offset;
                offset += (list[i]->size + 7) & ~7u;
                if (i > 1) list[i - 1]->next = list[i];
            }
            for (p = end; (*p >= '0' && *p <= '9') || *p == '+' || *p == '-'; p++) {}
        }
        if (list[0]) list[0]->next = n > 1 ? list[1] : NULL;
        data = CFDataCreate(NULL, (const UInt8 *)list, (CFIndex)(n * sizeof(*list)));
        free(list);
        objc_setAssociatedObject(signature, &key, (id)(const void *)data, 0x301 /* retain */);
        CFRelease(data);
        data = (CFDataRef)(const void *)objc_getAssociatedObject(signature, &key);
    }
    *count = (unsigned long)CFDataGetLength(data) / sizeof(struct argInfo *);
    return (struct argInfo **)CFDataGetBytePtr(data);
}

@implementation NSMethodSignature (PearCF)
- (struct argInfo *)_argInfo:(long)index {
    unsigned long n;
    struct argInfo **list = records(self, &n);
    if (index < -1 || index + 1 >= (long)n) __CFPearRaise("NSInvalidArgumentException", CFSTR("-[NSMethodSignature getArgumentTypeAtIndex:]: index (%ld) out of bounds [-1, %ld]"), index, (long)n - 2);
    return list[index + 1];
}
- (BOOL)_isBlock { return [self numberOfArguments] > 0 && ([self _argInfo:0]->flags & 0x8000) != 0; }
- (BOOL)_isHiddenStructRet { return ([self _argInfo:-1]->flags & 0x40) != 0; }
- (BOOL)_isAllObjects {
    for (long i = -1; i < (long)[self numberOfArguments]; i++) if (!([self _argInfo:i]->flags & 0x2000) && !(i == -1 && [self _argInfo:i]->type == 'v') && !(i == 1 && [self _argInfo:i]->type == ':')) return 0;
    return 1;
}
- (Class)_classForObjectAtArgumentIndex:(long)index {
    if (index < -1 || (index >= 0 && index >= (long)[self numberOfArguments])) return 0;
    struct argInfo *r = [self _argInfo:index];
    return (r->flags & 0x2000) && r->sub && (r->sub->flags & 0x2000) ? objc_getClass(r->sub->string) : 0;
}
- (id)_protocolsForObjectAtArgumentIndex:(long)index {
    if (index < -1 || (index >= 0 && index >= (long)[self numberOfArguments])) return nil;
    struct argInfo *r = [self _argInfo:index];
    if (!(r->flags & 0x2000)) return nil;
    CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (struct argInfo *p = r->sub; p; p = p->next) {
        if (p->flags & 0x2000) continue;	// the class
        id protocol = objc_getProtocol(p->string);
        if (protocol) CFArrayAppendValue(a, protocol);
    }
    if (!CFArrayGetCount(a)) { CFRelease(a); return nil; }
    return AUTO(a);
}
// a block with its signature: @?<v@?@"NSString">
- (id)_signatureForBlockAtArgumentIndex:(long)index {
    struct argInfo *r = [self _argInfo:index];
    if ((r->flags & 0xa000) != 0xa000) return nil;
    const char *open = strchr(r->string, '<'), *close = strrchr(r->string, '>');
    if (!open || !close || close <= open + 1) return nil;
    char *inner = strndup(open + 1, (size_t)(close - open - 1));
    id signature = [NSMethodSignature signatureWithObjCTypes:inner];
    free(inner);
    return signature;
}
- (id)_typeString {
    unsigned long n;
    struct argInfo **list = records(self, &n);
    CFMutableStringRef s = CFStringCreateMutable(NULL, 0);
    for (unsigned long i = 0; i < n; i++) if (list[i]) CFStringAppendCString(s, list[i]->string, kCFStringEncodingUTF8);
    return AUTO(s);
}
- (const char *)_cTypeString { return [self _reefSignature]->types; }
@end

// objects that a decoder made for the arguments live as long as the invocation (Apple's -[NSInvocation _addAttachedObject:])
@interface NSInvocation : NSObject
@end
@implementation NSInvocation (PearCF)
- (void)_addAttachedObject:(id)object {
    static const char key;
    CFMutableArrayRef a = (CFMutableArrayRef)(const void *)objc_getAssociatedObject(self, &key);
    if (!a) {
        a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
        objc_setAssociatedObject(self, &key, (id)(const void *)a, 0x301 /* retain */);
        CFRelease(a);
    }
    if (object) CFArrayAppendValue(a, object);
}
@end
