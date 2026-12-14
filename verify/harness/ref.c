/* Reference runner: executes a script against the original DLL.
   Script lines:
     set ID VALUE        -> SetParams(ID, VALUE)        (ID decimal or 0x hex)
     say TEXT            -> SayBstText(TEXT); emits "S <nbytes> <bits>\n" + audio
     ph MODE LEN TEXT    -> GetPhBuf(...)   ; emits "P <len>\n" + buffer string
     ued LEN WORD|PHON   -> BldUedEntry     ; emits "U <len>\n" + buffer string
     get ID              -> GetParams       ; emits "G <value>\n"
   Text may contain \n, \t, \\ and \xHH escapes. */
#include "mini.h"
#include "loader.h"
#ifdef HYBRID
#include "hybrid_map.h"
#endif

static int strncmp_local(const char *a, const char *b, int n) { while (n-- > 0) { if (*a != *b) return (unsigned char)*a - (unsigned char)*b; if (!*a) return 0; a++, b++; } return 0; }

typedef int (*fn_create_t)(unsigned, unsigned);
typedef int (*fn_say_t)(unsigned, const char *);
typedef int (*fn_set_t)(int, int);
typedef int (*fn_get_t)(int, int *);
typedef short (*fn_getph_t)(void *, unsigned, const char *, int, char *, int);
typedef short (*fn_ued_t)(void *, unsigned, const char *, const char *, char *, int);

static unsigned char *out; static int outn, outcap;
static void emit(const void *p, int n) {
    if (outn + n > outcap) {
        int nc = outcap ? outcap * 2 : (1 << 22); unsigned char *nb;
        while (nc < outn + n) nc *= 2;
        nb = xmalloc(nc); if (outn) memcpy(nb, out, outn); out = nb; outcap = nc;
    }
    memcpy(out + outn, p, n); outn += n;
}
static void emits(const char *s) { emit(s, strlen(s)); }
static void emitn(long v) {
    char b[24]; int i = 23, neg = v < 0; unsigned long u = neg ? -v : v; b[i] = 0;
    do { b[--i] = '0' + u % 10; u /= 10; } while (u);
    if (neg) b[--i] = '-';
    emits(b + i);
}
static int hexv(int c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static void unescape(char *s) {
    char *d = s;
    while (*s) {
        if (*s == '\\' && s[1]) {
            s++;
            if (*s == 'n') *d++ = '\n', s++;
            else if (*s == 't') *d++ = '\t', s++;
            else if (*s == 'x' && s[1] && s[2]) { *d++ = (char)(hexv(s[1]) * 16 + hexv(s[2])); s += 3; }
            else *d++ = *s++;
        } else *d++ = *s++;
    }
    *d = 0;
}
static int parsenum(char **pp) {
    char *p = *pp; int v = 0, neg = 0;
    while (*p == ' ') p++;
    if (*p == '-') neg = 1, p++;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) { p += 2; while ((*p >= '0' && *p <= '9') || ((*p | 32) >= 'a' && (*p | 32) <= 'f')) v = v * 16 + hexv(*p++); }
    else while (*p >= '0' && *p <= '9') v = v * 10 + *p++ - '0';
    if (*p == ' ') p++;
    *pp = p;
    return neg ? -v : v;
}

static unsigned char *flog; static int flogn, flogcap;
static void flog_add(const void *p, int n) {
    if (flogn + n > flogcap) {
        int nc = flogcap ? flogcap * 2 : (1 << 22); unsigned char *nb;
        while (nc < flogn + n) nc *= 2;
        nb = xmalloc(nc); if (flogn) memcpy(nb, flog, flogn); flog = nb; flogcap = nc;
    }
    memcpy(flog + flogn, p, n); flogn += n;
}
static void frame_hook(unsigned char *f) {
    flog_add("F", 1);
    flog_add(f, 17);
    ((void (*)(unsigned char *))0x1000d2a0)(f);
}
static void patch_call(unsigned int at, void *fn) {
    unsigned char *p = (unsigned char *)at;
    if (p[0] != 0xe8) die("patch: not a call");
    *(int *)(p + 1) = (int)fn - (int)(at + 5);
}

#ifdef HYBRID
static void *cov_fn[1024]; static unsigned int cov_n[1024]; static int cov_k;
void __cyg_profile_func_enter(void *fn, void *site) __attribute__((no_instrument_function));
void __cyg_profile_func_exit(void *fn, void *site) __attribute__((no_instrument_function));
void __cyg_profile_func_enter(void *fn, void *site) {
    int i;
    for (i = 0; i < cov_k; i++) if (cov_fn[i] == fn) { cov_n[i]++; return; }
    if (cov_k < 1024) { cov_fn[cov_k] = fn; cov_n[cov_k++] = 1; }
}
void __cyg_profile_func_exit(void *fn, void *site) { }
static void cov_report(const char *path) {
    unsigned char *buf = xmalloc(65536); int n = 0, k, i;
    for (k = 0; hyb_map[k].addr; k++) {
        unsigned int c = 0; const char *s = hyb_map[k].name;
        for (i = 0; i < cov_k; i++) if (cov_fn[i] == hyb_map[k].fn) c = cov_n[i];
        while (*s) buf[n++] = *s++;
        buf[n++] = ' ';
        { char t[16]; int j = 15; t[j] = 0; do { t[--j] = '0' + c % 10; c /= 10; } while (c); s = t + j; while (*s) buf[n++] = *s++; }
        buf[n++] = '\n';
    }
    write_file(path, buf, n);
}
static unsigned int parsehex(const char **pp) {
    const char *p = *pp; unsigned int v = 0;
    while ((*p >= '0' && *p <= '9') || ((*p | 32) >= 'a' && (*p | 32) <= 'f')) v = v * 16 + hexv(*p++);
    *pp = p; return v;
}
/* spec: "all" | "none" | "a,b,c" | "all-a,b" (addresses in hex, low 5 digits ok) */
static void apply_patches(const char *spec) {
    int all = 0, k, n = 0; unsigned int list[512]; int nl = 0;
    if (!strncmp_local(spec, "all", 3)) { all = 1; spec += 3; if (*spec == '-') spec++; }
    else if (!strncmp_local(spec, "none", 4)) return;
    while (*spec) {
        unsigned int a = parsehex(&spec);
        if (a < 0x10000000) a += 0x10000000;
        list[nl++] = a;
        if (*spec == ',') spec++; else if (*spec) die("bad patch spec");
    }
    for (k = 0; hyb_map[k].addr; k++) {
        int inlist = 0, j;
        for (j = 0; j < nl; j++) if (list[j] == hyb_map[k].addr) inlist = 1;
        if (all ? !inlist : inlist) {
            unsigned char *p = (unsigned char *)hyb_map[k].addr;
            p[0] = 0xe9;
            *(int *)(p + 1) = (int)hyb_map[k].fn - (int)(hyb_map[k].addr + 5);
            n++;
        }
    }
    putstr(2, "patched "); putnum(2, n); putstr(2, " functions\n");
}
#endif

int main(int argc, char **argv) {
    unsigned char *script; int n, i;
    fn_say_t say; fn_set_t setp; fn_get_t getp; fn_getph_t getph; fn_ued_t ued;
    if (argc < 4) die("usage: ref DLL SCRIPT OUT");
    dll_load(argv[1]);
#ifdef HYBRID
    if (argc > 5) apply_patches(argv[5]);
#endif
    if (!((fn_create_t)dll_export("bstCreateTts"))(0x400000, 0)) die("bstCreateTts failed");
    pump_messages();
    patch_call(0x10003fb1, frame_hook);
    patch_call(0x10003fd3, frame_hook);
    say = (fn_say_t)dll_export("SayBstText");
    setp = (fn_set_t)dll_export("SetParams");
    getp = (fn_get_t)dll_export("GetParams");
    getph = (fn_getph_t)dll_export("GetPhBuf");
    ued = (fn_ued_t)dll_export("BldUedEntry");
    n = read_file(argv[2], &script);
    if (n < 0) die("cannot read script");
    script = (unsigned char *)memcpy(xmalloc(n + 1), script, n);
    script[n] = 0;
    i = 0;
    while (i < n) {
        char *line = (char *)script + i, *p;
        while (i < n && script[i] != '\n') i++;
        script[i++] = 0;
        if (!strncmp_local(line, "say ", 4)) {
            int start = cap_len;
            p = line + 4; unescape(p);
            flog_add("U", 1);
            say(0, p);
            pump_messages();
            emits("S "); emitn(cap_len - start); emits(" "); emitn(wave_fmt_bits); emits("\n");
            emit(cap_buf + start, cap_len - start);
        } else if (!strncmp_local(line, "set ", 4)) {
            int id, v; p = line + 4; id = parsenum(&p); v = parsenum(&p);
            setp(id, v);
        } else if (!strncmp_local(line, "bits ", 5)) {
            p = line + 5;
            ((int (*)(void *, int, int))dll_export("bstSetParams"))(*(void **)0x10096a0c, 0x1001, parsenum(&p));
        } else if (!strncmp_local(line, "get ", 4)) {
            int id, v = 0x7fffffff; p = line + 4; id = parsenum(&p);
            getp(id, &v);
            emits("G "); emitn(v); emits("\n");
        } else if (!strncmp_local(line, "ph ", 3)) {
            int mode, len; char *buf;
            p = line + 3; mode = parsenum(&p); len = parsenum(&p); unescape(p);
            buf = xmalloc(len + 64); memset(buf, 0, len + 64);
            getph(*(void **)0x10096a0c, 0, p, mode, buf, len);
            emits("P "); emitn(strlen(buf)); emits("\n"); emits(buf);
        } else if (!strncmp_local(line, "ued ", 4)) {
            int len; char *buf, *bar;
            p = line + 4; len = parsenum(&p); unescape(p);
            bar = p; while (*bar && *bar != '|') bar++;
            if (*bar) *bar++ = 0;
            buf = xmalloc(len + 64); memset(buf, 0, len + 64);
            ued(*(void **)0x10096a0c, 0, p, bar, buf, len);
            emits("U "); emitn(strlen(buf)); emits("\n"); emits(buf);
        }
    }
    write_file(argv[3], out, outn);
    if (argc > 4 && strcmp(argv[4], "-")) write_file(argv[4], flog, flogn);
#ifdef HYBRID
    if (argc > 6) cov_report(argv[6]);
#endif
    return 0;
}
