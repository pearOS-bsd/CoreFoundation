#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# On pearOS, as root, only when no launchd runs:  sh tests/notify/pearos-exec.sh DAEMONDIR 'shell commands'
# A private launchd with notifyd, distnoted and cfprefsd of pearOS (DAEMONDIR = the build folder of the repository d) while the
# commands run; stopped afterwards (only what this script started).
D="$1"; J=$(mktemp -d /tmp/cfnotify.XXXXXX)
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
job com.pearos.t.cfprefsd.agent "$D/cfprefsd/out/cfprefsd" agent com.apple.cfprefsd.agent
job com.pearos.t.cfprefsd.daemon "$D/cfprefsd/out/cfprefsd" daemon com.apple.cfprefsd.daemon
"$D/launchd/launchd" "$D/notifyd/notifyd" "$J"/*.plist > "$J/launchd.log" 2>&1 &
L=$!
sleep 3
sh -c "$2"; r=$?
# everything this launchd started, also daemons that are no longer its children (a cfprefsd left behind writes its pending changes
# over the files of the next run): the ones whose job label is ours
sleep 1
pkill -TERM -P $L; sleep 1
for p in $(pgrep -f "$D/"); do procstat -e $p 2>/dev/null | grep -q "XPC_SERVICE_NAME=com.pearos.t\." && kill -9 $p; done
kill $L
echo "logs in $J"
exit $r
