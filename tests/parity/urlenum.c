/* SPDX-License-Identifier: BSD-2-Clause */
/* CFURLEnumerator over a tree made here: every option, the results and their order */
#include "t.h"
#include <sys/stat.h>
static void file(const char *dir, const char *rel)
{
	char p[1024];
	snprintf(p, sizeof p, "%s/%s", dir, rel);
	FILE *f = fopen(p, "w");
	if (f) fclose(f);
}
static void dirs(const char *dir, const char *rel)
{
	char p[1024];
	snprintf(p, sizeof p, "%s/%s", dir, rel);
	mkdir(p, 0755);
}
static void walk(const char *name, const char *root, CFURLEnumeratorOptions opts, int skipDir)
{
	CFURLRef base = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)root, strlen(root), true);
	CFURLEnumeratorRef e = CFURLEnumeratorCreateForDirectoryURL(NULL, base, opts, NULL);
	out(name, "created %d", e != NULL);
	if (!e) return;
	CFURLRef url;
	CFErrorRef err;
	size_t n = strlen(root);
	for (int i = 0; i < 40; i++) {
		CFURLEnumeratorResult r = CFURLEnumeratorGetNextURL(e, &url, &err);
		if (r == kCFURLEnumeratorEnd) { out(name, "end"); break; }
		if (r == kCFURLEnumeratorError) { out(name, "error"); break; }
		char path[1024] = "";
		CFStringRef p = CFURLCopyFileSystemPath(url, kCFURLPOSIXPathStyle);
		snprintf(path, sizeof path, "%s", cs(p));
		const char *rel = strncmp(path, root, n) == 0 ? path + n : path;
		if (!strncmp(rel, "/private", 8)) rel += 8;
		out(name, "%ld %s level %ld", (long)r, rel, (long)CFURLEnumeratorGetDescendentLevel(e));
		if (skipDir && strstr(rel, "/b") && r == kCFURLEnumeratorSuccess && strlen(rel) == 2) CFURLEnumeratorSkipDescendents(e);
	}
}
int main(void)
{
	start();
	char dir[] = "/tmp/cfenum.XXXXXX";
	if (!mkdtemp(dir)) return 2;
	char *real = realpath(dir, NULL);
	file(real, "a.txt"); dirs(real, "b"); file(real, "b/c.txt"); file(real, "b/.hidden"); file(real, ".dotfile"); dirs(real, "z");
	dirs(real, "P.app"); dirs(real, "P.app/Contents"); file(real, "P.app/Contents/x"); dirs(real, "b/deep"); file(real, "b/deep/d.txt");
	out("typeid", "%d", CFURLEnumeratorGetTypeID() != 0);
	walk("default", real, kCFURLEnumeratorDefaultBehavior, 0);
	walk("recursive", real, kCFURLEnumeratorDescendRecursively, 0);
	walk("invisibles", real, kCFURLEnumeratorDescendRecursively | kCFURLEnumeratorSkipInvisibles, 0);
	walk("packages", real, kCFURLEnumeratorDescendRecursively | kCFURLEnumeratorSkipPackageContents, 0);
	walk("preorder", real, kCFURLEnumeratorDescendRecursively | kCFURLEnumeratorIncludeDirectoriesPreOrder, 0);
	walk("postorder", real, kCFURLEnumeratorDescendRecursively | kCFURLEnumeratorIncludeDirectoriesPostOrder, 0);
	walk("both", real, kCFURLEnumeratorDescendRecursively | kCFURLEnumeratorIncludeDirectoriesPreOrder | kCFURLEnumeratorIncludeDirectoriesPostOrder, 0);
	walk("skip", real, kCFURLEnumeratorDescendRecursively | kCFURLEnumeratorIncludeDirectoriesPreOrder, 1);
	CFURLRef none = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)"/nonexistent/dir", 16, true);
	CFURLEnumeratorRef e = CFURLEnumeratorCreateForDirectoryURL(NULL, none, 0, NULL);
	CFURLRef url;
	CFErrorRef err = NULL;
	CFURLEnumeratorResult r = e ? CFURLEnumeratorGetNextURL(e, &url, &err) : 0;
	out("missing", "created %d result %ld error %s %ld", e != NULL, (long)r, err ? cs(CFErrorGetDomain(err)) : "-", err ? (long)CFErrorGetCode(err) : 0);
	return 0;
}
