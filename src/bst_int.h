/*
 * bst_int.h - exact-width integer helpers for the BeSTspeech C89 port.
 *
 * The original engine was compiled for 32-bit x86 and relies on 8/16/32-bit
 * two's-complement wrap-around and arithmetic right shifts.  These helpers
 * reproduce those semantics using only operations whose results are fully
 * defined by C89, so the port behaves identically on any host with an
 * 8-bit char, at least 16-bit int and at least 32-bit long.
 */
#ifndef BST_INT_H
#define BST_INT_H

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned long  u32;
typedef long           s32;

#if defined(__GNUC__)
#define BST_HELPER static __attribute__((unused))
#else
#define BST_HELPER static
#endif

/* Reduce to the value range of a two's-complement integer of the given width. */
#define BST_M16 0xffffUL
#define BST_M32 0xffffffffUL

BST_HELPER s16 w16(s32 x)
{
    u32 u = (u32)x & BST_M16;
    return (s16)(u >= 0x8000UL ? (s32)u - 0x10000L : (s32)u);
}

BST_HELPER s8 w8(s32 x)
{
    u32 u = (u32)x & 0xffUL;
    return (s8)(u >= 0x80UL ? (s32)u - 0x100L : (s32)u);
}

BST_HELPER s32 w32u(u32 u)
{
    u &= BST_M32;
    return u >= 0x80000000UL ? -(s32)(BST_M32 - u) - 1 : (s32)u;
}

/* 32-bit wrapping arithmetic (x86 imul/add/sub on 32-bit registers). */
BST_HELPER s32 mul32(s32 a, s32 b) { return w32u((u32)a * (u32)b); }
BST_HELPER s32 add32(s32 a, s32 b) { return w32u((u32)a + (u32)b); }
BST_HELPER s32 sub32(s32 a, s32 b) { return w32u((u32)a - (u32)b); }

/* Arithmetic (flooring) right shift, as x86 SAR. */
BST_HELPER s32 sar32(s32 x, int n)
{
    return x >= 0 ? x >> n : -((-(x + 1)) >> n) - 1;
}

/* Truncating signed division, as x86 IDIV. */
BST_HELPER s32 idiv32(s32 a, s32 b)
{
    s32 q;
    int neg = (a < 0) != (b < 0);
    u32 ua = a < 0 ? (u32)(-(a + 1)) + 1 : (u32)a;
    u32 ub = b < 0 ? (u32)(-(b + 1)) + 1 : (u32)b;
    q = (s32)(ua / ub);
    return neg ? -q : q;
}

BST_HELPER s32 imod32(s32 a, s32 b)
{
    return a - idiv32(a, b) * b;
}

/* Little-endian accessors for byte-addressed records. */
#define RD16(p) ((u16)((p)[0] | ((u16)(p)[1] << 8)))
#define RDS16(p) ((s16)w16((s32)RD16(p)))
#define RD32(p) ((u32)(p)[0] | ((u32)(p)[1] << 8) | ((u32)(p)[2] << 16) | ((u32)(p)[3] << 24))
#define WR32(p, v) do { u32 wr32_v_ = (u32)(v); (p)[0] = (u8)(wr32_v_ & 0xff); (p)[1] = (u8)((wr32_v_ >> 8) & 0xff); (p)[2] = (u8)((wr32_v_ >> 16) & 0xff); (p)[3] = (u8)((wr32_v_ >> 24) & 0xff); } while (0)
#define WR16(p, v) do { u16 wr16_v_ = (u16)(v); (p)[0] = (u8)(wr16_v_ & 0xff); (p)[1] = (u8)(wr16_v_ >> 8); } while (0)

#endif
