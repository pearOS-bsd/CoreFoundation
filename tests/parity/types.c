/* SPDX-License-Identifier: BSD-2-Clause */
/* type identifiers, numbers, booleans, strings, hashes, descriptions */
#include "t.h"
int main(void)
{
	start();
	struct { const char *n; CFTypeID id; } ids[] = {
#define T(x) { #x, x##GetTypeID() }
		T(CFNull), T(CFAllocator), T(CFString), T(CFArray), T(CFDictionary), T(CFSet), T(CFBag), T(CFData), T(CFNumber), T(CFBoolean), T(CFDate),
		T(CFURL), T(CFUUID), T(CFError), T(CFLocale), T(CFTimeZone), T(CFCalendar), T(CFDateFormatter), T(CFNumberFormatter), T(CFBundle), T(CFRunLoop),
		T(CFRunLoopSource), T(CFRunLoopTimer), T(CFRunLoopObserver), T(CFCharacterSet), T(CFAttributedString), T(CFBinaryHeap), T(CFBitVector),
		T(CFTree), T(CFReadStream), T(CFWriteStream), T(CFMachPort), T(CFMessagePort), T(CFSocket), T(CFNotificationCenter),
	};
	for (unsigned i = 0; i < sizeof ids / sizeof *ids; i++) {
		CFStringRef d = CFCopyTypeIDDescription(ids[i].id);
		out(ids[i].n, "id %lu name %s", (unsigned long)ids[i].id, cs(d));
	}
	const char *texts[] = { "", "a", "pearOS", "com.apple.dock", "Hello, World", "\xc8\x99i \xc8\x9b" "ar\xc4\x83", "0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789" };
	for (unsigned i = 0; i < sizeof texts / sizeof *texts; i++) {
		CFStringRef s = CFStringCreateWithCString(NULL, texts[i], kCFStringEncodingUTF8);
		char k[32];
		snprintf(k, sizeof k, "string%u", i);
		out(k, "len %ld hash %lu", (long)CFStringGetLength(s), (unsigned long)CFHash(s));
		CFRelease(s);
	}
	long long ll[] = { 0, 1, -1, 127, 128, 65536, 1LL << 31, 1LL << 32, INT64_MAX, INT64_MIN };
	for (unsigned i = 0; i < sizeof ll / sizeof *ll; i++) {
		CFNumberRef n = CFNumberCreate(NULL, kCFNumberLongLongType, &ll[i]);
		char k[32];
		int small = 0;
		snprintf(k, sizeof k, "int%u", i);
		Boolean ok = CFNumberGetValue(n, kCFNumberSInt8Type, &small);
		out(k, "type %ld size %ld hash %lu sint8 %d/%d", (long)CFNumberGetType(n), (long)CFNumberGetByteSize(n), (unsigned long)CFHash(n), ok, (signed char)small);
		outo("int.desc", n);
		CFRelease(n);
	}
	double dd[] = { 0, -0.0, 1.5, 100, 1e100, 0.1, 1.0 / 0.0, 0.0 / 0.0 };
	for (unsigned i = 0; i < sizeof dd / sizeof *dd; i++) {
		CFNumberRef n = CFNumberCreate(NULL, kCFNumberDoubleType, &dd[i]);
		char k[32];
		int v = 7;
		snprintf(k, sizeof k, "double%u", i);
		Boolean ok = CFNumberGetValue(n, kCFNumberIntType, &v);
		out(k, "type %ld hash %lu int %d/%d float %d", (long)CFNumberGetType(n), (unsigned long)CFHash(n), ok, v, CFNumberIsFloatType(n));
		outo("double.desc", n);
		CFRelease(n);
	}
	outo("true", kCFBooleanTrue);
	outo("null", kCFNull);
	outo("string", S("abc"));
	CFStringRef m = CFStringCreateWithCString(NULL, "made", kCFStringEncodingASCII);
	outo("made", m);
	CFDataRef d = CFDataCreate(NULL, (const UInt8 *)"\0\1\2pear and a longer tail to cut off in the description", 50);
	outo("data", d);
	out("data.hash", "%lu", (unsigned long)CFHash(d));
	CFDateRef date = CFDateCreate(NULL, 700000000.25);
	outo("date", date);
	out("date.hash", "%lu", (unsigned long)CFHash(date));
	const void *v[] = { S("x"), m, kCFBooleanFalse };
	CFArrayRef a = CFArrayCreate(NULL, v, 3, &kCFTypeArrayCallBacks);
	outo("array", a);
	CFDictionaryRef dict = CFDictionaryCreate(NULL, v, v, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	outo("dictionary", dict);
	CFSetRef set = CFSetCreate(NULL, v, 2, &kCFTypeSetCallBacks);
	outo("set", set);
	out("array.hash", "%lu dict %lu", (unsigned long)CFHash(a), (unsigned long)CFHash(dict));
	CFUUIDRef u = CFUUIDCreateFromString(NULL, S("68753A44-4D6F-1226-9C60-0050E4C00067"));
	CFStringRef us = CFUUIDCreateString(NULL, u);
	out("uuid", "%s", cs(us));
	outo("uuid.desc", u);
	return 0;
}
