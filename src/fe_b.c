/*
 * fe_b.c - segment durations, pitch targets, number/currency readers and the
 * frame-generation loop.  Original range 0x100023e0 and 0x10003900-0x10005050.
 */
#include "bst_fe.h"

#define S2E(a) (t2e770[((a) - 0x2e770) / 4])

/* Next segment; prev is the previous segment (bit 7 of byte 0 = last of phoneme). */
/*@023e0*/ u8 *f023e0(CTX_ u8 *prev)
{
    if (*prev & 0x80) {
        g1b428.f0 = w16(g1b428.f0 - 1);
        if (g1b428.f0 < 0) { f06320(CTXA_ 0x24); return 0; }
        if (f08e80(CTXA) != 2) { f06320(CTXA_ 0x25); return 0; }
    }
    return f06cf0(CTXA);
}

/* Load the coefficient targets for a segment and update the timing totals. */
/*@03900*/ s16 f03900(CTX_ const u8 *seg)
{
    int t = (seg[0] & 0x70) >> 4;
    switch (t) {
    case 1: case 3: case 5:
        g1b476 = (s16)((((u16)seg[2] << 8) + seg[1]) & 0x1ff);
        f040f0(CTXA_ g1b476);
        break;
    case 2: case 4:
        memmove_(g1b780, g192f0, 20);
        g1b476 = g1b766;
        break;
    default:
        g1b476 = -1;
        break;
    }
    switch (t) {
    case 1:
        memmove_(g192f0, g1b780, 20);
        g1b766 = g1b476;
        break;
    case 2: case 3:
        g1b766 = (s16)((((u16)g1b670[2] << 8) + g1b670[1]) & 0x1ff);
        f04110(CTXA_ g1b766);
        break;
    case 4:
        g1b766 = (s16)((((u16)seg[2] << 8) + seg[1]) & 0x1ff);
        f04110(CTXA_ g1b766);
        break;
    case 5:
        g1b766 = (s16)((((u16)seg[4] << 8) + seg[3]) & 0x1ff);
        f04110(CTXA_ g1b766);
        break;
    default:
        g1b766 = -1;
        break;
    }
    if ((seg[0] & 0x70) && g1a988 < -0x50) {
        s16 cx = 0, si;
        int i;
        for (i = 0; i <= 9; i++) {
            si = w16((s32)g1b780[i] - g192f0[i]);
            if (si < 0) cx = w16((s32)cx - si);
            else cx = w16((s32)cx + si);
        }
        cx = w16(sar32(cx, 2));
        cx = w16((s32)cx + sar32(cx, 1));
        if (g1c44a < cx) {
            s16 d = w16((s32)cx - g1c44a);
            g1c44a = w16((s32)g1c44a + d);
            g1e3ac = add32(g1e3ac, d);
            g1c016 = w16((s32)g1c016 + d);
            g1c448 = w16((s32)g1c448 + d);
            g1c446 = w16((s32)g1c446 + d);
        }
    }
    g1e3bc = 1;
    return 2;
}

/*@040f0*/ void f040f0(CTX_ s16 idx) { f04130(CTXA_ g1b780, idx); }
/*@04110*/ void f04110(CTX_ s16 idx) { f04130(CTXA_ g192f0, idx); }

/* Fetch the ten reflection-coefficient targets of entry idx for the voice. */
/*@04130*/ void f04130(CTX_ s16 *dst, s16 idx)
{
    const s8 *row = t22284 + ((s32)g19a5a * 410 + idx) * 10;
    int i;
    for (i = 0; i < 10; i++) dst[i] = w16((s32)row[i] * 2);
}

/*@04180*/ s16 f04180(CTX_ struct rec8 *dst)
{
    struct rec8 *r = f04270(CTXA);
    if (r) {
        *dst = *r;
        g19a60 = w16(g19a60 + 1);
        return 2;
    }
    f06320(CTXA_ 0xc);
    return -2;
}

/*@041c0*/ struct rec8 *f041c0(CTX_ s16 n)
{
    s16 cx = g19a60, si;
    if (n > 0 && g1b764 == cx) { f06320(CTXA_ 0xd); return 0; }
    if (n >= 0) {
        for (si = 0; si <= n; si++) {
            struct rec8 *r = &g193b0[w16((s32)cx + si)];
            if (r->f2 != -1 || ((u16)r->f6 & 0xf000u)) continue;
            {
                s16 st = f04460(CTXA_ r);
                cx = g19a60;
                if (st != 2) { f06320(CTXA_ 0xe); return 0; }
            }
        }
    }
    return &g193b0[w16((s32)n + cx)];
}

/*@04270*/ struct rec8 *f04270(CTX)
{
    s16 cx = g19a60;
    struct rec8 *r;
    if (g1b764 == cx) return 0;
    r = &g193b0[cx];
    if (r->f2 == -1 && !((u16)r->f6 & 0xf000u)) {
        s16 st = f04460(CTXA_ r);
        cx = g19a60;
        if (st != 2) { f06320(CTXA_ 0x11); return 0; }
    }
    return &g193b0[cx];
}

/*@042d0*/ u8 f042d0(s16 c) { return t21220[c & 0xff]; }
/*@042f0*/ u8 f042f0(s16 c) { return (u8)crt_isctype(c, 8); }
/*@04320*/ u8 f04320(u8 c) { return (u8)(t21020[c] & 8); }

/* Compute the next pitch-contour target time. */
/*@04330*/ s16 f04330(CTX)
{
    s32 esi;
    if (g1b438.a == -1) {
        if (g1c016 > 0) esi = idiv32((s32)g1b438.b * g1c016, 0x55);
        else esi = idiv32((s32)g1b438.b * g1c448, 0x55);
    } else {
        if (g1b438.a < 0) return -2;
        if (g1b438.b == 0 && g1b438.a == 0 && g1c016 > 0) {
            esi = g1c016;
        } else {
            u16 ax = (u16)(((u16)g1b438.b * 0xb1u) & 0xffffu);
            ax = (u16)(ax >> 4);
            esi = (s32)ax + (s32)g1b438.a * 940 + g1c448;
        }
    }
    f0eea0(CTXA);
    g1e3ac = esi;
    {
        s16 ax;
        if (g1b438.t == 0) {
            g1b438.t = 2;
            g1b46a = g1b438.v;
            ax = w16((s32)g1b438.v << 8);
        } else {
            ax = g192e0;
        }
        g192e0 = ax;
        if (g1b768.t == 0) g1c014 = ax;
        else g1c014 = w16((s32)g1b768.v << 8);
    }
    return 2;
}

/* Expand a phoneme record into its segments and compute their durations. */
/*@04460*/ s16 f04460(CTX_ struct rec8 *rec)
{
    const u8 *esi = t292a0 + t2d508[rec->f6];
    s16 sum = 0, sum2 = 0, cnt = 0, start;
    if (g1a8b6 != g1c034) {
        g1c034 = g1a8b6;
        f011f0(CTXA_ g1a8b6);
    }
    if (rec->f0 > 0) {
        do {
            const u8 *edi = f09170(CTXA_ g1bff4);
            s16 ix;
            if (!edi) { f06320(CTXA_ 2); return -2; }
            start = sum;
            for (;;) {
                u8 b = *esi, last = (u8)(b & 0x80);
                s32 e = sar32((s32)(u16)g1bfd0[b & 0xf] * edi[1], 6);
                s32 bp32 = (e & 0xffff) * 7;
                s16 bp;
                f0eea0(CTXA);
                bp32 = sar32(bp32 << 3, 2);
                bp = w16(bp32);
                if (g1b632 & 4) bp = w16((s32)bp << 2);
                if (f06bc0(CTXA_ esi, bp) == -2) { f06320(CTXA_ 3); return -2; }
                sum = w16((s32)sum + bp);
                if (f04640(CTXA_ esi)) sum2 = w16((s32)sum2 + bp);
                switch ((*esi & 0x70) >> 4) {
                case 0: case 2: esi += 1; break;
                case 1: case 3: case 4: esi += 3; break;
                case 5: esi += 5; break;
                default: break;
                }
                if (last) break;
            }
            ix = w16((s32)g1b62e + g1bff4);
            {
                s32 k = ix >= 0x203 ? (s32)ix - 0x203 : (s32)ix;
                WR16(g19a90 + k * 6 + 4, (s32)sum - start);
            }
            cnt = w16(cnt + 1);
            g1bff4 = w16(g1bff4 + 1);
        } while (rec->f0 > cnt);
    }
    rec->f2 = sum;
    rec->f4 = sum2;
    return 2;
}

/*@04640*/ s16 f04640(CTX_ const u8 *seg)
{
    int t = (seg[0] & 0x70) >> 4;
    u32 v;
    if (t == 0) { g1b468 = 0; return 0; }
    if (t == 2) return g1b468;
    v = ((u32)seg[2] << 8) + seg[1];
    g1b468 = t21440[v >> 9];
    if ((g1b632 & 1) && (v & 0xfffffe00UL) == 0x400) g1b468 = 1;
    return g1b468;
}

/* Handler: currency symbol followed by digits. */
/*@046d0*/ u8 f046d0(CTX_ s16 c)
{
    s16 si = 1, bx;
    u8 cur;
    f03d70(CTXA_ 2);
    cur = (u8)f03ae0(CTXA);
    f03ae0(CTXA);
    if (g1b6ee) {
        f07050(CTXA_ 3);
        f0a0e0(CTXA_ cur);
        bx = c;
        if (!f042f0(bx)) f01940(CTXA_ 0x20);
        if (f09c10(CTXA_ bx)) f07070(CTXA_ (u8)(f03ae0(CTXA) & 0xff));
        else f03d70(CTXA_ 1);
        g1c443 = 1;
        return 1;
    }
    bx = c;
    if (f042f0(bx)) {
        while (bx != -1) {
            si++;
            bx = f03ae0(CTXA);
            if (!f042f0(bx)) break;
        }
    }
    if (f0dff0(CTXA_ bx)) {
        si++;
        bx = f03ae0(CTXA);
    }
    if (crt_isctype(bx & 0xff, 4)) {
        g1a6a6 = cur;
        f03d70(CTXA_ si);
        return 1;
    }
    f07050(CTXA_ 3);
    si--;
    f0a0e0(CTXA_ cur);
    g1c443 = 1;
    f03d70(CTXA_ si);
    if (f09c10(CTXA_ bx)) {
        f07070(CTXA_ (u8)(f03ae0(CTXA) & 0xff));
        return 1;
    }
    f03d70(CTXA_ 1);
    return 1;
}

/*@04860*/ u8 f04860(CTX_ s16 c)
{
    (void)c;
    if (g1a6a6) {
        f03d70(CTXA_ 1);
        return g1a6a6;
    }
    return 0;
}

/*@04880*/ void f04880(CTX)
{
    u8 any = 0;
    const u8 *p;
    for (;;) {
        f03ae0(CTXA);
        p = f04a70(CTXA);
        if (!p) break;
        any = 1;
        f04b60(CTXA_ p);
    }
    f03d70(CTXA_ 1);
    f04c10(CTXA_ (u8)(g1939b != 0 && !any));
    g1a6a6 = 0;
    f07050(CTXA_ 7);
}

/* Currency amount with a decimal part. */
/*@048e0*/ void f048e0(CTX)
{
    u8 *esi = g1b624;
    const u8 *edi;
    while (*esi != 0x2e) esi++;
    f03ae0(CTXA);
    edi = f04a70(CTXA);
    if (!edi) f03d70(CTXA_ 1);
    if (g1a6a6 != 0xbe && !edi && g1b6e8 - esi == 2) {
        if (g1b630 == 6 || g1b630 == 0x0a) {
            f04c10(CTXA_ g1939b);
            f018d0(CTXA_ S2E(0x2e784));
        }
        if (crt_strncmp(esi + 1, d96048 + 4, 2) == 0) {
            f018d0(CTXA_ g1a6a6 == 0x24 ? S2E(0x2e788) : S2E(0x2e808));
        } else if (g1a6a6 == 0x24 && crt_strncmp(esi + 1, d96048, 2) == 0) {
            f018d0(CTXA_ S2E(0x2e78c));
        } else {
            *esi = 0x30;
            f05a00(CTXA_ esi, 1);
            f018d0(CTXA_ g1a6a6 == 0x24 ? S2E(0x2e790) : S2E(0x2e80c));
        }
    } else {
        s16 si;
        if (edi) f03d70(CTXA_ w16((s32)g19a66 + 1));
        f05c00(CTXA);
        if (edi) {
            for (si = 0; g19a66 >= si;) {
                si++;
                f03ae0(CTXA);
            }
            do {
                f04b60(CTXA_ edi);
                f03ae0(CTXA);
                edi = f04a70(CTXA);
            } while (edi);
            f03d70(CTXA_ 1);
        }
        f04c10(CTXA_ 0);
    }
    g1a6a6 = 0;
    f07050(CTXA_ 7);
}

/* After a number: is the next word a magnitude ("hundred", "thousand",
   "...illion", "K")?  Returns where to read it from, or 0. */
/*@04a70*/ const u8 *f04a70(CTX)
{
    u8 prev6[6];
    const u8 *esi, *edi;
    if (g1bff2) return 0;
    esi = g1b6e8;
    if (f042f0(*g1b6e8)) {
        do {
            f03ae0(CTXA);
        } while (f042f0(*g1b6e8));
    }
    edi = g1b6e8;
    do {
        s16 c = f03ae0(CTXA);
        if (!f04320((u8)c)) break;
    } while (1);
    f03d70(CTXA_ 1);
    {
        /* g1b6e8 - 5 can precede g1c040; the 8 bytes before it in the
           original's memory are never written (zero) */
        s32 k;
        for (k = 0; k < 6; k++) prev6[k] = (u8)((g1b6e8 - g1c040) - 5 + k < 0 ? 0 : g1b6e8[k - 5]);
    }
    if (*edi != 0x4b &&
        crt_strnicmp(d96048 + 0x1c, edi, 7) &&
        crt_strnicmp(d96048 + 0x10, edi, 8) &&
        crt_strnicmp(d96048 + 0x08, prev6, 6)) {
        f03d70(CTXA_ w16((s32)(g1b6e8 - esi)));
        return 0;
    }
    g19a66 = w16((s32)(g1b6e8 - esi));
    if (g1bff8 == 0) esi = edi;
    return esi;
}

/*@04b60*/ void f04b60(CTX_ const u8 *p)
{
    if (g1bff8 && f042f0(*p)) {
        do {
            f06fa0(CTXA_ *p++);
        } while (f042f0(*p));
    }
    if (*p == 0x4b) {
        f018d0(CTXA_ S2E(0x2e798));
        return;
    }
    f01940(CTXA_ 0x20);
    while (f04320(*p)) f01940(CTXA_ *p++);
    f01940(CTXA_ 0x20);
}

/* Speak the currency unit name. */
/*@04c10*/ void f04c10(CTX_ u8 flag)
{
    int k;
    if (g1a6a6 == 0x24) k = flag == 0 ? 4 : 3;
    else if (g1a6a6 == 0x9c) k = flag == 0 ? 0x25 : 0x24;
    else k = 0x28;
    f018d0(CTXA_ t2e770[k]);
}

/* Generate synthesiser frames for the queued phonemes. */
/*@04c60*/ void f04c60(CTX)
{
    u8 flag = 0x80;
    u8 *cur = &flag;           /* previous segment (initially a dummy "last segment") */
    s16 di = 0, bp, dx;
    f0c510(CTXA);
    f02490(CTXA);
    g1a8ce = 0;
    f13100(CTXA);
    if (f06b70(CTXA_ &g1b768) != 2) { f06320(CTXA_ 0x16); return; }
    g1c44a = 0;
    g1e3ac = 0;
    g1c448 = 0;
    g1c016 = 0;
    for (;;) {
        while (g1c448 <= 0) {
            struct rec8 *r = f04270(CTXA);
            if (!r) return;
            if ((u16)r->f6 & 0xf000u) {
                f01010(CTXA_ r);
                g19a60 = w16(g19a60 + 1);
                if (g19a60 >= 0xd0) g19a60 = w16(g19a60 - 0xd0);
            } else {
                s32 e;
                bp = g1b428.f0;
                if (f04180(CTXA_ &g1b428) != 2) { f06320(CTXA_ 0x18); return; }
                if (g1b768.t == 1 && g1e3ac <= 0 && g1c448 <= 0 && g1c44a <= 0) { f06320(CTXA_ 0x19); return; }
                e = (s32)g1b428.f4 + g1c448;
                g1b428.f0 = w16((s32)g1b428.f0 + bp);
                if (e <= 0) e = 0;
                di = w16(di + 1);
                g1c016 = w16(e);
                g1c448 = w16((s32)g1c448 + g1b428.f2);
            }
        }
        if (g1e3ac <= 0) {
            do {
                bp = g1b768.a;
                g1b768.a = w16((s32)g1b768.a + g1b438.a);
                g1b438 = g1b768;
                if (g1b438.t != 1) {
                    if (f06b70(CTXA_ &g1b768) != 2) { f06320(CTXA_ 0x1a); return; }
                }
            } while (bp == 0 && g1b438.b == 0 && g1b438.t != 1);
            g1b46a = g1b438.v;
            g192e0 = w16((s32)g1b438.v << 8);
        }
        if (di) {
            g1b438.a = w16((s32)g1b438.a - di);
            di = 0;
            if (g1b438.a < -1) {
                g1b438.a = -1;
                f06320(CTXA_ 0x1b);
            }
            f04330(CTXA);
        }
        if (g1e3ac <= 0) {
            if (f04330(CTXA) == -2) { f06320(CTXA_ 0x1c); return; }
        }
        while (g1c44a <= 0) {
            cur = f023e0(CTXA_ cur);
            if (!cur) { f06320(CTXA_ 0x1d); return; }
            if (f03900(CTXA_ cur) == -2) { f06320(CTXA_ 0x1e); return; }
        }
        f08590(CTXA_ cur);
        dx = g1b424;
        if (g1c44a < dx) {
            s16 ax = w16((s32)dx - g1c44a);
            g1c44a = dx;
            g1e3ac = add32(g1e3ac, ax);
            g1c448 = w16((s32)g1c448 + ax);
            g1c446 = w16((s32)g1c446 + ax);
            if (g1a8ce) g1c016 = w16((s32)g1c016 + ax);
        }
        g1c44a = w16((s32)g1c44a - dx);
        if (g1a8ce) g1c016 = w16((s32)g1c016 - dx);
        g1c446 = w16((s32)g1c446 - dx);
        g1e3ac = sub32(g1e3ac, dx);
        g1c448 = w16((s32)g1c448 - dx);
        if ((u16)g1b424 < 0x37 && g1a8ce) {
            u16 cx = (u16)g1b424;
            while (cx < 0x37 && g1c44a > dx) {
                cx = (u16)(cx + (u16)g1b424);
                g19a30[0]++;
                g1c446 = w16((s32)g1c446 - dx);
                g1e3ac = sub32(g1e3ac, dx);
                g1c448 = w16((s32)g1c448 - dx);
                g1c016 = w16((s32)g1c016 - dx);
                g1c44a = w16((s32)g1c44a - dx);
            }
        }
        if (g1e3ac <= 0 && (s32)g1c016 == g1e3ac && g1c448 > 0) {
            if (f04330(CTXA) == -2) { f06320(CTXA_ 0x1f); return; }
        }
        if (g1bfff) {
            while (f06b70(CTXA_ &g1b438) == 2) ;
            return;
        }
        f03ed0(CTXA_ g19a30);
    }
}
