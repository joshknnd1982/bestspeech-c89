# BeSTspeech in portable C89

A reimplementation of the BeSTspeech text-to-speech engine (Berkeley Speech Technologies, 1995) as a self-contained C89 library, with an NVDA synthesizer add-on. It produces the same samples as the original `B32_TTS.DLL`.

- 11025 Hz, 16-bit or 8-bit
- Built-in dictionaries, no data files
- Index marks and any number of engine instances
- NVDA add-on for 32-bit and 64-bit NVDA

## Download

Compiled packages are under [Releases](https://github.com/joshknnd1982/bestspeech-c89/releases). To install the NVDA add-on, open the `.nvda-addon` file while NVDA is running.

## Build

```sh
make
make check
```

The add-on is built on Windows with `nvda\build_addon.bat` and both MinGW-w64 toolchains.

## Documentation

- [Full technical README](https://github.com/joshknnd1982/bestspeech-c89/blob/main/README.md)
- [NVDA add-on notes](https://github.com/joshknnd1982/bestspeech-c89/blob/main/nvda/README.md)

## Rights

The engine logic and dictionaries derive from Berkeley Speech Technologies' software. This repository has no licence file.
