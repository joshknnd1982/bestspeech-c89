#!/bin/bash
# usage: cmpdll.sh SCRIPT... : run each script through the original DLL and the native library and compare
cd "$(dirname "$0")"
for f in "$@"; do
  python3 mkref.py $f >/dev/null 2>&1
  b=${f%.txt}
  ../build/bstrun $f /tmp/cmp_lib.bin
  if cmp -s /tmp/cmp_lib.bin $b.ref; then echo "SAME $(basename $f)"; else echo "DIFF $(basename $f)"; python3 cmpref.py $b.ref /tmp/cmp_lib.bin $f | tail -4; fi
done
