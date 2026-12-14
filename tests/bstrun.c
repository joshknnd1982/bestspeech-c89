/*
 * bstrun.c - run a test script through the portable library and write the
 * same record stream as the reference harness (harness/ref.c) produces
 * from the original DLL:
 *   say TEXT          -> "S <nbytes> <bits>\n" + PCM
 *   set ID VALUE      -> (no output)
 *   bits N            -> sample size
 *   get ID            -> "G <value>\n"
 *   ph MODE LEN TEXT  -> "P <len>\n" + phoneme string
 *   ued LEN WORD|TEXT -> "U <len>\n" + entry string
 * TEXT may contain \n, \t, \xHH escapes.
 * usage: bstrun SCRIPT OUT [SCRIPT OUT ...]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bst.h"

/* one script being run on its own engine */
struct job {
    bst_engine *eng;
    FILE *in, *out;
    int said, done;
    unsigned char *pcm;
    unsigned long pcm_n, pcm_cap;
    char *line;
    long cap;
};

static int sink(void *user, const unsigned char *p, unsigned long n)
{
    struct job *j = (struct job *)user;
    if (j->pcm_n + n > j->pcm_cap) {
        j->pcm_cap = (j->pcm_n + n) * 2 + 65536;
        j->pcm = (unsigned char *)realloc(j->pcm, j->pcm_cap);
        if (!j->pcm) {
            fprintf(stderr, "out of memory\n");
            exit(2);
        }
    }
    memcpy(j->pcm + j->pcm_n, p, n);
    j->pcm_n += n;
    return 0;
}

static int hexv(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    return (c | 32) - 'a' + 10;
}

static void unescape(char *s)
{
    char *d = s;
    while (*s) {
        if (*s == '\\' && s[1]) {
            s++;
            if (*s == 'n') *d++ = '\n', s++;
            else if (*s == 't') *d++ = '\t', s++;
            else if (*s == 'x' && s[1] && s[2]) {
                *d++ = (char)(hexv(s[1]) * 16 + hexv(s[2]));
                s += 3;
            } else *d++ = *s++;
        } else *d++ = *s++;
    }
    *d = 0;
}

static long parsenum(char **pp)
{
    char *p = *pp;
    long v = 0;
    int neg = 0;
    while (*p == ' ') p++;
    if (*p == '-') neg = 1, p++;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        p += 2;
        while ((*p >= '0' && *p <= '9') || ((*p | 32) >= 'a' && (*p | 32) <= 'f')) v = v * 16 + hexv(*p++);
    } else {
        while (*p >= '0' && *p <= '9') v = v * 10 + *p++ - '0';
    }
    if (*p == ' ') p++;
    *pp = p;
    return neg ? -v : v;
}

/* Run the next command of a script; returns 0 at the end of the script. */
static int step(struct job *j)
{
    long n = 0;
    int c;
    char *p;
    bst_engine *e = j->eng;
    FILE *out = j->out;
    char *line;
    while ((c = getc(j->in)) != EOF && c != '\n') {
        if (n + 2 > j->cap) {
            j->cap = j->cap ? j->cap * 2 : 1 << 16;
            j->line = (char *)realloc(j->line, j->cap);
            if (!j->line) exit(2);
        }
        j->line[n++] = (char)c;
    }
    if (!j->line) j->line = (char *)calloc(1, j->cap = 16);
    line = j->line;
    if (c == EOF && n == 0) return 0;
    line[n] = 0;
    if (!strncmp(line, "say ", 4)) {
        long bits;
        p = line + 4;
        unescape(p);
        j->pcm_n = 0;
        if (!j->said) {
            bst_set_param(e, BST_PARAM_BITS, 16);
            j->said = 1;
        }
        bst_speak(e, p, sink, j);
        bst_get_param(e, BST_PARAM_BITS, &bits);
        fprintf(out, "S %lu %d\n", j->pcm_n, bits == 8 ? 8 : 16);
        if (j->pcm_n) fwrite(j->pcm, 1, j->pcm_n, out);
    } else if (!strncmp(line, "set ", 4)) {
        long id, v;
        p = line + 4;
        id = parsenum(&p);
        v = parsenum(&p);
        bst_set_param(e, (int)id, v);
    } else if (!strncmp(line, "bits ", 5)) {
        p = line + 5;
        bst_set_param(e, BST_PARAM_BITS, parsenum(&p));
    } else if (!strncmp(line, "get ", 4)) {
        long id, v = 0x7fffffffL;
        p = line + 4;
        id = parsenum(&p);
        bst_get_param(e, (int)id, &v);
        fprintf(out, "G %ld\n", v);
    } else if (!strncmp(line, "ph ", 3)) {
        long mode, len;
        char *buf;
        p = line + 3;
        mode = parsenum(&p);
        len = parsenum(&p);
        unescape(p);
        buf = (char *)calloc(len + 64, 1);
        bst_phonemes(e, p, (int)mode, buf, (int)len);
        fprintf(out, "P %lu\n%s", (unsigned long)strlen(buf), buf);
        free(buf);
    } else if (!strncmp(line, "ued ", 4)) {
        long len;
        char *buf, *bar;
        p = line + 4;
        len = parsenum(&p);
        unescape(p);
        bar = p;
        while (*bar && *bar != '|') bar++;
        if (*bar) *bar++ = 0;
        buf = (char *)calloc(len + 64, 1);
        bst_build_ued_entry(e, p, bar, buf, (int)len);
        fprintf(out, "U %lu\n%s", (unsigned long)strlen(buf), buf);
        free(buf);
    }
    return c != EOF;
}

static void finish(struct job *j)
{
    j->done = 1;
    fclose(j->out);
    fclose(j->in);
    bst_destroy(j->eng);
    free(j->pcm);
    free(j->line);
}

#ifdef BSTRUN_THREADS
#include <pthread.h>
static void *run_thread(void *arg)
{
    struct job *j = (struct job *)arg;
    while (step(j)) {}
    finish(j);
    return 0;
}
#endif

/* usage: bstrun SCRIPT OUT [SCRIPT OUT ...]
   With several scripts, each runs on its own engine and their commands are
   interleaved (one from each in turn), which checks that engines are
   independent.  Built with -DBSTRUN_THREADS (and -pthread), each script
   runs on its own thread instead. */
int main(int argc, char **argv)
{
    struct job *jobs;
    int nj, i, left;
    if (argc < 3 || argc % 2 == 0) {
        fprintf(stderr, "usage: bstrun SCRIPT OUT [SCRIPT OUT ...]\n");
        return 2;
    }
    nj = (argc - 1) / 2;
    jobs = (struct job *)calloc((size_t)nj, sizeof *jobs);
    if (!jobs) return 2;
    for (i = 0; i < nj; i++) {
        struct job *j = &jobs[i];
        j->in = fopen(argv[1 + 2 * i], "rb");
        j->out = fopen(argv[2 + 2 * i], "wb");
        if (!j->in || !j->out) {
            perror(argv[1 + 2 * i]);
            return 2;
        }
        j->eng = bst_create();
        if (!j->eng) return 2;
        /* The reference harness drives the DLL through bstCreate (8-bit)
           and TtsWav, which switches to 16-bit samples on its first call;
           a "bits" command before the first "say" is therefore overridden. */
        bst_set_param(j->eng, BST_PARAM_BITS, 8);
    }
#ifdef BSTRUN_THREADS
    {
        pthread_t *th = (pthread_t *)calloc((size_t)nj, sizeof *th);
        if (!th) return 2;
        for (i = 0; i < nj; i++)
            if (pthread_create(&th[i], 0, run_thread, &jobs[i])) return 2;
        for (i = 0; i < nj; i++) pthread_join(th[i], 0);
        free(th);
    }
    (void)left;
#else
    for (left = nj; left > 0;) {
        for (i = 0; i < nj; i++) {
            struct job *j = &jobs[i];
            if (j->done) continue;
            if (!step(j)) {
                finish(j);
                left--;
            }
        }
    }
#endif
    free(jobs);
    return 0;
}
