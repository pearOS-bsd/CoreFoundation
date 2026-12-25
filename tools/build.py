#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause
"""Build CoreFoundation (Mach-O x86_64) from build.conf, with no Apple SDK and no Apple or third-party binary.

    tools/build.py OUT [--compare APPLE_COREFOUNDATION] [--apple-branches [--work DIR]] [--sdk HEADERS]... [--cflag FLAG]... [--install-name PATH] [--needed DYLIB]... [--syslibroot ROOT]

OUT/CoreFoundation is linked with -undefined dynamic_lookup (what it still needs is listed in OUT/undefined.txt). With
--apple-branches the Linux switches of build.conf (-U__APPLE__ -D__linux__ -D__unix__) are left out, so the sources take
their Mac paths (Mach ports in the run loop): the goal for pearOS; it measures what is still missing for that. --work DIR is the work directory of dyld's tools/sdk/build-dyld.sh (its header trees): it gives the Mac-path build its
--sdk folders and flags (needs clang of llvm21 there).  --sdk names a header
tree used instead of compat/darwin (dyld/tools/sdk makes one from the open sources: WORK/sdk/usr/include). With
--compare the exports are checked against those of a Mac's CoreFoundation (a file the owner extracted from their own
shared cache, never kept here): OUT/missing.txt, OUT/extra.txt. Sources that do not compile are reported, not fatal.
CC, LD64, NM in the environment replace clang, ld64.lld, llvm-nm.
"""
import concurrent.futures, os, shlex, shutil, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def tool(env, *names):
    for n in (os.environ.get(env), *names):
        if n and shutil.which(n):
            return n
    sys.exit(f"no {env} found")


CC = tool("CC", "clang", "/usr/local/llvm21/bin/clang")
LD = tool("LD64", "ld64.lld", "ld64.lld-19", "ld64.lld-18", "/usr/local/llvm21/bin/ld64.lld", "/usr/lib/llvm-19/bin/ld64.lld", "/usr/lib/llvm-18/bin/ld64.lld")
NM = tool("NM", "llvm-nm", "llvm-nm-19", "llvm-nm-18", "/usr/local/llvm21/bin/llvm-nm")


def conf():
    c = {}
    for line in open(os.path.join(REPO, "build.conf")):
        line = line.split("#")[0].strip()
        if line:
            k, v = line.split("=", 1)
            c[k.strip()] = v.strip()
    return c


def exports(path):
    out = subprocess.run([NM, "-gU", "--format=just-symbols", path], capture_output=True, text=True, check=True).stdout
    return {s for s in out.split() if not s.endswith(":")}


def make_upward(path, name):
    """LC_LOAD_DYLIB of `name` becomes LC_LOAD_UPWARD_DYLIB (thin 64-bit Mach-O)."""
    data = bytearray(open(path, "rb").read())
    count, offset = int.from_bytes(data[16:20], "little"), 32
    for _ in range(count):
        command, size = int.from_bytes(data[offset:offset + 4], "little"), int.from_bytes(data[offset + 4:offset + 8], "little")
        if command == 0xC and data[offset + 24:offset + size].split(b"\0")[0] == name:
            data[offset:offset + 4] = (0x80000023).to_bytes(4, "little")
            open(path, "wb").write(data)
            return
        offset += size
    sys.exit("upward link: no load command for " + name.decode())


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    apple = sys.argv[sys.argv.index("--compare") + 1] if "--compare" in sys.argv else None
    c = conf()
    # --sdk may be given several times: the folders are searched in that order
    sdks = [sys.argv[i + 1] for i, a in enumerate(sys.argv) if a == "--sdk"]
    cflags = [sys.argv[i + 1] for i, a in enumerate(sys.argv) if a == "--cflag"]
    if "--work" in sys.argv:
        w = sys.argv[sys.argv.index("--work") + 1]
        sdks += [os.path.join(w, p) for p in ("libcxx-cfg/avail", "dyld-sdk/usr/include", "cctools/include", "Libc/stdtime/FreeBSD", "xnu/libsyscall/wrappers/libproc")]
        # the open headers: no bounds annotations, old C accepted (a wrong guess shows at the link), <stdatomic.h> of the compiler
        cflags += ["-DXNU_PLATFORM_MacOSX", "-U__LIBC_STAGED_BOUNDS_SAFETY_ATTRIBUTES", *([] if os.environ.get("CF_WARN_IMPLICIT") else ["-Wno-implicit-function-declaration"]), "-ffreestanding", "-include", "stdatomic.h"]
    sdks = sdks or [os.path.join(REPO, "compat", "darwin")]
    sdk = [x for d in sdks for x in ("-isystem", d)]
    work = os.path.join(out, "obj")
    shutil.rmtree(out, ignore_errors=True)
    overlay = os.path.join(work, "overlay")
    os.makedirs(overlay)
    resource = subprocess.run([CC, "-print-resource-dir"], capture_output=True, text=True, check=True).stdout.strip() + "/include"
    upstream = os.path.join(REPO, c["sourcedir"])

    def patched(source, patch, into):
        copy = os.path.join(into, os.path.basename(source))
        shutil.copy(source, copy)
        subprocess.run(["patch", "-s", "-p0", copy, patch], check=True)
        return copy

    pinc = os.path.join(REPO, "patches", "include")
    for h in sorted(os.listdir(pinc)):
        name = h[: -len(".patch")]
        for d in ("include", "internalInclude", "."):
            if os.path.exists(os.path.join(upstream, d, name)):
                patched(os.path.join(upstream, d, name), os.path.join(pinc, h), overlay)
                break

    def compile_one(item):
        n, s = item
        # CF:NAME is a file of Apple's CF (upstream/CF); it finds its own headers there first
        apple_cf = s.startswith("CF:")
        source = os.path.join(REPO, s) if s.startswith("src/") else os.path.join(REPO, "upstream", "CF", s[3:]) if apple_cf else os.path.join(upstream, s)
        extra = []
        if apple_cf:
            # alone in a folder: its #include "..." lines must find the headers of the 6.0 base, not the 2021 ones next to it (one runtime layout in the library)
            d = os.path.join(work, f"applecf_{n}")
            os.makedirs(d)
            extra = ["-iquote", upstream, "-I", os.path.join(REPO, "compat", "applecf")]
            source = shutil.copy(source, d)
            if os.path.basename(source).startswith("CFXML"):	# the XML parser's own headers: the 6.0 base has none
                for h in ("CFXMLNode.h", "CFXMLParser.h", "CFXMLInputStream.h"):
                    shutil.copy(os.path.join(REPO, "upstream", "CF", h), d)
        patch = os.path.join(REPO, "patches", os.path.basename(s).replace("CF:", "CF_") + ".patch")
        if os.path.exists(patch) and not s.startswith("src/"):
            d = os.path.join(work, f"patched_{n}")
            os.makedirs(d)
            extra = extra + ["-iquote", os.path.dirname(source)]
            source = patched(source, patch, d)
        obj = os.path.join(work, f"{n}_{os.path.basename(s.replace('CF:', 'CF_'))}.o")
        flags = shlex.split((c["cflags"] + " " + c.get("cflags." + s, "")).replace("$REPO", REPO))
        if "--apple-branches" in sys.argv:
            flags = [f for f in flags if f not in ("-U__APPLE__", "-D__linux__=1", "-D__unix__=1")]
            # the format calls whose arguments Apple changed: the 6.0 functions get other names, src/CFPearFormat.c has Apple's
            if s != "src/CFPearFormat.c":
                flags += ["-D_CFStringCreateWithFormatAndArgumentsReturningMetadata=__CFPear6_CreateMetadata",
                          "-D_CFStringCreateWithFormatAndArgumentsAux2=__CFPear6_CreateAux2", "-D_CFStringAppendFormatAndArgumentsAux2=__CFPear6_AppendAux2",
                          "-D__CFAllocatorRespectsHintZeroWhenAllocating=__CFPear6_RespectsHintZero"]
            flags += ["-DCF_APPLE_PATHS", "-I", os.path.join(REPO, "compat", "apple"), "-include", os.path.join(REPO, "compat", "apple", "prelude.h")]
            # compat/framework stands in for headers of the Linux build (sys/cdefs.h, pthread.h ...): they would hide the Darwin ones of --sdk
            linux = os.path.join(REPO, "compat", "framework")
            flags = [f for i, f in enumerate(flags) if not (f == "-isystem" and flags[i + 1:i + 2] == [linux]) and not (f == linux and flags[i - 1] == "-isystem")]
        flags += cflags
        cmd = [CC, "--target=x86_64-apple-macos" + c.get("minos", "11.0"), "-O2", "-nostdinc", *(["-Wno-everything", "-Wimplicit-function-declaration"] if os.environ.get("CF_WARN_IMPLICIT") else ["-w"]), "-iquote", os.path.dirname(source), *extra,
               "-I", overlay, *flags, *sdk, "-isystem", resource, "-c", source, "-o", obj]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if os.environ.get("CF_WARN_IMPLICIT"):	# CF_WARN_IMPLICIT=1: list the calls without a declaration (a pointer result is cut to an int)
            for line in r.stderr.splitlines():
                if "undeclared function" in line: print("IMPLICIT", s, line[:240])
        return s, obj if not r.returncode else None, r.stderr

    sources = c["sources"].split()
    if "--apple-branches" in sys.argv:
        drop = c.get("apple-remove", "").split()
        sources = [x for x in sources if x not in drop] + c.get("apple-add", "").split()
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        results = list(pool.map(compile_one, enumerate(sources)))
    objects = [o for _, o, _ in results if o]
    # names of Apple's CoreFoundation that nothing here defines yet: one stub each (returns 0, PEAR_CF_TRACE=1 prints the first call), listed in OUT/stubs.txt
    stub_list = os.path.join(REPO, "stubs", "functions.txt")
    if "--apple-branches" in sys.argv and "--no-stubs" not in sys.argv and os.path.exists(stub_list):
        defined = set()
        for o in objects:
            defined |= exports(o)
        names = [n for n in open(stub_list).read().split() if n not in defined]
        stub_c = os.path.join(work, "stubs.c")
        with open(stub_c, "w") as f:
            f.write("extern void __CFPearStubHit(const char *);\n")
            for i, n in enumerate(names):
                f.write(f'long __pear_stub_{i}(void) __asm__("{n}"); long __pear_stub_{i}(void) {{ static char hit; if (!hit) {{ hit = 1; __CFPearStubHit("{n[1:]}"); }} return 0; }}\n')
        stub_o = os.path.join(work, "stubs.o")
        r = subprocess.run([CC, "--target=x86_64-apple-macos" + c.get("minos", "11.0"), "-O1", "-w", "-ffreestanding", "-c", stub_c, "-o", stub_o], capture_output=True, text=True)
        if r.returncode:
            sys.exit("stubs: " + r.stderr[-500:])
        objects.append(stub_o)
        open(os.path.join(out, "stubs.txt"), "w").write("\n".join(names) + "\n")
        print(f"stubs: {len(names)} names answer 0 (listed in stubs.txt)")
    failed = [(s, e) for s, o, e in results if not o]
    for s, e in failed:
        first = next((l for l in e.splitlines() if "error" in l), e[:200])
        print(f"FAILED {s}: {first[:200]}")
    print(f"compiled: {len(objects)} of {len(sources)}")

    dylib = os.path.join(out, "CoreFoundation")
    # under Apple's Foundation: Apple's CoreFoundation links it "upward" (its classes are the superclasses of some of CoreFoundation's: NSNumber,
    # NSString, NSValue), so a program that links CoreFoundation only has them too.  ld64.lld has no upward link: a normal one is made
    # (against compat/tbd, which lists no symbol) and the load command is changed afterwards.
    upward = "-DPEAR_APPLE_FOUNDATION" in cflags
    needed = ["-needed_library", os.path.join(REPO, "compat", "tbd", "Foundation.tbd")] if upward else []
    # --needed DYLIB (repeatable): load commands for what a root without the dyld cache must load with us (libSystem, libobjc, libicucore); without them the
    # names are looked up flat and only what is already in the process answers
    needed += [x for i, a in enumerate(sys.argv) if a == "--needed" for x in ("-needed_library", sys.argv[i + 1])]
    if "--syslibroot" in sys.argv:	# where libSystem.B's re-exported libraries are found
        needed += ["-syslibroot", sys.argv[sys.argv.index("--syslibroot") + 1]]
    r = subprocess.run([LD, "-arch", "x86_64", *needed, "-platform_version", "macos", c.get("minos", "11.0"), c.get("minos", "11.0"), "-dylib",
                        "-install_name", sys.argv[sys.argv.index("--install-name") + 1] if "--install-name" in sys.argv else c["id"], "-current_version", c["version"], "-compatibility_version", c["compat"],
                        "-undefined", "dynamic_lookup", "-o", dylib, *objects], capture_output=True, text=True)
    if r.returncode:
        print("link failed:\n" + r.stderr[-3000:])
        sys.exit(1)
    if upward:
        make_upward(dylib, b"/System/Library/Frameworks/Foundation.framework/Versions/C/Foundation")
    undefined = subprocess.run([NM, "-u", "--format=just-symbols", dylib], capture_output=True, text=True, check=True).stdout.split()
    open(os.path.join(out, "undefined.txt"), "w").write("\n".join(sorted(undefined)) + "\n")
    # the framework's Resources (Info.plist, the strings CFError shows): for the installer to put next to the binary
    shutil.copytree(os.path.join(REPO, "resources"), os.path.join(out, "Resources"), dirs_exist_ok=True)
    ours = exports(dylib)
    print(f"linked: {dylib}: {len(ours)} exports, {len(undefined)} undefined")
    if apple:
        theirs = exports(apple)
        open(os.path.join(out, "missing.txt"), "w").write("\n".join(sorted(theirs - ours)) + "\n")
        open(os.path.join(out, "extra.txt"), "w").write("\n".join(sorted(ours - theirs)) + "\n")
        print(f"Apple exports {len(theirs)}: ours has {len(theirs & ours)} of them ({100 * len(theirs & ours) // len(theirs)} %), {len(theirs - ours)} missing")


if __name__ == "__main__":
    main()
