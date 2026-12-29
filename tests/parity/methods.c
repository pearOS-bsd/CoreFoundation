// SPDX-License-Identifier: BSD-2-Clause
// Lists the methods of every class CoreFoundation defines (a tool, not a parity test: run with each library and compare).
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dlfcn.h>

static void list(Class c, const char *name, char kind) {
    unsigned n = 0;
    Method *m = class_copyMethodList(c, &n);
    for (unsigned i = 0; i < n; i++) {
        Dl_info info;
        const char *image = dladdr((const void *)method_getImplementation(m[i]), &info) && info.dli_fname ? info.dli_fname : "";
        if (strstr(image, "CoreFoundation")) printf("%c[%s %s] %s\n", kind, name, sel_getName(method_getName(m[i])), method_getTypeEncoding(m[i]));
    }
    free(m);
}

int main(void) {
    unsigned n = 0;
    CFRetain(CFSTR("x"));
    Class *all = objc_copyClassList(&n);
    for (unsigned i = 0; i < n; i++) {
        list(all[i], class_getName(all[i]), '-');
        list(object_getClass((id)all[i]), class_getName(all[i]), '+');
    }
    return 0;
}
