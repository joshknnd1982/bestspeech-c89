/* Load B32_TTS.DLL into a freestanding i386 Linux process with stub Win32 APIs.
   All engine audio passed to waveOutWrite is captured in memory. */
#include "mini.h"
#include "loader.h"

#define WINAPI __attribute__((stdcall))
typedef unsigned int DWORD;
typedef unsigned short WORD;

#define IMAGE_BASE 0x10000000u
#define IMAGE_SIZE 0x9f000u

/* ---------- captured output ---------- */
unsigned char *cap_buf;
int cap_len, cap_cap;
int cap_writes;
int wave_fmt_bits, wave_fmt_rate, wave_fmt_ch;

static void cap_add(const void *p, int n) {
    if (cap_len + n > cap_cap) {
        int nc = cap_cap ? cap_cap * 2 : (1 << 20);
        unsigned char *nb;
        while (nc < cap_len + n) nc *= 2;
        nb = xmalloc(nc);
        if (cap_len) memcpy(nb, cap_buf, cap_len);
        cap_buf = nb; cap_cap = nc;
    }
    memcpy(cap_buf + cap_len, p, n);
    cap_len += n;
}

/* ---------- message queue ---------- */
typedef struct { DWORD hwnd, msg, wp, lp, time, x, y; } MSG;
static MSG mq[256];
static int mq_head, mq_tail;
static DWORD wndproc_addr;
static void post(DWORD hwnd, DWORD msg, DWORD wp, DWORD lp) {
    MSG *m = &mq[mq_tail & 255];
    m->hwnd = hwnd; m->msg = msg; m->wp = wp; m->lp = lp;
    mq_tail++;
}

/* ---------- stubs ---------- */
static int trace_calls;
#define TR(name) do { if (trace_calls) { putstr(2, "[api] " name "\n"); } } while (0)

static WINAPI void s_ExitProcess(DWORD c) { TR("ExitProcess"); sys_exit(c); }
static WINAPI int s_MultiByteToWideChar(DWORD cp, DWORD fl, const char *s, int n, WORD *w, int wn) {
    int i; TR("MultiByteToWideChar");
    if (n < 0) n = strlen(s) + 1;
    if (!wn) return n;
    for (i = 0; i < n && i < wn; i++) w[i] = (unsigned char)s[i];
    return i;
}
static WINAPI int s_WideCharToMultiByte(DWORD cp, DWORD fl, const WORD *w, int n, char *s, int sn, const char *def, int *used) {
    int i; TR("WideCharToMultiByte");
    if (n < 0) { n = 0; while (w[n]) n++; n++; }
    if (!sn) return n;
    for (i = 0; i < n && i < sn; i++) s[i] = (char)w[i];
    if (used) *used = 0;
    return i;
}
static WINAPI int s_SetEnvironmentVariableA(const char *a, const char *b) { TR("SetEnv"); return 1; }
static WINAPI DWORD s_GetTimeZoneInformation(void *tz) { TR("GetTZ"); memset(tz, 0, 172); return 0; }
static WINAPI void s_GetLocalTime(WORD *st) {
    TR("GetLocalTime");
    st[0] = 1996; st[1] = 1; st[2] = 1; st[3] = 1; st[4] = 0; st[5] = 0; st[6] = 0; st[7] = 0;
}
static WINAPI int s_CloseHandle(DWORD h) { return 1; }
static WINAPI int s_FlushFileBuffers(DWORD h) { return 1; }
static WINAPI DWORD s_LocalAlloc(DWORD fl, DWORD n) { TR("LocalAlloc"); return (DWORD)xmalloc(n ? n : 1); }
static WINAPI DWORD s_LocalFree(DWORD h) { return 0; }
static WINAPI DWORD s_LocalLock(DWORD h) { return h; }
static WINAPI int s_LocalUnlock(DWORD h) { return 0; }
static WINAPI DWORD s_GlobalAlloc(DWORD fl, DWORD n) { TR("GlobalAlloc"); return (DWORD)xmalloc(n ? n : 1); }
static WINAPI DWORD s_GlobalFree(DWORD h) { return 0; }
static WINAPI DWORD s_GlobalLock(DWORD h) { return h; }
static WINAPI int s_GlobalUnlock(DWORD h) { return 0; }
static DWORD tls[64]; static int tls_n;
static WINAPI DWORD s_TlsAlloc(void) { TR("TlsAlloc"); return tls_n++; }
static WINAPI int s_TlsFree(DWORD i) { return 1; }
static WINAPI DWORD s_TlsGetValue(DWORD i) { return tls[i]; }
static WINAPI int s_TlsSetValue(DWORD i, DWORD v) { tls[i] = v; return 1; }
static WINAPI void s_CritNop(void *c) { }
static WINAPI DWORD s_SetFilePointer(DWORD h, int d, int *hi, DWORD m) { return 0; }
static char envblk[4];
static WINAPI char *s_GetEnvironmentStrings(void) { TR("GetEnv"); return envblk; }
static char cmdline[] = "harness.exe";
static WINAPI char *s_GetCommandLineA(void) { return cmdline; }
static WINAPI DWORD s_GetVersion(void) { return 0x0A280105; }
static WINAPI DWORD s_GetProcAddress(DWORD m, const char *n) { TR("GetProcAddress"); return 0; }
static WINAPI DWORD s_GetModuleHandleA(const char *n) { TR("GetModuleHandleA"); return 0; }
static WINAPI int s_SetStdHandle(DWORD a, DWORD b) { return 1; }
static WINAPI DWORD s_GetCurrentThreadId(void) { return 1; }
static WINAPI DWORD s_GetLastError(void) { return 0; }
static WINAPI DWORD s_GetOEMCP(void) { return 437; }
static WINAPI DWORD s_GetACP(void) { return 1252; }
static WINAPI int s_GetCPInfo(DWORD cp, unsigned char *ci) { memset(ci, 0, 20); ci[0] = 1; ci[4] = '?'; return 1; }
static WINAPI DWORD s_VirtualAlloc(DWORD addr, DWORD n, DWORD type, DWORD prot) {
    TR("VirtualAlloc");
    if (addr && !(type & 0x2000)) return addr; /* commit inside a reservation */
    { void *p = sys_mmap(0, (n + 0xfff) & ~0xfffu, 3, 0x22, -1, 0); return (DWORD)p; }
}
static WINAPI int s_VirtualFree(DWORD a, DWORD n, DWORD t) { return 1; }
static WINAPI DWORD s_GetModuleFileNameA(DWORD m, char *b, DWORD n) { strcpy(b, "B32_TTS.DLL"); return 11; }
static WINAPI DWORD s_GetStdHandle(DWORD n) { return (DWORD)-1; }
static WINAPI DWORD s_GetFileType(DWORD h) { return 0; }
static WINAPI void s_GetStartupInfoA(void *si) { memset(si, 0, 68); *(DWORD *)si = 68; }
static WINAPI int s_WriteFile(DWORD h, const void *b, DWORD n, DWORD *w, void *o) {
    sys_write(2, b, n); if (w) *w = n; return 1;
}
/* USER32 */
static WINAPI DWORD s_DefWindowProcA(DWORD h, DWORD m, DWORD w, DWORD l) { return 0; }
static WINAPI WORD s_RegisterClassA(DWORD *wc) { TR("RegisterClassA"); wndproc_addr = wc[1]; return 1; }
static WINAPI DWORD s_CreateWindowExA(DWORD ex, const char *cls, const char *nm, DWORD st, int x, int y, int w, int h, DWORD par, DWORD menu, DWORD inst, void *p) {
    TR("CreateWindowExA"); return 0x1234;
}
static WINAPI int s_MessageBeep(DWORD t) { TR("MessageBeep"); return 1; }
static WINAPI int s_PeekMessageA(MSG *m, DWORD h, DWORD a, DWORD b, DWORD rm) {
    if (mq_head == mq_tail) return 0;
    *m = mq[mq_head & 255];
    if (rm & 1) mq_head++;
    return 1;
}
static WINAPI int s_TranslateMessage(MSG *m) { return 0; }
typedef WINAPI DWORD (*wndproc_t)(DWORD, DWORD, DWORD, DWORD);
static WINAPI DWORD s_DispatchMessageA(MSG *m) {
    if (!wndproc_addr) die("dispatch with no wndproc");
    return ((wndproc_t)wndproc_addr)(m->hwnd, m->msg, m->wp, m->lp);
}
/* WINMM */
typedef struct { char *lpData; DWORD len, rec, user, flags, loops; void *next; DWORD res; } WAVEHDR;
static DWORD wo_hwnd;
static WINAPI DWORD s_waveOutOpen(DWORD *ph, DWORD dev, WORD *fmt, DWORD cb, DWORD inst, DWORD fl) {
    TR("waveOutOpen");
    wave_fmt_ch = fmt[1]; wave_fmt_rate = *(DWORD *)(fmt + 2); wave_fmt_bits = fmt[7];
    if (ph) *ph = 0x5678;
    wo_hwnd = cb;
    return 0;
}
static WINAPI DWORD s_waveOutPrepareHeader(DWORD h, WAVEHDR *w, DWORD n) { w->flags |= 2; return 0; }
static WINAPI DWORD s_waveOutUnprepareHeader(DWORD h, WAVEHDR *w, DWORD n) { w->flags &= ~2u; return 0; }
static WINAPI DWORD s_waveOutWrite(DWORD h, WAVEHDR *w, DWORD n) {
    cap_add(w->lpData, w->len);
    cap_writes++;
    w->flags |= 1;
    post(wo_hwnd, 0x3bd, h, (DWORD)w);
    return 0;
}
static WINAPI DWORD s_waveOutReset(DWORD h) { TR("waveOutReset"); return 0; }
static WINAPI DWORD s_waveOutClose(DWORD h) { TR("waveOutClose"); post(wo_hwnd, 0x3bc, h, 0); return 0; }

static const struct { const char *name; void *fn; } stubs[] = {
    {"ExitProcess", s_ExitProcess}, {"MultiByteToWideChar", s_MultiByteToWideChar},
    {"SetEnvironmentVariableA", s_SetEnvironmentVariableA}, {"GetTimeZoneInformation", s_GetTimeZoneInformation},
    {"GetLocalTime", s_GetLocalTime}, {"CloseHandle", s_CloseHandle}, {"FlushFileBuffers", s_FlushFileBuffers},
    {"LocalFree", s_LocalFree}, {"LocalUnlock", s_LocalUnlock}, {"LocalLock", s_LocalLock}, {"LocalAlloc", s_LocalAlloc},
    {"GlobalFree", s_GlobalFree}, {"GlobalLock", s_GlobalLock}, {"GlobalAlloc", s_GlobalAlloc}, {"GlobalUnlock", s_GlobalUnlock},
    {"TlsGetValue", s_TlsGetValue}, {"TlsFree", s_TlsFree}, {"TlsSetValue", s_TlsSetValue}, {"TlsAlloc", s_TlsAlloc},
    {"LeaveCriticalSection", s_CritNop}, {"EnterCriticalSection", s_CritNop}, {"DeleteCriticalSection", s_CritNop},
    {"InitializeCriticalSection", s_CritNop}, {"SetFilePointer", s_SetFilePointer},
    {"GetEnvironmentStrings", s_GetEnvironmentStrings}, {"GetCommandLineA", s_GetCommandLineA}, {"GetVersion", s_GetVersion},
    {"WideCharToMultiByte", s_WideCharToMultiByte}, {"GetProcAddress", s_GetProcAddress}, {"GetModuleHandleA", s_GetModuleHandleA},
    {"SetStdHandle", s_SetStdHandle}, {"GetCurrentThreadId", s_GetCurrentThreadId}, {"GetLastError", s_GetLastError},
    {"GetOEMCP", s_GetOEMCP}, {"VirtualFree", s_VirtualFree}, {"VirtualAlloc", s_VirtualAlloc},
    {"GetModuleFileNameA", s_GetModuleFileNameA}, {"GetACP", s_GetACP}, {"GetCPInfo", s_GetCPInfo},
    {"GetStdHandle", s_GetStdHandle}, {"GetFileType", s_GetFileType}, {"GetStartupInfoA", s_GetStartupInfoA},
    {"WriteFile", s_WriteFile},
    {"DefWindowProcA", s_DefWindowProcA}, {"RegisterClassA", s_RegisterClassA}, {"CreateWindowExA", s_CreateWindowExA},
    {"MessageBeep", s_MessageBeep}, {"PeekMessageA", s_PeekMessageA}, {"TranslateMessage", s_TranslateMessage},
    {"DispatchMessageA", s_DispatchMessageA},
    {"waveOutReset", s_waveOutReset}, {"waveOutClose", s_waveOutClose}, {"waveOutPrepareHeader", s_waveOutPrepareHeader},
    {"waveOutWrite", s_waveOutWrite}, {"waveOutUnprepareHeader", s_waveOutUnprepareHeader}, {"waveOutOpen", s_waveOutOpen},
    {0, 0}
};

#define RD16(p) (*(unsigned short *)(p))
#define RD32(p) (*(unsigned int *)(p))

void *dll_export(const char *name) {
    unsigned char *b = (unsigned char *)IMAGE_BASE;
    unsigned int pe = RD32(b + 0x3c), ed = RD32(b + pe + 0x78);
    unsigned int nnames = RD32(b + ed + 24), afn = RD32(b + ed + 28), anm = RD32(b + ed + 32), aord = RD32(b + ed + 36);
    unsigned int i;
    for (i = 0; i < nnames; i++) {
        if (!strcmp((char *)b + RD32(b + anm + 4 * i), name))
            return b + RD32(b + afn + 4 * RD16(b + aord + 2 * i));
    }
    die(name);
}

typedef WINAPI int (*dllmain_t)(DWORD, DWORD, DWORD);

void dll_load(const char *path) {
    unsigned char *f, *b;
    int n = read_file(path, &f);
    unsigned int pe, nsec, i, imp, sh;
    if (n <= 0) die("cannot read dll");
    b = sys_mmap((void *)IMAGE_BASE, IMAGE_SIZE, 7, 0x32 /* PRIVATE|ANON|FIXED */, -1, 0);
    if (b != (unsigned char *)IMAGE_BASE) die("cannot map image base");
    pe = RD32(f + 0x3c);
    nsec = RD16(f + pe + 6);
    sh = pe + 24 + RD16(f + pe + 20);
    memcpy(b, f, RD32(f + pe + 0x54));
    for (i = 0; i < nsec; i++) {
        unsigned char *s = f + sh + 40 * i;
        unsigned int va = RD32(s + 12), rawsz = RD32(s + 16), rawptr = RD32(s + 20);
        if (rawsz && rawptr) memcpy(b + va, f + rawptr, rawsz);
    }
    imp = RD32(b + pe + 0x80);
    for (; RD32(b + imp + 12); imp += 20) {
        unsigned int olt = RD32(b + imp), ft = RD32(b + imp + 16);
        for (i = 0; RD32(b + olt + 4 * i); i++) {
            const char *nm = (char *)b + RD32(b + olt + 4 * i) + 2;
            int k;
            for (k = 0; stubs[k].name; k++) if (!strcmp(stubs[k].name, nm)) break;
            if (!stubs[k].name) die(nm);
            *(unsigned int *)(b + ft + 4 * i) = (unsigned int)stubs[k].fn;
        }
    }
    if (!((dllmain_t)(b + RD32(b + pe + 0x28)))(IMAGE_BASE, 1, 0)) die("DllMain failed");
}

void pump_messages(void) {
    MSG m;
    while (s_PeekMessageA(&m, 0, 0, 0, 1)) s_DispatchMessageA(&m);
}
