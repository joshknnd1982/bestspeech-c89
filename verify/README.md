# Verifying against the original DLL

These are the tools used to port and check the engine.  They need the
original `B32_TTS.DLL` (not included) and an x86 Linux host with a 32-bit
capable gcc (`gcc -m32`, i.e. the multilib packages) and Python 3.

## Setup

```sh
cp /path/to/B32_TTS.DLL verify/
cd verify
mkdir -p corpus && cp ../tests/scripts/*.txt corpus/
cd harness
make gen        # regenerate tables/globals/hybrid map from the DLL (into ../src)
make            # builds ref (DLL only) and refh (DLL + C hybrid)
cd ..
```

`make gen` rewrites `src/bst_tables.[ch]`, `src/bst_dict1..4.c`,
`src/bst_glob.[ch]` and the hybrid link map from the DLL; the result is
identical to the shipped files.

## Reference output

```sh
python3 mkref.py corpus/*.txt          # runs the DLL, writes corpus/*.ref
sha256sum corpus/c_say.ref             # same digests as tests/expected/*.sha256
```

`mkref.py` drops script lines that crash the DLL and logs them to
`corpus/crashers.txt`.

## Comparisons

```sh
./runtest.sh all            # hybrid: every ported function patched into the DLL
./runtest.sh f0f010         # hybrid: only one function patched
(cd .. && make) && ./runlib.sh   # native library vs .ref
```

Each prints `PASS`/`FAIL` per script; on failure `cmpref.py` shows the first
differing record.  `bisect.sh` narrows a failing hybrid run down to a
function.

## Script format

One command per line:

| command | meaning |
|---|---|
| `say TEXT` | speak (TtsWav); output record `S len bits` + PCM |
| `set ID V` / `get ID` | bstSetParams / bstGetParams; `get` writes `G value` |
| `bits 8\|16` | sample size |
| `ph MODE LEN TEXT` | GetPhBuf; record `P len` + text |
| `ued LEN WORD\|TEXT` | BldUedEntry; record `U len` + text |

## Other tools

* `show.py ADDR…` – disassembly of a function with switch tables decoded
* `grefs.py`, `reach.py` – global cross-references and call reachability
* `gen*.py` – table/globals/thunk generators and corpus generators
* `NOTES.md` – reverse-engineering notes on the DLL's structure
