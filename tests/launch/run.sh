#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# On a Mac with a graphical session: start a small Cocoa application on our CoreFoundation, directly and with open (LaunchServices).
#   sh run.sh FWDIR      FWDIR holds our CoreFoundation.framework
H="$(cd "$(dirname "$0")" && pwd)"
FW="$(cd "$1" && pwd)" || exit 2
T="$(mktemp -d)" || exit 2
A="$T/oapp.app"
mkdir -p "$A/Contents/MacOS"
cat > "$A/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>oapp</string><key>CFBundleIdentifier</key><string>org.pearos.oapp</string><key>CFBundlePackageType</key><string>APPL</string></dict></plist>
P
cc -w -framework Cocoa "$H/oapp.m" -o "$A/Contents/MacOS/oapp" && codesign -f -s - "$A" || exit 2
r=0
DYLD_FRAMEWORK_PATH="$FW" "$A/Contents/MacOS/oapp" "$T/direct.log" > "$T/direct.err" 2>&1
open -n -W --env DYLD_FRAMEWORK_PATH="$FW" "$A" --args "$T/open.log" > "$T/open.err" 2>&1
for m in direct open; do
	if grep -q didFinishLaunching "$T/$m.log" 2>/dev/null; then
		echo "PASS launch $m"
	else
		echo "FAIL launch $m"; cat "$T/$m.log" "$T/$m.err"; r=1
	fi
done
exit $r
