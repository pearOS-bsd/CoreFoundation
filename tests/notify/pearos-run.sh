#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# On pearOS (darwinator with the Mac cache), as root, only when no launchd runs:
#   sh tests/notify/pearos-run.sh FRAMEWORKDIR NOTIFY_PROGRAM DAEMONDIR
# A private launchd serves notifyd and distnoted of pearOS (DAEMONDIR = the build folder of the repository d), then the program runs
# with Apple's CoreFoundation and with the one in FRAMEWORKDIR; the outputs are compared.
FW="$1"; P="$2"; D="$3"; J=$(mktemp -d /tmp/cfnotify.XXXXXX)
pgrep -f '/launchd/launchd' >/dev/null && { echo "a launchd runs already: not starting a second one"; exit 2; }
job() { # label program argument services...
    label=$1; program=$2; argument=$3; shift 3
    { printf '<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict><key>Label</key><string>%s</string>' "$label"
      printf '<key>ProgramArguments</key><array><string>%s</string><string>%s</string></array><key>MachServices</key><dict>' "$program" "$argument"
      for s in "$@"; do printf '<key>%s</key><true/>' "$s"; done
      printf '</dict><key>StandardErrorPath</key><string>%s/%s.log</string></dict></plist>\n' "$J" "$label"; } > "$J/$label.plist"
}
job com.pearos.t.distnoted.agent "$D/distnoted/out/distnoted" agent com.apple.distributed_notifications@Uv3
job com.pearos.t.distnoted.daemon "$D/distnoted/out/distnoted" daemon com.apple.distributed_notifications@0v3 com.apple.distributed_notifications@1v3
"$D/launchd/launchd" "$D/notifyd/notifyd" "$J"/*.plist > "$J/launchd.log" 2>&1 &
L=$!
sleep 3
timeout 60 "$P" > "$J/apple.txt" 2>&1; echo "apple: status $?"
DYLD_FRAMEWORK_PATH="$FW" PEAR_CF_TRACE=1 timeout 60 "$P" > "$J/ours.txt" 2>&1; echo "ours: status $?"
cat "$J/apple.txt"; echo "--- diff apple ours"; diff "$J/apple.txt" "$J/ours.txt"; r=$?
# only what this script started: the launchd and its children
pkill -P $L; kill $L
echo "logs in $J"
exit $r
