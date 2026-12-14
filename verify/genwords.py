#!/usr/bin/env python3
import random
R = random.Random(7)
base = """walk talk jump hope stop plan run swim make take bake cook look book hook play stay pray carry hurry worry marry study copy fly cry try deny apply reply supply
love move prove live give drive arrive smile file tile rule mule fuse use cause pause house mouse rose close nose dose chose lose wise rise size prize
box fix mix wax tax fox kiss miss boss toss pass mass glass class brass dress press guess bless watch catch match patch fetch church search reach teach
wish fish dish push rush brush crush flash crash wash judge bridge edge hedge page stage cage wage rage age change range orange
quick slow sad glad happy angry easy busy lazy crazy heavy ready steady sure pure true due blue clue glue
nice wide safe late rare bare care dare fare share stare spare scare square
final real ideal total equal usual actual natural general special social musical magical logical typical critical political
basic tragic heroic public music magic logic topic tonic panic picnic traffic mimic
hop shop drop crop top mop pop flip slip trip grip ship whip chip dip tip rip
beg peg leg bag rag tag wag drag brag flag nag hug bug rug tug dig fig big pig wig
admit commit permit submit omit emit refer prefer defer infer occur incur recur deter
open happen listen visit limit edit credit offer suffer differ enter alter filter
argue value continue rescue issue tissue pursue queue league tongue vague plague
dance chance glance prance fence hence since wince prince mince bounce pounce
create relate debate locate rotate state skate plate gate hate rate mate date fate
agree free tree flee knee see bee fee glee spree degree guarantee
canoe shoe toe hoe woe foe tiptoe echo hero potato tomato piano photo radio zero
bus gas yes this his has was plus thus focus bonus virus campus status census
quiz fizz buzz jazz fuzz whiz waltz blitz
key monkey donkey turkey valley alley money honey journey attorney chimney
city pity duty party baby lady body copy army enemy family memory history story
boy toy joy enjoy employ destroy annoy deploy
child man woman foot tooth goose mouse ox
hill fill kill will mill pill still chill drill grill skill spill thrill
call fall hall wall ball tall small stall
cool pool fool tool school spool
feel heel peel steel wheel kneel
bold cold fold gold hold mold old sold told
""".split()
sfx = ['', 's', 'es', 'ed', 'd', 'ing', 'ly', "'s", 'ies', 'ied', 'ily', 'er', 'est', 'ness', 'ful', 'less', 'ment', 'ally', 'ically', 'ings', 'ers']
words = set()
for b in base:
    for s in sfx:
        if R.random() < 0.45:
            words.add(b + s)
    if b.endswith('e'):
        words.add(b[:-1] + 'ing'); words.add(b[:-1] + 'ed')
    if b.endswith('y'):
        words.add(b[:-1] + 'ies'); words.add(b[:-1] + 'ied'); words.add(b[:-1] + 'ily')
    if len(b) > 2 and b[-1] not in 'aeiouwxy' and b[-2] in 'aeiou':
        words.add(b + b[-1] + 'ed'); words.add(b + b[-1] + 'ing')
cons = 'bcdfghjklmnpqrstvwxz'; vow = 'aeiouy'
for _ in range(1500):
    w = ''
    for k in range(R.randrange(1, 4)):
        w += R.choice(['', R.choice(cons), R.choice(cons) + R.choice(cons)]) + R.choice(vow) + R.choice(['', R.choice(cons), R.choice(cons) + R.choice(cons)])
    w += R.choice(sfx)
    words.add(w)
words = sorted(words)
R.shuffle(words)
L = []
i = 0
while i < len(words):
    n = R.randrange(4, 10)
    chunk = words[i:i + n]; i += n
    chunk = [w.capitalize() if R.random() < 0.15 else (w.upper() if R.random() < 0.05 else w) for w in chunk]
    L.append('say ' + ' '.join(chunk) + R.choice(['.', ',', '?', '!', ';']))
open('corpus/c_words.txt', 'w').write('\n'.join(L) + '\n')
print(len(L), len(words))
