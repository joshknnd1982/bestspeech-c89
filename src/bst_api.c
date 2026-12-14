/*
 * bst_api.c - public API (bst.h) and the audio output stage that replaces
 * the Win32 wave-out layer of the original DLL.
 *
 * Original counterparts: bstCreate 0x1000d080, bstOpen 0x1000d160,
 * bstClose 0x1000d220, frame sink 0x1000d2a0, clause flush 0x1000d420,
 * message pump 0x1000eea0, TtsWav 0x1000aa60, GetPhBuf 0x1000add0,
 * BldUedEntry 0x1000acc0, bstSetParams/bstGetParams 0x1000d0f0/0x1000d120,
 * parameter tables 0x1000cea0/0x1000cf60, TtsVersion 0x1000ac10.
 */
#include <stdlib.h>
#include "bst_fe.h"

static void out_flush(CTX)
{
    if (S->fill) {
        if (S->fn && !g1bfff && S->fn(S->user, S->buf, S->fill)) g1bfff = 1;
        S->fill = 0;
    }
}

/* Synthesise one 17-byte frame (0x1000d2a0). */
void f0d2a0(CTX_ u8 *frame)
{
    if (S->abort_req) g1bfff = 1;
    if (g1bfff) return;
    if (synth_load_frame(CTXA_ frame)) {
        int bps = S->bits == 8 ? 1 : 2;
        for (;;) {
            u8 *p = S->buf + S->fill;
            u16 rem = (u16)((BST_OUTBUF - S->fill) / bps);
            int full = synth_render(CTXA_ S->bits == 8 ? 8 : 16, &p, &rem);
            S->fill = (u16)(p - S->buf);
            if (!full) {
                if (S->fill == BST_OUTBUF) out_flush(CTXA);
                break;
            }
            out_flush(CTXA);
            if (g1bfff) break;
        }
    } else if (frame[0] == 0xff && frame[1] == 0xff) {
        out_flush(CTXA);
        f0eea0(CTXA);
    } else if (frame[0] == 0xff && frame[1] == 0x69) {
        /* index command ~i<n>]: the original passed the value and the
           output position to a notification routine (a stub in this
           release).  Here: everything before it goes out, then the mark. */
        if (S->mark) {
            out_flush(CTXA);
            if (!g1bfff && S->mark(S->user, ((unsigned)frame[2] << 8) | frame[3]))
                g1bfff = 1;
        }
        f0eea0(CTXA);
    }
}

/* Message pump of the original, where a Shutup request from another
   thread was picked up. */
void f0eea0(CTX)
{
    if (S->abort_req) g1bfff = 1;
}

/* End of a clause: pass the audio produced so far on. */
void f0d420(CTX)
{
    f0eea0(CTXA);
    if (f11380(CTXA) && !g1bfff) out_flush(CTXA);
}

unsigned long bst_engine_size(void)
{
    return (unsigned long)sizeof(struct bst_engine);
}

static void engine_clear(struct bst_engine *S)
{
    /* state of a freshly loaded DLL: all zero except the initialised data */
    memset_(S, 0, (s32)sizeof *S);
    {
        int i;
        for (i = 0; i < 54; i++) S->disp_first[i] = 0;
    }
    S->fn = 0;
    S->mark = 0;
    S->user = 0;
    S->abort_req = 0;
    bst_glob_defaults(S);
}

bst_engine *bst_init(void *mem)
{
    struct bst_engine *S = (struct bst_engine *)mem;
    if (!S) return 0;
    engine_clear(S);
    bst_reset(S);
    return S;
}

int bst_reset(bst_engine *S)
{
    if (!S || S->busy) return -1;
    g1bffc = 0;
    S->busy = 0;
    S->bits = 16;
    S->fill = 0;
    f0d020(CTXA);
    S->inited = 1;
    return 0;
}

bst_engine *bst_create(void)
{
    void *mem = malloc(sizeof(struct bst_engine));
    return mem ? bst_init(mem) : 0;
}

void bst_destroy(bst_engine *S)
{
    free(S);
}

int bst_speak_marked(bst_engine *S, const char *text, bst_audio_fn fn, bst_mark_fn mark, void *user)
{
    if (!S || !S->inited || S->busy) return -1;
    S->busy = 1;
    S->abort_req = 0;
    S->fn = fn;
    S->mark = mark;
    S->user = user;
    S->fill = 0;
    synth_reset(CTXA);
    g1bfff = 0;
    f0e0d0(CTXA_ 0, (const u8 *)text);
    if (!g1bfff) out_flush(CTXA);
    S->busy = 0;
    S->fill = 0;
    S->fn = 0;
    S->mark = 0;
    S->user = 0;
    return 0;
}

int bst_speak(bst_engine *S, const char *text, bst_audio_fn fn, void *user)
{
    return bst_speak_marked(S, text, fn, 0, user);
}

void bst_abort(bst_engine *S)
{
    if (S) S->abort_req = 1;
}

int bst_set_param(bst_engine *S, int id, long value)
{
    s16 v = (s16)w16(value);
    switch (id) {
    case BST_PARAM_BITS:
        S->bits = v;
        return 0;
    case 0x101:
        g1a8b6 = v;
        return 0;
    case 0x102:
        g19398 = w16(v + 0x10);
        return 0;
    case 0x103:
        g1939c = w16(v - 0x12);
        return 0;
    case 0x104:
        f10fc0(CTXA_ v, 0, 3, 0);
        return 0;
    default:
        return -1;
    }
}

int bst_get_param(bst_engine *S, int id, long *value)
{
    long v;
    switch (id) {
    case BST_PARAM_BITS: v = S->bits; break;
    case 1: v = 8; break;
    case 2: v = 0; break;
    case 3: v = 0x29; break;
    case 4: v = 0x7e; break;
    case 5: v = 6; break;
    case 6: v = 0x191; break;
    case 7: v = 1; break;
    case 8: v = BST_SAMPLE_RATE; break;
    case 9: v = 4; break;
    case 0x101: v = g1a8b6; break;
    case 0x102: v = (long)g19398 - 0x10; break;
    case 0x103: v = (long)g1939c + 0x12; break;
    case 0x104: v = g1b650[0]; break;
    default: v = -1; break;
    }
    if (value) *value = v;
    return 0;
}

int bst_phonemes(bst_engine *S, const char *text, int mode, char *buf, int len)
{
    if (!S || !S->inited || S->busy) return -1;
    g9627c = (u8 *)buf;
    g96284 = (s16)w16(len);
    g96280 = 0;
    S->busy = 1;
    S->abort_req = 0;
    f0e100(CTXA_ 0, (const u8 *)text, (s16)w16(mode));
    S->busy = 0;
    g96280 = 0;
    g96284 = 0;
    g9627c = 0;
    return 0;
}

static void str_cat(char *d, const char *s)
{
    while (*d) d++;
    while ((*d++ = *s++) != 0) {}
}

int bst_build_ued_entry(bst_engine *S, const char *word, const char *text, char *buf, int len)
{
    s16 bp;
    s32 n = 0;
    if (!S || !S->inited || S->busy) return -1;
    while (word[n]) n++;
    bp = w16(n + 1 + 9);
    if (w16(idiv32(w16(len), 4)) <= bp) return 0;
    buf[0] = 0;
    str_cat(buf, " ~x] ");
    str_cat(buf, word);
    str_cat(buf, " ~p] ");
    bst_phonemes(S, text, 3, buf + bp, w16(len - bp - 5));
    str_cat(buf, " ~t] ");
    return 0;
}

const char *bst_version(void)
{
    return "V1.01D 4";
}
