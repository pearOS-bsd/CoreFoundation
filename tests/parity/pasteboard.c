/* SPDX-License-Identifier: BSD-2-Clause */
/* CFPasteboard (private interface of CoreFoundation, the client of pboard): every call Foundation, AppKit and HIServices import, once with Apple's
 * CoreFoundation and once with ours, against the same pboard.  Signatures from the call sites in AppKit and the code of CoreFoundation (macOS 26.7.2).
 * Random numbers (change counts) are printed only as relations.  A second process is this program run again ("read NAME", "write NAME", ...). */
#include "t.h"
#include <Block.h>
#include <spawn.h>
#include <sys/wait.h>

typedef struct __CFPasteboard *CFPasteboardRef;
typedef struct { int err; long gen; long value; } R;		/* what the getters return (through a hidden pointer) */
typedef struct { int err; long gen; CFTypeRef value; long flags; } RData;
typedef struct { int err; long gen; CFArrayRef items, flavors; } RAll;
typedef struct { void *info; Boolean (*fn)(void *info, CFPasteboardRef pb, long gen, long item, CFStringRef flavor); } PromiseKeeper;

extern CFTypeID CFPasteboardGetTypeID(void);
extern CFPasteboardRef CFPasteboardCreate(CFAllocatorRef, CFStringRef name);
extern CFPasteboardRef CFPasteboardCreateUnique(void);
extern CFStringRef CFPasteboardCopyName(CFPasteboardRef);
extern long CFPasteboardGetGenerationCount(CFPasteboardRef);
extern long CFPasteboardGetChangeCount(CFPasteboardRef);
extern int CFPasteboardBeginGeneration(CFPasteboardRef);
extern int CFPasteboardSetData(CFPasteboardRef, long gen, long item, CFStringRef flavor, CFDataRef data, long flags);
extern R CFPasteboardGetItemCount(CFPasteboardRef, long gen);
extern R CFPasteboardGetItemAtIndex(CFPasteboardRef, long gen, long index);
extern R CFPasteboardGetFlavorCount(CFPasteboardRef, long gen, long item);
extern R CFPasteboardCopyFlavorsForItem(CFPasteboardRef, long gen, long item);
extern RAll CFPasteboardCopyItemsAndFlavors(CFPasteboardRef, long gen);
extern R CFPasteboardIsDataPromised(CFPasteboardRef, long gen, long item, CFStringRef flavor);
extern RData CFPasteboardCopyData(CFPasteboardRef, long gen, long item, CFStringRef flavor);
extern R CFPasteboardGetDataFlags(CFPasteboardRef, long gen, long item, CFStringRef flavor);
extern R CFPasteboardSetDataFlags(CFPasteboardRef, long gen, long item, CFStringRef flavor, long flags);
/* new in macOS 26: looked up, so that the program also builds with the older SDK of the CI machines */
static R (*CFPasteboardGetIsExcludedFromHistory)(CFPasteboardRef, long gen);
static int (*CFPasteboardSetIsExcludedFromHistory)(CFPasteboardRef, long gen, Boolean);
static R (*CFPasteboardCopySourceSigningIdentifier)(CFPasteboardRef, long gen);
static R missingR(CFPasteboardRef pb, long gen) { return (R){-999, 0, 0}; }
static int missingSet(CFPasteboardRef pb, long gen, Boolean on) { return -999; }
extern int CFPasteboardSetExpirationDate(CFPasteboardRef, long gen, CFDateRef);
extern int CFPasteboardMakeGenerationLocalOnly(CFPasteboardRef, long gen);
extern CFStringRef CFPasteboardCreateStringFromData(CFAllocatorRef, CFDataRef);
extern CFDataRef CFPasteboardCreateDataForString(CFAllocatorRef, CFStringRef);
extern int CFPasteboardApplyFunction(CFPasteboardRef, long gen, void (*)(const void *, void *), void *ctx);
extern int CFPasteboardEnumeratePasteboardUsingBlock(CFPasteboardRef, long gen, void (^)(long, long, CFStringRef, CFDataRef, long, Boolean *));
extern int CFPasteboardPromiseData(CFPasteboardRef, long gen, long item, CFStringRef flavor, PromiseKeeper *);
extern int CFPasteboardPromiseDataUsingBlock(CFPasteboardRef, long gen, long item, CFStringRef flavor, Boolean (^)(CFPasteboardRef, long, long, CFStringRef));
extern int CFPasteboardPromiseDataUsingAsyncBlock(CFPasteboardRef, long gen, long item, CFStringRef flavor,
		void (^)(CFPasteboardRef, long, long, CFStringRef, int, void (^)(Boolean)));
extern int CFPasteboardResolvePromisedData(CFPasteboardRef, long gen);
extern int CFPasteboardSetPasteVerificationToken(CFPasteboardRef, CFDataRef);
extern int CFPasteboardSetTelemetry(CFPasteboardRef, CFDataRef);
extern void CFPasteboardAddUserPasteAuthToken(CFPasteboardRef, void *, CFDataRef);
extern int CFPasteboardSetPasteboardValidationCallbacks(CFPasteboardRef, void *, void *, void *, void *);
extern void CFPasteboardResolveAllPromisedData(void);
extern void CFPasteboardBeginDragAndDrop(void);
extern void CFPasteboardEndDragAndDrop(void);
extern void CFPasteboardEnableBatching(CFPasteboardRef);
extern void CFPasteboardFlushEntries(CFPasteboardRef);
extern void _CFPasteboardInvalidateCache(CFPasteboardRef);
extern int CFPasteboardSetPasteLocation(CFPasteboardRef, long gen, long index, CFURLRef, long flags);
extern int CFPasteboardSetPasteFileType(CFPasteboardRef, long gen, long index, CFStringRef);
extern int CFPasteboardRestrictSandboxExtensionAccess(CFPasteboardRef, long gen);
extern int CFPasteboardAllowSandboxExtensionAccessForPID(CFPasteboardRef, long gen, int pid);

extern char **environ;
static const char *self;
#define PLAIN CFSTR("public.utf8-plain-text")
#define RAW CFSTR("com.pearos.test.raw")

static CFDataRef data(const char *s) { return CFDataCreate(NULL, (const UInt8 *)s, strlen(s)); }
static const char *ds(CFDataRef d)
{
	static char b[512];
	long n = d ? CFDataGetLength(d) : 0;
	if (!d) return "(null)";
	if (n > 200) { snprintf(b, sizeof b, "%ld bytes, first %02x last %02x", n, CFDataGetBytePtr(d)[0], CFDataGetBytePtr(d)[n - 1]); return b; }
	snprintf(b, sizeof b, "%.*s", (int)n, CFDataGetBytePtr(d));
	return b;
}
static const char *list(CFArrayRef a)
{
	static char b[1024];
	if (!a) return "(null)";
	b[0] = 0;
	for (long i = 0; i < CFArrayGetCount(a); i++) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s", i ? "," : "", cs(CFArrayGetValueAtIndex(a, i)));
	return b;
}
static void rn(const char *key, R r) { out(key, "err %d gen %ld value %ld", r.err, r.gen, r.value); }
static void flavors(const char *key, R r)
{
	out(key, "err %d gen %ld flavors %s", r.err, r.gen, r.err ? "-" : list((CFArrayRef)r.value));
	if (!r.err && r.value) CFRelease((CFTypeRef)r.value);
}
static void get(const char *key, CFPasteboardRef pb, long gen, long item, CFStringRef flavor)
{
	RData r = CFPasteboardCopyData(pb, gen, item, flavor);
	out(key, "err %d gen %ld data %s flags %lx", r.err, r.gen, ds(r.value), r.err ? 0 : r.flags);
	if (r.value) CFRelease(r.value);
}
static void dump(const char *key, CFPasteboardRef pb)
{
	char k[128];
	R n = CFPasteboardGetItemCount(pb, -1);
	out(key, "generation %ld items err %d count %ld", CFPasteboardGetGenerationCount(pb), n.err, n.value);
	for (long i = 1; !n.err && i <= n.value; i++) {
		R item = CFPasteboardGetItemAtIndex(pb, -1, i);
		snprintf(k, sizeof k, "%s item %ld", key, i);
		out(k, "err %d id %ld flavors %ld", item.err, item.value, CFPasteboardGetFlavorCount(pb, -1, item.value).value);
		R f = CFPasteboardCopyFlavorsForItem(pb, -1, item.value);
		for (long j = 0; !f.err && j < CFArrayGetCount((CFArrayRef)f.value); j++) {
			CFStringRef fl = CFArrayGetValueAtIndex((CFArrayRef)f.value, j);
			snprintf(k, sizeof k, "%s item %ld %s", key, i, cs(fl));
			get(k, pb, -1, item.value, fl);
		}
		if (!f.err) CFRelease((CFTypeRef)f.value);
	}
}
static void spin(double seconds) { CFRunLoopRunInMode(kCFRunLoopDefaultMode, seconds, false); }

/* run this program again while the run loop of this one turns (it may have to answer the daemon for a promise) */
static void child(const char *mode, CFPasteboardRef pb)
{
	char name[256];
	CFStringRef n = CFPasteboardCopyName(pb);
	CFStringGetCString(n, name, sizeof name, kCFStringEncodingUTF8);
	CFRelease(n);
	char *argv[] = {(char *)self, (char *)mode, name, NULL};
	pid_t pid;
	int status = -1;
	fflush(stdout);
	if (posix_spawn(&pid, self, NULL, NULL, argv, environ)) { out("spawn", "failed"); return; }
	for (int i = 0; i < 600 && waitpid(pid, &status, WNOHANG) == 0; i++) spin(0.02);
	if (status) out("child", "%s status %d", mode, status);
}

static void context(const void *k, void *ctx) { (void)k, (void)ctx; }
static void apply(const void *entry, void *ctx)
{
	/* what a function of CFPasteboardApplyFunction is given: {generation, item, flavor, flags, bytes, length, ...} */
	const struct { long gen; long item; CFStringRef flavor; const UInt8 *bytes; long length; long flags; } *e = entry;
	(void)ctx;
	out("apply entry", "gen %ld item %ld %s flags %lx length %ld '%.*s'", e->gen, e->item, cs(e->flavor), e->flags, e->length, e->length > 0 ? (int)e->length : 0, e->bytes);
}

static int calls;
static Boolean keeper(void *info, CFPasteboardRef pb, long gen, long item, CFStringRef flavor)
{
	calls++;
	out("keeper function", "info %s gen %ld item %ld %s", (char *)info, gen, item, cs(flavor));
	CFDataRef d = data("from the function");
	int e = CFPasteboardSetData(pb, gen, item, flavor, d, 0);
	out("keeper function set", "%d", e);
	CFRelease(d);
	return true;
}

static void lazy_blocks(CFPasteboardRef pb, long gen)
{
	static PromiseKeeper k = {"the info", keeper};
	out("promise function", "%d", CFPasteboardPromiseData(pb, gen, 1, CFSTR("com.pearos.test.lazy-function"), &k));
	out("promise block", "%d", CFPasteboardPromiseDataUsingBlock(pb, gen, 1, CFSTR("com.pearos.test.lazy-block"),
		^Boolean(CFPasteboardRef p, long g, long item, CFStringRef flavor) {
			calls++;
			out("keeper block", "same pasteboard %d gen %ld item %ld %s", p == pb, g, item, cs(flavor));
			CFDataRef d = data("from the block");
			out("keeper block set", "%d", CFPasteboardSetData(p, g, item, flavor, d, 0));
			CFRelease(d);
			return true;
		}));
	out("promise async block", "%d", CFPasteboardPromiseDataUsingAsyncBlock(pb, gen, 1, CFSTR("com.pearos.test.lazy-async"),
		^(CFPasteboardRef p, long g, long item, CFStringRef flavor, int x, void (^done)(Boolean)) {
			calls++;
			out("keeper async", "same pasteboard %d gen %ld item %ld %s x %d", p == pb, g, item, cs(flavor), x);
			CFDataRef d = data("from the async block");
			out("keeper async set", "%d", CFPasteboardSetData(p, g, item, flavor, d, 0));
			CFRelease(d);
			done(true);
		}));
}

static int child_main(const char *mode, CFPasteboardRef pb)
{
	if (!strcmp(mode, "read")) {
		dump("child", pb);
	} else if (!strcmp(mode, "read-lazy")) {
		out("child lazy promised", "%ld", CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.lazy-function")).value & 0xff);
		get("child lazy function", pb, -1, 1, CFSTR("com.pearos.test.lazy-function"));
		get("child lazy function again", pb, -1, 1, CFSTR("com.pearos.test.lazy-function"));
		get("child lazy block", pb, -1, 1, CFSTR("com.pearos.test.lazy-block"));
		get("child lazy async", pb, -1, 1, CFSTR("com.pearos.test.lazy-async"));
		out("child lazy promised after", "%ld", CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.lazy-function")).value & 0xff);
	} else if (!strcmp(mode, "write")) {
		out("child set without begin", "%d", CFPasteboardSetData(pb, CFPasteboardGetGenerationCount(pb), 1, PLAIN, data("intruder"), 0));
		out("child begin", "%d", CFPasteboardBeginGeneration(pb));
		out("child set", "%d", CFPasteboardSetData(pb, CFPasteboardGetGenerationCount(pb), 7, PLAIN, data("written by the child"), 0));
		out("child generation", "%ld", CFPasteboardGetGenerationCount(pb));
		spin(0.3);
	}
	return 0;
}

int main(int argc, char **argv)
{
	start();
	alarm(120);
	self = argv[0];
	CFPasteboardGetIsExcludedFromHistory = dlsym(RTLD_DEFAULT, "CFPasteboardGetIsExcludedFromHistory") ?: (void *)missingR;
	CFPasteboardSetIsExcludedFromHistory = dlsym(RTLD_DEFAULT, "CFPasteboardSetIsExcludedFromHistory") ?: (void *)missingSet;
	CFPasteboardCopySourceSigningIdentifier = dlsym(RTLD_DEFAULT, "CFPasteboardCopySourceSigningIdentifier") ?: (void *)missingR;
	if (argc == 3) {
		CFStringRef n = CFStringCreateWithCString(NULL, argv[2], kCFStringEncodingUTF8);
		CFPasteboardRef pb = CFPasteboardCreate(NULL, n);
		if (!pb) { out("child", "no pasteboard"); return 1; }
		return child_main(argv[1], pb);
	}

	CFStringRef name = CFStringCreateWithFormat(NULL, NULL, CFSTR("com.pearos.cfp.%d"), getpid());
	CFPasteboardRef pb = CFPasteboardCreate(NULL, name);
	out("create", "%s", pb ? "ok" : "null");
	if (!pb) return 1;
	out("type id", "%d", CFGetTypeID(pb) == CFPasteboardGetTypeID());
	CFStringRef back = CFPasteboardCopyName(pb);
	out("name", "%d", CFEqual(back, name));
	CFPasteboardRef again = CFPasteboardCreate(NULL, name);
	out("create again", "same object %d equal %d", again == pb, CFEqual(again, pb));
	CFRelease(again);

	long c0 = CFPasteboardGetChangeCount(pb);
	out("fresh", "generation %ld change nonzero %d stable %d", CFPasteboardGetGenerationCount(pb), c0 != 0, c0 == CFPasteboardGetChangeCount(pb));
	dump("fresh", pb);
	out("set before begin", "%d", CFPasteboardSetData(pb, 0, 1, PLAIN, data("x"), 0));

	out("begin", "%d", CFPasteboardBeginGeneration(pb));
	long gen = CFPasteboardGetGenerationCount(pb), c1 = CFPasteboardGetChangeCount(pb);
	out("after begin", "generation %ld change differs %d", gen, c1 != c0);
	out("set", "%d", CFPasteboardSetData(pb, gen, 1, PLAIN, data("hello"), 0));
	out("set raw", "%d", CFPasteboardSetData(pb, gen, 1, RAW, data("raw bytes"), 0));
	out("set item 2", "%d", CFPasteboardSetData(pb, gen, 2, PLAIN, data("second item"), 0));
	out("set again", "%d", CFPasteboardSetData(pb, gen, 1, RAW, data("raw again"), 0));
	out("set stale", "%d", CFPasteboardSetData(pb, gen - 1, 1, RAW, data("stale"), 0));
	out("set future", "%d", CFPasteboardSetData(pb, gen + 1, 1, RAW, data("future"), 0));
	out("set current", "%d", CFPasteboardSetData(pb, -1, 1, RAW, data("minus one"), 0));
	out("set null", "%d", CFPasteboardSetData(pb, gen, 1, RAW, NULL, 0));
	out("set plist url", "%d", CFPasteboardSetData(pb, gen, 3, CFSTR("public.url"), data("bplist00 not really a url, forty-two byte"), 0));
	out("set empty", "%d", CFPasteboardSetData(pb, gen, 3, CFSTR("com.pearos.test.empty"), data(""), 0));
	UInt8 *big = calloc(1, 1 << 20);
	big[0] = 0x11, big[(1 << 20) - 1] = 0x22;
	out("set big", "%d", CFPasteboardSetData(pb, gen, 3, CFSTR("com.pearos.test.big"), CFDataCreate(NULL, big, 1 << 20), 0));
	out("change after set", "moved %d", CFPasteboardGetChangeCount(pb) != c1);
	dump("own", pb);
	child("read", pb);

	get("get current gen", pb, gen, 1, PLAIN);
	get("get wrong gen", pb, gen + 3, 1, PLAIN);
	get("get old gen", pb, gen - 1, 1, PLAIN);
	get("get no flavor", pb, -1, 1, CFSTR("com.pearos.test.none"));
	get("get no item", pb, -1, 9, PLAIN);
	rn("count wrong gen", CFPasteboardGetItemCount(pb, gen + 3));
	rn("index 0", CFPasteboardGetItemAtIndex(pb, -1, 0));
	rn("index 9", CFPasteboardGetItemAtIndex(pb, -1, 9));
	rn("index wrong gen", CFPasteboardGetItemAtIndex(pb, gen + 3, 1));
	rn("flavor count no item", CFPasteboardGetFlavorCount(pb, -1, 9));
	rn("flavor count wrong gen", CFPasteboardGetFlavorCount(pb, gen + 3, 1));
	flavors("flavors no item", CFPasteboardCopyFlavorsForItem(pb, -1, 9));
	flavors("flavors wrong gen", CFPasteboardCopyFlavorsForItem(pb, gen + 3, 1));
	RAll all = CFPasteboardCopyItemsAndFlavors(pb, -1);
	out("items and flavors", "err %d gen %ld", all.err, all.gen);
	for (long i = 0; !all.err && all.items && i < CFArrayGetCount(all.items); i++)
		out("items and flavors entry", "item %ld %s", (long)CFArrayGetValueAtIndex(all.items, i), cs(CFArrayGetValueAtIndex(all.flavors, i)));
	out("items and flavors wrong gen", "err %d", CFPasteboardCopyItemsAndFlavors(pb, gen + 3).err);
	rn("promised plain", (R){CFPasteboardIsDataPromised(pb, -1, 1, PLAIN).err, 0, CFPasteboardIsDataPromised(pb, -1, 1, PLAIN).value & 0xff});
	out("promised none", "err %d", CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.none")).err);
	R flags = CFPasteboardGetDataFlags(pb, -1, 1, PLAIN);
	out("data flags", "err %d value %lx", flags.err, flags.err ? 0 : flags.value);
	out("set data flags, current", "err %d", CFPasteboardSetDataFlags(pb, -1, 1, PLAIN, 0x100).err);
	long c2 = CFPasteboardGetChangeCount(pb);
	out("set data flags", "err %d", CFPasteboardSetDataFlags(pb, gen, 1, PLAIN, 0x100).err);
	out("set data flags change", "differs %d", CFPasteboardGetChangeCount(pb) != c2);
	flags = CFPasteboardGetDataFlags(pb, gen, 1, PLAIN);
	out("data flags after", "err %d value %lx", flags.err, flags.err ? 0 : flags.value);
	out("set data flags no flavor", "err %d", CFPasteboardSetDataFlags(pb, gen, 1, CFSTR("com.pearos.test.none"), 0x100).err);
	out("set data flags wrong gen", "err %d", CFPasteboardSetDataFlags(pb, gen + 3, 1, PLAIN, 0x100).err);
	out("get data flags no flavor", "err %d", CFPasteboardGetDataFlags(pb, -1, 1, CFSTR("com.pearos.test.none")).err);
	R ex = CFPasteboardGetIsExcludedFromHistory(pb, -1);
	out("excluded, current", "err %d", ex.err);
	ex = CFPasteboardGetIsExcludedFromHistory(pb, gen);
	out("excluded", "err %d value %ld", ex.err, ex.value & 0xff);
	ex = CFPasteboardGetIsExcludedFromHistory(pb, gen + 3);
	out("excluded wrong gen", "err %d", ex.err);
	R sid = CFPasteboardCopySourceSigningIdentifier(pb, gen);
	out("source identifier", "err %d value %s", sid.err, sid.value ? "set" : "null");
	out("restrict sandbox", "%d", CFPasteboardRestrictSandboxExtensionAccess(pb, gen));
	out("allow pid", "%d", CFPasteboardAllowSandboxExtensionAccessForPID(pb, gen, getpid()));
	out("apply", "%d", CFPasteboardApplyFunction(pb, -1, apply, (void *)context));
	out("enumerate", "%d", CFPasteboardEnumeratePasteboardUsingBlock(pb, -1, ^(long g, long item, CFStringRef fl, CFDataRef d, long f, Boolean *stop) {
		out("enumerate entry", "gen %ld item %ld %s %s flags %lx", g, item, cs(fl), ds(d), f);
		if (item == 2) *stop = true;
	}));
	out("apply wrong gen", "%d", CFPasteboardApplyFunction(pb, gen + 3, apply, NULL));
	out("restrict sandbox, current", "%d", CFPasteboardRestrictSandboxExtensionAccess(pb, -1));
	out("restrict sandbox wrong gen", "%d", CFPasteboardRestrictSandboxExtensionAccess(pb, gen + 3));
	out("allow pid, current", "%d", CFPasteboardAllowSandboxExtensionAccessForPID(pb, -1, getpid()));
	CFPasteboardBeginDragAndDrop();
	CFPasteboardEndDragAndDrop();

	/* strings */
	CFStringRef s = CFSTR("caf\u00e9 \u00fc");
	CFDataRef enc = CFPasteboardCreateDataForString(NULL, s);
	outhex("data for string", enc);
	out("string from data", "%d", CFEqual(CFPasteboardCreateStringFromData(NULL, enc), s));
	outhex("data for empty", CFPasteboardCreateDataForString(NULL, CFSTR("")));
	out("string from empty", "'%s'", cs(CFPasteboardCreateStringFromData(NULL, data(""))));
	out("data for null", "%d", CFPasteboardCreateDataForString(NULL, NULL) == NULL);
	out("string from null", "%d", CFPasteboardCreateStringFromData(NULL, NULL) == NULL);
	out("string from bad utf-8", "%s", cs(CFPasteboardCreateStringFromData(NULL, data("\xff\xfe\xfd"))));
	CFPasteboardRef u1 = CFPasteboardCreateUnique(), u2 = CFPasteboardCreateUnique();
	CFStringRef un = CFPasteboardCopyName(u1);
	out("unique", "prefix %d differ %d", CFStringHasPrefix(un, CFSTR("CFPasteboardUnique-")), !CFEqual(un, CFPasteboardCopyName(u2)));

	/* promises, resolved in this process */
	CFPasteboardBeginGeneration(pb);
	gen = CFPasteboardGetGenerationCount(pb);
	lazy_blocks(pb, gen);
	out("lazy flavors", "%s", list((CFArrayRef)CFPasteboardCopyFlavorsForItem(pb, -1, 1).value));
	out("lazy promised", "%ld %ld %ld", CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.lazy-function")).value & 0xff,
		CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.lazy-block")).value & 0xff,
		CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.lazy-async")).value & 0xff);
	out("keeper calls before", "%d", calls);
	get("own lazy function", pb, -1, 1, CFSTR("com.pearos.test.lazy-function"));
	get("own lazy block", pb, -1, 1, CFSTR("com.pearos.test.lazy-block"));
	get("own lazy async", pb, -1, 1, CFSTR("com.pearos.test.lazy-async"));
	out("keeper calls after", "%d", calls);
	get("own lazy function again", pb, -1, 1, CFSTR("com.pearos.test.lazy-function"));
	out("keeper calls again", "%d", calls);
	out("lazy promised after", "%ld", CFPasteboardIsDataPromised(pb, -1, 1, CFSTR("com.pearos.test.lazy-function")).value & 0xff);

	/* promises, asked for by another process */
	calls = 0;
	CFPasteboardBeginGeneration(pb);
	lazy_blocks(pb, CFPasteboardGetGenerationCount(pb));
	spin(0.5);
	child("read-lazy", pb);
	out("keeper calls for the child", "%d", calls);

	/* everything promised is resolved at once */
	calls = 0;
	CFPasteboardBeginGeneration(pb);
	gen = CFPasteboardGetGenerationCount(pb);
	lazy_blocks(pb, gen);
	out("resolve", "%d", CFPasteboardResolvePromisedData(pb, gen));
	out("keeper calls resolve", "%d", calls);
	out("resolve wrong gen", "%d", CFPasteboardResolvePromisedData(pb, gen + 5));
	out("resolve again, nothing left", "%d", CFPasteboardResolvePromisedData(pb, gen));
	calls = 0;
	CFPasteboardBeginGeneration(pb);
	lazy_blocks(pb, CFPasteboardGetGenerationCount(pb));
	CFPasteboardResolveAllPromisedData();
	out("keeper calls resolve all", "%d", calls);
	child("read", pb);

	/* what the receiver of a promised file records */
	CFPasteboardBeginGeneration(pb);
	gen = CFPasteboardGetGenerationCount(pb);
	CFPasteboardSetData(pb, gen, 5, PLAIN, data("a file"), 0);
	out("paste location", "%d", CFPasteboardSetPasteLocation(pb, -1, 1, CFURLCreateWithString(NULL, CFSTR("file:///tmp/"), NULL), 0));
	out("paste file type", "%d", CFPasteboardSetPasteFileType(pb, -1, 1, CFSTR("public.text")));
	out("paste location no item", "%d", CFPasteboardSetPasteLocation(pb, -1, 4, CFURLCreateWithString(NULL, CFSTR("file:///tmp/"), NULL), 0));
	out("paste file type wrong gen", "%d", CFPasteboardSetPasteFileType(pb, gen + 3, 1, CFSTR("public.text")));
	out("paste location not a file", "%d", CFPasteboardSetPasteLocation(pb, -1, 1, CFURLCreateWithString(NULL, CFSTR("http://example.com/a"), NULL), 0));
	dump("paste", pb);
	child("read", pb);

	/* another process takes the pasteboard */
	CFPasteboardBeginGeneration(pb);
	gen = CFPasteboardGetGenerationCount(pb);
	CFPasteboardSetData(pb, gen, 1, PLAIN, data("mine"), 0);
	long before = CFPasteboardGetChangeCount(pb);
	child("write", pb);
	spin(0.3);
	out("after child", "generation +%ld change differs %d", CFPasteboardGetGenerationCount(pb) - gen, CFPasteboardGetChangeCount(pb) != before);
	dump("after child", pb);
	out("set after child, old gen", "%d", CFPasteboardSetData(pb, gen, 1, PLAIN, data("late"), 0));
	out("set after child, new gen", "%d", CFPasteboardSetData(pb, gen + 1, 1, PLAIN, data("not the owner"), 0));

	/* batching: entries stay here until they are flushed */
	CFPasteboardBeginGeneration(pb);
	gen = CFPasteboardGetGenerationCount(pb);
	CFPasteboardEnableBatching(pb);
	out("batched set", "%d", CFPasteboardSetData(pb, gen, 1, PLAIN, data("batched"), 0));
	get("batched own", pb, -1, 1, PLAIN);
	child("read", pb);
	CFPasteboardFlushEntries(pb);
	_CFPasteboardInvalidateCache(pb);
	get("after flush", pb, -1, 1, PLAIN);
	child("read", pb);

	/* requests only an entitled program may make: last, the server drops the connection of one that is not */
	out("local only, current", "%d", CFPasteboardMakeGenerationLocalOnly(pb, -1));
	out("local only", "%d", CFPasteboardMakeGenerationLocalOnly(pb, CFPasteboardGetGenerationCount(pb)));
	spin(0.5);
	out("expiration", "%d", CFPasteboardSetExpirationDate(pb, CFPasteboardGetGenerationCount(pb), CFDateCreate(NULL, CFAbsoluteTimeGetCurrent() + 100)));
	spin(0.5);
	out("set excluded", "%d", CFPasteboardSetIsExcludedFromHistory(pb, CFPasteboardGetGenerationCount(pb), true));
	spin(0.5);
	out("generation after", "%ld", CFPasteboardGetGenerationCount(pb));
	out("begin after", "%d", CFPasteboardBeginGeneration(pb));
	out("set after", "%d", CFPasteboardSetData(pb, CFPasteboardGetGenerationCount(pb), 1, PLAIN, data("after"), 0));
	get("get after", pb, -1, 1, PLAIN);
	/* the calls that take the NULL CFPasteboardCreate answers when the server cannot be reached */
	out("telemetry of NULL", "%d", CFPasteboardSetTelemetry(NULL, NULL));
	out("token of NULL", "%d", CFPasteboardSetPasteVerificationToken(NULL, NULL));
	CFPasteboardAddUserPasteAuthToken(NULL, NULL, NULL);
	out("callbacks of NULL", "%d", CFPasteboardSetPasteboardValidationCallbacks(NULL, NULL, NULL, NULL, NULL));
	out("done", "1");
	return 0;
}
