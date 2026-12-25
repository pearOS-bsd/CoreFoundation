# CoreFoundation

CoreFoundation (CF types, run loop, preferences, URLs, plists).

**Status: loads and runs in place of Apple's on macOS 15 (94.6 % of the parity output lines identical); the image still uses Apple's CoreFoundation.**

| folder | what |
|---|---|
| `upstream/swift-corelibs-corefoundation` | the base: CoreFoundation 6.0 of swift-corelibs-foundation (newer than Apple's last `CF` drop) |
| `src/` | what that base lacks on a Mac (own files: `CFPearSPI.c`, `CFURLEnumerator.c`, BSD-2-Clause): the toll-free bridge classes (`NSClasses.m`), `NSInvocation`, notification centre, ports, streams (from reef-src, BSD-3-Clause) |
| `patches/`, `compat/`, `build.conf` | changes to upstream files, headers, per-file flags |
| `tools/build.py` | build and compare with a Mac's CoreFoundation |
| `tests/parity` | the same programs with Apple's CoreFoundation and with ours, outputs compared (CI `parity`) |

    python3 tools/build.py out --compare /path/to/your/Mac/CoreFoundation

## Where it stands (2026-12-15): ours in place of Apple's on a Mac
The goal is a CoreFoundation that can take the place of Apple's on macOS without anyone noticing.  Measured by running the **same programs with Apple's library and with ours** (`tests/parity`, CI `parity`):

* **Ours really replaces Apple's.**  On a macOS 15 x86_64 runner `DYLD_FRAMEWORK_PATH` makes dyld load our `CoreFoundation` in place of the shared cache's; the cached libraries (Foundation, ...) are rebound to ours (dyld says `symbol 'X' missing from root that overrides ...CoreFoundation` for every symbol of Apple's that they bind and ours lacks), and each test prints `CoreFoundation in use: <path>` (`dladdr`) to prove which one it got.
* **Result: 547 of 578 output lines identical** to Apple's (94.6 %), eleven programs (types, strings, property lists, collections, dates and formatters, URLs, run loop with timers, observers, sources, Mach ports, message ports, notification centre, file descriptors and streams, bundles and preferences, private interfaces, CFURLEnumerator, file calls), none crashes.  Run loop 38/38, URLs 43/43, CFURLEnumerator 97/97, private interfaces 86/86, file calls 10/10.
* **Exports: 2232 of Apple's 3074** (72.6 %; it was 2152).  Mach paths: 108 of 108 files compile.  Linux paths (CI `build`): 104 of 104.
* **What other libraries need:** loading ours under Apple's Foundation on macOS 15 leaves 124 symbols that cached libraries bind and ours lacks (it was 203 before `src/CFPearSPI.c`).  Of the 133 CoreFoundation symbols imported by the 37 programs of ours on the lab VM, 125 exist; missing: `NSMutableOrderedSet`, `_CFPrefSetInvalidPropertyListDeletionEnabled`, `_CFPreferencesCopyApplicationMap`, `_CFPreferencesCopyInUseContainerURLMatchingApplication`, `_CFPreferencesFlushCachesForIdentifier`, `_CFPrefsSetSynchronizeIsSynchronous`, `_CFPrefsSynchronizeForProcessTermination`, `_CFXPreferencesGetByHostIdentifierString`.
* **On pearOS** (darwinator, our dyld): the same programs run with ours (`p1` of `d/darwin/cfprefsd/test` gives the same output as with Apple's); the run loop test hangs on pearOS with Apple's library as well (kernel side, not CF).

What made the difference (all found by the parity runs): `__CFInitialize` was never called at load on the Mac paths (no object had a class); static objects (allocators, booleans, numbers, null) had no class and the allocator took the CF allocator for a malloc zone (infinite recursion); thread data used key 0 (`pthread_getspecific(0)` answers the thread itself); the type identifiers of Mach port, message port and notification centre are the Mac's (36, 35, 52); small numbers keep their type.

### Tagged pointer strings and the stubs Foundation and AppKit import (2026-12-24)
* `src/CFPearTaggedString.m`: tagged strings bit for bit as macOS 26 x86_64 makes them (tag 2 with 8-, 6- and 5-bit packing, tag 0 for longer constant buffers); every short ASCII string of the system allocator is one.
* `src/CFPearSPI2.c` and the ends of `patches/CFString.c.patch`: 49 former stubs (strings and format validation, CFBundle localisation, display path components, the user's units, application version, error call stacks, exception operations, CF objects in XPC messages).
* `tests/parity/spi2.c`: 172 of the lines are the same as Apple's on macOS 26.7.2 except 7 (a positional and a `%ld` format validation that Apple accepts, the description of preference strings and of an array).
* `src/CFPearPasteboard.c` (2026-12-24): the 35 `CFPasteboard*` names, the client of `pboard` on Apple's wire.  `tests/parity/pasteboard.c` (207 lines)
  gives the same output with Apple's CoreFoundation and ours against Apple's `pboard` (macOS 26.7.2) and against ours (`d/darwin/pboard`, on the lab VM too).
  Not done: approval dialogs, sandbox extensions / security scope enforcement, pattern detection, universal clipboard, unique promise file names.
* `src/CFPearURLPrivate.c`: URL promises, security scope (kept, not enforced), `_CFRunLoopGetRunOptions`, `CFServiceControllerCanConnect`;
  `_CFStringValidateFormat` accepts the same pairs as macOS (every pair of conversions measured).
* The 33 names Foundation and AppKit still imported as stubs are real (`CFPearBidi.c`, `CFPearUText.c`, `CFPearServices.c`,
  `CFPearVolumeObserver.c`, `CFPearSPI3.c`, `CFPearPredicatePolicy.c` ...; `tests/parity/spi3.c`), 47 more in `CFPearSPI4.c`: stubs 303 -> 201.
* `src/CFPearURLResources.m`: resource values and bookmarks of file URLs through CoreServicesInternal, with `NSURL`'s methods for them
  (`tests/parity/urlres.m`).  Not done: resolving a bookmark.

### Class methods of Apple's CoreFoundation, file reference URLs (2026-12-24)
* `src/CFPearOrderedSet.m`, `CFPearCalendar.m`, `CFPearLocale.m`: NSOrderedSet, NSMutableOrderedSet, NSCalendar, NSDateComponents, NSLocale,
  NSTimeZone.  `tests/parity/classes.m`: 352 of 352 lines.  Methods missing by name: 1970 -> 1585 of 2785 (public classes: 269).
* `src/CFPearFileReference.c`: file reference URLs (`tests/parity/fileref.c`).  A moved file is not found through its bookmark yet.  Do not run
  `fileref` without an argument on a shared darwinator VM: see the `fsgetpath` bug in docs `COREFOUNDATION.md`, Round 12.

### Not done, with the reason (a name present is not behaviour)
* **Tagged dates and Foundation's own collection classes**: on the Mac `CFArrayCreate` and friends give `__NSArrayI` ... and dates are tagged pointers, so `CFCopyDescription`/`%@` of them is Foundation's text (`(\n    x,\n ...)`), ours is CF's (`<CFArray ...>`).  9 lines of the tests.  Needs the native classes (the Foundation repository).
* **Encodings**: Shift JIS, EUC-JP, GB 18030 ... fixed 2026-12-16 (buffer size, ICU 78 overflow, replacement per UTF-16 unit, accent dropping where macOS does it); 19 eight-bit encodings (Mac OS Arabic, Hebrew, Thai, Symbol, Croatian ..., ISO 8859-11/14/16) from tables (`src/CFPearEightBitTables.c`, `tools/gen-eightbit-tables.py`; `tests/parity/enc8.c` 77/77).  `tests/parity/encodings.c`: 546 of 663 lines identical; all programs 1175 of 1318.  Still missing: Mac Japanese, Chinese, Korean, Tibetan and the 13 CF numbers of Shift JIS/Big 5/EUC variants.  Details: docs `COREFOUNDATION.md`.
* **Error descriptions of NSError domains** (Cocoa 3840 text, POSIX failure reason): Foundation's `-localizedDescription` is not reached from CFError of ours; 4 lines.
* **Preferences** are the 6.0 base's file code, not `cfprefsd`: on macOS `CFPreferencesAppSynchronize` answers 0 and **no plist file is written** (Apple's writes `~/Library/Preferences/<id>.plist`), although the calls under it (`mkstemp`, `CFURLWriteDataAndPropertiesToResource`, plist bytes, destroy) answer exactly as Apple's (`tests/parity/files.c`, 10/10); on pearOS the file is written.  Cause not found; the preferences calls of NSUserDefaults (`_CFXPreferences*`, `_CFPrefs*`) and the container variants (container ignored) are partly missing.
* `CFNotificationCenter` is the old in-process one: Foundation's new `NSNotificationCenter` binds `_CFXNotification*` (11 functions) which are missing.
* Other missing private interfaces are listed by `tests/parity` runs (CI artifact `parity-ours/ours/*.err`).  Some classes that Apple's CF carries (the compiler's constant classes, NSSharedKeySet) lack their methods.
* Values that differ by data only: 7 Unicode character-set counts (Unicode version), time zone abbreviation (`EET` against `GMT+2`), `CFNumberGetValue` lossy conversions (65536 to SInt8 answers true on the Mac), an empty array is not a shared object.
* Not tested here: the Mac VM (locked by another run, 5 GB free; the macOS runner is the reference), arm64, macOS 26 (the runner is macOS 15).

### Run it
    sh tests/parity/run.sh build bin                  # on a Mac: compile the programs with its SDK
    sh tests/parity/run.sh run bin apple              # with Apple's CoreFoundation
    sh tests/parity/run.sh run bin ours /path/fw      # with ours: fw/CoreFoundation.framework (DYLD_FRAMEWORK_PATH); also on pearOS with binaries built on the Mac
    sh tests/parity/run.sh compare apple ours
For a root without the dyld cache the load commands must name what CF calls: `--apple-branches --install-name /System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation --syslibroot ROOT --needed ROOT/usr/lib/libSystem.B.dylib --needed ROOT/usr/lib/libobjc.A.dylib --needed ROOT/usr/lib/libicucore.A.dylib`.

CI `parity` does all of it (builds ours on FreeBSD against the open header tree, runs both on a macOS runner, prints crash reports).  `CF_WARN_IMPLICIT=1 python3 tools/build.py ...` lists calls without a declaration (a pointer result would be cut to an int).

## Upstream sources (starting point)
`upstream/` holds unmodified source of other open projects (see [PROVENANCE.md](PROVENANCE.md): origin, commit, licence), taken so that this repository starts from working code instead of from nothing.  Our own work goes beside it, not inside it.
The survey of the projects these come from: https://github.com/pearOS-bsd/docs/blob/main/development/EXISTING-PROJECTS.md
