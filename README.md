# BeSTspeech in portable C89

A reimplementation of the **BeSTspeech** text-to-speech engine
(`B32_TTS.DLL` V1.01, Berkeley Speech Technologies, 1995) as a
self-contained ANSI C (C89) library.  Given the same text and settings, it
produces the same PCM samples as the original DLL, byte for byte.

* 11025 Hz mono PCM, 16-bit signed little-endian (default) or 8-bit unsigned
* everything the original engine does: text normalisation (numbers, dates,
  times, money, abbreviations, spelling), the escape-command language
  (`~x] … ~p] … ~t]` user dictionary, phoneme input, rate/pitch/intonation
  commands, …), the built-in and compressed pronunciation dictionaries,
  morphology and letter-to-sound rules, stress, allophones, segment timing,
  intonation, pitch contours, LPC frame generation and the lattice
  synthesiser
* index marks for screen readers (the engine's own `~i<n>]` command,
  reported at its exact position in the audio)
* an NVDA add-on (`nvda/`) for 32-bit and 64-bit NVDA
* any number of independent engine instances (about 34 KB each), usable
  from different threads at the same time; the library has no writable
  global data
* no floating point, no OS calls, and no dynamic memory unless you ask for
  it (`bst_create`); about 9 000 lines of C
  plus 31 000 lines of generated data tables (the original's dictionaries,
  rules and coefficient tables)

## Build and test

```sh
make            # build/libbst.a, build/bstrun (test driver), build/say2wav (example)
make check      # run the 65 test scripts and compare with the original's output:
                #   each on its own, then all at once on separate engines, interleaved
make check-threads  # all 65 at once, each on its own thread (needs pthreads)
make check-nvda     # NVDA driver tests against stand-in NVDA modules (needs python3)
build/say2wav hello.wav "Hello, world. It's 10:45 and this costs \$3.50."
```

Any C89 compiler works; tested with gcc 13 and clang (`-std=c89 -pedantic
-Wall -Wextra`, no warnings) on x86-64, also under AddressSanitizer and
UndefinedBehaviorSanitizer.

## API (`src/bst.h`)

```c
#include "bst.h"

static int sink(void *user, const unsigned char *pcm, unsigned long nbytes)
{
    fwrite(pcm, 1, nbytes, (FILE *)user);
    return 0;                         /* nonzero stops speaking */
}

bst_engine *e = bst_create();                    /* bstCreate (malloc) */
bst_set_param(e, BST_PARAM_BITS, 16);            /* 8 or 16 */
bst_set_param(e, BST_PARAM_PITCH, 110);          /* base pitch, Hz */
bst_speak(e, "Good morning.", sink, stdout);     /* SayBstText / TtsWav */

char buf[301];
bst_phonemes(e, "Good morning.", 1, buf, 300);   /* GetPhBuf */
bst_build_ued_entry(e, "tomato", "toe mate oh", buf, 300); /* BldUedEntry */
bst_destroy(e);
```

Index marks, e.g. for a screen reader that needs to know how far the speech
has got:

```c
static int on_mark(void *user, unsigned value)
{
    printf("reached mark %u\n", value);   /* all audio before it is out */
    return 0;
}

bst_speak_marked(e, "First sentence. ~i1]Second ~i2]sentence.", sink, on_mark, stdout);
```

Without the heap, put an engine in memory of your own:

```c
static union { long l; void *p; unsigned char b[40000]; } mem;
bst_engine *e;
if (bst_engine_size() <= sizeof mem) e = bst_init(&mem);   /* no cleanup needed */
```

| function | original export | notes |
|---|---|---|
| `bst_create` / `bst_init` | `bstCreate` / `bstCreateTts` | new engine: allocated and initialised on the heap / in caller's memory; `bst_destroy` frees a `bst_create` engine |
| `bst_reset` | `bstCreate` on a live DLL | re-initialise an existing engine |
| `bst_speak` | `SayBstText`, `TtsWav` | PCM is delivered through the callback |
| `bst_speak_marked` | `TtsWav` + index notification | also reports `~i<n>]` index commands |
| `bst_abort` | `Shutup`, `bstShutup` | from the callback or any other thread |
| `bst_set_param` / `bst_get_param` | `bstSetParams` / `bstGetParams` | ids `0x101`–`0x104`, `0x1001` (sample size), read-only `1`–`9` |
| `bst_phonemes` | `GetPhBuf` | writes at most `len` characters **plus a NUL** |
| `bst_build_ued_entry` | `BldUedEntry` | |
| `bst_version` | `TtsVersion` | |

Every engine holds all of its state: settings, the user dictionary and
escape-command state persist between calls on that engine, as in the
original DLL, and never leak into another engine.  A new engine behaves
exactly like a freshly loaded DLL.  Different engines can be used on
different threads at the same time; one engine must not be used by two
threads at once, except `bst_abort`, which may be called from any thread
to stop the engine (it is picked up where the original processed its window
messages, between frames and while reading text).  Calling `bst_speak` or
`bst_phonemes` on an engine from inside its own callbacks is refused
(returns -1).

**Index marks.** The original engine passes a text command `~i<n>]` through
all its stages with the speech and hands it to its audio layer between the
frames where it was in the text. The 1995 DLL's notification hook for it was
empty. `bst_speak_marked` reports these marks through a callback (`n` as an
unsigned 16-bit value), after all audio before the mark. The audio is the
same as without a callback, only split at the marks. A mark placed directly
before a word doesn't change ordinary speech. Because the engine counts the
mark as an item in its phrase buffers, it can occasionally move a phrase
boundary next to long numbers or unusual punctuation, or when placed between
a word and a following bracket. `tests/marks.c` checks reporting, order and
identical audio on 340 utterances with 750 marks.

Differences in the API layer (the audio stream itself is unaffected):

* The DLL's `TtsWav` switches to 16-bit samples on its first call; here the
  sample size is simply a parameter (default 16).
* The DLL's `SetParams`/`GetParams` pass the *address* of the engine handle
  for id `0x1001`, so changing the sample size through them has no effect
  there; `bst_set_param` changes it.
* The Win32 wave-out layer (devices, buffer queueing, window messages) is not
  reproduced; the PCM stream is the concatenation of what the DLL passes to
  `waveOutWrite`.

## NVDA add-on

`nvda/` holds a synthesizer driver for the NVDA screen reader, with a small
C interface (`nvda/dll/bstnvda.c`) that is built together with `src/` into
`bestspeech.dll` for 32-bit and 64-bit NVDA. `nvda/build_addon.bat`
(Windows, MinGW-w64) or `nvda/build_addon.sh` (cross compilers) builds the
`.nvda-addon` package. It supports all speech settings (rate, pitch,
inflection, volume, head size, excitation, unvoiced volume, abbreviations,
phrase prediction), say all and indexing, capital pitch, character mode, and
audio through NVDA's `nvwave`. See `nvda/README.md`.

## How equivalence was established

The port was developed function by function against the original binary:

1. A small freestanding i386 PE loader (`verify/harness`) runs the original
   DLL on Linux with stub Win32 imports and captures what it writes to the
   wave-out device.  Test scripts (`say`, `set`, `bits`, `get`, `ph`, `ued`
   commands) produce a reference record stream.
2. In a *hybrid* build every ported C function is linked into the same
   process with all engine variables and tables pinned at their original
   addresses, and the DLL's entry points are patched to jump into the C code
   (individually or all at once).  The output must stay identical.
3. Finally the library is built natively (64-bit) and must reproduce the
   reference streams exactly (`tests/`), both one script per engine and
   with all scripts running at once on separate engines (interleaved, and
   on separate threads).

The test set (`tests/scripts`, 65 scripts, ~18 400 commands) covers plain
and random text, numbers and formats, all escape commands, phoneme input,
GetPhBuf at all detail levels, 8-bit output, parameter changes, the
built-in dictionary (every one of its 1 324 entries), user dictionary
construction up to overflow, ~6 000 inflected and invented words for the
morphology / letter-to-sound path, random bytes and random command soup.
The reference audio comes to about 4.6 hours (366 MB).  `tests/expected` holds
the SHA-256 of the original's output for each script, so `make check` needs
no DLL.

## Known divergences

The original reads uninitialised or unrelated memory in a few places.  Where
that memory has a well-defined content (variables that follow an array, the
original's addresses of table rows, zero-filled memory) the port reproduces
it.  Where it does not, the port substitutes a fixed value, and the output
can differ from the DLL:

* **Clause intonation types 0x16/0x17** (set by some escape commands, e.g.
  `~/` forms): when the last accented vowel is the clause's last vowel, the
  intonation pass (original `0x10013180`) reads a stack slot past its vowel
  table and writes through it.  The port skips that write.  Example:
  `tests/known_divergence.txt`.
* The pitch-contour pass (`0x100129c0`) reads an unset field of its last
  entry; the port uses 0.
* When the user dictionary's node table is almost full, its slot search reads
  past the table into variables, one of which is the caller's text pointer;
  the port reads it as 0.
* Inputs that crash or corrupt the original (e.g. extremely long clauses
  without punctuation overflowing its phoneme buffer — `tests/crashers.txt`)
  do not crash the library, but their output is not specified.
* The debug command `~o]` inside `GetPhBuf` input makes the DLL synthesise
  audio outside a speaking session, which leaves its wave-out layer unable to
  play anything afterwards; the library discards that audio and carries on.

## Portability

Plain C89 with no library calls beyond what the test driver and example use.
Exact-width arithmetic of the original (16-bit wrap-around, x86 `sar`/`idiv`
semantics, little-endian records) is expressed with the helpers in
`src/bst_int.h`.  Assumptions: 8-bit `char`, two's-complement integers,
`int` of at least 32 bits and `long` of at least 32 bits.  Byte order of the
host does not matter.

## Source layout

```
src/bst.h            public API
src/bst_api.c        API, audio output stage
src/bst_synth.[ch]   LPC lattice synthesiser (back end)
src/fe_a.c … fe_n.c  front end and prosody, grouped by original address
src/bst_fe.h         internal declarations, memory-layout views
src/bst_int.h        exact-width integer helpers
src/bst_crt.c        the few C runtime routines the engine used (ctype, strn*)
src/bst_glob.[ch]    engine state           (generated)
src/bst_tables.[ch]  constant tables        (generated from the DLL)
src/bst_dict1..4.c   pronunciation dictionary, one table per key class (generated)
src/bst_data.c       built-in dictionary descriptor
src/bst_disp.c       tokenizer state table  (generated)
tests/               driver, scripts, expected digests, index-mark test
examples/say2wav.c   text to WAV file
nvda/                NVDA add-on: driver, DLL interface, build scripts, tests
verify/              loader, hybrid harness and tools used for the port
```

Every internal function that touches engine state takes the engine as its
first parameter (`CTX_` in definitions, `CTXA_` in calls), and the state
variables `gXXXXX` are macros for members of it (`src/bst_glob.h`).  In the
verification build these macros make the parameter disappear and the
variables are placed at their original addresses, so the same source is
linked into the original DLL for function-by-function comparison.

Internal names keep the original addresses so that every C function can be
compared with the disassembly: `fXXXXX` is the function at `0x1000XXXX`
(each definition carries a `/*@XXXXX*/` marker), `gXXXXX` the variable at
`0x1000XXXX`, `tXXXXX` the table at `0x1000XXXX`.

`verify/README.md` describes how to rerun the comparison against the DLL.
