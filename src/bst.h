/*
 * bst.h - BeSTspeech text-to-speech engine (portable C89 reimplementation
 * of B32_TTS.DLL V1.01, Berkeley Speech Technologies, 1995).
 *
 * The engine produces 11025 Hz mono PCM, either 16-bit signed little-endian
 * or 8-bit unsigned, byte-for-byte identical to the original DLL.
 *
 * Each engine instance (bst_engine) holds its complete state; any number
 * of instances can exist and they are fully independent.  The library has
 * no other writable data, so different instances may be used from
 * different threads at the same time.  A single instance must not be used
 * by two threads at once.
 */
#ifndef BST_H
#define BST_H

#ifdef __cplusplus
extern "C" {
#endif

/* Parameter identifiers for bst_set_param / bst_get_param. */
#define BST_PARAM_BITS    0x1001  /* sample size: 8 or 16 (default 16)        */
#define BST_PARAM_SPEED   0x101   /* speaking rate                              */
#define BST_PARAM_P102    0x102   /* amplitude offset of voiced sounds          */
#define BST_PARAM_P103    0x103   /* amplitude offset of noise (frication)      */
#define BST_PARAM_PITCH   0x104   /* base pitch in Hz (43..600, else default)   */
/* read-only: 1..9 (see bst_get_param) */

#define BST_SAMPLE_RATE 11025

/* Audio sink.  Called with consecutive pieces of the PCM stream; return 0
   to continue or nonzero to stop speaking (like Shutup). */
typedef int (*bst_audio_fn)(void *user, const unsigned char *pcm, unsigned long nbytes);

/* Index callback (bst_speak_marked): called for every index command
   ~i<n>] in the text, with n as an unsigned 16-bit value (0..65535), at its
   exact position in the audio: all PCM before it has been passed to the
   audio callback, none after it.  Return 0 to continue or nonzero to stop
   speaking.  Index commands do not change the audio. */
typedef int (*bst_mark_fn)(void *user, unsigned value);

/* An engine instance (opaque). */
typedef struct bst_engine bst_engine;

/* Create an engine in memory obtained from malloc (bstCreate); returns
   NULL if out of memory.  Release it with bst_destroy. */
bst_engine *bst_create(void);
void bst_destroy(bst_engine *e);

/* Alternatively, without the heap: bst_init sets up an engine in
   caller-provided memory of bst_engine_size() bytes, aligned as for malloc
   (static, stack or pool storage).  Returns mem as an engine pointer, or
   NULL if mem is NULL.  No cleanup is needed. */
unsigned long bst_engine_size(void);
bst_engine *bst_init(void *mem);

/* Re-initialise an existing engine as the original's bstCreate does on a
   running DLL: parameters, the user dictionary and the text-mode settings
   are reset, but a few internal values carry over, as in the original.
   Returns 0, or -1 while the engine is speaking. */
int bst_reset(bst_engine *e);

/* Speak text (SayBstText / TtsWav).  Audio is delivered to fn.  Returns 0,
   or -1 if the engine is already speaking (e.g. a call from its own
   callback). */
int bst_speak(bst_engine *e, const char *text, bst_audio_fn fn, void *user);

/* bst_speak with index reporting: mark (may be NULL) is called for each
   ~i<n>] command in the text, in order, between the audio before and after
   it.  The audio is the same as from bst_speak, only split at the marks. */
int bst_speak_marked(bst_engine *e, const char *text, bst_audio_fn fn,
                     bst_mark_fn mark, void *user);

/* Stop the utterance in progress.  May be called from the callbacks or from
   any other thread while bst_speak/bst_speak_marked runs; the engine stops
   at its next check (it checks between frames and while reading text).  A
   request made while the engine is idle is discarded by the next call. */
void bst_abort(bst_engine *e);

/* Set a parameter: 0 on success, -1 for an unknown id.
   Get a parameter (as bstGetParams): always returns 0; *value is -1 for an
   unknown id.  Read-only ids 1..9 report fixed engine constants
   (e.g. 8 = sample rate 11025). */
int bst_set_param(bst_engine *e, int id, long value);
int bst_get_param(bst_engine *e, int id, long *value);

/* GetPhBuf: run the front end on text and write the phoneme transcription
   to buf (at most len characters plus a terminating NUL, so buf must have
   room for len + 1 bytes).  mode selects the detail level (as in the DLL:
   positive = before allophone rules, negative = after; |mode| 1..8).
   Returns 0, or -1 while the engine is speaking. */
int bst_phonemes(bst_engine *e, const char *text, int mode, char *buf, int len);

/* BldUedEntry: build a "~x] word ~p] phonemes ~t]" user dictionary
   definition for word pronounced like text (buf: len bytes). */
int bst_build_ued_entry(bst_engine *e, const char *word, const char *text, char *buf, int len);

/* Version string, as TtsVersion. */
const char *bst_version(void);

#ifdef __cplusplus
}
#endif

#endif
