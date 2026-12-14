/*
 * fe_a.c - input stream, embedded commands, phoneme-text output, frame emit.
 * Original code range 0x10001000-0x10004130 of B32_TTS.DLL.
 * Function names are fXXXXX after their original address (see markers).
 */
#include "bst_fe.h"

/*@01000*/ void f01000(CTX_ struct blk *dict) { g1c004 = dict; }

/* Emit a command frame {0xff, cmd, v1 BE, v2 BE} without disturbing the
   frame being built in g19a30. */
/*@01140*/ void f01140(CTX_ u8 cmd, s16 v1, s16 v2)
{
    u8 save[17];
    int i;
    for (i = 0; i < 17; i++) { save[i] = g19a30[i]; g19a30[i] = 0; }
    g19a30[1] = cmd;
    g19a30[2] = (u8)((u16)v1 >> 8);
    g19a30[0] = 0xff;
    g19a30[3] = (u8)(v1 & 0xff);
    g19a30[4] = (u8)((u16)v2 >> 8);
    g19a30[5] = (u8)(v2 & 0xff);
    f03ed0(CTXA_ g19a30);
    for (i = 0; i < 17; i++) g19a30[i] = save[i];
}

/* Apply a parameter command record: f2 value, f4 value2, f6 command letter. */
/*@01010*/ void f01010(CTX_ const struct rec8 *p)
{
    s16 v = p->f2;
    s16 cmdw = p->f6;
    switch (cmdw & 0xff) {
    case 0x65: /* 'e' */
        v = w16((s32)v << 4);
        if (v > 0) {
            g19308 = v;
            if (v <= 0x20) return;
            f01140(CTXA_ (u8)cmdw, p->f2, 0);
        } else {
            g19308 = 0x30;
            f01140(CTXA_ (u8)p->f6, 3, 0);
        }
        return;
    case 0x67: /* 'g' */
        if (v >= -0x46 && v <= 0x14) g19398 = w16(v + 0x10);
        else g19398 = 0x10;
        return;
    case 0x72: /* 'r' */
        f011f0(CTXA_ v);
        return;
    case 0x75: /* 'u' */
        if (v >= -0x46 && v <= 0x14) g1939c = w16(v - 0x12);
        else g1939c = -0x12;
        return;
    case 0x76: /* 'v' */
        if (v > 0) {
            if (v <= 6) g19a5a = v;
        } else if (v == 0) {
            g19a5a = 1;
        }
        return;
    default:
        f01140(CTXA_ (u8)cmdw, v, p->f4);
        return;
    }
}

/*@011f0*/ void f011f0(CTX_ s16 v)
{
    int i;
    if (v == 0) {
        for (i = 0; i < 16; i++) g1bfd0[i] = t21420[i];
        return;
    }
    if (v < -100) v = -100;
    g1a988 = v;
    for (i = 0; i < 16; i++) {
        s16 c = t21420[i];
        if (c >= 12) {
            c = w16(idiv32(((s32)v + 100) * c, 100));
            if (c < 12) c = 12;
        }
        g1bfd0[i] = c;
    }
}

/*@013d0*/ void f013d0(CTX)
{
    g1b410.n_c = 1;
    g1c01d = 0;
    g1b410.n_e = 0;
    g1b6f4 = g1c460 + 8000;
    g1b410.p8 = g1c460 + 8000;
    g1b410.flag = 1;
    g1b770 = &g1b410;
    g1b6f0 = g1a990 + 1;
    g1b410.p4 = g1c460;
    g1b410.p10 = g1a990;
    memset_(g1c460, 0, 8000);
}

/*@01870*/ u8 f01870(u8 c) { return (u8)(c >= 0x5d && c <= 0x72); }

/*@01890*/ void f01890(CTX_ const u8 *s)
{
    f01940(CTXA_ 0x20);
    while (*s) f01940(CTXA_ *s++);
    f01940(CTXA_ 0x20);
}

/*@018d0*/ void f018d0(CTX_ const u8 *s)
{
    u8 empty = (u8)(*s == 0);
    if (!empty) { f01940(CTXA_ 0x20); f019b0(CTXA); }
    while (*s) {
        if (*s == 0x7c) {
            int k;
            for (k = 0; k < 6; k++) f01940(CTXA_ *s++);
        } else {
            f01940(CTXA_ *s++);
        }
    }
    if (!empty) { f019c0(CTXA); f01940(CTXA_ 0x20); }
}

/* Append a byte to the phoneme-text buffer. */
/*@01940*/ void f01940(CTX_ u8 c)
{
    if (c == 0x20 && g192dd == 0 && g1bfc1 == 0x20) return;
    if (g1a6b8) return;
    g1bfc1 = c;
    g1b7a0[g1bfa0] = c;
    g1bfa0 = w16(g1bfa0 + 1);
    if (g1bfa0 > 0x7ff) {
        g1a6b8 = 1;
        f0bb90(0x65);
        f019a0(CTXA);
    }
}

/*@019a0*/ void f019a0(CTX) { g1bfa0 = 0; }
/*@019b0*/ void f019b0(CTX) { f01940(CTXA_ 0xfe); }
/*@019c0*/ void f019c0(CTX) { f01940(CTXA_ 0xff); }

/* Back up the phoneme-text buffer to the last mark c, then append s. */
/*@019d0*/ void f019d0(CTX_ u8 c, const u8 *s)
{
    if (c == 0) c = 0xff;
    do {
        g1bfa0 = w16(g1bfa0 - 1);
    } while (g1b7a0[g1bfa0] != c && g1bfa0 > 0);
    while (*s) f01940(CTXA_ *s++);
    f019c0(CTXA);
}

/* Does the number just read take an ordinal suffix of kind g1a6a8? */
/*@01a20*/ u8 f01a20(CTX)
{
    if (g1b6ee != 0 || g1b630 == 0x0a) return 0;
    g1a6a9 = g1b6e8[-2];
    g1a6aa = g1b6e8[-3];
    if (g1a6aa < 0x30 || g1a6aa > 0x39) g1a6aa = 0x30;
    switch (g1a6a8) {
    case 0:
        if (g1a6aa == 0x31) break;
        if (g1a6a9 > 0x30 && g1a6a9 < 0x34) return 0;
        break;
    case 1:
        if (g1a6a9 == 0x32 && g1a6aa != 0x31) break;
        return 0;
    case 2:
        if (g1a6a9 == 0x33 && g1a6aa != 0x31) break;
        return 0;
    case 3:
        if (g1a6a9 == 0x31 && g1a6aa != 0x31) break;
        return 0;
    default:
        return 0;
    }
    f07050(CTXA_ 0x0b);
    return 1;
}

/* Rewrite the spoken ordinal suffix. */
/*@01b00*/ u8 f01b00(CTX_ s16 c)
{
    u8 all_zero = 0;
    (void)c;
    switch (g1a6a8) {
    case 3: f019d0(CTXA_ 8, t2e770[(0x2e7cc - 0x2e770) / 4]); break;
    case 1: f019d0(CTXA_ 0x18, t2e770[(0x2e7d0 - 0x2e770) / 4]); break;
    case 2: f019d0(CTXA_ 0x12, t2e770[(0x2e7d4 - 0x2e770) / 4]); break;
    case 0:
        if (g1a6a9 == 0x30 && g1a6aa == 0x30) {
            const u8 *q = g1b624, *lim;
            all_zero = 1;
            if (g1b6e8 - q > 3) {
                lim = g1b6e8 - 3;
                if (lim > q) {
                    for (; q < lim; q++) {
                        if (*q != 0x30) { all_zero = 0; break; }
                    }
                    if (all_zero && *q != 0x30) all_zero = 0;
                } else if (*q != 0x30) {
                    all_zero = 0;
                }
            }
        }
        if (all_zero) {
            f019d0(CTXA_ 0, t2e770[(0x2e7e0 - 0x2e770) / 4]);
            break;
        }
        if (g1a6a9 == 0x30) {
            if (g1a6aa > 0x31 || (g1a6aa != 0x31 && g1a6aa != 0x30)) {
                f019d0(CTXA_ 0, t2e770[(0x2e7e0 - 0x2e770) / 4]);
                break;
            }
        }
        if (g1a6a9 == 0x35 && g1a6aa != 0x31)
            f019d0(CTXA_ 0x1f, t2e770[(0x2e7d8 - 0x2e770) / 4]);
        else if (g1a6a9 == 0x32 && g1a6aa == 0x31)
            f019d0(CTXA_ 4, t2e770[(0x2e7dc - 0x2e770) / 4]);
        else
            f019d0(CTXA_ 0, t2e770[(0x2e7e4 - 0x2e770) / 4]);
        break;
    default:
        break;
    }
    f03d70(CTXA_ 1);
    return 1;
}

/*@02430*/ void f02430(CTX)
{
    memset_(g19a30, 0, 17);
    g19a80 = 0xa396;
    g1b474 = 0;
    g1c452 = 0;
    g1b632 = 0;
    g1b634 = 0;
    g19a30[0] = 0xc1;
    g19a30[3] = 0xff;
    g1b636 = 0;
    f02490(CTXA);
}

/*@02490*/ void f02490(CTX)
{
    g1b438.t = 0; g1b438.v = 0; g1b438.a = 0; g1b438.b = 0;
    g1b768.t = 0; g1b768.v = 0; g1b768.a = 0; g1b768.b = 0;
    g192e0 = 0x42;
    g1b438.v = 0x42;
    g1c014 = 0x42;
    g1b768.v = 0x42;
    g1b46a = 0x42;
    g1c012 = 0;
    g19a70 = 0;
    g1b428.f0 = 0;
    g1bff4 = 0;
}

/*@02910*/ void f02910(CTX_ s16 a, s16 b, s16 c, s16 d)
{
    s16 n;
    f0eea0(CTXA);
    n = g1b764;
    if (n >= 0xcf) { f06320(CTXA_ 0x2a); return; }
    g1b764 = w16(n + 1);
    g193b0[n].f6 = b;
    g193b0[n].f0 = a;
    if (((u16)b & 0xf000u) == 0 && c == 0) {
        g193b0[n].f2 = -1;
        g193b0[n].f4 = -1;
    } else {
        g193b0[n].f2 = c;
        g193b0[n].f4 = d;
    }
}

/*@029a0*/ void f029a0(CTX_ s16 a, s16 b, u8 c, u8 d)
{
    s16 n = g1c000;
    u8 *r;
    if (n >= 0x202) { f06320(CTXA_ 0x2b); return; }
    g1c000 = w16(n + 1);
    if (g1b632 & 4) b = w16(sar32(b, 2));
    r = g19a90 + n * 6;
    r[0] = (u8)a;
    if (b >= 0xff) b = 0xff;
    r[1] = (u8)b;
    r[2] = c;
    r[3] = d;
    r[4] = 0xff;
    r[5] = 0xff;
}

/*@02a20*/ void f02a20(CTX_ s16 a, u8 b, s16 c, s16 d)
{
    s16 n;
    u8 *r;
    f0eea0(CTXA);
    n = g1c012;
    if (n >= 0x52) { f06320(CTXA_ 0x2c); return; }
    g1c012 = w16(n + 1);
    r = g1a6c0 + n * 6;
    r[0] = (u8)a;
    r[1] = b;
    WR16(r + 2, c);
    WR16(r + 4, d);
}

/*@02a90*/ void f02a90(CTX)
{
    g1b702 = 0;
    g1b700 = 0;
    g1c000 = 0;
    g1b62e = 0;
    g1c012 = 0;
    g19a70 = 0;
    g1b764 = 0;
    g19a60 = 0;
}

/* Re-read a word as an explicit phoneme symbol and copy it to the
   phoneme-text output. */
/*@02ad0*/ u8 f02ad0(CTX_ s16 c0)
{
    s16 c;
    u8 code;
    (void)c0;
    f03d70(CTXA_ w16((s32)(g1b6e8 - g1b624) + 1));
    for (;;) {
        c = f03ae0(CTXA);
        if (!f042f0(c)) break;
        if (c == -1) { f03d70(CTXA_ 1); return 1; }
        if (c == 0x7f) break;
    }
    if (c == -1 || c == 0x7f) { f03d70(CTXA_ 1); return 1; }
    code = f02b40(CTXA_ (u8)c);
    if (code != 0x7d) f01940(CTXA_ code);
    return 1;
}

/* Read a phoneme name (up to 7 chars) starting with c0; return its code
   or 0x7d if unknown. */
/*@02b40*/ u8 f02b40(CTX_ u8 c0)
{
    u8 buf[12];
    u8 done = 0, code;
    s16 n = 1, c;
    buf[0] = c0;
    do {
        c = f03ae0(CTXA);
        if (c == -1 || c == 9 || c == 10 || c == 13 || c == 32 || c == 127) {
            done = 1;
        } else {
            if (n == 8) {
                do {
                    c = f03ae0(CTXA);
                } while (!f042f0(c) && c != -1);
                f0bb90(0xf1);
                return 0x7d;
            }
            buf[n++] = (u8)c;
        }
    } while (!done);
    f03d70(CTXA_ 1);
    buf[n] = 0;
    code = f13d10(buf);
    if (code == 0) {
        f0bb90(0xf1);
        code = 0x7d;
    }
    return code;
}

/* Escape-character command: "/x/" sequences or [a,b,c] numeric forms. */
/*@02c90*/ u8 f02c90(CTX)
{
    u8 c5, c6 = 0, c7 = 0;
    s16 v8 = 0, va = 0, bx, r;
    s16 ch;
    if (g1c44e) { g1c44e = 0; return 0; }
    g1c44e = 1;
    ch = f10c80(CTXA);
    c5 = (u8)ch;
    f10c60(CTXA_ (s16)(ch & 0xff));
    if (c5 == 0x2f) {
        f03ae0(CTXA);
        ch = f03ae0(CTXA);
        if (ch == 0x2f) {
            ch = f03ae0(CTXA);
            if (ch == 0x5d) {
                do {
                    c5 = (u8)f10c80(CTXA);
                } while (c5 != 0x0a && c5 != 0x5d && c5 != 0xff);
                g1c44e = 0;
                return 2;
            }
            f03d70(CTXA_ 3);
        } else {
            f03d70(CTXA_ 2);
        }
        g1c44e = 0;
        return 0;
    }
    bx = f02e90(CTXA_ &c5);
    c7 = c5;
    bx = w16(bx + f02e90(CTXA_ &c5));
    if (c5 == 0x5d) {
        c6 = 1;
    } else {
        bx = w16(bx - 1);
        f03d70(CTXA_ 1);
        r = f02ea0(CTXA_ &v8);
        if (r <= 0) {
            bx = w16(bx - r);
            f03d70(CTXA_ bx);
            g1c44e = 0;
            return 0;
        }
        bx = w16(bx + r);
    }
    if (!c6) {
        bx = w16(bx + f02e90(CTXA_ &c5));
        if (c5 != 0x5d) {
            if (c5 == 0x2c) bx = w16(bx + f02e90(CTXA_ &c5));
            bx = w16(bx - 1);
            f03d70(CTXA_ 1);
            r = f02ea0(CTXA_ &va);
            if (r <= 0) {
                bx = w16(bx - r);
                f03d70(CTXA_ bx);
                g1c44e = 0;
                return 0;
            }
            bx = w16(bx + r);
            bx = w16(bx + f02e90(CTXA_ &c5));
            if (c5 != 0x5d) {
                f03d70(CTXA_ bx);
                g1c44e = 0;
                return 0;
            }
        }
    }
    g1c01e = (u8)(bx + 1);
    g1c44e = 0;
    return f031a0(CTXA_ c7, v8, va);
}

/*@02e90*/ s16 f02e90(CTX_ u8 *p) { *p = (u8)f03ae0(CTXA); return 1; }

/* Read an optionally signed decimal (max 6 chars); returns chars consumed,
   or minus that count on failure. */
/*@02ea0*/ s16 f02ea0(CTX_ s16 *out)
{
    char buf[8];
    s16 di = 1, si = 1, c;
    buf[0] = '+';
    c = f03ae0(CTXA);
    if (c == 0x2b || c == 0x2d) {
        si = 2;
        buf[0] = (char)c;
        c = f03ae0(CTXA);
    }
    while (c >= 0x30 && c <= 0x39 && di < 7) {
        buf[di++] = (char)c;
        si++;
        c = f03ae0(CTXA);
    }
    si--;
    f03d70(CTXA_ 1);
    if (di >= 7 || di == 1) return w16(-si);
    buf[di] = 0;
    *out = w16(crt_atol(buf));
    return si;
}

/* '~' command: parse the command letter(s) after a tilde. */
/*@02f50*/ u8 f02f50(CTX)
{
    s16 c = f03ae0(CTXA), si = 0, cx = 0;
    u8 b;
    g1c01e = 2;
    switch (c & 0xff) {
    case 0x25: /* '%' */
        g1c01e = 3;
        b = (u8)f03ae0(CTXA);
        if (b == 0x48) {
            g1c01e = 4;
            b = (u8)f03ae0(CTXA);
            if (b == 0x48) si = 0xf;
            else if (b == 0x4d) si = 0x15;
            else if (b == 0x4c) si = 0x10;
            else goto fail;
        } else if (b == 0x4c) {
            g1c01e = 4;
            b = (u8)f03ae0(CTXA);
            if (b == 0x48) si = 0x11;
            else if (b == 0x4d) si = 0x13;
            else if (b == 0x4c) si = 0x12;
            else goto fail;
        } else if (b == 0x4d) {
            g1c01e = 4;
            b = (u8)f03ae0(CTXA);
            if (b == 0x48) si = 0x16;
            else if (b == 0x4d) si = 0x14;
            else if (b == 0x4c) si = 0x17;
            else goto fail;
        } else {
            goto fail;
        }
        c = f03ae0(CTXA);
        g1c01e = 5;
        cx = c;
        if (c < 0x30 || cx > 0x35) goto fail;
        break;
    case 0x27: si = 0x1f; break;
    case 0x2a:
        si = 0x1d;
        c = f03ae0(CTXA);
        g1c01e = 3;
        switch (c & 0xff) {
        case 0x48: cx = 0x10; break;
        case 0x4c: cx = 0x12; break;
        case 0x4d: cx = 0x17; break;
        default: goto fail;
        }
        break;
    case 0x2b: si = 0x1b; break;
    case 0x2c: si = 0x0e; break;
    case 0x2d: si = 0x1c; break;
    case 0x2e: si = 0x0a; break;
    case 0x2f: si = 0x0b; break;
    case 0x3c: si = 0x21; cx = f03ae0(CTXA); g1c01e = 3; break;
    case 0x3e: si = 0x20; cx = f03ae0(CTXA); g1c01e = 3; break;
    case 0x3f: si = 0x0c; break;
    case 0x5e: si = 0x1d; break;
    case 0x5f: si = 0x1e; break;
    case 0x7c: si = 0x0d; break;
    default: goto fail;
    }
    g1c44e = 0;
    return f031a0(CTXA_ 0x7e, si, cx);
fail:
    f03d70(CTXA_ w16((s32)g1c01e - 1));
    return 0;
}

/* Store a 5-byte command record below the text in the input buffer. */
/*@031a0*/ u8 f031a0(CTX_ u8 type, s16 v1, s16 v2)
{
    u8 *r;
    if (g1b6e8 - g1c01e + 10 >= g1b464) return 3;
    g1b400 -= 5;
    r = g1b400;
    g1b464 = r;
    r[0] = type;
    r[2] = (u8)(v1 & 0xff);
    r[1] = (u8)((u16)v1 >> 8);
    r[4] = (u8)(v2 & 0xff);
    r[3] = (u8)((u16)v2 >> 8);
    return 1;
}

/* Execute the command record at g1b400. */
/*@03210*/ u8 f03210(CTX_ s16 unused)
{
    u8 r[5];
    s16 dx, cx;
    s32 k;
    u8 cl;
    u8 loc[8];
    (void)unused;
    for (k = 0; k < 5; k++) r[k] = rec_byte(CTXA_ g1b400, k);
    dx = (s16)w16(((s32)r[1] << 8) | r[2]);
    cx = (s16)w16(((s32)r[3] << 8) | r[4]);
    cl = (u8)(cx & 0xff);
    switch (r[0]) {
    case 0x3f: /* '?' report free space */
        if (dx != 0) return 1;
        loc[0] = 0x3f;
        loc[1] = 2;
        WR16(loc + 2, (s32)((g1b6f4 - (s32)g1b410.n_e * 4) - g1c460));
        WR16(loc + 4, (s32)(g1a990 - g1b6f0) + 0xa6a);
        f0c770(CTXA_ loc);
        return 1;
    case 0x43: /* 'C' */
        if (dx != 1) return 1;
        if (cx == 2) { f0d020(CTXA); return 1; }
        if (cx == 1) f013d0(CTXA);
        return 1;
    case 0x45: /* 'E' */
        switch (dx) {
        case 0:
            g1b474 = 0; g1b46d = 0; g1c452 = 0; g1b632 = 0;
            break;
        case 1:
            g1b632 = cx;
            if (cx == 4) g1b46d |= 8;
            f03840(CTXA_ 0x100);
            f03870(CTXA_ 0x52);
            break;
        case 2: f03870(CTXA_ cx); break;
        case 3: f03840(CTXA_ cx); break;
        case 0x14: g1c452 = cx; break;
        case 0x1e: g1b474 = cx; break;
        default: break;
        }
        return 1;
    case 0x51: /* 'Q' */
        if (dx == 0) SET_g1e646(0);
        if (dx == 1) SET_g1e646(1);
        return 1;
    case 0x63: /* 'c' set escape character */
        if (dx < 0x80) g1e649 = (u8)dx;
        return 1;
    case 0x6e: /* 'n' */
        switch (dx) {
        case 0:
            g1bff9 = 0; g1bff2 = 0; g1b6ee = 0; g1a8b2 = 0; g1bff8 = 0; g1e668 = 0;
            g1e648 = 0; g1bfc4 = 0; g1b638 = 0; g1c442 = 0; g1a8b3 = 0;
            g1e3b4 = 5; g19a64 = 1; g193a0 = 1;
            break;
        case 1: g1bff2 = cl; break;
        case 2: g1b6ee = cl; break;
        case 3: g1a8b2 = cl; break;
        case 4: g1bff8 = cl; break;
        case 5: g1e668 = cl; break;
        case 6: g1e648 = cl; break;
        case 7:
            if (cl) { g1a8b3 = 1; g1e3b4 = cl; }
            else { g1a8b3 = 0; g1e3b4 = 5; }
            break;
        case 8: g1bfc4 = cl; break;
        case 9: g1b638 = cl; break;
        case 0xa: g1c442 = cl; break;
        case 0xb: g1a8b3 = cl; break;
        case 0xc: g1bff9 = cl; break;
        case 0xd:
            g19a64 = 1;
            if (cl) g19a64 = cl;
            g193a0 = cl ? cl : 1;
            break;
        case 0xe:
            g193a0 = cl ? cl : 1;
            break;
        default: break;
        }
        return 1;
    case 0x6f: /* 'o' */
        if (dx == 0) { g1bffa = 0; g1c020 = 0; g19396 = 0; return 1; }
        if (dx == 1) g1bffa = cx < 0 ? -1 : 1;
        else if (dx == 3) { g19396 = cl; return 1; }
        f038b0(CTXA_ g1b400);
        return 1;
    case 0x70: /* 'p' phoneme input on */
        if (dx == 0 && cx == 0 && g192dd == 0) { f019b0(CTXA); g192dd = 1; }
        return 1;
    case 0x73: /* 's' */
        if (dx == 0) g19a62 = 0;
        else if (dx == 1) g19a62 = cl;
        return 1;
    case 0x74: /* 't' text mode */
        if (dx == 0 && cx == 0) { if (g192dd == 1) f019c0(CTXA); g192dd = 0; }
        return 1;
    case 0x78: /* 'x' */
        if (dx == 0 && cx == 0) { if (g192dd == 1) f019c0(CTXA); g192dd = 2; }
        return 1;
    case 0x7a: /* 'z' */
        switch (dx) {
        case 0:
            g1c450 = 0; g1b404 = 0; g19324 = 0; g1b620 = 0;
            g1bfa8 = 0; g1e551 = 0; g1b462 = 0; g1c01b = 0;
            break;
        case 1: g1c450 = cl; break;
        case 2: g1b404 = cl; break;
        case 3: g19324 = cl; break;
        case 4: g1b620 = cl; break;
        case 5: g1bfa8 = cl; break;
        case 6: g1e551 = cl; break;
        case 7: g1b462 = cl; break;
        case 0x14: g1c01b = cl; break;
        default: break;
        }
        return 1;
    default:
        f038b0(CTXA_ g1b400);
        return 1;
    }
}

/*@03840*/ void f03840(CTX_ s16 v)
{
    s16 i;
    for (i = 0; i <= 8; i++) {
        s32 t = (s32)i * v - 100;
        if (t <= 0x14) t = 0x14;
        g1b450[i] = w16(t);
    }
}

/*@03870*/ void f03870(CTX_ s16 v)
{
    u16 si = (u16)((u16)v << 4);
    s16 i;
    g1b680[0] = v;
    for (i = 1; i < 14; i++) {
        si = (u16)(si + (si >> 4));
        g1b680[i] = (s16)(si >> 4);
    }
}

/* Pass a command record through to the phoneme-text output as "|xxxxx". */
/*@038b0*/ void f038b0(CTX_ const u8 *rec)
{
    u8 loc[8];
    int i;
    loc[0] = 0x7c;
    for (i = 0; i < 5; i++) loc[1 + i] = rec_byte(CTXA_ rec, i);
    loc[6] = 0;
    if (g192dd == 1) f019c0(CTXA);
    f018d0(CTXA_ loc);
    if (g192dd == 1) f019b0(CTXA);
}

/* Get the next input character (handles pushback, escapes, commands). */
/*@03ae0*/ s16 f03ae0(CTX)
{
    s8 st = 0;
    s16 bx;
    u8 c;
    if (g1a6a4 != 0) goto pending;
    for (;;) {
        f0eea0(CTXA);
        if (g1b464 - 5 <= g1b6e8) {
            switch (g1b464 - g1b6e8) {
            case 1: *++g1b6e8 = 0x20; return 0x20;
            case 2: *++g1b6e8 = 0x7d; return 0x7d;
            case 3: *++g1b6e8 = 0x7d; return 0x7d;
            case 4: *++g1b6e8 = 0x0a; return 0x0a;
            case 5: *++g1b6e8 = 0x20; return 0x20;
            default: return -1;
            }
        }
        bx = f10c80(CTXA);
        if (bx == -1) {
            *++g1b6e8 = 0xff;
        } else {
            if ((bx & 0xff) == 0x5c) {
                s16 a = f10c80(CTXA);
                if ((s32)a == (s32)g1e649) bx = g1e649;
                else if (a != 0x5c) f10c60(CTXA_ a);
                *++g1b6e8 = (u8)bx;
                return (s16)(bx & 0xff);
            }
            *++g1b6e8 = (u8)bx;
        }
        if (g1e649 == (u8)bx) st = w8(f02c90(CTXA));
        if ((u8)bx == 0x7e && st == 0) st = w8(f02f50(CTXA));
        if (st == 1) {
            f03e90(CTXA_ g1c01e);
            *g1b6e8 = 0x7f;
            return 0x7f;
        }
        if (st == 3) {
            s16 n;
            f03e90(CTXA_ g1c01e);
            n = w16((s32)(g1b63c - g1b6e8) - 5);
            g1a6a4 = n;
            memset_(g1b6e8, 0x20, (s32)n);
            return 0x20;
        }
        if (st != 2) return bx;
        f03e90(CTXA_ 5);
        st = 0;
        if (g1a6a4 != 0) break;
    }
pending:
    g1a6a4 = w16(g1a6a4 - 1);
    g1b6e8++;
    if (*g1b6e8 == 0x7f) g1b400 -= 5;
    c = *g1b6e8;
    if (c == 0xff) return -1;
    return c;
}

/* Push back n characters. */
/*@03d70*/ void f03d70(CTX_ s16 n)
{
    g1a6a4 = w16(g1a6a4 + n);
    while (n != 0) {
        n = w16(n - 1);
        if (*g1b6e8 == 0x7f) g1b400 += 5;
        g1b6e8--;
    }
    if (g1b6e8 < g1c040 || g1b6e8 > g1b63c) {
        g1b6e8 = g1c040;
        g1a6a4 = 0;
        f03df0(CTXA);
        f0bb90(0x66);
    }
}

/* Byte k of the record at p.  Records normally lie in the input buffer
   g1c040; the record pointer can however move up to one record past its
   end (input containing 0x7f), where the original reads the variables that
   follow the buffer in its memory (0x1001c440...). */
u8 rec_byte(CTX_ const u8 *p, s32 k)
{
    s32 off;
    if (!(p >= g1c040 + 0x3f0 && (u32)(p - (g1c040 + 0x3f0)) <= 0x30)) return p[k];
    off = 0x3f0 + (s32)(p - (g1c040 + 0x3f0)) + k;
    if (off < 0x400) return g1c040[off];
    switch (off - 0x400) {
    case 0: return (u8)((u16)g1c440 & 0xff);
    case 1: return (u8)((u16)g1c440 >> 8);
    case 2: return g1c442;
    case 3: return g1c443;
    case 4: return (u8)(g1c444 & 0xff);
    case 5: return (u8)(g1c444 >> 8);
    case 6: return (u8)((u16)g1c446 & 0xff);
    case 7: return (u8)((u16)g1c446 >> 8);
    case 8: return (u8)((u16)g1c448 & 0xff);
    case 9: return (u8)((u16)g1c448 >> 8);
    case 10: return (u8)((u16)g1c44a & 0xff);
    case 11: return (u8)((u16)g1c44a >> 8);
    case 12: return (u8)((u16)g1c44c & 0xff);
    case 13: return (u8)((u16)g1c44c >> 8);
    case 14: return (u8)((u16)g1c44e & 0xff);
    case 15: return (u8)((u16)g1c44e >> 8);
    case 16: return g1c450;
    case 18: return (u8)((u16)g1c452 & 0xff);
    case 19: return (u8)((u16)g1c452 >> 8);
    default: return 0;
    }
}

/* Compact the input buffer: keep only pending characters and records. */
/*@03df0*/ void f03df0(CTX)
{
    u8 c;
    const u8 *src;
    s16 n;
    u8 *dst;
    g19304 = g1b62c;
    c = *g1b6e8;
    src = g1b6e8 + 1;
    g1b624 = g1c040 + 1;
    g1b6e8 = g1c040;
    g1c040[0] = 0;
    g1b62c = c;
    if (g1a6a4 != 0) crt_strncpy(g1c040 + 1, src, (s32)g1a6a4);
    n = w16((s32)(g1b400 - g1b464));
    dst = g1b63c - n;
    if (g1b400 <= g1c040 + 0x400) {
        memmove_(dst, g1b464, (s32)n);
    } else {
        /* the record pointer can be one record past the end of g1c040
           (input containing 0x7f): the original then copies bytes of the
           variables that follow the buffer */
        s32 k;
        for (k = 0; k < n; k++) dst[k] = rec_byte(CTXA_ g1b464, k);
    }
    g1b464 = dst;
    g1b400 = g1b63c;
}

/* Remove the n-character command text just read (keeping pending chars). */
/*@03e90*/ void f03e90(CTX_ s16 n)
{
    u8 *dst = g1b6e8 - n + 1;
    s16 k = g1a6a4;
    while (k != 0) {
        dst[k] = g1b6e8[k];
        k = w16(k - 1);
    }
    g1b6e8 = dst;
}

/* Output the frame (with debug hex dump if enabled). */
/*@03ed0*/ void f03ed0(CTX_ u8 *frame)
{
    f03fe0(CTXA);
    if (g19a30[0] == 0xff && g19a30[1] == 0x6f && g19a30[3] == 2)
        g1c020 = w16(((s32)w8(g19a30[4]) << 8) | g19a30[5]);
    if ((g1c020 & 1) && !(g1c020 & 0x40)) {
        const u8 *p = frame;
        int k;
        f10cb0(CTXA_ 0x46);
        for (k = 0; k < 16; k++) {
            u8 v = *p++;
            f10cb0(CTXA_ 0x20);
            f10cb0(CTXA_ (u8)((v & 0xf0) > 0x90 ? (v >> 4) + 0x37 : (v >> 4) + 0x30));
            f10cb0(CTXA_ (u8)((v & 0xf) > 9 ? (v & 0xf) + 0x37 : (v & 0xf) + 0x30));
        }
        f10cb0(CTXA_ 0x0a);
    }
    if (!(g19396 & 1)) {
        f0d2a0(CTXA_ frame);
        return;
    }
    if (g19a30[0] == 0xff && g19a30[1] == 0xff) f0d2a0(CTXA_ frame);
}

/* Reduce frame amplitude by the loudness contributed by its coefficients. */
/*@03fe0*/ void f03fe0(CTX)
{
    s16 cx, dx;
    int i;
    if (g19a30[0] == 0xff) return;
    cx = w16((s32)w8(g19a30[2]) * 2);
    if (cx == 0) return;
    dx = t20000[g19a30[4]];
    if (g19a30[1] & 0x80) dx = w16(sar32((s32)t20000[g19a30[4] + 1] + dx, 1));
    for (i = 5; i <= 13; i++) dx = w16((s32)dx + t20000[g19a30[i]]);
    cx = w16((s32)cx - sar32((s32)dx + 0x10, 5));
    if (cx & 0xff00) {
        if (cx > 0xff) cx = 0xff;
        else if (cx < 0) cx = 0;
    }
    g19a30[2] = (u8)cx;
}
