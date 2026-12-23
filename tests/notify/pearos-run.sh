#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# On pearOS (darwinator with the Mac cache), as root, only when no launchd runs:
#   sh tests/notify/pearos-run.sh FRAMEWORKDIR NOTIFY_PROGRAM DAEMONDIR
# A private launchd serves notifyd and distnoted of pearOS (DAEMONDIR = the build folder of the repository d), then the program runs
# with Apple's CoreFoundation and with the one in FRAMEWORKDIR; the outputs are compared.
FW="$1"; P="$2"; D="$3"; O=$(mktemp -d /tmp/cfrun.XXXXXX)
sh "$(dirname "$0")/pearos-exec.sh" "$D" "
    timeout 60 '$P' > $O/apple.txt 2>&1; echo apple: status \$?
    DYLD_FRAMEWORK_PATH='$FW' PEAR_CF_TRACE=1 timeout 60 '$P' > $O/ours.txt 2>&1; echo ours: status \$?"
cat "$O/apple.txt"; echo "--- diff apple ours"; diff "$O/apple.txt" "$O/ours.txt"
