#ifndef LOADER_H
#define LOADER_H
extern unsigned char *cap_buf;
extern int cap_len, cap_writes;
extern int wave_fmt_bits, wave_fmt_rate, wave_fmt_ch;
void dll_load(const char *path);
void *dll_export(const char *name);
void pump_messages(void);
#endif
