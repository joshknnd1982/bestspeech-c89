/*
 * fe_h.c - user dictionary construction: insert a word and its phoneme
 * string into the double-array trie stored in g1c460 (4-byte nodes) with
 * auxiliary links allocated downward from its end and entry strings stored
 * in the g1a990 arena.
 * Original: 0x1000a460-0x1000aa60.
 */
#include "bst_fe.h"

#define NODE(i) (g1c460 + (s32)(i) * 4)
#define NODE_IDX(p) ((s16)(((p) - g1c460) >> 2))
#define AUX(i) (g1c460 + 8000 + (s32)(i) * 4)   /* aux entries below 0x1001e3a0 */
#define TOP_NODE() NODE((u16)g1b410.n_e)

/* The 32-bit address a pointer had in the original's memory (0 if it does
   not point into one of the arrays that can be referenced here). */
static u32 orig_addr(CTX_ const u8 *p)
{
    if (!p) return 0;
    if (p >= t308b0 && p < t308b0 + (0x37638 - 0x308b0)) return 0x100308b0UL + (u32)(p - t308b0);
    if (p >= g1a990 && p <= g1a990 + 0xa6a) return 0x1001a990UL + (u32)(p - g1a990);
    if (p >= g1c040 && p <= g1c040 + 0x400) return 0x1001c040UL + (u32)(p - g1c040);
    if (p >= g1e3bd && p <= g1e3bd + 0x2b3) return 0x1001e3bdUL + (u32)(p - g1e3bd);
    return 0;
}

/* Byte at p, where p may lie past the end of the node array: the slot
   search of the original reads on into the variables that follow it
   (0x1001e3a0...).  Their bytes are reproduced here; the input text pointer
   at 0x1001e3b8 depends on the caller and reads as 0. */
static u8 nb(CTX_ const u8 *p)
{
    u32 off, v;
    if (p < g1c460 + 8000) return *p;
    off = (u32)(p - (g1c460 + 8000));
    if (off < 4) return g1e3a0[off];
    if (off < 8) v = orig_addr(CTXA_ g1e3a4);
    else if (off < 0xc) v = orig_addr(CTXA_ g1e3a8);
    else if (off < 0x10) v = (u32)g1e3ac;
    else if (off < 0x14) v = orig_addr(CTXA_ g1e3b0);
    else if (off == 0x14) return g1e3b4;
    else if (off < 0x1c) return 0;
    else if (off == 0x1c) return g1e3bc;
    else if (off - 0x1d < 0x2b3) return g1e3bd[off - 0x1d];
    else return 0;
    return (u8)((v >> (8 * (off & 3))) & 0xff);
}

static void nb_set(CTX_ u8 *p, u8 v)
{
    if (p < g1c460 + 8000) *p = v;
    else if (p - (g1c460 + 8000) < 4) g1e3a0[p - (g1c460 + 8000)] = v;
}

/*@0a460*/ void f0a460(CTX_ u8 *word, u8 *wend, u8 *phon, s16 len)
{
    u8 *edx = NODE((u16)g1b410.n_c);
    u8 *esi = 0, *edi = word, *ebp;
    u8 first;
    if (g1c01d) {
        f0bb90(0xff);
        return;
    }
    if (wend >= word) {
        do {
            u8 bl = *edi, al;
            u16 cx;
            edx += bl * 4;
            al = nb(CTXA_ edx + 2);
            if ((al & 0x7f) != bl) break;
            if (TOP_NODE() < edx) break;
            cx = RD16(edx);
            esi = edx;
            if (cx & 0x8000u) {
                edx = NODE(RDS16(AUX(w16(cx))));
            } else {
                if (!(al & 0x80)) break;
                edx = NODE((s16)cx);
            }
            edi++;
        } while (wend >= edi);
    }
    if (edx > g1b6f4) {
        f0bb90(0xfa);
        g1c01d = 1;
        return;
    }
    first = (u8)(word == edi);
    if (wend <= edi && !(wend == edi && (nb(CTXA_ edx + 2) & 0x7f) != *edi)) {
        u16 ax;
        if (!esi) return;   /* empty word: the original dereferences NULL */
        ax = RD16(esi);
        if (ax & 0x8000u) {
            esi = AUX(w16(ax)) + 2;
        } else if (esi[2] & 0x80) {
            u8 *r = f0a9b0(CTXA_ esi, 0x80);
            if (!r) return;
            esi = r + 2;
        }
    } else {
        u8 cl = *edi;
        u8 al = nb(CTXA_ edx + 2);
        ebp = edx - cl * 4;
        if (al == cl) {
            esi = f0a9b0(CTXA_ edx, 0);
        } else if (al != 0) {
            esi = f0a730(CTXA_ ebp, cl, esi);
            if (first) {
                /* the original computes this even when esi is NULL */
                if (esi) g1b410.n_c = NODE_IDX(esi - cl * 4);
                else g1b410.n_c = (s16)w16(-(0x7118L + cl));
            }
        } else {
            nb_set(CTXA_ edx + 2, (u8)(cl | 0x80));
            esi = edx;
            if (TOP_NODE() < edx) g1b410.n_e = (u16)NODE_IDX(edx);
        }
        if (!esi) return;
        for (;;) {
            u8 c;
            edi++;
            if (wend < edi) {
                esi[2] &= 0x7f;
                break;
            }
            c = *edi;
            ebp = g1c460 + 4;
            while (g1b6f4 - c * 4 >= ebp) {
                if (ebp[c * 4 + 2] == 0 && f0a980(CTXA_ ebp)) {
                    WR16(esi, NODE_IDX(ebp));
                    ebp[c * 4 + 2] = (u8)(c | 0x80);
                    esi = ebp + c * 4;
                    if (TOP_NODE() < esi) g1b410.n_e = (u16)NODE_IDX(esi);
                    break;
                }
                ebp += 4;
            }
            if (!(g1b6f4 - c * 4 >= ebp)) {
                f0bb90(0xfb);
                g1c01d = 1;
                esi[2] = 0;
                return;
            }
        }
    }
    {
        u16 n = (u16)len;
        if (g1b6f0 + n > g1a990 + 0xa6a) {
            f0bb90(0xfc);
            g1c01d = 1;
            WR16(esi, 0);
            return;
        }
        WR16(esi, (s32)(g1b6f0 - g1a990));
        memmove_(g1b6f0, phon, n);
        g1b6f0 += n;
    }
}

/* Relocate the children of base so that code c fits; returns the new node
   for c (or 0 if the base did not move). */
/*@0a730*/ u8 *f0a730(CTX_ u8 *base, u8 c, u8 *parent)
{
    u8 buf[0x67][4];
    u16 cx, si, di = c, bp, bx;
    u8 room;
    u8 *eax, *edi;
    s32 k;
    si = di;
    buf[0][0] = buf[0][1] = buf[0][2] = buf[0][3] = 0;  /* never initialised in the original */
    for (cx = 1; cx <= 0x66; cx++) {
        u8 *e = base + cx * 4;
        if ((nb(CTXA_ e + 2) & 0x7f) == cx) {
            for (k = 0; k < 4; k++) buf[cx][k] = nb(CTXA_ e + k);
            nb_set(CTXA_ e + 2, 0);
            nb_set(CTXA_ e, 0);
            nb_set(CTXA_ e + 1, 0);
            if (si < cx) si = cx;
        } else {
            buf[cx][2] = 0;
            buf[cx][0] = 0;
            buf[cx][1] = 0;
            buf[cx][3] = 0;   /* uninitialised in the original */
        }
    }
    buf[di][2] = (u8)(c | 0x80);
    room = (u8)(NODE((s32)(u16)g1b410.n_e + si) <= g1b6f4);
    eax = (u8 *)0;
    if (f0aa30(CTXA_ base) > 7) goto no_slot;
    if (!room) goto fail;
    edi = TOP_NODE();
    if (edi >= g1b6f4 - si * 4) edi = g1b6f4 - si * 4;
    eax = g1c460 + 4;
    if (edi <= eax) goto no_slot;
    do {
        for (bp = 1; bp <= 0x66; bp++) {
            if (buf[bp][2] != 0 && nb(CTXA_ eax + bp * 4 + 2) != 0) break;
            if ((nb(CTXA_ eax + bp * 4 + 2) & 0x7f) == bp) break;
        }
        if (bp > 0x66) break;
        eax += 4;
    } while (edi > eax);
    if (edi > eax) goto place;
no_slot:
    if (room) {
        eax = TOP_NODE() + 4;
        for (k = 0; k < (s32)si; k++) {
            eax[k * 4 + 0] = buf[k][0];
            eax[k * 4 + 1] = buf[k][1];
            eax[k * 4 + 2] = buf[k][2];
            eax[k * 4 + 3] = buf[k][3];
        }
        goto link;
    }
fail:
    f0bb90(0xfd);
    g1c01d = 1;
    buf[di][2] = 0;
    eax = base;
place:
    for (bx = 1; bx <= si; bx++) {
        if (buf[bx][2] != 0) {
            eax[bx * 4 + 0] = buf[bx][0];
            eax[bx * 4 + 1] = buf[bx][1];
            eax[bx * 4 + 2] = buf[bx][2];
            eax[bx * 4 + 3] = buf[bx][3];
        }
    }
link:
    if (parent) {
        u16 pw = RD16(parent);
        if (pw & 0x8000u) WR16(AUX(w16(pw)), NODE_IDX(eax));
        else WR16(parent, NODE_IDX(eax));
    }
    if (TOP_NODE() < eax + si * 4) g1b410.n_e = (u16)(((eax - g1c460) + (s32)si * 4) >> 2);
    if (eax == base) return 0;
    return eax + di * 4;
}

/* No child slot of base is occupied by its own code? */
/*@0a980*/ u8 f0a980(CTX_ const u8 *base)
{
    s16 cx;
    for (cx = 1; cx <= 0x66; cx++) {
        if ((nb(CTXA_ base + cx * 4 + 2) & 0x7f) == cx) return 0;
    }
    return 1;
}

/* Allocate an auxiliary link entry for node; returns it. */
/*@0a9b0*/ u8 *f0a9b0(CTX_ u8 *node, s16 flag)
{
    u16 ax;
    if ((u16)((g1b6f4 - (s32)(u16)g1b410.n_e * 4) - g1c460) < 4) {
        f0bb90(0xfe);
        g1c01d = 1;
        return 0;
    }
    g1b6f4 -= 4;
    ax = RD16(node);
    if (flag == 0x80) WR16(g1b6f4, ax);
    else WR16(g1b6f4 + 2, ax);
    WR16(node, (s32)((g1b6f4 - (g1c460 + 8000)) / 4));
    return g1b6f4;
}

/* Number of child slots of base occupied by their own code. */
/*@0aa30*/ s16 f0aa30(CTX_ const u8 *base)
{
    s16 cx, n = 0;
    for (cx = 1; cx <= 0x66; cx++) {
        if ((nb(CTXA_ base + cx * 4 + 2) & 0x7f) == cx) n++;
    }
    return n;
}
