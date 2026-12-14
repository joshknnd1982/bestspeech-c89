/*
 * bstnvda.c - flat C interface of the BeSTspeech engine for the NVDA
 * driver, built together with the engine sources (../../src) as
 * bestspeech.dll.
 *
 * All functions use the C calling convention and only int, pointer and
 * char types (no long, which differs between 64-bit Windows and other
 * systems), so the same Python ctypes code works with the 32-bit and the
 * 64-bit DLL.
 *
 * On top of the engine this adds what a screen reader needs:
 *   - 16-bit samples as native shorts, scaled by a volume (0..100);
 *   - index marks (engine command ~i<n>]) passed through the same callback,
 *     in order with the audio;
 *   - a fresh engine state for every utterance.
 */
#include <stdlib.h>
#include <string.h>
#include "../../src/bst.h"

#ifdef _WIN32
#define BNV_API __declspec(dllexport)
#else
#define BNV_API __attribute__((visibility("default")))
#endif

#define BNV_VERSION 0x0100

/* Receives 16-bit signed mono samples at 11025 Hz (count > 0, mark = -1)
   or an index mark (count = 0, mark = its value 0..65535), in stream order.
   Return nonzero to stop speaking. */
typedef int (*BnvCallback)(void *user, const short *samples, int count, int mark);

typedef struct {
    bst_engine *e;
} Bnv;

BNV_API int bnv_version(void) { return BNV_VERSION; }
BNV_API int bnv_sample_rate(void) { return BST_SAMPLE_RATE; }
BNV_API const char *bnv_engine_version(void) { return bst_version(); }

/* a new engine instance on the heap; NULL if out of memory */
BNV_API void *bnv_open(void)
{
    Bnv *b = (Bnv *)calloc(1, sizeof *b);
    if (!b) return NULL;
    b->e = bst_create();
    if (!b->e) {
        free(b);
        return NULL;
    }
    return b;
}

BNV_API void bnv_close(void *h)
{
    Bnv *b = (Bnv *)h;
    if (!b) return;
    bst_destroy(b->e);
    free(b);
}

/* Stop the utterance being spoken with this handle; may be called from any
   thread.  bnv_speak then returns soon. */
BNV_API void bnv_abort(void *h)
{
    Bnv *b = (Bnv *)h;
    if (b) bst_abort(b->e);
}

/* ------------------------------------------------------------------------
   speaking */

#define OUTN 2048          /* samples per audio callback (at most) */

typedef struct {
    BnvCallback cb;
    void *user;
    int volume;            /* 0..100 */
    int stopped;
    short out[OUTN];       /* output staging */
    int nout;
} Speak;

static int flush_out(Speak *st)
{
    if (st->nout && !st->stopped) {
        if (st->cb(st->user, st->out, st->nout, -1)) st->stopped = 1;
    }
    st->nout = 0;
    return st->stopped;
}

static int on_audio(void *user, const unsigned char *pcm, unsigned long nbytes)
{
    Speak *st = (Speak *)user;
    unsigned long i, n = nbytes / 2;
    for (i = 0; i < n && !st->stopped; i++) {
        int v = pcm[2 * i] | (pcm[2 * i + 1] << 8);
        if (v >= 32768) v -= 65536;
        st->out[st->nout++] = (short)(v * st->volume / 100);
        if (st->nout == OUTN) flush_out(st);
    }
    return st->stopped;
}

/* the engine has passed on all audio before the mark */
static int on_mark(void *user, unsigned value)
{
    Speak *st = (Speak *)user;
    if (!flush_out(st) && st->cb(st->user, NULL, 0, (int)value)) st->stopped = 1;
    return st->stopped;
}

/* Speak text (Windows-1252 bytes, with engine commands).  The engine is
   reset to its initial settings first, so the text must set everything it
   needs.  volume: 0..100.  Blocks until done, stopped by the callback or
   aborted (bnv_abort).  Returns 0, -1 for bad arguments, -2 if out of memory, -3 if
   the handle is already speaking. */
BNV_API int bnv_speak(void *h, const char *text, int volume, BnvCallback cb, void *user)
{
    Bnv *b = (Bnv *)h;
    Speak *st;
    int rc = 0;
    if (!b || !text || !cb) return -1;
    st = (Speak *)calloc(1, sizeof *st);
    if (!st) return -2;
    st->cb = cb;
    st->user = user;
    st->volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    if (bst_reset(b->e) != 0) {
        free(st);
        return -3;
    }
    bst_set_param(b->e, BST_PARAM_BITS, 16);
    if (bst_speak_marked(b->e, text, on_audio, on_mark, st) != 0) rc = -3;
    flush_out(st);
    free(st);
    return rc;
}

/* phoneme transcription (GetPhBuf), mainly for testing: writes at most len
   characters plus a NUL to buf */
BNV_API int bnv_phonemes(void *h, const char *text, int mode, char *buf, int len)
{
    Bnv *b = (Bnv *)h;
    if (!b || !text || !buf || len <= 0) return -1;
    return bst_phonemes(b->e, text, mode, buf, len);
}
