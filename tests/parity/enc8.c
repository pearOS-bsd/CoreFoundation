/* SPDX-License-Identifier: BSD-2-Clause */
/* Eight-bit encodings served from tables: step by step, a short text, bytes in and out */
#include "t.h"
int main(void)
{
	start();
	CFStringEncoding encs[] = { 0x004, 0x005, 0x009, 0x015, 0x021, 0x024, 0x098, 0x20b, 0x20e, 0x210, 0x006 };
	for (unsigned i = 0; i < sizeof encs / sizeof *encs; i++) {
		CFStringEncoding e = encs[i];
		char k[32];
		snprintf(k, sizeof k, "e%x", (unsigned)e);
		out(k, "available %d name %s", (int)CFStringIsEncodingAvailable(e), cs(CFStringGetNameOfEncoding(e)));
		UniChar u[] = { 'A', 'b', 0xe9, 0x416, 'z' };
		CFStringRef s = CFStringCreateWithCharacters(NULL, u, 5);
		for (int len = 1; len <= 5; len++) {
			UInt8 buf[64] = { 0 };
			CFIndex used = -7;
			CFIndex n = CFStringGetBytes(s, CFRangeMake(0, len), e, '?', false, buf, sizeof buf, &used);
			char hex[200] = "";
			for (CFIndex b = 0; b < used && b < 20 && b >= 0; b++) snprintf(hex + strlen(hex), 4, "%02x", buf[b]);
			out(k, "len %d -> %ld/%ld %s", len, (long)n, (long)used, hex);
		}
		UInt8 raw[] = { 0x41, 0x62, 0x80, 0x9e, 0xc4, 0xf0 };
		CFStringRef d = CFStringCreateWithBytes(NULL, raw, 6, e, false);
		char hex[100] = "";
		if (d) for (CFIndex c = 0; c < CFStringGetLength(d); c++) snprintf(hex + strlen(hex), 8, "%04x ", CFStringGetCharacterAtIndex(d, c));
		out(k, "decode %s", d ? hex : "(null)");
	}
	return 0;
}
