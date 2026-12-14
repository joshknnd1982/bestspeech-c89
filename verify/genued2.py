#!/usr/bin/env python3
import random
R = random.Random(5)
phon = ["t ' o m a t o", "h e l o", "k ' a t", "d ' a g", "s ' u p R", "m ' u n", "b ' a n a n a"]
L = []
# prefix / extension cases
L.append("say ~x] cat ~p] k ' a t ~t] ~x] cats ~p] k ' a t s ~t] ~x] ca ~p] k a ~t] cat cats ca catsup.")
L.append("say ~x] dogs ~p] d ' a g z ~t] ~x] dog ~p] d ' a g ~t] ~x] dogsled ~p] d ' a g s l E d ~t] dog dogs dogsled do.")
L.append("say ~x] moon ~p] m ' u n ~t] ~x] mo ~p] m o ~t] ~x] moonbeam ~p] m ' u n b i m ~t] ~x] m ~p] E m ~t] m mo moon moonbeam.")
L.append("say ~C1,1] cleared. cat dog moon.")
for rnd in range(6):
    stem = ''.join(R.choice('abcdefghijklmnoprstuw') for _ in range(R.randrange(2, 4)))
    ws = set()
    while len(ws) < 12:
        ws.add(stem + ''.join(R.choice('aeiounrst') for _ in range(R.randrange(0, 4))))
    ws = sorted(ws, key=lambda w: R.random())
    defs = ' '.join('~x] %s ~p] %s ~t]' % (w, R.choice(phon)) for w in ws)
    L.append('say ' + defs + ' ok. ' + ' '.join(ws[:8]) + '.')
# fill the dictionary until it overflows
for batch in range(14):
    ws = []
    for _ in range(25):
        ws.append(''.join(R.choice('abcdefghijklmnopqrstuvwxyz') for _ in range(R.randrange(3, 11))))
    defs = ' '.join('~x] %s ~p] %s ~t]' % (w, R.choice(phon)) for w in ws)
    L.append('say ' + defs + ' batch. ' + ' '.join(ws[:6]) + '.')
    L.append('say ' + ' '.join(ws[6:14]) + ' cat dog.')
L.append('say ~C1,1] cleared again. hello.')
open('corpus/c_ued2.txt', 'w').write('\n'.join(L) + '\n')
print(len(L))
