/*
 * fe_m.c - phoneme buffer pass before timing: allophone selection
 * (flapping, aspiration, glottal stops, syllabic consonants), the GetPhBuf
 * phoneme listing, and the per-clause driver.
 * Original: 0x1000c5a0-0x1000ce9c, 0x10013130.
 */
#include "bst_fe.h"

#define PH(i) (g1e3bd[3 + (s32)(i)])
#define S_NL (d96000 + 0x2e4)     /* "\n" */
#define S_P (d96000 + 0x2e8)      /* "P " */
#define S_PAUSE (d96000 + 0x2ec)  /* "P <>" */
#define S_RB (d96000 + 0x2f4)     /* "]" */
#define S_COMMA (d96000 + 0x6c)   /* "," */

/* List the phoneme buffer as text (GetPhBuf); detail level |g1bffa|. */
/*@0c5a0*/ void f0c5a0(CTX_ const u8 *buf, s16 n)
{
    s16 bx = g1bffa, di;
    if (!(g1bffa > 0)) bx = w16(-bx);
    for (di = 0; di < n; di++) {
        const u8 *esi = buf + di;
        u8 al = *esi;
        if (al == 0) {
            if (bx > 7) f10cc0(CTXA_ S_PAUSE);
            continue;
        }
        if (al == 0x7c) {
            if (esi[1] == 0x6f && esi[3] == 1) {
                g1bffa = w16(f10dd0(esi[4], esi[5]));
                if (g1bffa == 0) {
                    bx = 0;
                } else if (g1bffa > 0) {
                    g1bffa++;
                    bx = g1bffa;
                } else {
                    g1bffa--;
                    bx = w16(-g1bffa);
                }
            }
            if (bx > 5 && !(g1bffa == -7 && esi[1] == 0x7e)) {
                u8 rec[6];
                s16 w;
                f10cc0(CTXA_ S_P);
                rec[0] = esi[1];
                rec[1] = 2;
                w = w16(f10dd0(esi[2], esi[3]));
                WR16(rec + 2, w);
                w = w16(f10dd0(esi[4], esi[5]));
                WR16(rec + 4, w);
                f0c770(CTXA_ rec);
            }
            di = w16(di + 6);
            continue;
        }
        if (al > 0x2e) {
            if (!(al > 0x38 || al == 0x32 || al == 0x2f) && bx > 2) goto show;
            if ((al == 0x4b || al == 0x4c || (t216c8[al] & 0x10)) && bx > 3) goto show;
            if (al > 0x7c || bx <= 4) continue;
        }
    show:
        if ((t216c8[al] & 0x10) && bx == 7) continue;
        f10cc0(CTXA_ S_P);
        f10cc0(CTXA_ t21450[al]);
    }
    f10cc0(CTXA_ S_NL);
}

/* Print a command record as "~X]" or "~Xn]" / "~Xn,m]". */
/*@0c770*/ void f0c770(CTX_ const u8 *rec)
{
    u8 s[8];
    u8 cnt, bl;
    s[0] = g1e649;
    s[1] = rec[0];
    s[2] = 0;
    f10cc0(CTXA_ s);
    cnt = rec[1];
    if (cnt == 2 && RD16(rec + 4) == 0) cnt--;
    if (cnt == 1 && RD16(rec + 2) == 0) cnt--;
    for (bl = 0; cnt > bl;) {
        f0c820(RD16(rec + 2 + bl * 2), s);
        bl++;
        f10cc0(CTXA_ s);
        if (cnt > bl) f10cc0(CTXA_ S_COMMA);
    }
    f10cc0(CTXA_ S_RB);
}

/* Unsigned decimal (empty for 0). */
/*@0c820*/ void f0c820(u16 v, u8 *out)
{
    u8 tmp[6];
    s16 i = 5;
    tmp[5] = 0;
    while (v) {
        tmp[--i] = (u8)(0x30 + v % 10);
        v = (u16)(v / 10);
    }
    do {
        *out++ = tmp[i];
    } while (tmp[i++]);
}

/* Allophonic rewriting of the clause in the phoneme buffer. */
/*@0c880*/ void f0c880(CTX)
{
    u8 flag10, flag11, ins = 0, first = 1, fO = 0, fP = 0;
    s16 pos = 0;
    struct item A, B, C, D;
    A.c = 0;
    A.pos = 0;
    B.c = 0;
    B.pos = 0;
    C.c = 0;
    C.pos = 0;
    D.c = 0;
    D.pos = 0;
    g1c00c.pos = 0;
    g1c030.pos = 0;
    g1b470.pos = 0;
    g1c00c.c = 0;
    g1c030.c = 0;
    f11f50(CTXA_ -1, &g19a68);
    if (g1a8b8 <= 0) return;
    do {
        u8 *esi, bl, cl, al;
        if (first) {
            f11e20(CTXA_ pos, &g19a7c);
            f11e20(CTXA_ g19a7c.pos, &A);
            first = 0;
        }
        if (ins) {
            s16 cx = ins;
            ins = 0;
            pos = w16(pos + cx);
            B.pos = w16(B.pos + cx);
            g19a7c.pos = w16(g19a7c.pos + cx);
            A.pos = w16(A.pos + cx);
            g1b470.pos = w16(g1b470.pos + cx);
            g19a7c.c = PH(g19a7c.pos);
            A.c = PH(A.pos);
            g1b470.c = PH(g1b470.pos);
        }
        if (pos == g1b470.pos) f11ef0(CTXA_ pos, &g1b470);
        if ((s32)B.pos - pos == -1) g1c00c = B;
        if (pos == g19a7c.pos) {
            B = g19a7c;
            g19a7c = A;
            f11e20(CTXA_ g19a7c.pos, &A);
        }
        if ((s32)C.pos - pos == -1) {
            D = g1c030;
            g1c030 = C;
        }
        if (pos == g19a68.pos) {
            C = g19a68;
            f11f50(CTXA_ pos, &g19a68);
        }
        esi = &PH(pos);
        bl = *esi;
        cl = t216c8[bl];
        al = (u8)(cl & 1);
        flag10 = (u8)(al && pos <= g19a68.pos && g19a68.pos < g19a7c.pos);
        flag11 = (u8)(al && g1c030.pos >= g1c00c.pos);
        if (bl == 0x7c) {
            if (PH(pos + 1) == 0x71) {
                g1b3fc = w16(f10dd0(PH(pos + 2), PH(pos + 3)));
                if (g1b3fc > 10) {
                    g1b3fc = 10;
                    pos = w16(pos + 6);
                    goto next;
                }
                if (g1b3fc < -10) g1b3fc = -10;
            }
            pos = w16(pos + 6);
            goto next;
        }
        if (bl == 0x4f && g1b470.c < 5 && g19a68.c < 0x4e) {
            fP = 1;
        } else if (bl == 0x50 && g1b470.c < 5 && g19a68.c < 0x4e) {
            fO = 1;
        } else if (cl & 8) {
            fO = 0;
            fP = 0;
        }
        if (bl < 1 || bl > 0x30) goto next;
        if (t21648[bl] & 0x80) {
            if ((fP && g1b3fc >= 0) ||
                (fO && g1b3fc > 0 && !f0df80(CTXA_ D.pos) && !f0df80(CTXA_ g19a68.pos) &&
                 g1c030.c != 0x4e && g19a68.c != 0x4e)) {
                if (g19a7c.c == 0x12 && g19a68.pos > g19a7c.pos) {
                    bl = 0x2e;
                    *esi = 0x2e;
                    f120d0(CTXA_ g19a7c.pos);
                    first = 1;
                } else if (bl == 0x2c) {
                    bl = 0x2a;
                    *esi = 0x2a;
                } else if (!(t21648[g19a7c.c] & 0x80)) {
                    bl = 0x24;
                    *esi = 0x24;
                }
            }
        }
        if (flag11 && (t21648[g1c00c.c] & 1) && g1c00c.c != 0x12 && g1c00c.c != 0x11 &&
            g1c00c.c != 8 && g1c00c.c != 9 && (bl == 0x12 || bl == 0x11 || bl == 8 || bl == 9)) {
            f12070(CTXA_ 0x30, pos);
            ins = 1;
        }
        if ((bl == 0x18 || bl == 0x14) && !flag11 && (g1b470.c <= 2 || flag10) &&
            ((t21648[g1c00c.c] & 0x80) || g1c00c.c == 0x12) && (t21648[g19a7c.c] & 0x80) && g1b3fc >= 0) {
            if (bl == 0x18 && (g19a7c.c == 0x24 || g19a7c.c == 0x25) && !flag10 && A.c == 0xf &&
                g19a68.pos > A.pos)
                goto next;
            if (*esi == 0x18 || *esi == 0x14) {
                bl = 0x19;
                *esi = 0x19;
            }
        }
        if (!(g19a7c.c == 0xd || g19a7c.c == 2 || (g19a68.c == 0x4e && g19a7c.c == 0))) {
            if ((t21648[bl] & 6) != 2 || flag11) goto c_e0d;
            if (g1b470.c <= 2 && !(bl == 0x18 && g19a7c.c == 0x12)) goto c_ddb;
            if (g1c00c.c == 0xd || flag10) goto c_ddb;
            if (t21648[g19a7c.c] & 0x80) goto c_e0d;
            if (g19a7c.c == 0x12) goto c_e0d;
            if (g19a7c.c == 0x11 && bl != 0x18) goto c_e0d;
            if (g19a7c.c == 9 || g19a7c.c == 8) goto c_e0d;
        }
    c_ddb:
        if (g1b3fc >= 0) {
            if (bl == 0x16) {
                bl = 0x17;
                *esi = 0x17;
            } else if (bl == 0x18) {
                bl = 0x1b;
                *esi = 0x1b;
            } else if (bl == 0x1c) {
                bl = 0x1d;
                *esi = 0x1d;
            }
        }
    c_e0d:
        if (bl == 0x24) {
            if (g19a7c.c == 0x11) {
                bl = 0x25;
                *esi = 0x25;
            }
            if (g1b3fc > 9) {
                f120d0(CTXA_ pos);
                f120d0(CTXA_ w16(pos + 1));
                B = g19a7c;
            }
            if (g1c00c.c == 0 || g19a7c.c == 0 || g1c00c.c == 0x2f || g19a7c.c == 0x2f) {
                bl = 0x2b;
                *esi = 0x2b;
            }
        }
        B.c = bl;
    next:
        pos++;
    } while (pos < g1a8b8);
}

/*@13130*/ void f13130(CTX)
{
    if (g1bffa > 0) f0c5a0(CTXA_ g1e3bd + 3, g1b69c);
    f0c880(CTXA);
    f13180(CTXA);
    if (g1bffa < 0) f0c5a0(CTXA_ g1e3bd + 3, g1b69c);
}

/* g19a4c may change during f13180 (CTXA_ f10fc0 calls) */
#define acc ((u8)(g19a4c + 0x3d))

/* Assign intonation (pitch accent) marks to the stressed vowels of the
   clause in the phoneme buffer. */
/*@13180*/ void f13180(CTX)
{
    u8 t10 = 0, fl = 0, t12 = 0, ques = 0, t14 = 0, isq, bl = 0, al, E;
    s16 n = 0, w18 = 0, w1a = 0, w1c = 0, w1e = 0, w20 = 0, di = 0, si, cx;
    s16 bnd[10];
    struct {
        s16 pos;
        u8 t;
    } V[0x80];
    struct item it;
    /* (uninitialised in the original) */
    memset_(V, 0, sizeof V);
    g19a51 = 0;
    if (g1b46d & 8) {
        if (PH(4) == 0) PH(4) = acc;
        if (g1e3b0[3] == 0) g1e3b0[3] = acc;
        return;
    }
    if (PH(6) != 0x49) {
        g1e3bd[0] = 0x4c;
        g19a78 = 0x12;
    } else {
        g19a78 = (s16)(PH(8) + 0xe);
        g1e3bd[0] = (u8)(PH(9) & 0x7f);
    }
    f11dc0(CTXA_ w16(g1b69c - 6), &it);
    isq = (u8)(it.c != 0x2f);
    si = 0xc;
    if (g1b69c > si) {
        do {
            u8 c = PH(si), cl;
            if (c == 0x7c) {
                c = PH(si + 1);
                if (c == 0x44) {
                    g19a51 = (u8)(w16(f10dd0(PH(si + 2), PH(si + 3))) >= 1);
                } else if (c == 0x62 && di < 10) {
                    bnd[di] = si;
                    di++;
                } else if (c == 0x7e) {
                    s16 v = w16(f10dd0(PH(si + 2), PH(si + 3)));
                    if (v == 0x1d) fl |= 0x10;
                    else if (v == 0x1e) fl |= 0x20;
                    else if (v == 0x1f) fl |= 0x80;
                }
                si = w16(si + 6);
                if (t216c8[PH(si + 1)] & 8) si++;
                goto next;
            }
            cl = t216c8[c];
            if (cl & 0x10) {
                switch (c) {
                case 0x4f: case 0x50: bl |= 5; break;
                case 0x51: bl |= 1; break;
                case 0x52: bl |= 6; break;
                default: break;
                }
            } else if (cl & 8) {
                bl = 0;
                if (c != 0x4b) fl = 0;
            } else if (t21648[c] & 0x80) {
                si++;
                n++;
                if (n < 0x80) {
                    V[n].pos = si;
                    V[n].t = 0;
                }
                c = PH(si);
                if (c >= 0x36) {
                    if (!(bl & 1)) {
                        if (fl & 0x20) {
                            V[n].t = 1;
                            if (ques && w18 == 0) w1a = n;
                        } else if (fl & 0x80) {
                            V[n].t = 2;
                            if (ques && w18 == 0) w1a = n;
                        } else {
                            V[n].t = 3;
                        }
                        if (w1a == 0) w1a = n;
                        if (fl & 0x10) {
                            w20 = n;
                        } else if (w20 == 0) {
                            w1c = 0;
                            w18 = n;
                        }
                        w1e = n;
                    } else {
                        if ((bl & 8) && w18 != 0 && w1c == 0) w1c = n;
                        w1e = n;
                    }
                } else if (c == 0x35) {
                    if (w1a == 0 && !(bl & 1)) {
                        V[n].t = 3;
                        ques = 1;
                        w1a = n;
                    } else if (bl & 1) {
                        w1e = n;
                    }
                }
                si = w16(si + 2);
            }
        next:
            si++;
        } while (g1b69c > si);
    }
    if (n == 0) goto none;
    if (w20 != 0) {
        w18 = w20;
    } else if (w18 == 0 && g19a78 != 0x13) {
        if (w1e != 0) {
            w1a = w1e;
            V[w1e].t = 3;
            w18 = w1e;
        } else {
            w1a = n;
            V[n].t = 3;
            w18 = n;
        }
    } else if (w1a == 0 || w18 == 0) {
        goto none;
    }
    w1e = w1a;
    bl = V[w1a].t;
    cx = w1a;
    while (w18 >= cx) {
        t14 = V[cx].t;
        cx++;
        if (t14) break;
    }
    di--;
    cx = di;
    if (di >= 0) {
        s16 ax = V[w1a].pos;
        for (; cx >= 0; cx--) {
            if (bnd[cx] < ax) {
                f10fc0(CTXA_ -0x6b, -0x6b, PH(bnd[cx] + 3), -0x6b);
                break;
            }
        }
    }
    E = g1e3bd[0];
    if (w1a == 1) {
        al = (u8)((bl == 1 || bl == 2) ? 0x3c : acc);
        if (bl == 2) t10 = 0x3d;
    } else if (w18 != w1a && bl != 1 && t14 != 1) {
        al = 0x3d;
        t10 = 0x3d;
    } else {
        al = (u8)((E == 0x48 || (E == 0x52 && (bl == 1 || bl == 2))) ? 0x42 : 0x3d);
        if (g19a51 && (bl == 3 || bl == 2) && E != 0x4c) t10 = 0x42;
        else if (E == 0x48 && bl == 1) t10 = 0x42;
        else if (E == 0x4c && (bl == 3 || bl == 2)) t10 = 0x3d;
        else if (E == 0x48 && bl == 2) t10 = 0x42;
        else if (E == 0x52 && bl == 2) t10 = 0x3d;
        else t10 = 0;
    }
    if (PH(4) == 0) {
        if (g193a1 != 0) {
            u8 isN = (u8)(PH(0) == 0x4e);
            PH(4) = g193a1;
            if (isN && w1a > 1) {
                if (w18 == w1a && (E == 0x48 || (E == 0x52 && (bl == 1 || bl == 2))))
                    PH(V[1].pos + 2) = 0x42;
                else
                    PH(V[1].pos + 2) = 0x3d;
            }
        } else {
            PH(4) = al;
        }
    }
    if (bl == 2) {
        PH(V[w1a].pos + 1) = t10;
    } else if (w1a > 1) {
        if (t10 < 0x42) PH(V[w1a - 1].pos + 1) = t10;
        else PH(V[w1a - 1].pos + 2) = t10;
    }
    si = w1a;
    while (w18 > si) {
        s16 d;
        if (w18 == w1a) break;
        t14 = bl;
        w1c = w1e;
        do {
            si++;
            bl = V[si].t;
        } while (bl == 0);
        cx = di;
        w1e = si;
        if (di >= 0) {
            w20 = V[w1c].pos;
            for (; cx >= 0; cx--) {
                s16 dx = bnd[cx];
                if (w20 < dx && V[si].pos > dx) {
                    f10fc0(CTXA_ -0x6b, -0x6b, PH(dx + 3), -0x6b);
                    break;
                }
            }
        }
        al = (u8)(t14 == 1 ? 0x3c : 0x42);
        if (E == 0x4c && (t14 == 3 || t14 == 2) && (bl == 3 || bl == 2)) t12 = acc;
        else t12 = 0;
        if (bl == 2) {
            t10 = 0x3d;
        } else if (w18 == si && (E == 0x48 || si - w1c == 1) && (t14 == 3 || t14 == 2)) {
            t10 = 0x42;
        } else if (E != 0x48 && (t14 == 3 || t14 == 2) && bl == 3) {
            t10 = acc;
        } else if ((g19a51 && t14 == 1 && bl == 3) ||
                   (E == 0x48 && (t14 == 3 || t14 == 2) && bl == 1) ||
                   (g19a51 && E == 0x48 && (t14 == 3 || t14 == 2) && bl == 3)) {
            if (w18 == si) t10 = (u8)((!g19a51 && g19a78 != 0xf && g19a78 != 0x10) ? 0x43 : 0x42);
            else t10 = 0x42;
        } else {
            t10 = 0;
        }
        if (t14 == 2) PH(V[w1c].pos + 2) = al;
        else PH(V[w1c].pos + 1) = al;
        if (bl == 2) {
            PH(V[si].pos + 1) = 0x3d;
            continue;
        }
        d = w16(si - w1c);
        w20 = si;
        if (d > 1) {
            if (t10 < 0x42 && E != 0x52) PH(V[si - 1].pos + 1) = t10;
            else PH(V[si - 1].pos + 2) = t10;
            if (d > 2) PH(V[w1c + 1].pos + 1) = t12;
        } else if (w18 == si) {
            PH(V[si - 1].pos + 2) = t10;
        }
    }
    if (di >= 0) {
        s16 ax = V[w18].pos;
        for (; di >= 0; di--) {
            if (bnd[di] > ax) {
                f10fc0(CTXA_ -0x6b, -0x6b, PH(bnd[di] + 3), -0x6b);
                break;
            }
        }
    }
    if (bl == 1) {
        t12 = 0;
        al = 0x3c;
        t10 = (u8)((g19a78 == 0xf || g19a78 == 0x11) ? 0x42 : 0x3c);
    } else {
        al = (u8)((g19a51 || g19a78 == 0xf || g19a78 == 0x10) ? 0x42 : 0x43);
        if (g19a78 == 0xf) {
            t12 = 0;
            t10 = 0x45;
        }
        if (g19a78 == 0x10) {
            t12 = 0;
            t10 = 0x42;
        }
        if (g19a78 == 0x11) {
            t12 = 0x3d;
            t10 = 0x42;
        }
        if (g19a78 == 0x16) {
            t10 = 0x45;
            t12 = acc;
        }
        if (g19a78 == 0x14) {
            t12 = 0;
            t10 = acc;
        }
        if (g19a78 == 0x17) {
            t12 = acc;
            t10 = acc;
        }
        if (g19a78 == 0x13) {
            t12 = 0;
            t10 = 0x3d;
        }
        if (g19a78 == 0x12) {
            t12 = 0;
            t10 = (u8)(isq ? 0x3d : 0x3a);
        }
    }
    if (bl == 2) PH(V[w1e].pos + 2) = al;
    else PH(V[w1e].pos + 1) = al;
    if ((g19a78 == 0x11 || g19a78 == 0x13 || g19a78 == 0x12) && (bl == 3 || bl == 2)) {
        if (bl == 3) PH(V[w1e].pos + 2) = 0x3d;
        else if (n - w1e > 0) PH(V[w1e + 1].pos + 1) = 0x3d;
    } else if (g19a78 == 0x16 || g19a78 == 0x17) {
        /* for w1e == n the original reads V[n + 1], an uninitialised stack
           slot, and writes through it; the write is skipped here */
        if (w1e < n) PH(V[w1e + 1].pos + 1) = t12;
    }
    {
        s32 d = (s32)n - w1e;
        if (d > 0 && !(bl == 2 && d < 2)) PH(V[n].pos + 1) = t12;
    }
    if (g1e3b0[3] == 0) g1e3b0[3] = t10;
    g193a1 = (u8)(isq ? t10 : 0);
    return;
none:
    if (g193a1) {
        if (PH(4) == 0) PH(4) = g193a1;
        if (g1e3b0[3] == 0) g1e3b0[3] = g193a1;
    } else {
        if (PH(4) == 0) PH(4) = acc;
        if (g1e3b0[3] == 0) g1e3b0[3] = acc;
    }
}
