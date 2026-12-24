/* SPDX-License-Identifier: BSD-2-Clause */
/* private interfaces that Apple's Foundation and AppKit import and that were stubs: the same calls with Apple's library and with ours */
#include "t.h"
#include <stdarg.h>
#include <sys/stat.h>
#include <objc/runtime.h>

static void *cf;
#define SYM(ret, name, ...) ret (*name)(__VA_ARGS__) = (ret (*)(__VA_ARGS__))dlsym(cf, #name)
#define NEED(f) if (!f) out(#f, "absent"); else

extern uintptr_t objc_debug_taggedpointer_obfuscator;

/* a tagged string is shown by its decoded bits, the same in every process */
static void shows(const char *key, CFStringRef s)
{
	if (!s) { out(key, "(null)"); return; }
	uintptr_t p = (uintptr_t)s;
	if (p & 1) {
		unsigned long bits = (p ^ objc_debug_taggedpointer_obfuscator) >> 3;
		printf("%s = tagged %lu.%lu len %ld \"%s\"\n", key, bits >> 32, bits & 0xffffffff, (long)CFStringGetLength(s), cs(s));
	}
	else out(key, "heap len %ld \"%s\"", (long)CFStringGetLength(s), cs(s));
}

static void tagged(void)
{
	SYM(CFStringRef, _CFStringCreateTaggedPointerString, const uint8_t *, CFIndex);
	SYM(CFStringRef, _CFStringCreateIndirectASCIITaggedPointerString, const uint8_t *, CFIndex);
	SYM(uintptr_t, _CFIndirectTaggedPointerStringGetContents, CFStringRef, uint16_t *);
	SYM(void, _NSTaggedPointerStringGetBytes, CFStringRef, void *);
	static const char *words[] = { "", "a", "ab", "abcdefg", "abcdefgh", "eilotrm.a", "eilotrm.ap", "eilotrm.apd", "eilotrm.apdn", "ABCDEFGHIJ", "q;q;q;q;q", "caf\xc3\xa9" };
	NEED(_CFStringCreateTaggedPointerString) for (unsigned i = 0; i < sizeof words / sizeof *words; i++) {
		char k[64];
		long n = strlen(words[i]);
		snprintf(k, sizeof k, "tagged %u", i);
		CFStringRef s = _CFStringCreateTaggedPointerString((const uint8_t *)words[i], n);
		shows(k, s);
		if (s && ((uintptr_t)s & 1) && _NSTaggedPointerStringGetBytes) {
			uint64_t b[2] = { 0, 0 };
			_NSTaggedPointerStringGetBytes(s, b);
			snprintf(k, sizeof k, "tagged bytes %u", i);
			out(k, "%s", (char *)b);
		}
		snprintf(k, sizeof k, "cstring %u", i);
		shows(k, CFStringCreateWithCString(NULL, words[i], kCFStringEncodingUTF8));
		snprintf(k, sizeof k, "cstring ascii %u", i);
		shows(k, CFStringCreateWithCString(NULL, words[i], kCFStringEncodingASCII));
		UniChar u[64];
		for (long j = 0; j < n; j++) u[j] = (unsigned char)words[i][j];
		snprintf(k, sizeof k, "characters %u", i);
		shows(k, CFStringCreateWithCharacters(NULL, u, n));
	}
	CFStringRef t = CFStringCreateWithCString(NULL, "hello", kCFStringEncodingUTF8), h = CFStringCreateWithCString(NULL, "a much longer heap string", kCFStringEncodingUTF8);
	shows("substring", CFStringCreateWithSubstring(NULL, h, CFRangeMake(2, 4)));
	shows("copy", CFStringCreateCopy(NULL, t));
	CFMutableStringRef m = CFStringCreateMutableCopy(NULL, 0, t);
	shows("mutable copy", m);
	CFStringAppend(m, t);
	shows("appended", m);
	shows("copy of mutable", CFStringCreateCopy(NULL, m));
	shows("format", CFStringCreateWithFormat(NULL, NULL, CFSTR("%d"), 1234));
	shows("format %@", CFStringCreateWithFormat(NULL, NULL, CFSTR("<%@>"), t));
	out("typeid", "%d", CFGetTypeID(t) == CFStringGetTypeID());
	out("equal", "%d %d %d", CFEqual(t, CFSTR("hello")), CFEqual(CFSTR("hello"), t), CFEqual(t, m));
	out("hash", "%d", CFHash(t) == CFHash(CFSTR("hello")));
	out("compare", "%ld %ld %ld", (long)CFStringCompare(t, CFSTR("hellp"), 0), (long)CFStringCompare(CFSTR("HELLO"), t, kCFCompareCaseInsensitive), (long)CFStringCompare(t, h, 0));
	out("find", "%ld", (long)CFStringFind(t, CFSTR("ll"), 0).location);
	out("find in heap", "%ld", (long)CFStringFind(h, CFStringCreateWithCString(NULL, "much", kCFStringEncodingUTF8), 0).location);
	out("charAt", "%c%c", CFStringGetCharacterAtIndex(t, 0), CFStringGetCharacterAtIndex(t, 4));
	UniChar u2[8] = { 0 };
	CFStringGetCharacters(t, CFRangeMake(1, 3), u2);
	out("getCharacters", "%c%c%c", u2[0], u2[1], u2[2]);
	UInt8 bytes[16] = { 0 };
	CFIndex used = 0, conv = CFStringGetBytes(t, CFRangeMake(0, 5), kCFStringEncodingUTF8, 0, false, bytes, 15, &used);
	out("getBytes", "%ld %ld %s", (long)conv, (long)used, bytes);
	char buf[16];
	out("getCString", "%d %s", CFStringGetCString(t, buf, sizeof buf, kCFStringEncodingUTF8), buf);
	out("getCString short", "%d", CFStringGetCString(t, buf, 5, kCFStringEncodingUTF8));
	out("cstringPtr", "%s", CFStringGetCStringPtr(t, kCFStringEncodingUTF8) ? "set" : "null");
	out("intValue", "%d %g", CFStringGetIntValue(CFStringCreateWithCString(NULL, "421", 0)), CFStringGetDoubleValue(CFStringCreateWithCString(NULL, "2.5", 0)));
	const void *k = t, *v = CFSTR("v");
	CFDictionaryRef d = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	out("dictionary lookup", "%s", cs(CFDictionaryGetValue(d, CFSTR("hello"))));
	outo("array of tagged", CFArrayCreate(NULL, &k, 1, &kCFTypeArrayCallBacks));
	outhex("plist xml", CFPropertyListCreateData(NULL, d, kCFPropertyListXMLFormat_v1_0, 0, NULL));
	outhex("plist binary", CFPropertyListCreateData(NULL, d, kCFPropertyListBinaryFormat_v1_0, 0, NULL));
	CFURLRef url = CFURLCreateWithString(NULL, CFStringCreateWithCString(NULL, "a:b/c", 0), NULL);
	out("url from tagged", "%s", url ? cs(CFURLGetString(url)) : "(null)");
	out("uppercase", "%s", (CFStringUppercase(m, NULL), cs(m)));
	CFStringReplaceAll(m, t);
	out("replaced", "%s", cs(m));
	{
		CFStringRef desc = CFCopyDescription(t);
		out("description of tagged", "%s", cs(desc));
	}
	out("retain count", "%d", CFGetRetainCount(t) > 1000);
	NEED(_CFStringCreateIndirectASCIITaggedPointerString) {
		static const char big[] = "a constant buffer that outlives the string";
		CFStringRef s = _CFStringCreateIndirectASCIITaggedPointerString((const uint8_t *)big, strlen(big));
		out("indirect", "%s %s", s && ((uintptr_t)s & 1) ? "tagged" : s ? "other" : "null", s ? cs(s) : "");
		if (s && ((uintptr_t)s & 1) && _CFIndirectTaggedPointerStringGetContents) {
			uint16_t len = 0;
			out("indirect contents", "%d %d", _CFIndirectTaggedPointerStringGetContents(s, &len) == (uintptr_t)big, len);
		}
		shows("indirect short", _CFStringCreateIndirectASCIITaggedPointerString((const uint8_t *)"abc", 3));
	}
}

static void strings(void)
{
	SYM(Boolean, _CFBytesInASCII, const uint8_t *, CFIndex);
	NEED(_CFBytesInASCII) out("bytesInASCII", "%d %d %d", _CFBytesInASCII((const uint8_t *)"plain", 5), _CFBytesInASCII((const uint8_t *)"caf\xc3\xa9", 5), _CFBytesInASCII((const uint8_t *)"x", 0));
	CFStringRef a = CFStringCreateWithCString(NULL, "a heap string of some length", kCFStringEncodingUTF8);
	UniChar wide[2] = { 'x', 0x4e00 };
	CFStringRef w = CFStringCreateWithCharacters(NULL, wide, 2);
	SYM(CFIndex, _CFNonObjCStringGetBytes, CFStringRef, CFRange, CFStringEncoding, uint8_t, Boolean, uint8_t *, CFIndex, CFIndex *);
	NEED(_CFNonObjCStringGetBytes) {
		uint8_t b[64] = { 0 };
		CFIndex used = -1, n = _CFNonObjCStringGetBytes(a, CFRangeMake(2, 4), kCFStringEncodingUTF8, 0, false, b, 63, &used);
		out("nonObjCGetBytes", "%ld %ld %s", (long)n, (long)used, b);
	}
	SYM(const char *, _CFStringGetCStringPtrWithOptions, CFStringRef, CFStringEncoding, Boolean, int);
	NEED(_CFStringGetCStringPtrWithOptions) {
		const char *p = _CFStringGetCStringPtrWithOptions(a, kCFStringEncodingUTF8, true, 0), *q = _CFStringGetCStringPtrWithOptions(a, kCFStringEncodingUTF8, false, 0);
		out("cstringPtrWithOptions", "%s %s", p ? p : "null", q ? "set" : "null");
		out("cstringPtrWithOptions wide", "%s", _CFStringGetCStringPtrWithOptions(w, kCFStringEncodingUTF8, true, 0) ? "set" : "null");
	}
	SYM(CFStringRef, _CFStringCreateWithNullTerminatedBytesNoCopy, CFAllocatorRef, const uint8_t *, CFIndex, CFStringEncoding, Boolean, CFAllocatorRef);
	NEED(_CFStringCreateWithNullTerminatedBytesNoCopy) {
		static const char z[] = "bytes that stay where they are";
		CFStringRef s = _CFStringCreateWithNullTerminatedBytesNoCopy(NULL, (const uint8_t *)z, sizeof z - 1, kCFStringEncodingASCII, false, kCFAllocatorNull);
		out("noCopy", "%s %d", cs(s), s && CFStringGetCStringPtr(s, kCFStringEncodingASCII) == z);
	}
	SYM(Boolean, __CFStringIsCF, CFStringRef, Boolean *, CFIndex *, Boolean *, void *);
	NEED(__CFStringIsCF) {
		CFStringRef list[] = { a, w, CFSTR("constant"), CFStringCreateMutableCopy(NULL, 0, a) };
		for (int i = 0; i < 4; i++) {
			char k[32];
			Boolean mutable = 9, eight = 9, constant = 9;
			CFIndex len = -1;
			Boolean r = __CFStringIsCF(list[i], &mutable, &len, &eight, &constant);
			snprintf(k, sizeof k, "isCF %d", i);
			out(k, "%d mutable %d length %ld eightBit %d constant %d", r, mutable, (long)len, eight, constant);
		}
	}
	SYM(Boolean, _CFStringValidateFormat, CFStringRef, CFStringRef, CFErrorRef *);
	NEED(_CFStringValidateFormat) {
		static const char *pairs[][2] = { { "%d", "%d" }, { "%d %@", "%d %@" }, { "%d", "%@" }, { "%@", "%s" }, { "%d", "none" }, { "none", "%d" }, { "%1$@ %2$d", "%2$d %1$@" }, { "%ld", "%d" }, { "%d", "%5.2d" }, { "%%", "%d" }, { "%@ %@", "%@" } };
		for (unsigned i = 0; i < sizeof pairs / sizeof *pairs; i++) {
			char k[64];
			CFErrorRef e = NULL;
			CFStringRef x = CFStringCreateWithCString(NULL, pairs[i][0], 0), f = CFStringCreateWithCString(NULL, pairs[i][1], 0);
			Boolean r = _CFStringValidateFormat(x, f, &e);
			snprintf(k, sizeof k, "validate %u", i);
			out(k, "%d %ld", r, e ? (long)CFErrorGetCode(e) : 0L);
		}
	}
	SYM(CFDictionaryRef, _CFStringGetFormatSpecifierConfiguration, CFStringRef);
	NEED(_CFStringGetFormatSpecifierConfiguration) outo("formatConfiguration", _CFStringGetFormatSpecifierConfiguration(a));
}

static void small(void)
{
	SYM(Boolean, _CFRunLoopCurrentIsMain, void);
	NEED(_CFRunLoopCurrentIsMain) out("currentIsMain", "%d", _CFRunLoopCurrentIsMain());
	SYM(Boolean, _CFCharacterSetIsMutable, CFCharacterSetRef);
	NEED(_CFCharacterSetIsMutable) out("characterSetIsMutable", "%d %d", _CFCharacterSetIsMutable(CFCharacterSetCreateMutable(NULL)) != 0, _CFCharacterSetIsMutable(CFCharacterSetCreateWithCharactersInString(NULL, CFSTR("a"))) != 0);
	SYM(Boolean, __CFAttributedStringMtbl, CFAttributedStringRef);
	NEED(__CFAttributedStringMtbl) out("attributedMutable", "%d %d", __CFAttributedStringMtbl(CFAttributedStringCreateMutable(NULL, 0)) != 0, __CFAttributedStringMtbl(CFAttributedStringCreate(NULL, CFSTR("a"), NULL)) != 0);
	SYM(Boolean, _CFMZEnabled, void);
	NEED(_CFMZEnabled) out("MZEnabled", "%d", _CFMZEnabled());
	SYM(Boolean, _CFAppVersionCheck, CFStringRef, CFStringRef);
	NEED(_CFAppVersionCheck) out("appVersionCheck", "%d %d", _CFAppVersionCheck(CFSTR("org.pearos.t"), NULL), _CFAppVersionCheck(CFSTR(""), NULL));
	SYM(Boolean, _CFAppVersionLessThan, double, CFStringRef);
	NEED(_CFAppVersionLessThan) out("appVersionLessThan", "%d", _CFAppVersionLessThan(2.0, CFSTR("org.pearos.t")));
	typedef struct { long major, minor, patch; } ver;
	SYM(ver, _CFGetExecutableLinkedLibraryVersion, const char *);
	NEED(_CFGetExecutableLinkedLibraryVersion) {
		ver a = _CFGetExecutableLinkedLibraryVersion("System"), b = _CFGetExecutableLinkedLibraryVersion("NoSuchLibrary"), c = _CFGetExecutableLinkedLibraryVersion(NULL);
		out("linkedVersion", "%d | %ld %ld %ld | %ld %ld %ld", a.major > 0, b.major, b.minor, b.patch, c.major, c.minor, c.patch);
	}
	SYM(void *, _CFCreateArrayStorage, size_t, Boolean, size_t *);
	NEED(_CFCreateArrayStorage) {
		size_t n = 0, sum = 0;
		void **p = _CFCreateArrayStorage(5, true, &n);
		for (size_t i = 0; p && i < n; i++) sum |= (size_t)p[i];
		out("arrayStorage", "%d %d %zu", p != NULL, n >= 5, sum);
	}
	SYM(CFStringRef, _CFErrorCreateRedactedDescription, CFErrorRef);
	NEED(_CFErrorCreateRedactedDescription) {
		const void *k = kCFErrorLocalizedDescriptionKey, *v = CFSTR("secret words");
		CFDictionaryRef u = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
		outo("redacted", _CFErrorCreateRedactedDescription(CFErrorCreate(NULL, CFSTR("D"), 5, u)));
		outo("redacted posix", _CFErrorCreateRedactedDescription(CFErrorCreate(NULL, kCFErrorDomainPOSIX, 2, NULL)));
	}
	SYM(void, _CFErrorSetCallStackReturnAddresses, CFErrorRef, CFArrayRef);
	SYM(CFArrayRef, _CFErrorCopyCallStackReturnAddresses, CFErrorRef);
	NEED(_CFErrorCopyCallStackReturnAddresses) if (_CFErrorSetCallStackReturnAddresses) {
		CFErrorRef e = CFErrorCreate(NULL, CFSTR("D"), 5, NULL);
		outo("callStack none", _CFErrorCopyCallStackReturnAddresses(e));
		const void *v = CFSTR("frame");
		_CFErrorSetCallStackReturnAddresses(e, CFArrayCreate(NULL, &v, 1, &kCFTypeArrayCallBacks));
		CFArrayRef r = _CFErrorCopyCallStackReturnAddresses(e);
		out("callStack", "%ld", r ? (long)CFArrayGetCount(r) : -1L);
	}
	SYM(CFStringRef, _CFLocaleCopyPreferredMeasurementSystem, void);
	SYM(void, _CFLocaleSetPreferredMeasurementSystem, CFStringRef);
	SYM(CFStringRef, _CFLocaleCopyPreferredTemperatureUnit, void);
	SYM(void, _CFLocaleSetPreferredTemperatureUnit, CFStringRef);
	NEED(_CFLocaleCopyPreferredMeasurementSystem) if (_CFLocaleSetPreferredMeasurementSystem) {
		static const char *m[] = { "Metric", "U.S.", "U.K.", "bogus" };
		CFStringRef before = _CFLocaleCopyPreferredMeasurementSystem();
		for (int i = 0; i < 4; i++) {
			char k[32];
			_CFLocaleSetPreferredMeasurementSystem(CFStringCreateWithCString(NULL, m[i], 0));
			snprintf(k, sizeof k, "measurement %s", m[i]);
			out(k, "%s", cs(_CFLocaleCopyPreferredMeasurementSystem()));
			outo("  AppleMetricUnits", CFPreferencesCopyAppValue(CFSTR("AppleMetricUnits"), kCFPreferencesCurrentApplication));
			outo("  AppleMeasurementUnits", CFPreferencesCopyAppValue(CFSTR("AppleMeasurementUnits"), kCFPreferencesCurrentApplication));
		}
		_CFLocaleSetPreferredMeasurementSystem(NULL);
		out("measurement cleared", "%s", cs(_CFLocaleCopyPreferredMeasurementSystem()));
		if (before) _CFLocaleSetPreferredMeasurementSystem(before);
	}
	NEED(_CFLocaleCopyPreferredTemperatureUnit) if (_CFLocaleSetPreferredTemperatureUnit) {
		static const char *m[] = { "Celsius", "Fahrenheit", "bogus" };
		CFStringRef before = _CFLocaleCopyPreferredTemperatureUnit();
		for (int i = 0; i < 3; i++) {
			char k[32];
			_CFLocaleSetPreferredTemperatureUnit(CFStringCreateWithCString(NULL, m[i], 0));
			snprintf(k, sizeof k, "temperature %s", m[i]);
			out(k, "%s", cs(_CFLocaleCopyPreferredTemperatureUnit()));
		}
		_CFLocaleSetPreferredTemperatureUnit(NULL);
		out("temperature cleared", "%s", cs(_CFLocaleCopyPreferredTemperatureUnit()));
		if (before) _CFLocaleSetPreferredTemperatureUnit(before);
	}
	SYM(Boolean, _CFPreferencesIsManaged, void);
	NEED(_CFPreferencesIsManaged) out("isManaged", "%d", _CFPreferencesIsManaged());
}

static void putfile(const char *dir, const char *name, const char *text)
{
	char p[1024];
	snprintf(p, sizeof p, "%s/%s", dir, name);
	FILE *f = fopen(p, "w");
	if (f) fputs(text, f), fclose(f);
}

static void showdict(const char *key, CFDictionaryRef d)
{
	if (!d) { out(key, "(null)"); return; }
	CFDataRef x = CFPropertyListCreateData(NULL, d, kCFPropertyListXMLFormat_v1_0, 0, NULL);
	char buf[4096] = { 0 };
	long n = CFDataGetLength(x), j = 0;
	const UInt8 *p = CFDataGetBytePtr(x);
	int start = 0;
	for (long i = 0; i < n && j < 4000; i++) {
		if (!strncmp((const char *)p + i, "<plist", 6)) start = 1;
		if (start && p[i] != '\t' && p[i] != '\n') buf[j++] = p[i];
	}
	out(key, "%s", buf);
}

static void bundles(void)
{
	char root[] = "/tmp/cf-spi2.XXXXXX", dir[1024];
	if (!mkdtemp(root)) return;
	const char *subs[] = { "", "/T.bundle", "/T.bundle/Contents", "/T.bundle/Contents/Resources", "/T.bundle/Contents/Resources/en.lproj", "/T.bundle/Contents/Resources/fr.lproj" };
	for (int i = 1; i < 6; i++) snprintf(dir, sizeof dir, "%s%s", root, subs[i]), mkdir(dir, 0755);
	snprintf(dir, sizeof dir, "%s/T.bundle/Contents", root);
	putfile(dir, "Info.plist", "<?xml version=\"1.0\"?><plist version=\"1.0\"><dict><key>CFBundleIdentifier</key><string>org.pearos.spi2</string><key>CFBundleDevelopmentRegion</key><string>en</string></dict></plist>");
	snprintf(dir, sizeof dir, "%s/T.bundle/Contents/Resources/en.lproj", root);
	putfile(dir, "Localizable.strings", "\"hello\" = \"Hello\"; \"bye\" = \"Goodbye\"; \"only\" = \"Only English\";\n");
	putfile(dir, "Other.strings", "\"x\" = \"ex\";\n");
	snprintf(dir, sizeof dir, "%s/T.bundle/Contents/Resources/fr.lproj", root);
	putfile(dir, "Localizable.strings", "\"hello\" = \"Bonjour\"; \"bye\" = \"Au revoir\";\n");
	snprintf(dir, sizeof dir, "%s/T.bundle", root);
	CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)dir, strlen(dir), true);
	CFBundleRef b = CFBundleCreate(NULL, url);
	out("bundle", "%d", b != NULL);
	if (!b) return;
	const void *fr = CFSTR("fr"), *de = CFSTR("de");
	CFArrayRef frl = CFArrayCreate(NULL, &fr, 1, &kCFTypeArrayCallBacks), del = CFArrayCreate(NULL, &de, 1, &kCFTypeArrayCallBacks);
	SYM(CFStringRef, _CFBundleCopyLocalizedStringForLocalizations, CFBundleRef, CFStringRef, CFStringRef, CFStringRef, CFArrayRef);
	NEED(_CFBundleCopyLocalizedStringForLocalizations) {
		out("string fr", "%s", cs(_CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("hello"), CFSTR("?"), NULL, frl)));
		out("string de", "%s", cs(_CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("hello"), CFSTR("?"), NULL, del)));
		out("string fr missing", "%s", cs(_CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("only"), CFSTR("dflt"), NULL, frl)));
		out("string other table", "%s", cs(_CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("x"), NULL, CFSTR("Other"), frl)));
		out("string no list", "%s", cs(_CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("hello"), NULL, NULL, NULL)));
	}
	SYM(CFStringRef, CFBundleCopyLocalizedStringForLocalizations, CFBundleRef, CFStringRef, CFStringRef, CFStringRef, CFArrayRef);
	NEED(CFBundleCopyLocalizedStringForLocalizations) {
		out("preferred fr", "%s", cs(CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("hello"), CFSTR("?"), NULL, frl)));
		out("preferred de", "%s", cs(CFBundleCopyLocalizedStringForLocalizations(b, CFSTR("hello"), CFSTR("?"), NULL, del)));
	}
	SYM(CFDictionaryRef, CFBundleCopyLocalizedStringTableForLocalization, CFBundleRef, CFStringRef, CFStringRef);
	NEED(CFBundleCopyLocalizedStringTableForLocalization) {
		showdict("table fr", CFBundleCopyLocalizedStringTableForLocalization(b, NULL, CFSTR("fr")));
		showdict("table en Other", CFBundleCopyLocalizedStringTableForLocalization(b, CFSTR("Other"), CFSTR("en")));
		showdict("table de", CFBundleCopyLocalizedStringTableForLocalization(b, NULL, CFSTR("de")));
		showdict("table none", CFBundleCopyLocalizedStringTableForLocalization(b, CFSTR("Nope"), CFSTR("en")));
	}
	SYM(CFDictionaryRef, _CFBundleCopyFilteredLocalizedStringsForAllLocalizations, CFBundleRef, CFStringRef, CFSetRef);
	const void *keys[] = { CFSTR("hello"), CFSTR("only") };
	CFSetRef ks = CFSetCreate(NULL, keys, 2, &kCFTypeSetCallBacks);
	NEED(_CFBundleCopyFilteredLocalizedStringsForAllLocalizations) showdict("filtered", _CFBundleCopyFilteredLocalizedStringsForAllLocalizations(b, NULL, ks));
	SYM(CFDictionaryRef, _CFBundleCopyFilteredLocalizedStringsForAllLocalizationsForURL, CFURLRef, CFStringRef, CFSetRef, int);
	NEED(_CFBundleCopyFilteredLocalizedStringsForAllLocalizationsForURL) {
		showdict("filtered url", _CFBundleCopyFilteredLocalizedStringsForAllLocalizationsForURL(url, CFSTR("Localizable"), ks, 0));
		showdict("filtered no bundle", _CFBundleCopyFilteredLocalizedStringsForAllLocalizationsForURL(CFURLCreateWithString(NULL, CFSTR("file:///no/such.bundle/"), NULL), NULL, ks, 0));
	}
	SYM(int, _CFBundleGetPreferredExecutableArchitecture, CFBundleRef);
	NEED(_CFBundleGetPreferredExecutableArchitecture) out("preferred architecture", "%#x", _CFBundleGetPreferredExecutableArchitecture(b));
	SYM(Boolean, _CFBundleMainBundleHasCompatibilityIdentifier, const char *);
	NEED(_CFBundleMainBundleHasCompatibilityIdentifier) out("main identifier", "%d", _CFBundleMainBundleHasCompatibilityIdentifier("org.pearos.t"));
	SYM(Boolean, _CFBundleMainBundleHasCompatibilityShortVersion, const char *);
	NEED(_CFBundleMainBundleHasCompatibilityShortVersion) out("main short version", "%d", _CFBundleMainBundleHasCompatibilityShortVersion("1"));
}

static void urls(void)
{
	SYM(CFArrayRef, _CFURLCreateDisplayPathComponentsArray, CFURLRef, CFErrorRef *);
	NEED(_CFURLCreateDisplayPathComponentsArray) {
		static const char *p[] = { "file:///usr/bin/", "file:///Applications/Utilities/Terminal.app/", "file:///System/Library/", "file:///", "file:///no/such/file.txt" };
		for (int i = 0; i < 5; i++) {
			char k[64];
			CFErrorRef e = NULL;
			CFArrayRef a = _CFURLCreateDisplayPathComponentsArray(CFURLCreateWithString(NULL, CFStringCreateWithCString(NULL, p[i], 0), NULL), &e);
			snprintf(k, sizeof k, "display %s", p[i]);
			if (a) {
				char all[2000] = "";
				for (CFIndex j = 0; j < CFArrayGetCount(a); j++) {
					CFTypeRef c = CFArrayGetValueAtIndex(a, j);
					strcat(all, "|");
					strcat(all, cs(CFGetTypeID(c) == CFURLGetTypeID() ? CFURLGetString(c) : c));
				}
				out(k, "%ld %s", (long)CFArrayGetCount(a), all);
			}
			else out(k, "error %ld", e ? (long)CFErrorGetCode(e) : 0L);
		}
	}
	SYM(Boolean, _CFURLIsItemPromiseAtURL, CFURLRef);
	NEED(_CFURLIsItemPromiseAtURL) out("isPromise", "%d %d", _CFURLIsItemPromiseAtURL(CFURLCreateWithString(NULL, CFSTR("file:///usr/bin/true"), NULL)), _CFURLIsItemPromiseAtURL(CFURLCreateWithString(NULL, CFSTR("http://x/y"), NULL)));
}

#include <xpc/xpc.h>
static void more(void)
{
	SYM(xpc_object_t, _CFXPCCreateXPCObjectFromCFObject, CFTypeRef);
	SYM(CFTypeRef, _CFXPCCreateCFObjectFromXPCObject, xpc_object_t);
	NEED(_CFXPCCreateXPCObjectFromCFObject) if (_CFXPCCreateCFObjectFromXPCObject) {
		double pi = 3.5;
		long long big = 1234567890123;
		const void *items[] = { CFSTR("a"), CFSTR("a long string value here"), kCFBooleanTrue, kCFNull, CFNumberCreate(NULL, kCFNumberDoubleType, &pi), CFNumberCreate(NULL, kCFNumberSInt64Type, &big), CFDateCreate(NULL, 12345.5), CFDataCreate(NULL, (const UInt8 *)"xyz", 3), CFUUIDCreateWithBytes(NULL, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16) };
		for (unsigned i = 0; i < sizeof items / sizeof *items; i++) {
			char k[32];
			snprintf(k, sizeof k, "xpc %u", i);
			xpc_object_t x = _CFXPCCreateXPCObjectFromCFObject(items[i]);
			CFTypeRef back = x ? _CFXPCCreateCFObjectFromXPCObject(x) : NULL;
			out(k, "%d %d", x != NULL, back && CFEqual(back, items[i]));
		}
		CFArrayRef a = CFArrayCreate(NULL, items, 6, &kCFTypeArrayCallBacks);
		const void *key = CFSTR("k"), *val = a;
		CFDictionaryRef d = CFDictionaryCreate(NULL, &key, &val, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
		xpc_object_t x = _CFXPCCreateXPCObjectFromCFObject(d);
		out("xpc dictionary", "%d", x && CFEqual(_CFXPCCreateCFObjectFromXPCObject(x), d));
		CFTypeRef u = _CFXPCCreateCFObjectFromXPCObject(xpc_uint64_create(5));
		out("xpc uint", "%d", u ? (int)CFGetTypeID(u) == (int)CFNumberGetTypeID() : -1);
	}
	SYM(void, _CFBundleSetupXPCBootstrapWithLanguages, xpc_object_t, CFArrayRef);
	NEED(_CFBundleSetupXPCBootstrapWithLanguages) {
		const void *l[] = { CFSTR("fr"), CFSTR("en") };
		xpc_object_t m = xpc_dictionary_create(NULL, NULL, 0);
		_CFBundleSetupXPCBootstrapWithLanguages(m, CFArrayCreate(NULL, l, 2, &kCFTypeArrayCallBacks));
		xpc_object_t e = xpc_dictionary_get_value(m, "_NSBundleEntry"), a = e ? xpc_dictionary_get_value(e, "MainBundleLanguages") : NULL;
		out("xpc bootstrap", "%zu %s", a ? xpc_array_get_count(a) : 0, a ? xpc_array_get_string(a, 0) : "");
	}
}

int main(void)
{
	start();
	cf = dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation", RTLD_NOW);
	small();
	strings();
	tagged();
	bundles();
	urls();
	more();
	return 0;
}
