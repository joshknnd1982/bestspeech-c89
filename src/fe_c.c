/*
 * fe_c.c - number, time, phone-number and digit-string readers.
 * Original range 0x10005050-0x10006350.
 */
#include "bst_fe.h"

#define S2E(a) (t2e770[((a) - 0x2e770) / 4])
#define DIGIT(c) (t2edf8[(u8)(c)])
#define TENS(c) (t2edf8[10 + (u8)(c)])
#define TEEN(c) (t2edf8[20 + (u8)(c)])
#define MAG(i) (t2edf8[78 + (i)])
#define COMMA (d96048 + 0x24)   /* "," */
#define ZEROS (d96048 + 0x28)   /* "000" */

static int isdig(int c) { return crt_isctype(c, 4); }

/*@05050*/ s16 f05050(s16 c) { return (s16)crt_isctype(c, 4); }

/*@05080*/ u8 f05080(CTX_ s16 c, s16 c2)
{
    s16 n;
    if (isdig(c)) return 1;
    if (c2 != c) return 0;
    n = f03ae0(CTXA);
    f03d70(CTXA_ 1);
    return (u8)(isdig(n) ? 1 : 0);
}

/* Clock time h:mm or hh:mm[:ss] [am/pm]. */
/*@05110*/ u8 f05110(CTX_ s16 c)
{
    u8 *edi, *esi, *ebp;
    s16 si, two_digit_hour, has_seconds = 0, has_suffix = 0;
    (void)c;
    if (g1b638 || g1b6ee || g1a6a6) return 0;
    edi = g1b624;
    esi = edi + 1;
    if (isdig(*esi)) {
        u8 h = *edi;
        two_digit_hour = 1;
        if (h != 0x30 && h != 0x31) {
            if (h != 0x32) return 0;
            if (*esi < 0x30 || *esi > 0x33) return 0;
        }
        edi = esi;
    } else {
        two_digit_hour = 0;
    }
    edi++;
    if (!f0e040(CTXA_ *edi++)) return 0;
    si = 0;
    ebp = edi;
    for (;;) {
        si++;
        switch (si) {
        case 1:
            if (*edi < 0x30 || *edi > 0x35) return 0;
            edi++;
            if (!isdig(*edi)) return 0;
            si++;
            break;
        case 2: case 5:
            goto done;
        case 3:
            if (!f0e040(CTXA_ *edi)) return 0;
            break;
        case 4:
            if (*edi < 0x30 || *edi > 0x35) return 0;
            edi++;
            if (!isdig(*edi)) return 0;
            si++;
            has_seconds = 1;
            break;
        case 6:
            if (!f0dff0(CTXA_ *edi)) return 0;
            break;
        case 7:
            if (!isdig(*edi)) goto done;
            has_suffix = 1;
            break;
        default:
            if (!isdig(*edi)) goto done;
            break;
        }
        edi++;
        if (edi > g1b6e8) break;
    }
done:
    f07050(CTXA_ 6);
    if (two_digit_hour) f05b50(CTXA_ g1b624);
    else f05bd0(CTXA_ *g1b624);
    if (ebp[0] == 0x30 && ebp[1] == 0x30) f018d0(CTXA_ S2E(0x2e7f8));
    else f05b50(CTXA_ ebp);
    if (has_seconds) {
        ebp += 3;
        g1939b = 0;
        f018d0(CTXA_ S2E(0x2e784));
        if (ebp[0] == 0x30) {
            u8 d = ebp[1];
            ebp++;
            if (d == 0x30) {
                if (has_suffix) f018d0(CTXA_ DIGIT(0x30));
                else f018d0(CTXA_ S2E(0x2e7f0));
            } else {
                f05bd0(CTXA_ d);
            }
        } else {
            f05b50(CTXA_ ebp);
        }
        if (has_suffix) f05c00(CTXA);
        if (g1939b && !has_suffix) {
            f018d0(CTXA_ S2E(0x2e7d0));
            return 1;
        }
        f018d0(CTXA_ S2E(0x2e7f4));
    }
    return 1;
}

/* Hyphenated digit groups (phone numbers, ranges, ...). */
/*@05460*/ u8 f05460(CTX_ s16 c)
{
    s16 si = 0, bx = 0, ngroups = 0, len;
    u8 sep_comma = 0;
    u8 *edi, *ebp;
    (void)c;
    if (!isdig(*g1b624)) return 0;
    if (g1b6ee || g1a6a6 || g1e668) return 0;
    edi = g1b624;
    ebp = edi - 1;
    while (ebp <= g1b6e8) {
        ebp++;
        while (f05050(*ebp)) {
            si++;
            ebp++;
        }
        if (*ebp != 0x2d || si == 0) break;
        if (bx <= si) bx = si;
        si = 0;
        edi = ebp;
        ngroups++;
    }
    if (ngroups == 0) return 0;
    if (ebp <= g1b6e8) f03d70(CTXA_ w16((s32)(g1b6e8 - edi)));
    f07050(CTXA_ 6);
    edi = g1b624;
    ebp = edi;
    if (!(ngroups == 1 && bx == 4 && (si == 1 || si == 2 || si == 4))) {
        if (bx <= si) bx = si;
        if (bx >= 4) sep_comma = 1;
    }
    for (;;) {
        if (*edi != 0x2d) {
            do {
                if (edi > g1b6e8) break;
                edi++;
            } while (*edi != 0x2d);
        }
        len = w16((s32)(edi - ebp));
        if (!sep_comma) {
            f058e0(CTXA_ ebp, len);
        } else if (!((len == 3 || len == 4) && *ebp != 0x30 && f05770(CTXA_ ebp, len))) {
            f05c60(CTXA_ ebp, len);
        }
        if (edi >= g1b6e8) return 1;
        edi++;
        ebp = edi;
        if (sep_comma) f01940(CTXA_ 0x2c);
        else f018d0(CTXA_ S2E(0x2e7ec));
    }
}

/* Handler: "(NNN)" area code. */
/*@05650*/ u8 f05650(CTX_ s16 c)
{
    s16 si, ax, di;
    const u8 *esi;
    if (c != 0x28 || g1b6ee) return 0;
    si = 1;
    ax = f03ae0(CTXA);
    if (ax >= 0x32 && ax <= 0x39) {
        si = 2;
        ax = f03ae0(CTXA);
        if (ax == 0x30 || ax == 0x31) {
            si = 3;
            ax = f03ae0(CTXA);
            if (isdig(ax)) {
                si = 4;
                ax = f03ae0(CTXA);
                if (ax == 0x29) si = 5;
            }
        }
    }
    if (si != 5) {
        f03d70(CTXA_ si);
        return 0;
    }
    di = 3;
    esi = g1b624 + 1;
    if (!f05770(CTXA_ esi, 3)) {
        do {
            di--;
            f018d0(CTXA_ DIGIT(*esi++));
        } while (di > 0);
    }
    if (f05080(CTXA_ f03ae0(CTXA), 0x20)) f01940(CTXA_ 0x2c);
    f03d70(CTXA_ 1);
    f07050(CTXA_ 0xe);
    return 1;
}

/* "N00"/"NN00" read as "N hundred" / "N thousand". */
/*@05770*/ u8 f05770(CTX_ const u8 *p, s16 n)
{
    s16 si = 0;
    const u8 *q = p + n - 1;
    while (*q == 0x30) {
        si++;
        q--;
    }
    if (si <= 1) return 0;
    if (n == 4 && si == 2) f05b50(CTXA_ p);
    else f018d0(CTXA_ DIGIT(p[0]));
    if (si == 2) f018d0(CTXA_ S2E(0x2e794));
    else f018d0(CTXA_ MAG(1));
    return 1;
}

/* Read a digit string as a cardinal number (padded into 3-digit groups). */
/*@057f0*/ void f057f0(CTX_ const u8 *p, s16 n)
{
    s16 si = n;
    if (!g1b6ee && si <= 0x17) {
        u8 *dst = g1e64f + 3, *start;
        s16 ax;
        g1e64f[2] = 0x30;
        g1e64f[1] = 0x30;
        while (si != 0) {
            si = w16(si - 1);
            *dst++ = *p++;
        }
        ax = (s16)((((s32)(dst - (g1e64f + 1))) + 2) & 3);
        start = ax ? g1e64f + ax : g1e64f + 3;
        f05a00(CTXA_ start, w16((s32)sar32((s32)(dst - start), 2) + 1));
        return;
    }
    while (si != 0) {
        si = w16(si - 1);
        if (!isdig(*p)) f074b0(CTXA);
        else f018d0(CTXA_ DIGIT(*p));
        p++;
    }
}

/* Read up to four digits naturally, otherwise digit by digit. */
/*@058e0*/ void f058e0(CTX_ u8 *p, s16 n)
{
    if (g1b6ee == 0 && n <= 4 && p[0] != 0x30) {
        switch (n) {
        case 1: f05bd0(CTXA_ p[0]); return;
        case 2: f05b50(CTXA_ p); return;
        case 3: f05a00(CTXA_ p, 1); return;
        case 4:
            if (g1e648 != 1 && g1a6a6 == 0 &&
                !(p[1] == 0x30 && p[2] == 0x30 && p[3] == 0x30)) {
                const u8 *esi = p + 2;
                f05b50(CTXA_ p);
                if (esi[0] == 0x30 && esi[1] == 0x30) f018d0(CTXA_ S2E(0x2e794));
                else f05b50(CTXA_ esi);
                return;
            }
            g1e64f[2] = 0x30;
            g1e64f[1] = 0x30;
            g1e64f[4] = 0x2c;
            g1e64f[3] = p[0];
            crt_strncpy(g1e64f + 5, p + 1, 3);
            f05a00(CTXA_ g1e64f + 1, 2);
            return;
        default:
            return;
        }
    }
    f05c60(CTXA_ p, n);
}

/* Read groups of three digits (hundreds/tens/units) with magnitudes. */
/*@05a00*/ void f05a00(CTX_ const u8 *esi, s16 di)
{
    u8 all_zero2 = (u8)(di == 2 && esi[0] == 0x30 && esi[1] == 0x30);
    u8 zero = 0, not_first = 0, said_mag = 0;
    di = w16(di - 1);
    while (di >= 0) {
        if (not_first && !all_zero2 && crt_strncmp(ZEROS, esi, 3) != 0)
            f01890(CTXA_ COMMA);
        if (*esi != 0x30) {
            f018d0(CTXA_ DIGIT(*esi));
            f018d0(CTXA_ S2E(0x2e794));
        } else {
            zero = 1;
        }
        esi++;
        if (*esi != 0x30) {
            f05b50(CTXA_ esi);
            esi++;
            zero = 0;
        } else {
            u8 c = esi[1];
            esi++;
            if (c != 0x30) {
                f018d0(CTXA_ DIGIT(c));
                zero = 0;
            }
        }
        esi++;
        if (!isdig(*esi)) esi++;
        not_first = 1;
        if (zero == 1) {
            zero = 0;
            if (di == 0 && said_mag == 0) f018d0(CTXA_ DIGIT(0x30));
        } else {
            f018d0(CTXA_ MAG(di));
            said_mag = 1;
        }
        di = w16(di - 1);
    }
}

/* Two digits 00..99. */
/*@05b50*/ void f05b50(CTX_ const u8 *p)
{
    u8 c = p[0], d = p[1];
    if (c == 0x30) {
        if (d == 0x30) return;
        f018d0(CTXA_ S2E(0x2e79c));
        f05bd0(CTXA_ d);
        return;
    }
    if (c == 0x31) {
        f018d0(CTXA_ TEEN(d));
        return;
    }
    f018d0(CTXA_ TENS(c));
    if (d != 0x30) f018d0(CTXA_ DIGIT(d));
}

/*@05bd0*/ void f05bd0(CTX_ u8 c)
{
    if (c == 0x31) g1939b = 1;
    f018d0(CTXA_ DIGIT(c));
}

/* "point" followed by the decimal digits. */
/*@05c00*/ void f05c00(CTX)
{
    u8 c;
    f07050(CTXA_ 9);
    f018d0(CTXA_ S2E(0x2e7a0));
    do {
        c = *g1b624++;
    } while (!f0dff0(CTXA_ c));
    f05c60(CTXA_ g1b624, w16((s32)(g1b6e8 - g1b624) + 1));
}

/* Digits one at a time (pausing every five in long strings). */
/*@05c60*/ void f05c60(CTX_ const u8 *p, s16 n)
{
    s16 si = n, ax;
    u8 long_str;
    f07050(CTXA_ 0xa);
    long_str = (u8)(si > 7);
    while (si != 0) {
        si = w16(si - 1);
        f018d0(CTXA_ DIGIT(*p++));
        if (long_str && si % 5 == 0 && si != 0) f01890(CTXA_ COMMA);
    }
    si = 0;
    while ((ax = f03ae0(CTXA)) == 0x20) si++;
    if (si && isdig(ax)) f01890(CTXA_ COMMA);
    si++;
    f03d70(CTXA_ si);
}

/*@05d30*/ u8 f05d30(CTX)
{
    u8 al = (g1b630 == 2 || g1b630 == 0xd) ? g1a8b4 : g1b630;
    s16 si, di;
    if (al != 1 && al != 6 && al != 9 && al != 0xa) return 0;
    si = 1;
    di = f03ae0(CTXA);
    if (f042f0(di)) {
        while (di != -1) {
            si++;
            di = f03ae0(CTXA);
            if (!f042f0(di)) break;
        }
    }
    if (di == 0x2d || di == 0x2b) {
        si++;
        di = f03ae0(CTXA);
    }
    if (di == 0x2e) {
        si++;
        di = f03ae0(CTXA);
    }
    f03d70(CTXA_ si);
    return (u8)(isdig(di) ? 1 : 0);
}

/*@05e00*/ u8 f05e00(CTX_ s16 c0)
{
    u8 c = *g1b624;
    (void)c0;
    if (c == 0x45) f018d0(CTXA_ S2E(0x2e7e8));
    else if (c == 0x5e) f018d0(CTXA_ S2E(0x2e7b8));
    f03d70(CTXA_ 1);
    return 1;
}

/* Plain number, optionally with a decimal part. */
/*@05e40*/ u8 f05e40(CTX_ s16 c)
{
    u8 *esi, *edi;
    (void)c;
    f03d70(CTXA_ 1);
    while (!isdig(*g1b6e8)) f03d70(CTXA_ 1);
    esi = g1b624;
    while (esi <= g1b6e8) {
        if (!f05050(*esi++)) break;
    }
    esi--;
    if (esi == g1b6e8) {
        f07050(CTXA_ 6);
        g1939b = 0;
        f058e0(CTXA_ g1b624, w16((s32)(g1b6e8 - g1b624) + 1));
        if (g1a6a6) f04880(CTXA);
        return 1;
    }
    if (!f0dff0(CTXA_ *esi)) return 0;
    edi = esi + 1;
    while (edi <= g1b6e8) {
        if (!f05050(*edi++)) break;
    }
    edi--;
    if (edi != g1b6e8) return 0;
    g1939b = 0;
    if (esi != g1b624) {
        f058e0(CTXA_ g1b624, w16((s32)(esi - g1b624)));
        f07050(CTXA_ 6);
    }
    if (g1a6a6) {
        f048e0(CTXA);
        return 1;
    }
    f05c00(CTXA);
    return 1;
}

/* Number with thousands separators. */
/*@05fa0*/ u8 f05fa0(CTX_ s16 c)
{
    u8 first = 1;
    s16 di = 0;
    u8 *esi = g1b624, *edi;
    (void)c;
    for (;;) {
        if (esi > g1b6e8) break;
        do {
            if (!f05050(*esi++)) break;
            di++;
        } while (esi <= g1b6e8);
        if (first && di <= 3 && di > 0) {
            /* first group: 1-3 digits */
        } else if (di != 3) {
            return 0;
        }
        di = 0;
        first = 0;
        if (esi > g1b6e8) break;
        if (f0dff0(CTXA_ esi[-1])) break;
        if (!f0e080(CTXA_ esi[-1])) return 0;
    }
    esi--;
    if (esi == g1b6e8) {
        f07050(CTXA_ 6);
        g1939b = 0;
        f057f0(CTXA_ g1b624, w16((s32)(g1b6e8 - g1b624) + 1));
        if (g1a6a6) f04880(CTXA);
        return 1;
    }
    if (!f0dff0(CTXA_ *esi)) return 0;
    edi = esi + 1;
    while (edi <= g1b6e8) {
        if (!f05050(*edi++)) break;
    }
    edi--;
    if (edi != g1b6e8) return 0;
    f07050(CTXA_ 6);
    g1939b = 0;
    f057f0(CTXA_ g1b624, w16((s32)(esi - g1b624)));
    if (g1a6a6) {
        f048e0(CTXA);
        return 1;
    }
    f05c00(CTXA);
    return 1;
}

/*@06110*/ u8 f06110(CTX_ s16 c) { CTX_UNUSED; (void)c; return 0; }
/*@06120*/ u8 f06120(CTX_ s16 c) { CTX_UNUSED; (void)c; return 0; }

/* Digit groups separated by a repeated separator (e.g. "1/2/3"). */
/*@06130*/ u8 f06130(CTX_ s16 c)
{
    u8 first = 1, sep = 1;
    u8 *esi, *edi;
    (void)c;
    if (g19a64 == 1) return 0;
    esi = g1b624;
    if (g1b6e8 > g1b624) {
        sep = first;
        do {
            edi = esi;
            if (!f09810(CTXA_ *esi)) break;
            do {
                esi++;
            } while (f09810(CTXA_ *esi));
            if (edi + 4 < esi) {
                esi = edi;
                break;
            }
            if (first) {
                if (!f0e080(CTXA_ *esi)) return 0;
                first = 0;
                sep = *esi;
            }
            f058e0(CTXA_ edi, w16((s32)(esi - edi)));
            if (g1a6a6) {
                f04c10(CTXA_ g1939b);
                g1a6a6 = 0;
            }
            if (*esi != sep || esi > g1b6e8) break;
            esi++;
            f01890(CTXA_ COMMA);
        } while (esi < g1b6e8);
    }
    if (first) return 0;
    f03d70(CTXA_ w16((s32)(g1b6e8 - esi) + 1));
    return 1;
}

/*@06250*/ u8 f06250(CTX_ s16 c)
{
    u8 *esi = g1b624;
    (void)c;
    f07050(CTXA_ 0xa);
    if (!isdig(*esi)) {
        u8 ch = *esi++;
        f0a0e0(CTXA_ ch);
        f03d70(CTXA_ w16((s32)(g1b6e8 - esi) + 1));
    } else {
        while (f05050(*esi++)) ;
        f03d70(CTXA_ w16((s32)(g1b6e8 - esi) + 2));
        f058e0(CTXA_ g1b624, w16((s32)(g1b6e8 - g1b624) + 1));
    }
    if (g1a6a6) {
        f04c10(CTXA_ g1939b);
        g1a6a6 = 0;
    }
    return 1;
}

/* Error: emit a silence frame and report. */
/*@06320*/ void f06320(CTX_ s16 code)
{
    memset_(g19a30, 0, 17);
    g19a30[0] = 0xc1;
    f03ed0(CTXA_ g19a30);
    f0bb90(code);
}
