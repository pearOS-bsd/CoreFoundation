/* SPDX-License-Identifier: BSD-2-Clause */
/* String encodings: every available encoding, sizes, conversion of text with unmappable characters, partial conversion, decoding */
#include "t.h"
/* the SDK carries no ICU headers: the few declarations used, as in unicode/ucnv.h */
typedef struct UConverter UConverter;
typedef int UErrorCode;
typedef unsigned short UChar;
#define U_ZERO_ERROR 0
extern UConverter *ucnv_open(const char *, UErrorCode *);
extern void ucnv_close(UConverter *);
extern int ucnv_countAvailable(void);
extern const char *ucnv_getAvailableName(int);
extern signed char ucnv_getMaxCharSize(const UConverter *);
extern void ucnv_setFromUCallBack(UConverter *, void *, const void *, void **, const void **, UErrorCode *);
extern void UCNV_FROM_U_CALLBACK_STOP(void);
extern void ucnv_setSubstChars(UConverter *, const char *, signed char, UErrorCode *);
extern void ucnv_fromUnicode(UConverter *, char **, const char *, const UChar **, const UChar *, int *, signed char, UErrorCode *);
extern void ucnv_getInvalidUChars(const UConverter *, UChar *, signed char *, UErrorCode *);
int main(void)
{
	start();
	/* what the system's ICU does at an unmappable character (CFICUConverters.c relies on the source pointer being after it) */
	const char *names[] = { "shift_jis", "EUC-JP", "gb18030", "ISO-8859-2" };
	UChar u[] = { 'A', 0xe9, 0x416, 0x65e5, 0 };
	for (unsigned i = 0; i < 4; i++) {
		UErrorCode ec = U_ZERO_ERROR;
		UConverter *c = ucnv_open(names[i], &ec);
		out("icu.open", "%s %d max %d", names[i], (int)ec, c ? (int)ucnv_getMaxCharSize(c) : -1);
		if (!c) continue;
		ucnv_setFromUCallBack(c, (void *)UCNV_FROM_U_CALLBACK_STOP, NULL, NULL, NULL, &ec);
		char dst[64];
		char *d = dst;
		const UChar *src = u;
		ec = U_ZERO_ERROR;
		ucnv_fromUnicode(c, &d, dst + 64, &src, u + 4, NULL, true, &ec);
		UChar bad[8];
		signed char bl = 8;
		UErrorCode e2 = U_ZERO_ERROR;
		ucnv_getInvalidUChars(c, bad, &bl, &e2);
		out("icu.stop", "%s err %d consumed %ld produced %ld invalid %d first %x", names[i], (int)ec, (long)(src - u), (long)(d - dst), (int)bl, bl > 0 ? bad[0] : 0);
		ucnv_close(c);
		ec = U_ZERO_ERROR;
		c = ucnv_open(names[i], &ec);
		ucnv_setSubstChars(c, "?", 1, &ec);
		d = dst;
		src = u;
		ucnv_fromUnicode(c, &d, dst + 64, &src, u + 4, NULL, true, &ec);
		char hex[200] = "";
		for (char *p = dst; p < d; p++) snprintf(hex + strlen(hex), 4, "%02x", (unsigned char)*p);
		out("icu.subst", "%s err %d consumed %ld produced %ld %s", names[i], (int)ec, (long)(src - u), (long)(d - dst), hex);
		ucnv_close(c);
	}
	/* which of the names macOS lists can the system's ICU open (the encodings ours lacks in its list) */
	const char *want[] = { "x-mac-japanese", "x-mac-trad-chinese", "x-mac-korean", "x-mac-arabic", "x-mac-hebrew", "x-mac-simp-chinese", "x-mac-thai", "x-mac-tibetan", "x-mac-celtic", "x-mac-gaelic",
		"x-mac-croatian", "x-mac-icelandic", "x-mac-romanian", "x-mac-symbol", "x-mac-dingbats", "x-mac-farsi", "x-mac-ukrainian", "iso-8859-11", "iso-8859-14", "iso-8859-16", "euc-jp", "gb2312", "euc-kr", "big5", "koi8-r", "x-mac-turkish" };
	for (unsigned i = 0; i < sizeof want / sizeof *want; i++) {
		UErrorCode ec = U_ZERO_ERROR;
		UConverter *c = ucnv_open(want[i], &ec);
		out("icu.want", "%s %s", want[i], c ? "opens" : "no");
		if (c) ucnv_close(c);
	}
	{
		char all[8192] = "";
		int n = ucnv_countAvailable();
		for (int i = 0; i < n && strlen(all) < 8000; i++) snprintf(all + strlen(all), 100, "%s,", ucnv_getAvailableName(i));
		out("icu.avail", "%d %s", n, all);
	}
	const CFStringEncoding *list = CFStringGetListOfAvailableEncodings();
	CFStringRef text[] = { S("A\xc3\xa9\xd0\x96\xe6\x97\xa5"), S("hello"), S("\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e\xe3\x81\x82\xe3\x82\xa2"), S("\xc4\x85\xc5\xbc\xc3\xb3 \xd0\xb4\xd0\xb0"), S("\xf0\x9f\x98\x80x") };
	for (; *list != kCFStringEncodingInvalidId; list++) {
		CFStringEncoding e = *list;
		if ((e & 0x0FFF) == 0x100 && (e >> 24) == 0x04) continue;   /* UTF-7 and UTF-7 IMAP: a conversion loops (Apple's too) */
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
			CFIndex small = -1;
			if ((e & 0xF00) != 0x800) small = CFStringGetBytes(text[i], all, e, '?', false, buf, 3, &used);   /* ISO 2022 (stateful): a buffer of 3 loops, with Apple's too */
			out(k, "text%u lossy %ld/%ld %s | strict %ld/%ld | data %ld back %s | tiny %ld/%ld", i, (long)n, (long)used, hex, (long)n2, (long)used2, (long)(d ? CFDataGetLength(d) : -1),
			    back ? cs(back) : "(null)", (long)small, (long)used);
		}
	}
	return 0;
}
