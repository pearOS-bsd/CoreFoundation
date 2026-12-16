/* SPDX-License-Identifier: BSD-2-Clause */
/* String encodings: every available encoding, sizes, conversion of text with unmappable characters, partial conversion, decoding */
#include "t.h"
int main(void)
{
	start();
	const CFStringEncoding *list = CFStringGetListOfAvailableEncodings();
	CFStringRef text[] = { S("A\xc3\xa9\xd0\x96\xe6\x97\xa5"), S("hello"), S("\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e\xe3\x81\x82\xe3\x82\xa2"), S("\xc4\x85\xc5\xbc\xc3\xb3 \xd0\xb4\xd0\xb0"), S("\xf0\x9f\x98\x80x") };
	for (; *list != kCFStringEncodingInvalidId; list++) {
		CFStringEncoding e = *list;
		char k[64];
		snprintf(k, sizeof k, "enc%lx", (unsigned long)e);
		out(k, "name %s iana %s maxsize1 %ld maxsize7 %ld", cs(CFStringGetNameOfEncoding(e)), cs(CFStringConvertEncodingToIANACharSetName(e)), (long)CFStringGetMaximumSizeForEncoding(1, e),
		    (long)CFStringGetMaximumSizeForEncoding(7, e));
		for (unsigned i = 0; i < sizeof text / sizeof *text; i++) {
			CFRange all = CFRangeMake(0, CFStringGetLength(text[i]));
			UInt8 buf[256];
			CFIndex used = -1;
			CFIndex n = CFStringGetBytes(text[i], all, e, '?', false, buf, sizeof buf, &used);
			char hex[600] = "";
			for (CFIndex b = 0; b < used && b < 100; b++) snprintf(hex + strlen(hex), 8, "%02x", buf[b]);
			CFIndex used2 = -1;
			CFIndex n2 = CFStringGetBytes(text[i], all, e, 0, false, buf, sizeof buf, &used2);
			CFDataRef d = CFStringCreateExternalRepresentation(NULL, text[i], e, 0);
			CFStringRef back = d ? CFStringCreateWithBytes(NULL, CFDataGetBytePtr(d), CFDataGetLength(d), e, false) : NULL;
			CFIndex small = CFStringGetBytes(text[i], all, e, '?', false, buf, 3, &used);
			out(k, "text%u lossy %ld/%ld %s | strict %ld/%ld | data %ld back %s | tiny %ld/%ld", i, (long)n, (long)used, hex, (long)n2, (long)used2, (long)(d ? CFDataGetLength(d) : -1),
			    back ? cs(back) : "(null)", (long)small, (long)used);
		}
	}
	return 0;
}
