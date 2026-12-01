/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Loads a CoreFoundation of ours by path and goes through its C API (strings, arrays, dictionaries, numbers, data, property lists).  No Apple header, and the
 * Mac's CoreFoundation is not linked.  Prints one line per check; exit status = number of failed checks (100: it did not load).
 *   cfcheck /path/to/CoreFoundation
 *   cfcheck --missing FILE      FILE: one symbol per line (llvm-nm -u of our build): prints those that no library of the system defines
 */
extern int printf(const char *, ...);
extern void *dlopen(const char *, int);
extern void *dlsym(void *, const char *);
extern const char *dlerror(void);
extern int strcmp(const char *, const char *);
extern int open(const char *, int, ...);
extern long read(int, void *, unsigned long);

typedef const void *Ref;
typedef long Index;
static void *lib;
static int failed;
#define F(ret, name, args) ret (*name) args = (ret (*) args)dlsym(lib, #name)
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) failed++; }

static int
missing(const char *file)
{
	static char buf[1 << 20];
	long n = 0, r;
	int fd = open(file, 0), count = 0, total = 0;
	if (fd < 0) return 100;
	while ((r = read(fd, buf + n, sizeof buf - 1 - n)) > 0) n += r;
	buf[n] = 0;
	/* what a program with these loaded can resolve (CoreFoundation of the Mac must not be among them) */
	dlopen("/usr/lib/libobjc.A.dylib", 2); dlopen("/usr/lib/libicucore.A.dylib", 2);
	for (char *p = buf, *e; *p; p = e) {
		for (e = p; *e && *e != '\n'; e++);
		if (*e) *e++ = 0;
		if (!*p) continue;
		total++;
		if (!dlsym((void *)-2 /* RTLD_DEFAULT */, *p == '_' ? p + 1 : p) && strcmp(p, "dyld_stub_binder")) { printf("%s\n", p); count++; }
	}
	printf("%d of %d not found\n", count, total);
	return 0;
}

int
main(int argc, char **argv)
{
	if (argc > 2 && !strcmp(argv[1], "--missing")) return missing(argv[2]);
	if (argc < 2 || !(lib = dlopen(argv[1], 2 /* RTLD_NOW */))) { printf("cannot load: %s\n", argc < 2 ? "no path" : dlerror()); return 100; }
	printf("loaded %s\n", argv[1]);
	F(Ref, CFStringCreateWithCString, (Ref, const char *, unsigned));
	F(Index, CFStringGetLength, (Ref));
	F(int, CFStringGetCString, (Ref, char *, Index, unsigned));
	F(int, CFEqual, (Ref, Ref));
	F(unsigned long, CFHash, (Ref));
	F(Ref, CFArrayCreateMutable, (Ref, Index, const void *));
	F(void, CFArrayAppendValue, (Ref, Ref));
	F(Index, CFArrayGetCount, (Ref));
	F(Ref, CFArrayGetValueAtIndex, (Ref, Index));
	F(Ref, CFDictionaryCreateMutable, (Ref, Index, const void *, const void *));
	F(void, CFDictionarySetValue, (Ref, Ref, Ref));
	F(Ref, CFDictionaryGetValue, (Ref, Ref));
	F(Ref, CFNumberCreate, (Ref, long, const void *));
	F(int, CFNumberGetValue, (Ref, long, void *));
	F(Ref, CFPropertyListCreateData, (Ref, Ref, long, unsigned long, Ref *));
	F(Ref, CFPropertyListCreateWithData, (Ref, Ref, unsigned long, long *, Ref *));
	F(Index, CFDataGetLength, (Ref));
	F(void, CFRelease, (Ref));
	const void *kArray = dlsym(lib, "kCFTypeArrayCallBacks"), *kKey = dlsym(lib, "kCFTypeDictionaryKeyCallBacks"), *kValue = dlsym(lib, "kCFTypeDictionaryValueCallBacks");
	check("the C entry points are there", CFStringCreateWithCString && CFArrayCreateMutable && CFDictionaryCreateMutable && CFNumberCreate && CFPropertyListCreateData && kArray && kKey && kValue);
	if (failed) return failed;

	Ref a = CFStringCreateWithCString(0, "pearOS", 0x08000100 /* UTF-8 */), b = CFStringCreateWithCString(0, "pearOS", 0x08000100);
	char buf[64] = "";
	check("string: length and bytes", a && CFStringGetLength(a) == 6 && CFStringGetCString(a, buf, sizeof buf, 0x08000100) && !strcmp(buf, "pearOS"));
	check("string: equal and same hash", b && CFEqual(a, b) && CFHash(a) == CFHash(b));
	long long v = 1234567890123LL, w = 0;
	Ref n = CFNumberCreate(0, 4 /* kCFNumberSInt64Type */, &v);
	check("number: 64-bit round trip", n && CFNumberGetValue(n, 4, &w) && w == v);
	Ref arr = CFArrayCreateMutable(0, 0, kArray);
	CFArrayAppendValue(arr, a); CFArrayAppendValue(arr, n);
	check("array: append and read", CFArrayGetCount(arr) == 2 && CFArrayGetValueAtIndex(arr, 1) == n);
	Ref d = CFDictionaryCreateMutable(0, 0, kKey, kValue);
	CFDictionarySetValue(d, a, arr);
	check("dictionary: lookup by an equal key", CFDictionaryGetValue(d, b) == arr);
	Ref data = CFPropertyListCreateData(0, d, 200 /* binary */, 0, 0);
	check("property list: written", data && CFDataGetLength(data) > 40);
	Ref back = data ? CFPropertyListCreateWithData(0, data, 0, 0, 0) : 0;
	check("property list: read back and equal", back && CFEqual(back, d));
	CFRelease(d); CFRelease(arr); CFRelease(a); CFRelease(b); CFRelease(n);
	check("release", 1);
	printf("%d failed\n", failed);
	return failed;
}
