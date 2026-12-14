# BeSTspeech add-on for NVDA

An NVDA synthesizer driver for the BeSTspeech engine in this package.

```
nvda/
  build_addon.bat            Windows: builds both DLLs and bestspeech-<version>.nvda-addon
  build_addon.sh             the same with MinGW-w64 cross compilers (Linux, macOS, MSYS2)
  dll/bstnvda.c              flat C (cdecl) interface for ctypes, built with ../src as bestspeech.dll
  addon/manifest.ini
  addon/doc/en/readme.html   user documentation shown by the add-on store/manager
  addon/synthDrivers/bestspeech/__init__.py      the driver
  addon/synthDrivers/bestspeech/lib/x86|x64/     bestspeech.dll, created by the build
  test/                      Linux test harness with stand-in NVDA modules
```

## Building

**Windows:** install both MinGW-w64 toolchains. With MSYS2, open the MSYS2
shell and run `pacman -S mingw-w64-i686-gcc mingw-w64-x86_64-gcc`. Then, from
a normal command prompt:

```bat
cd nvda
build_addon.bat
```

If your toolchains are not in `C:\msys64\mingw32\bin` and
`C:\msys64\mingw64\bin`, set `MINGW32` / `MINGW64` first. Packaging uses the
`tar.exe` that comes with Windows 10 and later.

**Linux / macOS:** install the MinGW-w64 cross compilers
(`apt install gcc-mingw-w64-i686 gcc-mingw-w64-x86-64`, or
`brew install mingw-w64`) and run `sh build_addon.sh`. Set `CC32` / `CC64` if
your compilers have other names. Packaging uses Python 3.

The DLLs are linked statically, so they need no MinGW runtime DLLs.

## Compatibility

* 32-bit NVDA 2023.1 – 2025.x (Python 3.7/3.11) loads `lib\x86\bestspeech.dll`.
* 64-bit NVDA 2026.1 and later (Python 3.13) loads `lib\x64\bestspeech.dll`.

The driver picks the DLL by pointer size. It is written for Python 3.7
syntax and uses only long-standing NVDA APIs (`nvwave.WavePlayer`,
`synthDriverHandler` notifications, `autoSettingsUtils` settings).

## How it works

* **Engine state.** Each utterance starts from a reset engine
  (`bst_reset`), followed by commands for all settings:
  `~r<rate>]~e<excitation>]~v<head size>]~f<pitch>]~h<inflection>]~u<unvoiced>]~n10,<abbr>]~~1,<phrases>]`,
  then the text, then ` ~|` (shorter final pause). So nothing can carry over
  from one utterance to the next, not even a changed escape character from an
  embedded command.
* **Utterances.** All text of one `speak()` call is spoken as one utterance.
  Pitch changes (capital letters), rate changes and character mode are engine
  commands inside the text (`~f..]~h..]`, `~r..]`, `~n1,1]` / `~n1,0]`), so they
  take effect at the right word without breaking the intonation. Only a
  `BreakCommand` (silence) ends an utterance.
* **Indexing / say all.** The original engine has an index command, `~i<n>]`.
  It travels through the engine with the speech and comes out between the
  audio frames where it was in the text (the 1995 DLL passed it to a
  notification hook that was empty in the released build). The library reports
  it with `bst_speak_marked`, after all audio before it. The driver puts the
  mark right before the first letter or digit of the text that follows an
  NVDA index, so it does not split a token. The driver keeps the last
  audio block back and attaches `synthIndexReached` to it (`onDone`), so the
  notification fires when playback reaches the mark. Indexes with no text
  after them fire after the last audio. Several indexes at one place share a
  mark.

  In ordinary text the marks do not change the audio at all. The engine does
  count a mark as an item when it fills its phrase buffers, though. Next to
  long numbers, a dash or an unusual sequence of punctuation, an extra item can
  occasionally move a phrase boundary. In random stress text with a mark every
  dozen words this changed about 1–2 % of the utterances.
* **Audio** goes through `nvwave.WavePlayer` (16-bit mono, 11025 Hz) to
  NVDA's output device. Volume scales the samples in the DLL: 100 is the
  engine's own level. The engine's own gain command clips above its default,
  so it isn't used.
* **Text.** Unicode is reduced to the ASCII the engine reads. Curly quotes and
  dashes become ASCII, and accented letters lose their accents. Unless
  embedded commands are allowed, `~` is replaced by the word "tilde" (the
  engine says that for a lone `~`, but `~` followed by a letter or digits is
  a command).
* **Cancel** aborts the engine (`bst_abort`, safe from any thread; the engine
  stops at its next frame), drops queued speech and stops the player. **Pause**
  pauses the player.
* **Threading.** One engine instance per driver, used only by the speech
  thread. The settings are Python values that are turned into engine commands
  when `speak()` is called.

## Setting mappings

| NVDA setting | Engine | Mapping |
|---|---|---|
| Rate | `~r` (segment durations × (100 + r)/100) | 50 → 0; speed exponential from 0.36× (0) to 2.64× (100), through a measured table |
| Pitch | `~f` base pitch, Hz | 50 → 80 Hz; ×2 per 25 steps up (320 Hz at 100); down to 43 Hz at 0 |
| Inflection | `~h` (top of range = (200 + h) % of base) | 0 → −100 (flat), 50 → 0, 100 → 150 |
| Volume | sample scaling | linear, 100 = engine level |
| Head size | `~v` | 1–6 |
| Excitation | `~e` | 1–7 |
| Unvoiced volume | `~u` (≈0.75 dB steps) | 0 → −70, 50 → 0, 100 → +20 |
| Expand abbreviations | `~n10,0]` / `~n10,1]` | |
| Phrase prediction | `~~1,0]` / `~~1,1]` | |
| Group long numbers | done in Python | 5+ digits get thousands separators |
| Allow embedded commands | — | off: `~` spoken as "tilde" |

## DLL interface (`dll/bstnvda.c`)

```c
int   bnv_version(void);                 /* 0x0100 */
void *bnv_open(void);                    /* new engine on the heap (bst_create) */
void  bnv_close(void *h);
int   bnv_speak(void *h, const char *text, int volume,
                BnvCallback cb, void *user);   /* blocks; resets the engine first */
void  bnv_abort(void *h);                /* any thread */
int   bnv_phonemes(void *h, const char *text, int mode, char *buf, int len);
typedef int (*BnvCallback)(void *user, const short *samples, int count, int mark);
```

The callback gets audio (`count` > 0, `mark` = −1) or an index mark
(`count` = 0); returning nonzero stops speaking. Only `int`, pointers and
`char` cross the interface, so the same ctypes declarations work with the
32-bit and the 64-bit DLL.

## Testing without Windows

`test/run.sh` builds the engine and the interface as a shared library and
runs the driver against minimal stand-ins for NVDA's modules. Their
`WavePlayer` plays at 200× real time on its own thread, with blocking
`feed()`, `onDone` callbacks after their audio, `stop()` and `idle()`. The
tests check:

* the driver's audio is exactly the engine's audio for the utterance text;
* say all: one utterance, all indexes in order, none before its audio, the
  last one after all audio, and the marks don't change the audio;
* leading, shared, trailing and index-only cases, and punctuation-only text;
* cancel: nothing is reported afterwards, and speech works again;
* capital pitch, character mode, breaks and rate changes;
* round trips of all settings, volume scaling and silence at 0, rate
  monotonic;
* `~` and Unicode handling, embedded commands not leaking into the next
  utterance, empty sequences;
* 150 random speak/cancel/setting changes.

The tests also pass with the DLL built with AddressSanitizer and
UndefinedBehaviorSanitizer. They can't check the real NVDA GUI or audio stack.
