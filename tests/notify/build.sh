#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#   sh tests/notify/build.sh OUTDIR -> OUTDIR/notify (Mach-O x86_64; clang and ld64.lld; no Apple SDK)
set -e
N="${2:-notify}"; H="$(cd "$(dirname "$0")" && pwd)"; O="${1:-$H/out}"; mkdir -p "$O"
LLD=$(ls /usr/local/llvm*/bin/ld64.lld /usr/bin/ld64.lld* 2>/dev/null | tail -1)
CC=${CC:-cc}
S="$H/$N.c"; [ -f "$S" ] || S="$H/$N.m -fblocks -fobjc-runtime=macosx-12.0"
$CC --target=x86_64-apple-macosx12.0 -O1 -w -ffreestanding -fno-builtin -fno-stack-protector -c $S -o "$O/$N.o"
"$LLD" -arch x86_64 -platform_version macos 12.0 12.0 -e _main -undefined dynamic_lookup -o "$O/$N" "$O/$N.o" -L"$H/../../tools/cfcheck" -lSystem
rm "$O/$N.o"
