/* SPDX-License-Identifier: BSD-2-Clause */
/* private interfaces of CoreFoundation that the system's libraries import: values of the constants, behaviour of the small functions */
#include "t.h"
int main(void)
{
	start();
	void *cf = dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation", RTLD_NOW);
	const char *names[] = {
		"kCFNotificationAnyName",
		"kCFNotificationAnyObject",
		"kCFNumberFormatterMinGroupingDigits",
		"_kCFStringFormatMetadataAddedIsolatesKey",
		"_kCFURLFaultLogicalFileIsHiddenKey",
		"_kCFURLFinderInfoKey",
		"_kCFURLIsReadableKey",
		"_kCFURLVolumeDeviceIDKey",
		"_kCFURLVolumeIsIgnoringOwnershipKey",
		"_kCFURLVolumeRefNumKey",
		"_kCFXNotificationConfigurationCustomDistributedConfiguration",
		"_kCFXNotificationConfigurationCustomLocalConfiguration",
		"NSDateFormatterPatternLiteralKey",
		"NSDateFormatterPatternRangeKey",
		"NSDateFormatterPatternStringKey",
		"NSLocaleCalendarIdentifier",
		"NSLocaleMeasurementSystemMetric",
		"NSLocaleMeasurementSystemUK",
		"NSLocaleMeasurementSystemUS",
		"NSLocaleTemperatureUnit",
		"NSLocaleTemperatureUnitCelsius",
		"NSLocaleTemperatureUnitFahrenheit",
		"NSURLDirectoryEntryCountKey",
		"NSURLFileContentIdentifierKey",
		"NSURLFileIdentifierKey",
		"NSURLIsPurgeableKey",
		"NSURLIsSparseKey",
		"NSURLMayHaveExtendedAttributesKey",
		"NSURLMayShareFileContentKey",
		"NSURLUbiquitousItemContainerDisplayNameKey",
		"NSURLUbiquitousItemDownloadRequestedKey",
		"NSURLUbiquitousItemIsSharedKey",
		"NSURLUbiquitousSharedItemCurrentUserPermissionsKey",
		"NSURLUbiquitousSharedItemCurrentUserRoleKey",
		"NSURLUbiquitousSharedItemMostRecentEditorNameComponentsKey",
		"NSURLUbiquitousSharedItemOwnerNameComponentsKey",
		"NSURLVolumeMountFromLocationKey",
		"NSURLVolumeSubtypeKey",
	};
	for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
		CFTypeRef *p = dlsym(cf, names[i]);
		CFTypeRef v = p ? *p : NULL;
		if (v && CFGetTypeID(v) == CFStringGetTypeID())
			out(names[i], "\"%s\"", cs(v));
		else
			out(names[i], "%s", !p ? "absent" : v ? "other" : "null");
	}
	const void *k = CFSTR("k");
	struct { const char *n; CFTypeRef o; } obj[] = {
		{ "string", CFSTR("s") }, { "array", CFArrayCreate(NULL, &k, 1, &kCFTypeArrayCallBacks) }, { "dictionary", CFDictionaryCreate(NULL, &k, &k, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks) },
		{ "set", CFSetCreate(NULL, &k, 1, &kCFTypeSetCallBacks) }, { "data", CFDataCreate(NULL, (const UInt8 *)"d", 1) }, { "number", CFNumberCreate(NULL, kCFNumberIntType, &(int){ 100000 }) },
		{ "date", CFDateCreate(NULL, 5) }, { "url", CFURLCreateWithString(NULL, CFSTR("a:b"), NULL) }, { "attributed", CFAttributedStringCreate(NULL, CFSTR("a"), NULL) }, { "boolean", kCFBooleanTrue },
	};
	const char *is[] = { "_NSIsNSArray", "_NSIsNSAttributedString", "_NSIsNSCFConstantString", "_NSIsNSData", "_NSIsNSDate", "_NSIsNSDictionary", "_NSIsNSNumber", "_NSIsNSObject", "_NSIsNSOrderedSet", "_NSIsNSSet", "_NSIsNSString", "_NSIsNSURL", "_NSIsNSValue" };
	for (unsigned i = 0; i < sizeof is / sizeof *is; i++) {
		Boolean (*f)(CFTypeRef) = dlsym(cf, is[i]);
		char line[128] = "absent";
		if (f) {
			unsigned n = 0;
			for (; n < sizeof obj / sizeof *obj; n++) line[n] = f(obj[n].o) ? '1' : '0';
			line[n] = 0;
		}
		out(is[i], "%s", line);
	}
	void *(*push)(void) = dlsym(cf, "_CFAutoreleasePoolPush");
	void (*pop)(void *) = dlsym(cf, "_CFAutoreleasePoolPop");
	void (*add)(CFTypeRef) = dlsym(cf, "_CFAutoreleasePoolAddObject");
	out("pool", "%d %d %d", push != NULL, pop != NULL, add != NULL);
	if (push && pop && add) {
		CFMutableStringRef s = CFStringCreateMutable(NULL, 0);
		CFRetain(s);
		void *pool = push();
		add(s);
		long before = CFGetRetainCount(s);
		pop(pool);
		out("pool.release", "%ld %ld", before, (long)CFGetRetainCount(s));
	}
	const char *(*sizeal)(const char *, unsigned long *, unsigned long *) = dlsym(cf, "NSGetSizeAndAlignment");
	const char *types[] = { "i", "d", "@", "{_NSRange=QQ}", "[12c]", "^v", "(u=iq)", "{s=c{t=sd}i}", "b3", "*", "B", "D" };
	for (unsigned i = 0; sizeal && i < sizeof types / sizeof *types; i++) {
		unsigned long s = 0, a = 0;
		const char *end = sizeal(types[i], &s, &a);
		out("sizeandalignment", "%s %lu %lu rest %s", types[i], s, a, end);
	}
	return 0;
}
