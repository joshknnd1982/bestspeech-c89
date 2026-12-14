#!/usr/bin/env python3
"""Enumerate the built-in dictionary (0x10030898) using the trie rules of 0x10001280."""
import struct, sys
d = open('B32_TTS.DLL', 'rb').read()
def rd(a, n):
    r = a - 0x10000000; return d[0x17800 + r - 0x20000: 0x17800 + r - 0x20000 + n]
def w16(a): return struct.unpack('<H', rd(a, 2))[0]
def s16(v): return v - 0x10000 if v & 0x8000 else v
nodes, aux, root, maxn, ent = 0x100308b0, 0x100347b4, 3634, 3735, 0x100347b8
t21320 = rd(0x10021320, 256)
code2ch = {}
for ch in range(256):
    c = t21320[ch]
    if c and c not in code2ch: code2ch[c] = ch
codes = sorted(code2ch)
out = []
def end_value(idx):
    nd = nodes + idx * 4; w = w16(nd); b2 = rd(nd + 2, 1)[0]
    if w & 0x8000: return w16(aux + s16(w) * 4 + 2)
    if b2 & 0x80: return 0
    return w
def walk(idx, word, depth):
    v = end_value(idx)
    if v: out.append((word, v))
    if depth > 30: return
    nd = nodes + idx * 4; w = w16(nd); b2 = rd(nd + 2, 1)[0]
    if w & 0x8000: base = w16(aux + s16(w) * 4)
    elif b2 & 0x80: base = w
    else: return
    for c in codes:
        n = (base + c) & 0xffff
        if n > maxn: continue
        if (rd(nodes + n * 4 + 2, 1)[0] & 0x7f) == c: walk(n, word + chr(code2ch[c]), depth + 1)
for c in codes:
    n = root + c
    if n <= maxn and (rd(nodes + n * 4 + 2, 1)[0] & 0x7f) == c: walk(n, chr(code2ch[c]), 1)
def entry(off):
    p = ent + off; b = []
    while True:
        x = rd(p, 1)[0]; b.append(x); p += 1
        if x & 0x80: break
    return b
conds = {}
for wd, v in out:
    for x in entry(v):
        if 0x5d <= (x & 0x7f) <= 0x72: conds.setdefault(x & 0x7f, []).append(wd)
print(len(out), 'entries', file=sys.stderr)
for k in sorted(conds): print(hex(k), len(conds[k]), conds[k][:12], file=sys.stderr)
open('dictwords.txt', 'w').write('\n'.join(w for w, v in out) + '\n')
