/*
 * fe_l.c - words without a dictionary entry: suffix stripping, the
 * compressed dictionary of stems (by key class), morphological rewrite
 * rules and the letter-to-sound rules.
 * Original: 0x1000d4a0-0x1000dc30, 0x1000dff0-0x1000e080,
 * 0x1000eef0-0x1000ff70, 0x100120e0-0x100129a0, 0x10013d10.
 */
#include "bst_fe.h"

#define T92E14 (t92d68[0x56])
#define T92E18 (t92d68 + 0x58)
#define T92F50 (t92d68[0xf4])

/* ---------------------------------------------------------------- */
/* letter-to-sound rules                                             */

/* Look up the next 2- or 1-letter rule group at g1b6ec and apply the first
   rule whose context matches; emits phonemes and advances g1b6ec. */
/*@0d4a0*/ void f0d4a0(CTX)
{
    s16 si, bp = 0, di;
    const u8 *ebx = g1a920 + g1b6ec;
    const u8 *best = 0;
    g1a6ba = 0x240;
    for (si = 2; si != 0; si--) {
        const u8 *e, *edx;
        s16 first, cx;
        u8 al;
        if ((s32)g1b430 - g1b6ec < si) continue;
        g19a72 = si;
        di = f0db60(ebx, si);
        if (di == -1) continue;
        e = t2e818 + (s32)f0d060((u16)di) * 4;
        first = RDS16(e);
        if (first == -1) continue;
        cx = e[2];
        edx = t22ed0 + (s32)first * 4;
        al = 1;
        if (cx > 0) {
            for (;;) {
                if (!al) break;
                if (di > RDS16(edx)) break;
                if (di == RDS16(edx)) {
                    al = 0;
                } else {
                    cx--;
                    if (cx <= 0) break;
                    edx += 4;
                }
                if (cx <= 0) break;
            }
        }
        if (al) continue;
        {
            const u8 *r = f0d600(CTXA_ t93000 + (s32)RDS16(edx + 2) * 8);
            if (r) {
                bp = si;
                best = r;
                g1a6ba = r[0];
            }
        }
    }
    if (bp == 0) {
        f0bb90(0x50);
        g1b6ec++;
        return;
    }
    g1b6ec = w16(g1b6ec + bp);
    {
        const u8 *p = t2efb8 + RDS16(best + 4);
        while (*p++ != 0x54) {}
        if (*p++ != 0x29) {
            do {
                g1b6ec++;
            } while (*p++ != 0x29);
        }
    }
    f0dbe0(CTXA_ t21c80 + RDS16(best + 6));
}

/* First rule of the chain starting at rule whose context matches. */
/*@0d600*/ const u8 *f0d600(CTX_ const u8 *rule)
{
    u8 bl = 0;
    while ((s32)rule[0] < g1a6ba && !bl) {
        const u8 *s = t2efb8 + RDS16(rule + 4);
        s16 ax;
        g1c44c = 0;
        while (*s) g1bfb0[g1c44c++] = *s++;
        g1bfb0[g1c44c] = 0;
        g1c44c = 0;
        do {
            ax = g1c44c++;
        } while (g1bfb0[ax] != 0x54);
        if (f0d720(CTXA_ g1c44c, w16(g19a72 + g1b6ec), 1)) {
            bl = 1;
            if (g1c44c - 2 >= 0) bl = f0d720(CTXA_ w16(g1c44c - 2), w16(g1b6ec - 1), -1);
        }
        if (!bl) {
            if (RDS16(rule + 2) == -1) return 0;
            rule = t93000 + (s32)RDS16(rule + 2) * 8;
        }
    }
    return bl ? rule : 0;
}

static const char *const sfx[3] = { "er", "e", "ing" };

/* Match the rule context g1bfb0 from sp against the word at wp in
   direction dir. */
/*@0d720*/ u8 f0d720(CTX_ s16 sp, s16 wp, s16 dir)
{
    u8 ok = 1;
    s16 bp = sp, si;
    if (g1bfb0[bp] == 0) return ok;
    si = wp;
    while (bp >= 0 && ok) {
        u8 bl = g1bfb0[bp];
        s16 wpi = si;
        u8 *edi = g1a920 + si;
        u8 wc = *edi;
        if (bl == 0x29) {
            bp++;
        } else if (f04320(bl) || bl == 0x60) {
            if (bl == *edi) {
                bp = w16(bp + dir);
                si = w16(si + dir);
            } else if (*edi == 0x60 && g1a920[wpi + dir] == bl) {
                si = w16(si + dir);
                si = w16(si + dir);
                bp = w16(bp + dir);
            } else {
                ok = 0;
            }
        } else if (bl == 0x20) {
            if (f04320(wc) || wc == 0x60) {
                ok = 0;
            } else {
                bp = w16(bp + dir);
                si = w16(si + dir);
            }
        } else if (wc == 0x60) {
            si = w16(si + dir);
        } else {
            switch (bl) {
            case 0x23:      /* '#' one or more vowels */
                if (t21120[wc] & 1) {
                    si = w16(si + dir);
                    bp = w16(bp + dir);
                } else {
                    ok = 0;
                }
                break;
            case 0x25: {    /* '%' suffix */
                u8 buf[4], n = 0, cl;
                ok = 0;
                while (f04320(*edi) && n < 3) buf[n++] = *edi++;
                buf[n] = 0;
                for (cl = 0; cl < 3;) {
                    const char *t = sfx[cl];
                    u8 k = 0;
                    while (buf[k] == (u8)t[k] && buf[k]) k++;
                    ok = (u8)(buf[k] == (u8)t[k]);
                    cl++;
                    if (ok) break;
                }
                if (!ok) break;
                {
                    const char *t = sfx[cl - 1];
                    while (*t++) si++;
                }
                si--;
                bp++;
                break;
            }
            case 0x26:      /* '&' doubled consonant */
                ok = 0;
                if (t21120[wc] & 4) {
                    si = w16(si + dir);
                    if (g1a920[si] == wc) {
                        ok = 1;
                        si = w16(si + dir);
                        bp = w16(bp + dir);
                    }
                }
                break;
            case 0x2b:      /* '+' front vowel */
                if (wc == 0x69 || wc == 0x65 || wc == 0x79) {
                    si = w16(si + dir);
                    bp = w16(bp + dir);
                } else {
                    ok = 0;
                }
                break;
            case 0x2e:      /* '.' voiced consonant */
                ok = 0;
                if (f04320(wc) && (t21120[wc] & 2)) {
                    ok = 1;
                    si = w16(si + dir);
                    bp = w16(bp + dir);
                }
                break;
            case 0x3a: {    /* ':' zero or more consonants */
                u8 more = 1;
                do {
                    if (f04320(wc) && (t21120[wc] & 4)) {
                        si = w16(si + dir);
                        wc = g1a920[si];
                    } else {
                        more = 0;
                    }
                } while (more);
                bp = w16(bp + dir);
                break;
            }
            case 0x40:      /* '@' */
                ok = 0;
                if (wc == 0x68) {
                    u8 c;
                    si--;
                    c = g1a920[si];
                    if (c == 0x74 || c == 0x63 || c == 0x73) {
                        ok = 1;
                        si--;
                        bp--;
                    }
                } else if (f04320(wc) && (t21120[wc] & 0x10)) {
                    ok = 1;
                    si--;
                    bp--;
                }
                break;
            case 0x5e:      /* '^' one consonant */
                ok = 0;
                if (f04320(wc) && (t21120[wc] & 4)) {
                    ok = 1;
                    si = w16(si + dir);
                    bp = w16(bp + dir);
                }
                break;
            default:
                f0bb90(0x51);
                break;
            }
        }
        /* (the original also reads g1bfb0[-1] here; the loop ends anyway) */
        if (bp < 0 || g1bfb0[bp] == 0) break;
    }
    return ok;
}

/* Two-letter key (second letter in the high byte), -1 if invalid. */
/*@0db60*/ s16 f0db60(const u8 *s, s16 n)
{
    u8 loc[2];
    u16 di, si;
    loc[0] = loc[1] = 0;
    if ((u8)n) memmove_(loc, s, (u8)n > 2 ? 2 : (u8)n);
    di = loc[0];
    if (n > 1) {
        si = loc[1];
        if (!f04320((u8)si) && loc[1] != 0x60) {
            f0bb90(0x53);
            return -1;
        }
        di = (u16)(di | (si << 8));
    }
    return (s16)di;
}

/*@0dbe0*/ void f0dbe0(CTX_ const u8 *s)
{
    while (*s) f0dde0(CTXA_ *s++, &g1a912, g1bfa4);
}

/*@0dc10*/ u8 f0dc10(u8 *a, u8 *b, u8 *out)
{
    return f120e0(a, b, out);
}

/* Build the nibble key of a word: out[0] = length, out[1..] nibbles. */
/*@0dc30*/ void f0dc30(const u8 *w, u8 *out)
{
    u8 nib[0x60];
    s16 bx = 1, si, len = 0;
    while (w[len]) len++;
    si = len;
    if (w[si - 1] == 0x65) {
        si--;
        nib[0] = 1;
    } else {
        nib[0] = 0;
    }
    while (si > 0) {
        u16 ax, code;
        si--;
        ax = (u16)(f0d050(w[si]) - 1);
        if (ax > 0x34) ax = 0x34;
        code = (si == 0) ? t20f10[ax] : t20ea0[ax];
        nib[bx++] = (u8)(code & 0xf);
        if (code > 0xf) {
            nib[bx++] = (u8)((code >> 4) & 0xf);
            if (code > 0xff) nib[bx++] = (u8)((code >> 8) & 0xf);
        }
        if (bx >= 0x5a) break;
    }
    out[0] = (u8)bx;
    si = 1;
    while (bx > 0) {
        bx--;
        out[si++] = nib[bx];
    }
    if (out[1] == 0xf && out[2] < 8) out[1] = 1;
}

/* ~n mode helpers: separator characters by number style g19a64 */
/*@0dff0*/ u8 f0dff0(CTX_ s16 c)
{
    if (g19a64 == 1) return (u8)(c == 0x2e);
    return (u8)(c == 0x2c);
}

/*@0e040*/ u8 f0e040(CTX_ u8 c)
{
    if (g19a64 == 1) return (u8)(c == 0x3a);
    return (u8)(c == 0x2e);
}

/*@0e080*/ u8 f0e080(CTX_ u8 c)
{
    if (g19a64 == 1) return (u8)(c == 0x2c || c == 0x27);
    if (g19a64 == 2) return (u8)(c == 0x20 || c == 0x2e || c == 0x27);
    return (u8)(c == 0x2e);
}

/* ---------------------------------------------------------------- */
/* word conversion                                                   */

/*@0eef0*/ void f0eef0(CTX_ u8 *tok)
{
    u8 loc[0x78];
    u8 *end = f0f5c0(CTXA_ tok, g1a920);
    end = f0f010(CTXA_ end);
    g1b43e = g19a82;
    g1bfa4 = tok;
    g1b430 = w16((end - g1a920) - 2);
    g1a912 = 0;
    g1b433 = 0;
    if (g1b430 < 0x1e && f0fae0(g1a920 + 1, end - 3, loc)) {
        const u8 *p;
        if (!f0faa0(loc)) f0fa60(CTXA);
        g1c037 = 0;
        g1b432 = 0;
        f0fb10(CTXA_ loc, g1bfa4, 0);
        if (g1b43e) {
            f0f380(CTXA);
            p = f0fab0(loc, (s16)g1b43e);
            if (p) f0fb10(CTXA_ p, g1bfa4, 1);
        }
    } else {
        f0fa60(CTXA);
        if (g1b43e) f0f380(CTXA);
    }
    tok[0] = (u8)g1a912;
}

/* Strip inflectional suffixes from the letter buffer ending before end;
   sets g19a82 and returns the new end (after "__"). */
/*@0f010*/ u8 *f0f010(CTX_ u8 *w)
{
    u8 *esi = w - 1, *eax = esi, *ebp;
    u8 bl, dl, c;
    g19a82 = 0;
    g192dc = 0;
    do {
        dl = 1;
        bl = 0;
        switch (*eax) {
        case 0x64:  /* -ed */
            eax--;
            if (*eax != 0x65) break;
            if (g1a6ac <= 1) break;
            eax--;
            if (*eax == 0x65) break;
            ebp = f0f6a0(CTXA_ eax);
            if (!ebp) break;
            g19a82 |= 0x80;
            esi = ebp;
            break;
        case 0x67:  /* -ing */
            eax--;
            if (*eax != 0x6e) break;
            eax--;
            if (*eax != 0x69) break;
            if (g1a6ac <= 1) break;
            eax--;
            ebp = f0f6a0(CTXA_ eax);
            if (!ebp) break;
            g19a82 |= 0x40;
            esi = ebp;
            break;
        case 0x73:  /* -s, -es, -'s */
            if (g1a6ac == 0) break;
            eax--;
            c = *eax;
            switch (c) {
            case 0x60:
                eax--;
                bl = 1;
                g19a82 |= 8;
                esi = eax;
                dl = 0;
                break;
            case 0x61: case 0x6f: case 0x79:
                if (g1a6ac == 1) dl = 0;
                break;
            case 0x64: case 0x67:
                bl = 1;
                break;
            case 0x65:
                if (g1a6ac <= 1) {
                    dl = 0;
                    break;
                }
                ebp = eax - 2;
                eax--;
                switch (*eax) {
                case 0x68:
                    if (*ebp != 0x73 && *ebp != 0x63) eax++;
                    break;
                case 0x69:
                    g1a6ac--;
                    bl = 1;
                    *eax = 0x79;
                    break;
                case 0x6a: case 0x6f: case 0x78:
                    break;
                case 0x73:
                    if (*ebp == 0x73) break;
                    if (*ebp == 0x75 && g1a6ac > 2) {
                        if (ebp[-1] == 0x6f) dl = 0;
                        break;
                    }
                    eax++;
                    break;
                case 0x7a:
                    if (!(t21120[*ebp] & 4)) eax++;
                    break;
                default:
                    eax++;
                    break;
                }
                break;
            case 0x69: case 0x73: case 0x75:
                dl = 0;
                break;
            default:
                break;
            }
            if (dl) {
                g19a82 |= 0x10;
                esi = eax;
            }
            break;
        case 0x79:  /* -ly */
            eax--;
            if (*eax != 0x6c || g1a6ac <= 1) {
                dl = 0;
            } else {
                ebp = eax - 2;
                eax--;
                switch (*eax) {
                case 0x61: case 0x62: case 0x6f: case 0x75:
                    dl = 0;
                    break;
                case 0x64: case 0x67:
                    g1a6ac--;
                    bl = 1;
                    break;
                case 0x65:
                    if (!(g1a6ac > 2)) dl = 0;
                    break;
                case 0x69:
                    if (g1a6ac < 3 || (ebp[0] == 0x72 && ebp[-1] == 0x61)) {
                        dl = 0;
                    } else {
                        *eax = 0x79;
                        g192dc = 1;
                    }
                    break;
                case 0x6c:
                    if (g1a6ac <= 2) {
                        dl = 0;
                    } else if (*ebp == 0x61) {
                        ebp--;
                        if (*ebp == 0x63 && ebp[-1] == 0x69) eax = ebp;
                    } else if (*ebp != 0x75) {
                        if (!(t21120[ebp[-1]] & 1)) dl = 0;
                    }
                    break;
                default:
                    break;
                }
            }
            if (dl) {
                g19a82 |= 0x20;
                esi = eax;
            }
            break;
        default:
            break;
        }
    } while (bl);
    esi[1] = 0x5f;
    esi[2] = 0x5f;
    esi[3] = 0;
    return esi + 3;
}

/* Append the phonemes of the stripped suffixes (bits of g19a82). */
/*@0f380*/ void f0f380(CTX)
{
    s16 si = 0;
    do {
        if (g19a82 & 0x80) {
            u8 *ecx = g1bfa4 + g1a912;
            u8 bl = ecx[1];
            switch (si) {
            case 0:
                f0dde0(CTXA_ 0x49, &g1a912, g1bfa4);
                if (bl == 0x18 || bl == 0x14) {
                    f0dde0(CTXA_ 0x24, &g1a912, g1bfa4);
                    f0dde0(CTXA_ 0x76, &g1a912, g1bfa4);
                    f0dde0(CTXA_ 0x14, &g1a912, g1bfa4);
                } else if (bl != 0 && (bl <= 3 || bl == 0xd || bl == 0x1c || bl == 0x16 || bl == 0xb)) {
                    f0dde0(CTXA_ 0x18, &g1a912, g1bfa4);
                } else {
                    f0dde0(CTXA_ 0x14, &g1a912, g1bfa4);
                }
                break;
            case 1:
                f0dde0(CTXA_ 0x49, &g1a912, g1bfa4);
                f0dde0(CTXA_ 0x29, &g1a912, g1bfa4);
                f0dde0(CTXA_ 0x76, &g1a912, g1bfa4);
                f0dde0(CTXA_ 0x10, &g1a912, g1bfa4);
                break;
            case 2:
                if (bl != 0x11) {
                    if (g192dc && ecx[-2] == 0x23) ecx[-2] = 0x24;
                    f0dde0(CTXA_ 0x49, &g1a912, g1bfa4);
                    f0dde0(CTXA_ 0x11, &g1a912, g1bfa4);
                } else {
                    f0dde0(CTXA_ 0x49, &g1a912, g1bfa4);
                }
                f0dde0(CTXA_ 0x23, &g1a912, g1bfa4);
                f0dde0(CTXA_ 0x76, &g1a912, g1bfa4);
                break;
            case 3:
            case 4:
                f0dde0(CTXA_ 0x49, &g1a912, g1bfa4);
                if (bl <= 0xd && ((1L << bl) & 0x38c8L)) {
                    f0dde0(CTXA_ 0x29, &g1a912, g1bfa4);
                    f0dde0(CTXA_ 0x76, &g1a912, g1bfa4);
                    f0dde0(CTXA_ 6, &g1a912, g1bfa4);
                } else if (bl > 0x1c) {
                    f0dde0(CTXA_ 6, &g1a912, g1bfa4);
                } else if (bl >= 0x16 || bl == 1 || bl == 2) {
                    f0dde0(CTXA_ 0xd, &g1a912, g1bfa4);
                } else {
                    f0dde0(CTXA_ 6, &g1a912, g1bfa4);
                }
                break;
            default:
                break;
            }
        }
        g19a82 = (u8)(g19a82 << 1);
        si++;
    } while (g19a82 != 0);
}

/* Copy the word token's letters into buf as "_letters" (apostrophe -> 0x60),
   counting vowel letters in g1a6ac; returns the end of buf. */
/*@0f5c0*/ u8 *f0f5c0(CTX_ u8 *tok, u8 *buf)
{
    u8 *eax = buf + 1, *edi = tok + 1;
    g1a6ac = 0;
    buf[0] = 0x5f;
    while (*edi) {
        u8 c = *edi;
        if (c == 0x27) {
            *eax = 0x60;
        } else {
            if (c == 0x61 || c == 0x65 || c == 0x69 || c == 0x6f || c == 0x75 || c == 0x79) g1a6ac++;
            *eax = c;
        }
        eax++;
        edi++;
    }
    tok[1] = tok[0];
    return eax;
}

/* Restore a final 'e' or undouble a consonant before a stripped suffix;
   returns the new last letter (0 if the stem is not acceptable). */
/*@0f6a0*/ u8 *f0f6a0(CTX_ u8 *s)
{
    u8 al = 0;
    u8 *edi = s - 1;
    u8 cl = *s, dl = *edi;
    if (dl == cl && (t21120[dl] & 8)) return edi;
    switch (cl) {
    case 0x61: case 0x65: case 0x6f: case 0x78: case 0x79:
        break;
    case 0x62:
        switch (dl) {
        case 0x61: case 0x65: case 0x69: case 0x6f: case 0x75: case 0x79:
            al = 1;
            break;
        case 0x6c: case 0x6d: case 0x72:
            break;
        default:
            return 0;
        }
        break;
    case 0x63: case 0x75: case 0x76:
        al = 1;
        break;
    case 0x67:
        if (dl != 0x6e) al = 1;
        else if (edi[-1] != 0x69 && edi[-1] != 0x6f) al = 1;
        break;
    case 0x68:
        if (dl == 0x74) al = 1;
        break;
    case 0x69:
        *s = 0x79;
        break;
    case 0x6c:
        switch (dl) {
        case 0x61: case 0x65:
            if (g1a6ac < 3) al = 1;
            break;
        case 0x62: case 0x63: case 0x64: case 0x66: case 0x67: case 0x68: case 0x6a: case 0x6b:
        case 0x6d: case 0x6e: case 0x70: case 0x71: case 0x73: case 0x74: case 0x76: case 0x78: case 0x7a:
            return 0;
        default:
            al = f0fa20(edi);
            break;
        }
        break;
    case 0x72:
        if (t21120[dl] & 4) return 0;
        if (g1a6ac <= 2) {
            al = 1;
        } else if (dl == 0x61) {
            u8 c = edi[-1];
            edi--;
            if (c == 0x70 || (c == 0x6c && edi[-1] == 0x63)) al = 1;
            else al = 0;
        } else if (dl == 0x65 || dl == 0x6f) {
            al = 0;
        } else {
            al = f0fa20(edi);
        }
        break;
    case 0x73:
        if (dl == 0x73) break;
        if (dl != 0x75) {
            al = 1;
            break;
        }
        if (edi[-1] == 0x6f) return 0;
        al = 1;
        break;
    case 0x74:
        if (dl == 0x61) {
            if (edi[-1] != 0x6f && edi[-1] != 0x65) al = 1;
        } else if (dl == 0x65) {
            if (g1a6ac < 3) al = 1;
        } else if (dl == 0x69) {
            if (g1a6ac < 3) {
                al = 1;
            } else {
                u8 c = edi[-1];
                edi--;
                if (c == 0x76 || (c == 0x72 && edi[-1] == 0x77)) al = 1;
            }
        } else {
            al = f0fa20(edi);
        }
        break;
    case 0x77:
        if (t21120[dl] & 4) return 0;
        break;
    case 0x7a:
        if (t21120[dl] & 1) al = 1;
        break;
    default:
        if (!f0fa20(edi)) return s;
        al = 1;
        if (g1a6ac <= 2) break;
        switch (*s) {
        case 0x6d:
            if (*edi == 0x6f && edi[-1] != 0x63) al = 0;
            break;
        case 0x6e:
            switch (*edi) {
            case 0x61: case 0x6f:
                al = 0;
                break;
            case 0x65:
                edi--;
                if (*edi != 0x76 || !(t21120[edi[-1]] & 4)) al = 0;
                break;
            default:
                break;
            }
            break;
        case 0x70:
            if (*edi == 0x69 || *edi == 0x6f) al = 0;
            break;
        default:
            break;
        }
        break;
    }
    if (al) {
        s[1] = 0x65;
        s++;
    }
    return s;
}

/*@0fa20*/ u8 f0fa20(const u8 *p)
{
    u8 f = t21120[*p], dl, c;
    if (f & 4) return 0;
    if (!(f & 1)) return 1;
    dl = p[-1];
    if (!(t21120[dl] & 1)) return 1;
    if (dl != 0x75) return 0;
    c = p[-2];
    return (u8)(c == 0x71 || c == 0x67);
}

/* Letter-to-sound for the whole word in g1a920. */
/*@0fa60*/ void f0fa60(CTX)
{
    u8 al;
    g1b6ec = 1;
    al = g1a920[1];
    if (al == 0x5f) return;
    while (al) {
        if (al == 0x60) g1b6ec++;
        else f0d4a0(CTXA);
        al = g1a920[g1b6ec];
        if (al == 0x5f) break;
    }
}

/*@0faa0*/ u8 f0faa0(const u8 *p)
{
    return (u8)(*p == 0x54);
}

/*@0fab0*/ const u8 *f0fab0(const u8 *p, s16 v)
{
    u8 cl = (u8)((v & 0xf8) >> 3);
    while (*p) {
        if (p[0] == 0x41 && p[1] == cl) return p + 3;
        p += 3;
    }
    return 0;
}

/*@0fae0*/ u8 f0fae0(u8 *a, u8 *b, u8 *out)
{
    if (a == b) return 0;
    if (f0dc10(a, b, out)) return 1;
    *out = 0;
    return 0;
}

/* Interpret morph operations (3 bytes each) on the word token. */
/*@0fb10*/ void f0fb10(CTX_ const u8 *rule, u8 *tok, u8 flag)
{
    s16 cnt = 0, cx = 0;
    s16 pos[0x78];
    const u8 *edi;
    if ((u8)g1a912 != 0) {
        s32 lim = (u8)g1a912;
        do {
            u8 dl = tok[cx + 2];
            u8 f = t21648[dl];
            if (f & 0x80) {
                pos[cnt++] = cx;
                cx = w16(cx + 4);
            } else if (f & 1) {
                pos[cnt++] = cx;
                cx++;
            } else if (dl == 0x4c || dl == 0x49) {
                cx = w16(cx + 4);
            } else {
                cx++;
            }
        } while (cx < lim);
    }
    pos[cnt] = cx;
    tok[cx + 2] = 0;
    edi = rule;
    for (;;) {
        u8 op = *edi++;
        switch (op) {
        case 0x43: {    /* 'C' change nucleus n+1 back */
            u8 r, *q;
            cnt = f0ff70((s16)(edi[0] + 1), pos, cnt, tok);
            q = tok + 2 + pos[cnt];
            r = f129a0(*q, edi[1]);
            *q = r;
            if (r == 0xff) *q = 0;
            edi += 2;
            break;
        }
        case 0x46:      /* 'F' */
            tok[1] = edi[0];
            edi += 2;
            break;
        case 0x50: {    /* 'P' insert phoneme */
            u8 al;
            s16 bx, dx;
            cnt = w16(cnt - edi[0]);
            al = f12990(edi[1]);
            bx = pos[cnt];
            dx = (u8)g1a912;
            if ((t21648[al] & 0x80) || al == 0x4c || al == 0x49) {
                while (dx >= bx) {
                    tok[dx + 6] = tok[dx + 2];
                    dx--;
                }
                tok[bx + 2] = al;
                tok[bx + 3] = 0;
                tok[bx + 4] = 0;
                tok[bx + 5] = 0;
                g1a912 = w16(g1a912 + 4);
            } else {
                while (dx >= bx) {
                    tok[dx + 3] = tok[dx + 2];
                    dx--;
                }
                tok[bx + 2] = al;
                g1a912++;
            }
            edi += 2;
            break;
        }
        case 0x53: {    /* 'S' stress */
            u8 cl = edi[1];
            cnt = f0ff20(edi[0], pos, cnt, tok);
            if (cl == 0) cl = 0x36;
            else if (cl == 1) cl = 0x35;
            else if (cl == 2) cl = 0x33;
            if (cl == 0x36) {
                if (!flag) {
                    g1b432 = 1;
                } else if (g1b432) {
                    s16 k;
                    for (k = 0; (s32)(u8)g1a912 > k; k++)
                        if (tok[2 + k] == 0x36) tok[2 + k] = 0;
                    g1b432 = 0;
                }
            } else if (cl == 0x35) {
                if (!flag) {
                    g1c037 = 1;
                } else if (g1c037) {
                    s16 k;
                    for (k = 0; (s32)(u8)g1a912 > k; k++)
                        if (tok[2 + k] == 0x35) tok[2 + k] = 0;
                    g1c037 = 0;
                }
            }
            tok[3 + pos[cnt]] = cl;
            edi += 2;
            break;
        }
        case 0x54:      /* 'T' clear */
            g1a912 = 0;
            tok[2] = 0;
            edi += 2;
            break;
        case 0x56: {    /* 'V' change vowel n+1 back */
            u8 r, *q;
            cnt = f0ff20((s16)(edi[0] + 1), pos, cnt, tok);
            q = tok + 2 + pos[cnt];
            r = f129a0(*q, edi[1]);
            *q = r;
            if (r == 0xff) {
                q[0] = q[1] = q[2] = q[3] = 0;
            }
            edi += 2;
            break;
        }
        case 0x58:      /* 'X' append phoneme */
            f0dde0(CTXA_ edi[0], &g1a912, g1bfa4);
            edi += 2;
            break;
        default:
            return;
        }
    }
}

/* Index of the n-th vowel (flag 0x80) going back from start. */
/*@0ff20*/ s16 f0ff20(s16 n, const s16 *pos, s16 start, const u8 *tok)
{
    s16 ax = start;
    if (n <= 0) return ax;
    do {
        ax--;
        if (t21648[tok[2 + pos[ax]]] & 0x80) n--;
    } while (n > 0);
    return ax;
}

/* Index of the n-th nucleus (flag 1) going back from start. */
/*@0ff70*/ s16 f0ff70(s16 n, const s16 *pos, s16 start, const u8 *tok)
{
    s16 ax = start;
    if (n <= 0) return start;
    do {
        ax--;
        if (t21648[tok[2 + pos[ax]]] & 1) n--;
    } while (n > 0);
    return ax;
}

/* ---------------------------------------------------------------- */
/* compressed stem dictionary                                        */

/* One table per key class (bst_dict*.c, named by original address): the
   class's front-coded entries, then its index at the given offset. */
static const struct {
    const u8 *tab;
    u16 idx;
} dict_cls[15] = {
    {t37728, 0xbba8}, {t43570, 0x4570}, {t47be8, 0x4d88}, {t4ca90, 0x3600},
    {t50160, 0x5a40}, {t55cf8, 0x77a8}, {t5d668, 0x3c40}, {t61398, 0x4730},
    {t65bd8, 0x3bf8}, {t698b0, 0x4758}, {t6e108, 0x63f8}, {t74678, 0x8348},
    {t7cbc0, 0x8c30}, {t85a08, 0x3078}, {t88b40, 0x9fe0}
};

/* Look up the word a..b; on success writes its morph operations to out. */
/*@120e0*/ u8 f120e0(u8 *a, u8 *b, u8 *out)
{
    u8 w[0x20], key[0x60];
    u8 dl = 0;
    const u8 *idx, *data, *p;
    s16 st, r;
    u16 lo, hi, mid, n;
    if (b >= a) {
        do {
            w[dl++] = *a++;
        } while (b >= a);
    }
    w[dl] = 0;
    f0dc30(w, key);
    if (key[1] < 1 || key[1] > 15) return 0;
    data = dict_cls[key[1] - 1].tab;
    idx = data + dict_cls[key[1] - 1].idx;
    n = RD16(idx);
    if (n < 2) return 0;
    lo = 1;
    hi = (u16)(n - 1);
    do {
        mid = (u16)(((u32)hi + lo) >> 1);
        p = data + RD16(idx + mid * 2);
        st = 0;
        r = f123b0(key, p, &st);
        if (r == 0) goto found;
        if (r > 0) lo = (u16)(mid + 1);
        else hi = (u16)(mid - 1);
    } while (hi >= lo);
    if (r < 0) {
        if (mid == 1) return 0;
        mid--;
    }
    {
        const u8 *e = idx + mid * 2;
        const u8 *end;
        p = data + RD16(e);
        end = data + RD16(e + 2);
        st = 0;
        do {
            r = f123b0(key, p, &st);
            if (r <= 0) break;
            p += r;
        } while (end > p);
        if (r != 0) return 0;
    }
found:
    f12500(st, p, out);
    return 1;
}

/*@12380*/ u8 f12380(const u8 *p, s16 i)
{
    if (i & 1) return (u8)(p[i >> 1] & 0xf);
    return (u8)(p[i >> 1] >> 4);
}

/* Compare key with the front-coded entry at p; *st carries the common
   prefix length.  Returns 0 on match, -1 if key sorts before, else the
   entry length. */
/*@123b0*/ s16 f123b0(const u8 *key, const u8 *p, s16 *st)
{
    s16 di = 1, len, bx;
    const u8 *edx = p;
    u8 al = p[0], bl;
    if ((al & 0xf0) == 0xf0) {
        di = 2;
        if (al == 0xff) {
            di = 3;
            edx = p + 1;
            len = (s16)((p[1] >> 4) + 0x20);
        } else {
            len = (s16)((al & 0xf) + 0x11);
            edx = p + 1;
        }
    } else {
        len = (s16)((al >> 4) + 2);
    }
    if (di & 1) {
        al = (u8)(*edx & 0xf);
        di++;
        if (al == 0xf) {
            di++;
            bx = (s16)((edx[1] >> 4) + 0xf);
        } else {
            bx = al;
        }
    } else {
        bl = *edx;
        di++;
        if ((bl & 0xf0) == 0xf0) {
            di++;
            bx = (s16)((bl & 0xf) + 0xf);
        } else {
            bx = (s16)(bl >> 4);
        }
    }
    if (bx < *st) return -1;
    if (bx > *st) return len;
    bl = (u8)(bx + 1);
    if (key[0] >= bl) {
        do {
            al = f12380(p, di);
            di++;
            if (key[bl] != al) break;
            bl++;
        } while (key[0] >= bl);
    } else {
        al = (u8)len;
    }
    *st = (s16)(bl - 1);
    if ((s32)key[0] - (s32)bl == -1) {
        *st = di;
        return 0;
    }
    if (key[bl] > al) return len;
    return -1;
}

/* Decode the morph operations of the matched entry into out. */
/*@12500*/ void f12500(s16 st, const u8 *p, u8 *out)
{
    u8 b0 = p[0];
    s16 len;
    const u8 *edi, *end;
    if ((b0 & 0xf0) == 0xf0) {
        if (b0 == 0xff) len = (s16)((p[1] >> 4) + 0x1f);
        else len = (s16)((b0 & 0xf) + 0x11);
    } else {
        len = (s16)((b0 >> 4) + 2);
    }
    edi = p + (st >> 1);
    if (st & 1) {
        u8 al = (u8)(*edi & 0xf);
        if (al != 0xf) f125b0(al, edi[1], &out);
        edi++;
    }
    end = p + len;
    while (edi < end) edi += f125b0(edi[0], edi[1], &out);
    *out = 0;
}

/*@125b0*/ s16 f125b0(u8 a, u8 b, u8 **outp)
{
    s16 cx;
    if (T92E14 >= a) {
        f12650((u16)t92d68[a], outp);
        return 1;
    }
    cx = (s16)(a - (T92E14 + 1));
    if (T92F50 >= cx) {
        u16 si = (u16)T92E18[cx];
        f127b0((u8)si, outp);
        f127b0((u8)(si >> 8), outp);
        return 1;
    }
    f12650((u16)((a << 8) | b), outp);
    return 2;
}

static void put3(u8 **outp, u8 a, u8 b, u8 c)
{
    u8 *o = *outp;
    o[0] = a;
    o[1] = b;
    o[2] = c;
    *outp = o + 3;
}

/*@12650*/ void f12650(u16 v, u8 **outp)
{
    switch (v & 0xe00) {
    case 0x000: put3(outp, 0x54, 0, 0); break;
    case 0x200: put3(outp, 0x58, (u8)v, 0); break;
    case 0x400: put3(outp, 0x41, (u8)v, 0); break;
    case 0x600: put3(outp, 0x53, (u8)(v & 0xf), (u8)((v >> 4) & 3)); break;
    case 0x800: put3(outp, 0x56, (u8)(v & 0xf), (u8)((v >> 4) & 0xf)); break;
    case 0xa00: put3(outp, 0x43, (u8)(v & 0xf), (u8)((v >> 4) & 0xf)); break;
    default: put3(outp, 0x50, (u8)(v & 0xf), (u8)((v >> 4) & 0x3f)); break;
    }
}

/*@127b0*/ void f127b0(u8 c, u8 **outp)
{
    switch (c & 0xe0) {
    case 0x00: put3(outp, 0x54, 0, 0); break;
    case 0x40: put3(outp, 0x41, (u8)(c & 0x1f), 0); break;
    case 0x60: put3(outp, 0x53, (u8)(c & 3), (u8)((c & 0x1c) >> 2)); break;
    case 0x80: put3(outp, 0x56, (u8)(c & 3), (u8)((c & 0x1c) >> 2)); break;
    case 0xa0: put3(outp, 0x43, (u8)(c & 3), (u8)((c & 0x1c) >> 2)); break;
    case 0xc0: put3(outp, 0x50, (u8)(c & 3), (u8)((c & 0x1c) >> 2)); break;
    default: break;
    }
}

/*@12990*/ u8 f12990(u8 c)
{
    return t37638[c];
}

/*@129a0*/ u8 f129a0(u8 c, u8 i)
{
    return t37668[c][i];
}

/* Phoneme number of a name (1..0x7c), 0 if unknown. */
/*@13d10*/ u8 f13d10(const u8 *name)
{
    s16 i;
    if (!name[0]) return 0;
    for (i = 1; i <= 0x7c; i++) {
        const u8 *a = t21450[i], *b = name;
        while (*a == *b && *a) {
            a++;
            b++;
        }
        if (*a == *b) return (u8)i;
    }
    return 0;
}
