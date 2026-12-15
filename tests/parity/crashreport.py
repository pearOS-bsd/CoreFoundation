# SPDX-License-Identifier: BSD-2-Clause
# prints the crashing thread of macOS crash reports (.ips): crashreport.py FILE...
import json, sys
for f in sys.argv[1:]:
    head, body = open(f).read().split("\n", 1)
    b = json.loads(body)
    print("==", f, b.get("procName"), b.get("exception"), b.get("termination"))
    imgs = b["usedImages"]
    for th in b["threads"]:
        if th.get("triggered"):
            for fr in th["frames"][:25]:
                i = imgs[fr["imageIndex"]]
                print("  ", i.get("name"), fr.get("symbol"), fr["imageOffset"])
