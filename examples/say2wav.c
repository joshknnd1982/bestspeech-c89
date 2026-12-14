/*
 * say2wav.c - speak a text with the BeSTspeech library into a WAV file.
 * usage: say2wav [-8] OUT.wav "text to speak"
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bst.h"

static unsigned char *pcm;
static unsigned long n, cap;

static int collect(void *user, const unsigned char *p, unsigned long len)
{
    (void)user;
    if (n + len > cap) {
        cap = (n + len) * 2;
        pcm = (unsigned char *)realloc(pcm, cap);
        if (!pcm) return 1;     /* stop speaking */
    }
    memcpy(pcm + n, p, len);
    n += len;
    return 0;
}

static void put16(FILE *f, unsigned v) { putc(v & 0xff, f); putc((v >> 8) & 0xff, f); }
static void put32(FILE *f, unsigned long v) { put16(f, (unsigned)(v & 0xffff)); put16(f, (unsigned)(v >> 16)); }

int main(int argc, char **argv)
{
    int bits = 16, a = 1;
    FILE *f;
    bst_engine *eng;
    if (argc > 1 && !strcmp(argv[1], "-8")) bits = 8, a++;
    if (argc - a != 2) {
        fprintf(stderr, "usage: say2wav [-8] OUT.wav \"text\"\n");
        return 2;
    }
    eng = bst_create();
    if (!eng) return 1;
    bst_set_param(eng, BST_PARAM_BITS, bits);
    bst_speak(eng, argv[a + 1], collect, 0);
    bst_destroy(eng);
    f = fopen(argv[a], "wb");
    if (!f) {
        perror(argv[a]);
        return 1;
    }
    fwrite("RIFF", 1, 4, f);
    put32(f, 36 + n);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put16(f, 1);                                   /* PCM */
    put16(f, 1);                                   /* mono */
    put32(f, BST_SAMPLE_RATE);
    put32(f, (unsigned long)BST_SAMPLE_RATE * (bits / 8));
    put16(f, (unsigned)(bits / 8));
    put16(f, (unsigned)bits);
    fwrite("data", 1, 4, f);
    put32(f, n);
    if (n) fwrite(pcm, 1, n, f);
    fclose(f);
    printf("%s: %lu bytes, %.2f s\n", argv[a], n, (double)n / (bits / 8) / BST_SAMPLE_RATE);
    return 0;
}
