#!/usr/bin/env python3
"""Build .ref/.frm for corpus scripts, removing lines that crash the original
DLL (logged to corpus/crashers.txt). usage: mkref.py script..."""
import subprocess, sys, os
DLL = 'B32_TTS.DLL'
def run(lines, out='/tmp/mk.bin', frm='-'):
    open('/tmp/mk.txt', 'w').write('\n'.join(lines) + '\n')
    r = subprocess.run(['harness/ref', DLL, '/tmp/mk.txt', out, frm], capture_output=True, timeout=900)
    return r.returncode == 0
for path in sys.argv[1:]:
    lines = [l for l in open(path).read().split('\n') if l]
    removed = []
    while not run(lines):
        lo, hi = 1, len(lines)          # smallest crashing prefix length
        while lo < hi:
            mid = (lo + hi) // 2
            if run(lines[:mid]): lo = mid + 1
            else: hi = mid
        removed.append(lines[lo - 1]); del lines[lo - 1]
    if removed:
        open(path, 'w').write('\n'.join(lines) + '\n')
        with open(os.path.join(os.path.dirname(path), 'crashers.txt'), 'a') as f:
            for l in removed: f.write(l + '\n')
    b = path[:-4]
    assert run(lines, b + '.ref', b + '.frm')
    print('%s: %d lines, %d crashers removed' % (path, len(lines), len(removed)))
