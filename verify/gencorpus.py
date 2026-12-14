#!/usr/bin/env python3
"""Generate test scripts for the reference harness.
usage: gencorpus.py OUTDIR [seed]
Writes several script files (c_*.txt) exercising different parts of the engine."""
import random, sys, os

out = sys.argv[1]
seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
R = random.Random(seed)
os.makedirs(out, exist_ok=True)

WORDS = """the of and to a in is it you that he was for on are with as I his they be at one have this from
or had by hot word but what some we can out other were all there when up use your how said an each she
which do their time if will way about many then them write would like so these her long make thing see him
two has look more day could go come did number sound no most people my over know water than call first who
may down side been now find any new work part take get place made live where after back little only round man
year came show every good me give our under name very through just form sentence great think say help low line
differ turn cause much mean before move right boy old too same tell does set three want air well also play small
end put home read hand port large spell add even land here must big high such follow act why ask men change went
light kind off need house picture try us again animal point mother world near build self earth father head stand
own page should country found answer school grow study still learn plant cover food sun four between state keep
eye never last let thought city tree cross farm hard start might story saw far sea draw left late run don't while
press close night real life few north open seem together next white children begin got walk example ease paper
group always music those both mark often letter until mile river car feet care second book carry took science eat
room friend began idea fish mountain stop once base hear horse cut sure watch color face wood main enough plain
girl usual young ready above ever red list though feel talk bird soon body dog family direct pose leave song
measure door product black short numeral class wind question happen complete ship area half rock order fire
south problem piece told knew pass since top whole king space heard best hour better true during hundred five
remember step early hold west ground interest reach fast verb sing listen six table travel less morning ten
simple several vowel toward war lay against pattern slow center love person money serve appear road map rain
rule govern pull cold notice voice unit power town fine certain fly fall lead cry dark machine note wait plan
figure star box noun field rest correct able pound done beauty drive stood contain front teach week final gave
green oh quick develop ocean warm free minute strong special mind behind clear tail produce fact street inch
multiply nothing course stay wheel full force blue object decide surface deep moon island foot system busy test
record boat common gold possible plane stead dry wonder laugh thousand ago ran check game shape equate miss
brought heat snow tire bring yes distant fill east paint language among grand ball yet wave drop heart am
present heavy dance engine position arm wide sail material size vary settle speak weight general ice matter
circle pair include divide syllable felt perhaps pick sudden count square reason length represent art subject
region energy hunt probable bed brother egg ride cell believe fraction forest sit race window store summer train
sleep prove lone leg exercise wall catch mount wish sky board joy winter sat written wild instrument kept glass
grass cow job edge sign visit past soft fun bright gas weather month million bear finish happy hope flower
clothe strange gone jump baby eight village meet root buy raise solve metal whether push seven paragraph third
shall held hair describe cook floor either result burn hill safe cat century consider type law bit coast copy
phrase silent tall sand soil roll temperature finger industry value fight lie beat excite natural view sense
ear else quite broke case middle kill son lake moment scale loud spring observe child straight consonant nation
dictionary milk speed method organ pay age section dress cloud surprise quiet stone tiny climb cool design poor
lot experiment bottom key iron single stick flat twenty skin smile crease hole trade melody trip office receive
row mouth exact symbol die least trouble shout except wrote seed tone join suggest clean break lady yard rise bad
blow oil blood touch grew cent mix team wire cost lost brown wear garden equal sent choose fell fit flow fair bank
collect save control decimal gentle woman captain practice separate difficult doctor please protect noon whose
locate ring character insect caught period indicate radio spoke atom human history effect electric expect crop
modern element hit student corner party supply bone rail imagine provide agree thus capital won't chair danger
fruit rich thick soldier process operate guess necessary sharp wing create neighbor wash bat rather crowd corn
compare poem string bell depend meat rub tube famous dollar stream fear sight thin triangle planet hurry chief
colony clock mine tie enter major fresh search send yellow gun allow print dead spot desert suit current lift
rose continue block chart hat sell success company subtract event particular deal swim term opposite wife shoe
shoulder spread arrange camp invent cotton born determine quart nine truck noise level chance gather shop stretch
throw shine property column molecule select wrong gray repeat require broad prepare salt nose plural anger claim
continent oxygen sugar death pretty skill women season solution magnet silver thank branch match suffix especially
fig afraid huge sister steel discuss forward similar guide experience score apple bought led pitch coat mass card
band rope slip win dream evening condition feed tool total basic smell valley nor double seat arrive master track
parent shore division sheet substance favor connect post spend chord fat glad original share station dad bread
charge proper bar offer segment slave duck instant market degree populate chick dear enemy reply drink occur
support speech nature range steam motion path liquid log meant quotient teeth shell neck""".split()

ODD = """psychology knight gnome pneumonia rhythm queue xylophone yacht colonel island debt receipt subtle
aisle answer wednesday february choir thyme tsunami cupboard dough through though thorough cough rough bough
hiccough ought caught laugh draught naughty Worcestershire Leicester Edinburgh Arkansas Illinois Massachusetts
Mississippi Connecticut onomatopoeia antidisestablishmentarianism supercalifragilisticexpialidocious
floccinaucinihilipilification pseudopseudohypoparathyroidism zzz brrr hmm shh pfft tsk xkcd qwerty asdfgh
McDonald O'Brien D'Angelo Smith-Jones jean-luc rock'n'roll can't won't shouldn't y'all ma'am o'clock
JavaScript iPhone eBay macOS NASA UNICEF FBI CIA BBC IBM HTML URL ASCII FAQ PhD MBA CEO USA UK EU
naive cafe resume fiance jalapeno bourgeoisie entrepreneur rendezvous""".split()

ABBR = "Mr. Mrs. Ms. Dr. St. Ave. Rd. Blvd. Jr. Sr. Inc. Ltd. Co. Corp. vs. etc. e.g. i.e. a.m. p.m. Jan. Feb. Mar. Apr. Aug. Sept. Oct. Nov. Dec. Mon. Tue. Wed. Thu. Fri. Sat. Sun. Mt. Ft. No. Vol. Ch. Fig. Gen. Gov. Sen. Rep. Prof. Capt. Lt. Col. Sgt.".split()


def num():
    k = R.randrange(22)
    if k == 0: return str(R.randrange(10))
    if k == 1: return str(R.randrange(100))
    if k == 2: return str(R.randrange(10000))
    if k == 3: return str(R.randrange(10 ** R.randrange(1, 16)))
    if k == 4: return '%d,%03d' % (R.randrange(1, 1000), R.randrange(1000))
    if k == 5: return '%d.%d' % (R.randrange(1000), R.randrange(1000))
    if k == 6: return '$%d.%02d' % (R.randrange(10000), R.randrange(100))
    if k == 7: return '%d:%02d' % (R.randrange(24), R.randrange(60))
    if k == 8:
        n = R.randrange(1, 200)
        return str(n) + R.choice(['st', 'nd', 'rd', 'th', 'ST', 'Th'])
    if k == 9: return '%d%%' % R.randrange(200)
    if k == 10: return '(%03d) %03d-%04d' % (R.randrange(1000), R.randrange(1000), R.randrange(10000))
    if k == 11: return '%d/%d/%d' % (R.randrange(1, 13), R.randrange(1, 32), R.randrange(1900, 2100))
    if k == 12: return '-%d' % R.randrange(1000)
    if k == 13: return '+%d.%d' % (R.randrange(100), R.randrange(100))
    if k == 14: return '0' * R.randrange(1, 5) + str(R.randrange(1000))
    if k == 15: return '%d-%d' % (R.randrange(100), R.randrange(100))
    if k == 16: return '#%d' % R.randrange(100)
    if k == 17: return '%d.%d.%d' % (R.randrange(256), R.randrange(256), R.randrange(256))
    if k == 18: return '%de%d' % (R.randrange(10), R.randrange(10))
    if k == 19: return '1' + '0' * R.randrange(1, 20)
    if k == 20: return '%dx%d' % (R.randrange(100), R.randrange(100))
    return R.choice(['1st', '2nd', '3rd', '4th', '11th', '12th', '13th', '21st', '22nd', '23rd', '101st', '111th', '1000th'])


CMDS = ['~e', '~g', '~r', '~u', '~v', '~p', '~t', '~x', '~,', '~.', '~?', '~!', '~-', '~+', "~'", '~*H', '~*L', '~*M',
        '~%HH3', '~%LM2', '~%ML5', '~<a', '~>b', '~^', '~_', '~|', '~/', '~~']


PHON = ['f', 'th', 'sh', 'v', 'dh', 'z', 'zh', 'w', 'y', 'h', 'ch', 'jh', 's', 'm', 'n', 'ng', 'l', 'r', 'b', 'd', 'g', 'p',
        'p0', 't', 'D', 'tg', 't0', 'k', 'k0', 'e', 'ay', 'oy', 'aw', 'o', 'i', '=', '=l', 'E', 'a', 'O', 'I', 'U', '^', 'u',
        'ae', 'R', 'sl', '-', '$1', '$2', '`', '$4', '"', "'", '$7', '$8', '#-4', '#-3', '#-2', '#-1', '#0', '#1', '#2', '#3',
        '#4', '#5', '#6', '#7', '#8', '#9', '#10', '#11', '$D', '$A', '$S', '$W', '$P', '$C', '+rd1', '+rd2', '+dn', '+sup',
        '+bn1', '+bn2', '+bn3', '+blk', '+v', '+wh', ';', '-rL', '-cP', '-rP', '-cD', '-mA', '-mT', '-rU', '-rM', '-rC',
        '-aC', '-aN', '-fP', '-fO', '-fA', '-fC', '-fS', '-fN', '-fD', '-fW', '-fX', '-fT', '-fU', '$oo', '$xx']
VOW = ['e', 'ay', 'oy', 'aw', 'o', 'i', 'E', 'a', 'O', 'I', 'U', '^', 'u', 'ae', 'R', '=']
CON = ['f', 'th', 'sh', 'v', 'dh', 'z', 'zh', 'w', 'y', 'h', 'ch', 'jh', 's', 'm', 'n', 'ng', 'l', 'r', 'b', 'd', 'g', 'p', 't', 'k']


def phon_word():
    k = R.randrange(10)
    if k < 6:
        syl = []
        for _ in range(R.randrange(1, 4)):
            syl += [R.choice(CON)] * R.randrange(0, 2) + [R.choice(["'", '"', '`', ''])] + [R.choice(VOW)] + [R.choice(CON)] * R.randrange(0, 3)
        return ' '.join(x for x in syl if x)
    if k < 9:
        return ' '.join(R.choice(PHON) for _ in range(R.randrange(1, 8)))
    return R.choice(['xx', 'qq', 'abcdefghij', 'p9', '##', '$9'])


def cmd():
    k = R.randrange(14)
    if k < 4:
        return R.choice(CMDS)
    if k < 6:
        return '~p] ' + ' '.join(phon_word() for _ in range(R.randrange(1, 4))) + R.choice([' ~t]', ' ~t]', ' ~x]', ''])
    letter = R.choice('eguvrsozn' + 'EEEEECQcpxtz?abdfhijklmwy')
    if letter == 'c' and R.randrange(2):
        return '~c%d]' % R.choice([0x7e, 0x40, 0x5c, 0x2f, 0x25, 0x60])
    a = R.choice([R.randrange(-20, 31), R.randrange(0, 16), R.randrange(0, 4), 0, 1, 2, 3, 20, 30])
    form = R.randrange(4)
    if form == 0:
        return '~%s]' % letter
    if form == 1:
        return '~%s%d]' % (letter, a)
    b = R.choice([R.randrange(-5, 300), 0, 1, 2, 4, 80, 255])
    if form == 2:
        return '~%s%d,%d]' % (letter, a, b)
    return R.choice(['~//] comment', '~/x', '~%s%d,%d' % (letter, a, b), '~%s%d %d]' % (letter, a, b), '~%s+%d,-%d]' % (letter, a, b)])


def word():
    k = R.randrange(40)
    if k < 26: w = R.choice(WORDS)
    elif k < 30: w = R.choice(ODD)
    elif k < 33: w = num()
    elif k < 35: w = R.choice(ABBR)
    elif k < 36: w = ''.join(R.choice('abcdefghijklmnopqrstuvwxyz') for _ in range(R.randrange(1, 12)))
    elif k < 37: w = ''.join(R.choice('BCDFGHJKLMNPQRSTVWXZ') for _ in range(R.randrange(1, 6)))
    elif k < 38: w = R.choice(['&', '@', '#', '%', '*', '+', '=', '<', '>', '/', '\\\\', '|', '^', '_', '`', '~', '{', '}', '[', ']'])
    else: w = R.choice(WORDS) + R.choice(['s', 'ed', 'ing', 'ly', 'er', 'est', 'ness', 'ment', "'s", "s'"])
    r = R.randrange(20)
    if r == 0: w = w.upper()
    elif r == 1: w = w.capitalize()
    return w


def sentence(n=None):
    n = n or R.randrange(1, 16)
    ws = [word() for _ in range(n)]
    if R.randrange(3) == 0: ws[0] = ws[0].capitalize()
    s = ''
    for i, w in enumerate(ws):
        s += w
        if i < n - 1:
            s += R.choice([' '] * 12 + [', ', '; ', ': ', ' - ', '  ', '\\t', ' (', ') ', ' "', '" ', '... '])
    return s + R.choice(['.', '.', '.', '?', '!', '', ';', ':', '...', '?!', ',', ' .'])


def esc(s):
    return s.replace('\n', '\\n')


def write(name, lines):
    open(os.path.join(out, name), 'w').write('\n'.join(lines) + '\n')


# 1. plain sentences
L = ['say ' + sentence() for _ in range(300)]
write('c_plain.txt', L)

# 2. multi-sentence paragraphs and long input
L = []
for _ in range(60):
    L.append('say ' + ' '.join(sentence() for _ in range(R.randrange(2, 12))))
L.append('say ' + ' '.join(sentence() for _ in range(25)))
L.append('say ' + 'a' * 300)
L.append('say ' + ' '.join(['word'] * 400))
L.append('say ' + '1234567890' * 30)
write('c_long.txt', L)

# 3. numbers
L = ['say ' + ' '.join(num() for _ in range(R.randrange(1, 6))) + R.choice(['', '.', '?']) for _ in range(300)]
write('c_num.txt', L)

# 4. commands mixed in
L = []
for _ in range(250):
    parts = []
    for _ in range(R.randrange(1, 8)):
        parts.append(cmd() if R.randrange(3) == 0 else sentence(R.randrange(1, 5)))
    L.append('say ' + ' '.join(parts))
write('c_cmd.txt', L)

# 4b. phoneme input mode
L = []
for _ in range(200):
    L.append('say ' + R.choice(['', sentence(2) + ' ']) + '~p] ' + ' '.join(phon_word() for _ in range(R.randrange(1, 10))) + R.choice([' ~t] ' + sentence(3), '', ' ~x] ' + sentence(2)]))
write('c_phon.txt', L)

# 5. raw bytes / odd characters
L = []
for b in range(1, 256):
    if b in (10,): continue
    L.append('say a\\x%02x b \\x%02x' % (b, b))
for _ in range(100):
    L.append('say ' + ''.join('\\x%02x' % R.randrange(1, 256) for _ in range(R.randrange(1, 40))))
write('c_bytes.txt', L)

# 6. parameters
L = []
for _ in range(120):
    pid = R.choice([0x101, 0x102, 0x103, 0x104])
    val = R.choice([R.randrange(-100, 400), 0, 1, 80, 120, 200, -1, 20, -70, 6])
    L.append('set 0x%x %d' % (pid, val))
    L.append('say ' + sentence(R.randrange(1, 8)))
    for g in (0x101, 0x102, 0x103, 0x104):
        L.append('get 0x%x' % g)
L.append('set 0x101 0'); L.append('set 0x102 0'); L.append('set 0x103 0'); L.append('set 0x104 80')
for g in range(0, 12):
    L.append('get %d' % g)
write('c_param.txt', L)

# 7. 8-bit output
L = ['say warm up', 'bits 8'] + ['say ' + sentence() for _ in range(60)] + ['bits 16', 'say back to sixteen bits.']
write('c_8bit.txt', L)

# 8. phoneme buffer and dictionary entries
L = []
for _ in range(200):
    mode = R.choice([0, 1, 2, 3, 4, 5, -1, -2, -3, 6, 10])
    ln = R.choice([4000, 4000, 4000, 200, 50, 10, 1])
    L.append('ph %d %d %s' % (mode, ln, sentence(R.randrange(1, 8))))
for _ in range(100):
    w = R.choice(WORDS + ODD)
    ln = R.choice([400, 400, 100, 40, 20])
    L.append('ued %d %s|%s' % (ln, w, R.choice([w, sentence(2), num()])))
write('c_ph.txt', L)
