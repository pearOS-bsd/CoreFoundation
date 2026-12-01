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
* **Mac paths** (`--apple-branches`, the target for pearOS): 105 of 105 files compile and link; every external symbol (521) is found in the system's libraries; **it loads on pearOS and passes `tools/cfcheck`** (strings, numbers, arrays, dictionaries, binary property list round trip), as Apple's does.  2152 of Apple's 3074 exports (70 %).  Mach ports, message ports and XML are Apple's own sources (`upstream/CF`, patched to the 6.0 runtime base: `patches/CF_*.patch`).
* **Linux paths** (as in reef-src, kept building): 102 of 102, 2078 exports.
* Built on FreeBSD with dyld's open header tree:

      python3 tools/build.py out --apple-branches --work /root/oss --install-name /tmp/pearCF     # /root/oss: after dyld/tools/sdk/build-dyld.sh
      sh tools/cfcheck/build.sh out && out/cfcheck /tmp/pearCF                                    # on pearOS

  A name present does not mean it behaves like Apple's.  Not tested: run loop, Mach ports, preferences, notifications, bundles, the Objective-C bridge.

## What it needs, in order
1. behaviour tests against the Mac for run loop, ports, preferences, bundles, the bridge;
2. `cfprefsd` (CFPreferences is the 6.0 base's file code), `distnoted` (notification centre is in-process), NSMachPort bridging;
3. the 922 missing exports; Pasteboard, the locale and encoding tables from open sources;
4. taking the cache's place: dyld has to override the cached CoreFoundation (or every library on disk).  Not studied.  **The image still uses Apple's.**

## Upstream sources (starting point)
`upstream/` holds unmodified source of other open projects (see [PROVENANCE.md](PROVENANCE.md): origin, commit, licence), taken so that this repository starts from working code instead of from nothing.  Our own work goes beside it, not inside it.
The survey of the projects these come from: https://github.com/pearOS-bsd/docs/blob/main/development/EXISTING-PROJECTS.md
