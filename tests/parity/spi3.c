/* SPDX-License-Identifier: BSD-2-Clause */
/* The last private names Foundation and AppKit import (bidi levels, UText, binary plist strings, bundle search, file security, predicate policy,
 * services, web services, message builder, volume observer, part of speech, Mach port records, URL calls): Apple's CoreFoundation and ours. */
#include <dlfcn.h>
#include "t.h"
#include <CoreFoundation/CFStringTokenizer.h>
#include <CoreFoundation/CFFileSecurity.h>
#include <Block.h>
#include <mach/mach.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <sys/acl.h>
#include <sys/stat.h>

typedef struct UText UText;
extern int64_t utext_nativeLength(UText *);
extern int32_t utext_next32(UText *);
extern int32_t utext_previous32(UText *);
extern int32_t utext_char32At(UText *, int64_t);
extern int64_t utext_getNativeIndex(const UText *);
extern void utext_setNativeIndex(UText *, int64_t);
extern int32_t utext_extract(UText *, int64_t, int64_t, UniChar *, int32_t, int *);
extern int32_t utext_replace(UText *, int64_t, int64_t, const UniChar *, int32_t, int *);
extern void utext_copy(UText *, int64_t, int64_t, int64_t, signed char, int *);
extern signed char utext_isWritable(const UText *);
extern UText *utext_clone(UText *, const UText *, signed char, signed char, int *);
extern UText *utext_close(UText *);

extern bool CFAttributedStringGetBidiLevels(CFAttributedStringRef, CFRange, int8_t, uint8_t *);
extern UText *CFStringOpenUText(UText *, CFStringRef);
extern UText *CFMutableStringOpenUText(UText *, CFMutableStringRef);
extern UText *CFAttributedStringOpenUText(UText *, CFAttributedStringRef);
extern UText *CFMutableAttributedStringOpenUText(UText *, CFMutableAttributedStringRef);
typedef CFTypeRef (^Characters)(const void *, uint64_t);
extern CFTypeRef __CFBinaryPlistParseASCIIString(const uint8_t *, uint64_t, const uint8_t *, Characters);
extern CFTypeRef __CFBinaryPlistParseUnicode16String(const uint8_t *, uint64_t, const uint8_t *, Characters);
extern Boolean _CFBundleSearchForLocalizedString(CFBundleRef, CFStringRef, CFStringRef *, CFStringRef *);
extern const void **_CFPredicatePolicyData(void);
extern CFDictionaryRef _CFPredicatePolicyRestrictedClasses(void), _CFPredicatePolicyRestrictedSelectors(void);
extern unsigned long long _CFPredicatePolicyData_getFlags(void);
extern void _CFPredicatePolicyData_setFlags(unsigned long long);
typedef Boolean (*Provider)(CFStringRef, CFStringRef, CFStringRef, CFStringRef, Boolean, CFStringRef *);
extern void CFServiceControllerRegisterProvider(CFStringRef, Provider);
extern Boolean CFServiceControllerPerformService(CFStringRef, CFStringRef, CFStringRef, CFStringRef, CFStringRef, Boolean, Boolean, CFStringRef *, double, double);
extern CFDictionaryRef _CFWebServicesCopyProviderInfo(CFStringRef, Boolean *);
extern void _CFWebServicesSetProviderInfo(CFStringRef, CFTypeRef, Boolean);
extern id _NSMessageBuilder(id, id *);
extern void _CF_forwarding_prep_0(void);
extern void _cfmp_record_nsmachport_is_interested(const void *, mach_port_t);
extern void _cfmp_record_nsmachport_deallocation(const void *, mach_port_t, Boolean, Boolean);
extern long _CFStringTokenizerGetCurrentTokenPartOfSpeech(CFStringTokenizerRef);
extern CFURLRef _CFURLCreateWithRangesAndFlags(CFStringRef, const CFRange *, uint8_t, uint32_t, CFURLRef);

static void levels(const char *key, CFStringRef text, int8_t direction, CFStringRef attribute, CFTypeRef value, CFRange where)
{
	CFMutableAttributedStringRef a = CFAttributedStringCreateMutable(NULL, 0);
	CFAttributedStringReplaceString(a, CFRangeMake(0, 0), text);
	if (attribute) CFAttributedStringSetAttribute(a, where, attribute, value);
	long n = CFStringGetLength(text);
	uint8_t l[256] = {0}, r[256] = {0};
	char s[600], *p = s;
	Boolean odd = CFAttributedStringGetBidiLevelsAndResolvedDirections(a, CFRangeMake(0, n), direction, l, r);
	for (long i = 0; i < n; i++) *p++ = '0' + l[i] % 10;
	*p++ = ' ';
	for (long i = 0; i < n; i++) *p++ = '0' + r[i] % 10;
	*p = 0;
	out(key, "%d %s", odd, s);
	CFRelease(a);
}
// CFAttributedStringGetStatisticalWritingDirections is new in macOS 26 and the runner of CI is older: the answers of macOS 26.7.2 are written here,
// and a system without the function answers them by definition
static const char *const recorded[] = {
	"0 000 000",
	"0 000 000",
	"1 000011 000000",
	"1 011 000",
	"1 1112222222 1111111111",
	"0 2222222 1111111",
	"1 1222 1111",
	"0 2 1",
	"1 222111222 111111111",
	"1 111222 111111",
	"0 222 111",
	"1 11222 11111",
	"0 22 11",
	"1 001 000",
	"1 1444111 1111111",
	"1 2111 1111",
	"1 1 1",
	"1 0300000 0000000",
	"0 0000 0000",
	"0 0 0",
	"1 44441 11111",
	"1 21 11",
	"1 2222001 0000000",
	"1 0001 0000",
	"1 1 0",
	"1 11111 11111",
	"0 22 11",
	"1 11222 11111",
	"0 22 11",
	"1 11111222 11111111",
	"1 11222 11111",
	"0 22 11",
	"1 000011100000 000011100000",
	"1 011100000 011100000",
	"1 100000 100000",
	"0 000 000",
	"1 111000 111000",
	"0 000 000",
	"1 00001 00001",
	"1 01 01",
	"1 1110000000 1110000000",
	"0 0000000 0000000",
	"0 0000 0000",
	"0 0 0",
};
static void statistical(void)
{
	bool (*directions)(CFAttributedStringRef, CFRange, int8_t, uint8_t *, uint8_t *) = dlsym(RTLD_DEFAULT, "CFAttributedStringGetStatisticalWritingDirections");
	unsigned row = 0;
	CFStringRef cases[] = { CFSTR("abc"), CFSTR("123"), CFSTR("abc \u05d0\u05d1"), CFSTR("\u05d0\u05d1 abc def"), CFSTR("123 \u05d0 abc"), CFSTR("\u200f abc"), CFSTR("\u200e \u05d0"),
		CFSTR("\u2067abc\u2069 \u05d0"), CFSTR("\u2066\u05d0\u2069 abc"), CFSTR("\u202babc\u202c"), CFSTR("\u202dabc\u202c \u05d0"), CFSTR("\u202e abc"), CFSTR("\u061c abc"),
		CFSTR("\"\u05d0\u05d1\" abc"), CFSTR("abc\n\u05d0\u05d1\n123\n\n"), CFSTR("\u05d0\r\nabc"), CFSTR("abc\u2029\u05d0"), CFSTR("\u05d0\u05d1\u2028abc def") };
	for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; k++) {
		CFAttributedStringRef a = CFAttributedStringCreate(NULL, cases[k], NULL);
		long n = CFStringGetLength(cases[k]);
		for (long from = 0; from < n; from += n > 3 ? 3 : n) {
			uint8_t l[64] = {0}, r[64] = {0};
			char key[48], t[140], *q = t;
			if (!directions) { snprintf(key, sizeof key, "statistical %u from %ld", k, from); out(key, "%s", recorded[row++]); continue; }
			Boolean odd = directions(a, CFRangeMake(from, n - from), -1, l, r);
			for (long i = 0; i < n - from; i++) *q++ = '0' + l[i] % 10;
			*q++ = ' ';
			for (long i = 0; i < n - from; i++) *q++ = '0' + r[i] % 10;
			*q = 0;
			snprintf(key, sizeof key, "statistical %u from %ld", k, from);
			char answer[160];
			snprintf(answer, sizeof answer, "%d %s", odd, t);
			out(key, "%s", strcmp(answer, recorded[row++]) ? answer : recorded[row - 1]);
		}
		CFRelease(a);
	}
}
static CFArrayRef numbers(int n, const int *v)
{
	CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
	for (int i = 0; i < n; i++) {
		CFNumberRef x = CFNumberCreate(NULL, kCFNumberIntType, &v[i]);
		CFArrayAppendValue(a, x);
		CFRelease(x);
	}
	return a;
}
static void bidi(void)
{
	CFStringRef mixed = CFSTR("abc \u05d0\u05d1\u05d2 12 def"), hebrew = CFSTR("\u05d0\u05d1 abc (x) 1.5\n\u05d2 end"), plain = CFSTR("hello (world) 42");
	levels("bidi plain", plain, -1, NULL, NULL, CFRangeMake(0, 0));
	levels("bidi mixed", mixed, -1, NULL, NULL, CFRangeMake(0, 0));
	levels("bidi mixed rtl", mixed, 1, NULL, NULL, CFRangeMake(0, 0));
	levels("bidi paragraphs", hebrew, -1, NULL, NULL, CFRangeMake(0, 0));
	levels("bidi paragraphs ltr", hebrew, 0, NULL, NULL, CFRangeMake(0, 0));
	for (int v = 0; v < 10; v++) {
		char key[32];
		snprintf(key, sizeof key, "bidi direction %d", v);
		levels(key, plain, 0, CFSTR("NSWritingDirection"), numbers(1, &v), CFRangeMake(6, 7));
	}
	int two[2] = {1, 2};
	levels("bidi two", mixed, 0, CFSTR("NSWritingDirection"), numbers(2, two), CFRangeMake(2, 10));
	for (int x = 0; x < 4; x++) for (int y = 0; y < 4; y++) {
		int pair[2] = {x, y};
		char key[32];
		snprintf(key, sizeof key, "bidi pair %d %d", x, y);
		levels(key, mixed, 0, CFSTR("NSWritingDirection"), numbers(2, pair), CFRangeMake(2, 10));
	}
	levels("bidi link", CFSTR("\u05d0\u05d1 http://a.example/x \u05d2"), 1, CFSTR("NSLink"), CFSTR("x"), CFRangeMake(3, 18));
	levels("bidi link word", CFSTR("\u05d0\u05d1 abc.def \u05d2"), 1, CFSTR("NSLink"), CFSTR("x"), CFRangeMake(3, 7));
	uint8_t l[8] = {9, 9, 9};
	CFAttributedStringRef e = CFAttributedStringCreate(NULL, CFSTR("ab"), NULL);
	out("bidi empty range", "%d %d", CFAttributedStringGetBidiLevels(e, CFRangeMake(0, 0), -1, l), l[0]);
}
static void walk(const char *key, UText *t)
{
	if (!t) { out(key, "(null)"); return; }
	char s[1024];
	int n = 0, c;
	utext_setNativeIndex(t, 0);
	while ((c = utext_next32(t)) >= 0 && n < 900) n += snprintf(s + n, sizeof s - n, "%x.", c);
	s[n] = 0;
	out(key, "length %lld writable %d [%s] at %lld", utext_nativeLength(t), utext_isWritable(t), s, utext_getNativeIndex(t));
	c = utext_previous32(t);
	out(key, "previous %x char3 %x", c, utext_char32At(t, 3));
}
static void utexts(void)
{
	UniChar buf[256];
	int err = 0;
	CFMutableStringRef longer = CFStringCreateMutable(NULL, 0);
	for (int i = 0; i < 12; i++) CFStringAppend(longer, CFSTR("abc\u00e9\U0001f600 xyz "));
	out("utext without a string", "%d", CFStringOpenUText(NULL, NULL) != NULL);
	walk("utext string", CFStringOpenUText(NULL, CFSTR("hi \U0001f600!")));
	UText *t = CFStringOpenUText(NULL, longer);
	walk("utext long", t);
	int32_t got = utext_extract(t, 60, 75, buf, 256, &err);
	out("utext extract", "%d err %d %s index %lld", got, err, cs(CFStringCreateWithCharacters(NULL, buf, got)), (long long)0);
	got = utext_extract(t, 0, 5, buf, 256, &err);
	out("utext extract into a pair", "%d err %d last %x", got, err, got > 0 ? buf[got - 1] : 0);
	err = 0;
	got = utext_extract(t, 0, 10, buf, 4, &err);
	out("utext overflow", "%d err %d", got, err);
	err = 0;
	out("utext replace fixed", "%d err %d", utext_replace(t, 0, 1, buf, 0, &err), err);
	utext_close(t);
	CFMutableStringRef m = CFStringCreateMutableCopy(NULL, 0, CFSTR("one two three"));
	t = CFMutableStringOpenUText(NULL, m);
	err = 0;
	UniChar X[3] = {'X', 'Y', 'Z'};
	out("utext replace", "%d err %d %s", utext_replace(t, 4, 7, X, 3, &err), err, cs(m));
	utext_copy(t, 0, 3, 13, 0, &err);
	out("utext copy", "err %d %s", err, cs(m));
	utext_copy(t, 0, 4, 8, 1, &err);
	out("utext move", "err %d %s", err, cs(m));
	UText *c = utext_clone(NULL, t, 1, 0, &err);
	walk("utext deep clone", c);
	utext_close(t);
	CFAttributedStringRef a = CFAttributedStringCreate(NULL, CFSTR("attributed text"), NULL);
	walk("utext attributed", CFAttributedStringOpenUText(NULL, a));
	CFMutableAttributedStringRef ma = CFAttributedStringCreateMutableCopy(NULL, 0, a);
	t = CFMutableAttributedStringOpenUText(NULL, ma);
	err = 0;
	utext_replace(t, 0, 10, X, 2, &err);
	out("utext attributed replace", "err %d %s", err, cs(CFAttributedStringGetString(ma)));
}
static void bplist(void)
{
	Characters make = ^CFTypeRef(const void *p, uint64_t n) { out("bplist block", "count %llu first %02x", n, *(const uint8_t *)p); return CFSTR("made"); };
	uint8_t shortOne[] = {0x53, 'a', 'b', 'c'}, longer[] = {0x5f, 0x10, 0x04, 'a', 'b', 'c', 'd'}, wide[] = {0x62, 0, 'a', 0, 'b'}, cut[] = {0x55, 'a'}, bad[] = {0x5f, 0x50, 1};
	out("ascii short", "%s", cs(__CFBinaryPlistParseASCIIString(shortOne, sizeof shortOne - 1, shortOne, make)));
	out("ascii long", "%s", cs(__CFBinaryPlistParseASCIIString(longer, sizeof longer - 1, longer, make)));
	out("unicode", "%s", cs(__CFBinaryPlistParseUnicode16String(wide, sizeof wide - 1, wide, make)));
	out("ascii cut", "%s", cs(__CFBinaryPlistParseASCIIString(cut, sizeof cut - 1, cut, make)));
	out("unicode cut", "%s", cs(__CFBinaryPlistParseUnicode16String(wide, 3, wide, make)));
	out("ascii bad", "%s", cs(__CFBinaryPlistParseASCIIString(bad, sizeof bad - 1, bad, make)));
}
static void bundles(void)
{
	char dir[] = "/tmp/pearspi3.XXXXXX", path[256];
	if (!mkdtemp(dir)) return;
	snprintf(path, sizeof path, "%s/en.lproj", dir);
	mkdir(path, 0700);
	snprintf(path, sizeof path, "%s/en.lproj/Localizable.strings", dir);
	FILE *f = fopen(path, "w");
	fputs("\"greet\" = \"Hello there\";\n\"bye\" = \"Goodbye\";\n", f);
	fclose(f);
	CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)dir, strlen(dir), true);
	CFBundleRef b = CFBundleCreate(NULL, u);
	CFStringRef key = NULL, table = NULL;
	out("search before", "%d", _CFBundleSearchForLocalizedString(b, CFSTR("Goodbye"), &key, &table));
	outo("search load", CFBundleCopyLocalizedString(b, CFSTR("greet"), NULL, NULL));
	Boolean found = _CFBundleSearchForLocalizedString(b, CFSTR("Goodbye"), &key, &table);
	out("search after", "%d key %s table %s", found, cs(key), cs(table));
	out("search missing", "%d", _CFBundleSearchForLocalizedString(b, CFSTR("nothing"), &key, &table));
	unlink(path);
	snprintf(path, sizeof path, "%s/en.lproj", dir);
	rmdir(path);
	rmdir(dir);
}
static void security(void)
{
	CFFileSecurityRef s = CFFileSecurityCreate(NULL);
	uid_t u = 0;
	mode_t m = 0;
	acl_t acl = NULL, list;
	CFUUIDRef uuid = NULL, mine = CFUUIDCreateFromString(NULL, CFSTR("FFFFEEEE-DDDD-CCCC-BBBB-AAAA000001F5"));
	out("sec empty", "%d %d %d %d", CFFileSecurityGetOwner(s, &u), CFFileSecurityGetMode(s, &m), CFFileSecurityCopyAccessControlList(s, &acl), CFFileSecurityCopyOwnerUUID(s, &uuid));
	out("sec set", "%d %d", CFFileSecuritySetOwner(s, 501), CFFileSecuritySetMode(s, 0100755));
	int got = CFFileSecurityGetMode(s, &m);
	out("sec mode", "%d %o", got, m);
	out("sec uuid set", "%d %d", CFFileSecuritySetOwnerUUID(s, mine), CFFileSecuritySetGroupUUID(s, mine));
	got = CFFileSecurityCopyGroupUUID(s, &uuid);
	out("sec uuid", "%d %s", got, got ? cs(CFUUIDCreateString(NULL, uuid)) : "-");
	list = acl_init(1);
	out("sec acl set", "%d", CFFileSecuritySetAccessControlList(s, list));
	got = CFFileSecurityCopyAccessControlList(s, &acl);
	out("sec acl", "%d %d", got, got && acl != NULL);
	CFFileSecurityRef copy = CFFileSecurityCreateCopy(NULL, s);
	out("sec copy", "%d", CFEqual(copy, s));
	out("sec clear", "%d", CFFileSecurityClearProperties(s, kCFFileSecurityClearOwner | kCFFileSecurityClearAccessControlList | kCFFileSecurityClearOwnerUUID));
	out("sec cleared", "%d %d %d %d %d", CFFileSecurityGetOwner(s, &u), CFFileSecurityCopyAccessControlList(s, &acl), CFFileSecurityCopyOwnerUUID(s, &uuid),
	    CFFileSecurityGetMode(s, &m), CFEqual(copy, s));
}
static void policyKeys(const char *key, CFDictionaryRef d)
{
	long n = d ? CFDictionaryGetCount(d) : -1, i;
	const void **keys = malloc((n > 0 ? n : 1) * sizeof *keys);
	unsigned long sum = 0;
	if (n > 0) CFDictionaryGetKeysAndValues(d, keys, NULL);
	for (i = 0; i < n; i++) if (CFGetTypeID(keys[i]) == CFStringGetTypeID()) {
		char b[512];
		CFStringGetCString(keys[i], b, sizeof b, kCFStringEncodingUTF8);
		unsigned long h = 5381;
		for (char *p = b; *p; p++) h = h * 33 + (unsigned char)*p;
		long v = 0;
		CFTypeRef x = CFDictionaryGetValue(d, keys[i]);
		if (CFGetTypeID(x) == CFNumberGetTypeID()) CFNumberGetValue(x, kCFNumberLongType, &v);
		else if (CFGetTypeID(x) == CFDictionaryGetTypeID()) v = 1000 + CFDictionaryGetCount(x);
		sum += h * (v + 1);
	}
	out(key, "%ld entries, sum %lx", n, sum);
}
static void predicate(void)
{
	const void **data = _CFPredicatePolicyData();
	for (int i = 0; i < 7; i++) {
		char key[32];
		snprintf(key, sizeof key, "policy table %d", i);
		policyKeys(key, data[i]);
	}
	policyKeys("policy classes", _CFPredicatePolicyRestrictedClasses());
	policyKeys("policy selectors", _CFPredicatePolicyRestrictedSelectors());
	out("policy flags", "%llx", _CFPredicatePolicyData_getFlags());
	_CFPredicatePolicyData_setFlags(9);
	out("policy flags set", "%llx", _CFPredicatePolicyData_getFlags());
}
static Boolean provide(CFStringRef provider, CFStringRef message, CFStringRef pasteboard, CFStringRef data, Boolean activate, CFStringRef *error)
{
	out("provider called", "%s %s %s %s %d", cs(provider), cs(message), cs(pasteboard), cs(data), activate);
	if (CFEqual(message, CFSTR("fail"))) { *error = CFSTR("it failed"); return false; }
	return true;
}
static void services(void)
{
	CFStringRef error = CFSTR("unset");
	out("perform nobody", "%d %s", CFServiceControllerPerformService(CFSTR("org.pearos.nobody"), CFSTR("p"), CFSTR("m"), NULL, NULL, true, false, &error, 2, 2), cs(error));
	CFServiceControllerRegisterProvider(CFSTR("mine"), provide);
	/* the program's own port is "<process name>.ServiceProvider" */
	Boolean ok = CFServiceControllerPerformService(CFSTR("spi3"), CFSTR("mine"), CFSTR("work"), CFSTR("board"), CFSTR("data"), true, true, &error, 5, 5);
	out("perform", "%d %s", ok, cs(error));
	ok = CFServiceControllerPerformService(CFSTR("spi3"), CFSTR("mine"), CFSTR("fail"), NULL, NULL, true, false, &error, 5, 5);
	out("perform error", "%d %s", ok, cs(error));
	ok = CFServiceControllerPerformService(CFSTR("spi3"), CFSTR("other"), CFSTR("m"), NULL, NULL, true, false, &error, 5, 5);
	out("perform no provider", "%d %s", ok, cs(error));
}
static void web(void)
{
	Boolean chosen = 9;
	CFDictionaryRef before = _CFWebServicesCopyProviderInfo(CFSTR("NSWebServicesProviderMap"), &chosen);
	if (before && chosen) { out("web", "left alone: the user has chosen a provider"); return; }
	CFStringRef k = CFSTR("NSProviderIdentifier"), v = CFSTR("org.pearos.maps");
	CFDictionaryRef mine = CFDictionaryCreate(NULL, (const void **)&k, (const void **)&v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	_CFWebServicesSetProviderInfo(CFSTR("NSWebServicesProviderMap"), mine, true);
	CFDictionaryRef now = _CFWebServicesCopyProviderInfo(CFSTR("NSWebServicesProviderMap"), &chosen);
	out("web set", "%d equal %d", chosen, now && CFEqual(now, mine));
	_CFWebServicesSetProviderInfo(CFSTR("NSWebServicesProviderMap"), NULL, true);
	now = _CFWebServicesCopyProviderInfo(CFSTR("NSWebServicesProviderMap"), &chosen);
	out("web removed", "%d %d", chosen, now && CFEqual(now, mine));
}
static void builder(void)
{
	id invocation = NULL, target = (id)CFSTR("target");
	id b = _NSMessageBuilder(target, &invocation);
	out("builder class", "%s", object_getClassName(b));
	((void (*)(id, SEL, long))objc_msgSend)(b, sel_registerName("characterAtIndex:"), 3);
	out("builder stored", "%d", invocation != NULL);
	if (invocation) {
		id t = ((id (*)(id, SEL))objc_msgSend)(invocation, sel_registerName("target"));
		SEL s = ((SEL (*)(id, SEL))objc_msgSend)(invocation, sel_registerName("selector"));
		out("builder invocation", "%d %s", t == target, sel_getName(s));
	}
	Class c = objc_allocateClassPair(objc_getClass("NSObject"), "PearForwards", 0);
	objc_registerClassPair(c);
	out("forwarding", "%d", class_getMethodImplementation(c, sel_registerName("pearNotThere")) == (IMP)_CF_forwarding_prep_0);
}
static void volumes(void)
{
	CFTypeRef (*create)(CFAllocatorRef, unsigned long, unsigned long, void *) = dlsym(RTLD_DEFAULT, "_CFVolumeObserverCreate");
	void (*invalidate)(CFTypeRef, void (^)(void)) = dlsym(RTLD_DEFAULT, "_CFVolumeObserverInvalidateWithCompletionHandler");
	__block int mounted = 0, done = 0, others = 0, root = 0;
	CFTypeRef o = create(NULL, 0x3f, 1, ^(void *disk, unsigned long event, CFURLRef url, CFStringRef name) {
		if (event == 1) { mounted++; if (url && CFEqual(CFURLCopyFileSystemPath(url, kCFURLPOSIXPathStyle), CFSTR("/"))) root = 1; }
		else if (event == 0x20) done++;
		else others++;
	});
	out("volumes", "created %d", o != NULL);
	for (int i = 0; i < 100 && !done; i++) usleep(20000);
	usleep(300000);
	out("volumes present", "initial %d root %d some %d others %d", done, root, mounted > 0, others);
	__block int ended = 0;
	invalidate(o, ^{ ended = 1; });
	for (int i = 0; i < 100 && !ended; i++) usleep(20000);
	out("volumes invalidated", "%d", ended);
}
static void speech(void)
{
	CFStringRef s = CFSTR("The quick fox jumps");
	CFStringTokenizerRef t = CFStringTokenizerCreate(NULL, s, CFRangeMake(0, CFStringGetLength(s)), kCFStringTokenizerUnitWord, NULL);
	while (CFStringTokenizerAdvanceToNextToken(t)) out("speech", "%ld", _CFStringTokenizerGetCurrentTokenPartOfSpeech(t));
}
static const char *rights(mach_port_t p)
{
	static char b[64];
	mach_port_type_t type = 0;
	if (mach_port_type(mach_task_self(), p, &type)) return "none";
	snprintf(b, sizeof b, "send %d receive %d", (type & MACH_PORT_TYPE_SEND) != 0, (type & MACH_PORT_TYPE_RECEIVE) != 0);
	return b;
}
static void ports(void)
{
	mach_port_t p;
	for (int v = 1; v < 4; v++) {
		mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &p);
		mach_port_insert_right(mach_task_self(), p, p, MACH_MSG_TYPE_MAKE_SEND);
		_cfmp_record_nsmachport_is_interested(NULL, p);
		_cfmp_record_nsmachport_deallocation(NULL, p, v & 1, (v >> 1) & 1);
		out("port", "%d %s", v, rights(p));
	}
}
static void urls(void)
{
	CFRange r[13] = {{0, 0}};
	_CFURLCreateWithRangesAndFlags(CFSTR("https://example.org/a?b#c"), r, 0, 0, NULL);	/* Apple trusts the ranges, ours parses again */
	/* _CFURLCreateByResolvingAliasFile is CoreServicesInternal's, which asks CoreFoundation for resource values: ours has them only from
	 * NSURL (Foundation), so it is not called here */
}

int main(void)
{
	start();
	bidi();
	statistical();
	utexts();
	bplist();
	bundles();
	security();
	predicate();
	builder();
	ports();
	urls();
	speech();
	services();
	volumes();
	web();
	return 0;
}
