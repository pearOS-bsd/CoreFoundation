// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 Alexandru Balan
//
// File reference URLs ("file:///.file/id=<volume>.<file>"): a file named by the ids that stat gives, so the URL follows it when it is
// renamed or moved.  getattrlist gives the ids and fsgetpath finds the path again, as on macOS.  CFURL.c (patched) calls
// __CFPearPathOfFileID when it turns such a URL into a path URL.  Compared with macOS by tests/parity/fileref.c.
#include <CoreFoundation/CoreFoundation.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/attr.h>
#include <sys/mount.h>
#include <sys/param.h>
#include <unistd.h>

// the volume number macOS writes for the two volumes of the startup disk (its statfs ids are others), as every Mac's reference URLs show
#define STARTUP_VOLUME 6571367u

extern ssize_t fsgetpath(char *, size_t, fsid_t *, uint64_t);

static void fail(CFErrorRef *error, int number) {
    // Cocoa: 260 no such file, 257 no permission, 256 other
    if (error) *error = CFErrorCreate(NULL, kCFErrorDomainCocoa, number == ENOENT ? 260 : number == EACCES ? 257 : 256, NULL);
}

CFURLRef CFURLCreateFileReferenceURL(CFAllocatorRef allocator, CFURLRef url, CFErrorRef *error) {
    if (error) *error = NULL;
    UInt8 path[PATH_MAX];
    CFStringRef scheme = url ? CFURLCopyScheme(url) : NULL;
    bool isFile = !scheme || CFStringCompare(scheme, CFSTR("file"), kCFCompareCaseInsensitive) == kCFCompareEqualTo;
    if (scheme) CFRelease(scheme);
    if (!url || !isFile || !CFURLGetFileSystemRepresentation(url, true, path, sizeof path)) {
        if (error) *error = CFErrorCreate(NULL, kCFErrorDomainCocoa, 262, NULL);	// unsupported scheme
        return NULL;
    }
    struct attrlist list = { .bitmapcount = ATTR_BIT_MAP_COUNT, .commonattr = ATTR_CMN_FSID | ATTR_CMN_OBJTYPE | ATTR_CMN_FILEID };
    struct __attribute__((packed)) { uint32_t length; fsid_t fsid; uint32_t type; uint64_t id; } answer;
    if (getattrlist((const char *)path, &list, &answer, sizeof answer, FSOPT_NOFOLLOW) != 0) {
        fail(error, errno);
        return NULL;
    }
    bool directory = answer.type == 2;	// VDIR
    uint32_t volume = (uint32_t)answer.fsid.val[0];
    struct statfs on;
    if (statfs((const char *)path, &on) == 0 && (strcmp(on.f_mntonname, "/") == 0 || strcmp(on.f_mntonname, "/System/Volumes/Data") == 0)) volume = STARTUP_VOLUME;
    CFStringRef text = CFStringCreateWithFormat(NULL, NULL, CFSTR("file:///.file/id=%u.%llu%s"), volume, (unsigned long long)answer.id, directory ? "/" : "");
    CFURLRef result = CFURLCreateWithString(allocator, text, NULL);
    CFRelease(text);
    return result;
}

// "/.file/id=<volume>.<file>[/rest]" as a path; NULL when there is no such file
__attribute__((visibility("hidden"))) CFStringRef __CFPearPathOfFileID(CFAllocatorRef allocator, CFStringRef reference) {
    char text[PATH_MAX], path[PATH_MAX];
    unsigned volume;
    unsigned long long file;
    int used = 0;
    if (!CFStringGetCString(reference, text, sizeof text, kCFStringEncodingUTF8) || sscanf(text, "/.file/id=%u.%llu%n", &volume, &file, &used) != 2) return NULL;
    struct statfs mounts[64];
    int n = getfsstat(mounts, sizeof mounts, MNT_NOWAIT);
    ssize_t found = -1;
    // the startup disk's number stands for the data volume, then the system volume
    for (int pass = 0; pass < 2 && found < 0; pass++)
        for (int i = 0; i < n && found < 0; i++)
            if (volume == STARTUP_VOLUME ? strcmp(mounts[i].f_mntonname, pass ? "/" : "/System/Volumes/Data") == 0 : !pass && (uint32_t)mounts[i].f_fsid.val[0] == volume)
                found = fsgetpath(path, sizeof path, &mounts[i].f_fsid, file);
    if (found < 0) return NULL;
    if (text[used]) strlcat(path, text + used, sizeof path);
    return CFStringCreateWithCString(allocator, path, kCFStringEncodingUTF8);
}
