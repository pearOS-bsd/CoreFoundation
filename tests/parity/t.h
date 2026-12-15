/* SPDX-License-Identifier: BSD-2-Clause */
/* Parity tests: the same binary runs once with Apple's CoreFoundation and once with ours (DYLD_FRAMEWORK_PATH); the outputs are compared line by line. */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* "key = value", value = printf of the rest; addresses (0x...) are replaced, they differ between runs */
static void out(const char *key, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void out(const char *key, const char *fmt, ...)
{
	char buf[8192], *s, *d;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	printf("%s = ", key);
	for (s = d = buf; *s;) {
		if (s[0] == '0' && s[1] == 'x' && strspn(s + 2, "0123456789abcdef") >= 7) {
			s += 2 + strspn(s + 2, "0123456789abcdef");
			memcpy(d, "ADDR", 4), d += 4;
		} else if (*s == '\n') {
			*d++ = '|', s++;
		} else
			*d++ = *s++;
	}
	*d = 0;
	puts(buf);
}
static const char *cs(CFStringRef s)
{
	static char ring[8][4096];
	static int i;
	char *b = ring[i++ & 7];
	if (!s) return "(null)";
	if (!CFStringGetCString(s, b, sizeof ring[0], kCFStringEncodingUTF8)) return "(unconvertible)";
	return b;
}
static void outo(const char *key, CFTypeRef o)
{
	CFStringRef d = o ? CFCopyDescription(o) : NULL;
	out(key, "%s", cs(d));
	if (d) CFRelease(d);
}
static void outhex(const char *key, CFDataRef d)
{
	static char h[8000];
	long i, n = d ? CFDataGetLength(d) : 0;
	for (i = 0; i < n && i < 3900; i++) snprintf(h + 2 * i, 3, "%02x", CFDataGetBytePtr(d)[i]);
	h[2 * i] = 0;
	out(key, "%ld %s", n, d ? h : "(null)");
}
#define S(x) CFSTR(x)
/* first: line-buffered output (a crash keeps what was printed) and, on stderr, which CoreFoundation the process really uses */
static void start(void)
{
	Dl_info i;
	setvbuf(stdout, NULL, _IOLBF, 0);
	if (dladdr((void *)CFStringCreateWithCString, &i)) fprintf(stderr, "CoreFoundation in use: %s\n", i.dli_fname);
	alarm(30);
}
