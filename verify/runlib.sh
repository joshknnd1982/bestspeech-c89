#!/bin/bash
# usage: runlib.sh [scripts...] : run corpus scripts through the native library build and compare with .ref
cd "$(dirname "$0")"
files=${@:-corpus/c_*.txt}
fail=0
for f in $files; do
  b=${f%.txt}
  timeout 900 ../build/bstrun $f /tmp/lib_$(basename $b).bin
  if cmp -s /tmp/lib_$(basename $b).bin $b.ref; then echo "PASS $(basename $b)"; else echo "FAIL $(basename $b)"; python3 cmpref.py $b.ref /tmp/lib_$(basename $b).bin $f | tail -6; fail=1; fi
done
exit $fail
