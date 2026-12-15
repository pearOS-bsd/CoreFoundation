/* SPDX-License-Identifier: BSD-2-Clause */
/* CFURL: parsing, parts, relative resolution, file paths, percent escapes */
#include "t.h"
int main(void)
{
	start();
	const char *u[] = { "http://user:pw@host.example:8080/a/b%20c/d.tar.gz?q=1&r=2#frag", "file:///Applications/Safari.app/", "mailto:a@b.c", "rel/path.txt", "/abs/path/",
		"http://[::1]:80/", "https://h/", "a:b", "//net/path", "?q", "#f", "" };
	CFURLRef base = CFURLCreateWithString(NULL, S("http://base.example/dir/sub/file.html?x=y"), NULL);
	for (unsigned i = 0; i < sizeof u / sizeof *u; i++) {
		CFStringRef s = CFStringCreateWithCString(NULL, u[i], kCFStringEncodingUTF8);
		CFURLRef x = CFURLCreateWithString(NULL, s, base);
		char k[32];
		snprintf(k, sizeof k, "url%u", i);
		if (!x) {
			out(k, "(null)");
			continue;
		}
		CFURLRef abs = CFURLCopyAbsoluteURL(x);
		SInt32 port = CFURLGetPortNumber(x);
		out(k, "abs %s scheme %s host %s port %d path %s", cs(CFURLGetString(abs)), cs(CFURLCopyScheme(x)), cs(CFURLCopyHostName(x)), (int)port, cs(CFURLCopyPath(x)));
		out("url.parts", "last %s ext %s query %s fragment %s user %s dir %d fspath %s", cs(CFURLCopyLastPathComponent(x)), cs(CFURLCopyPathExtension(x)), cs(CFURLCopyQueryString(x, NULL)),
		    cs(CFURLCopyFragment(x, NULL)), cs(CFURLCopyUserName(x)), CFURLHasDirectoryPath(x), cs(CFURLCopyFileSystemPath(x, kCFURLPOSIXPathStyle)));
		outo("url.desc", x);
	}
	CFURLRef f = CFURLCreateWithFileSystemPath(NULL, S("/tmp/a dir/x#y?.txt"), kCFURLPOSIXPathStyle, false);
	out("file", "%s", cs(CFURLGetString(f)));
	out("file.up", "%s", cs(CFURLGetString(CFURLCreateCopyDeletingLastPathComponent(NULL, f))));
	out("file.noext", "%s", cs(CFURLGetString(CFURLCreateCopyDeletingPathExtension(NULL, f))));
	out("file.append", "%s", cs(CFURLGetString(CFURLCreateCopyAppendingPathComponent(NULL, f, S("more here"), true))));
	UInt8 buf[1024];
	out("representation", "%d %s", CFURLGetFileSystemRepresentation(f, true, buf, sizeof buf), (char *)buf);
	out("escape", "%s", cs(CFURLCreateStringByAddingPercentEscapes(NULL, S("a b&c/d\xc3\xa9%"), NULL, S("&/"), kCFStringEncodingUTF8)));
	out("unescape", "%s", cs(CFURLCreateStringByReplacingPercentEscapes(NULL, S("a%20b%2F%C3%A9"), S(""))));
	return 0;
}
