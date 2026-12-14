# Table specification for gentab.py: table(name, address, count, type, comment)

# ---- synthesiser back end ----
table('t_pulse', 0x10020288, 8 * 160, 's16', 'glottal pulse shapes, 8 voices x 160 (1/16-sample steps); noise table overlaps voice 2')
table('t_noise', 0x10020608, 32, 's16', 'noise excitation values')
table('t_amp', 0x10020c88, 256, 's16', 'amplitude byte -> linear gain')

# ---- C runtime ----
table('t_ctype', 0x10096c60, 257, 'u16', 'MSVC "C" locale ctype table (index c+1)')

# ---- front end, region A ----
table('t20000', 0x10020000, 257, 's16', 'loudness contribution per coefficient byte')
table('t21420', 0x10021420, 16, 's16', 'default rate table')
table('t21020', 0x10021020, 256, 'u8', 'character class flags')

# ---- front end, region B ----
table('t22284', 0x10022284, 28700, 's8', 'reflection coefficient targets: 7 voices x 410 entries x 10')
table('t292a0', 0x100292a0, 0x2d508 - 0x292a0, 'u8', 'phoneme segment descriptions')
table('t2d508', 0x1002d508, (0x2e770 - 0x2d508) // 2, 'u16', 'phoneme -> offset in t292a0')
table('t21220', 0x10021220, 256, 'u8', 'char -> class')
table('t21440', 0x10021440, 16, 'u8', 'segment flag table')
table('d96048', 0x10096048, 0x9b8, 'u8', 'constant strings in .data: words and phoneme sequences')
ptrtable('t2e770', 0x1002e770, 41, 'd96048', 'phoneme string pointers')
ptrtable('t2edf8', 0x1002edf8, 112, 'd96048', 'number words: digit/tens/teens by ASCII code, magnitudes at +78')
table('t2101f', 0x1002101f, 257, 'u8', 'character class flags, index c+1 (c = -1..255)')
table('t308b0', 0x100308b0, 0x37638 - 0x308b0, 'u8', 'built-in dictionary trie and entries')
table('t20208', 0x10020208, 256, 's16', 'log table')
table('t20408', 0x10020408, 256, 's16', 'exp table')
table('t216c8', 0x100216c8, 256, 'u8', 'phoneme code flags (+ following bytes for c >= 0x80)')
table('t21648', 0x10021648, 256, 'u8', 'phoneme class flags (0x80 = vowel), followed by t216c8')
ptrtable('t2ebd0', 0x1002ebd0, 138, 'd96048', 'character names')
table('t20f80', 0x10020f80, 32, 'u8', 'constant tokens L, M, N, I')
table('t21320', 0x10021320, 256, 'u8', 'character class map')
table('t20f20', 0x10020f20, 256, 'u8', 'map for input chars >= 0x80 (indexed by char)')
table('t22da8', 0x10022da8, 384, 's16', 'intrinsic durations [code][3]')
table('t92f58', 0x10092f58, 128, 's16', 'duration adjust per phoneme code')
table('t92fc0', 0x10092fc0, 12, 's16', 'duration add per rate class')
table('t92fd8', 0x10092fd8, 24, 's16', 'duration mul/div pairs per rate class')
table('t21120', 0x10021120, 256, 'u8', 'letter class flags (1 consonant, 2 front vowel, 4 vowel?, 8 doubling, 0x10)')
table('t2e818', 0x1002e818, 948, 'u8', 'LTS hash buckets {s16 first, u8 count, pad} [0xed]')
table('t22ed0', 0x10022ed0, 948, 'u8', 'LTS keys {s16 key, s16 rule}')
table('t93000', 0x10093000, 8600, 'u8', 'LTS rules {u8 prio, pad, s16 next, s16 ctx, s16 out}')
table('t2efb8', 0x1002efb8, 0x18da, 'u8', 'LTS rule context strings')
table('t21c80', 0x10021c80, 0xed8, 'u8', 'LTS rule outputs')
table('t20ea0', 0x10020ea0, 53, 'u16', 'letter nibble codes')
table('t20f10', 0x10020f10, 53, 'u16', 'letter nibble codes, first letter')
table('t37638', 0x10037638, 48, 'u8', 'morph phoneme map')
table('d96000', 0x10096000, 0xc50, 'u8', '.data constant strings (whole region)')
ptrtable('t37668', 0x10037668, 47, 'd96000', 'morph replacement rows')
ptrtable('t21450', 0x10021450, 125, 'd96000', 'phoneme names')
# Pronunciation dictionary by key class (0x10037728..0x10092d68): one table
# per class, holding the class's entries followed by its index (count, entry
# offsets, end offset, padding).  Lookups stay within their class.  Split
# this way, and spread over four files, no initializer or file is larger than
# old compilers can take (Visual C++ 6 runs out of heap on one 374 KB table).
DICT_CLASSES = [  # (entries, index)
    (0x10037728, 0x100432d0), (0x10043570, 0x10047ae0), (0x10047be8, 0x1004c970),
    (0x1004ca90, 0x10050090), (0x10050160, 0x10055ba0), (0x10055cf8, 0x1005d4a0),
    (0x1005d668, 0x100612a8), (0x10061398, 0x10065ac8), (0x10065bd8, 0x100697d0),
    (0x100698b0, 0x1006e008), (0x1006e108, 0x10074500), (0x10074678, 0x1007c9c0),
    (0x1007cbc0, 0x100857f0), (0x10085a08, 0x10088a80), (0x10088b40, 0x10092b20)]
DICT_END = 0x10092d68
DICT_FILES = [1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4]  # bst_dict<n>.c per class
for _k, (_d, _i) in enumerate(DICT_CLASSES):
    _e = DICT_CLASSES[_k + 1][0] if _k + 1 < len(DICT_CLASSES) else DICT_END
    table('t%05x' % (_d - 0x10000000), _d, _e - _d, 'u8',
          'dictionary class %d, index at +0x%x' % (_k + 1, _i - _d),
          file='bst_dict%d.c' % DICT_FILES[_k])
table('t92d68', 0x10092d68, 0xf5, 's16', 'dictionary code tables (+0x56: count, +0x58: pairs, +0xf4: count)')
table('t22b58', 0x10022b58, 0x260, 's8', 'pitch targets [code*2+vowelnext][k] (start, end)')
