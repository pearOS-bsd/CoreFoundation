/* SPDX-License-Identifier: BSD-2-Clause */
/* Resource values and bookmarks of file URLs, through CoreFoundation and through NSURL, in a program with Foundation. */
#import <Foundation/Foundation.h>
#include "t.h"

int main(void)
{
	start();
	@autoreleasepool {
		char dir[] = "/tmp/pearurlres.XXXXXX", path[256];
		if (!mkdtemp(dir)) return 1;
		snprintf(path, sizeof path, "%s/file.txt", dir);
		FILE *f = fopen(path, "w");
		fputs("hello", f);
		fclose(f);
		CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path, strlen(path), false);
		CFTypeRef v = NULL;
		out("cf name", "%d %s", CFURLCopyResourcePropertyForKey(u, kCFURLNameKey, &v, NULL), v ? cs(v) : "(null)");
		out("cf unknown key", "%d %d", CFURLCopyResourcePropertyForKey(u, CFSTR("pearNoSuchKey"), &v, NULL), v != NULL);
		id o = nil;
		NSError *e = nil;
		BOOL ok = [(NSURL *)u getResourceValue:&o forKey:NSURLFileSizeKey error:&e];
		out("ns size", "%d %ld", ok, [o longValue]);
		NSDictionary *d = [(NSURL *)u resourceValuesForKeys:@[ NSURLIsDirectoryKey, NSURLIsRegularFileKey, NSURLNameKey ] error:&e];
		out("ns values", "%ld dir %d file %d %s", (long)[d count], [d[NSURLIsDirectoryKey] boolValue], [d[NSURLIsRegularFileKey] boolValue], cs((CFStringRef)d[NSURLNameKey]));
		ok = [(NSURL *)u setResourceValue:@YES forKey:NSURLIsHiddenKey error:&e];
		[(NSURL *)u removeAllCachedResourceValues];
		[(NSURL *)u getResourceValue:&o forKey:NSURLIsHiddenKey error:NULL];
		out("ns hidden", "%d %d", ok, [o boolValue]);
		[(NSURL *)u setTemporaryResourceValue:@"temporary" forKey:@"pearTemporary"];
		o = nil;
		[(NSURL *)u getResourceValue:&o forKey:@"pearTemporary" error:NULL];
		out("temporary", "%s", o ? cs((CFStringRef)[o description]) : "(null)");
		out("reachable", "%d", CFURLResourceIsReachable(u, NULL));
		CFURLRef missing = CFURLCreateWithString(NULL, CFSTR("file:///pear/not/there"), NULL);
		CFErrorRef error = NULL;
		ok = CFURLResourceIsReachable(missing, &error);
		out("missing", "%d %ld", ok, error ? (long)CFErrorGetCode(error) : 0);
		CFURLRef web = CFURLCreateWithString(NULL, CFSTR("https://example.org/x"), NULL);
		v = (CFTypeRef)1;
		ok = CFURLCopyResourcePropertyForKey(web, kCFURLNameKey, &v, NULL);
		out("web url value", "%d %d", ok, v != NULL);
		error = NULL;
		ok = CFURLResourceIsReachable(web, &error);
		out("web url reachable", "%d %ld", ok, error ? (long)CFErrorGetCode(error) : 0);
		NSData *bookmark = [(NSURL *)u bookmarkDataWithOptions:0 includingResourceValuesForKeys:@[ NSURLNameKey ] relativeToURL:nil error:&e];
		out("bookmark", "%d", [bookmark length] > 0);
		BOOL stale = NO;
		NSURL *back = [NSURL URLByResolvingBookmarkData:bookmark options:0 relativeToURL:nil bookmarkDataIsStale:&stale error:&e];
		out("resolved", "%s stale %d", cs((CFStringRef)[back lastPathComponent]), stale);
		out("from bookmark", "%s", cs((CFStringRef)[[NSURL resourceValuesForKeys:@[ NSURLNameKey ] fromBookmarkData:bookmark] objectForKey:NSURLNameKey]));
		NSURL *reference = [(NSURL *)u fileReferenceURL];
		out("reference", "%d %s", [reference isFileReferenceURL], cs((CFStringRef)[[reference filePathURL] lastPathComponent]));
		unlink(path);
		rmdir(dir);
	}
	return 0;
}
