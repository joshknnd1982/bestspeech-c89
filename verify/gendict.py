#!/usr/bin/env python3
import random
R = random.Random(7)
words = [w for w in open('dictwords.txt').read().split('\n') if w]
ctx = ['%s.', '%s. Then', '%s 5', '%s. 12', '%s Smith', '%s. Smith', '%s, and', '%s.\\nNext', '%s;', '(%s)', '%s.  The', '%s-1', '"%s."', '%s?']
L = []
R.shuffle(words)
for i in range(0, len(words), 6):
    parts = []
    for w in words[i:i + 6]:
        v = R.choice([w, w.lower(), w.capitalize()])
        parts.append(R.choice(ctx) % v)
    L.append('say ' + ' '.join(parts))
for z in ['~z1,1]', '~z2,1]', '~z3,1]', '~z4,1]', '~z5,1]', '~z6,1]', '~z7,1]', '~z20,1]']:
    sample = R.sample(words, 12)
    L.append('say %s %s ~z0]' % (z, ' '.join(R.choice(ctx) % w for w in sample)))
L.append('say ~z6,1] N. Main St. and N. 5th Ave. go N. Then N 5 and N. Smith ~z0]')
open('corpus/c_dict.txt', 'w').write('\n'.join(L) + '\n')
print(len(L))
