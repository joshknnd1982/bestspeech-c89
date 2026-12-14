import re,sys,collections,glob,bisect
lines=open('dis.txt').read().split('\n')
funcs=[(int(a,16),int(s)) for a,s in (l.split() for l in open('funcs.txt'))]
starts=sorted(a for a,s in funcs); size=dict(funcs)
callees=collections.defaultdict(list)
for l in lines:
    m=re.match(r'^([0-9a-f]{8}):\s+(.*)$',l)
    if not m: continue
    a=int(m.group(1),16); t=m.group(2)
    f=starts[bisect.bisect_right(starts,a)-1]
    m=re.search(r'call\s+0x([0-9a-f]+)$',t)
    if m:
        c=int(m.group(1),16)
        if c not in callees[f]: callees[f].append(c)
ported=set()
for fn in glob.glob('../src/*.c'):
    ported|=set(0x10000000+int(x,16) for x in re.findall(r'/\*@([0-9a-f]+)\*/',open(fn).read()))
seen=set(); st=[int(r,16) for r in sys.argv[1:]]
while st:
    f=st.pop()
    if f in seen or f>=0x10013d66: continue
    seen.add(f); st+=callees[f]
rem=sorted(f for f in seen if f not in ported)
print(len(rem), sum(size[f] for f in rem))
for f in rem: print('%x %d  <- calls %s'%(f,size[f],' '.join('%x'%c for c in callees[f])))
