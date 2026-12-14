# Engine globals: G(name, address, ctype, count=None, init=None)
# Names are g + low 5 hex digits of the original address.

# ---- input text & stream ----
G('g1c004', 0x1001c004, 'struct blk *')               # active pronunciation dictionary
G('g1c040', 0x1001c040, 'u8', 0x400)          # input character buffer (records stored from the top)
G('g1b6e8', 0x1001b6e8, 'u8 *')               # current char position in g1c040
G('g1b624', 0x1001b624, 'u8 *')               # start of current word in g1c040
G('g1b63c', 0x1001b63c, 'u8 *')               # end of g1c040 (record area top)
G('g1b464', 0x1001b464, 'u8 *')               # lowest command record
G('g1b400', 0x1001b400, 'u8 *')               # current command record
G('g1a6a4', 0x1001a6a4, 's16')                # pushed-back char count
G('g1b62c', 0x1001b62c, 'u8')
G('g19304', 0x10019304, 'u8')
G('g1c01e', 0x1001c01e, 'u8')                 # length of command text just parsed
G('g1c44e', 0x1001c44e, 's16')                # recursion guard for escape parser

# ---- phoneme text output (GetPhBuf / ~p) ----
G('g1b7a0', 0x1001b7a0, 'u8', 0x800)
G('g1bfa0', 0x1001bfa0, 's16')
G('g1bfc1', 0x1001bfc1, 'u8')
G('g1a6b8', 0x1001a6b8, 'u8')
G('g192dd', 0x100192dd, 'u8')                 # 0 text, 1 phoneme input, 2 'x' mode

# ---- frame being built ----
G('g19a30', 0x10019a30, 'u8', 17)
G('g19a80', 0x10019a80, 'u16')
G('g1c020', 0x1001c020, 's16')                # debug flags (~o 2)
G('g19396', 0x10019396, 's16')

# ---- command-controlled settings ----
G('g19308', 0x10019308, 's16')
G('g19398', 0x10019398, 's16')                # param 0x102 + 0x10
G('g1939c', 0x1001939c, 's16')                # param 0x103 - 0x12
G('g19a5a', 0x10019a5a, 's16')
G('g1bfd0', 0x1001bfd0, 's16', 16)
G('g1a988', 0x1001a988, 's16')
G('g1b474', 0x1001b474, 's16')
G('g1c452', 0x1001c452, 's16')
G('g1b632', 0x1001b632, 's16')
G('g1b634', 0x1001b634, 's16')
G('g1b636', 0x1001b636, 's16')
G('g1b46d', 0x1001b46d, 'u8')
G('g1bff9', 0x1001bff9, 'u8')
G('g1bff2', 0x1001bff2, 'u8')
G('g1b6ee', 0x1001b6ee, 'u8')
G('g1a8b2', 0x1001a8b2, 'u8')
G('g1a8b3', 0x1001a8b3, 'u8')
G('g1bff8', 0x1001bff8, 'u8')
G('g1bfc4', 0x1001bfc4, 'u8')
G('g1b638', 0x1001b638, 'u8')
G('g1c442', 0x1001c442, 'u8')
G('g1e3b4', 0x1001e3b4, 'u8')
G('g19a64', 0x10019a64, 'u8')
G('g193a0', 0x100193a0, 'u8')
G('g1bffa', 0x1001bffa, 's16')
G('g19a62', 0x10019a62, 's16')
G('g1c450', 0x1001c450, 'u8')
G('g1b404', 0x1001b404, 'u8')
G('g19324', 0x10019324, 'u8')
G('g1b620', 0x1001b620, 'u8')
G('g1bfa8', 0x1001bfa8, 'u8')
G('g1b462', 0x1001b462, 'u8')
G('g1c01b', 0x1001c01b, 'u8')
G('g1b450', 0x1001b450, 's16', 9)
G('g1b680', 0x1001b680, 's16', 14)

# ---- number words ----
G('g1b630', 0x1001b630, 'u8')
G('g1a6a8', 0x1001a6a8, 'u8')
G('g1a6a9', 0x1001a6a9, 'u8')
G('g1a6aa', 0x1001a6aa, 'u8')

# ---- user dictionary blocks ----
G('g1b410', 0x1001b410, 'struct blk')
G('g1b770', 0x1001b770, 'struct blk *')
G('g1c01d', 0x1001c01d, 'u8')
G('g1b6f4', 0x1001b6f4, 'u8 *')
G('g1b6f0', 0x1001b6f0, 'u8 *')
G('g1a990', 0x1001a990, 'u8', 0xa6a)
G('g1c460', 0x1001c460, 'u8', 8000)

# ---- phoneme / prosody records ----
G('g1b438', 0x1001b438, 'struct rec6')
G('g1b768', 0x1001b768, 'struct rec6')
G('g1b428', 0x1001b428, 'struct rec8')
G('g192e0', 0x100192e0, 's16')
G('g1c014', 0x1001c014, 's16')
G('g1b46a', 0x1001b46a, 's16')
G('g1c012', 0x1001c012, 's16')
G('g19a70', 0x10019a70, 's16')
G('g1bff4', 0x1001bff4, 's16')
G('g1b764', 0x1001b764, 's16')
G('g193b0', 0x100193b0, 'struct rec8', 207)
G('g1c000', 0x1001c000, 's16')
G('g19a90', 0x10019a90, 'u8', 0x203 * 6)
G('g1a6c0', 0x1001a6c0, 'u8', 0x52 * 6)
G('g1b702', 0x1001b702, 's16')
G('g1b700', 0x1001b700, 's16')
G('g1b62e', 0x1001b62e, 's16')
G('g19a60', 0x10019a60, 's16')

# ---- segment / frame generation ----
G('g1b476', 0x1001b476, 's16')
G('g1b766', 0x1001b766, 's16')
G('g1b780', 0x1001b780, 's16', 10)
G('g192f0', 0x100192f0, 's16', 10)
G('g1e3bc', 0x1001e3bc, 'u8')
G('g1b670', 0x1001b670, 'u8 *')
G('g1c44a', 0x1001c44a, 's16')
G('g1e3ac', 0x1001e3ac, 's32')
G('g1c016', 0x1001c016, 's16')
G('g1c448', 0x1001c448, 's16')
G('g1c446', 0x1001c446, 's16')
G('g1b468', 0x1001b468, 's16')
G('g1c034', 0x1001c034, 's16')
G('g1a8b6', 0x1001a8b6, 's16')
G('g1a8ce', 0x1001a8ce, 's16')
G('g1b424', 0x1001b424, 's16')
G('g1bfff', 0x1001bfff, 'u8')                 # abort flag

# ---- number reading ----
G('g1a6a6', 0x1001a6a6, 'u8')                 # pending currency symbol
G('g1c443', 0x1001c443, 'u8')
G('g19a66', 0x10019a66, 's16')
G('g1939b', 0x1001939b, 'u8')

# ---- digit buffer 0x1001e64f..0x1001e669 (overruns into e666/e668 are real) ----
G('g1a8b4', 0x1001a8b4, 'u8')

# ---- user dictionary lookup ----
G('g1c444', 0x1001c444, 'u16')
G('g1e3a4', 0x1001e3a4, 'u8 *')
G('g1e3a8', 0x1001e3a8, 'u8 *')
G('g1939e', 0x1001939e, 's16')
G('g1a6b4', 0x1001a6b4, 'u8')

# ---- tokenizer ----
G('g1b704', 0x1001b704, 'u8', 0x60)            # segment ring: 12 x {seg[5], pad, s16 dur}
G('g1b6e4', 0x1001b6e4, 'u8')
G('g1b6a0', 0x1001b6a0, 'u8', 0x42)            # dictionary expansion buffer (writes may reach [0x40])

# ---- frame construction ----
G('g1bfc2', 0x1001bfc2, 's16')
G('g19310', 0x10019310, 's16', 10)            # smoothed reflection coefficients
G('g19a5c', 0x10019a5c, 'u16')                # amplitude (8.8)
G('g19a84', 0x10019a84, 's16')
G('g1b798', 0x1001b798, 'u8', 6)

# ---- tokenizer state ----
G('g1b433', 0x1001b433, 'u8')
G('g1c010', 0x1001c010, 's16')                # 0xff text mode, 0xfe phoneme mode
G('g1b676', 0x1001b676, 's16')                # read position in g1b7a0
G('g1b440', 0x1001b440, 'u8')                 # end of input reached
G('g1a6a2', 0x1001a6a2, 'u8')                 # tokenizer state
G('g1a8d0', 0x1001a8d0, 'u8', 0x41)           # user dictionary expansion buffer
G('g1e3a0', 0x1001e3a0, 'u8', 4)
G('g19330', 0x10019330, 'u8', 0x66)           # current token

# ---- item manager / main loop (fe_i.c) ----
G('g192de', 0x100192de, 'u8')
G('g19306', 0x10019306, 's16')
G('g1939a', 0x1001939a, 'u8')                 # ~z clause mode
G('g193a1', 0x100193a1, 'u8')
G('g19a58', 0x10019a58, 'u8')
G('g19a59', 0x10019a59, 'u8')
G('g19a5e', 0x10019a5e, 'u8')
G('g19a74', 0x10019a74, 'u8 *')               # write pointer in g1e3bd
G('g1a6ae', 0x1001a6ae, 's16')
G('g1a6b0', 0x1001a6b0, 's16')
G('g1a6b2', 0x1001a6b2, 's16')
G('g1a8b8', 0x1001a8b8, 's16')
G('g1a8c0', 0x1001a8c0, 's16', 7)
G('g1a911', 0x1001a911, 'u8')
G('g1b3fc', 0x1001b3fc, 's16')
G('g1b43e', 0x1001b43e, 'u16')               # suffix flags of current word
G('g1b480', 0x1001b480, 's16')                # item ring byte count
G('g1b482', 0x1001b482, 's16')                # ring read index
G('g1b484', 0x1001b484, 's16')                # ring write index
G('g1b486', 0x1001b486, 'u8')                 # descriptor count
G('g1b487', 0x1001b487, 'u8')                 # descriptor read index
G('g1b488', 0x1001b488, 'u8')                 # descriptor write index
G('g1b489', 0x1001b489, 'u8')
G('g1b48a', 0x1001b48a, 'u8')
G('g1b48b', 0x1001b48b, 'u8')
G('g1b48c', 0x1001b48c, 's16')
G('g1b48e', 0x1001b48e, 'u16')
G('g1b490', 0x1001b490, 'u8', 300)            # item ring bytes
G('g1b5bc', 0x1001b5bc, 'u8', 100)            # item descriptors [20][5]
G('g1b674', 0x1001b674, 'u8')
G('g1b69c', 0x1001b69c, 's16')
G('g1bfc0', 0x1001bfc0, 'u8')
G('g1bff0', 0x1001bff0, 'u16')
G('g1bff6', 0x1001bff6, 'u16')
G('g1bffc', 0x1001bffc, 's16')
G('g1c008', 0x1001c008, 'u8')
G('g1c00a', 0x1001c00a, 's16')
G('g1c018', 0x1001c018, 's16')
G('g1c01a', 0x1001c01a, 'u8')
G('g1c01c', 0x1001c01c, 'u8')
G('g1c028', 0x1001c028, 'u8', 6)
G('g1c036', 0x1001c036, 'u8')
G('g1c440', 0x1001c440, 's16')
G('g1e3b0', 0x1001e3b0, 'u8 *')               # pointer into g1e3bd
G('g1e3b8', 0x1001e3b8, 'const u8 *')         # input text pointer
# Phoneme record buffer (g1e3c0 = g1e3bd+3) and the variables that follow it
# in the original's memory.  Scans of the buffer can run past its end, so the
# whole range is kept as one byte array with the original layout (bst_fe.h).
G('g1e3bd', 0x1001e3bd, 'u8', 0x12b3)        # up to 0x1001f670: unused (zero) memory follows

# ---- prosody / phoneme-buffer analysis (fe_k.c) ----
G('g19a48', 0x10019a48, 's16')                # base pitch (Hz)
G('g19a4a', 0x10019a4a, 's16')
G('g19a4c', 0x10019a4c, 's8')
G('g19a4e', 0x10019a4e, 's16')
G('g19a50', 0x10019a50, 'u8')
G('g19a51', 0x10019a51, 'u8')
G('g19a54', 0x10019a54, 'struct item')
G('g19a68', 0x10019a68, 'struct item')
G('g19a6c', 0x10019a6c, 'struct item')
G('g19a7c', 0x10019a7c, 'struct item')
G('g1c00c', 0x1001c00c, 'struct item')
G('g1c030', 0x1001c030, 'struct item')
G('g1a6b6', 0x1001a6b6, 's16')
G('g1b3fa', 0x1001b3fa, 's16')
G('g1b46c', 0x1001b46c, 'u8')
G('g1b470', 0x1001b470, 'struct item')   # current stress digit item (c = 0..9)
G('g1b478', 0x1001b478, 'u8')
G('g1b628', 0x1001b628, 'struct item')
G('g1b640', 0x1001b640, 's16')
G('g1b650', 0x1001b650, 's16', 14)            # pitch contour points
G('g1b66c', 0x1001b66c, 's16')                # pushed-back input char
G('g1b6e2', 0x1001b6e2, 's16')
G('g1bffe', 0x1001bffe, 'u8')
# .data variables (API state)
G('g9627c', 0x1009627c, 'u8 *')               # GetPhBuf output buffer
G('g96280', 0x10096280, 's16')                # GetPhBuf output position
G('g96284', 0x10096284, 's16')                # GetPhBuf output size
G('g96288', 0x10096288, 'u16')                # text input flags (1: tabs/newlines as breaks, 2: no 8-bit map)
G('g962b4', 0x100962b4, 's16')

# ---- letter-to-sound, morphology, dictionary-by-length (fe_l.c) ----
G('g192dc', 0x100192dc, 'u8')
G('g19a72', 0x10019a72, 's16')
G('g19a82', 0x10019a82, 'u8')                 # suffix flags (0x80 ed, 0x40 ing, 0x20 ly, 0x10 s, 0x08 's)
G('g1a6ac', 0x1001a6ac, 's16')                # vowel letter count of the word
G('g1a6ba', 0x1001a6ba, 's16')
G('g1a912', 0x1001a912, 's16')                # phoneme bytes in the word token
G('g1a920', 0x1001a920, 'u8', 0x70)           # "_word__" letter buffer
G('g1b430', 0x1001b430, 's16')
G('g1b432', 0x1001b432, 'u8')
G('g1b6ec', 0x1001b6ec, 's16')                # letter position in g1a920
G('g1bfa4', 0x1001bfa4, 'u8 *')               # word token being converted
G('g1bfb0', 0x1001bfb0, 'u8', 16)             # current rule string
G('g1c037', 0x1001c037, 'u8')
G('g1c44c', 0x1001c44c, 's16')
G('g19a78', 0x10019a78, 's16')                # clause intonation type (0x0e + ~X digit)
