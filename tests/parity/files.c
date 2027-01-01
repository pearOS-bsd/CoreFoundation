/* SPDX-License-Identifier: BSD-2-Clause */
/* the file calls that preferences are built on: URL resources, temporary names, property lists in files */
#include "t.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
int main(void)
{
	start();
	char dir[] = "/tmp/cffiles.XXXXXX";
	if (!mkdtemp(dir)) return 2;
	char t5[1024], t6[1024];
	snprintf(t5, sizeof t5, "%s/cf#XXXXX", dir);
	snprintf(t6, sizeof t6, "%s/cf#XXXXXX", dir);
	int fd = mkstemp(t5);
	out("mkstemp.5", "%d errno %d", fd >= 0, fd < 0 ? errno : 0);
	fd = mkstemp(t6);
	out("mkstemp.6", "%d errno %d", fd >= 0, fd < 0 ? errno : 0);
	char p[1024];
	snprintf(p, sizeof p, "%s/res.bin", dir);
	CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)p, strlen(p), false);
	CFDataRef data = CFDataCreate(NULL, (const UInt8 *)"hello", 5);
	SInt32 err = 0;
	Boolean ok = CFURLWriteDataAndPropertiesToResource(url, data, NULL, &err);
	out("write", "%d error %d", ok, (int)err);
	CFBooleanRef exists = CFURLCreatePropertyFromResource(NULL, url, kCFURLFileExists, &err);
	out("exists", "%s error %d", exists ? (CFBooleanGetValue(exists) ? "yes" : "no") : "(null)", (int)err);
	CFDataRef back = NULL;
	ok = CFURLCreateDataAndPropertiesFromResource(NULL, url, &back, NULL, NULL, &err);
	out("read", "%d %ld error %d", ok, back ? (long)CFDataGetLength(back) : -1, (int)err);
	CFNumberRef size = CFURLCreatePropertyFromResource(NULL, url, kCFURLFileLength, &err);
	long long n = -1;
	if (size) CFNumberGetValue(size, kCFNumberLongLongType, &n);
	out("length", "%lld", n);
	const void *k[] = { S("a") }, *v[] = { S("b") };
	CFDictionaryRef d = CFDictionaryCreate(NULL, k, v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	CFDataRef plist = CFPropertyListCreateData(NULL, d, kCFPropertyListBinaryFormat_v1_0, 0, NULL);
	snprintf(p, sizeof p, "%s/p.plist", dir);
	CFURLRef purl = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)p, strlen(p), false);
	ok = CFURLWriteDataAndPropertiesToResource(purl, plist, NULL, &err);
	out("plist.write", "%d error %d", ok, (int)err);
	CFDataRef r2 = NULL;
	CFURLCreateDataAndPropertiesFromResource(NULL, purl, &r2, NULL, NULL, &err);
	out("plist.same", "%d", r2 && CFEqual(r2, plist));
	ok = CFURLDestroyResource(purl, &err);
	out("destroy", "%d error %d", ok, (int)err);
	struct stat st;
	out("gone", "%d", stat(p, &st) != 0);
	/* the strings of the resource type and protection constants */
	outo("type.regular", kCFURLFileResourceTypeRegular);
	outo("type.directory", kCFURLFileResourceTypeDirectory);
	outo("type.link", kCFURLFileResourceTypeSymbolicLink);
	outo("type.unknown", kCFURLFileResourceTypeUnknown);
	return 0;
}
