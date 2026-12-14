#!/bin/bash
# aggregate coverage of ported functions over all corpus scripts
cd "$(dirname "$0")"
rm -f /tmp/cov_*.txt
for f in corpus/c_*.txt; do b=$(basename $f .txt); harness/refh B32_TTS.DLL $f /tmp/o.bin - all /tmp/cov_$b.txt 2>/dev/null; done
cat /tmp/cov_c_*.txt | awk '{c[$1]+=$2} END {for (k in c) print c[k], k}' | sort -n
