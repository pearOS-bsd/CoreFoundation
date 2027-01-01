#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Parity tests of CoreFoundation.
#   sh run.sh build OUT             on a Mac: compile the programs with the Mac's SDK
#   sh run.sh run BIN OUT [FWDIR]   run them; FWDIR holds our CoreFoundation.framework (DYLD_FRAMEWORK_PATH); without it: Apple's
#   sh run.sh compare APPLE OURS    line-by-line comparison of two runs: per program, lines of Apple's output that ours repeats
H="$(cd "$(dirname "$0")" && pwd)"
TESTS="types strings plist collections dates url runloop bundle spi urlenum files encodings enc8 spi2 pasteboard urlspi spi3 spi4 urlres classes fileref spi5 spi6 spi7 spi8 spi9 spi10 spi11 spi12 bridge tzname statdir uba cls spi13 spi14 spi15 constants"
case "$1" in
build)
	mkdir -p "$2"
	for t in $TESTS; do
		[ -f "$H/$t.c" ] || continue
		cc -arch x86_64 -mmacosx-version-min=12.0 -w -fblocks -o "$2/$t" "$H/$t.c" -framework CoreFoundation -licucore -lobjc || exit 1
	done
<<<<<<< HEAD
	cp "$H/constants.txt" "$2/"
	for t in urlres classes spi9 spi10 bridge; do
=======
	for t in urlres classes spi9 spi10 spi14 bridge; do
>>>>>>> origin/main
		cc -arch x86_64 -mmacosx-version-min=12.0 -w -fblocks -fno-objc-arc -o "$2/$t" "$H/$t.m" -framework Foundation -framework CoreFoundation -lobjc || exit 1
	done
	cc -arch x86_64 -mmacosx-version-min=12.0 -w -dynamiclib -fno-omit-frame-pointer -o "$2/crash.dylib" "$H/crash.c" || exit 1 ;;
run)
	mkdir -p "$3"
	for t in $TESTS; do
		if [ -n "$4" ]; then
			DYLD_INSERT_LIBRARIES="$2/crash.dylib" DYLD_FRAMEWORK_PATH="$4" "$2/$t" > "$3/$t.out" 2> "$3/$t.err"
		else
			"$2/$t" > "$3/$t.out" 2> "$3/$t.err"
		fi
		echo $? > "$3/$t.status"
		echo "$t: status $(cat "$3/$t.status"), $(wc -l < "$3/$t.out") lines, $(grep 'CoreFoundation in use' "$3/$t.err")"
	done ;;
compare)
	total=0; same=0
	for t in $TESTS; do
		n=$(($(wc -l < "$2/$t.out")))
		m=$(diff "$2/$t.out" "$3/$t.out" 2>/dev/null | grep -c '^<')
		echo "$t: $((n - m)) of $n lines as Apple's (status $(cat "$3/$t.status" 2>/dev/null))"
		total=$((total + n)); same=$((same + n - m))
	done
	echo "TOTAL: $same of $total" ;;
*) echo "usage: run.sh build|run|compare ..."; exit 2 ;;
esac
