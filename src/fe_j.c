/*
 * fe_j.c - phoneme record buffer g1e3bd (g1e3c0 = g1e3bd + 3): appending
 * front-end items, boundary records, and scanning helpers.
 * Original: 0x10011390-0x100120d0.
 */
#include "bst_fe.h"

#define PH(i) (g1e3bd[3 + (s32)(i)])
#define PH_END (g1e3bd + 0x194)    /* 0x1001e551 */

static void put_slashes(CTX_ s16 n)
{
    while (n--) *++g19a74 = 0x2f;
}

/*@11390*/ u8 f11390(CTX_ const u8 *tok)
{
    u8 loc[6];
    s16 cnt = 0x63;
    const u8 *src = 0;
    if (tok[0] == 0x7e) {
        switch (RD16(tok + 2)) {
        case 0xa:
            g1bfc0 = 2; PH(8) = 4; cnt = 1; src = t20f80 + 0x10;
            break;
        case 0xb:
            g1bfc0 = 1; PH(8) = 3; cnt = 0; src = t20f80 + 8;
            break;
        case 0xc:
            g1bfc0 = 2; PH(8) = 1; cnt = 7; src = t20f80 + 0x10;
            break;
        case 0xd:
            g1bfc0 = 3; PH(8) = 5; cnt = 1; src = t20f80 + 8;
            break;
        case 0xe:
            PH(8) = 3; cnt = 1; g1bfc0 = 1; src = t20f80 + 0x10;
            break;
        case 0xf: case 0x10: case 0x11: case 0x12: case 0x13:
        case 0x14: case 0x15: case 0x16: case 0x17:
            PH(8) = (u8)(RD16(tok + 2) - 0xe);
            g1bfc0 = 0;
            f11cb0(tok[4], &cnt, loc);
            break;
        case 0x18:
            if (g1bff2 || (g1b46d & 2)) return 1;
            /* fall through */
        case 0x1c:
            if (g19a5e & 1) g19a5e |= 4;
            else g19a5e = 1;
            return 1;
        case 0x19:
            return 1;
        case 0x1b:
            if (g19a5e & 2) g19a5e |= 4;
            else g19a5e = 2;
            return 1;
        case 0x1d: g19a5e = 0x12; break;
        case 0x1e: g19a5e = 0x22; break;
        case 0x1f: g19a5e = 0x82; break;
        case 0x20:
            PH(9) = (u8)(tok[4] | 0x80);
            return 1;
        default:
            break;
        }
        if (src) memmove_(loc, src, 6);
        if (cnt != 0x63) {
            loc[3] = 0x7e;
            put_slashes(CTXA_ cnt);
            f11ab0(CTXA_ loc);
            return 1;
        }
    }
    if (!g1e3b0) f11c40(CTXA_ t20f80, &g1e3b0);
    if ((g19a74 - g1e3bd) + 0x2b >= 0x194) {
        u8 bar = 0x7c;
        f118f0(CTXA_ &bar);
        return 0;
    }
    *++g19a74 = 0x7c;
    *++g19a74 = tok[0];
    *++g19a74 = tok[3];
    *++g19a74 = tok[2];
    *++g19a74 = tok[5];
    *++g19a74 = tok[4];
    *++g19a74 = 0x7c;
    return 1;
}

/*@117e0*/ u8 f117e0(CTX_ u8 *tok)
{
    u8 *p, *end;
    if (!g1e3b0) f11c40(CTXA_ t20f80, &g1e3b0);
    if ((g19a74 - g1e3bd) + w16(tok[0] + 0x25) >= 0x194) {
        u8 bar = 0x7c;
        f118f0(CTXA_ &bar);
        return 0;
    }
    p = tok + 2;
    end = p + tok[0];
    f0ffc0(CTXA_ p, end);
    if (g19a5e & 2) {
        if (g19a5e & 4) *++g19a74 = 0x52;
    } else if (g19a5e & 1) {
        *++g19a74 = 0x51;
        if (g19a5e & 4) *++g19a74 = 0x4f;
    }
    for (; p < end; p++) {
        if ((g19a5e & 2) && (*p == 0x4f || *p == 0x50 || *p == 0x51)) continue;
        *++g19a74 = *p;
    }
    g19a5e = 0;
    g1e3b0 = 0;
    return 1;
}

/*@118f0*/ void f118f0(CTX_ u8 *tok)
{
    u8 loc[6];
    s16 cnt;
    const u8 *src = t20f80 + 0x10;
    switch (tok[0]) {
    case 0x2a: cnt = 0; src = t20f80 + 8; g1bfc0 = 3; PH(8) = 5; break;
    case 0x2c: g1bfc0 = 1; cnt = 3; PH(8) = 3; break;
    case 0x2e: g1bfc0 = 2; PH(8) = 4; cnt = 7; break;
    case 0x3f: g1bfc0 = 2; PH(8) = 1; cnt = 7; break;
    case 0x40: g1bfc0 = 2; PH(8) = 3; cnt = 7; break;
    case 0x5d: PH(8) = 3; cnt = 1; g1bfc0 = 1; break;
    case 0x7b: g1bfc0 = 5; PH(8) = 4; PH(9) = 0x48; cnt = 7; break;
    case 0x7c: cnt = 1; src = t20f80 + 8; g1bfc0 = 3; PH(8) = 5; break;
    case 0x7d: g1bfc0 = 2; PH(8) = 4; cnt = 1; break;
    default: return;
    }
    memmove_(loc, src, 6);
    loc[3] = tok[0];
    put_slashes(CTXA_ cnt);
    f11ab0(CTXA_ loc);
}

/*@11ab0*/ void f11ab0(CTX_ u8 *tok)
{
    if (g1e3b0 == g1e3bd + 3) {
        if (tok[3]) goto add;
        if (tok[0] < 0x4d) return;
        g19a74 = g1e3b0 - 1;
        if (tok[1] && !tok[2]) {
            tok[2] = tok[1];
            tok[1] = 0;
        }
    }
    if (!tok[3]) {
        if (tok[0] == 0x4e) g1bfc0 = 2;
        if (tok[0] == 0x4d) g1bfc0 = 1;
    }
add:
    f11c40(CTXA_ tok, &g1e3b0);
    if (tok[0] != 0x4e && tok[0] != 0x4d) return;
    if (g1e3b0 == g1e3bd + 3) return;
    if (g1bfc0 == 0) g1b674 = 3;
    if (g1bfc0 != 3) {
        if (g1b674 == 6) g1b674 = (u8)(g1bfc0 == 1 ? 5 : 7);
        else if (g1bfc0 == 5) g1b674 = 6;
        else if (g1b674 == 1 || g1b674 == 5 || g1b674 == 2) g1b674 = (u8)(g1bfc0 == 2 ? 3 : 2);
        else g1b674 = (u8)(g1bfc0 == 2 ? 4 : 1);
    }
    if (PH(6) == 0x49) PH(10) = g1b674;
    g1e3b0[4] = 0;
    *++g19a74 = 0x5c;
    g1a8b8 = w16((g19a74 - (g1e3bd + 3)) + 1);
    g1b69c = g1a8b8;
    if (!tok[2]) tok[2] = tok[1];
    tok[1] = 0;
    memmove_(g1c028, tok, 6);
}

/*@11cb0*/ void f11cb0(u8 v, s16 *cnt, u8 *tok)
{
    switch (v) {
    case 0x30: *cnt = 0; memmove_(tok, t20f80 + 8, 6); break;
    case 0x31: *cnt = 0; memmove_(tok, t20f80 + 0x10, 6); break;
    case 0x32: *cnt = 1; memmove_(tok, t20f80 + 0x10, 6); break;
    case 0x33: *cnt = 3; memmove_(tok, t20f80 + 0x10, 6); break;
    case 0x34:
    case 0x35: *cnt = 7; memmove_(tok, t20f80 + 0x10, 6); break;
    default: break;
    }
}

/* Previous syllable nucleus (flag 1) before pos, stopping at a clause
   boundary. */
/*@11dc0*/ void f11dc0(CTX_ s16 pos, struct item *o)
{
    u8 c;
    for (;;) {
        pos--;
        c = PH(pos);
        if (!c) continue;
        if (t216c8[c] & 1) {
            o->pos = pos;
            o->c = c;
            return;
        }
        if (c == 0x7c) {
            pos = w16(pos - 6);
            continue;
        }
        if (pos <= 0 || c == 0x4d || c == 0x4e) break;
    }
    o->pos = 0;
    o->c = 0;
}

/*@11e20*/ void f11e20(CTX_ s16 pos, struct item *o)
{
    u8 c;
    for (;;) {
        pos++;
        c = PH(pos);
        if (!c) continue;
        if (t216c8[c] & 1) {
            o->pos = pos;
            o->c = c;
            return;
        }
        if (c == 0x7c) {
            pos = w16(pos + 6);
            continue;
        }
        if ((s32)g1b69c - 1 <= (s32)pos || c == 0x4d || c == 0x4e) break;
    }
    o->pos = 0;
    o->c = 0;
}

/*@11e90*/ void f11e90(CTX_ s16 pos, struct item *o)
{
    struct item it;
    it.pos = pos;
    do {
        f11e20(CTXA_ it.pos, &it);
    } while (!(t21648[it.c] & 0x80) && it.c != 0);
    o->pos = it.pos;
    o->c = it.c;
}

/* Next stress digit after pos (returned as 0..9 in o->c). */
/*@11ef0*/ void f11ef0(CTX_ s16 pos, struct item *o)
{
    u8 c;
    for (;;) {
        pos++;
        c = PH(pos);
        if (!c) continue;
        if (t216c8[c] & 2) {
            o->pos = pos;
            o->c = (u8)(c - 0x30);
            return;
        }
        if (c == 0x7c) {
            pos = w16(pos + 6);
            continue;
        }
        if (!((s32)g1b69c - 1 > (s32)pos)) break;
    }
    o->pos = 0;
    o->c = 0;
}

/*@11f50*/ void f11f50(CTX_ s16 pos, struct item *o)
{
    u8 c;
    for (;;) {
        pos++;
        c = PH(pos);
        if (!c) continue;
        if (t216c8[c] & 8) {
            o->pos = pos;
            o->c = c;
            return;
        }
        if (c == 0x7c) {
            pos = w16(pos + 6);
            continue;
        }
        if (pos >= g1b69c) break;
    }
    o->pos = 0;
    o->c = 0;
}

/*@11fb0*/ void f11fb0(CTX_ s16 pos, struct item *o)
{
    u8 c;
    for (;;) {
        pos--;
        c = PH(pos);
        if (!c) continue;
        if (t216c8[c] & 8) {
            o->pos = pos;
            o->c = c;
            return;
        }
        if (c == 0x7c) {
            pos = w16(pos - 6);
            continue;
        }
        if (pos < 0) break;
    }
    o->pos = 0;
    o->c = 0;
}

/* Is the nucleus at pos the first one of its word? */
/*@12010*/ u8 f12010(CTX_ s16 pos)
{
    u8 c, f;
    if (!(t216c8[PH(pos)] & 1)) return 0;
    for (;;) {
        pos--;
        if (pos == 0) return 1;
        c = PH(pos);
        if (!c) continue;
        if (c == 0x7c) {
            pos = w16(pos - 6);
            continue;
        }
        f = t216c8[c];
        if (f & 1) return 0;
        if (f & 8) return 1;
    }
}

/* Insert c at pos. */
/*@12070*/ void f12070(CTX_ u8 c, s16 pos)
{
    s16 si = g1b69c, ax = si;
    while (pos < ax) {
        PH(ax) = PH(ax - 1);
        ax--;
    }
    g1b69c = w16(si + 1);
    PH(pos) = c;
    if (pos <= g1a8b8) g1a8b8 = w16(g1a8b8 + 1);
    g1e3b0++;
}

/*@120d0*/ void f120d0(CTX_ s16 pos)
{
    PH(pos) = 0;
}
