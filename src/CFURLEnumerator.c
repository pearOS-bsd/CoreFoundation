// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2026 pearOS contributors
//
// CFURLEnumerator: the directory walker of CoreFoundation (and of NSDirectoryEnumerator).  Written from the behaviour observed with Apple's own library
// on macOS (tests/parity/urlenum.c runs the same program with both): the order is that of the directory, a directory is reported when it is met and its
// contents follow at once (depth first), the "post order" results (4) come after the contents, a post-order-only walk reports directories only that way,
// "skip invisibles" leaves out names that start with a dot and files with the hidden flag, packages are not entered with "skip package contents", a
// directory that cannot be opened gives one error result (NSCocoaErrorDomain 260 for a missing one).
#include "CFInternal.h"
#include "CFRuntime_Internal.h"
#include "CFURL.h"
#include "CFArray.h"
#include "CFError.h"
#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>

typedef const struct __CFURLEnumerator *CFURLEnumeratorRef;
enum { kEnumDescend = 1 << 0, kEnumSkipInvisibles = 1 << 1, kEnumSkipPackages = 1 << 3, kEnumPre = 1 << 4, kEnumPost = 1 << 5 };
enum { kEnumSuccess = 1, kEnumEnd = 2, kEnumError = 3, kEnumPostOrder = 4 };

struct __CFEnumFrame {
    DIR *dir;
    char *path;
    CFIndex level;      // level of the entries of this directory (1 for the first)
    Boolean reportPost;
};

struct __CFURLEnumerator {
    CFRuntimeBase _base;
    char *root;
    CFOptionFlags options;
    struct __CFEnumFrame *frames;
    CFIndex depth, capacity;
    char *pending;      // a directory that was reported and is entered at the next call (unless skipped)
    Boolean pendingPost;
    Boolean skip;
    Boolean started, finished;
    CFIndex level;
    CFURLRef last;      // the URL given out by the last call (kept until the next)
    struct statfs *volumes;
    int volumeCount, volumeIndex;
};

static CFTypeID enumeratorTypeID;
static pthread_once_t enumeratorOnce = PTHREAD_ONCE_INIT;

static void enumeratorDeallocate(CFTypeRef cf) {
    struct __CFURLEnumerator *e = (struct __CFURLEnumerator *)cf;
    for (CFIndex i = 0; i < e->depth; i++) { closedir(e->frames[i].dir); free(e->frames[i].path); }
    free(e->frames);
    free(e->root);
    free(e->pending);
    free(e->volumes);
    if (e->last) CFRelease(e->last);
}

static const CFRuntimeClass enumeratorClass = {
    0, "CFURLEnumerator", NULL, NULL, enumeratorDeallocate, NULL, NULL, NULL, NULL, NULL,
};

static void registerEnumerator(void) {
    enumeratorTypeID = _CFRuntimeRegisterClass(&enumeratorClass);
}

CFTypeID CFURLEnumeratorGetTypeID(void) {
    pthread_once(&enumeratorOnce, registerEnumerator);
    return enumeratorTypeID;
}

static struct __CFURLEnumerator *newEnumerator(CFAllocatorRef allocator, CFOptionFlags options) {
    pthread_once(&enumeratorOnce, registerEnumerator);
    struct __CFURLEnumerator *e = (struct __CFURLEnumerator *)_CFRuntimeCreateInstance(allocator, enumeratorTypeID, sizeof(struct __CFURLEnumerator) - sizeof(CFRuntimeBase), NULL);
    if (e) e->options = options;
    return e;
}

CFURLEnumeratorRef CFURLEnumeratorCreateForDirectoryURL(CFAllocatorRef allocator, CFURLRef directoryURL, CFOptionFlags option, CFArrayRef propertyKeys) {
    if (!directoryURL) return NULL;
    char path[PATH_MAX];
    if (!CFURLGetFileSystemRepresentation(directoryURL, true, (UInt8 *)path, sizeof path)) return NULL;
    struct __CFURLEnumerator *e = newEnumerator(allocator, option);
    if (e) e->root = strdup(path);
    return e;
}

CFURLEnumeratorRef CFURLEnumeratorCreateForMountedVolumes(CFAllocatorRef allocator, CFOptionFlags option, CFArrayRef propertyKeys) {
    struct __CFURLEnumerator *e = newEnumerator(allocator, option);
    if (!e) return NULL;
    struct statfs *list = NULL;
    int count = getmntinfo(&list, MNT_NOWAIT);
    if (count > 0) {
        e->volumes = malloc(sizeof(struct statfs) * count);
        memcpy(e->volumes, list, sizeof(struct statfs) * count);
        e->volumeCount = count;
    }
    e->started = true;
    return e;
}

CFIndex CFURLEnumeratorGetDescendentLevel(CFURLEnumeratorRef enumerator) {
    return enumerator->level;
}

void CFURLEnumeratorSkipDescendents(CFURLEnumeratorRef enumerator) {
    ((struct __CFURLEnumerator *)enumerator)->skip = true;
}

static Boolean isPackageName(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return false;
    static const char *const extensions[] = { ".app", ".bundle", ".framework", ".plugin", ".kext", ".xpc", ".appex", ".prefPane", ".saver", ".qlgenerator", ".mdimporter", ".component", ".rtfd", ".pages", ".numbers", ".key", ".xcodeproj", ".playground", ".photoslibrary" };
    for (size_t i = 0; i < sizeof extensions / sizeof *extensions; i++)
        if (strcasecmp(dot, extensions[i]) == 0) return true;
    return false;
}

static CFErrorRef errorForErrno(int err, const char *path) {
    CFIndex code = err == ENOENT ? 260 : (err == EACCES || err == EPERM) ? 257 : 256;
    CFStringRef key = CFSTR("NSFilePath"), value = CFStringCreateWithCString(NULL, path, kCFStringEncodingUTF8);
    CFDictionaryRef info = CFDictionaryCreate(NULL, (const void **)&key, (const void **)&value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFErrorRef error = CFErrorCreate(NULL, CFSTR("NSCocoaErrorDomain"), code, info);
    CFRelease(info);
    CFRelease(value);
    return error;
}

static Boolean pushDirectory(struct __CFURLEnumerator *e, const char *path, CFIndex level, Boolean reportPost, int *err) {
    DIR *dir = opendir(path);
    if (!dir) { *err = errno; return false; }
    if (e->depth == e->capacity) {
        e->capacity = e->capacity ? e->capacity * 2 : 8;
        e->frames = realloc(e->frames, sizeof(struct __CFEnumFrame) * e->capacity);
    }
    e->frames[e->depth++] = (struct __CFEnumFrame){ dir, strdup(path), level, reportPost };
    return true;
}

static CFURLRef makeURL(const char *path, Boolean isDirectory) {
    return CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path, (CFIndex)strlen(path), isDirectory);
}

CFIndex CFURLEnumeratorGetNextURL(CFURLEnumeratorRef enumerator, CFURLRef *url, CFErrorRef *error) {
    struct __CFURLEnumerator *e = (struct __CFURLEnumerator *)enumerator;
    if (e->last) { CFRelease(e->last); e->last = NULL; }
    if (url) *url = NULL;
    if (error) *error = NULL;
    if (e->volumes || (e->started && !e->root)) {
        if (e->volumeIndex >= e->volumeCount) return kEnumEnd;
        e->last = makeURL(e->volumes[e->volumeIndex++].f_mntonname, true);
        e->level = 1;
        if (url) *url = e->last;
        return kEnumSuccess;
    }
    Boolean post = (e->options & kEnumPost) != 0, pre = !post || (e->options & kEnumPre) != 0;
    int err = 0;
    if (!e->started) {
        e->started = true;
        if (!pushDirectory(e, e->root, 1, false, &err)) {
            e->finished = true;
            if (error) *error = errorForErrno(err, e->root);
            return kEnumError;
        }
    }
    if (e->pending) {
        char *dir = e->pending;
        e->pending = NULL;
        Boolean entered = !e->skip && pushDirectory(e, dir, e->level + 1, e->pendingPost, &err);
        if (!entered && e->pendingPost) {	// not entered (skipped, or unreadable): nothing inside, only the post-order report
            e->skip = false;
            e->last = makeURL(dir, true);
            free(dir);
            if (url) *url = e->last;
            return kEnumPostOrder;
        }
        free(dir);
    }
    e->skip = false;
    while (e->depth) {
        struct __CFEnumFrame *frame = &e->frames[e->depth - 1];
        struct dirent *entry = readdir(frame->dir);
        if (!entry) {
            closedir(frame->dir);
            char *path = frame->path;
            CFIndex level = frame->level;
            Boolean reportPost = frame->reportPost;
            e->depth--;
            if (reportPost) {
                e->level = level - 1;
                e->last = makeURL(path, true);
                free(path);
                if (url) *url = e->last;
                return kEnumPostOrder;
            }
            free(path);
            continue;
        }
        const char *name = entry->d_name;
        if (name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0))) continue;
        char path[PATH_MAX];
        snprintf(path, sizeof path, "%s%s%s", frame->path, frame->path[strlen(frame->path) - 1] == '/' ? "" : "/", name);
        struct stat st;
        if (lstat(path, &st) != 0) continue;
        if ((e->options & kEnumSkipInvisibles) && (name[0] == '.' || (st.st_flags & 0x8000 /* UF_HIDDEN */))) continue;
        Boolean isDirectory = S_ISDIR(st.st_mode);
        e->level = frame->level;
        if (isDirectory && (e->options & kEnumDescend) && !((e->options & kEnumSkipPackages) && isPackageName(name))) {
            if (!pre) {
                // post order only: the directory is not reported when met
                if (pushDirectory(e, path, frame->level + 1, true, &err)) continue;
                continue;
            }
            e->pending = strdup(path);
            e->pendingPost = post;
        }
        e->last = makeURL(path, isDirectory);
        if (url) *url = e->last;
        return kEnumSuccess;
    }
    e->finished = true;
    return kEnumEnd;
}
