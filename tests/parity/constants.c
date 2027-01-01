// The text of every exported string constant.  constants.txt (beside the program, or the argument) names the exported data
// symbols of macOS's CoreFoundation; only those that point to a constant string are printed.
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <mach/mach.h>
#include <stdio.h>
#include <string.h>

static int readable(const void *p, void *to, size_t n) {
	vm_size_t got = 0;
	return vm_read_overwrite(mach_task_self(), (vm_address_t)p, n, (vm_address_t)to, &got) == KERN_SUCCESS && got == n;
}

int main(int argc, char **argv) {
	char path[2048], name[512];
	snprintf(path, sizeof path, "%s", argc > 1 ? argv[1] : argv[0]);
	if (argc <= 1) {
		char *slash = strrchr(path, '/');
		snprintf(slash ? slash + 1 : path, 32, "constants.txt");
	}
	FILE *f = fopen(path, "r");
	if (!f) f = fopen("tests/parity/constants.txt", "r");
	if (!f) { printf("no list %s\n", path); return 1; }
	void *cf = dlopen("/System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation", RTLD_LAZY);
	uintptr_t stringClass = *(const uintptr_t *)CFSTR("constant");
	while (fgets(name, sizeof name, f)) {
		name[strcspn(name, "\n")] = 0;
		void **symbol = dlsym(cf, name);
		const void *object = NULL;
		uintptr_t isa = 0;
		if (!symbol) { printf("%s missing\n", name); continue; }
		if (!readable(symbol, &object, sizeof object) || ((uintptr_t)object & 7) || !readable(object, &isa, sizeof isa) || isa != stringClass) continue;
		char text[1024];
		if (!CFStringGetCString((CFStringRef)object, text, sizeof text, kCFStringEncodingUTF8)) strcpy(text, "?");
		printf("%s = %s\n", name, text);
	}
	return 0;
}
