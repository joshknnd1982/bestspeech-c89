#!/usr/bin/env python3
"""grefs.py ADDR... : list absolute memory refs in functions, flag uncovered ones."""
import re,sys,bisect,collections
funcs=[(int(a,16),int(s)) for a,s in (l.split() for l in open('funcs.txt'))]
size=dict(funcs)
G=[];T=[]
def g(name,addr,ctype,count=None,init=None):
    sz={'u8':1,'s8':1,'u16':2,'s16':2,'u32':4,'s32':4}.get(ctype,4)
    if ctype.startswith('struct blk') and '*' not in ctype: sz=20
    G.append((addr,addr+sz*(count or 1),name))
def table(name,addr,count,typ,comment=''):
    sz={'u8':1,'s8':1,'u16':2,'s16':2,'u32':4,'s32':4}[typ]; T.append((addr,addr+sz*count,name))
def ptrtable(name,addr,count,region,comment=''): T.append((addr,addr+4*count,name))
ns={'G':g,'table':table,'ptrtable':ptrtable,'PINS':[]}
exec(open('globals_spec.py').read(),ns); exec(open('tables_spec.py').read(),ns)
cov=G+T
def covered(a):
    for s,e,n in cov:
        if s<=a<e: return n
    return None
refs=collections.defaultdict(set)
lines=open('dis.txt').read().split('\n')
want=[int(x,16) for x in sys.argv[1:]]
for l in lines:
    m=re.match(r'^([0-9a-f]{8}):\s+(.*)$',l)
    if not m: continue
    a=int(m.group(1),16); t=m.group(2)
    if not any(f<=a<f+size[f] for f in want): continue
    if t.startswith('call') or t.startswith('j'): continue
    for mm in re.finditer(r'(BYTE|WORD|DWORD)? ?(PTR )?(ds:|\[)[^\]]*?0x(10[0-9a-f]{6})',t):
        pass
    for mm in re.finditer(r'0x(10[0-9a-f]{6})',t):
        addr=int(mm.group(1),16)
        if 0x10001000<=addr<0x10013d66: continue
        sz='?'
        if 'BYTE' in t: sz='b'
        elif 'DWORD' in t: sz='d'
        elif 'WORD' in t: sz='w'
        elif re.search(r'\b(al|bl|cl|dl|ah|bh|ch|dh)\b',t): sz='b'
        elif re.search(r'\b(ax|bx|cx|dx|si|di|bp)\b',t): sz='w'
        elif 'lea' in t or 'push' in t or re.search(r'mov\s+e..,0x',t): sz='&'
        else: sz='d'
        idx='[' in t and ('+0x%08x'%addr in t or '+0x%x'%addr in t) and not t.endswith('0x%x'%addr)
        refs[addr].add(sz+('i' if '*' in t else ''))
for a in sorted(refs):
    c=covered(a)
    print('%08x %-6s %s'%(a,','.join(sorted(refs[a])),c or '-- NEW'))
