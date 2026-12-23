#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#   sh tests/notify/plutil.sh PLUTIL   -> the output of a fixed set of plutil commands (run it twice, with and without DYLD_FRAMEWORK_PATH)
P="$1"; D=$(mktemp -d /tmp/plt.XXXXXX); cd "$D" || exit 1
cat > a.plist <<'X'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>name</key><string>pear &amp; "quoted"</string><key>n</key><integer>5</integer><key>big</key><integer>12345678901234</integer>
<key>r</key><real>2.5</real><key>yes</key><true/><key>d</key><data>AAECAw==</data><key>when</key><date>2026-12-23T10:00:00Z</date>
<key>list</key><array><string>a</string><integer>1</integer><array/><dict/></array>
</dict></plist>
X
run() { echo "== $*"; "$P" "$@" 2>&1 | grep -v '^objc\|^cf-stub'; }
run -lint a.plist
run -p a.plist
run -convert binary1 -o b.plist a.plist
run -p b.plist
run -convert xml1 -o - b.plist
run -convert json -o - a.plist
run -extract list json -o - a.plist
run -extract name raw -o - a.plist
run -replace n -integer 7 -o c.plist a.plist
run -extract n raw -o - c.plist
run -insert extra -string v c.plist
run -remove d c.plist
run -p c.plist
echo '{"k":[1,2,{"x":null}]}' > j.json
run -convert xml1 -o - j.json
run -p j.json
run -lint missing.plist
cd /; rm -rf "$D"
