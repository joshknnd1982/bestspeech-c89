#ifndef HYBRID_MAP_H
#define HYBRID_MAP_H
struct hyb_entry { unsigned int addr; void *fn; const char *name; };
extern const struct hyb_entry hyb_map[];
#endif
