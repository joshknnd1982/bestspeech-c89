#ifndef BST_SYNTH_H
#define BST_SYNTH_H
#include "bst_int.h"

struct synth_state {
    s16 k[10];      /* reflection coefficients (Q8)           0x10019000.. */
    s32 b[10];      /* lattice delay line                      0x10019028.. */
    s16 phase;      /* position in pitch period, 1/16 sample   0x10019050 */
    s16 amp;        /* excitation gain                         0x10019054 */
    int pulse;      /* index of glottal pulse in t_pulse       0x10019058 */
    s8 count;       /* pitch periods left in this frame        0x1001905c */
    s16 period;     /* pitch period, 1/16 sample               0x10019060 */
    u16 seed;       /* noise generator state                   0x10019064 */
    u8 mode;        /* excitation mode                         0x10019068 */
};


void synth_reset(CTX);
int synth_load_frame(CTX_ const u8 *f);
int synth_render(CTX_ int bits, u8 **out, u16 *remaining);

#endif
