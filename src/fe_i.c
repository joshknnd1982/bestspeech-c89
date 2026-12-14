/*
 * fe_i.c - engine main loop, initialisation and the front-end item queue
 * (a ring of token bytes g1b490 with 5-byte descriptors g1b5bc).
 * Original: 0x1000c500-0x1000c5a0, 0x1000d010-0x1000d060, 0x1000e0d0-0x1000eee0,
 * 0x100112d0-0x10011380, 0x10011c40.
 */
#include "bst_fe.h"

#define DESC(i) (g1b5bc + (s32)(i) * 5)

/*@0c500*/ void f0c500(CTX)
{
    f0c510(CTXA);
}

/*@0c510*/ void f0c510(CTX)
{
    f02a90(CTXA);
    g19306 = 0;
    g1b433 = 0;
    g1a6b2 = 0x7f;
    g1c01a = 0;
    g1a6b0 = 0x7f;
    g1a6ae = 0x7f;
    g1c018 = 0;
}

/*@0c550*/ void f0c550(CTX)
{
    u8 i;
    g1b3fc = 0;
    g1a911 = 0;
    g1c008 = 0x30;
    g1c00a = 1;
    SET_g1e646(0);
    for (i = 0; i < 7; i++) g1a8c0[i] = 0x50;
    f10fc0(CTXA_ 0x50, 0, 3, 0);
}

/*@0d010*/ void f0d010(CTX)
{
    f0e410(CTXA);
    f0c500(CTXA);
    f02430(CTXA);
}

/*@0d020*/ void f0d020(CTX)
{
    g1bffa = 0;
    g1bfff = 0;
    g1c020 = 0;
    g19396 = 0;
    g1c440 = 0;
    f0e3e0(CTXA);
    f0c550(CTXA);
    f09200(CTXA);
}

/*@0d050*/ u8 f0d050(u8 c)
{
    return t21320[c];
}

/*@0d060*/ u16 f0d060(u16 x)
{
    return (u16)(x % 0xedu);
}

/*@0e0d0*/ void f0e0d0(CTX_ s16 a, const u8 *text)
{
    g1bffc = a;
    g1e3b8 = text;
    g1c440 = 0;
    g1bfff = 0;
    f0e160(CTXA_ (struct blk *)&t_sysdict);
}

/*@0e100*/ void f0e100(CTX_ s16 a, const u8 *text, s16 mode)
{
    if (mode > 0) g1bffa = w16(mode + 1);
    else if (mode < 0) g1bffa = w16(mode - 1);
    else g1bffa = 0;
    g19396 = 1;
    f0e0d0(CTXA_ a, text);
    g19396 = 0;
    g1bffa = 0;
}

/*@0e160*/ void f0e160(CTX_ struct blk *dict)
{
    f01000(CTXA_ dict);
    f0d010(CTXA);
    for (;;) {
        if (!f0e440(CTXA)) return;
        if (g1bfff) return;
        f13130(CTXA);
        if (!(g19396 & 1)) {
            if (g1bfff) return;
            f04c60(CTXA);
        }
        f0d420(CTXA);
        if (g1bfff) return;
    }
}

/*@0e3e0*/ void f0e3e0(CTX)
{
    f09260(CTXA);
    f112d0(CTXA);
    g1c01c = 0x14;
    g1bff0 = 0x3c;
    g19a58 = 0;
    g1939a = 0;
    f0e550(CTXA);
}

/*@0e410*/ void f0e410(CTX)
{
    f09270(CTXA);
    f112e0(CTXA);
    g19a58 = 0;
    f0e550(CTXA);
    g19a59 = 0;
    g1bff6 = 0;
}

/*@0e440*/ u8 f0e440(CTX)
{
    f11320(CTXA);
    f0e570(CTXA);
    for (;;) {
        if (!g19a58) {
            if (!g1bfff) {
                while (f0e660(CTXA)) {
                    f0eea0(CTXA);
                    f0e740(CTXA);
                    if (g1bfff) break;
                }
            }
            g1c036 = f0e690(CTXA_ g19330);
        }
        f0eea0(CTXA);
        if (g1bfff) return 0;
        switch (g1c036) {
        case 1:
            g19a58 = (u8)(f11390(CTXA_ g19330) == 0);
            break;
        case 3:
            g19a58 = (u8)(f117e0(CTXA_ g19330) == 0);
            f0eee0(CTXA);
            break;
        case 4:
            f118f0(CTXA_ g19330);
            g19a58 = 0;
            break;
        case 5:
            f11ab0(CTXA_ g19330);
            break;
        case 6:
            return 0;
        default:
            f0bb90(0x67);
            break;
        }
        if (f11370(CTXA)) return 1;
    }
}

/*@0e550*/ void f0e550(CTX)
{
    g1b480 = 0;
    g1b482 = 0;
    g1b484 = 0;
    g1b486 = 0;
    g1b487 = 0;
    g1b488 = 0;
    g1b489 = 0;
    g1b48a = 0;
    g1b48b = 0;
    g1b48c = 0;
    g1b48e = 0;
    memset_(g1b490, 0, sizeof g1b490);
    memset_(g1b5bc, 0, sizeof g1b5bc);
}

/*@0e570*/ void f0e570(CTX)
{
    u8 n = g1b486, i = g1b487;
    u16 sum = 0;
    while (n) {
        u8 *d = DESC(i);
        if (d[0] == 3) sum = (u16)(sum + (d[1] ? d[4] - 4 : d[4]));
        if (++i >= 20) i = 0;
        n--;
    }
    g1b48e = sum;
    g1b48a &= 0xfe;
    g1b48c = 0;
    g1b48b = 0;
}

/*@0e5f0*/ void f0e5f0(CTX_ u8 c)
{
    g1b490[g1b484] = c;
    g1b480++;
    g1b484++;
    if (g1b484 >= 0x12c) g1b484 = 0;
}

/*@0e630*/ u8 f0e630(CTX)
{
    u8 c = g1b490[g1b482];
    g1b480--;
    g1b482++;
    if (g1b482 >= 0x12c) g1b482 = 0;
    return c;
}

/*@0e660*/ u8 f0e660(CTX)
{
    if (g1b48a & 1) return 0;
    return (u8)(g1b486 < 20 && g1b480 < 200);
}

/*@0e690*/ u8 f0e690(CTX_ u8 *tok)
{
    u8 *d = DESC(g1b487);
    u8 a = d[3], n;
    if (a) {
        d[3] = 0;
        g1b48a &= 0xfe;
        if (a != 1) {
            tok[0] = a;
            return 4;
        }
    }
    for (n = d[4]; n; n--) *tok++ = f0e630(CTXA);
    g1b486--;
    if (++g1b487 >= 20) g1b487 = 0;
    if (d[0] == 3) {
        g1b48b = d[1];
        g1b48c = w16(g1b48c + (d[1] ? d[4] - 4 : d[4]));
    }
    return d[0];
}

/*@0e740*/ void f0e740(CTX)
{
    u8 r, bl, *d, *p;
    if (g1939a && g1b486) {
        d = DESC(g1b487);
        if (d[1] == 1) {
            g1b48a |= 1;
            d[3] = 1;
            return;
        }
    }
    r = f092a0(CTXA_ g19330);
    if (r == 1 && g19330[0] == 0x7e) {
        switch (RD16(g19330 + 2)) {
        case 0:
            g1939a = 0;
            g1b46d = 0;
            g1c01c = 0x14;
            g1bff0 = 0x3c;
            return;
        case 1:
        case 9:
            g1b46d = g19330[4];
            return;
        case 2:
            g1939a = g19330[4];
            return;
        case 3:
            g1c01c = (u8)(g19330[4] << 2);
            return;
        case 4:
            g1bff0 = (u8)(g19330[4] << 2);
            return;
        default:
            break;
        }
    }
    g1b486++;
    d = DESC(g1b488);
    if (++g1b488 >= 20) g1b488 = 0;
    d[0] = d[1] = d[2] = d[3] = 0;
    d[4] = 0;
    if (r == 2) {
        f0eef0(CTXA_ g19330);
        r = 3;
        if (g1b43e & 0xc0) g19330[1] = 0x56;
    }
    d[0] = r;
    switch (r) {
    case 1:
        bl = 6;
        if (g19330[0] != 0x7e) break;
        if (RD16(g19330 + 2) > 0x17) {
            d[1] = 0x18;
            break;
        }
        if (RD16(g19330 + 2) == 0xc) {
            g1bff6 = 0;
            g19a59 = 0;
        }
        d[1] = 1;
        d[3] = 1;
        g1b48a |= 1;
        break;
    case 3:
        if (g1bff6 <= 2) {
            g1bff6++;
            if (g19330[2] == 0x58) {
                g19a59 = 1;
                if (g19330[3] == 0x51) g19330[3] = 0;
                else if (g19330[4] == 0x51) g19330[4] = 0;
            }
        }
        bl = (u8)(g19330[0] + 2);
        d[1] = g19330[1];
        g1b48e = (u16)(g1b48e + (g19330[1] ? bl - 4 : bl));
        break;
    case 4:
        switch (g19330[0]) {
        case 0x21: case 0x2e: case 0x3b: case 0x3e:
            g19330[0] = 0x2e;
            g1bff6 = 0;
            g19a59 = 0;
            break;
        case 0x28: case 0x2d: case 0x3a: case 0x5b:
            g19330[0] = 0x2c;
            break;
        case 0x29:
            g19330[0] = 0x7d;
            break;
        case 0x3f:
            g19330[0] = (u8)(g19a59 ? 0x2e : 0x3f);
            g1bff6 = 0;
            g19a59 = 0;
            break;
        case 0x7b: case 0x7d:
            g1bff6 = 0;
            g19a59 = 0;
            break;
        default:
            break;
        }
        bl = 1;
        d[1] = 1;
        d[3] = 1;
        g1b48a |= 1;
        break;
    case 5:
        bl = 6;
        if (g19330[0] > 0x4c) {
            d[3] = 1;
            g1b48a |= 1;
        }
        break;
    case 6:
        bl = 0;
        d[1] = 1;
        d[3] = 1;
        g1b48a |= 1;
        break;
    default:
        bl = 0;
        break;
    }
    d[4] = bl;
    for (p = g19330; bl; bl--) f0e5f0(CTXA_ *p++);
    if (g1939a) {
        if (r == 3 && g1b486 < 20 && g1b480 >= 0 && g1b480 < 0x12b) {
            u8 c;
            g1b486++;
            d = DESC(g1b488);
            if (++g1b488 >= 20) g1b488 = 0;
            switch (g1939a) {
            case 1: c = 0x2a; break;
            case 2: c = 0x7c; break;
            case 3: c = 0x5d; break;
            case 4: c = 0x2c; break;
            case 5: c = 0x2e; break;
            default: c = 0x40; break;
            }
            g19330[0] = c;
            d[4] = 1;
            d[0] = 4;
            d[1] = 1;
            f0e5f0(CTXA_ g19330[0]);
            d[3] = 1;
            g1b48a |= 1;
            return;
        }
        if (r == 4) {
            switch (g19330[0]) {
            case 0x2c: case 0x2e: case 0x3f: case 0x5d: case 0x7b: case 0x7d:
                if (g1939a >= 5) d[3] = 0x40;
                else if (g1939a > 2) d[3] = g19330[0];
                break;
            default:
                break;
            }
        }
        return;
    }
    if (r == 3 && g1b48e > g1bff0 && !(g1b46d & 1)) f0ecf0(CTXA);
}

/*@0ecf0*/ void f0ecf0(CTX)
{
    u16 lim = (u16)g1c01c;
    s16 dx = g1b48c;
    s16 top = w16((s32)g1b48e - lim);
    u8 prev = g1b48b, n = g1b486, i = g1b487;
    u8 *d = DESC(i);
    if (!n) return;
    do {
        if (d[0] == 3) {
            u8 al = d[1];
            if ((s32)lim < (s32)dx && (t216c8[al] & 0x40) && !(t216c8[prev] & 0x80)) {
                s8 b = (s8)(i - 1);
                if (b <= 0) b = 0x13;
                if (DESC(b)[1] == 0x18) return;
                if (al == 0x53 || al == 0x57 ||
                    (al == 0x54 && (s32)lim * 2 < (s32)dx) ||
                    (al == 0x55 && (s32)lim * 4 < (s32)dx) ||
                    (al == 0x51 && (s32)lim * 4 < (s32)dx)) {
                    d[3] = 0x5d;
                    g1b48a |= 1;
                    return;
                }
            }
            prev = d[1];
            dx = w16(dx + (d[1] ? d[4] - 4 : d[4]));
        }
        if (dx > top) return;
        if (++i >= 20) i = 0;
        d = DESC(i);
    } while (--n);
}

/*@0eee0*/ void f0eee0(CTX)
{
    f0eea0(CTXA);
}

/*@112d0*/ void f112d0(CTX)
{
    g1b46d = 0;
    g192de = 4;
}

/*@112e0*/ void f112e0(CTX)
{
    memmove_(g1c028, t20f80 + 0x10, 6);
    g1b674 = 4;
    g1bfc0 = 2;
    g193a1 = 0;
}

/*@11320*/ void f11320(CTX)
{
    g1a8b8 = -1;
    g19a74 = g1e3bd + 2;
    g1b69c = -1;
    f11c40(CTXA_ g1c028, &g1e3b0);
    f11390(CTXA_ t20f80 + 0x18);
    g19a5e = 0;
    g1e3bd[0xc] = 0x4c;
}

/*@11370*/ u8 f11370(CTX)
{
    return (u8)(*g19a74 == 0x5c);
}

/*@11380*/ u8 f11380(CTX)
{
    return (u8)(g1bfc0 >= 2);
}

/* Append a phoneme record built from token tok; *rec receives its start. */
/*@11c40*/ void f11c40(CTX_ const u8 *tok, u8 **rec)
{
    *++g19a74 = tok[0];
    if (*g19a74 == 0x4c) {
        *rec = g19a74;
        return;
    }
    *rec = g19a74;
    *++g19a74 = tok[4];
    *++g19a74 = tok[5];
    *++g19a74 = tok[1];
    *++g19a74 = tok[2];
}

/* Error report hook (empty in the original). */
/*@0bb90*/ void f0bb90(s16 code)
{
    (void)code;
}
