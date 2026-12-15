/* SPDX-License-Identifier: BSD-2-Clause */
/* property lists: the bytes written (XML, binary), reading (XML, binary, old style), errors */
#include "t.h"
static CFTypeRef num(double d, int real)
{
	long long i = (long long)d;
	return real ? CFNumberCreate(NULL, kCFNumberDoubleType, &d) : CFNumberCreate(NULL, kCFNumberLongLongType, &i);
}
static void readback(const char *key, const char *text, long len)
{
	CFDataRef d = CFDataCreate(NULL, (const UInt8 *)text, len);
	CFPropertyListFormat f = 0;
	CFErrorRef e = NULL;
	CFPropertyListRef p = CFPropertyListCreateWithData(NULL, d, 0, &f, &e);
	if (p) {
		out(key, "format %ld equal-type %lu", (long)f, (unsigned long)CFGetTypeID(p));
		CFDataRef x = CFPropertyListCreateData(NULL, p, kCFPropertyListXMLFormat_v1_0, 0, NULL);
		outhex("read.xml", x);
	} else {
		out(key, "error domain %s code %ld", e ? cs(CFErrorGetDomain(e)) : "-", e ? (long)CFErrorGetCode(e) : 0);
		CFStringRef s = e ? CFErrorCopyDescription(e) : NULL;
		out("error.description", "%s", cs(s));
	}
}
int main(void)
{
	start();
	UniChar uni[] = { 'u', 0x219, 0x65e5, 0xd83c, 0xdf50 };
	UInt8 bytes[100];
	for (int i = 0; i < 100; i++) bytes[i] = i;
	const void *av[] = { num(1, 0), num(255, 0), num(65536, 0), num(-5, 0), num(1.25, 1), num(3, 1), kCFBooleanTrue, kCFBooleanFalse, CFDateCreate(NULL, 0), CFDataCreate(NULL, bytes, 100),
		CFStringCreateWithCharacters(NULL, uni, 5), S("<&>\"'\n\ttail"), S(""), S("a string longer than fifteen characters") };
	CFArrayRef a = CFArrayCreate(NULL, av, sizeof av / sizeof *av, &kCFTypeArrayCallBacks);
	const void *k[] = { S("zeta"), S("alpha"), S("Alpha"), S("list"), S("empty"), S("empty2"), S("a10"), S("a9") };
	const void *v[] = { S("z"), num(7, 0), S("A"), a, CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks), CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks), S("z"), S("z") };
	CFDictionaryRef d = CFDictionaryCreate(NULL, k, v, 8, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	CFDataRef x = CFPropertyListCreateData(NULL, d, kCFPropertyListXMLFormat_v1_0, 0, NULL);
	CFDataRef b = CFPropertyListCreateData(NULL, d, kCFPropertyListBinaryFormat_v1_0, 0, NULL);
	outhex("write.xml", x);
	outhex("write.binary", b);
	outhex("write.binary.array", CFPropertyListCreateData(NULL, a, kCFPropertyListBinaryFormat_v1_0, 0, NULL));
	outhex("write.binary.string", CFPropertyListCreateData(NULL, S("x"), kCFPropertyListBinaryFormat_v1_0, 0, NULL));
	for (int i = 0; i < 2; i++) {
		CFDataRef in = i ? b : x;
		CFPropertyListRef p = CFPropertyListCreateWithData(NULL, in, kCFPropertyListMutableContainersAndLeaves, NULL, NULL);
		out(i ? "roundtrip.binary" : "roundtrip.xml", "%d", p && CFEqual(p, d));
	}
	out("valid", "%d %d %d", CFPropertyListIsValid(d, kCFPropertyListXMLFormat_v1_0), CFPropertyListIsValid(d, kCFPropertyListOpenStepFormat), CFPropertyListIsValid(kCFNull, kCFPropertyListBinaryFormat_v1_0));
	CFErrorRef e = NULL;
	x = CFPropertyListCreateData(NULL, kCFNull, kCFPropertyListXMLFormat_v1_0, 0, &e);
	out("write.null", "%d code %ld", x != NULL, e ? (long)CFErrorGetCode(e) : 0);
#define R(key, text) readback(key, text, sizeof text - 1)
	R("old.dict", "{ a = 1; b = (x, \"y z\"); c = <0fab>; }");
	R("old.strings", "\"key\" = \"value\";\n/* c */ k2 = v2;\n");
	R("xml.bare", "<plist version=\"1.0\"><dict><key>a</key><integer>0x10</integer><key>d</key><date>2020-02-29T12:00:00Z</date><key>r</key><real>+infinity</real></dict></plist>");
	R("xml.cdata", "<?xml version=\"1.0\"?><plist><string><![CDATA[<x>]]>&amp;&#233;</string></plist>");
	R("bad.xml", "<?xml version=\"1.0\"?><plist><dict><key>a</key></dict></plist>");
	R("bad.binary", "bplist00garbage-that-is-not-a-list-at-all-0000000000000000");
	R("bad.text", "{ a = ");
	R("empty", "");
	/* CFError on its own */
	CFErrorRef err = CFErrorCreate(NULL, kCFErrorDomainPOSIX, 2, NULL);
	out("error.posix", "%s", cs(CFErrorCopyDescription(err)));
	outo("error.posix.desc", err);
	err = CFErrorCreate(NULL, S("test"), 5, NULL);
	out("error.custom", "%s", cs(CFErrorCopyDescription(err)));
	return 0;
}
