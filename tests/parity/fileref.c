// SPDX-License-Identifier: BSD-2-Clause
// File reference URLs and bookmarks.  Argument "stay": leave out the renames (darwinator's fsgetpath can hang on a moved file).
#include <stdio.h>
#include <dlfcn.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <fcntl.h>
#include <unistd.h>
#include <CoreFoundation/CoreFoundation.h>
static void p(const char *t, CFURLRef u) {
    char b[1024] = "(null)";
    if (u) CFStringGetCString(CFURLGetString(u), b, sizeof b, kCFStringEncodingUTF8);
    printf("%s: %s", t, b);
    if (u) { char path[1024] = "(no path)"; CFURLGetFileSystemRepresentation(u, true, (UInt8 *)path, sizeof path); printf(" | ref %d | fsrep %s", CFURLIsFileReferenceURL(u), path);
      CFStringRef s = CFURLCopyFileSystemPath(u, 0); if (s) { CFStringGetCString(s, b, sizeof b, kCFStringEncodingUTF8); printf(" | path %s", b); } else printf(" | path (null)");
      s = CFURLCopyLastPathComponent(u); if (s) { CFStringGetCString(s, b, sizeof b, kCFStringEncodingUTF8); printf(" | last %s", b); } }
    printf("\n");
}
int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    Dl_info info;
    dladdr(dlsym(RTLD_DEFAULT, "CFRetain"), &info);
    fprintf(stderr, "CoreFoundation in use: %s\n", info.dli_fname);
    mkdir("/tmp/frt", 0755); unlink("/tmp/frt/b"); int f = open("/tmp/frt/a", O_CREAT | O_WRONLY, 0644); write(f, "x", 1); close(f);
    struct stat st; struct statfs sf; stat("/tmp/frt/a", &st); statfs("/tmp/frt/a", &sf);
    printf("ids in the URL:\n%llu %u\n", st.st_ino, (unsigned)sf.f_fsid.val[0]);
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)"/tmp/frt/a", 10, false), d = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)"/tmp/frt", 8, true);
    CFErrorRef e = 0;
    CFURLRef r = CFURLCreateFileReferenceURL(0, u, &e); p("ref", r);
    CFURLRef rd = CFURLCreateFileReferenceURL(0, d, 0); p("refdir", rd);
    p("path", r ? CFURLCreateFilePathURL(0, r, 0) : 0);
    p("again", r ? CFURLCreateFileReferenceURL(0, r, 0) : 0);
    p("child", rd ? CFURLCreateCopyAppendingPathComponent(0, rd, CFSTR("a"), false) : 0);
    CFURLRef missing = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)"/tmp/frt/none", 13, false);
    e = 0; p("missing", CFURLCreateFileReferenceURL(0, missing, &e)); if (e) printf("err %ld\n", CFErrorGetCode(e));
    CFDataRef bm = CFURLCreateBookmarkData(0, u, 0, 0, 0, &e);
    printf("bookmark %d\n", bm && CFDataGetLength(bm) > 100);
    // FSRefs are CarbonCore's on macOS: URL -> FSRef -> URL, and against FSRefMakePath
    struct { unsigned char hidden[80]; } fsref;
    void *carbon = dlopen("/System/Library/Frameworks/CoreServices.framework/CoreServices", RTLD_LAZY);
    int (*makePath)(const void *, UInt8 *, UInt32) = carbon ? (int (*)(const void *, UInt8 *, UInt32))dlsym(carbon, "FSRefMakePath") : 0;
    const char *paths[] = {"/tmp/frt/a", "/tmp/frt", "/tmp", "/tmp/frt/none"};
    for (int i = 0; makePath && i < 4; i++) {
        CFURLRef pu = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)paths[i], strlen(paths[i]), false);
        Boolean ok = CFURLGetFSRef(pu, (void *)&fsref);
        char made[1024] = "";
        printf("fsref %s: %d %d %s\n", paths[i], ok, ok ? makePath(&fsref, (UInt8 *)made, sizeof made) : 0, made);
        if (ok) p("fsref url", CFURLCreateFromFSRef(0, (void *)&fsref));
    }
    if (argc > 1) return 0;
    rename("/tmp/frt/a", "/tmp/frt/b");
    p("moved", r ? CFURLCreateFilePathURL(0, r, 0) : 0);
    Boolean stale = 0; e = 0;
    p("resolved", bm ? CFURLCreateByResolvingBookmarkData(0, bm, 0, 0, 0, &stale, &e) : 0); printf("stale %d err %ld\n", stale, e ? CFErrorGetCode(e) : 0);
    unlink("/tmp/frt/b");
    e = 0; p("gone", r ? CFURLCreateFilePathURL(0, r, &e) : 0); if (e) printf("err %ld\n", CFErrorGetCode(e));
    return 0;
}
