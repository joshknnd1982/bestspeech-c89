/*
 * bst_crt.c - the few C-runtime routines the engine relied on, with the
 * exact semantics of the Microsoft C runtime used by the original.
 */
#include "bst_fe.h"

void memset_(void *d, int c, s32 n)
{
    u8 *p = (u8 *)d;
    while (n-- > 0) *p++ = (u8)c;
}

void memmove_(void *d, const void *s, s32 n)
{
    u8 *dp = (u8 *)d;
    const u8 *sp = (const u8 *)s;
    if (n <= 0 || dp == sp) return;
    if (dp < sp) {
        while (n--) *dp++ = *sp++;
    } else {
        dp += n;
        sp += n;
        while (n--) *--dp = *--sp;
    }
}

/* strncpy: copy up to n bytes, stop at NUL and zero-fill the remainder. */
void crt_strncpy(u8 *d, const u8 *s, s32 n)
{
    while (n > 0 && *s) { *d++ = *s++; n--; }
    while (n > 0) { *d++ = 0; n--; }
}

/* atol for the "C" locale. */
s32 crt_atol(const char *s)
{
    u32 v = 0;
    int neg = 0;
    while (*s == ' ' || (*s >= 9 && *s <= 13)) s++;
    if (*s == '-' || *s == '+') neg = *s++ == '-';
    while (*s >= '0' && *s <= '9') v = v * 10 + (u32)(*s++ - '0');
    return neg ? w32u(0 - v) : w32u(v);
}

/* isctype() for the "C" locale (table at 0x10096c62 in the original). */
int crt_isctype(int c, int mask)
{
    if (c < -1 || c > 255) return 0;
    return t_ctype[c + 1] & mask;
}

int crt_strncmp(const u8 *a, const u8 *b, s32 n)
{
    for (; n > 0; n--, a++, b++) {
        if (*a != *b) return *a < *b ? -1 : 1;
        if (*a == 0) return 0;
    }
    return 0;
}

/* _strnicmp for the "C" locale (ASCII case folding only). */
int crt_strnicmp(const u8 *a, const u8 *b, s32 n)
{
    for (; n > 0; n--, a++, b++) {
        u8 x = *a, y = *b;
        if (x == 0 || y == 0) return x == y ? 0 : (x < y ? -1 : 1);
        if (x >= 'A' && x <= 'Z') x = (u8)(x + 0x20);
        if (y >= 'A' && y <= 'Z') y = (u8)(y + 0x20);
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}
