#!/bin/bash
# usage: runtest.sh PATCHSPEC [scripts...]
spec=${1:-all}; shift
cd "$(dirname "$0")"
files=${@:-corpus/c_*.txt}
fail=0
for f in $files; do
  b=${f%.txt}
  rm -f /tmp/out_$(basename $b).bin; timeout 900 harness/refh B32_TTS.DLL $f /tmp/out_$(basename $b).bin - "$spec" 2>/dev/null
  if cmp -s /tmp/out_$(basename $b).bin $b.ref; then echo "PASS $(basename $b)"; else echo "FAIL $(basename $b)"; python3 cmpref.py $b.ref /tmp/out_$(basename $b).bin $f | tail -12; fail=1; fi
done
exit $fail
