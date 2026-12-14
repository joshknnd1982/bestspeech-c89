/*
 * fe_d.c - user (exception) dictionary lookup and entry conditions.
 * Original: 0x10001280, 0x100024f0, 0x10006360-0x10006b70.
 */
#include "bst_fe.h"

/* Walk the dictionary trie for the letters p..end.  Returns the entry
   offset (or 0) and sets *found if the word ends on an entry. */
/*@01280*/ s16 f01280(CTX_ const u8 *p, const u8 *end, const struct blk *b, u8 first, u8 *found)
{
    const u8 *nodes = b->p4, *aux = b->p8, *nd;
    s16 root = b->n_c;
    u16 maxn = b->n_e;
    *found = 0;
    while (p <= end) {
        u8 code = f0d050(*p);
        if (code == 0) return 0;
        if (first) {
            g1c444 = (u16)root;
            first = 0;
        } else {
            u16 w;
            nd = nodes + (u32)g1c444 * 4;
            w = RD16(nd);
            if (w & 0x8000u) g1c444 = RD16(aux + (s32)w16(w) * 4);
            else if (nd[2] & 0x80) g1c444 = w;
            else return 0;
        }
        g1c444 = (u16)(g1c444 + code);
        if (maxn < g1c444) return 0;
        if ((nodes[(u32)g1c444 * 4 + 2] & 0x7f) != code) return 0;
        p++;
    }
    nd = nodes + (u32)g1c444 * 4;
    if (nd[1] & 0x80) {
        *found = 1;
        return RDS16(aux + (s32)RDS16(nd) * 4 + 2);
    }
    *found = (u8)(nd[2] & 0x80);
    if (*found) return 0;
    return RDS16(nd);
}

#define ISWORDCH(c) ((CLS(c) & 0xc) || (c) == 0x27)

/* Find the longest dictionary entry matching the input at *pw and expand
   its phoneme string into out[0..0x40).  Returns 1 on a match. */
/*@024f0*/ u8 f024f0(CTX_ u8 **pw, u8 **ppos, struct blk **pb, u8 *out)
{
    u8 *lim = out + 0x40;
    u8 lc, ld = 0, le, lf = 1, found;
    u8 single[2];
    s16 l12 = 1, l14 = 0, l16 = 0, bx = 0, di;
    s32 state = 0;
    u8 *start, *saved = 0, *l24;
    s16 marks[11];
    const u8 *src;

    single[0] = 0x20;
    if ((*pb)->flag == 1) {
        u8 c = **pw;
        le = (u8)(ISWORDCH(c) ? 1 : 0);
    } else {
        le = 0;
    }
    start = *pw;
    l24 = *ppos;
    if (l24 < start) return 0;

    for (;;) {
        /* L2666 */
        if (le) {
            le = 0;
        } else {
            s16 r;
            r = f01280(CTXA_ state == 3 ? single : start, state == 3 ? single : g1b6e8, *pb, lf, &found);
            if (r) {
                l16 = r;
                l14 = bx;
                saved = g1b6e8;
            }
            if (!found) {
                if (!ld) goto finish;
                f03d70(CTXA_ 1);
                found = 0;
            }
            lf = 0;
            start = g1b6e8 + 1;
            f03ae0(CTXA);
        }
        /* L2602 */
        {
            u8 c = *g1b6e8;
            if (!crt_isctype(c, 8) && !(c == 0x7f && rec_byte(CTXA_ g1b400, 0) != 0x7e)) {
                if (c == 0x2e) { state = 1; continue; }
                if (c == 0x2d) { state = 2; continue; }
                state = 0;
                if (!ISWORDCH(c)) continue;
                for (;;) {
                    lc = 0;
                    for (;;) {
                        f03ae0(CTXA);
                        c = *g1b6e8;
                        if (c == 0x2e) {
                            if (lc) goto skipped;
                            lc = 1;
                            continue;
                        }
                        if (ISWORDCH(c)) {
                            if (!lc) continue;
                            break;
                        }
                        goto skipped;
                    }
                }
            skipped:
                f03d70(CTXA_ w16((s32)w8(lc) + 1));
                continue;
            }
        }
        /* L26f6: skip blanks and commands between words */
        lc = 0;
        di = -1;
        for (;;) {
            u8 c;
            if (*g1b6e8 == 0x7f) {
                if (bx < 10) marks[bx++] = l12;
            } else {
                di++;
            }
            f03ae0(CTXA);
            c = *g1b6e8;
            if (c == 0x0a) lc = 1;
            if (crt_isctype(c, 8)) continue;
            if (c == 0x7f && rec_byte(CTXA_ g1b400, 0) != 0x7e) continue;
            break;
        }
        f03d70(CTXA_ 1);
        if (state == 2 && lc) ld = 1;
        if (state == 1 && di > 1) {
            if (!lc) goto finish;
            if (!(CLS(*g1b6e8) & 0x20)) goto finish;
        }
        state = 3;
        l12++;
    }

finish:
    marks[bx] = 0;
    bx = 1;
    di = 0;
    if (l16 == 0) {
        f03d70(CTXA_ w16((s32)(g1b6e8 - l24)));
        *ppos = g1b6e8;
        return 0;
    }
    f03d70(CTXA_ w16((s32)(g1b6e8 - saved)));
    src = (*pb)->p10 + (u16)l16;
    g1e3a4 = out;
    g1e3a8 = out;
    for (;;) {
        u8 al = *src;
        if (al == 0x7f) {
            al = (u8)(src[1] + 0x7e);
            src++;
        }
        *g1e3a8 = al;
        al = (u8)(*g1e3a8 & 0x7f);
        if (al == 0x4c) {
            *g1e3a8 = al;
            if (marks[di] == bx) {
                do {
                    if (lim > g1e3a8) {
                        g1e3a8++;
                        *g1e3a8 = 0x7c;
                    }
                    di++;
                } while (marks[di] == bx);
            }
            bx++;
        }
        if (lim > g1e3a8) g1e3a8++;
        if (*src++ & 0x80) break;
    }
    g1e3a8--;
    *g1e3a8 &= 0x7f;
    if (marks[di] != 0) {
        for (;;) {
            s16 ax = di;
            di++;
            if (l14 <= ax) break;
            if (lim <= g1e3a8) break;
            g1e3a8++;
            *g1e3a8 = 0x7c;
            if (marks[di] == 0) break;
        }
    }
    *ppos = g1b6e8;
    return 1;
}

/* Try the user dictionary at the current word; evaluate entry conditions. */
/*@06360*/ u8 f06360(CTX_ u8 **pw, u8 **ppos, struct blk **pb, u8 *out)
{
    u8 *orig = *ppos, *word, *esi, *edi;
    u8 ok = 0;
    if (!*pb) return 0;
    if ((*pb)->flag == 1 && g1b410.n_e == 0) return 0;
    g1939e = 0;
    g1a6b4 = 0;
    word = *pw;
    if (*word == 0x7e) word++;
    if (!f024f0(CTXA_ pw, ppos, pb, out)) return 0;
    esi = g1e3a4;
    edi = g1e3a8;
    for (; esi <= edi; esi++) {
        ok = 1;
        if (*esi == 0xfd) {
            esi += 7;
            continue;
        }
        if (!f01870(*esi)) continue;
        g1e3a8 = esi - 1;
        do {
            u8 code = *esi++;
            ok = f064e0(CTXA_ code, word, *ppos);
            f03d70(CTXA_ g1939e);
            g1939e = 0;
        } while (esi <= edi && f01870(*esi) && ok);
        if (ok) break;
        while (esi <= edi && f01870(*esi)) esi++;
        g1e3a4 = esi;
        g1e3a8 = edi;
    }
    if (g1a6b4) {
        if (*ppos >= g1b6e8) f03ae0(CTXA);
        else (*ppos)++;
    }
    if (!ok) {
        f03d70(CTXA_ w16((s32)(g1b6e8 - orig)));
        *ppos = orig;
    }
    return ok;
}

/* Evaluate one entry condition code (0x5d..0x72). */
/*@064e0*/ u8 f064e0(CTX_ u8 code, u8 *a, u8 *b)
{
    if (g1c442) return 0;
    switch (code) {
    case 0x5d: return f066f0(a);
    case 0x5e: return f06710(CTXA_ b);
    case 0x5f: return f06830(CTXA_ b);
    case 0x60: return f06850(CTXA_ b);
    case 0x61: return f06890(CTXA_ a, b);
    case 0x62: return f069e0(CTXA_ b);
    case 0x63: return f06a40(a);
    case 0x64: return f06a60(CTXA_ b);
    case 0x65:
        if (g1e3b4 == 1) return 0;
        return f06a80(a, b);
    case 0x66: return (u8)(g1b630 == 2 && g1a8b4 == 5);
    case 0x67: {
        u8 cl = g1b630 == 2 ? g1a8b4 : g1b630;
        return (u8)(cl == 0xa || cl == 6 || cl == 9 || cl == 1);
    }
    case 0x68: return g1c450;
    case 0x69: return g19324;
    case 0x6a: return g1b620;
    case 0x6b: return g1bfa8;
    case 0x6c: return g1e551;
    case 0x6d: return g1b462;
    case 0x6e: return (u8)(g1b620 || g1bfa8 || g1e551 || g1b462);
    case 0x6f: return (u8)(g1e551 && f06ad0(CTXA_ b));
    case 0x70:
        return (u8)(g1b620 && g1b62c == 0x20 &&
                    ((g19304 >= 0x61 && g19304 <= 0x7a) || (g19304 >= 0x41 && g19304 <= 0x5a)));
    case 0x71: return g1b404;
    case 0x72: return g1c01b;
    default:
        f0bb90(0x64);
        return 0;
    }
}

/*@066f0*/ u8 f066f0(const u8 *a) { return (u8)((t2101f[*a + 1] & 0x20) ? 0 : 1); }

static int is_closer(s16 c)
{
    return c == 0x22 || c == 0xaf || c == 0x27 || c == 0x7d || c == 0x5d || c == 0x29;
}

/* Condition: word ends a sentence. */
/*@06710*/ u8 f06710(CTX_ u8 *b)
{
    s16 c = f06b30(CTXA_ &b), si;
    if (c == 0x2d) return 0;
    if (c != 0x2e) return 1;
    do {
        si = f06b30(CTXA_ &b);
    } while (is_closer(si));
    if (!f042f0(si)) return 1;
    if (si == 0x20) {
        c = f06b30(CTXA_ &b);
        if (c == 0x2e) {
            c = f06b30(CTXA_ &b);
            if (c == 0x20) {
                c = f06b30(CTXA_ &b);
                if (c == 0x2e) return 1;
            }
            g1a6b4 = 1;
            return 1;
        }
        if (c == 0x20) return 1;
        g1a6b4 = 1;
        return 1;
    }
    if (si == 0x0a) {
        c = f06b30(CTXA_ &b);
        if (crt_isctype(c & 0xff, 2)) g1a6b4 = 1;
    }
    return 1;
}

/*@06830*/ u8 f06830(CTX_ u8 *b) { return (u8)(f06b30(CTXA_ &b) == 0x2e); }

/*@06850*/ u8 f06850(CTX_ u8 *b)
{
    if (f06b30(CTXA_ &b) == 0x2e) {
        if (f042f0(f06b30(CTXA_ &b))) g1a6b4 = 1;
    }
    return 1;
}

/*@06890*/ u8 f06890(CTX_ u8 *a, u8 *b)
{
    s16 si;
    if (f06b30(CTXA_ &b) != 0x2e) return 0;
    b += 2;
    if (f07dd0(&a, &b)) goto yes;
    b -= 2;
    si = f06b30(CTXA_ &b);
    if (si == 0x2e) {
        if (f06b30(CTXA_ &b) != 0x2e) goto yes;
        return 0;
    }
    if (si == 0x20) {
        if (f06b30(CTXA_ &b) == 0x2e && f06b30(CTXA_ &b) == 0x20 && f06b30(CTXA_ &b) == 0x2e) return 0;
    }
    while (is_closer(si)) si = f06b30(CTXA_ &b);
    if (si == 0x2c || si == 0x3b || si == 0x3a || si == 0x2e || si == 0x21 || si == 0x3f) goto yes;
    f03d70(CTXA_ g1939e);
    g1939e = 0;
    f06710(CTXA_ b);
    return g1a6b4;
yes:
    g1a6b4 = 1;
    return 1;
}

/*@069e0*/ u8 f069e0(CTX_ u8 *b)
{
    u8 dot = 0;
    s16 c = f06b30(CTXA_ &b);
    if (c == 0x2e) {
        dot = 1;
        c = f06b30(CTXA_ &b);
    }
    if (c != 0x20) return 0;
    c = f06b30(CTXA_ &b);
    if (!(CLS(c) & 0x20)) return 0;
    g1a6b4 = dot;
    return 1;
}

/*@06a40*/ u8 f06a40(const u8 *a) { return (u8)((t2101f[*a + 1] & 0x20) >> 5); }

/*@06a60*/ u8 f06a60(CTX_ u8 *b)
{
    s16 c = f06b30(CTXA_ &b);
    return (u8)(CLS(c) & 2);
}

/*@06a80*/ u8 f06a80(const u8 *a, const u8 *b)
{
    for (; a <= b; a++) {
        if (!(t2101f[*a + 1] & 0x20) && f04320(*a)) return 0;
    }
    return 1;
}

/*@06ad0*/ u8 f06ad0(CTX_ u8 *b)
{
    u8 dot = 0;
    s16 c = f06b30(CTXA_ &b);
    if (c == 0x2e) {
        dot = 1;
        c = f06b30(CTXA_ &b);
    }
    if (c != 0x20) return 0;
    c = f06b30(CTXA_ &b);
    if (c == 0x43 || c == 0x44) return 0;
    g1a6b4 = dot;
    return 1;
}

/* Next character after *pp, reading more input when needed; skips command marks. */
/*@06b30*/ s16 f06b30(CTX_ u8 **pp)
{
    s16 c;
    do {
        if (*pp >= g1b6e8) {
            g1939e = w16(g1939e + 1);
            (*pp)++;
            c = f03ae0(CTXA);
        } else {
            (*pp)++;
            c = **pp;
        }
    } while (c == 0x7f);
    return c;
}
