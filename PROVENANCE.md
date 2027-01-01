# Provenance — what was taken from other projects

Everything under `upstream/` is unmodified source of other open projects, copied for study and as the starting point of our implementation.  Each folder keeps the licence files it came with.  Our own changes are made outside `upstream/` (or marked in the file).  Sources only: binary files and files over 1 MB were left out.

| folder | origin | commit | licence | files |
|---|---|---|---|---|
| `upstream/CF` | apple-oss-distributions/CF | `dc54c6b` | APSL 2.0 (CF of 2021, the last published) | 166 (5259 KB) |
| `upstream/hfs` | apple-oss-distributions/hfs, `lib_fsck_hfs/dfalib/CaseFolding.h` (the case folding table of `_CFStringCompareForHFS`) | `d1bac2f` | APSL 1.1 (header), APPLE_LICENSE | 2 |
| `upstream/ravynos-CoreFoundation` | ravynsoft/ravynos Frameworks/CoreFoundation | `60aa4ff4` | APSL 2.0 (CFLite) with ravynOS changes | 173 (5285 KB) |
| `upstream/swift-corelibs-corefoundation` | swiftlang/swift-corelibs-foundation, `Sources/CoreFoundation` (copied from pearOS-bsd/reef-src) | `swift-6.0-RELEASE` / `59e67895` | Apache-2.0 with Runtime Library Exception | one file over 1 MB kept (the build needs it: `CFUniCharBitmapData.inc.h`) |
| `upstream/swift-foundation-icu` | swiftlang/swift-foundation-icu, ICU 74 headers (copied from reef-src) | `swift-6.0-RELEASE` / `be50023b` | Unicode licence (ICU) in each header; package Apache-2.0 | headers only |
| `upstream/swift-corelibs-libdispatch-6.0` | swiftlang/swift-corelibs-libdispatch (copied from reef-src) | `swift-6.0-RELEASE` / `137b6cf3` | Apache-2.0 with Runtime Library Exception | headers and sources |

Not under `upstream/` and not BSD-2-Clause: `src/` comes from pearOS-bsd/reef-src, **BSD-3-Clause, Copyright 2026 Reion Wong** (reconstructed from the published BSD-3-Clause binaries of cutefish-reef 0.1~git20261123144101.f3c1807; see NOTICE).  `compat/`, `patches/`, `build.conf` and `tools/` are ours (the patched upstream files keep their notices).  Left out on purpose: `CFLocaleNames.c`, `CFTableEncodings.c` and the patch that uses them, which wrap data tables cut out of the original binary at build time.


## src/CFPearEightBitTables.c (2026-12-16)
Numbers (byte to UTF-16) taken with `tools/gen-eightbit-tables.py` from the Unicode Consortium's published mapping tables: unicode.org/Public/MAPPINGS/VENDORS/APPLE (Mac OS Arabic, Hebrew, Devanagari, Gurmukhi, Gujarati, Thai, Symbol, Dingbats, Croatian, Icelandic, Romanian, Celtic, Gaelic, Farsi, Inuit, Cyrillic with the Ukrainian changes) and unicode.org/Public/MAPPINGS/ISO8859 (8859-11, 14, 16).  Only the code point numbers are kept; the files themselves (with their Apple and Unicode headers) are not in the repository.  Unicode Terms of Use: unicode.org/copyright.html.

## src/CFPearStringsDict.c
Ours (BSD-2-Clause): `.stringsdict` / `.loctable` entries with plural and device rules.  Behaviour observed on macOS
26.7.2 (`tests/parity` of Foundation, section `leftovers`).
