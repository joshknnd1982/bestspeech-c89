/*
 * fe_e.c - segment ring, tokenizer init, punctuation/word handlers.
 * Original range 0x10006b70-0x10007f10.
 */
#include "bst_fe.h"


#define S2E(a) (t2e770[((a) - 0x2e770) / 4])
#define COMMA (d96048 + 0x24)   /* "," */
#define SPACE (d96048 + 0x2c)   /* " " */
#define PERIOD (d96048 + 0x30)  /* "." */

static int isdig(int c) { return crt_isctype(c, 4); }

/* ---- pitch-contour records and segment ring ---- */

/*@06b70*/ s16 f06b70(CTX_ struct rec6 *dst)
{
    s16 si = g19a70;
    const u8 *r;
    if (g1c012 == si) { f06320(CTXA_ 0x29); return 0; }
    r = g1a6c0 + si * 6;
    dst->t = r[0];
    dst->v = r[1];
    dst->a = RDS16(r + 2);
    dst->b = RDS16(r + 4);
    g19a70 = w16(si + 1);
    return 2;
}

/* Append a segment (5 descriptor bytes) with its duration to the ring. */
/*@06bc0*/ s16 f06bc0(CTX_ const u8 *seg, s16 dur)
{
    u8 *e = g1b704 + g1b702 * 8;
    int i;
    for (i = 0; i < 5; i++) e[i] = seg[i];
    WR16(g1b704 + g1b702 * 8 + 6, dur);
    g1b702 = w16(g1b702 + 1);
    if (g1b702 >= 0xc) g1b702 = 0;
    if (g1b702 == g1b700) { f06320(CTXA_ 0x13); return -2; }
    return 2;
}

/* Segment n positions ahead of the read pointer (expanding phonemes as needed). */
/*@06c30*/ u8 *f06c30(CTX_ s16 n)
{
    s16 bx = 0, idx;
    s32 avail = (g1b702 < g1b700 ? 0xc : 0) - (s32)g1b700 + g1b702;
    while (avail <= n) {
        if (!f041c0(CTXA_ bx)) { f06320(CTXA_ 0x14); return 0; }
        bx++;
        avail = (g1b702 < g1b700 ? 0xc : 0) - (s32)g1b700 + g1b702;
    }
    idx = w16((s32)g1b700 + n);
    if (idx >= 0xc) idx = w16(idx - 0xc);
    return g1b704 + idx * 8;
}

/*@06cf0*/ u8 *f06cf0(CTX)
{
    u8 *e;
    int t;
    if (g1b702 == g1b700) { f06320(CTXA_ 0x15); return 0; }
    e = g1b704 + g1b700 * 8;
    g1c44a = w16((s32)g1c44a + RDS16(e + 6));
    g1b700 = w16(g1b700 + 1);
    if (g1b700 >= 0xc) g1b700 = 0;
    t = (e[0] & 0x70) >> 4;
    if (t < 2 || t > 3) {
        g1b670 = e;
        return e;
    }
    g1b670 = f06c30(CTXA_ 0);
    return e;
}

/* ---- initialisation ---- */

/*@06d80*/ void f06d80(CTX)
{
    s16 si = 0, di = 1;
    u8 cl, dl;
    f06e90(CTXA);
    f013d0(CTXA);
    g1b63c = g1c040 + 0x3ff;
    f10c70(CTXA);
    DISP_SET(0, &t_disp[0]);
    g1e649 = 0x7e;
    cl = t_disp[0].state;
    do {
        const struct disp *e = &t_disp[si + 1];
        dl = e->state;
        if (cl != dl) {
            DISP_SET(di, e);
            di++;
            cl = dl;
        }
        si++;
    } while (dl != 0x7f);
}

/*@06df0*/ void f06df0(CTX)
{
    g1c44e = 0;
    g192dd = 0;
    g1b630 = 0;
    g1a8b4 = 0;
    memset_(g1c040, 0, 0x400);
    g1a6a4 = 0;
    g1b464 = g1b63c;
    g1b400 = g1b63c;
    g1b624 = g1c040 + 1;
    g1b6e8 = g1c040;
    f10c70(CTXA);
    g1b6e4 = 0;
    g1b62c = 0x20;
    g19304 = 0x20;
    g1a6a6 = 0;
    g1c443 = 0;
    f06e80(CTXA);
}

/*@06e80*/ void f06e80(CTX)
{
    g1bfa0 = 0;
    g1bfc1 = 0;
}

/*@06e90*/ void f06e90(CTX)
{
    g1bff2 = 0; g1a8b2 = 0; g1b6ee = 0; g1bff8 = 0; g1e668 = 0; g1e648 = 0;
    g1bfc4 = 0; g1b638 = 0; g1c442 = 0; g1a8b3 = 0; g1bff9 = 0;
    g19a64 = 1; g193a0 = 1;
    g1c450 = 0; g1b404 = 0; g19324 = 0; g1b620 = 0; g1bfa8 = 0; g1e551 = 0;
    g1b462 = 0; g1c01b = 0;
    g1e3b4 = 5;
}

/* ---- handlers ---- */

/* Whitespace run: spell it ("~n4" mode) or emit a word break. */
/*@06f20*/ u8 f06f20(CTX_ s16 c)
{
    (void)c;
    if (g1bff8 == 1) {
        u8 *esi;
        if (g1b630 != 0) f01890(CTXA_ COMMA);
        esi = g1b624;
        while (g1b6e8 > esi) {
            f06fa0(CTXA_ *esi++);
            f01890(CTXA_ COMMA);
        }
    } else {
        f01890(CTXA_ SPACE);
    }
    f07050(CTXA_ 2);
    f03d70(CTXA_ 1);
    return 1;
}

/* Name a whitespace character. */
/*@06fa0*/ void f06fa0(CTX_ u8 c)
{
    switch (c) {
    case 0x09: f018d0(CTXA_ S2E(0x2e7c4)); break;
    case 0x0a: f018d0(CTXA_ S2E(0x2e7c0)); break;
    case 0x0d: f018d0(CTXA_ S2E(0x2e7bc)); break;
    case 0x20: f018d0(CTXA_ S2E(0x2e7c8)); break;
    default: break;
    }
}

/*@07030*/ u8 f07030(CTX_ s16 c) { (void)c; f03d70(CTXA_ 2); return 1; }
/*@07040*/ u8 f07040(CTX_ s16 c) { (void)c; f03d70(CTXA_ 3); return 1; }

/*@07050*/ void f07050(CTX_ u8 v)
{
    g1a8b4 = g1b630;
    g1b630 = v;
}

/* Possessive / plural "s". */
/*@07070*/ u8 f07070(CTX_ s16 c)
{
    if (c != 0x73 && c != 0x53) f03d70(CTXA_ 1);
    f08370(CTXA_ 0x73);
    return 1;
}

static int is_opener(u8 b) { return b == 0x22 || b == 0xae || b == 0x27 || b == 0x7b || b == 0x5b || b == 0x28 || b == 0x60; }
static int is_closer(u8 b) { return b == 0x22 || b == 0xaf || b == 0x27 || b == 0x7d || b == 0x5d || b == 0x29; }
static int is_stop(u8 b) { return b == 0x2c || b == 0x3b || b == 0x3a || b == 0x2e || b == 0x21 || b == 0x3f; }

/* Punctuation character. */
/*@070a0*/ u8 f070a0(CTX_ s16 c)
{
    u8 bl = *g1b624;
    f07050(CTXA_ 3);
    f03d70(CTXA_ 1);
    g1b6e4 = (u8)(is_opener(bl) ? 1 : 0);
    if (is_opener(bl) || is_stop(bl) || is_closer(bl) || bl == 0x2d) g1c443 = 0;
    else g1c443 = 1;
    if (g1e668 == 1 && (bl == 0x2d || bl == 0x2f || bl == 0x7e || bl == 0x2a || bl == 0x21)) {
        switch (bl) {
        case 0x21: f018d0(CTXA_ S2E(0x2e7b4)); break;
        case 0x2a: f018d0(CTXA_ S2E(0x2e7a4)); break;
        case 0x2d: f018d0(CTXA_ S2E(0x2e7a8)); break;
        case 0x2f: f018d0(CTXA_ S2E(0x2e7b0)); break;
        case 0x7e: f018d0(CTXA_ S2E(0x2e7ac)); break;
        }
        return 1;
    }
    if (g1a8b2 != 1) {
        if (bl == 0x3a && isdig(g1b62c) && isdig((u8)c)) {
            f01940(CTXA_ 0x2c);
            return 1;
        }
        if (!g1c443 && bl != 0x27 && bl != 0x60) {
            f01940(CTXA_ bl);
            return 1;
        }
        if (bl == 0x2d) {
            f01940(CTXA_ 0x2c);
            return 1;
        }
        if (bl == 0xa8 || bl == 0xad) return 1;
        if (g1a8b2 != 0) return 1;
    }
    f07350(CTXA_ bl);
    return 1;
}

/* Spell out a punctuation character. */
/*@07350*/ void f07350(CTX_ u8 c)
{
    u8 first[2];
    first[0] = *g1b624;
    first[1] = 0;
    switch (c) {
    case 0x21: case 0x3f:
        f01890(CTXA_ first);
        f0a0e0(CTXA_ c);
        f01890(CTXA_ PERIOD);
        break;
    case 0x22: case 0x28: case 0x29: case 0x5b: case 0x5d: case 0x7b: case 0x7d:
        f01890(CTXA_ first);
        f0a0e0(CTXA_ c);
        f01890(CTXA_ COMMA);
        break;
    case 0x27: case 0x60:
        if (g1a8b2 == 1) f0a0e0(CTXA_ c);
        break;
    case 0x2c: case 0x3a: case 0x3b:
        f01940(CTXA_ 0x2c);
        f0a0e0(CTXA_ c);
        f01940(CTXA_ c);
        break;
    default:
        f0a0e0(CTXA_ c);
        break;
    }
}

/*@074b0*/ void f074b0(CTX)
{
    f07050(CTXA_ 3);
    if (g1a8b2 == 1) {
        f01940(CTXA_ 0x2c);
        f0a0e0(CTXA_ 0x2c);
        f01940(CTXA_ 0x2c);
    } else {
        f01890(CTXA_ COMMA);
    }
}

/* Period. */
/*@074f0*/ u8 f074f0(CTX_ s16 c)
{
    s16 si, bx, di;
    g1c443 = 0;
    f07050(CTXA_ 3);
    f03d70(CTXA_ 1);
    if (g1a8b2 == 1) {
        f01940(CTXA_ 0x2e);
        f0a0e0(CTXA_ 0x2e);
        f01940(CTXA_ 0x2e);
        return 1;
    }
    di = c;
    if ((di == 0x2e || di == 0x20) && f07a10(CTXA)) {
        f01940(CTXA_ 0x3e);
        return 1;
    }
    si = 0;
    do {
        si++;
        bx = f03ae0(CTXA);
    } while (bx == 0x22 || bx == 0xaf || bx == 0x27 || bx == 0x7d || bx == 0x5d || bx == 0x29);
    f03d70(CTXA_ si);
    if (f042f0(bx) || bx == -1 || bx == 0x7f) {
        f01940(CTXA_ 0x2e);
        return 1;
    }
    switch (di) {
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x2a: case 0x2b: case 0x2f: case 0x3c:
    case 0x3d: case 0x3e: case 0x40: case 0x5c: case 0x5e: case 0x5f: case 0x7c: case 0x7e:
        f0a0e0(CTXA_ 0x2e);
        return 1;
    default:
        return 1;
    }
}

/* Hyphen / dash. */
/*@07650*/ u8 f07650(CTX_ s16 c)
{
    s16 si = w16((s32)(g1b6e8 - g1b624)), bx;
    f07050(CTXA_ (u8)(((g1b630 == 4 || g1b630 == 5) && si == 1) ? 0xf : 3));
    f03d70(CTXA_ 1);
    if (g1e668 == 1 && si == 1) goto dash;
    bx = c;
    if ((isdig(bx) || bx == 0x24) && (g1a8b4 == 2 || g1a8b4 == 0)) goto dash;
    if (g1a8b2 == 1) {
        if (si > 0) {
            do {
                f0a0e0(CTXA_ 0x2d);
                si = w16(si - 1);
            } while (si != 0);
        }
        return 1;
    }
    if (si > 1) {
        f01940(CTXA_ 0x2d);
        return 1;
    }
    if (g1b630 == 2 && f042f0(bx)) {
        f01940(CTXA_ 0x2d);
        return 1;
    }
    if (isdig(g1b62c) && isdig((u8)bx)) {
        f018d0(CTXA_ S2E(0x2e7ec));
        return 1;
    }
    {
        u8 rec[5];
        rec[0] = 0x7e; rec[1] = 0; rec[2] = 0x18; rec[3] = 0; rec[4] = 0;
        f038b0(CTXA_ rec);
    }
    return 1;
dash:
    f018d0(CTXA_ S2E(0x2e7a8));
    return 1;
}

/* Single character in brackets/quotes, e.g. "(a)". */
/*@07820*/ u8 f07820(CTX_ s16 c)
{
    u8 bl = 1;
    s16 di, ax, bp = 0, dx = 2, si = c;
    di = f03ae0(CTXA);
    ax = f03ae0(CTXA);
    if (ax == 0x2c || ax == 0x3b || ax == 0x3a || ax == 0x2e || ax == 0x21 || ax == 0x3f) {
        if (si == 0x28 || si == 0x7b || si == 0x5b) {
            bl = 0;
        } else {
            bp = ax;
            ax = f03ae0(CTXA);
            dx = 3;
        }
    }
    if (di == 0x0a || di == 0x09) {
        bl = 0;
    } else {
        switch (si) {
        case 0x22: if (ax != 0x22) bl = 0; break;
        case 0x27: case 0x60: if (ax != 0x27) bl = 0; break;
        case 0x28: if (ax != 0x29) bl = 0; break;
        case 0x5b: if (ax != 0x5d) bl = 0; break;
        case 0x7b: if (ax != 0x7d) bl = 0; break;
        default: bl = 0; break;
        }
    }
    if (bl && (di == si || ax == di || bp == di)) bl = 0;
    if (!bl) f03d70(CTXA_ dx);
    return bl;
}

/*@07980*/ u8 f07980(CTX_ s16 c)
{
    u8 al = *g1b624++;
    if (al == 0x28 || al == 0x7b || al == 0x5b) f01940(CTXA_ al);
    al = *g1b624++;
    f0a0e0(CTXA_ al);
    al = *g1b624;
    if (is_stop(al)) {
        f070a0(CTXA_ c);
    } else {
        if (al == 0x29 || al == 0x5d || al == 0x7d) f01940(CTXA_ al);
        f03d70(CTXA_ 1);
    }
    f07050(CTXA_ 3);
    return 1;
}

/* Ellipsis or spaced dots ahead? */
/*@07a10*/ u8 f07a10(CTX)
{
    s16 si;
    u8 al;
    if ((u8)f03ae0(CTXA) == 0x2e) {
        if ((u8)f03ae0(CTXA) != 0x2e) {
            f03d70(CTXA_ 2);
            return 0;
        }
        while ((u8)f03ae0(CTXA) == 0x2e) ;
        f03d70(CTXA_ 1);
        return 1;
    }
    si = 1;
    for (;;) {
        si++;
        al = (u8)f03ae0(CTXA);
        if (al != 0x2e) break;
        si++;
        al = (u8)f03ae0(CTXA);
        if (al != 0x20) break;
    }
    si--;
    f03d70(CTXA_ 1);
    if (si > 3) return 1;
    f03d70(CTXA_ si);
    return 0;
}

/*@07a90*/ u8 f07a90(CTX_ s16 c)
{
    (void)c;
    f03d70(CTXA_ 1);
    if (g1bfc4 == 1) f0a0e0(CTXA_ *g1b624);
    f07050(CTXA_ 8);
    return 1;
}

static u8 next_state_word(CTX)
{
    return (u8)((t2101f[*g1b624 + 1] & 0x20) ? 5 : 4);
}

/* Word to be spelled. */
/*@07ac0*/ u8 f07ac0(CTX_ s16 c)
{
    (void)c;
    f03d70(CTXA_ 1);
    g1939e = 0;
    if (g1bff2 != 0) {
        if (g1bff2 == 2) {
            f0a2b0(CTXA_ g1b624, g1b6e8);
        } else {
            f01890(CTXA_ COMMA);
            while (g1b6e8 >= g1b624) f07e30(CTXA_ *g1b624++);
        }
    } else {
        f07f10(CTXA_ g1b624, g1b6e8);
    }
    f07050(CTXA_ next_state_word(CTXA));
    return 1;
}

/*@07b80*/ u8 *f07b80(u8 *a, u8 *b)
{
    while (b >= a) {
        if (*a++ == 0x2e) return a - 1;
    }
    return 0;
}

/* A word: dictionary, abbreviation, or letter-to-sound. */
/*@07ba0*/ u8 f07ba0(CTX_ s16 c)
{
    u8 bl = 1, poss;
    u8 *pw, *pe, *esi;
    (void)c;
    f03d70(CTXA_ 1);
    if (g1bff2 != 0) {
        while (g1b6e8 >= g1b624) f07e30(CTXA_ *g1b624++);
        f07050(CTXA_ next_state_word(CTXA));
        return 1;
    }
    pw = g1b624;
    pe = g1b6e8;
    poss = f07dd0(&pw, &pe);
    if (poss) {
        if (*pe == 0x2e) {
            if (pe == pw) {
                pe += 2;
            } else {
                pe--;
                bl = (u8)(f07b80(pw, pe) ? 1 : 0);
            }
        }
        f03d70(CTXA_ w16((s32)(g1b6e8 - pe)));
    }
    if (bl) {
        bl = 1;
        if (!f06360(CTXA_ &pw, &pe, &g1c004, g1b6a0)) bl = 0;
    }
    if (poss) {
        if (pe++ < g1b6e8) {
            do {
                f03ae0(CTXA);
            } while (pe++ < g1b6e8);
        }
    }
    if (bl) {
        f017d0(CTXA);
        goto finish;
    }
    if (f07e60(CTXA_ pw, pe)) goto finish;
    esi = pw;
    f03d70(CTXA_ w16((s32)(g1b6e8 - esi)));
    for (;;) {
        while (*esi == 0x2e) {
            esi++;
            f018d0(CTXA_ S2E(0x2e770));
            f03ae0(CTXA);
        }
        if (*g1b6e8 != 0x2e) {
            while (pe >= g1b6e8) {
                f03ae0(CTXA);
                if (*g1b6e8 == 0x2e) break;
            }
        }
        f03d70(CTXA_ 1);
        f07f10(CTXA_ esi, g1b6e8);
        if (pe <= g1b6e8) break;
        f03ae0(CTXA);
        esi = g1b6e8;
    }
finish:
    if (poss) f08370(CTXA_ poss);
    f07050(CTXA_ next_state_word(CTXA));
    return 1;
}

/* Strip a possessive 's / leading apostrophe; returns 's' if stripped. */
/*@07dd0*/ u8 f07dd0(u8 **pa, u8 **pb)
{
    u8 al = 0;
    u8 *ebx = *pb;
    if (*ebx == 0x73 || *ebx == 0x53) {
        if (ebx[-1] == 0x27) {
            u8 *edx = *pa;
            if (ebx - edx > 2 || (*edx != 0x2e && *edx != 0x27)) {
                al = 0x73;
                *pb = ebx - 2;
            }
        }
    }
    if (**pa == 0x27) (*pa)++;
    return al;
}

/*@07e30*/ void f07e30(CTX_ u8 c)
{
    if (c == 0x2e) f018d0(CTXA_ S2E(0x2e770));
    else f0a0e0(CTXA_ c);
}

/* Dotted abbreviation "U.S.A." read letter by letter. */
/*@07e60*/ u8 f07e60(CTX_ u8 *a, u8 *b)
{
    u8 *ebp = a, *edi = a, *esi = b;
    g1a6b4 = 0;
    for (; ebp <= esi; ebp += 2) {
        if (!f04320(*ebp) && *ebp <= 0x7a) return 0;
        if (ebp[1] != 0x2e) return 0;
    }
    f06710(CTXA_ esi);
    f03d70(CTXA_ g1939e);
    g1939e = 0;
    if (g1a6b4) {
        if (g1b6e8 > esi) esi++;
        else f03ae0(CTXA);
    }
    for (; edi <= esi; edi += 2) f07e30(CTXA_ f042d0(*edi));
    return 1;
}
