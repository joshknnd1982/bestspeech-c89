#!/bin/sh
# Test the NVDA driver on Linux against stand-in NVDA modules (fakenvda/):
# builds the engine and the driver interface as a shared library and loads
# it as lib/x64/bestspeech.dll.
set -e
cd "$(dirname "$0")"
CC=${CC:-cc}
rm -rf build && mkdir -p build/bestspeech/lib/x64
cp ../addon/synthDrivers/bestspeech/__init__.py build/bestspeech/
$CC -std=c89 -pedantic -Wall -Wextra -O2 -shared -fPIC -fvisibility=hidden \
    -o build/bestspeech/lib/x64/bestspeech.dll ../dll/bstnvda.c ../../src/*.c -lm
python3 test_driver.py
