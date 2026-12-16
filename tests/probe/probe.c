/* SPDX-License-Identifier: BSD-2-Clause */
/* Short probes of single behaviours (Apple's CoreFoundation vs ours): CFNumberGetValue lossy answers, time zone abbreviation, preferences sync, empty array, tagged pointers, EUC-JP after other encodings. */
#include "../parity/t.h"
int main(void)
{
	start();
	/* P1: CFNumberGetValue: every source value to every integer/float destination, answer and stored value */
	long long iv[] = { 0, 1, -1, 127, 128, 255, 256, -128, -129, 32767, 32768, 65535, 65536, 1LL << 24, 1LL << 31, (1LL << 31) - 1, -(1LL << 31), (1LL << 32) - 1, 1LL << 32, 1LL << 33, 1LL << 40, 1LL << 56, 1LL << 62, INT64_MAX, INT64_MIN, INT64_MIN + 1 };
	CFNumberType dt[] = { kCFNumberSInt8Type, kCFNumberSInt16Type, kCFNumberSInt32Type, kCFNumberSInt64Type, kCFNumberFloat32Type, kCFNumberFloat64Type };
	for (unsigned i = 0; i < sizeof iv / sizeof *iv; i++) {
		CFNumberRef n = CFNumberCreate(NULL, kCFNumberSInt64Type, &iv[i]);
		char line[512]; int p = 0;
		for (unsigned j = 0; j < sizeof dt / sizeof *dt; j++) {
			long long v = 0; double dv = 0; float fv = 0; Boolean ok;
			if (dt[j] == kCFNumberFloat32Type) { ok = CFNumberGetValue(n, dt[j], &fv); p += snprintf(line + p, sizeof line - p, " f32 %d/%g", ok, (double)fv); }
			else if (dt[j] == kCFNumberFloat64Type) { ok = CFNumberGetValue(n, dt[j], &dv); p += snprintf(line + p, sizeof line - p, " f64 %d/%g", ok, dv); }
			else { ok = CFNumberGetValue(n, dt[j], &v); int sz = 1 << (j); if (sz == 1) v = (signed char)v; else if (sz == 2) v = (short)v; else if (sz == 4) v = (int)v; p += snprintf(line + p, sizeof line - p, " s%d %d/%lld", 8 * sz, ok, v); }
		}
		out("num.i64", "%lld:%s", iv[i], line);
		CFRelease(n);
	}
	double dvv[] = { 0.5, -0.5, 1.0, 300.0, 1e10, 1e30, -1e30, 3.4e38, 1.5e300 };
	for (unsigned i = 0; i < sizeof dvv / sizeof *dvv; i++) {
		CFNumberRef n = CFNumberCreate(NULL, kCFNumberFloat64Type, &dvv[i]);
		char line[512]; int p = 0;
		for (unsigned j = 0; j < 4; j++) {
			long long v = 0; Boolean ok = CFNumberGetValue(n, dt[j], &v); int sz = 1 << j;
			if (sz == 1) v = (signed char)v; else if (sz == 2) v = (short)v; else if (sz == 4) v = (int)v;
			p += snprintf(line + p, sizeof line - p, " s%d %d/%lld", 8 * sz, ok, v);
		}
		out("num.f64", "%g:%s", dvv[i], line);
		CFRelease(n);
	}
	/* P2: time zone abbreviation */
	setenv("TZ", "GMT", 1);
	CFTimeZoneRef bu = CFTimeZoneCreateWithName(NULL, S("Europe/Bucharest"), true);
	CFTimeZoneRef ny = CFTimeZoneCreateWithName(NULL, S("America/New_York"), true);
	CFTimeZoneRef tk = CFTimeZoneCreateWithName(NULL, S("Asia/Tokyo"), true);
	CFTimeZoneRef lo = CFTimeZoneCreateWithName(NULL, S("Europe/London"), true);
	CFTimeZoneRef utc = CFTimeZoneCreateWithName(NULL, S("UTC"), true);
	CFTimeZoneRef zs[] = { bu, ny, tk, lo, utc };
	CFAbsoluteTime ts[] = { 0, 700000000, 720000000, 400000000 };
	for (unsigned i = 0; i < 5; i++) for (unsigned j = 0; j < 4; j++)
		out("tz.abbr", "%s t%u %s dst %d next %.0f", cs(CFTimeZoneGetName(zs[i])), j, cs(CFTimeZoneCopyAbbreviation(zs[i], ts[j])), CFTimeZoneIsDaylightSavingTime(zs[i], ts[j]), CFTimeZoneGetNextDaylightSavingTimeTransition(zs[i], ts[j]));
	out("tz.name", "%s | %s", cs(CFTimeZoneCopyLocalizedName(bu, kCFTimeZoneNameStyleShortStandard, CFLocaleCreate(NULL, S("en_US")))), cs(CFTimeZoneCopyLocalizedName(bu, kCFTimeZoneNameStyleStandard, CFLocaleCreate(NULL, S("en_US")))));
	/* P3: preferences */
	CFStringRef app = CFStringCreateWithFormat(NULL, NULL, S("org.pearos.probe.%d"), (int)getpid());
	out("prefs.sync0", "%d", CFPreferencesAppSynchronize(app));
	CFPreferencesSetAppValue(S("k"), S("v"), app);
	out("prefs.sync1", "%d", CFPreferencesAppSynchronize(app));
	out("prefs.sync2", "%d", CFPreferencesAppSynchronize(app));
	out("prefs.sync3", "%d", CFPreferencesSynchronize(app, kCFPreferencesCurrentUser, kCFPreferencesAnyHost));
	out("prefs.sync4", "%d", CFPreferencesSynchronize(kCFPreferencesCurrentApplication, kCFPreferencesCurrentUser, kCFPreferencesCurrentHost));
	CFPreferencesSetAppValue(S("k"), NULL, app);
	CFPreferencesAppSynchronize(app);
	/* P4: empty collections */
	CFArrayRef e1 = CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks), e2 = CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks);
	out("empty.array", "same %d rc %ld", e1 == e2, (long)CFGetRetainCount(e1));
	CFDictionaryRef d1 = CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks), d2 = CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	out("empty.dict", "same %d rc %ld", d1 == d2, (long)CFGetRetainCount(d1));
	CFSetRef s1 = CFSetCreate(NULL, NULL, 0, &kCFTypeSetCallBacks), s2 = CFSetCreate(NULL, NULL, 0, &kCFTypeSetCallBacks);
	out("empty.set", "same %d rc %ld", s1 == s2, (long)CFGetRetainCount(s1));
	CFArrayRef e3 = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
	out("empty.mutable", "rc %ld", (long)CFGetRetainCount(e3));
	CFRetain(e1);
	out("empty.retain", "rc %ld", (long)CFGetRetainCount(e1));
	/* P5: tagged pointers: low bits of the reference */
	int small = 5; double dd = 1.5; CFNumberRef n1 = CFNumberCreate(NULL, kCFNumberIntType, &small), n2 = CFNumberCreate(NULL, kCFNumberDoubleType, &dd);
	CFDateRef dt1 = CFDateCreate(NULL, 100.0);
	CFStringRef st1 = CFStringCreateWithCString(NULL, "ab", kCFStringEncodingASCII), st2 = CFStringCreateWithCString(NULL, "abcdefghijkl", kCFStringEncodingASCII);
	CFTypeRef tp[] = { n1, n2, dt1, st1, st2, kCFBooleanTrue, kCFNull };
	const char *tn[] = { "num.int", "num.dbl", "date", "str.2", "str.12", "bool", "null" };
	for (unsigned i = 0; i < 7; i++)
		out("tagged", "%s low3 %lu type %lu rc %ld", tn[i], (unsigned long)((uintptr_t)tp[i] & 7), (unsigned long)CFGetTypeID(tp[i]), (long)CFGetRetainCount(tp[i]));
	/* P6: EUC-JP after Shift JIS in one process, with lossy byte */
	CFStringRef t = CFStringCreateWithBytes(NULL, (const UInt8 *)"A\xc3\xa9\xd0\x96\xe6\x97\xa5", 8, kCFStringEncodingUTF8, false);
	CFStringEncoding encs[] = { kCFStringEncodingShiftJIS, kCFStringEncodingEUC_JP, kCFStringEncodingEUC_JP };
	CFStringRef tstr[2] = { t, S("A\xc3\xa9\xd0\x96\xe6\x97\xa5") };
	for (unsigned k = 0; k < 2; k++) for (unsigned i = 0; i < 3; i++) {
		CFDataRef d = CFStringCreateExternalRepresentation(NULL, tstr[k], encs[i], '?');
		out("eucjp", "src %u enc %lx %s len %ld", k, (unsigned long)encs[i], d ? "data" : "null", d ? (long)CFDataGetLength(d) : -1L);
	}
	return 0;
}
