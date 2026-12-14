#!/usr/bin/env python3
"""Print engine functions with labels and decoded switch tables.
usage: show.py ADDR [ADDR...]   (hex, with or without 0x / 1000 prefix)"""
import re, sys, struct, bisect

DLL = open('B32_TTS.DLL', 'rb').read()
SECS = [(0x1000, 0x173e9, 0x400), (0x19000, 0, 0), (0x20000, 0x75219, 0x17800), (0x96000, 0x281c, 0x8cc00)]


def rd(addr, n):
    r = addr - 0x10000000
    for va, sz, off in SECS:
        if va <= r < va + sz:
            return DLL[off + r - va: off + r - va + n]
    return None


ins = []
for l in open('dis.txt'):
    m = re.match(r'^([0-9a-f]{8}):\s+(.*)$', l.rstrip('\n'))
    if m:
        ins.append((int(m.group(1), 16), m.group(2)))
addrs = [a for a, _ in ins]
funcs = sorted(int(l.split()[0], 16) for l in open('funcs.txt'))


def fend(f):
    i = bisect.bisect_right(funcs, f)
    return funcs[i] if i < len(funcs) else 0x100183e9


import subprocess
def disfun(f, e):
    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '-M', 'intel', '--start-address=%d' % f,
                          '--stop-address=%d' % e, 'B32_TTS.DLL'], capture_output=True, text=True).stdout
    r = []
    for l in out.split('\n'):
        m = re.match(r'^\s*([0-9a-f]{8}):\s+(.*)$', l.rstrip())
        if m: r.append((int(m.group(1), 16), m.group(2).strip()))
    return r


def show(f):
    e = fend(f)
    body = disfun(f, e)
    # discover jump tables
    tables = {}  # jmp addr -> (table, index-byte-table)
    datastart = e
    for k, (a, t) in enumerate(body):
        m = re.search(r'jmp\s+DWORD PTR \[(e..)\*4\+0x([0-9a-f]+)\]', t)
        if m:
            tbl = int(m.group(2), 16)
            # look back for bounds check and byte index table
            bound = None; btab = None; base = 0
            for a2, t2 in reversed(body[max(0, k - 8):k]):
                mm = re.search(r'cmp\s+e..,0x([0-9a-f]+)$', t2)
                if mm and bound is None: bound = int(mm.group(1), 16)
                mm = re.search(r'(?:mov\s+.l|movzx\s+e..),BYTE PTR \[e..\+0x(100[0-9a-f]{5})\]', t2)
                if mm: btab = int(mm.group(1), 16)
                mm = re.search(r'sub\s+e..,0x([0-9a-f]+)$', t2)
                if mm and base == 0: base = int(mm.group(1), 16)
                mm = re.search(r'(dec)\s+e..$', t2)
                if mm and base == 0: base = 1
            n = (bound or 0) + 1
            if btab:
                idx = list(rd(btab, n))
                ntarg = max(idx) + 1
                targ = struct.unpack('<%dI' % ntarg, rd(tbl, 4 * ntarg))
                cases = {}
                for v, ix in enumerate(idx):
                    cases.setdefault(targ[ix], []).append(v + base)
                datastart = min(datastart, tbl, btab)
            else:
                targ = struct.unpack('<%dI' % n, rd(tbl, 4 * n))
                cases = {}
                for v, tg in enumerate(targ):
                    cases.setdefault(tg, []).append(v + base)
                datastart = min(datastart, tbl)
            tables[a] = cases
    labels = set()
    for a, t in body:
        m = re.search(r'j[a-z]+\s+0x([0-9a-f]+)$', t)
        if m: labels.add(int(m.group(1), 16))
    for c in tables.values():
        labels.update(c.keys())
    print('==== func %x  (%d bytes)' % (f, e - f))
    for a, t in body:
        if a >= datastart: break
        if t == 'int3' or t.startswith('lea    ecx,[ecx+0x0]') or t == 'nop': continue
        if a in labels: print('L%x:' % (a & 0xfffff))
        t = re.sub(r'0x(100[0-9a-f]{5})\b', lambda m: ('L%x' % (int(m.group(1), 16) & 0xfffff)) if int(m.group(1), 16) in labels else m.group(0), t)
        print('   %05x  %s' % (a & 0xfffff, t))
        if a in tables:
            for tg, vs in sorted(tables[a].items(), key=lambda x: x[1][0]):
                print('            case %s -> L%x' % (','.join(hex(v) if v > 9 else str(v) for v in vs), tg & 0xfffff))


for x in sys.argv[1:]:
    v = int(x, 16)
    if v < 0x10000000: v += 0x10000000
    show(v)
