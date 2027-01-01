/* SPDX-License-Identifier: BSD-2-Clause */
/* CFString operations, encodings, formats, character sets */
#include "t.h"
int main(void)
{
	start();
	CFStringRef s = S("The quick brown Fox jumps over the lazy dog 123 \xc8\x99i");
	CFMutableStringRef m = CFStringCreateMutableCopy(NULL, 0, s);
	CFStringUppercase(m, NULL); out("upper", "%s", cs(m));
	CFStringLowercase(m, NULL); out("lower", "%s", cs(m));
	CFStringCapitalize(m, NULL); out("capital", "%s", cs(m));
	CFStringTrim(m, S("T")); out("trim", "%s", cs(m));
	CFStringPad(m, S("."), 60, 0); out("pad", "%s", cs(m));
	CFStringFindAndReplace(m, S("o"), S("00"), CFRangeMake(0, CFStringGetLength(m)), 0); out("replace", "%s", cs(m));
	CFRange r = CFStringFind(s, S("FOX"), kCFCompareCaseInsensitive); out("find", "%ld %ld", (long)r.location, (long)r.length);
	r = CFStringFind(s, S("o"), kCFCompareBackwards); out("find.back", "%ld %ld", (long)r.location, (long)r.length);
	out("prefix", "%d suffix %d", CFStringHasPrefix(s, S("The")), CFStringHasSuffix(s, S("dog")));
	const char *pairs[][2] = { { "a", "b" }, { "B", "a" }, { "file9", "file10" }, { "abc", "ABC" }, { "\xc3\xa9", "e" }, { "", "" }, { "10", "9" } };
	CFOptionFlags opts[] = { 0, kCFCompareCaseInsensitive, kCFCompareNumerically, kCFCompareDiacriticInsensitive, kCFCompareNumerically | kCFCompareCaseInsensitive };
	for (unsigned i = 0; i < sizeof pairs / sizeof *pairs; i++) {
		CFStringRef a = CFStringCreateWithCString(NULL, pairs[i][0], kCFStringEncodingUTF8), b = CFStringCreateWithCString(NULL, pairs[i][1], kCFStringEncodingUTF8);
		char k[32];
		snprintf(k, sizeof k, "compare%u", i);
		out(k, "%ld %ld %ld %ld %ld", (long)CFStringCompare(a, b, opts[0]), (long)CFStringCompare(a, b, opts[1]), (long)CFStringCompare(a, b, opts[2]),
		    (long)CFStringCompare(a, b, opts[3]), (long)CFStringCompare(a, b, opts[4]));
		out("compare.localized", "%ld", (long)CFStringCompare(a, b, kCFCompareLocalized));
	}
	CFStringEncoding enc[] = { kCFStringEncodingUTF8, kCFStringEncodingMacRoman, kCFStringEncodingWindowsLatin1, kCFStringEncodingISOLatin1, kCFStringEncodingASCII,
		kCFStringEncodingNextStepLatin, kCFStringEncodingUTF16, kCFStringEncodingUTF16BE, kCFStringEncodingUTF32LE, kCFStringEncodingNonLossyASCII,
		kCFStringEncodingShiftJIS, kCFStringEncodingEUC_JP, kCFStringEncodingWindowsCyrillic, kCFStringEncodingGB_18030_2000, kCFStringEncodingISOLatin2 };
	for (unsigned i = 0; i < sizeof enc / sizeof *enc; i++) {
		char k[32];
		snprintf(k, sizeof k, "encoding%u", i);
		out(k, "available %d name %s", CFStringIsEncodingAvailable(enc[i]), cs(CFStringGetNameOfEncoding(enc[i])));
		out("encoding.iana", "%s ns %lu maxsize %ld", cs(CFStringConvertEncodingToIANACharSetName(enc[i])), CFStringConvertEncodingToNSStringEncoding(enc[i]),
		    (long)CFStringGetMaximumSizeForEncoding(10, enc[i]));
		CFDataRef d = CFStringCreateExternalRepresentation(NULL, S("A\xc3\xa9\xd0\x96\xe6\x97\xa5"), enc[i], '?');
		outhex("encoding.bytes", d);
		if (d) CFRelease(d);
	}
	CFStringRef f = CFStringCreateWithFormat(NULL, NULL, S("%d %5.2f %s %@ %ld %llu %x %c %C %S %% %-6d| %05d %@"), 42, 3.14159, "cstr", S("obj"), -7L, 18446744073709551615ULL, 255, 'z', (UniChar)0x219, (const UniChar[]){ 'h', 'i', 0 }, 3, 42, kCFNull);
	out("format", "%s", cs(f));
	f = CFStringCreateWithFormat(NULL, NULL, S("%2$@ %1$@ %3$d"), S("one"), S("two"), 3);
	out("format.positional", "%s", cs(f));
	f = CFStringCreateWithFormat(NULL, NULL, S("%.*s %zu %qd %lu %g %e"), 2, "abcdef", (size_t)9, 123LL, 4UL, 1e20, 12345.678);
	out("format.more", "%s", cs(f));
	const void *k = S("k"), *v = S("v");
	CFDictionaryRef o = CFDictionaryCreate(NULL, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	f = CFStringCreateWithFormat(NULL, NULL, S("%@ %p"), o, (void *)0);
	out("format.object", "%s", cs(f));
	CFArrayRef parts = CFStringCreateArrayBySeparatingStrings(NULL, S("a,b,,c"), S(","));
	out("split", "%ld join %s", (long)CFArrayGetCount(parts), cs(CFStringCreateByCombiningStrings(NULL, parts, S("+"))));
	out("values", "%d %g", (int)CFStringGetIntValue(S("  -42abc")), CFStringGetDoubleValue(S("2.5e3x")));
	CFCharacterSetPredefinedSet sets[] = { kCFCharacterSetControl, kCFCharacterSetWhitespace, kCFCharacterSetWhitespaceAndNewline, kCFCharacterSetDecimalDigit, kCFCharacterSetLetter,
		kCFCharacterSetLowercaseLetter, kCFCharacterSetUppercaseLetter, kCFCharacterSetNonBase, kCFCharacterSetAlphaNumeric, kCFCharacterSetPunctuation, kCFCharacterSetSymbol, kCFCharacterSetNewline };
	for (unsigned i = 0; i < sizeof sets / sizeof *sets; i++) {
		CFCharacterSetRef cset = CFCharacterSetGetPredefined(sets[i]);
		long n = 0;
		for (UniChar c = 0; c < 0x3000; c++) n += CFCharacterSetIsCharacterMember(cset, c);
		char key[32];
		snprintf(key, sizeof key, "charset%u", i);
		out(key, "%ld", n);
	}
	CFStringTransform(m = CFStringCreateMutableCopy(NULL, 0, S("\xc8\x99i \xc3\xa9t\xc3\xa9 \xd0\x9c\xd0\xb8\xd1\x80 \xe6\x97\xa5")), NULL, kCFStringTransformToLatin, false); out("transform.latin", "%s", cs(m));
	CFStringTransform(m, NULL, kCFStringTransformStripDiacritics, false); out("transform.strip", "%s", cs(m));
	m = CFStringCreateMutableCopy(NULL, 0, S("e\xcc\x81 \xef\xac\x81"));
	CFStringNormalize(m, kCFStringNormalizationFormC); out("nfc", "%ld", (long)CFStringGetLength(m));
	CFStringNormalize(m, kCFStringNormalizationFormKD); out("nfkd", "%ld %s", (long)CFStringGetLength(m), cs(m));
	CFStringTokenizerRef t = CFStringTokenizerCreate(NULL, S("Hello there, world. Bye!"), CFRangeMake(0, 24), kCFStringTokenizerUnitWord, NULL);
	while (CFStringTokenizerAdvanceToNextToken(t)) {
		r = CFStringTokenizerGetCurrentTokenRange(t);
		out("token", "%ld %ld", (long)r.location, (long)r.length);
	}
	CFMutableAttributedStringRef as = CFAttributedStringCreateMutable(NULL, 0);
	CFAttributedStringReplaceString(as, CFRangeMake(0, 0), S("attributed"));
	CFAttributedStringSetAttribute(as, CFRangeMake(0, 4), S("bold"), kCFBooleanTrue);
	outo("attributed", as);
	// error domains come back as constants, which any number of releases leaves alive
	const char *domains[] = { "NSCocoaErrorDomain", "NSPOSIXErrorDomain", "NSOSStatusErrorDomain", "NSMachErrorDomain", "NSURLErrorDomain" };
	for (int i = 0; i < 5; i++) {
		volatile char buf[32];
		strcpy((char *)buf, domains[i]);
		CFStringRef one = CFStringCreateWithCString(NULL, (char *)buf, kCFStringEncodingUTF8);
		CFStringRef two = CFStringCreateWithBytes(NULL, (UInt8 *)buf, strlen(domains[i]), kCFStringEncodingASCII, false);
		out("domain.constant", "%s %d %d", domains[i], one == two, CFGetRetainCount(one) > 1000);
		CFRelease(one); CFRelease(one); CFRelease(two);
		out("domain.alive", "%s", cs(one));
	}
	return 0;
}
