#!/usr/bin/env python3
"""Hybrid builds: for every fXXXXX declared in bst_fe.h but not defined in
../src/*.c, emit an asm thunk jumping to the original DLL function."""
import re, glob
decl = set(re.findall(r'\b(f[0-9a-f]{5})\s*\(', open('../src/bst_fe.h').read()))
defined = set()
for p in glob.glob('../src/*.c'):
    defined |= set(re.findall(r'/\*@[0-9a-f]{5}\*/\s*(?:static\s+)?[\w \*]*?\b(f[0-9a-f]{5})\s*\(', open(p).read()))
out = ['    .text']
for f in sorted(decl - defined):
    out += ['    .globl %s' % f, '%s:' % f, '    jmp 0x100%s' % f[1:]]
open('harness/thunks.S', 'w').write('\n'.join(out) + '\n')
print('%d thunks, %d ported' % (len(decl - defined), len(defined)))
