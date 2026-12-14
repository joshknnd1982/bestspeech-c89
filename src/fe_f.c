/*
 * fe_f.c - word spelling fallbacks, "'s" suffix, frame construction
 * (excitation, pitch, coefficient smoothing, amplitude).
 * Original range 0x10007f10-0x10009260.
 */
#include "bst_fe.h"

static int isdig(int c) { return crt_isctype(c, 4); }

/* Pronounce a word: dictionary, abbreviation, spelling or letter-to-sound. */
/*@07f10*/ void f07f10(CTX_ u8 *a, u8 *b)
{
    u8 poss = f07dd0(&a, &b);
    u8 *esi = g1b6e8, *edi;
    u8 found;
    f03d70(CTXA_ w16((s32)(esi - b)));
    found = f06360(CTXA_ &a, &b, &g1c004, g1b6a0);
    if (g1b6e8 >= g1b624 && esi > g1b6e8) {
        do {
            f03ae0(CTXA);
        } while (esi > g1b6e8);
    }
    if (found) {
        f017d0(CTXA);
        if (poss) f08370(CTXA_ poss);
        return;
    }
    if (f07e60(CTXA_ a, b)) return;
    if (b - a < 2 && f081d0(CTXA_ a, b)) {
        for (esi = a; b >= esi;) f07e30(CTXA_ f042d0(*esi++));
        if (poss) f08370(CTXA_ poss);
        return;
    }
    if (*a == 0x7e) a++;
    if (b == a && a == g1b624) {
        if (poss || f08480(CTXA_ a)) f07e30(CTXA_ f042d0(*a));
        else f08440(CTXA_ a, b);
        if (poss) f08370(CTXA_ poss);
        return;
    }
    esi = a;
    if (t2101f[*esi + 1] & 0x20) {
        while (b >= esi) {
            esi++;
            if (!(t2101f[*esi + 1] & 0x20)) break;
        }
    }
    if ((u16)(esi - a) < (u16)g1e3b4) {
        if ((b - esi == -1 && b - a > 0) || (b == esi && *esi == 0x73 && b - a > 1)) {
            for (edi = a; edi < esi;) f07e30(CTXA_ f042d0(*edi++));
            if (*esi == 0x73) f08370(CTXA_ 0x73);
            if (poss) f08370(CTXA_ poss);
            return;
        }
    }
    if (f08560(a, b)) {
        for (esi = a; b >= esi;) f07e30(CTXA_ f042d0(*esi++));
    } else {
        f08440(CTXA_ a, b);
    }
    if (poss) f08370(CTXA_ poss);
}

/* Should a one- or two-letter word be spelled rather than pronounced? */
/*@081d0*/ u8 f081d0(CTX_ u8 *a, u8 *b)
{
    u8 *esi = b, *edi = a;
    u8 al, bl;
    if (esi == edi && !crt_isctype(esi[1], 8)) return 1;
    al = *--edi;
    if (al == 0x27) al = *--edi;
    if (al == 0x2e) al = edi[-1];
    if (f04320(al)) return 1;
    if (g1b630 == 3 && g1c443) return 1;
    if (isdig(g1b62c)) return 1;
    al = esi[1];
    esi++;
    if (al == 0x2e) al = esi[1];
    if (f04320(al)) return 1;
    bl = (u8)f03ae0(CTXA);
    if (bl == 0x2e) {
        bl = (u8)f03ae0(CTXA);
        f03d70(CTXA_ 1);
    }
    f03d70(CTXA_ 1);
    if (isdig(bl)) return (u8)(bl == 0x7e ? 0 : 1);
    switch (bl) {
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x2a: case 0x2b: case 0x2f: case 0x3c:
    case 0x3d: case 0x3e: case 0x40: case 0x5c: case 0x5e: case 0x5f: case 0x7c:
        return 1;
    default:
        return 0;
    }
}

/* Append the "'s" / plural ending after the last word. */
/*@08370*/ void f08370(CTX_ u8 c)
{
    s16 cx = g1bfa0;
    u8 al;
    (void)c;
    do {
        cx = w16(cx - 1);
    } while (g1b7a0[cx] == 0x20);
    if (g1b7a0[cx] == 0xff) {
        al = g1b7a0[cx - 1];
        g1bfa0 = cx;
        if (al == 0x0d || al == 0x06 || al == 0x0b || al == 0x0c || al == 0x03 || al == 0x07) {
            f01940(CTXA_ 0x24);
            f01940(CTXA_ 0x06);
        } else if (al == 0x01 || al == 0x02 || al == 0x16 || al == 0x18 || al == 0x1c) {
            f01940(CTXA_ 0x0d);
        } else {
            f01940(CTXA_ 0x06);
        }
        f019c0(CTXA);
        return;
    }
    g1bfa0 = w16(cx + 1);
    f01940(CTXA_ 0x27);
    f01940(CTXA_ 0x73);
    f01940(CTXA_ 0x20);
}

/* Pass a word through as text (for letter-to-sound later). */
/*@08440*/ void f08440(CTX_ const u8 *a, const u8 *b)
{
    while (b >= a) f01940(CTXA_ f042d0(*a++));
    f01940(CTXA_ 0x20);
}

/* Is the single letter a/A/I a word here? */
/*@08480*/ u8 f08480(CTX_ const u8 *a)
{
    s16 si;
    if (g1b630 != 2 && g1b630 != 0) return 1;
    if (*a != 0x61 && *a != 0x49 && *a != 0x41) return 1;
    si = f03ae0(CTXA);
    if ((*a == 0x61 || *a == 0x41) && f042f0(si)) {
        f03d70(CTXA_ 1);
        return 0;
    }
    if (*a == 0x49) {
        int stop = f042f0(si) || si == 0x2c || si == 0x3b || si == 0x3a || si == 0x29 || si == 0x7d || si == 0x5d;
        if (!stop && si == 0x2d && f03ae0(CTXA) == 0x2d) stop = 1;
        if (stop) {
            f03d70(CTXA_ (s16)(si == 0x2d ? 2 : 1));
            return 0;
        }
    }
    f03d70(CTXA_ 1);
    return 1;
}

/* No vowel-like letter in the word? (then spell it) */
/*@08560*/ u8 f08560(const u8 *a, const u8 *b)
{
    for (; b >= a; a++) {
        if (t2101f[*a + 1] & 0x10) return 0;
    }
    return 1;
}

static void silent_frame(CTX)
{
    g19a30[2] = 0;
    g19a30[0] = 0xc1;
    g19a30[3] = 0x42;
    f03ed0(CTXA_ g19a30);
}

/* Build the synthesiser frame for the current segment. */
/*@08590*/ void f08590(CTX_ u8 *seg)
{
    s16 prev_a8ce = g1a8ce;
    int t = (seg[0] & 0x70) >> 4, i;

    if (t == 0) {
        SET_g1e644(0);
        g1b424 = g1c44a;
        if ((u16)g1b424 < 0x6e) {
            g19a30[2] = 0;
            g19a30[0] = 0xc1;
            g19a30[3] = (u8)((u16)g1b424 < 0x42 ? 0x42 : g1b424);
            return;
        }
        if (g1a8ce == 1) {
            g19a30[0] = 0xc1;
            g19a30[2] = 0;
            g19a30[3] = 0x42;
            g1b424 = w16(g1b424 - 0x42);
            f03ed0(CTXA_ g19a30);
        }
        memset_(g19a30, 0, 17);
        g19a30[0] = 0xc8;
        while ((u16)g1b424 > 0x7f8) {
            g19a30[3] = 0xff;
            f03ed0(CTXA_ g19a30);
            g1b424 = w16(g1b424 - 0x7f8);
        }
        if ((u16)g1b424 < 0x6e) {
            g19a30[0] = 0xc1;
            g19a30[3] = (u8)((u16)g1b424 < 0x42 ? 0x42 : g1b424);
        } else {
            g19a30[3] = (u8)((u16)g1b424 >> 3);
        }
        g1b424 = g1c44a;
        return;
    }
    if (t == 1 || t == 5 || t == 3) {
        g1bfc2 = (s16)((((u16)seg[2] << 8) + seg[1]) >> 9);
        if (g1bfc2 == 0 || g1bfc2 == 4) {
            SET_g1e644(g19308);
        } else {
            SET_g1e644(t21440[8 + g1bfc2]);
            if ((g1b632 & 1) && g1bfc2 == 2) SET_g1e644(0x10);
        }
    }
    g1a8ce = t21440[g1bfc2];
    if ((g1b632 & 1) && g1bfc2 == 2) g1a8ce = 1;
    if (g1a8ce == 1) {
        if (prev_a8ce != 1) silent_frame(CTXA);
        g1b424 = g1b46a;
        if ((u16)g1b46a > 0xff) g1b424 = 0xff;
        else if ((u16)g1b46a < 0x14) g1b424 = 0x14;
    } else {
        if (prev_a8ce == 1) silent_frame(CTXA);
        g1b424 = 0x6e;
    }
    if (GET_g1e644() >= 0x30) g19a30[0] = 0xd1;
    else if (GET_g1e644() == 0x20) g19a30[0] = 0xe1;
    else g19a30[0] = (u8)(GET_g1e644() == 0x10 ? 0xf1 : 0xc1);
    if (GET_g1e644() >= 0x30) {
        if (g1b632 & 2) {
            s16 ax;
            g19a80 = (u16)((g19a80 * 5u + 3u) & 0xffffu);
            ax = w16((s32)(g19a80 & 0x1f) * g1c452 + g1b474);
            g192e0 = w16((s32)g192e0 + ax);
            g19a30[3] = (u8)((u16)g192e0 >> 8);
            g19a30[1] = (u8)(((u16)g192e0 >> 4) & 0xf);
        } else {
            g19a30[3] = (u8)g1b424;
            g19a30[1] = (u8)(((u16)g192e0 >> 4) & 0xf);
        }
    } else {
        g19a30[1] = 0;
        g19a30[3] = (u8)g1b424;
    }
    if (g1e3bc) {
        for (i = 0; i < 10; i++) g19310[i] = g1b780[i];
    } else if ((s32)g1c44a <= (s32)(u16)g1b424) {
        for (i = 0; i < 10; i++) g19310[i] = g192f0[i];
    } else if ((seg[0] & 0x70) != 0x10) {
        s16 si = f08fc0(g1b424);
        s16 n = w16((s32)g1c44a - sar32(g1c44a, 2) + g1b424);
        si = w16((s32)si - f08fc0(w16(((u16)n >> 5) + 1)));
        si = w16(si - 0x80);
        for (i = 0; i < 10; i++) {
            s16 d = w16((s32)g192f0[i] - g19310[i]);
            if (d < 0)
                g19310[i] = w16((s32)g19310[i] - f08f90(w16((s32)t20208[(-(s32)d) >> 1] + si)));
            else
                g19310[i] = w16((s32)g19310[i] + f08f90(w16((s32)t20208[d >> 1] + si)));
        }
    }
    for (i = 0; i < 10; i++) g19a30[4 + i] = (u8)((u16)g19310[i] >> 1);
    if (g19310[0] & 1) g19a30[1] |= 0x80;
    g19a30[2] = (u8)f08d70(CTXA);
    f08ff0(CTXA);
    g1e3bc = 0;
}

/* Amplitude for the frame, moving toward the segment target. */
/*@08d70*/ s16 f08d70(CTX)
{
    s16 cx = (s16)((u16)g19a5c >> 8);
    s16 si = w16((s32)g19398 + cx), ax;
    if (GET_g1e644() == 0x20) si = w16((s32)si + g1939c);
    else if (GET_g1e644() == 0x10) si = w16((s32)g1939c + si + 8);
    ax = w16((s32)g19a84 - cx);
    if (ax != 0 && g1e3bc == 0) {
        s16 bx;
        s16 n = (s16)(((u16)(g1c446 + g1b424) >> 4) + 1);
        if (ax < 0) bx = f08fc0(w16(-(s32)ax));
        else bx = f08fc0(ax);
        bx = w16((s32)bx - f08fc0(n));
        bx = w16((s32)bx + f08fc0(g1b424));
        if (ax < 0) g19a5c = (u16)(g19a5c - (u16)(f08f90(bx) << 4));
        else g19a5c = (u16)(g19a5c + (u16)(f08f90(bx) << 4));
    }
    return si;
}

/*@08e80*/ s16 f08e80(CTX)
{
    if (f09120(CTXA_ g1b798) != 2) { f06320(CTXA_ 0x20); return -2; }
    if (g19a62 & 1) f01140(CTXA_ 0x73, 1, g1b798[0]);
    if (f08ef0(CTXA) == -2) { f06320(CTXA_ 0x21); return -2; }
    return 2;
}

/*@08ef0*/ s16 f08ef0(CTX)
{
    s16 si, di = 0;
    s16 cx;
    if (g1b798[2] != 0x7f) g19a5c = (u16)((u16)g1b798[2] << 8);
    si = RDS16(g1b798 + 4);
    cx = g1b798[3];
    while (cx == 0x7f) {
        const u8 *r = f09190(CTXA_ di);
        if (!r) { f06320(CTXA_ 0x22); return -2; }
        cx = r[2];
        if (cx != 0x7f) break;
        si = w16((s32)si + RDS16(r + 4));
        cx = r[3];
        di++;
    }
    g19a84 = cx;
    g1c446 = si;
    return 2;
}

/* Exponential and logarithm tables with clamping. */
/*@08f90*/ s16 f08f90(s16 v)
{
    if ((u16)v & 0xff00u) return (s16)(v < 0 ? 0 : 0xff);
    return t20408[v];
}

/*@08fc0*/ s16 f08fc0(s16 v)
{
    if ((u16)v & 0xff00u) return (s16)(v < 0 ? 0 : 0xff);
    return t20208[v];
}

/* Move the pitch toward its target along a logarithmic curve. */
/*@08ff0*/ void f08ff0(CTX)
{
    s16 cx = g1b424, di = 0, bx, ax, dx;
    u32 esi = (((u32)(u16)cx + (u32)g1e3ac) & 0xffffffffUL) >> 4;
    if (esi > 0xff) {
        esi >>= 4;
        di = 1;
    }
    bx = f08fc0(cx);
    bx = w16((s32)bx - f08fc0(w16((s32)(esi & 0xffff) + 1)));
    ax = w16((s32)((u16)g1c014 >> 5) - ((u16)g192e0 >> 5));
    dx = g192e0;
    if (ax < 0) {
        s16 e = f08f90(w16((s32)f08fc0(w16(-(s32)ax)) + bx - 0x80));
        e = di ? w16((s32)e * 2) : w16((s32)e << 5);
        dx = w16((s32)g192e0 - e);
    } else if (ax > 0) {
        s16 e = f08f90(w16((s32)f08fc0(ax) + bx - 0x80));
        e = di ? w16((s32)e * 2) : w16((s32)e << 5);
        dx = w16((s32)g192e0 + e);
    }
    g192e0 = dx;
    g1b46a = (s16)((u16)dx >> 8);
}

/*@09120*/ s16 f09120(CTX_ u8 *dst)
{
    const u8 *r = f09190(CTXA_ 0);
    int i;
    if (!r) { f06320(CTXA_ 0x26); return -2; }
    for (i = 0; i < 6; i++) dst[i] = r[i];
    g1b62e = w16(g1b62e + 1);
    g1bff4 = w16(g1bff4 - 1);
    return 2;
}

/*@09170*/ u8 *f09170(CTX_ s16 n) { return g19a90 + ((s32)g1b62e + n) * 6; }

/*@09190*/ u8 *f09190(CTX_ s16 n)
{
    s16 si = 0;
    for (;;) {
        s32 base = g1b62e;
        if ((s32)g1c000 - base > n && RDS16(g19a90 + (base + n) * 6 + 4) != -1)
            return g19a90 + (base + n) * 6;
        if (!f041c0(CTXA_ si)) { f06320(CTXA_ 0x28); return 0; }
        si++;
    }
}

/*@09200*/ void f09200(CTX)
{
    g19a5a = 1;
    g19398 = 0x10;
    g1939c = -0x12;
    g19308 = 0x30;
    SET_g1e644(0x30);
    g1bfc2 = 0;
    g1a988 = 0;
    g19a62 = 0;
    g1a8b6 = 0;
    g1c034 = 0;
    f011f0(CTXA_ 0);
}
