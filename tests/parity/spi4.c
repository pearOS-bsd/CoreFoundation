/* SPDX-License-Identifier: BSD-2-Clause */
/* The names that answer a constant, the wrappers, and the jumps into CoreServicesInternal: present and answering as Apple's. */
#include "t.h"

int main(void)
{
	start();
	const char *zero[] = { "_CFCalendarGetMidnightNoteCount", "_CFGetOutOfMemoryErrorCallBack", "_CFLocaleGetNoteCount", "_CFPropertListCreateFromFrozen",
		"_CFPropertyListCopyShared", "_CFPropertyListCreateFrozen", "_CFPropertyListShare", "_CFRSCompatible", "_CFURLComponentsCreateWithStringInternal", "os_log_callback" };
	for (unsigned i = 0; i < sizeof zero / sizeof *zero; i++) {
		int (*f)(void) = dlsym(RTLD_DEFAULT, zero[i]);
		out(zero[i], "%d %d", f != NULL, f ? f() & 0xff : -1);
	}
	CFStringRef (*user)(int) = dlsym(RTLD_DEFAULT, "_CFPreferencesGetUserIdentifierForUID");
	CFStringRef (*lists)(void) = dlsym(RTLD_DEFAULT, "_CFPrefsCopyDescriptionOfAllSearchLists");
	out("user identifier", "[%s]", user ? cs(user(501)) : "absent");
	out("search lists", "[%s]", lists ? cs(lists()) : "absent");
	void *(*allocate)(CFAllocatorRef, long, long) = dlsym(RTLD_DEFAULT, "CFAllocatorAllocateBytes");
	void *(*reallocate)(CFAllocatorRef, void *, long, long) = dlsym(RTLD_DEFAULT, "CFAllocatorReallocateBytes");
	char *p = allocate ? allocate(NULL, 16, 0) : NULL;
	if (p) strcpy(p, "kept");
	if (p && reallocate) p = reallocate(NULL, p, 4096, 0);
	out("allocate", "%s", p ? p : "(null)");
	CFURLRef u = CFURLCreateWithFileSystemPath(NULL, CFSTR("/etc/hosts"), kCFURLPOSIXPathStyle, false);
	Boolean (*scoped)(CFDataRef) = dlsym(RTLD_DEFAULT, "_CFURLBookmarkIsSecurityScoped");
	void (*begin)(CFURLRef) = dlsym(RTLD_DEFAULT, "__CFURLBeginResourcePropertyCacheAccess");
	void (*end)(CFURLRef) = dlsym(RTLD_DEFAULT, "__CFURLEndResourcePropertyCacheAccess");
	out("present", "%d %d %d", scoped != NULL, begin != NULL, end != NULL);
	if (begin && end) begin(u), end(u), out("cache access", "done");
	return 0;
}
