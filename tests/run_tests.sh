#!/bin/sh
# Run every test script through the library and compare the SHA-256 of the
# record stream with the digest of the original DLL's output.
#   run_tests.sh [DRIVER]
# 1. each script on its own, in a separate process;
# 2. all scripts in one process, each on its own engine, commands
#    interleaved (instances must not affect each other).
# With a threaded driver (make check-threads) step 2 runs every script on
# its own thread.
cd "$(dirname "$0")/.." || exit 2
RUN=${1:-build/bstrun}
if command -v sha256sum >/dev/null 2>&1; then SHA="sha256sum"; else SHA="shasum -a 256"; fi
TMP=${TMPDIR:-/tmp}/bst_check.$$
mkdir -p "$TMP" || exit 2
pass=0; fail=0
check() { # name file
    want=$(cat "tests/expected/$1.sha256")
    got=$($SHA < "$2" | cut -d' ' -f1)
    if [ "$got" = "$want" ]; then pass=$((pass + 1)); else fail=$((fail + 1)); echo "FAIL $3 $1"; fi
}
if [ "$RUN" = build/bstrun ]; then
    for s in tests/scripts/*.txt; do
        b=$(basename "$s" .txt)
        $RUN "$s" "$TMP/$b.out"
        check "$b" "$TMP/$b.out" single
    done
fi
set --
for s in tests/scripts/*.txt; do
    b=$(basename "$s" .txt)
    set -- "$@" "$s" "$TMP/$b.multi"
done
$RUN "$@"
for s in tests/scripts/*.txt; do
    b=$(basename "$s" .txt)
    check "$b" "$TMP/$b.multi" multi
done
rm -rf "$TMP"
echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
