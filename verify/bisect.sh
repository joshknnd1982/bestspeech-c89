#!/bin/bash
# usage: bisect.sh SCRIPT  -> patch each ported function alone; report those that change output
cd "$(dirname "$0")"
s=$1; b=/tmp/bis_ref.bin
harness/ref B32_TTS.DLL $s $b - 2>/dev/null
for a in $(grep -o '0x1[0-9a-f]*u' harness/hybrid_map.c | tr -d u | sed 's/^0x//'); do
  timeout 60 harness/refh B32_TTS.DLL $s /tmp/bis_out.bin - $a 2>/dev/null
  if ! cmp -s /tmp/bis_out.bin $b; then echo "BAD $a $(grep -o "0x$a[^,]*, (void \*)[a-z0-9_]*" harness/hybrid_map.c | awk '{print $NF}')"; fi
done
