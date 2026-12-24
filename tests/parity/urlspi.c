/* SPDX-License-Identifier: BSD-2-Clause */
/* Private calls about URLs (promises, security scope), the run loop's options and the service controller, with Apple's CoreFoundation and ours. */
#include "t.h"
#include <sys/xattr.h>

extern CFDictionaryRef _CFURLCopyPropertiesOfPromiseAtURL(CFURLRef, CFErrorRef *);

extern CFURLRef _CFURLPromiseCopyPhysicalURL(CFURLRef);
extern void _CFURLPromiseSetPhysicalURL(CFURLRef logical, CFURLRef physical);
extern CFURLRef _CFURLCopyLogicalURLOfPromiseAtURL(CFURLRef, CFErrorRef *);
extern void _CFURLAttachSecurityScopeToFileURL(CFURLRef, CFDataRef);
extern CFDataRef _CFURLCopySecurityScopeFromFileURL(CFURLRef);
extern CFURLRef _CFURLCreateWithFileSystemPathCachingResourcePropertiesForKeys(CFAllocatorRef, CFStringRef posixPath, CFArrayRef keys, CFErrorRef *);
/* newer than the SDK of the CI machines: looked up */
static CFOptionFlags (*getRunOptions)(void);
static void (*setOptionsReason)(CFOptionFlags, CFStringRef);
static CFOptionFlags noOptions(void) { return 0; }
static void noReason(CFOptionFlags o, CFStringRef r) {}
extern Boolean CFServiceControllerCanConnect(CFStringRef);

#define URL(s) CFURLCreateWithString(NULL, CFSTR(s), NULL)

static void url(const char *key, CFURLRef u)
{
	out(key, "%s", u ? cs(CFURLGetString(u)) : "(null)");
}

static void runloop_timer(CFRunLoopTimerRef t, void *info)
{
	out("options in a run", "%lx", (long)getRunOptions());
	setOptionsReason(0x40, CFSTR("test"));
	out("options set in a run", "%lx", (long)getRunOptions());
	CFRunLoopStop(CFRunLoopGetCurrent());
}

int main(void)
{
	start();
	getRunOptions = dlsym(RTLD_DEFAULT, "CFRunLoopGetRunOptions") ?: (void *)noOptions;
	setOptionsReason = dlsym(RTLD_DEFAULT, "__CFRunLoopSetOptionsReason") ?: (void *)noReason;
	CFURLRef a = URL("file:///tmp/cfp-logical"), b = URL("file:///tmp/cfp-physical"), h = URL("http://example.com/x");
	url("physical unset", _CFURLPromiseCopyPhysicalURL(a));
	url("physical of http", _CFURLPromiseCopyPhysicalURL(h));
	url("physical of null", _CFURLPromiseCopyPhysicalURL(NULL));
	_CFURLPromiseSetPhysicalURL(a, b);
	url("physical set", _CFURLPromiseCopyPhysicalURL(a));
	url("physical, another object of the same URL", _CFURLPromiseCopyPhysicalURL(URL("file:///tmp/cfp-logical")));
	_CFURLPromiseSetPhysicalURL(a, a);
	url("physical set to itself", _CFURLPromiseCopyPhysicalURL(a));
	_CFURLPromiseSetPhysicalURL(a, NULL);
	url("physical cleared", _CFURLPromiseCopyPhysicalURL(a));
	CFErrorRef e = NULL;
	url("logical of nothing", _CFURLCopyLogicalURLOfPromiseAtURL(a, &e));
	out("logical error", "%s %ld", e ? cs(CFErrorGetDomain(e)) : "-", e ? (long)CFErrorGetCode(e) : 0);

	outo("scope unset", _CFURLCopySecurityScopeFromFileURL(a));
	CFDataRef d = CFDataCreate(NULL, (const UInt8 *)"scope", 6);
	_CFURLAttachSecurityScopeToFileURL(a, d);
	outhex("scope attached", _CFURLCopySecurityScopeFromFileURL(a));
	outhex("scope of another object", _CFURLCopySecurityScopeFromFileURL(URL("file:///tmp/cfp-logical")));
	outo("scope of another path", _CFURLCopySecurityScopeFromFileURL(URL("file:///tmp/cfp-other")));
	_CFURLAttachSecurityScopeToFileURL(a, NULL);
	outo("scope after attaching nothing", _CFURLCopySecurityScopeFromFileURL(a));
	_CFURLAttachSecurityScopeToFileURL(h, d);
	outo("scope of http", _CFURLCopySecurityScopeFromFileURL(h));

	const char *paths[] = {"/tmp"};	/* for anything but a symbolic link Apple's crashes when Foundation is not loaded */
	for (int i = 0; i < 1; i++) {
		CFErrorRef ce = NULL;
		url(paths[i], _CFURLCreateWithFileSystemPathCachingResourcePropertiesForKeys(NULL, CFStringCreateWithCString(NULL, paths[i], kCFStringEncodingUTF8), NULL, &ce));
		out("cached path error", "%s %ld", ce ? cs(CFErrorGetDomain(ce)) : "-", ce ? (long)CFErrorGetCode(ce) : 0);
	}

	/* promises on disk: a property list of the file's properties, its name in an extended attribute */
	CFErrorRef pe = NULL;
	outo("properties of a missing promise", _CFURLCopyPropertiesOfPromiseAtURL(URL("file:///tmp/cfp-none"), &pe));
	out("error", "%s %ld", pe ? cs(CFErrorGetDomain(pe)) : "-", pe ? (long)CFErrorGetCode(pe) : 0);
	const char *plists[] = {"{ NSURLFileResourceTypeKey = NSURLFileResourceTypeRegular; NSURLNameKey = x; }",
		"{ NSURLFileResourceTypeKey = NSURLFileResourceTypeDirectory; }", "{ NSURLNameKey = x; }", "( a )"};
	for (int i = 0; i < 4; i++) {
		FILE *f = fopen("/tmp/cfp-promise", "w");
		fputs(plists[i], f);
		fclose(f);
		pe = NULL;
		CFDictionaryRef p = _CFURLCopyPropertiesOfPromiseAtURL(URL("file:///tmp/cfp-promise"), &pe);
		char k[64];
		snprintf(k, sizeof k, "promise %d", i);
		if (p) {
			const void *keys[32], *values[32];
			long n = CFDictionaryGetCount(p);
			CFDictionaryGetKeysAndValues(p, keys, values);
			out(k, "%ld keys", n);
			const char *names[] = {"NSURLIsSymbolicLinkKey", "NSURLIsAliasFileKey", "NSURLIsVolumeKey", "NSURLIsPackageKey", "NSURLIsDirectoryKey", "NSURLIsRegularFileKey"};
			for (int j = 0; j < 6; j++) {
				CFTypeRef v = CFDictionaryGetValue(p, CFStringCreateWithCString(NULL, names[j], kCFStringEncodingUTF8));
				out(names[j], "%s", v ? (v == kCFBooleanTrue ? "true" : "false") : "absent");
			}
		} else
			out(k, "(null) error %s %ld", pe ? cs(CFErrorGetDomain(pe)) : "-", pe ? (long)CFErrorGetCode(pe) : 0);
	}
	setxattr("/tmp/cfp-promise", "com.apple.icloud.itemName", "real name.txt", 13, 0, 0);
	url("logical of a promise", _CFURLCopyLogicalURLOfPromiseAtURL(URL("file:///tmp/cfp-promise"), NULL));
	url("physical of the logical", _CFURLPromiseCopyPhysicalURL(_CFURLCopyLogicalURLOfPromiseAtURL(URL("file:///tmp/cfp-promise"), NULL)));
	unlink("/tmp/cfp-promise");

	out("options outside a run", "%lx", (long)getRunOptions());
	CFRunLoopTimerRef t = CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent() + 0.05, 0, 0, 0, runloop_timer, NULL);
	CFRunLoopAddTimer(CFRunLoopGetCurrent(), t, kCFRunLoopDefaultMode);
	CFRunLoopRunInMode(kCFRunLoopDefaultMode, 1, false);
	out("options after the run", "%lx", (long)getRunOptions());

	out("can connect to nothing", "%d", CFServiceControllerCanConnect(CFSTR("com.pearos.cfp.none")));
	out("done", "1");
	return 0;
}
