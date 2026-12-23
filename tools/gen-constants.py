#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause
import struct,os,re,sys
# usage: tools/gen-constants.py APPLE_COREFOUNDATION MISSING_LIST (llvm-nm in PATH) > src/CFPearConstants.c ; APPLE_COREFOUNDATION is the owner's own copy, never in the repository
d=open(sys.argv[1],'rb').read()
n=struct.unpack_from('<I',d,16)[0];off=32;segs=[]
for i in range(n):
    c,s=struct.unpack_from('<II',d,off)
    if c==0x19: vm,vs,fo,fs=struct.unpack_from('<QQQQ',d,off+24);segs.append((vm,vs,fo,fs))
    off+=s
def rd(v,l):
    for vm,vs,fo,fs in segs:
        if vm<=v<vm+vs and v-vm<fs: return d[fo+v-vm:fo+v-vm+l]
addr={p[2]:int(p[0],16) for p in (l.split() for l in os.popen('llvm-nm '+sys.argv[1])) if len(p)==3}
def ptr(q): return 0x7ff800000000+(q&0xffffffff) if q else 0
good={};bad=[]
for name in open(sys.argv[2]).read().split():
    if name.startswith('_OBJC') or not (name.startswith('_k') or name.startswith('__k') or name.startswith('_NS') or name.startswith('__NS')): bad.append(name); continue
    b=rd(addr[name],8)
    if not b: bad.append(name); continue
    p=ptr(struct.unpack('<Q',b)[0]); s=rd(p,32) if p else None
    if not s: bad.append(name); continue
    isa,fl,sp,ln=struct.unpack('<4Q',s)
    if fl&0xffff not in (0x7c8,0x7d0) or ln>300: bad.append(name); continue
    raw=rd(ptr(sp),ln*(2 if fl&0xffff==0x7d0 else 1))
    text=raw.decode('utf-16-le' if fl&0xffff==0x7d0 else 'ascii')
    good[name]=text
print(len(good),len(bad),' '.join(bad),file=sys.stderr)
def lit(t): return '"'+t.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')+'"'
print('''// SPDX-License-Identifier: BSD-2-Clause
// The string constants that Apple's CoreFoundation exports and the 6.0 base lacks: interface facts (name and value), read from the
// CoreFoundation of macOS 26 by tools/gen-constants.py.
#include <CoreFoundation/CoreFoundation.h>
#define EXPORT __attribute__((visibility("default")))
''')
for i,(name,t) in enumerate(sorted(good.items())):
    print(f'EXPORT const CFStringRef pear_const_{i} __asm__("{name}") = (CFStringRef)__builtin___CFStringMakeConstantString({lit(t)});')
