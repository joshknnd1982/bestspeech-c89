# BeSTspeech B32_TTS.DLL reverse-engineering notes

## Tooling
- harness/ref DLL SCRIPT OUT [FRAMELOG]: runs original DLL (freestanding i386 PE loader).
  Script cmds: say TEXT | set ID V | get ID | bits 8|16 (bstSetParams 0x1001; only effective after first say)
  | ph MODE LEN TEXT (GetPhBuf) | ued LEN WORD|TEXT (BldUedEntry). Output records "S len bits\n"+pcm, "P len\n"+str, "U len\n"+str, "G v\n".
  FRAMELOG: 'U' per say, then 'F'+17 bytes per frame passed to 0x1000d2a0.
- show.py ADDR...: per-function disassembly with switch tables decoded.
- gentab.py ../src + tables_spec.py: generate src/bst_tables.[ch] and src/bst_dict1..4.c.
- tests/t_synth REF FRAMELOG: replays frames through C back end. PASSES (8 & 16 bit).

## API (all cdecl)
- bstCreateTts(hinst, hwndParent): registers class, creates hidden window, bstCreate(&handle@0x10096a0c) -> handle=0x10019168
- SayBstText(x, text) -> TtsWav(handle, hwnd, text)
- SetParams(id,val): bstSetParams(&handle (BUG: address of handle var), id, val). id 0x1001 (bits) thus ineffective.
- GetParams(id,&val)
- GetPhBuf(handle, hwnd, text, mode, buf, len) -> add0 -> e100(0,text,mode) ; buf->0x1009627c len->0x10096284
- BldUedEntry(handle, hwnd, word, text, buf, len): " ~x] "+word+" ~p] "+GetPhBuf(text,mode 3)+" ~t] "
- TtsVersion(?, buf): "V1.01" (or "V1.01D %lx")
- Params: 0x101 -> g1a8b6 ; 0x102 -> g19398 = v+0x10 ; 0x103 -> g1939c = v-0x12 ; 0x104 -> 10fc0(v,0,3,0) (rate? g1b650)
  read-only 1..9: 8,0,41,126,6,401,(20e8c),11025,4
- First TtsWav call forces bits=16 (0x100962a0=1).

## Pipeline
TtsWav -> bstOpen(d160: synth_reset 1c40, open dev, get buf) -> e0d0(0,text) -> e160:
  10001000 set text ptr (g1c004); d010 init; loop { e440() (front end, items) ; 13130 ; 4c60 ; d420 }
Front end emits 17-byte frames via 3ed0 (adjust amp 3fe0, debug hexdump if g1c020&1) -> d2a0 -> synth.
Frame 0xff 0xff = flush/close; 0xff 'e' = voice select (f[3]&7); 0xff 'i', 0xff 's' ignored by back end.

## Back end (DONE: bst_synth.c)
1c40 reset, 1ca0 load frame, 1e10 render 8-bit, 20f0 render 16-bit. Buffers 0x1000 samples(16)/0x2000(8); output = concatenation.

## Globals (bss 0x10019000-0x1001e3c0, data 0x10096000-)
- 19000..19068 synth state (see bst_synth.h)
- 19168.. audio handle {remaining, size, wrptr, start, rate, bits(+0x10), ..., busy(+0x18)}
- 19330 token struct (byte type/char @0, @1 byte, @2 word, @3, @4 ...)
- 19a30 17-byte frame being built
- 1b480 item ring: count(w), rd(w @1b482), wr(w @1b484), descr count b486, descr rd b487, descr wr b488, flags b48a, b48b, b48c(w), b48e(w)
- 1b490 ring bytes [300]; 1b5bc descriptors [20][5]
- 1c004 input text pointer; 1c040 char buffer, b6e8 its write ptr, b624, b63c end, b464, b400 cmd-record ptr
- 1a6a4 pushback count; 1e649 escape char
- 1bfff abort flag; 19396 mode flag (GetPhBuf); 1bffa phbuf mode

## Hybrid verification (key method)
- bst/*.c functions marked /*@XXXXX*/ ; globals via globals_spec.py (genglob.py -> bst_glob.[ch] + harness/hybrid.ld pinning symbols to DLL addrs)
- harness/refh = ref + my C code; argv5 patch spec: all | none | a,b | all-a,b (hex, no 0x); argv6 coverage file
- unported fXXXXX declared in bst_fe.h are thunked to the DLL (genthunks.py)
- cd harness && make gen && make refh ; ./runtest.sh all ; ./bisect.sh SCRIPT ; ./covall.sh
- mkref.py SCRIPT: builds .ref/.frm, removes lines that crash the original (corpus/crashers.txt)
- Original crashes: very long clauses overflow phoneme buffer 0x1001e3c0 into dispatch ptrs 0x1001e560; "~c64]" escape change.

## Progress
- fe_a.c: 0x1000-0x3fe0 (38 fns) PASS ; fe_b.c: 0x23e0, 0x3900-0x4c60 (22 fns) PASS
- 0x4c60 frame loop: esi = previous segment pointer (bit7 = last segment of phoneme), initially &local 0x80.
- Escape char default '~' (set in 0x6dac init). Bracket cmds: ~X] ~Xn] ~Xn,m].
- fe_c.c 0x5050-0x6320, fe_d.c dict lookup (0x1280, 0x24f0, 0x6360-0x6b30), fe_e.c 0x6b70-0x7e60: PASS (126 fns)
- 0x10001000 stores the *dictionary* (struct blk*) in g1c004; called with 0x10030898 (t_sysdict). Input text ptr is 0x1001e3b8.
- Tokenizer: t_disp (bst_disp.c, gendisp.py) rows {state, handler(s16 c), next}; g1e560[53] = first row per state. All handlers take (s16 c).
- g1e64f[0x1b] digit buffer: 0x57f0 copies up to 23 digits at e652 overrunning e666/e668 (views via macros).
- CLS(c) = t2101f[c+1] handles c=-1 (byte before class table).
