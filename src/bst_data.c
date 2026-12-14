/*
 * bst_data.c - hand-assembled data structures that hold pointers into the
 * generated tables (the original kept these as initialised pointer data).
 */
#include "bst_fe.h"

/* Built-in pronunciation dictionary header (0x10030898): a trie over the
   region t308b0 (nodes, auxiliary links, entry strings). */
const struct blk t_sysdict = {
    0, {0, 0, 0},
    (u8 *)t308b0,                          /* 0x100308b0 nodes */
    (u8 *)t308b0 + (0x100347b4 - 0x100308b0), /* aux (indexed backwards) */
    3634, 3735,
    (u8 *)t308b0 + (0x100347b8 - 0x100308b0)  /* entry strings */
};
