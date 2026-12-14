#!/usr/bin/env python3
"""shrink.py FILE : minimise a one-line 'say' script that differs between DLL and hybrid (all patched)."""
import subprocess, sys
line = open(sys.argv[1]).read().rstrip('\n')[4:]
def bad(t):
    open('/tmp/sh.txt', 'w').write('say ' + t + '\n')
    subprocess.run(['harness/ref', 'B32_TTS.DLL', '/tmp/sh.txt', '/tmp/sh_r.bin', '-'], stderr=subprocess.DEVNULL)
    subprocess.run(['harness/refh', 'B32_TTS.DLL', '/tmp/sh.txt', '/tmp/sh_h.bin', '-', 'all'], stderr=subprocess.DEVNULL)
    return open('/tmp/sh_r.bin', 'rb').read() != open('/tmp/sh_h.bin', 'rb').read()
w = line.split(' ')
changed = True
while changed:
    changed = False
    for i in range(len(w)):
        t = w[:i] + w[i + 1:]
        if t and bad(' '.join(t)):
            w = t; changed = True; break
print(' '.join(w))
