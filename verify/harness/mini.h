/* Minimal freestanding runtime for i386 Linux (no libc). */
#ifndef MINI_H
#define MINI_H
typedef unsigned int size_t;
#define NULL ((void*)0)

int sys_write(int fd, const void *b, int n);
int sys_read(int fd, void *b, int n);
int sys_open(const char *p, int flags, int mode);
int sys_close(int fd);
void sys_exit(int code) __attribute__((noreturn));
void *sys_mmap(void *addr, size_t len, int prot, int flags, int fd, int off);

void *memcpy(void *d, const void *s, size_t n);
void *memset(void *d, int c, size_t n);
void *memmove(void *d, const void *s, size_t n);
int memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
int atoi(const char *s);

void *xmalloc(size_t n);
void xfree(void *p);

void putstr(int fd, const char *s);
void putnum(int fd, long v);
void puthex(int fd, unsigned long v);
void die(const char *msg) __attribute__((noreturn));

int read_file(const char *path, unsigned char **out);
int write_file(const char *path, const void *data, int n);
#endif
