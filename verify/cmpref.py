#!/usr/bin/env python3
"""Compare two harness output files record by record. usage: cmpref.py A B [script]"""
import sys
def recs(p):
    d = open(p, 'rb').read(); i = 0; r = []
    while i < len(d):
        j = d.index(b'\n', i); h = d[i:j].decode('latin1'); i = j + 1
        t = h.split()
        if t[0] in 'SPU':
            n = int(t[1]); r.append((h, d[i:i + n])); i += n
        else:
            r.append((h, b''))
    return r
a, b = recs(sys.argv[1]), recs(sys.argv[2])
script = [l for l in open(sys.argv[3]).read().split('\n') if l.split(' ')[0] in ('say', 'ph', 'ued', 'get')] if len(sys.argv) > 3 else None
bad = 0
for k in range(max(len(a), len(b))):
    if k >= len(a) or k >= len(b) or a[k] != b[k]:
        bad += 1
        if bad <= 5:
            ha = a[k][0] if k < len(a) else None; hb = b[k][0] if k < len(b) else None
            extra = ''
            if k < len(a) and k < len(b) and a[k][0] == b[k][0]:
                x, y = a[k][1], b[k][1]
                i = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
                extra = 'first diff byte %d' % i
            print('record %d: %s | %s %s' % (k, ha, hb, extra))
            if script and k < len(script): print('   input:', script[k][:150])
print('%d records, %d differ' % (max(len(a), len(b)), bad))
sys.exit(1 if bad else 0)
