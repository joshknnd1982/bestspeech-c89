/*
 * fe_k.c - input character source, phoneme-text output, stress assignment,
 * segmental duration rules and pitch-range (base/top) settings.
 * Original: 0x1000b9a0, 0x1000bba0, 0x1000dd40-0x1000df80,
 * 0x1000ffc0-0x100111d0.
 */
#include "bst_fe.h"

#define PH(i) (g1e3bd[3 + (s32)(i)])

/* Next input character from the text (0x1001e3b8); returns -1 at the end.
   Line breaks become clause ends, chars >= 0x80 are mapped through t20f20. */
/*@0b9a0*/ s16 f0b9a0(CTX)
{
    s16 si = g1c440;
    u16 bx;
    if (si == -1) {
        bx = 0x2c;
        si = 0;
        goto out;
    }
    bx = *g1e3b8;
    if (bx == 0) {
        if (si == 0) {
            si = 1;
            bx = 0x7d;
        } else if (si < 3) {
            si++;
            bx = 0x20;
        } else {
            g1c440 = 0;
            return -1;
        }
        goto out;
    }
    g1e3b8++;
    if (g96288 & 1) {
        if (bx == 0xa || bx == 9) {
            while (*g1e3b8 == 0xa || *g1e3b8 == 0xd || *g1e3b8 == 9) {
                bx = 0xa;
                g1e3b8++;
            }
            si = -1;
            bx = (u16)(bx == 9 ? 0x5d : 0x7d);
        }
        goto out;
    }
    if (bx == 0xa && g962b4 == 0 && *g1e3b8 == 0xd) {
        u8 di;
        do {
            g1e3b8++;
            di = *g1e3b8;
        } while (crt_isctype(di, 8));
        bx = 0x7d;
        si = (s16)(di == 0 ? 1 : -1);
    }
out:
    bx &= 0xff;
    g1c440 = si;
    if (bx >= 0x80 && !(g96288 & 2)) bx = t20f20[bx];
    if (crt_isctype(bx, 0x10)) {
        g962b4 = 1;
        return (s16)bx;
    }
    if (!crt_isctype(bx, 8)) g962b4 = 0;
    return (s16)bx;
}

/* Append a character to the GetPhBuf output buffer. */
/*@0bba0*/ void f0bba0(CTX_ s16 c)
{
    if (g96284 > g96280) {
        if (c == 0xa) c = 0x20;
        g9627c[g96280] = (u8)c;
        g96280++;
        g9627c[g96280] = 0;
    }
}

/*@0dd40*/ u8 f0dd40(CTX_ u8 c, u8 *tok)
{
    u8 f = t216c8[c];
    if (f & 8) {
        tok[0] = c;
        tok[3] = 0;
        tok[5] = 0;
        tok[4] = 0;
        tok[2] = 0;
        tok[1] = 0;
        g1bffe = 1;
        g1b478 = 1;
        return 0;
    }
    if (f & 4) {
        if (g1b478) {
            tok[1] = c;
            g1b478 = 0;
        } else if (g1bffe) {
            tok[2] = c;
            g1bffe = 0;
        }
        return 0;
    }
    if (c == 0x5c && (tok[0] == 0x4e || tok[0] == 0x4d)) {
        g1bffe = 0;
        g1b478 = 0;
        return 1;
    }
    return 0;
}

/* Collect a phoneme into a token being built (count = bytes used). */
/*@0dde0*/ void f0dde0(CTX_ u8 c, s16 *count, u8 *tok)
{
    s16 cx, idx;
    if (g1b433) return;
    cx = *count;
    if (cx >= 0x60) {
        g1b433 = 1;
        return;
    }
    if ((t21648[c] & 0x80) || c == 0x4c || c == 0x49) {
        *count = w16(cx + 1);
        g1b640 = *count;
        *count = w16(*count + 1);
        g1b3fa = *count;
        *count = w16(*count + 1);
        g1b6e2 = *count;
        *count = w16(*count + 1);
        tok[cx + 3] = 0;
        tok[cx + 4] = 0;
        tok[cx + 5] = 0;
        idx = cx;
    } else if ((t216c8[c] & 2) || f0df30(c)) {
        if (g1b640 == -1) return;
        idx = g1b640;
        g1b640 = -1;
    } else if (t216c8[c] & 4) {
        if (g1b3fa != -1) {
            idx = g1b3fa;
            g1b640 = -1;
            g1b3fa = -1;
        } else {
            if (g1b6e2 == -1) return;
            idx = g1b6e2;
            g1b6e2 = -1;
        }
    } else {
        idx = *count;
        *count = w16(idx + 1);
        g1b6e2 = -1;
        g1b3fa = -1;
        g1b640 = -1;
    }
    tok[idx + 2] = c;
}

/* Stress mark characters 0x76..0x7b. */
/*@0df30*/ u8 f0df30(u8 c)
{
    return (u8)(c >= 0x76 && c <= 0x7b);
}

/*@0df50*/ u8 f0df50(u8 c)
{
    return (u8)((t21648[c] & 0x80) || c == 8 || c == 9 || c == 0x12);
}

/*@0df80*/ u8 f0df80(CTX_ s16 pos)
{
    s16 si = w16(pos + 1), di;
    u8 cl = PH(si);
    if (t216c8[cl] & 8) return 0;
    di = g1b69c;
    for (;;) {
        if (di <= si) return 0;
        if (cl == 0x7c) si = w16(si + 6);
        else if (cl == 0x4f || cl == 0x50 || cl == 0x51) return 1;
        si++;
        cl = PH(si);
        if (t216c8[cl] & 8) return 0;
    }
}

/*@0ffc0*/ void f0ffc0(CTX_ u8 *s, u8 *e)
{
    u8 *b = s + 1, *p;
    s16 dx = 0, bp = 0;
    for (p = b; p < e; p++) {
        if (*p == 0x4b) dx = 1;
        if (*p == 0x51) bp = 1;
    }
    if (*s == 0x51 && dx) {
        for (; b < e; b++) {
            if (*b == 0x4b || *b == 0x4c) {
                f100d0(CTXA_ s, b - 1 + 0);
                b++;
                *s = 0;
                if (b < e) f100d0(CTXA_ b, e);
                return;
            }
        }
        return;
    }
    if (bp && dx) {
        for (; b < e; b++) {
            if ((*b == 0x4b || *b == 0x4c) && b[1] == 0x51) {
                f100d0(CTXA_ s, b - 1);
                b++;
                if (b < e) f100d0(CTXA_ b, e);
                *b = 0;
                return;
            }
        }
        return;
    }
    f100d0(CTXA_ s, e);
}

/*@100a0*/ u8 f100a0(u8 c)
{
    if (c == 0x24 || c == 0x25) return 6;
    if (c == 0x2e || c == 0x29 || c == 0x23) return 4;
    return 0;
}

static u8 stress_digit(u8 bl)
{
    if (bl & 1) return (u8)((bl & 4) ? 0x32 : 0x35);
    return (u8)((bl & 4) ? 0x37 : 0x36);
}

/* Assign stress digits to the vowels of one word (p..end). */
/*@100d0*/ void f100d0(CTX_ u8 *p, u8 *end)
{
    s16 n = 0, lo = 1, last = 0, flagA = 1, mark = 0, ni = 0;
    u8 fl[28];
    u8 *P[27];
    u8 bl = g19a5e;
    s16 si, dx;
    memset_(fl, 0, sizeof fl);
    memset_(P, 0, sizeof P);
    if (p < end) {
        do {
            u8 al = *p;
            if (t216c8[al] & 0x10) {
                switch (al) {
                case 0x4f: case 0x50:
                    if (!(bl & 2)) bl |= 5;
                    break;
                case 0x51:
                    if (!(bl & 2)) bl |= 1;
                    break;
                case 0x52:
                    if (!(bl & 1)) bl |= 6;
                    break;
                default:
                    break;
                }
            } else if ((t21648[al] & 0x80) && n < 0x19) {
                u8 c;
                n++;
                c = *p++;
                fl[n + 1] = 0;
                P[n] = p;
                fl[n] |= f100a0(c);
                if (f0df30(*p)) {
                    mark = 1;
                    p += 2;
                } else {
                    c = *p;
                    if (c == 0x36) {
                        if (bl & 1) *p = 0x35;
                        fl[n] |= 0x10;
                        fl[n - 1] |= 1;
                        last = n;
                        fl[n + 1] |= 1;
                    } else if (c == 0x35) {
                        if (bl & 1) *p = 0x33;
                        fl[n] |= 0x20;
                        flagA = 0;
                    } else if (c == 0x37 || c == 0x38) {
                        fl[n] |= 0x10;
                        fl[n - 1] |= 1;
                        last = n;
                        fl[n + 1] |= 1;
                    }
                    p += 2;
                }
            } else if (al == 0x49) {
                ni = n;
                *p = 0;
                if (t21648[p[-1]] & 1) fl[n] |= 8;
            } else if (al == 0x4c) {
                if (t21648[p[-1]] & 1) fl[n] |= 8;
            }
            p++;
        } while (p < end);
    }
    if ((t21648[p[-1]] & 1) && ni == 0) fl[n] |= 8;
    ni = n;
    if (last == 0 && n != 0) {
        if (n == 1) {
            u8 *q = P[1];
            flagA = 0;
            if (!(t216c8[*q] & 2)) *q = stress_digit(bl);
            goto final;
        }
        if (n > 1) {
            while (*P[n] == 0x76) {
                n--;
                if (n <= 1) break;
            }
        }
        if (n > 1) {
            do {
                if (*P[lo] != 0x76) break;
                lo++;
            } while (lo < n);
        }
        if (mark) {
            si = n;
            dx = 4;
            if (lo <= si) {
                do {
                    u8 *q = P[si];
                    switch (*q) {
                    case 0x76:
                        if (dx == 2) dx = 1;
                        break;
                    case 0x77:
                        if (!(fl[si] & 0x22)) {
                            *q = stress_digit(bl);
                            dx = 4;
                            last = si;
                            fl[si] |= 0x10;
                            fl[si - 1] |= 1;
                            fl[si + 1] |= 1;
                        }
                        break;
                    case 0x78:
                        dx = 1;
                        break;
                    case 0x79:
                        dx = 0;
                        break;
                    case 0x7a:
                        if (flagA && !(fl[si] & 2)) *q = (u8)((bl & 1) ? 0x33 : 0x35);
                        dx = 0;
                        n = si;
                        break;
                    case 0x7b:
                        *q = 0x33;
                        dx = 0;
                        n = si;
                        break;
                    default:
                        if (dx == 2 && !(fl[si] & 0x22)) {
                            *q = stress_digit(bl);
                            last = si;
                            fl[si] |= 0x10;
                            fl[si - 1] |= 1;
                            fl[si + 1] |= 1;
                        }
                        break;
                    }
                    dx++;
                    si--;
                } while (lo <= si);
            }
        }
        if (last == 0) {
            if (lo + 2 < n) {
                n = w16(n - 2);
                if (lo < n) {
                    do {
                        if (!(fl[n] & 2) && *P[n] != 0x76) break;
                        n--;
                    } while (lo < n);
                }
            } else {
                n = lo;
            }
            if (n < ni) {
                do {
                    if (!(fl[n] & 2) && !(t216c8[*P[n]] & 2)) break;
                    n++;
                } while (n < ni);
            }
            if (!(fl[n] & 2) && !(t216c8[*P[n]] & 2)) {
                fl[n] |= 0x10;
                fl[n - 1] |= 1;
                fl[n + 1] |= 1;
                *P[n] = stress_digit(bl);
            }
        }
    }
final:
    if (ni > 0) {
        do {
            u8 *q;
            if (flagA && ni != 0) {
                u8 c = fl[ni];
                if (!(c & 0x14) && (!(c & 1) || (c & 8))) {
                    if (!(g1b46d & 8) || *P[ni] == 0) *P[ni] = (u8)((bl & 1) ? 0x33 : 0x35);
                }
            }
            q = P[ni];
            if (*q == 0 || f0df30(*q)) *q = 0x32;
            ni--;
        } while (ni != 0);
    }
}

/*@10620*/ u8 f10620(CTX_ s16 pos)
{
    u8 cl = PH(pos);
    if (!(g1b470.c < 3 && g1b470.c > 0 && (t21648[g19a7c.c] & 0x80))) {
        if (!g19a50) return 0;
        if (!(t21648[g19a7c.c] & 0x80)) return 0;
    }
    if (!g1c00c.c) return 0;
    if (cl == 8 || cl == 0xa || cl == 0x12 || cl == 9 || cl == 0x19) return 0;
    return 1;
}

/*@10690*/ u8 f10690(CTX)
{
    u8 al = g1b46c, c;
    if (g19a7c.c == 0x12 && (g19a54.c == 0xf || g19a54.c == 0xe)) {
        g19a7c.c = 0xf;
        f11e20(CTXA_ g19a54.pos, &g19a54);
        al = f12010(CTXA_ g19a54.pos);
    }
    if (g19a50 || al) return 0;
    c = g19a54.c;
    if (t21648[c] & 4) return 0;
    switch (g19a7c.c) {
    case 0xe:
        return (u8)(c == 2 || c == 0x16 || c == 0x17);
    case 0xf:
        return (u8)(c == 2 || c == 3 || c == 0xb || c == 0xd || c == 0x18 || c == 0x19 || c == 0x1b);
    case 0x10:
        return (u8)(c == 2 || c == 0x1c || c == 0x1d);
    case 0x11:
        return (u8)(c == 2 || c == 3 || c == 0xb || c == 0xd || c == 0x18 || c == 0x19 ||
                    c == 0x1b || c == 0x1c || c == 0x1d);
    case 0x12:
        return (u8)(c == 1 || c == 2 || c == 3 || c == 0xb || c == 0xd || (c >= 0x16 && c <= 0x19) ||
                    c == 0x1b || c == 0x1c || c == 0x1d);
    case 0x14:
        return (u8)(c == 2);
    default:
        return 0;
    }
}

/*@10870*/ u8 f10870(CTX_ s16 pos)
{
    u8 c = PH(pos);
    if (!(t21648[c] & 1)) return 0;
    if (!((t216c8[c] & 1) && g1c030.pos >= g1c00c.pos)) {
        if (t21648[g1c00c.c] & 1) return 1;
    }
    if (!(t21648[g19a7c.c] & 1)) return 0;
    if (!g19a50) return 1;
    if (g1b470.c >= 5) return 0;
    return 1;
}

/*@108e0*/ u8 f108e0(CTX_ s16 pos)
{
    u8 bl;
    if (g1c00c.c < 1 || g1c00c.c > 0x2e) return 0;
    if (g19a7c.c < 1 || g19a7c.c > 0x2e) return 0;
    bl = PH(pos);
    if ((t21648[bl] & 0x44) != 0x40) return 0;
    if ((t21648[g1c00c.c] & 0x44) == 0x40) return 1;
    if ((t21648[g19a7c.c] & 0x44) == 0x40) return 1;
    if (f10980(bl, g1c00c.c)) return 1;
    if (f10980(bl, g19a7c.c)) return 1;
    return 0;
}

/*@10980*/ u8 f10980(u8 a, u8 b)
{
    switch (a) {
    case 1: return (u8)(b == 4);
    case 2: return (u8)(b == 5);
    case 3: return (u8)(b == 7);
    case 0xd: return (u8)(b == 6);
    default: return 0;
    }
}

/* Duration of the segment at pos (mode selects the column of t22da8). */
/*@109f0*/ s16 f109f0(CTX_ s16 pos, u8 mode)
{
    u8 bl = PH(pos);
    u8 loc_c = g19a7c.c;
    s16 si = t22da8[bl * 3 + mode], ax;
    u8 r = f10bc0(CTXA);
    if ((loc_c != 0 && !(t21648[loc_c] & 4) && loc_c != 0x2f && !g19a50) || f10690(CTXA)) {
        if (t21648[loc_c] & 0x40) si = w16(si + 0x19);
        si = w16(si + t92fc0[g1b470.c]);
    } else {
        si = w16(si * 5);
        ax = w16(idiv32(si, 4));
        if (r == 2) ax = w16(idiv32(w16((s32)ax * 7), 5));
        si = w16(idiv32(w16((s32)t92fd8[g1b470.c * 2] * ax), t92fd8[g1b470.c * 2 + 1]));
        if (g19a50) {
            si = w16(si + 0x32);
            if ((t21648[g19a7c.c] & 0x80) && g1b470.c > 3) si = w16(si + 0x1e);
        } else if ((t21648[loc_c] & 0x40) && g1b470.c > 5) {
            if (r == 2) {
                si = w16(si + 0x5f);
                si = w16(si * 3);
                si = w16(idiv32(si, 4));
            } else {
                si = w16(si + 0x19);
            }
        }
    }
    if (r == 2) si = w16(si + 0x41);
    else if (r == 0) si = w16(si + 0x14);
    si = w16(si + t92f58[PH(pos)]);
    si = w16(si - 0x3c);
    if ((bl == 0x1f || bl == 0x20 || bl == 0x21) && si < 0x37) si = 0x37;
    else if (bl == 0x24 && si < 5) si = 5;
    else if (si < 0x1e) si = 0x1e;
    if (g1b632 & 4) si = g1b450[g1b470.c];
    return si;
}

/*@10bc0*/ u8 f10bc0(CTX)
{
    if (!g1b628.c && g19a68.c == 0x4e) return 2;
    return (u8)(g19a6c.c != 0);
}

/*@10bf0*/ u8 f10bf0(CTX)
{
    u8 f = t21648[g19a7c.c];
    s32 i;
    if (!(f & 1) || g19a7c.c == 9 || g19a7c.c == 8 || !(f & 4)) return 0;
    for (i = g19a7c.pos; i <= (s32)g19a68.pos; i++) {
        u8 d = t21648[PH(i)];
        if ((d & 1) && !(d & 4)) return 1;
        if (d & 0x80) return 1;
    }
    return 0;
}

/*@10c60*/ void f10c60(CTX_ s16 c)
{
    g1b66c = c;
}

/*@10c70*/ void f10c70(CTX)
{
    g1b66c = 0;
}

/*@10c80*/ s16 f10c80(CTX)
{
    s16 c;
    if (g1bfff) return -1;
    c = g1b66c;
    if (c) {
        g1b66c = 0;
        return c;
    }
    return f0b9a0(CTXA);
}

/*@10cb0*/ void f10cb0(CTX_ u8 c)
{
    f0bba0(CTXA_ w8(c));
}

/*@10cc0*/ void f10cc0(CTX_ const u8 *s)
{
    if (s[0] == 0x50 && s[1] == 0x20) s++;
    while (*s) f10cb0(CTXA_ *s++);
}

/*@10cf0*/ void f10cf0(CTX_ u8 c, u8 a, u8 b, u8 d, u8 e)
{
    switch (c) {
    case 0x44: case 0x49: case 0x50: case 0x62: case 0x66: case 0x68: case 0x6c:
        return;
    default:
        break;
    }
    f02910(CTXA_ 0, w16(0xf000L | c), w16(f10dd0(a, b)), w16(f10dd0(d, e)));
}

/*@10dd0*/ u16 f10dd0(u8 hi, u8 lo)
{
    return (u16)((hi << 8) | lo);
}

/*@10de0*/ void f10de0(CTX_ const u8 *tok)
{
    s16 bx = w16(f10dd0(tok[1], tok[2]));
    s16 ax = w16(f10dd0(tok[3], tok[4]));
    switch (tok[0]) {
    case 0x44:
        g19a51 = (u8)bx;
        break;
    case 0x50:
        f11110(CTXA_ bx, ax);
        break;
    case 0x66:
        f10fc0(CTXA_ bx, 0, 3, 0);
        break;
    case 0x68:
        f10fc0(CTXA_ -0x6b, -0x6b, -0x6b, bx);
        break;
    case 0x6c:
        f10fc0(CTXA_ -0x6b, bx, -0x6b, -0x6b);
        break;
    case 0x76:
        if (bx > 0 && bx <= 6) g1c00a = bx;
        else if (bx == 0) g1c00a = 1;
        f10fc0(CTXA_ g1a8c0[g1c00a], 0, 3, 0);
        break;
    default:
        break;
    }
}

/* Recompute the pitch contour points g1b650 from base a, mid b, top c. */
/*@10f30*/ void f10f30(CTX_ s16 a, s16 b, s16 c)
{
    s16 q = w16(idiv32((s32)b - a, 3));
    s32 d = w16(c - b);
    u8 k;
    g1b650[0] = a;
    g1b650[1] = w16(a + q);
    g1b650[2] = w16(b - q);
    g1b650[3] = b;
    for (k = 4; k <= 0xd; k++) {
        g1b650[k] = w16(g1b650[3] + idiv32((s32)(k - 3) * d, 10));
        f0eea0(CTXA);
    }
}

/*@10fc0*/ void f10fc0(CTX_ s16 a, s16 b, s16 c, s16 d)
{
    s8 cc = w8((u8)c);
    if (a != -0x6b) {
        if (a < 0x2b || a > 0x258) a = g1a8c0[g1c00a];
        g19a48 = a;
    }
    if (b != -0x6b) {
        if (b == 0) {
            g19a4a = w16(sar32(g19a48, 2) + g19a48);
        } else {
            g19a4a = w16(idiv32((idiv32((s32)b * 20, 100) + 100) * g19a48, 80));
            if (g19a4a < 0x2b) g19a4a = 0x2b;
            else if (g19a4a > 0x258) g19a4a = 0x258;
        }
    }
    if (cc != -0x6b) {
        g19a4c = cc;
        if (cc < -3 || cc > 10) g19a4c = 3;
    }
    if (d != -0x6b) {
        if (d == 0) {
            g19a4e = w16(g19a48 + g19a48);
        } else {
            g19a4e = w16(idiv32(((s32)d + 200) * g19a48, 100));
            if (g19a4e < 0x2b) g19a4e = 0x2b;
            else if (g19a4e > 0x258) g19a4e = 0x258;
        }
        g1a6b6 = g19a4e;
    }
    f10f30(CTXA_ g19a48, g19a4a, g19a4e);
}

/*@11110*/ void f11110(CTX_ s16 a, s16 b)
{
    s16 cx = w16(sar32(g19a48, 2) + g19a48);
    s16 bx;
    cx = w16(cx + idiv32((s32)cx * a, 100));
    if (g19a48 > cx) cx = g19a48;
    if (cx > 0x258) cx = 0x258;
    bx = g1a6b6;
    g19a4e = w16(bx + idiv32((s32)bx * a, 100));
    g19a4e = w16(g19a4e + idiv32((s32)g19a4e * b, 100));
    if (g19a4e < cx) g19a4e = cx;
    if (g19a4e > 0x258) g19a4e = 0x258;
    g19a4a = cx;
    f10f30(CTXA_ g19a48, cx, g19a4e);
}

/*@111d0*/ void f111d0(CTX)
{
    s16 cx = 0x57, si, di;
    s32 ebx;
    if (g19a51 != 1) cx = w8(g19a51);
    if (idiv32((s32)g19a4e * 100, g19a4a) < 0x6e) return;
    cx = w16(g19a4a + idiv32(((s32)g19a4e - g19a4a) * cx, 100));
    si = g1b650[3 + g19a4c];
    g19a4e = cx;
    ebx = w16(cx - g19a4a);
    g1b650[3] = g19a4a;
    for (di = 4; di <= 0xd; di++) {
        g1b650[di] = w16(g1b650[3] + idiv32((s32)(di - 3) * ebx, 10));
        f0eea0(CTXA);
    }
    if (si > g1b650[8]) g1b650[3 + g19a4c] = g1b650[8];
    else g1b650[3 + g19a4c] = si;
}
