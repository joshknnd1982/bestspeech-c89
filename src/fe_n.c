/*
 * fe_n.c - timing and pitch target generation for a clause: segment
 * durations / transition records (0x1000bc50 ...) and the pitch contour
 * (0x100129c0 ...).
 * Original: 0x1000bc50-0x1000c4fa, 0x100129c0-0x10012ff1, 0x10013100.
 */
#include "bst_fe.h"

#define PH(i) (g1e3bd[3 + (s32)(i)])

/*@0bc50*/ void f0bc50(CTX)
{
    u8 cur = g1c008, prev = 0, al;
    struct item X, Y, Z;
    s16 bx;
    X.c = 0;
    X.pos = 0;
    Y.c = 0;
    Y.pos = 0;
    Z.c = 0;
    Z.pos = 0;
    f11fb0(CTXA_ g1b69c, &g1c030);
    g1a8b8 = g1c030.pos;
    g1b628.pos = 0;
    g1b470.pos = 0;
    f11f50(CTXA_ -1, &g19a68);
    f11e20(CTXA_ 0, &g19a7c);
    f11e20(CTXA_ g19a7c.pos, &g19a54);
    g19a6c.pos = 0;
    g1c00c.pos = 0;
    g19a6c.c = 0;
    g1c030.pos = 0;
    g1c00c.c = 0;
    g1c030.c = 0;
    bx = 0;
    if (g1a8b8 >= 0) {
        do {
            u8 c, cl, dl;
            if (g1b470.pos == bx) f11ef0(CTXA_ bx, &g1b470);
            if ((s32)Z.pos - bx == -1) g1c00c = Z;
            if (g19a7c.pos == bx) {
                Z = g19a7c;
                g19a7c = g19a54;
                f11e20(CTXA_ g19a7c.pos, &g19a54);
            }
            if ((s32)Y.pos - bx == -1) g1c030 = Y;
            if (g19a68.pos == bx) {
                Y = g19a68;
                f11f50(CTXA_ bx, &g19a68);
            }
            if ((s32)X.pos - bx == -1) g19a6c = X;
            if (g1b628.pos == bx) {
                X = g1b628;
                f11e90(CTXA_ bx, &g1b628);
            }
            c = PH(bx);
            g19a50 = (u8)((t216c8[c] & 1) && g19a68.pos >= bx && g19a68.pos < g19a7c.pos);
            g1b46c = f12010(CTXA_ g19a54.pos);
            cl = PH(bx);
            if (cl == 0x7c) {
                s16 s = bx;
                bx = w16(bx + 6);
                f10cf0(CTXA_ PH(s + 1), PH(s + 2), PH(s + 3), PH(s + 4), PH(s + 5));
                goto next;
            }
            dl = t216c8[cl];
            if ((dl & 0x10) && (cl == 0x4f || cl == 0x50 || cl == 1)) g1a911 = 1;
            else if (dl & 8) g1a911 = 0;
            if (cl < 1 || cl > 0x30) goto next;
            prev = cur;
            cur = cl;
            switch (cl) {
            case 0xe: case 0xf: case 0x10:
                f0c1c0(CTXA_ prev, cur);
                f0c210(CTXA_ 100, bx, 0);
                break;
            case 0x13: case 0x14: case 0x15: case 0x17: case 0x1b: case 0x1d:
                f0c210(CTXA_ 100, bx, 0);
                f0c1c0(CTXA_ prev, cur);
                f0c210(CTXA_ 100, bx, 1);
                break;
            case 0x19: case 0x1a:
                f0c210(CTXA_ 100, bx, 0);
                f0c1c0(CTXA_ prev, cur);
                break;
            case 0x1e: case 0x1f: case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25:
            case 0x26: case 0x27: case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c: case 0x2d:
            case 0x2e:
                f0c210(CTXA_ 100, bx, 0);
                f0c1c0(CTXA_ prev, cur);
                f0c210(CTXA_ f109f0(CTXA_ bx, 1), bx, 1);
                f0c210(CTXA_ 100, bx, 2);
                break;
            case 0x2f:
                f0c1c0(CTXA_ prev, cur);
                f0c210(CTXA_ 100, bx, 1);
                break;
            case 0x30:
                f0c1c0(CTXA_ prev, cur);
                break;
            default:
                f0c210(CTXA_ 100, bx, 0);
                f0c1c0(CTXA_ prev, cur);
                f0c210(CTXA_ 100, bx, 1);
                f0c210(CTXA_ 100, bx, 2);
                break;
            }
        next:
            bx++;
        } while (g1a8b8 >= bx);
    }
    f11e20(CTXA_ g1a8b8, &g19a7c);
    if (PH(g1a8b8) == 0x4e || g19a7c.c == 0) {
        al = 0x30;
        g19a7c.c = 0x30;
    } else {
        al = cur;
    }
    g1c008 = al;
    f0c1c0(CTXA_ cur, g19a7c.c);
}

/* Transition record between phonemes a and b. */
/*@0c1c0*/ void f0c1c0(CTX_ u8 a, u8 b)
{
    f02910(CTXA_ g1c01a, (s16)f0c4e0(a, b), 0, 0);
    if (g1c018 == 0xd0) g1c018 = 0;
    g1c01a = 0;
}

/* Target record k (0..2) of the segment at pos with duration base. */
/*@0c210*/ void f0c210(CTX_ s16 base, s16 pos, u8 k)
{
    u8 c, f;
    s16 w = 100, di, si, bp;
    s32 off;
    g1c01a++;
    c = PH(pos);
    f10bc0(CTXA);
    di = base;
    if (GET_g1e646() != 0 && (t21648[c] & 2) && k == 2) di = w16(sar32(di, 2));
    f = t21648[c];
    if (f & 0x80) {
        if (k == 2 && f10bf0(CTXA)) di = 0x3c;
    } else if (((f & 0x22) && k == 0) || ((f & 0x10) && k == 0) || !(f & 0x32)) {
        if (f10620(CTXA_ pos)) {
            di = w16(sar32(di, 1));
            if ((f & 0x44) == 0x40 && (t21648[g19a7c.c] & 0x80) && (t21648[g1c00c.c] & 0x80)) w = 0x91;
        } else if (f108e0(CTXA_ pos)) {
            di = w16(idiv32((s32)di * 7, 10));
        } else if (f10870(CTXA_ pos)) {
            if (!(f & 0x12) || (!(t21648[g19a7c.c] & 0x12) && !(t21648[g1c00c.c] & 0x12)))
                di = w16(idiv32((s32)di * 6, 10));
        }
    } else if ((c == 4 || c == 5 || c == 6 || c == 7) && k != 1 && f10620(CTXA_ pos)) {
        di = w16(idiv32((s32)di * 7, 10));
    }
    off = (s32)k + 6 * ((s32)c * 2 + ((t21648[g19a7c.c] & 0x80) ? 0 : 1));
    si = t22b58[off];
    bp = t22b58[off + 3];
    if (si != 0x7f) si = w16(si + idiv32((s32)w - 100, 5));
    if (f0df50(c)) {
        if (!f0df50(g1c00c.c) || g1c00c.c == 0) {
            if (k == 0) {
                si = w16(si - 5);
                goto out;
            }
        }
        if ((!f0df50(g19a7c.c) || g1c00c.c == 0) && k == 2) {
            si = 0x7f;
            bp = w16(bp - 5);
            goto out;
        }
        if (k != 0) {
            si = 0x7f;
            if (k != 2) goto out;
        }
        si = 0x7f;
        bp = 0x7f;
    }
out:
    di = w16(di - sar32(di, 4));
    f029a0(CTXA_ (s16)f0c4c0(c, k), w16(sar32((s32)di + 1, 1)), (u8)si, (u8)bp);
}

/*@0c4c0*/ u16 f0c4c0(u8 a, u8 b)
{
    return (u16)((a - 1) * 3 + b);
}

/*@0c4e0*/ u16 f0c4e0(u8 a, u8 b)
{
    return (u16)(a * 0x30 + b);
}

/* Pitch contour of the clause. */
/*@129c0*/ void f129c0(CTX)
{
    struct {
        s16 pos;
        s8 tone;
        u8 kind;
    } T[0x50];
    s8 k, cnt = -1;
    u8 seen = 0;
    s16 amp = 0, carry = 0, bx, si, bp, v;
    s32 last;
    s16 q;
    /* uninitialised in the original (the kind of the final entry is read) */
    memset_(T, 0, sizeof T);
    g19a51 = 0;
    v = (s16)((PH(6) != 0x49) ? 3 : PH(10));
    switch (v) {
    case 1: f11110(CTXA_ 4, 0); break;
    case 3: f11110(CTXA_ -4, 0); break;
    case 4: f11110(CTXA_ -4, 10); break;
    case 5: f11110(CTXA_ 4, 10); break;
    case 6: f11110(CTXA_ 0, -10); break;
    case 7: f11110(CTXA_ 0, 10); break;
    default: f11110(CTXA_ 0, 0); break;
    }
    f11fb0(CTXA_ g1b69c, &g1c030);
    g1a8b8 = g1c030.pos;
    bx = 0;
    f11f50(CTXA_ -1, &g19a68);
    g1b628.pos = 0;
    g19a6c.pos = 0;
    g19a6c.c = 0;
    g1c030.pos = 0;
    g1c030.c = 0;
    if (g1a8b8 > 0) {
        do {
            s16 s = bx;
            u8 al;
            if ((s32)g19a68.pos - s == -1) {
                g1c030 = g19a68;
                f11f50(CTXA_ bx, &g19a68);
            }
            if ((s32)g1b628.pos - s == -1) {
                g19a6c = g1b628;
                f11e90(CTXA_ bx, &g1b628);
            }
            al = PH(s);
            if (al == 0x7c) {
                bx = w16(bx + 6);
            } else if ((t216c8[al] & 4) && al != 0x48) {
                cnt++;
                T[cnt].tone = w8(al - 0x3d);
                T[cnt].pos = (g1c030.pos >= g19a6c.pos) ? g1c030.pos : g19a6c.pos;
                if (T[cnt].pos == g19a6c.pos && (s32)g19a6c.pos - s == -3) T[cnt].kind = 2;
                else T[cnt].kind = 1;
            }
            bx++;
        } while (g1a8b8 > bx);
    }
    {
        u8 c = PH(g1a8b8 + 3);
        cnt++;
        if (t216c8[c] & 4) T[cnt].tone = w8(c - 0x3d);
        else T[cnt].tone = 4;
    }
    T[cnt].pos = g1a8b8;
    last = cnt;
    si = T[0].pos;
    while (T[1].pos > si) {
        if (PH(si) == 0x7c) {
            s16 s = si;
            si = w16(si + 6);
            f10de0(CTXA_ &PH(s + 1));
        }
        si++;
    }
    k = 0;
    if (cnt > 0) {
        do {
            u8 c;
            if (g1b628.pos == k) f11e90(CTXA_ si, &g1b628);
            bp = T[k + 1].pos;
            si = T[k].pos;
            bx = w16(bp - si);
            if (bx > 1) {
                bx = w16(f12f00(CTXA_ w16(si + 1), w16(bp - 1)) + 1);
                if (t216c8[PH(bp)] & 8) bx--;
            }
            bx = w16(bx + carry);
            c = PH(bp);
            carry = 0;
            if (t216c8[c] & 8) {
                if (t21648[PH(si)] & 0x80) {
                    carry = f12f60(CTXA_ bp);
                    bx = w16(bx - carry);
                }
                amp = 0x55;
            } else if (t21648[c] & 0x80) {
                if (bx == 0) {
                    s16 r, cx;
                    f11e90(CTXA_ si, &g1b628);
                    r = f12eb0(CTXA_ si);
                    cx = T[k + 2].pos;
                    if ((t216c8[PH(cx)] & 8) && r == 0 && (g1b628.c == 0 || g1b628.pos > cx)) amp = 0x2d;
                    else amp = 0x50;
                } else {
                    amp = (s16)(T[k + 1].kind == 2 ? 0x50 : 5);
                }
            } else {
                f06320(CTXA_ 0x30);
                return;
            }
            if (g19a51 && T[k].tone >= 5) {
                if (seen) {
                    u8 kd = T[k].kind;
                    if (kd == 1 || (kd == 2 && T[k - 1].tone <= 0 && (t21648[PH(si)] & 0x80))) f111d0(CTXA);
                } else {
                    seen = 1;
                }
            }
            q = w16(idiv32(0x2b11L, f12fc0(CTXA_ T[k].tone)));
            f02a20(CTXA_ 2, (u8)q, bx, amp);
            if (k > 0) {
                while (si < bp) {
                    if (PH(si) == 0x7c) {
                        s16 s = si;
                        si = w16(si + 6);
                        f10de0(CTXA_ &PH(s + 1));
                    }
                    si++;
                }
            }
            k++;
        } while (k < cnt);
    }
    q = w16(idiv32(0x2b11L, f12fc0(CTXA_ T[last].tone)));
    if (carry != 0) f02a20(CTXA_ 2, (u8)q, carry, 0x55);
    f02a20(CTXA_ 1, (u8)q, 0, 0);
}

/*@12e90*/ u8 f12e90(u8 c)
{
    return (u8)((t21648[c] & 0x80) >> 7);
}

/* Number of vowel codes following pos. */
/*@12eb0*/ s16 f12eb0(CTX_ s16 pos)
{
    s16 si = w16(pos + 1), di = si;
    if (f12e90(PH(si))) {
        do {
            di++;
        } while (f12e90(PH(di)));
    }
    return w16(di - si);
}

/* Number of syllable nuclei between a and b. */
/*@12f00*/ s16 f12f00(CTX_ s16 a, s16 b)
{
    struct item L;
    s16 n = 0;
    f11e20(CTXA_ w16(a - 1), &L);
    if (L.pos == 0) return 0;
    while (!(L.pos > b)) {
        n++;
        f11e20(CTXA_ L.pos, &L);
        if (L.pos == 0) break;
    }
    return n;
}

/*@12f60*/ s16 f12f60(CTX_ s16 pos)
{
    struct item L;
    s16 si = pos, di = 0;
    for (;;) {
        f11dc0(CTXA_ si, &L);
        si = L.pos;
        if (L.c == 0) return 0;
        if (f12e90(PH(si))) return di;
        di++;
    }
}

/* Pitch (Hz) of contour point t (-3..10). */
/*@12fc0*/ s16 f12fc0(CTX_ s8 t)
{
    if (t < -3) t = -3;
    else if (t > 10) t = 10;
    if (g1b632 & 4) return g1b680[3 + t];
    return g1b650[3 + t];
}

/*@13100*/ void f13100(CTX)
{
    f0bc50(CTXA);
    f129c0(CTXA);
}
