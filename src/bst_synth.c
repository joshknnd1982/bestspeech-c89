/*
 * bst_synth.c - LPC lattice synthesiser (back end).
 *
 * Each 17-byte frame describes a stretch of speech lasting a whole number
 * of pitch periods:
 *   f[0]      bits 0-3: number of pitch periods, bits 4-5: excitation mode
 *             (0 silence, 0x10 voiced, 0x20 noise, 0x30 voiced + noise),
 *             0xff marks a command frame
 *   f[1]      bits 0-3: pitch period fraction (1/16 sample), bit 7: lsb of k0
 *   f[2]      amplitude index
 *   f[3]      pitch period in samples (with f[1] gives 1/16-sample period)
 *   f[4..13]  ten signed reflection coefficients (Q7, doubled to Q8)
 * Original: B32_TTS.DLL 0x10001c40, 0x10001ca0, 0x10001e10, 0x100020f0.
 */
#include "bst_fe.h"

void synth_reset(CTX)
{
    int i;
    S->syn.phase = 0;
    S->syn.pulse = 3 * 160;
    for (i = 0; i < 10; i++)
        S->syn.b[i] = 0;
    S->syn.seed = 0xa396;
}

int synth_load_frame(CTX_ const u8 *f)
{
    int i;
    if (f[0] == 0xff || f[0] == 0) {
        if (f[1] == 0x65)
            S->syn.pulse = (f[3] & 7) * 160;
        return 0;
    }
    S->syn.count = (s8)(f[0] & 0x0f);
    S->syn.mode = (u8)(f[0] & 0x30);
    S->syn.amp = t_amp[f[2]];
    S->syn.period = w16(((s32)f[3] << 4) | (f[1] & 0x0f));
    S->syn.k[0] = w16((s32)w8(f[4]) * 2 | (f[1] >> 7));
    for (i = 1; i < 10; i++)
        S->syn.k[i] = w16((s32)w8(f[4 + i]) * 2);
    return 1;
}

static s16 next_noise(CTX)
{
    S->syn.seed = (u16)((S->syn.seed * 5u + 3u) & 0xffffu);
    return t_noise[(S->syn.seed & 0x1f00u) >> 8];
}

/* Excitation and lattice filter for one sample; returns the filter output. */
static s32 lattice_sample(CTX)
{
    s32 x, *b = S->syn.b;
    const s16 *k = S->syn.k;
    int i;

    if (S->syn.mode == 0x20) {
        x = mul32(next_noise(CTXA), S->syn.amp);
    } else if (S->syn.mode == 0x30 && S->syn.phase >= 0xa0) {
        x = sar32(mul32(next_noise(CTXA), S->syn.amp), 1);
    } else if (S->syn.phase >= 0xa0) {
        x = 0;
    } else {
        x = mul32(t_pulse[S->syn.pulse + S->syn.phase], S->syn.amp);
    }
    x = sar32(x, 8);

    x = sub32(x, sar32(mul32(k[9], b[9]), 8));
    for (i = 8; i >= 0; i--) {
        x = sub32(x, sar32(mul32(b[i], k[i]), 8));
        b[i + 1] = add32(sar32(mul32(x, k[i]), 8), b[i]);
    }
    b[0] = x;
    return x;
}

int synth_render(CTX_ int bits, u8 **out, u16 *remaining)
{
    u8 *p = *out;
    u16 n = *remaining;

    for (;;) {
        if (n == 0) {
            *remaining = 0;
            *out = p;
            return 1;
        }
        n--;
        if (bits == 8) {
            if (S->syn.mode == 0) {
                *p = 0x80;
            } else {
                s16 v = w16(sar32(add32(lattice_sample(CTXA), 0x20200L), 10));
                if (v & 0xff00)
                    v = v < 0 ? 0 : 0xff;
                *p = (u8)(v & 0xff);
            }
            p++;
        } else {
            s32 v = 0;
            if (S->syn.mode != 0) {
                v = sar32(lattice_sample(CTXA), 3);
                if (v < -0x7fffL)
                    v = -0x7fffL;
                else if (v > 0x7fffL)
                    v = 0x7fffL;
            }
            WR16(p, v);
            p += 2;
        }
        S->syn.phase = w16((s32)S->syn.phase + 0x10);
        if (S->syn.phase >= S->syn.period) {
            S->syn.phase = w16((s32)S->syn.phase - S->syn.period);
            S->syn.count = w8((s32)S->syn.count - 1);
            if (S->syn.count <= 0)
                break;
        }
    }
    *remaining = n;
    *out = p;
    return 0;
}
