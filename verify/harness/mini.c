#include "mini.h"

static int sc(int n, int a, int b, int c) {
    int r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
int sys_write(int fd, const void *b, int n) { return sc(4, fd, (int)b, n); }
int sys_read(int fd, void *b, int n) { return sc(3, fd, (int)b, n); }
int sys_open(const char *p, int flags, int mode) { return sc(5, (int)p, flags, mode); }
int sys_close(int fd) { return sc(6, fd, 0, 0); }
void sys_exit(int code) { sc(252, code, 0, 0); for (;;) ; }

void *sys_mmap(void *addr, size_t len, int prot, int flags, int fd, int off) {
    /* old_mmap (90) takes a pointer to an argument block */
    int args[6];
    args[0] = (int)addr; args[1] = (int)len; args[2] = prot; args[3] = flags; args[4] = fd; args[5] = off;
    return (void *)sc(90, (int)args, 0, 0);
}

void *memcpy(void *d, const void *s, size_t n) { char *dd = d; const char *ss = s; while (n--) *dd++ = *ss++; return d; }
void *memset(void *d, int c, size_t n) { char *dd = d; while (n--) *dd++ = (char)c; return d; }
void *memmove(void *d, const void *s, size_t n) {
    char *dd = d; const char *ss = s;
    if (dd < ss) while (n--) *dd++ = *ss++;
    else { dd += n; ss += n; while (n--) *--dd = *--ss; }
    return d;
}
int memcmp(const void *a, const void *b, size_t n) {
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++) if (*x != *y) return *x - *y;
    return 0;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (unsigned char)*a - (unsigned char)*b; }
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) ; return r; }
int atoi(const char *s) { int neg = 0, v = 0; if (*s == '-') neg = 1, s++; while (*s >= '0' && *s <= '9') v = v * 10 + *s++ - '0'; return neg ? -v : v; }

/* Bump allocator with size header; free is a no-op except for reuse of the last block. */
static unsigned char *heap_cur, *heap_end;
void *xmalloc(size_t n) {
    unsigned char *p;
    n = (n + 15) & ~15u;
    if (!heap_cur || heap_cur + n + 16 > heap_end) {
        size_t sz = 64u << 20;
        if (n + 16 > sz) sz = (n + 16 + 0xfffff) & ~0xfffffu;
        heap_cur = sys_mmap(0, sz, 3, 0x22, -1, 0);
        if ((int)heap_cur < 0 && (int)heap_cur > -4096) die("mmap failed");
        heap_end = heap_cur + sz;
    }
    p = heap_cur;
    *(size_t *)p = n;
    heap_cur += n + 16;
    memset(p + 16, 0, n);
    return p + 16;
}
void xfree(void *p) { (void)p; }

void putstr(int fd, const char *s) { sys_write(fd, s, strlen(s)); }
void putnum(int fd, long v) {
    char b[24]; int i = 23; int neg = v < 0; unsigned long u = neg ? -v : v;
    b[i] = 0;
    do { b[--i] = '0' + u % 10; u /= 10; } while (u);
    if (neg) b[--i] = '-';
    putstr(fd, b + i);
}
void puthex(int fd, unsigned long v) {
    char b[12]; int i = 11; b[i] = 0;
    do { b[--i] = "0123456789abcdef"[v & 15]; v >>= 4; } while (v);
    putstr(fd, b + i);
}
void die(const char *msg) { putstr(2, "fatal: "); putstr(2, msg); putstr(2, "\n"); sys_exit(99); }

int read_file(const char *path, unsigned char **out) {
    int fd = sys_open(path, 0, 0), cap = 1 << 16, n = 0, r;
    unsigned char *buf;
    if (fd < 0) return -1;
    buf = xmalloc(cap);
    for (;;) {
        if (n == cap) { unsigned char *nb = xmalloc(cap * 2); memcpy(nb, buf, n); buf = nb; cap *= 2; }
        r = sys_read(fd, buf + n, cap - n);
        if (r <= 0) break;
        n += r;
    }
    sys_close(fd);
    *out = buf;
    return n;
}
int write_file(const char *path, const void *data, int n) {
    int fd = sys_open(path, 0x241 /* O_WRONLY|O_CREAT|O_TRUNC */, 0644), w = 0, r;
    if (fd < 0) return -1;
    while (w < n) { r = sys_write(fd, (const char *)data + w, n - w); if (r <= 0) break; w += r; }
    sys_close(fd);
    return w;
}
