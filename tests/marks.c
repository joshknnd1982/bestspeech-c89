/*
 * marks.c - checks of index marks (~i<n>] with bst_speak_marked).
 *
 * usage: marks SCRIPT
 * For every "say" line of the script (other commands are ignored), the
 * text is spoken
 *   1. with bst_speak, as is;
 *   2. with bst_speak_marked, as is: the audio must be identical and every
 *      ~i<n>] in the text must be reported once, in order, with its value,
 *      at a non-decreasing audio position.
 * Prints one line per failure and a summary; exit status 1 on failure.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bst.h"

struct buf {
    unsigned char *p;
    unsigned long n, cap;
};

static void put(struct buf *b, const unsigned char *p, unsigned long n)
{
    if (b->n + n > b->cap) {
        b->cap = (b->n + n) * 2 + 65536;
        b->p = (unsigned char *)realloc(b->p, b->cap);
        if (!b->p) {
            fprintf(stderr, "out of memory\n");
            exit(2);
        }
    }
    memcpy(b->p + b->n, p, n);
    b->n += n;
}

#define MAXM 4096
struct run {
    struct buf audio;
    int nm;
    unsigned val[MAXM];
    unsigned long pos[MAXM];
};

static int on_audio(void *user, const unsigned char *p, unsigned long n)
{
    put(&((struct run *)user)->audio, p, n);
    return 0;
}

static int on_mark(void *user, unsigned v)
{
    struct run *r = (struct run *)user;
    if (r->nm < MAXM) {
        r->val[r->nm] = v;
        r->pos[r->nm] = r->audio.n;
    }
    r->nm++;
    return 0;
}

/* values of the ~i<n>] commands in the text, as the engine reads them */
static int expected_marks(const char *t, unsigned *v)
{
    int n = 0;
    while ((t = strstr(t, "~i")) != 0) {
        long x = 0;
        int neg = 0;
        const char *q = t + 2;
        if (*q == '-') neg = 1, q++;
        if (*q < '0' || *q > '9') { t += 2; continue; }
        while (*q >= '0' && *q <= '9') x = x * 10 + (*q++ - '0');
        if (*q != ']' && *q != ',') { t += 2; continue; }
        if (n < MAXM) v[n] = (unsigned)((neg ? -x : x) & 0xffff);
        n++;
        t = q;
    }
    return n;
}

int main(int argc, char **argv)
{
    FILE *f;
    static char line[1 << 16];
    static struct run a, b;
    static unsigned want[MAXM];
    bst_engine *e1, *e2;
    int lines = 0, marks = 0, bad = 0;
    if (argc != 2 || !(f = fopen(argv[1], "rb"))) {
        fprintf(stderr, "usage: marks SCRIPT\n");
        return 2;
    }
    e1 = bst_create();
    e2 = bst_create();
    if (!e1 || !e2) return 2;
    while (fgets(line, sizeof line, f)) {
        char *t;
        int nw, i, ok = 1;
        size_t l = strlen(line);
        while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        if (strncmp(line, "say ", 4)) continue;
        t = line + 4;
        lines++;
        a.audio.n = b.audio.n = 0;
        a.nm = b.nm = 0;
        bst_speak(e1, t, on_audio, &a);
        bst_speak_marked(e2, t, on_audio, on_mark, &b);
        nw = expected_marks(t, want);
        marks += b.nm;
        if (a.audio.n != b.audio.n || memcmp(a.audio.p, b.audio.p, a.audio.n)) {
            printf("FAIL audio differs: %.70s\n", t);
            ok = 0;
        }
        if (b.nm != nw) {
            printf("FAIL %d marks reported, %d in text: %.70s\n", b.nm, nw, t);
            ok = 0;
        } else {
            for (i = 0; i < nw && i < MAXM; i++) {
                if (b.val[i] != want[i]) {
                    printf("FAIL mark %d value %u, expected %u: %.70s\n", i, b.val[i], want[i], t);
                    ok = 0;
                    break;
                }
                if (i && b.pos[i] < b.pos[i - 1]) {
                    printf("FAIL mark %d out of order: %.70s\n", i, t);
                    ok = 0;
                    break;
                }
            }
        }
        if (!ok) bad++;
    }
    fclose(f);
    printf("%d utterances, %d marks, %d failed\n", lines, marks, bad);
    bst_destroy(e1);
    bst_destroy(e2);
    return bad ? 1 : 0;
}
