/* SPDX-License-Identifier: BSD-2-Clause */
/* dates, time zones, calendars, locales, formatters (fixed locale and zone) */
#include "t.h"
int main(void)
{
	start();
	setenv("TZ", "GMT", 1);
	CFLocaleRef en = CFLocaleCreate(NULL, S("en_US")), ro = CFLocaleCreate(NULL, S("ro_RO"));
	CFTimeZoneRef gmt = CFTimeZoneCreateWithTimeIntervalFromGMT(NULL, 0), bu = CFTimeZoneCreateWithName(NULL, S("Europe/Bucharest"), true);
	out("zone", "%s offset %g dst %d", cs(CFTimeZoneGetName(bu)), CFTimeZoneGetSecondsFromGMT(bu, 700000000), CFTimeZoneIsDaylightSavingTime(bu, 700000000));
	out("zone.abbr", "%s", cs(CFTimeZoneCopyAbbreviation(bu, 700000000)));
	outo("zone.gmt", gmt);
	out("locale", "%s lang %s country %s", cs(CFLocaleGetIdentifier(ro)), cs(CFLocaleGetValue(ro, kCFLocaleLanguageCode)), cs(CFLocaleGetValue(ro, kCFLocaleCountryCode)));
	out("locale.display", "%s", cs(CFLocaleCopyDisplayNameForPropertyValue(en, kCFLocaleIdentifier, S("ro_RO"))));
	out("locale.canonical", "%s %s %s", cs(CFLocaleCreateCanonicalLocaleIdentifierFromString(NULL, S("english"))), cs(CFLocaleCreateCanonicalLocaleIdentifierFromString(NULL, S("zh-Hant-TW"))),
	    cs(CFLocaleCreateCanonicalLanguageIdentifierFromString(NULL, S("eng"))));
	for (int st = 0; st <= 4; st++) {
		char k[32];
		snprintf(k, sizeof k, "datefmt%d", st);
		CFDateFormatterRef f = CFDateFormatterCreate(NULL, st & 1 ? ro : en, st, st);
		CFDateFormatterSetProperty(f, kCFDateFormatterTimeZone, gmt);
		out(k, "%s", cs(CFDateFormatterCreateStringWithAbsoluteTime(NULL, f, 700000000)));
		out("datefmt.format", "%s", cs(CFDateFormatterGetFormat(f)));
	}
	CFDateFormatterRef f = CFDateFormatterCreate(NULL, en, kCFDateFormatterNoStyle, kCFDateFormatterNoStyle);
	CFDateFormatterSetProperty(f, kCFDateFormatterTimeZone, gmt);
	CFDateFormatterSetFormat(f, S("yyyy-MM-dd'T'HH:mm:ss EEEE MMMM"));
	out("datefmt.custom", "%s", cs(CFDateFormatterCreateStringWithAbsoluteTime(NULL, f, 0)));
	CFAbsoluteTime t = 0;
	out("datefmt.parse", "%d %.0f", CFDateFormatterGetAbsoluteTimeFromString(f, S("2024-03-01T10:00:00 Friday March"), NULL, &t), t);
	CFCalendarRef cal = CFCalendarCreateWithIdentifier(NULL, kCFGregorianCalendar);
	CFCalendarSetTimeZone(cal, gmt);
	int y, mo, d, h, mi, se, wd;
	CFCalendarDecomposeAbsoluteTime(cal, 700000000, "yMdHmsE", &y, &mo, &d, &h, &mi, &se, &wd);
	out("calendar.decompose", "%d %d %d %d %d %d wd %d", y, mo, d, h, mi, se, wd);
	CFCalendarComposeAbsoluteTime(cal, &t, "yMd", 2001, 1, 2);
	out("calendar.compose", "%.0f", t);
	CFCalendarAddComponents(cal, &t, 0, "Md", 1, -1);
	out("calendar.add", "%.0f range %ld", t, (long)CFCalendarGetRangeOfUnit(cal, kCFCalendarUnitDay, kCFCalendarUnitMonth, t).length);
	out("gregorian", "%.0f", CFAbsoluteTimeGetCurrent() > 800000000 ? 1.0 : 0.0);
	CFNumberFormatterStyle styles[] = { kCFNumberFormatterNoStyle, kCFNumberFormatterDecimalStyle, kCFNumberFormatterCurrencyStyle, kCFNumberFormatterPercentStyle, kCFNumberFormatterScientificStyle, kCFNumberFormatterSpellOutStyle };
	double v = 1234567.891;
	for (unsigned i = 0; i < sizeof styles / sizeof *styles; i++) {
		char k[32];
		snprintf(k, sizeof k, "numfmt%u", i);
		CFNumberFormatterRef nf = CFNumberFormatterCreate(NULL, en, styles[i]), nr = CFNumberFormatterCreate(NULL, ro, styles[i]);
		out(k, "%s / %s", cs(CFNumberFormatterCreateStringWithValue(NULL, nf, kCFNumberDoubleType, &v)), cs(CFNumberFormatterCreateStringWithValue(NULL, nr, kCFNumberDoubleType, &v)));
		out("numfmt.format", "%s", cs(CFNumberFormatterGetFormat(nf)));
	}
	return 0;
}
