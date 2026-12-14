#!/usr/bin/env python3
import random
R = random.Random(11)
conds = ['-rL', '-cP', '-rP', '-cD', '-mA', '-mT', '-rU', '-rM', '-rC', '-aC', '-aN', '-fP', '-fO', '-fA', '-fC', '-fS', '-fN', '-fD', '-fW', '-fX', '-fT', '-fU']
phon = ["t ' o m a t o", "p ' o t a t o", "h e l o", "w ' R l d", "b ' a n a n a", "k ' a t", "d ' a g", "s ' u p R", "m ' u n", "s t ' a r"]
words = ['tomato', 'potato', 'hello', 'world', 'banana', 'cat', 'dog', 'super', 'moon', 'star', 'Xyzzy', 'Mr', 'St', 'abc', 'R2D2', 'e.g', 'U.S', 'new york', 'ice cream']
ctx = ['%s.', '%s. Then', '%s 5', '%s Smith', '%s, and', '(%s)', '%s?', 'the %s is here', '%s-%s', '%ss']
L = []
for rnd in range(25):
    defs = []
    for _ in range(R.randrange(1, 6)):
        w = R.choice(words)
        p = R.choice(phon)
        if R.randrange(2): p += ' ' + ' '.join(R.sample(conds, R.randrange(1, 3)))
        defs.append('~x] %s ~p] %s ~t]' % (w, p))
    L.append('say ' + ' '.join(defs) + ' defined.')
    for _ in range(4):
        s = []
        for _ in range(R.randrange(2, 7)):
            c = R.choice(ctx)
            w = R.choice(words)
            s.append(c % ((w, w) if c.count('%s') == 2 else w))
        L.append('say ' + ' '.join(s))
    if R.randrange(4) == 0:
        L.append('say ~C1,1] dictionary cleared. tomato potato.')
L.append('say ~x] foo ~p] f u -rM ~t] ~x] bar ~p] b a r -fO ~t] foo. Foo bar 5 bar. foo, -foo bar')
L.append('say ~?] status report')
L.append('ued 400 tomato|tomato')
L.append('ued 400 Mr|mister')
open('corpus/c_ued.txt', 'w').write('\n'.join(L) + '\n')
print(len(L))
