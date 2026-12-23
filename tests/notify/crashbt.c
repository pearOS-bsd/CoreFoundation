// SPDX-License-Identifier: BSD-2-Clause
// DYLD_INSERT_LIBRARIES: the stack of a process that gets SIGSEGV, SIGBUS or SIGILL, on stderr (the Mach-O core dumps of pearOS
// have no debugger yet).
extern int backtrace(void **, int);
extern void backtrace_symbols_fd(void *const *, int, int);
extern void (*signal(int, void (*)(int)))(int);
extern void _exit(int);

static void crashed(int sig) {
    void *frames[48];
    backtrace_symbols_fd(frames, backtrace(frames, 48), 2);
    _exit(128 + sig);
}

__attribute__((constructor)) static void install(void) {
    signal(4, crashed);
    signal(10, crashed);
    signal(11, crashed);
}
