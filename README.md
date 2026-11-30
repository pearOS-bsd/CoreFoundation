# CoreFoundation

CoreFoundation (CF types, run loop, preferences, URLs, plists).

**Status: started, not usable yet; the image still uses Apple's CoreFoundation.**

| folder | what |
|---|---|
| `upstream/swift-corelibs-corefoundation` | the base: CoreFoundation 6.0 of swift-corelibs-foundation (newer than Apple's last `CF` drop) |
| `src/` | what that base lacks on a Mac: the toll-free bridge classes (`NSClasses.m`), `NSInvocation`, notification centre, ports, streams (from reef-src, BSD-3-Clause) |
| `patches/`, `compat/`, `build.conf` | changes to upstream files, headers, per-file flags |
| `tools/build.py` | build and compare with a Mac's CoreFoundation |

    python3 tools/build.py out --compare /path/to/your/Mac/CoreFoundation

## Where it stands (2026-12-01, against CoreFoundation of macOS 26.7.2 from the owner's shared cache)
* **Linux paths** (as in reef-src; `-U__APPLE__ -D__linux__`): 100 of 100 files compile and link.  2078 of Apple's 3074 exports (67 %).  Of the 996 missing: 368 `kCF*`/`NS*` constants and functions, 339 private `_CF*`, 171 public `CF*` (52 of them Pasteboard, 26 XML, 13 message port), 46 `__*`, 28 class symbols, 9 ivar offsets.  A name present does not mean it behaves like Apple's.
* **Mac paths** (`--apple-branches`, with the open SDK of pearOS-bsd/dyld): 87 of 100 compile; no link yet.  Left: `Foundation/NSAttributedString.h`, `mach-o/arch.h`, `sysdir.h`, `tzfile.h`, `asl.h`, availability macros (`CFBundle`, `CFPlatform`, `CFRuntime`), `CFRunLoop.c`, `CFMachPort` and `NSClasses.m` / `CFReefMisc.c` against the real headers; `CFURLCreateFilePathURL` is defined twice.

## What it needs, in order
1. all files on the Mac paths and a link (Mach run loop instead of epoll; no `reef_host_symbol`);
2. Mac services instead of in-process stand-ins: `cfprefsd` (CFPreferences), `distnoted` (distributed notifications), Mach `CFMessagePort`;
3. the missing symbols, and the locale and encoding tables from an open source (ICU);
4. behaviour tests against the Mac, then replacing the cache's copy (needs dyld to override it, or every library on disk: not studied).

## Upstream sources (starting point)
`upstream/` holds unmodified source of other open projects (see [PROVENANCE.md](PROVENANCE.md): origin, commit, licence), taken so that this repository starts from working code instead of from nothing.  Our own work goes beside it, not inside it.
The survey of the projects these come from: https://github.com/pearOS-bsd/docs/blob/main/development/EXISTING-PROJECTS.md
