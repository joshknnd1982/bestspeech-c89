/*
 * fe_g.c - tokenizer: symbol classification, token assembly, the handler
 * dispatcher, small handler predicates, character naming, spelling, and the
 * user-dictionary definition parser.
 * Original: 0x10001440, 0x100017d0, 0x10009260-0x1000a460.
 */
#include "bst_fe.h"

#define S2E(a) (t2e770[((a) - 0x2e770) / 4])
#define T2E(a) (t2edf8[((a) - 0x2edf8) / 4])
/* index 138.. continues into the following table, as in the original */
#define T2EBD0(i) ((i) < 138 ? t2ebd0[i] : t2edf8[(i) - 138])

static int isdig(int c) { return crt_isctype(c, 4); }

/* Parse "~x] word ~p] phonemes ~t]" into a user-dictionary entry. */
/*@01440*/ u8 f01440(CTX_ s16 c)
{
    u8 buf[0xc8];
    u8 *edi = buf, *ebp = buf, *esi, *saved = 0;
    u8 spc = f0d050(0x20);
    u8 bl = 2, cut_word = 0, phon_mode = 0, tail = 0, flag2;
    s16 si, bp;
    u8 al;
    (void)c;
    f03d70(CTXA_ w16((s32)(g1b6e8 - g1b624) + 1));
    do {
        si = f03ae0(CTXA);
    } while (f042f0(si) && si != -1);
    flag2 = (u8)(CLS(si) & 0x20);
    if (si != 0x0a) {
        for (;;) {
            if (si == 0x7f) {
                u8 t = rec_byte(CTXA_ g1b400, 0);
                if (t == 0x70) { phon_mode = 1; break; }
                if (t == 0x74 || t == 0x78) break;
                goto fail_f3;
            }
            if (si == -1 || edi > buf + 0xc7 || !f0d050((u8)si)) goto fail_f3;
            if (f04320((u8)si) && !(CLS(si) & 0x20)) {
                if (bl == 1 && saved) cut_word = 1;
                bl = 0;
            } else if (CLS(si) & 0x20) {
                if (bl) bl = 1;
            } else if (f042f0(si)) {
                if (edi[-1] == spc) goto next;
                if (!saved) {
                    ebp = edi;
                    saved = g1b6e8;
                }
                si = 0x20;
            }
            edi++;
            edi[-1] = f0d050((u8)si);
        next:
            si = f03ae0(CTXA);
            if (si == 0x0a) break;
        }
    }
    if (edi == buf) f0bb90(0xf3);
    if (!phon_mode && saved) {
        edi = ebp;
        f03d70(CTXA_ w16((s32)(g1b6e8 - saved)));
        if (cut_word) bl = 1;
    } else {
        if (si == 0x0a) {
            esi = edi;
            goto finish;
        }
        if (edi > buf && edi[-1] == spc) edi--;
    }
    esi = edi;
    for (;;) {
        do {
            bp = f03ae0(CTXA);
        } while (f042f0(bp) && bp != 0x0a);
        if (bp == -1 || bp == 0x0a) break;
        if (bp == 0x7f) {
            u8 t = rec_byte(CTXA_ g1b400, 0);
            int k;
            if (t == 0x78 || t == 0x74) break;
            if (edi > buf + 0xc0) goto fail_f4;
            edi[0] = 0x7f;
            edi[1] = 0x7f;
            for (k = 0; k < 5; k++) edi[2 + k] = rec_byte(CTXA_ g1b400, k);
            edi[7] = 1;
            edi += 8;
            continue;
        }
        al = f02b40(CTXA_ (u8)bp);
        if (al == 0x7d || edi > buf + 0xc7) goto fail_f4;
        if (al >= 0x7f) {
            if (edi >= buf + 0xc7) goto fail_f4;
            *edi++ = 0x7f;
            *edi = (u8)(al - 0x7e);
        } else {
            *edi = al;
        }
        edi++;
        if (al == 0x5d || al == 0x63 || al == 0x65) {
            bl = 0;
            flag2 = 0;
        }
    }
    if (esi == edi) *edi++ = 0x80;
    g192dd = 0;
    f03d70(CTXA_ 1);
    if (g1e3b4 != 1) {
        if (bl == 1) tail = 0x65;
        else if (flag2) tail = 0x63;
        if (tail) {
            if (edi > buf + 0xc7) goto fail_f4;
            *edi++ = tail;
        }
    }
finish:
    edi[-1] |= 0x80;
    f0a460(CTXA_ buf, esi - 1, esi, w16((s32)(edi - esi)));
    return 1;
fail_f3:
    f0bb90(0xf3);
    f03d70(CTXA_ 1);
    g192dd = 0;
    return 0xfe;
fail_f4:
    f0bb90(0xf4);
    {
        s16 ax;
        do {
            ax = f03ae0(CTXA);
        } while (ax != 0x7f && ax != 0x0a && ax != -1);
    }
    g192dd = 0;
    f03d70(CTXA_ 1);
    return 0xfe;
}

/* Copy a dictionary expansion (g1e3a4..g1e3a8) to the phoneme text,
   executing the embedded command records. */
/*@017d0*/ void f017d0(CTX)
{
    u8 *save = g1b400, *esi = g1e3a4, *edi = g1e3a8;
    g1b400 = g1b63c - 5;
    f019b0(CTXA);
    g192dd = 1;
    for (; esi <= edi; esi++) {
        u8 al = *esi;
        if (al == 0x7c) {
            f03210(CTXA_ 0x17);
            g1b400 -= 5;
        } else if (al == 0xfd) {
            u8 *ebp = g1b400;
            g1b400 = esi + 1;
            esi += 6;
            f03210(CTXA_ 0x17);
            g1b400 = ebp;
        } else {
            f01940(CTXA_ al);
        }
    }
    f019c0(CTXA);
    g1b400 = save;
    g192dd = 0;
}

/*@09260*/ void f09260(CTX) { f06d80(CTXA); }

/*@09270*/ void f09270(CTX)
{
    f06df0(CTXA);
    g1c010 = 0xff;
    g1b676 = 0;
    g1b440 = 0;
    SET_g1e666(0);
}

/* Read the next token into tok; returns its type (1..6). */
/*@092a0*/ u8 f092a0(CTX_ u8 *tok)
{
    u8 bl = 0;
    u16 cls;
    s16 c;
    do {
        do {
            c = f09620(CTXA_ &cls);
        } while (c != -1 && !(cls & 0x100));
        switch (cls) {
        case 0x101: bl = 6; break;
        case 0x111: bl = 2; f09400(CTXA_ (u8)c, tok); break;
        case 0x112: bl = 4; tok[0] = (u8)c; break;
        case 0x124: bl = 3; f09460(CTXA_ (u8)c, tok); break;
        case 0x146: bl = 5; f09510(CTXA_ (u8)c, tok); break;
        case 0x189: bl = 1; f09580(CTXA_ tok); break;
        default: f0bb90(0x60); break;
        }
    } while (!bl);
    return bl;
}

/* Word token: letters into tok[1..]. */
/*@09400*/ void f09400(CTX_ u8 c, u8 *tok)
{
    s16 si = 0;
    u16 cls;
    s16 r;
    for (;;) {
        if (si < 0x63) tok[1 + si++] = c;
        r = f09620(CTXA_ &cls);
        if (r == -1 || cls != 0x111) break;
        c = (u8)r;
    }
    f097e0(CTXA);
    tok[1 + si] = 0;
    tok[0] = 0;
}

/* Phoneme token. */
/*@09460*/ void f09460(CTX_ u8 c, u8 *tok)
{
    s16 count = 0;
    u16 cls = 0;
    s16 r;
    g1b433 = 0;
    for (;;) {
        f0dde0(CTXA_ c, &count, tok);
        r = f09620(CTXA_ &cls);
        if (r == -1 || !(cls & 0x20)) break;
        c = (u8)r;
    }
    f097e0(CTXA);
    tok[0] = (u8)count;
    if (t216c8[tok[2]] & 0x10) {
        if (tok[2] == 0x58 && (t216c8[tok[3]] & 0x10)) tok[1] = tok[3];
        else tok[1] = tok[2];
    } else {
        tok[1] = 0;
    }
    if (g1b433) f0bb90(0x61);
}

/* Prosody marker token. */
/*@09510*/ void f09510(CTX_ u8 c, u8 *tok)
{
    u16 cls;
    s16 r;
    if (f0dd40(CTXA_ c, tok)) return;
    for (;;) {
        r = f09620(CTXA_ &cls);
        if (r == -1 || cls == 0x146 || !(cls & 0x40)) {
            f097e0(CTXA);
            return;
        }
        if (f0dd40(CTXA_ (u8)r, tok)) return;
    }
}

/* Command record token "|xxxxx". */
/*@09580*/ void f09580(CTX_ u8 *tok)
{
    s16 di;
    u16 cls;
    tok[1] = 2;
    for (di = 1; di < 6; di++) {
        s16 r = f09620(CTXA_ &cls);
        u16 b = (u16)(r & 0xff);
        if (r == -1) {
            f0bb90(0x62);
            return;
        }
        switch (di) {
        case 1: tok[0] = (u8)r; break;
        case 2: WR16(tok + 2, b << 8); break;
        case 3: WR16(tok + 2, RD16(tok + 2) | b); break;
        case 4: WR16(tok + 4, b << 8); break;
        case 5: WR16(tok + 4, RD16(tok + 4) | b); break;
        }
    }
}

/* Next symbol from the phoneme text buffer with its class. */
/*@09620*/ s16 f09620(CTX_ u16 *cls)
{
    for (;;) {
        while (g1b676 < g1bfa0) {
            u8 c = g1b7a0[g1b676];
            g1b676 = w16(g1b676 + 1);
            if (GET_g1e666() != 0) {
                *cls = 0;
                SET_g1e666(GET_g1e666() - 1);
                return c;
            }
            if (c == 0xfe) {
                g1c010 = 0xfe;
                continue;
            }
            if (c == 0xff) {
                g1c010 = 0xff;
                *cls = 0x13;
                return 0x20;
            }
            if (g1c010 == 0xff) {
                if ((t2101f[c + 1] & 8) || c == 0x27) *cls = 0x111;
                else if (c == 0x20) *cls = 0x13;
                else *cls = 0x112;
                return c;
            }
            if ((c >= 1 && c < 0x31) || (c >= 0x4f && c <= 0x5b)) { *cls = 0x124; return c; }
            if (c <= 0x38) { *cls = 0x25; return c; }
            if (c <= 0x48) { *cls = 0x68; return c; }
            if (c <= 0x4e) { *cls = 0x146; return c; }
            if (c == 0x5c) { *cls = 0x47; return c; }
            if (c == 0x7c) {
                *cls = 0x189;
                SET_g1e666(5);
                return c;
            }
            f0bb90(0x63);
        }
        if (g1b440 != 0) {
            *cls = 0x101;
            return -1;
        }
        g1b676 = 0;
        g1bfa0 = 0;
        g1b440 = (u8)(f09e80(CTXA) == -1 ? 1 : 0);
    }
}

/*@097e0*/ void f097e0(CTX)
{
    if (g1b676 > 0) g1b676 = w16(g1b676 - 1);
}

/* ---- handler predicates ---- */

/*@09800*/ u8 f09800(CTX_ s16 c) { CTX_UNUSED; return f04320((u8)c); }
/*@09810*/ u8 f09810(CTX_ s16 c) { CTX_UNUSED; return (u8)crt_isctype((u8)c, 4); }
/*@09840*/ u8 f09840(CTX_ s16 c) { (void)c; f03d70(CTXA_ 1); return 1; }
/*@09850*/ u8 f09850(CTX_ s16 c) { CTX_UNUSED; return f042f0((u8)c); }
/*@09870*/ u8 f09870(CTX_ s16 c) { CTX_UNUSED; return (u8)(c == 0x2e); }
/*@09890*/ u8 f09890(CTX_ s16 c) { CTX_UNUSED; return (u8)(c == 0x24 || c == 0x9c || c == 0xbe); }
/*@098b0*/ u8 f098b0(CTX_ s16 c) { CTX_UNUSED; return (u8)((CLS(c) & 2) >> 1); }
/*@098d0*/ u8 f098d0(CTX_ s16 c) { CTX_UNUSED; return (u8)(c == 0x2d); }
/*@098f0*/ u8 f098f0(CTX_ s16 c) { CTX_UNUSED; return (u8)crt_isctype((u8)c, 0x20); }
/*@09920*/ u8 f09920(CTX_ s16 c) { CTX_UNUSED; return (u8)(c > 0x7f); }

/* Ordinal suffix st/nd/rd/th after a number. */
/*@09930*/ u8 f09930(CTX_ s16 c)
{
    s16 si = f042d0((u8)c), ax, bx;
    if (si != 0x74 && si != 0x6e && si != 0x72 && si != 0x73) return 0;
    ax = f042d0((u8)(f03ae0(CTXA) & 0xff));
    switch (si) {
    case 0x6e: if (ax != 0x64) goto fail; g1a6a8 = 1; break;
    case 0x72: if (ax != 0x64) goto fail; g1a6a8 = 2; break;
    case 0x73: if (ax != 0x74) goto fail; g1a6a8 = 3; break;
    case 0x74: if (ax != 0x68) goto fail; g1a6a8 = 0; break;
    default: goto fail;
    }
    bx = f042d0((u8)(f03ae0(CTXA) & 0xff));
    if (f04320((u8)bx)) {
        if (bx != 0x73) {
            f03d70(CTXA_ 2);
            return 0;
        }
    } else if (bx != 0x73) {
        goto tail;
    }
    {
        u8 c2 = (u8)(f042d0((u8)(f03ae0(CTXA) & 0xff)) & 0xff);
        if (f04320(c2)) {
            f03d70(CTXA_ 3);
            return 0;
        }
        f03d70(CTXA_ 1);
    }
tail:
    f03d70(CTXA_ 1);
    if (f01a20(CTXA)) return 1;
fail:
    f03d70(CTXA_ 1);
    return 0;
}

/*@09aa0*/ u8 f09aa0(CTX_ s16 c)
{
    if ((c == 0x45 || c == 0x5e) && g1e668 == 1 && f05d30(CTXA)) return 1;
    return 0;
}

/*@09ad0*/ u8 f09ad0(CTX_ s16 c) { (void)c; return (u8)(g192dd == 1); }
/*@09ae0*/ u8 f09ae0(CTX_ s16 c) { (void)c; return (u8)(g192dd == 2); }

/*@09af0*/ u8 f09af0(CTX_ s16 c)
{
    if (c == 0x7f) {
        f03d70(CTXA_ 1);
        return 1;
    }
    return 0;
}

/*@09b10*/ u8 f09b10(CTX_ s16 c)
{
    u8 st = g1b630;
    if ((st == 2 || st == 0 || st == 0xd) && g1a8b2 != 1 &&
        (c == 0x27 || c == 0x60 || c == 0x22 || c == 0x28 || c == 0x7b || c == 0x5b) && f07820(CTXA_ c))
        return 1;
    return 0;
}

/*@09b70*/ u8 f09b70(CTX_ s16 c) { CTX_UNUSED; return (u8)(c == 0x7e); }

/*@09b90*/ u8 f09b90(CTX_ s16 c)
{
    u8 cl;
    if (!f04320((u8)c)) return 0;
    cl = g1b630;
    if (cl == 2 || cl == 0) return 1;
    if (cl == 3 && g1b6e4 != 0) return 1;
    return (u8)(cl == 0xf);
}

/*@09bd0*/ u8 f09bd0(CTX_ s16 c) { CTX_UNUSED; return (u8)(c == 0x27 || c == 0x2e || c == 0x7e); }
/*@09bf0*/ u8 f09bf0(CTX_ s16 c) { CTX_UNUSED; return (u8)(c == 0x27); }

static int is_symbol(u8 b)
{
    switch (b) {
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x2a: case 0x2b: case 0x2f: case 0x3c:
    case 0x3d: case 0x3e: case 0x40: case 0x5c: case 0x5e: case 0x5f: case 0x7c: case 0x7e:
        return 1;
    default:
        return 0;
    }
}

/* "'s", "s" or "es" after a number/letter/symbol. */
/*@09c10*/ u8 f09c10(CTX_ s16 c)
{
    u8 bl = g1b6e8[-1];
    if (c != 0x27 && c != 0x73 && c != 0x65) return 0;
    if (!(isdig(bl) || f04320(bl) || is_symbol(bl))) return 0;
    if (c == 0x27) {
        s16 ax = f03ae0(CTXA);
        if (ax != 0x73 && ax != 0x53) {
            f03d70(CTXA_ 1);
            return 0;
        }
        bl = (u8)f03ae0(CTXA);
        f03d70(CTXA_ 2);
        return (u8)(f04320(bl) ? 0 : 1);
    }
    if (c == 0x73 && bl != 0x27) {
        bl = (u8)f03ae0(CTXA);
        f03d70(CTXA_ 1);
        return (u8)(f04320(bl) ? 0 : 1);
    }
    if (c == 0x65) {
        if (bl != 0x48 && bl != 0x53 && bl != 0x58 && bl != 0x36) return 0;
        if (f03ae0(CTXA) != 0x73) {
            f03d70(CTXA_ 1);
            return 0;
        }
        if (f04320((u8)(f03ae0(CTXA) & 0xff))) {
            f03d70(CTXA_ 2);
            return 0;
        }
        f03d70(CTXA_ 2);
        return 1;
    }
    return 0;
}

/*@09de0*/ u8 f09de0(CTX_ s16 c)
{
    u8 a = g19a64;
    if (a == 1) return (u8)(c == 0x3a || c == 0x2e || c == 0x27 || c == 0x2c || c == 0x2f || c == 0x2d);
    if (a == 2) return (u8)(c == 0x2e || c == 0x2c || c == 0x27 || c == 0x2f || c == 0x2d || c == 0x20);
    return (u8)(c == 0x3a || c == 0x2e || c == 0x2c || c == 0x2f || c == 0x2d || c == 0x20);
}

/* Run the tokenizer state machine over the next chunk of input text. */
/*@09e80*/ s16 f09e80(CTX)
{
    const struct disp *row = DISP_GET(0);
    s16 si;
    g1a6b8 = 0;
    g1a6a2 = 0;
    do {
        si = f03ae0(CTXA);
        if (si == -1) return -1;
        if (g1bff2 == 0 && row->fn != f09840 && f09f10(CTXA)) {
            /* user dictionary matched */
        } else {
            si = (s16)(si & 0xff);
            row = DISP_GET(g1a6a2);
            while (!row->fn(CTXA_ si)) row++;
            g1a6a2 = row->next;
        }
    } while (g1a6a2 != 0);
    f03df0(CTXA);
    return 1;
}

/* Try the user dictionary at the current input position. */
/*@09f10*/ u8 f09f10(CTX)
{
    s16 si = *g1b6e8;
    u8 *edi;
    if (g1b410.n_e == 0 || g192dd != 0 || f042f0(si) || si == 0x7f) return 0;
    if (!(g1a6a2 == 0 && (g1b630 == 2 || g1b630 == 0 || g1b630 == 3 || g1b630 == 8 || g1b630 == 0xe))) {
        if ((CLS(si) & 0xc) || si == 0x27) {
            u8 p = g1b6e8[-1];
            if (p != 0x2d && p != 0x2e) return 0;
        }
    }
    edi = g1b6e8;
    if (!f06360(CTXA_ &g1b6e8, &g1b6e8, &g1b770, g1a8d0)) return 0;
    if (g1a6a6) {
        f0a0e0(CTXA_ g1a6a6);
    } else if (g1a6a2) {
        u8 save0[4];
        u8 *save4 = g1e3a4, *save8 = g1e3a8;
        s16 di;
        int k;
        *edi = 0xff;
        si = g1a6a4;
        for (k = 0; k < 4; k++) save0[k] = g1e3a0[k];
        f03d70(CTXA_ w16((s32)(g1b6e8 - edi) + 1));
        di = g1a6a4;
        do {
            do {
                s16 bx = f03ae0(CTXA);
                const struct disp *row = DISP_GET(g1a6a2);
                while (!row->fn(CTXA_ bx)) row++;
                g1a6a2 = row->next;
            } while (g1a6a2 != 0);
            g1b624 = g1b6e8 + 1;
        } while (g1a6a4 > di);
        while (si < g1a6a4) f03ae0(CTXA);
        for (k = 0; k < 4; k++) g1e3a0[k] = save0[k];
        g1e3a4 = save4;
        g1e3a8 = save8;
    }
    f017d0(CTXA);
    g1a6a2 = 0;
    return 1;
}

/* Speak a character's name. */
/*@0a0e0*/ void f0a0e0(CTX_ u8 c)
{
    u8 lower = 0, bl = c;
    s16 si;
    if (f042f0(c)) {
        f06fa0(CTXA_ c);
        return;
    }
    if (isdig(c)) {
        f018d0(CTXA_ t2edf8[c]);
        return;
    }
    if (bl < 0x21) {
        f018d0(CTXA_ S2E(0x2e778));
        si = (s16)(bl < 0x1b ? 0x1b : -5);
    } else if (bl <= 0x2f) {
        si = -0x21;
    } else if (bl <= 0x40) {
        si = -0x2b;
    } else {
        si = -0x45;
        if (t2101f[c + 1] & 0x20) {
            lower = 1;
            bl = f042d0(c);
        }
    }
    if (g1bfc4 == 1 && *T2EBD0((s32)bl + si) == 0) {
        f018d0(CTXA_ S2E(0x2e778));
        f018d0(CTXA_ T2E(0x2eeb8 + 4 * (bl / 100)));
        f018d0(CTXA_ T2E(0x2eeb8 + 4 * ((bl / 10) % 10)));
        f018d0(CTXA_ T2E(0x2eeb8 + 4 * (bl % 10)));
        return;
    }
    if (lower && g1bff9 < 2 && g1a8b3 == 0)
        f018d0(CTXA_ g1bff9 == 0 ? S2E(0x2e774) : S2E(0x2e7fc));
    f018d0(CTXA_ T2EBD0((s32)bl + si));
}

/* Spell a word letter by letter (with phonetic alphabet words). */
/*@0a2b0*/ void f0a2b0(CTX_ u8 *a, u8 *b)
{
    u8 rec_a[5], rec_b[5], first;
    u8 bl;
    rec_a[0] = 0x7e; rec_a[1] = 0; rec_a[2] = 0x1e; rec_a[3] = 0; rec_a[4] = 0;
    rec_b[0] = 0x7e; rec_b[1] = 0x30; rec_b[2] = 0x0f; rec_b[3] = 0x30; rec_b[4] = 0x30;
    first = (u8)(b <= a);
    if (b > a) {
        do {
            bl = *a;
            if (t2101f[bl + 1] & 0x20) {
                if (g1bff9 < 2 && g1a8b3 == 0)
                    f018d0(CTXA_ g1bff9 == 0 ? S2E(0x2e774) : S2E(0x2e7fc));
                bl = f042d0(bl);
            }
            f038b0(CTXA_ rec_a);
            f0a0e0(CTXA_ bl);
            if (bl >= 0x61 && bl <= 0x7a) {
                const u8 *w = T2E(0x2ef48 + 4 * (bl - 0x61));
                if (*w) {
                    f018d0(CTXA_ T2E(0x2efb0));
                    f038b0(CTXA_ rec_b);
                    f038b0(CTXA_ rec_a);
                    f018d0(CTXA_ w);
                }
            }
            a++;
            f01890(CTXA_ d96048 + 0x230);
        } while (b > a);
    }
    if (first) f018d0(CTXA_ T2E(0x2efb4));
    f0a0e0(CTXA_ *b);
    if (*b >= 0x61 && *b <= 0x7a) {
        s16 k = w16((s32)(f042d0(*b) & 0xff) - 0x61);
        const u8 *w = T2E(0x2ef48 + 4 * k);
        if (*w) {
            f018d0(CTXA_ T2E(0x2efb0));
            f018d0(CTXA_ w);
        }
    }
    f01890(CTXA_ d96048 + 0x228);
}
