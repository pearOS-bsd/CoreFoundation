// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-3-Clause
//
// CFFileSecurity: owner, group, mode, the two UUIDs and the access control list of a file, as the value of kCFURLFileSecurityKey.
// Grown from src/CFFileSecurity.c (which the build without Apple's paths keeps) for pearOS: the properties are kept in a filesec_t of libSystem, as CoreFoundation of macOS 26.7.2 does (decompiled), which adds
// the access control list, the UUIDs and the clearing of properties.
#include <CoreFoundation/CoreFoundation.h>
#include "CFRuntime.h"
#include <dispatch/dispatch.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/acl.h>
#include <fcntl.h>
#include <string.h>

typedef const struct __CFFileSecurity *CFFileSecurityRef;

struct __CFFileSecurity {
    CFRuntimeBase _base;
    filesec_t _filesec;
};

#define SEC(f) (((struct __CFFileSecurity *)(f))->_filesec)

static CFTypeID securityTypeID;

static void finalizeSecurity(CFTypeRef cf) {
    if (SEC(cf)) filesec_free(SEC(cf));
}

static Boolean sameValue(filesec_t a, filesec_t b, filesec_property_t property, size_t size) {
    char x[sizeof(uuid_t)] = {0}, y[sizeof(uuid_t)] = {0};
    int hasX = filesec_get_property(a, property, x) == 0, hasY = filesec_get_property(b, property, y) == 0;
    return hasX == hasY && (!hasX || memcmp(x, y, size) == 0);
}

static Boolean equalSecurity(CFTypeRef a, CFTypeRef b) {
    filesec_t x = SEC(a), y = SEC(b);
    if (!sameValue(x, y, FILESEC_OWNER, sizeof(uid_t)) || !sameValue(x, y, FILESEC_GROUP, sizeof(gid_t)) || !sameValue(x, y, FILESEC_MODE, sizeof(mode_t)) ||
        !sameValue(x, y, FILESEC_UUID, sizeof(uuid_t)) || !sameValue(x, y, FILESEC_GRPUUID, sizeof(uuid_t))) return false;
    void *p = NULL, *q = NULL;
    size_t m = 0, n = 0;
    int hasP = filesec_get_property(x, FILESEC_ACL_RAW, &p) == 0 && filesec_get_property(x, FILESEC_ACL_ALLOCSIZE, &m) == 0;
    int hasQ = filesec_get_property(y, FILESEC_ACL_RAW, &q) == 0 && filesec_get_property(y, FILESEC_ACL_ALLOCSIZE, &n) == 0;
    return hasP == hasQ && (!hasP || (m == n && memcmp(p, q, m) == 0));
}

static const CFRuntimeClass securityClass = {
    0, "CFFileSecurity", NULL, NULL, finalizeSecurity, equalSecurity, NULL, NULL, NULL,
};

CFTypeID CFFileSecurityGetTypeID(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{ securityTypeID = _CFRuntimeRegisterClass(&securityClass); });
    return securityTypeID;
}

// takes the filesec_t over
static CFFileSecurityRef wrap(CFAllocatorRef allocator, filesec_t filesec) {
    if (!filesec) return NULL;
    struct __CFFileSecurity *s = (struct __CFFileSecurity *)_CFRuntimeCreateInstance(allocator, CFFileSecurityGetTypeID(), sizeof(struct __CFFileSecurity) - sizeof(CFRuntimeBase), NULL);
    if (!s) filesec_free(filesec);
    else s->_filesec = filesec;
    return s;
}

CFFileSecurityRef CFFileSecurityCreate(CFAllocatorRef allocator) { return wrap(allocator, filesec_init()); }

CFFileSecurityRef CFFileSecurityCreateCopy(CFAllocatorRef allocator, CFFileSecurityRef source) {
    return source ? wrap(allocator, filesec_dup(source->_filesec)) : NULL;
}

// private: the given filesec_t becomes the object's
CFFileSecurityRef _CFFileSecurityCreateFromFilesec(CFAllocatorRef allocator, filesec_t filesec) { return wrap(allocator, filesec); }
filesec_t _CFFileSecurityGetFilesec(CFFileSecurityRef s) { return s ? s->_filesec : NULL; }

static Boolean get(CFFileSecurityRef s, filesec_property_t property, void *value) {
    return s && value && filesec_get_property(s->_filesec, property, value) == 0;
}
static Boolean set(CFFileSecurityRef s, filesec_property_t property, const void *value) {
    return s && filesec_set_property(s->_filesec, property, value) == 0;
}

Boolean CFFileSecurityGetOwner(CFFileSecurityRef s, uid_t *owner) { return get(s, FILESEC_OWNER, owner); }
Boolean CFFileSecuritySetOwner(CFFileSecurityRef s, uid_t owner) { return set(s, FILESEC_OWNER, &owner); }
Boolean CFFileSecurityGetGroup(CFFileSecurityRef s, gid_t *group) { return get(s, FILESEC_GROUP, group); }
Boolean CFFileSecuritySetGroup(CFFileSecurityRef s, gid_t group) { return set(s, FILESEC_GROUP, &group); }
Boolean CFFileSecurityGetMode(CFFileSecurityRef s, mode_t *mode) { return get(s, FILESEC_MODE, mode); }
Boolean CFFileSecuritySetMode(CFFileSecurityRef s, mode_t mode) { return set(s, FILESEC_MODE, &mode); }

static Boolean copyUUID(CFFileSecurityRef s, filesec_property_t property, CFUUIDRef *out) {
    uuid_t u;
    if (!out || !get(s, property, u)) return false;
    CFUUIDBytes bytes;
    memcpy(&bytes, u, sizeof bytes);
    CFUUIDRef result = CFUUIDCreateFromUUIDBytes(CFGetAllocator(s), bytes);
    if (result) *out = result;
    return result != NULL;
}
static Boolean setUUID(CFFileSecurityRef s, filesec_property_t property, CFUUIDRef uuid) {
    if (!uuid) return false;
    CFUUIDBytes bytes = CFUUIDGetUUIDBytes(uuid);
    return set(s, property, &bytes);
}
Boolean CFFileSecurityCopyOwnerUUID(CFFileSecurityRef s, CFUUIDRef *uuid) { return copyUUID(s, FILESEC_UUID, uuid); }
Boolean CFFileSecuritySetOwnerUUID(CFFileSecurityRef s, CFUUIDRef uuid) { return setUUID(s, FILESEC_UUID, uuid); }
Boolean CFFileSecurityCopyGroupUUID(CFFileSecurityRef s, CFUUIDRef *uuid) { return copyUUID(s, FILESEC_GRPUUID, uuid); }
Boolean CFFileSecuritySetGroupUUID(CFFileSecurityRef s, CFUUIDRef uuid) { return setUUID(s, FILESEC_GRPUUID, uuid); }

// the caller gets its own list (acl_free); (acl_t)1, kCFFileSecurityRemoveACL, asks for the file's list to be removed
Boolean CFFileSecurityCopyAccessControlList(CFFileSecurityRef s, acl_t *acl) { return get(s, FILESEC_ACL, acl); }
Boolean CFFileSecuritySetAccessControlList(CFFileSecurityRef s, acl_t acl) { return set(s, FILESEC_ACL, &acl); }

Boolean CFFileSecurityClearProperties(CFFileSecurityRef s, CFOptionFlags which) {
    if (!s) return false;
    static const filesec_property_t property[6] = {FILESEC_OWNER, FILESEC_GROUP, FILESEC_MODE, FILESEC_UUID, FILESEC_GRPUUID, FILESEC_ACL};
    Boolean done = true;
    for (int i = 0; i < 6; i++) if ((which & (1UL << i)) && filesec_set_property(s->_filesec, property[i], NULL) != 0) done = false;
    return done;
}
