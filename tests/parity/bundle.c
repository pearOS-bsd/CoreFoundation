/* SPDX-License-Identifier: BSD-2-Clause */
/* CFBundle on a bundle made here, and CFPreferences in a domain of the test */
#include "t.h"
#include <sys/stat.h>
#include <errno.h>
static void file(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");
	if (!f) exit(2);
	fputs(text, f);
	fclose(f);
}
int main(void)
{
	start();
	char dir[] = "/tmp/cfparity.XXXXXX", p[1024];
	if (!mkdtemp(dir)) return 2;
#define D(rel) (snprintf(p, sizeof p, "%s/%s", dir, rel), p)
	mkdir(D("T.app"), 0755), mkdir(D("T.app/Contents"), 0755), mkdir(D("T.app/Contents/Resources"), 0755), mkdir(D("T.app/Contents/Resources/en.lproj"), 0755), mkdir(D("T.app/Contents/MacOS"), 0755);
	file(D("T.app/Contents/Info.plist"), "<?xml version=\"1.0\"?><plist version=\"1.0\"><dict><key>CFBundleIdentifier</key><string>org.pearos.parity.bundle</string><key>CFBundleVersion</key><string>1.2.3</string><key>CFBundleName</key><string>T</string><key>CFBundleExecutable</key><string>T</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleSignature</key><string>pear</string></dict></plist>");
	file(D("T.app/Contents/Resources/data.txt"), "data");
	file(D("T.app/Contents/Resources/en.lproj/Localizable.strings"), "\"hello\" = \"Hello there\";\n");
	file(D("T.app/Contents/MacOS/T"), "#!/bin/sh\n");
	chmod(D("T.app/Contents/MacOS/T"), 0755);
	D("T.app");
	CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (UInt8 *)p, strlen(p), true);
	CFBundleRef b = CFBundleCreate(NULL, u);
	out("bundle", "%d", b != NULL);
	if (!b) return 0;
	out("identifier", "%s", cs(CFBundleGetIdentifier(b)));
	out("by-identifier", "%d", CFBundleGetBundleWithIdentifier(S("org.pearos.parity.bundle")) == b);
	out("version", "%s number %u", cs(CFBundleGetValueForInfoDictionaryKey(b, kCFBundleVersionKey)), (unsigned)CFBundleGetVersionNumber(b));
	UInt32 type = 0, creator = 0;
	CFBundleGetPackageInfo(b, &type, &creator);
	out("package", "%x %x", (unsigned)type, (unsigned)creator);
	CFURLRef r = CFBundleCopyResourceURL(b, S("data"), S("txt"), NULL);
	out("resource", "%s", r ? cs(CFURLCopyLastPathComponent(r)) : "(null)");
	out("resource.missing", "%d", CFBundleCopyResourceURL(b, S("no"), S("txt"), NULL) != NULL);
	out("localized", "%s / %s", cs(CFBundleCopyLocalizedString(b, S("hello"), S("dflt"), NULL)), cs(CFBundleCopyLocalizedString(b, S("absent"), S("dflt"), NULL)));
	CFURLRef e = CFBundleCopyExecutableURL(b);
	out("executable", "%s", e ? cs(CFURLCopyLastPathComponent(e)) : "(null)");
	out("main", "%d", CFBundleGetMainBundle() != NULL);
	CFStringRef app = CFStringCreateWithFormat(NULL, NULL, S("org.pearos.parity.%d"), (int)getpid()), key = S("key");
	CFPreferencesSetAppValue(key, S("value"), app);
	int n = 5;
	CFPreferencesSetAppValue(S("number"), CFNumberCreate(NULL, kCFNumberIntType, &n), app);
	CFPreferencesSetAppValue(S("flag"), kCFBooleanTrue, app);
	out("prefs.get", "%s", cs(CFPreferencesCopyAppValue(key, app)));
	out("prefs.sync", "%d", CFPreferencesAppSynchronize(app));
	{
		extern CFArrayRef CFCopySearchPathForDirectoriesInDomains(int directory, unsigned long domainMask, Boolean expandTilde);
		CFArrayRef paths = CFCopySearchPathForDirectoriesInDomains(5 /* library */, 0xffff, true);
		for (CFIndex i = 0; paths && i < CFArrayGetCount(paths); i++) fprintf(stderr, "library path %ld: %s\n", (long)i, cs(CFURLCopyFileSystemPath(CFArrayGetValueAtIndex(paths, i), kCFURLPOSIXPathStyle)));
		char f[1024];
		struct stat st;
		snprintf(f, sizeof f, "%s/Library/Preferences/%s.plist", getenv("HOME"), cs(app));
		int r = stat(f, &st);
		fprintf(stderr, "prefs file %s: stat %d errno %d\n", f, r, r ? errno : 0);
		snprintf(f, sizeof f, "%s/Library/Preferences", getenv("HOME"));
		r = stat(f, &st);
		fprintf(stderr, "prefs dir %s: stat %d errno %d mode %o\n", f, r, r ? errno : 0, (unsigned)st.st_mode);
	}
	Boolean ok = 0;
	out("prefs.int", "%ld %d", (long)CFPreferencesGetAppIntegerValue(S("number"), app, &ok), ok);
	out("prefs.bool", "%d %d", CFPreferencesGetAppBooleanValue(S("flag"), app, &ok), ok);
	CFArrayRef keys = CFPreferencesCopyKeyList(app, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
	out("prefs.keys", "%ld", keys ? (long)CFArrayGetCount(keys) : -1);
	CFPreferencesSetAppValue(key, NULL, app);
	CFPreferencesSetAppValue(S("number"), NULL, app);
	CFPreferencesSetAppValue(S("flag"), NULL, app);
	CFPreferencesAppSynchronize(app);
	out("prefs.removed", "%d", CFPreferencesCopyAppValue(key, app) == NULL);
	return 0;
}
