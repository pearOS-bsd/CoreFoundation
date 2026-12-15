/* SPDX-License-Identifier: BSD-2-Clause */
/* crash handler for DYLD_INSERT_LIBRARIES: prints the frames of a crash with dladdr on stderr (run.sh build makes crash.dylib) */
typedef unsigned long u;
typedef struct { const char *fname; void *fbase; const char *sname; void *saddr; } Dl_info;
struct sa { void (*h)(int, void *, void *); unsigned mask; int flags; };
extern int sigaction(int, const struct sa *, struct sa *);
extern int dladdr(const void *, Dl_info *);
extern int dprintf(int, const char *, ...);
extern void _exit(int);
static void one(u pc) { Dl_info i; if (dladdr((void *)pc, &i) && i.fname) dprintf(2, "  %lx %s %s+%lu\n", pc, i.fname, i.sname ? i.sname : "?", i.sname ? pc - (u)i.saddr : pc - (u)i.fbase); else dprintf(2, "  %lx ?\n", pc); }
static void h(int s, void *si, void *uc)
{
	/* ucontext: onstack, sigmask, stack{sp,size,flags}, link, mcsize, mcontext* ; mcontext64: es(16 bytes), ss: rax rbx rcx rdx rdi rsi rbp rsp r8.. r15 rip */
	u *mc = *(u **)((char *)uc + 48);
	u *ss = mc + 2;
	dprintf(2, "signal %d rip %lx addr %lx rdi %lx rsi %lx\n", s, ss[16], mc[1], ss[4], ss[5]);
	one(ss[16]);
	one(*(u *)ss[7]);
	u *fp = (u *)ss[6];
	for (int i = 0; i < 25 && fp && !((u)fp & 7) && (u)fp > 0x1000; i++) { one(fp[1]); if ((u *)fp[0] <= fp) break; fp = (u *)fp[0]; }
	_exit(99);
}
__attribute__((constructor)) static void init(void) { struct sa a = { h, 0, 0x40 /* SA_SIGINFO */ }; sigaction(11, &a, 0); sigaction(10, &a, 0); sigaction(4, &a, 0); sigaction(5, &a, 0); }
