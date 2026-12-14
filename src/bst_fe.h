/*
 * bst_fe.h - internal declarations for the BeSTspeech engine port.
 */
#ifndef BST_FE_H
#define BST_FE_H

#include "bst_int.h"

/* Engine context.  In the library every engine function receives the
   instance pointer S as its first parameter, and the state variables
   (gXXXXX, see bst_glob.h) are members of *S.  Verification builds
   (BST_HYBRID) link the functions into the original DLL, whose code calls
   them without that parameter and keeps the variables at fixed addresses,
   so there the context parameter disappears. */
#ifdef BST_HYBRID
#define CTX void
#define CTX_
#define CTXA
#define CTXA_
#define CTX_UNUSED ((void)0)
#else
struct bst_engine;
#define CTX struct bst_engine *S
#define CTX_ struct bst_engine *S,
#define CTXA S
#define CTXA_ S,
#define CTX_UNUSED ((void)S)
#endif

/* User-dictionary block header (0x1001b410 and blocks in g1c460). */
struct blk {
    u8 flag;          /* +0 */
    u8 pad[3];
    u8 *p4;           /* +4 */
    u8 *p8;           /* +8 */
    s16 n_c;          /* +0xc */
    u16 n_e;          /* +0xe */
    u8 *p10;          /* +0x10 */
};

/* 8-byte phoneme record (array at 0x100193b0, current one at 0x1001b428). */
struct rec8 {
    s16 f0, f2, f4, f6;
};

/* Tokenizer dispatch row (0x10021748, 12 bytes each in the original). */
struct disp {
    u8 state;
    u8 (*fn)(CTX_ s16 c);
    u8 next;
};

/* 6-byte pitch-contour record (0x1001b438, 0x1001b768). */
struct rec6 {
    u8 t;             /* +0 type */
    u8 v;             /* +1 value */
    s16 a;            /* +2 */
    s16 b;            /* +4 */
};

/* phoneme position (scanners in fe_j.c); 4 bytes in the original */
struct item {
    u8 c;
    s16 pos;
};

#include "bst_glob.h"
#include "bst_tables.h"
#include "bst_synth.h"
#include "bst.h"

#ifndef BST_HYBRID
#define BST_OUTBUF 0x2000       /* bytes; 0x1000 16-bit or 0x2000 8-bit samples */

/* One engine instance: everything the original kept in its data segment,
   plus the state of the audio output stage. */
struct bst_engine {
    struct bst_glob g;                  /* front-end and prosody state */
    const struct disp *disp_first[54];  /* tokenizer state table */
    struct synth_state syn;             /* LPC synthesiser */
    /* audio output stage (replaces the Win32 wave-out layer) */
    int inited;
    int busy;
    s16 bits;                           /* handle +0x10 */
    bst_audio_fn fn;
    bst_mark_fn mark;                   /* index callback (bst_speak_marked) */
    void *user;
    volatile int abort_req;             /* bst_abort, from any thread */
    u16 fill;                           /* bytes in buf */
    u8 buf[BST_OUTBUF];
};
void bst_glob_defaults(struct bst_engine *S);
#endif

extern const struct disp t_disp[111];   /* bst_disp.c */
extern const struct blk t_sysdict;      /* bst_data.c; never written */

/* character class table, valid for c = -1..255 */
#define CLS(c) (t2101f[(c) + 1])

/* variables stored after the phoneme buffer g1e3bd (original addresses
   0x1001e551..0x1001e66f; see globals_spec.py) */
#define g1e551 (g1e3bd[0x194])
#define g1e648 (g1e3bd[0x28b])
#define g1e649 (g1e3bd[0x28c])                  /* escape character */
#define g1e64f (g1e3bd + 0x292)                 /* digit buffer [0x1b] */
#define GET_g1e644() RDS16(g1e3bd + 0x287)      /* excitation class */
#define SET_g1e644(v) WR16(g1e3bd + 0x287, (v))
#define GET_g1e646() RDS16(g1e3bd + 0x289)
#define SET_g1e646(v) WR16(g1e3bd + 0x289, (v))
/* tokenizer state table: first row of each state, stored (for reads past
   the phoneme buffer) as the original's addresses of the rows
   (0x10021748 + 12 * row).
   The tokenizer itself uses a private copy (S->disp_first), so that an
   overflow of the phoneme buffer (which crashes the original) cannot
   corrupt it. */
#ifdef BST_HYBRID
#define DISP_FIRST_SET(i, p) ((void)0)
/* verification builds: the table may have been filled by the original code */
#define DISP_GET(i) (&t_disp[(RD32(g1e3bd + 0x1a3 + 4 * (i)) - 0x10021748UL) / 12])
#else
#define DISP_FIRST_SET(i, p) (S->disp_first[i] = (p))
#define DISP_GET(i) (S->disp_first[i])
#endif
#define DISP_SET(i, p) do { DISP_FIRST_SET(i, p); \
    WR32(g1e3bd + 0x1a3 + 4 * (i), 0x10021748UL + 12UL * (u32)((p) - t_disp)); } while (0)

/* views into the digit buffer region (see globals_spec.py) */
#define g1e668 (g1e64f[0x19])
#define GET_g1e666() RDS16(g1e64f + 0x17)
#define SET_g1e666(v) WR16(g1e64f + 0x17, (v))

/* ---- small C-runtime replacements (bst_crt.c) ---- */
void memset_(void *d, int c, s32 n);
void memmove_(void *d, const void *s, s32 n);
void crt_strncpy(u8 *d, const u8 *s, s32 n);
s32 crt_atol(const char *s);
int crt_isctype(int c, int mask);
u8 rec_byte(CTX_ const u8 *p, s32 k);
int crt_strncmp(const u8 *a, const u8 *b, s32 n);
int crt_strnicmp(const u8 *a, const u8 *b, s32 n);

/* ---- engine functions, named by original address ---- */
void f01000(CTX_ struct blk *dict);
void f01010(CTX_ const struct rec8 *p);
void f01140(CTX_ u8 cmd, s16 v1, s16 v2);
void f011f0(CTX_ s16 v);
void f013d0(CTX);
u8 f01870(u8 c);
void f01890(CTX_ const u8 *s);
void f018d0(CTX_ const u8 *s);
void f01940(CTX_ u8 c);
void f019a0(CTX);
void f019b0(CTX);
void f019c0(CTX);
void f019d0(CTX_ u8 c, const u8 *s);
u8 f01a20(CTX);
u8 f01b00(CTX_ s16 c);
void f02430(CTX);
void f02490(CTX);
void f02910(CTX_ s16 a, s16 b, s16 c, s16 d);
void f029a0(CTX_ s16 a, s16 b, u8 c, u8 d);
void f02a20(CTX_ s16 a, u8 b, s16 c, s16 d);
void f02a90(CTX);
u8 f02ad0(CTX_ s16 c);
u8 f02b40(CTX_ u8 c0);
u8 f02c90(CTX);
s16 f02e90(CTX_ u8 *p);
s16 f02ea0(CTX_ s16 *out);
u8 f02f50(CTX);
u8 f031a0(CTX_ u8 type, s16 v1, s16 v2);
u8 f03210(CTX_ s16 c);
void f03840(CTX_ s16 v);
void f03870(CTX_ s16 v);
void f038b0(CTX_ const u8 *rec);
s16 f03ae0(CTX);
void f03d70(CTX_ s16 n);
void f03df0(CTX);
void f03e90(CTX_ s16 n);
void f03ed0(CTX_ u8 *frame);
void f03fe0(CTX);

u8 *f023e0(CTX_ u8 *prev);
s16 f03900(CTX_ const u8 *seg);
void f040f0(CTX_ s16 idx);
void f04110(CTX_ s16 idx);
void f04130(CTX_ s16 *dst, s16 idx);
s16 f04180(CTX_ struct rec8 *dst);
struct rec8 *f041c0(CTX_ s16 n);
struct rec8 *f04270(CTX);
u8 f042d0(s16 c);
u8 f04320(u8 c);
s16 f04330(CTX);
s16 f04460(CTX_ struct rec8 *rec);
s16 f04640(CTX_ const u8 *seg);
u8 f046d0(CTX_ s16 c);
u8 f04860(CTX_ s16 c);
void f04880(CTX);
void f048e0(CTX);
const u8 *f04a70(CTX);
void f04b60(CTX_ const u8 *p);
void f04c10(CTX_ u8 flag);
void f04c60(CTX);

s16 f05050(s16 c);
u8 f05080(CTX_ s16 c, s16 c2);
u8 f05110(CTX_ s16 c);
u8 f05460(CTX_ s16 c);
u8 f05650(CTX_ s16 c);
u8 f05770(CTX_ const u8 *p, s16 n);
void f057f0(CTX_ const u8 *p, s16 n);
void f058e0(CTX_ u8 *p, s16 n);
void f05a00(CTX_ const u8 *esi, s16 di);
void f05b50(CTX_ const u8 *p);
void f05bd0(CTX_ u8 c);
void f05c00(CTX);
void f05c60(CTX_ const u8 *p, s16 n);
u8 f05d30(CTX);
u8 f05e00(CTX_ s16 c);
u8 f05e40(CTX_ s16 c);
u8 f05fa0(CTX_ s16 c);
u8 f06110(CTX_ s16 c);
u8 f06120(CTX_ s16 c);
u8 f06130(CTX_ s16 c);
u8 f06250(CTX_ s16 c);

s16 f01280(CTX_ const u8 *p, const u8 *end, const struct blk *b, u8 first, u8 *found);
u8 f024f0(CTX_ u8 **pw, u8 **ppos, struct blk **pb, u8 *out);
u8 f06360(CTX_ u8 **pw, u8 **ppos, struct blk **pb, u8 *out);
u8 f064e0(CTX_ u8 code, u8 *a, u8 *b);
u8 f066f0(const u8 *a);
u8 f06710(CTX_ u8 *b);
u8 f06830(CTX_ u8 *b);
u8 f06850(CTX_ u8 *b);
u8 f06890(CTX_ u8 *a, u8 *b);
u8 f069e0(CTX_ u8 *b);
u8 f06a40(const u8 *a);
u8 f06a60(CTX_ u8 *b);
u8 f06a80(const u8 *a, const u8 *b);
u8 f06ad0(CTX_ u8 *b);
s16 f06b30(CTX_ u8 **pp);

s16 f06b70(CTX_ struct rec6 *dst);
s16 f06bc0(CTX_ const u8 *seg, s16 dur);
u8 *f06c30(CTX_ s16 n);
u8 *f06cf0(CTX);
void f06d80(CTX);
void f06df0(CTX);
void f06e80(CTX);
void f06e90(CTX);
u8 f06f20(CTX_ s16 c);
void f06fa0(CTX_ u8 c);
u8 f07030(CTX_ s16 c);
u8 f07040(CTX_ s16 c);
void f07050(CTX_ u8 v);
u8 f07070(CTX_ s16 c);
u8 f070a0(CTX_ s16 c);
void f07350(CTX_ u8 c);
void f074b0(CTX);
u8 f074f0(CTX_ s16 c);
u8 f07650(CTX_ s16 c);
u8 f07820(CTX_ s16 c);
u8 f07980(CTX_ s16 c);
u8 f07a10(CTX);
u8 f07a90(CTX_ s16 c);
u8 f07ac0(CTX_ s16 c);
u8 *f07b80(u8 *a, u8 *b);
u8 f07ba0(CTX_ s16 c);
u8 f07dd0(u8 **pa, u8 **pb);
void f07e30(CTX_ u8 c);
u8 f07e60(CTX_ u8 *a, u8 *b);

void f07f10(CTX_ u8 *a, u8 *b);
u8 f081d0(CTX_ u8 *a, u8 *b);
void f08370(CTX_ u8 c);
void f08440(CTX_ const u8 *a, const u8 *b);
u8 f08480(CTX_ const u8 *a);
u8 f08560(const u8 *a, const u8 *b);
void f08590(CTX_ u8 *seg);
s16 f08d70(CTX);
s16 f08e80(CTX);
s16 f08ef0(CTX);
s16 f08f90(s16 v);
s16 f08fc0(s16 v);
void f08ff0(CTX);
s16 f09120(CTX_ u8 *dst);
u8 *f09170(CTX_ s16 n);
u8 *f09190(CTX_ s16 n);
void f09200(CTX);

u8 f01440(CTX_ s16 c);
void f017d0(CTX);
void f09260(CTX);
void f09270(CTX);
u8 f092a0(CTX_ u8 *tok);
void f09400(CTX_ u8 c, u8 *tok);
void f09460(CTX_ u8 c, u8 *tok);
void f09510(CTX_ u8 c, u8 *tok);
void f09580(CTX_ u8 *tok);
s16 f09620(CTX_ u16 *cls);
void f097e0(CTX);
u8 f09800(CTX_ s16 c);
u8 f09810(CTX_ s16 c);
u8 f09840(CTX_ s16 c);
u8 f09850(CTX_ s16 c);
u8 f09870(CTX_ s16 c);
u8 f09890(CTX_ s16 c);
u8 f098b0(CTX_ s16 c);
u8 f098d0(CTX_ s16 c);
u8 f098f0(CTX_ s16 c);
u8 f09920(CTX_ s16 c);
u8 f09930(CTX_ s16 c);
u8 f09aa0(CTX_ s16 c);
u8 f09ad0(CTX_ s16 c);
u8 f09ae0(CTX_ s16 c);
u8 f09af0(CTX_ s16 c);
u8 f09b10(CTX_ s16 c);
u8 f09b70(CTX_ s16 c);
u8 f09b90(CTX_ s16 c);
u8 f09bd0(CTX_ s16 c);
u8 f09bf0(CTX_ s16 c);
u8 f09c10(CTX_ s16 c);
u8 f09de0(CTX_ s16 c);
s16 f09e80(CTX);
u8 f09f10(CTX);
void f0a0e0(CTX_ u8 c);
void f0a2b0(CTX_ u8 *a, u8 *b);


/* fe_i.c */
void f0c500(CTX);
void f0c510(CTX);
void f0c550(CTX);
void f0d010(CTX);
void f0d020(CTX);
u8 f0d050(u8 c);
u16 f0d060(u16 x);
void f0e0d0(CTX_ s16 a, const u8 *text);
void f0e100(CTX_ s16 a, const u8 *text, s16 mode);
void f0e160(CTX_ struct blk *dict);
void f0e3e0(CTX);
void f0e410(CTX);
u8 f0e440(CTX);
void f0e550(CTX);
void f0e570(CTX);
void f0e5f0(CTX_ u8 c);
u8 f0e630(CTX);
u8 f0e660(CTX);
u8 f0e690(CTX_ u8 *tok);
void f0e740(CTX);
void f0ecf0(CTX);
void f0eee0(CTX);
void f112d0(CTX);
void f112e0(CTX);
void f11320(CTX);
u8 f11370(CTX);
u8 f11380(CTX);
void f11c40(CTX_ const u8 *tok, u8 **rec);
void f0bb90(s16 code);

/* fe_j.c */
u8 f11390(CTX_ const u8 *tok);
u8 f117e0(CTX_ u8 *tok);
void f118f0(CTX_ u8 *tok);
void f11ab0(CTX_ u8 *tok);
void f11cb0(u8 v, s16 *cnt, u8 *tok);
void f11dc0(CTX_ s16 pos, struct item *o);
void f11e20(CTX_ s16 pos, struct item *o);
void f11e90(CTX_ s16 pos, struct item *o);
void f11ef0(CTX_ s16 pos, struct item *o);
void f11f50(CTX_ s16 pos, struct item *o);
void f11fb0(CTX_ s16 pos, struct item *o);
u8 f12010(CTX_ s16 pos);
void f12070(CTX_ u8 c, s16 pos);
void f120d0(CTX_ s16 pos);

/* fe_k.c */
s16 f0b9a0(CTX);
void f0bba0(CTX_ s16 c);
u8 f0dd40(CTX_ u8 c, u8 *tok);
void f0dde0(CTX_ u8 c, s16 *count, u8 *tok);
u8 f0df30(u8 c);
u8 f0df50(u8 c);
u8 f0df80(CTX_ s16 pos);
void f0ffc0(CTX_ u8 *s, u8 *e);
u8 f100a0(u8 c);
void f100d0(CTX_ u8 *p, u8 *end);
u8 f10620(CTX_ s16 pos);
u8 f10690(CTX);
u8 f10870(CTX_ s16 pos);
u8 f108e0(CTX_ s16 pos);
u8 f10980(u8 a, u8 b);
s16 f109f0(CTX_ s16 pos, u8 mode);
u8 f10bc0(CTX);
u8 f10bf0(CTX);
void f10c60(CTX_ s16 c);
void f10c70(CTX);
s16 f10c80(CTX);
void f10cb0(CTX_ u8 c);
void f10cc0(CTX_ const u8 *s);
void f10cf0(CTX_ u8 c, u8 a, u8 b, u8 d, u8 e);
u16 f10dd0(u8 hi, u8 lo);
void f10de0(CTX_ const u8 *tok);
void f10f30(CTX_ s16 a, s16 b, s16 c);
void f10fc0(CTX_ s16 a, s16 b, s16 c, s16 d);
void f11110(CTX_ s16 a, s16 b);
void f111d0(CTX);

/* fe_l.c */
void f0d4a0(CTX);
const u8 *f0d600(CTX_ const u8 *rule);
u8 f0d720(CTX_ s16 sp, s16 wp, s16 dir);
s16 f0db60(const u8 *s, s16 n);
void f0dbe0(CTX_ const u8 *s);
u8 f0dc10(u8 *a, u8 *b, u8 *out);
void f0dc30(const u8 *w, u8 *out);
u8 f0dff0(CTX_ s16 c);
u8 f0e040(CTX_ u8 c);
u8 f0e080(CTX_ u8 c);
void f0eef0(CTX_ u8 *tok);
u8 *f0f010(CTX_ u8 *w);
void f0f380(CTX);
u8 *f0f5c0(CTX_ u8 *tok, u8 *buf);
u8 *f0f6a0(CTX_ u8 *s);
u8 f0fa20(const u8 *p);
void f0fa60(CTX);
u8 f0faa0(const u8 *p);
const u8 *f0fab0(const u8 *p, s16 v);
u8 f0fae0(u8 *a, u8 *b, u8 *out);
void f0fb10(CTX_ const u8 *rule, u8 *tok, u8 flag);
s16 f0ff20(s16 n, const s16 *pos, s16 start, const u8 *tok);
s16 f0ff70(s16 n, const s16 *pos, s16 start, const u8 *tok);
u8 f120e0(u8 *a, u8 *b, u8 *out);
u8 f12380(const u8 *p, s16 i);
s16 f123b0(const u8 *key, const u8 *p, s16 *st);
void f12500(s16 st, const u8 *p, u8 *out);
s16 f125b0(u8 a, u8 b, u8 **outp);
void f12650(u16 v, u8 **outp);
void f127b0(u8 c, u8 **outp);
u8 f12990(u8 c);
u8 f129a0(u8 c, u8 i);
u8 f13d10(const u8 *name);

/* fe_m.c */
void f0c5a0(CTX_ const u8 *buf, s16 n);
void f0c770(CTX_ const u8 *rec);
void f0c820(u16 v, u8 *out);
void f0c880(CTX);
void f13130(CTX);
void f13180(CTX);

/* fe_n.c */
void f0bc50(CTX);
void f0c1c0(CTX_ u8 a, u8 b);
void f0c210(CTX_ s16 base, s16 pos, u8 k);
u16 f0c4c0(u8 a, u8 b);
u16 f0c4e0(u8 a, u8 b);
void f129c0(CTX);
u8 f12e90(u8 c);
s16 f12eb0(CTX_ s16 pos);
s16 f12f00(CTX_ s16 a, s16 b);
s16 f12f60(CTX_ s16 pos);
s16 f12fc0(CTX_ s8 t);
void f13100(CTX);

/* fe_h.c */
void f0a460(CTX_ u8 *buf, u8 *wend, u8 *pstart, s16 len);
u8 *f0a730(CTX_ u8 *base, u8 c, u8 *parent);
u8 f0a980(CTX_ const u8 *base);
u8 *f0a9b0(CTX_ u8 *node, s16 flag);
s16 f0aa30(CTX_ const u8 *base);

u8 f042f0(s16 c);
void f06320(CTX_ s16 code);

/* bst_api.c: audio output stage (the original's wave-out layer; these stay
   in the DLL in hybrid verification builds) */
void f0d2a0(CTX_ u8 *frame);
void f0d420(CTX);
void f0eea0(CTX);

#endif
