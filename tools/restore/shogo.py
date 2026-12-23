"""Read the original functions of the Linux build of Shogo, which kept its symbols (names and parameter types).

  python tools/restore/shogo.py glx|soft|server NAME[,NAME...] [MAXLEN]   calls, data symbols, constants and compares of a function
  python tools/restore/shogo.py glx|soft|server --asm NAME[,NAME...]     annotated address and instruction listing
  python tools/restore/shogo.py glx|soft|server --find REGEX              every symbol (function or data) that matches
  python tools/restore/shogo.py glx|soft|server --data NAME [COUNT]       the variables around NAME in address order, which is the source order

A second witness for names, call order and constants; other compiler and other game, so never a proof. The Mac build:
python scripts/vc5phase.py maccalls NAME. The unoptimised debug server of Shogo 2.2 beta: python scripts/debug_sibling.py NAME."""
import sys,re,struct,capstone
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parents[2]/'scripts')]; import suites; from gcc2demangle import demangle
if len(sys.argv)<3: sys.exit(__doc__)
D=Path(suites.oracle_root())/'build/candidates/shogo_linux/bin'
P={'glx':D/'glx.ren','soft':D/'soft.ren','server':D/'server.dll'}
b=open(P[sys.argv[1]],'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
shoff,=u('I',32); n,=u('H',48); sec=[u('10I',shoff+40*i) for i in range(n)]
syms=[]; rel={}
def tab(s):
    st=sec[s[6]][4]; r=[]
    for i in range(s[5]//16):
        nm,v,sz,inf,o,sh=u('IIIBBH',s[4]+16*i); e=b.index(b'\0',st+nm); r.append((b[st+nm:e].decode(),v,sz,inf&15,sh))
    return r
dyn=None
for s in sec:
    if s[1]==2: syms=tab(s)
    if s[1]==11: dyn=tab(s)
for s in sec:
    if s[1]==9:
        for i in range(s[5]//8):
            o,inf=u('II',s[4]+8*i); rel[o]=(inf&255,dyn[inf>>8] if inf>>8 else None)
byv={}
for x in syms:
    if x[0] and x[4] and x[3] in (0,1,2): byv.setdefault(x[1],x)
objs=sorted((x[1],x[2],x[0]) for x in syms if x[3]==1 and x[4])
def dm(x):
    try:
        r=demangle(x)
        return (r if isinstance(r,str) else (r.get('sig') or r.get('demangled') or r.get('text') or r.get('name'))) if r else x
    except Exception: return x
def off(v):
    for s in sec:
        if s[3]<=v<s[3]+s[5] and s[3] and s[1]!=8: return v-s[3]+s[4]
def name(v):
    o=off(v)
    if v not in byv and o is not None and got:
        c=b[o:o+6]
        if c[:2]==b'\xff\xa3': 
            g=got+struct.unpack('<i',c[2:])[0]
            if g in rel and rel[g][1]: return dm(rel[g][1][0]).split('(')[0]
        if c[:2]==b'\xff\x25':
            g=struct.unpack('<I',c[2:])[0]
            if g in rel and rel[g][1]: return dm(rel[g][1][0]).split('(')[0]
        if c[:1]==b'\x5b' or c[:3]==b'\x8b\x1c\x24': return 'PC'
    if v in byv: return dm(byv[v][0]).split('(')[0]
    for a,sz,nm in objs:
        if a<=v<a+sz: return '%s+%x'%(dm(nm),v-a)
    o=off(v)
    if o is not None:
        t=b[o:o+48].split(b'\0')[0]
        if len(t)>2 and all(31<c<127 for c in t): return repr(t.decode())
        if o+4<=len(b): return 'c:%g'%u('f',o)[0]
got=None
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
for x in syms:
    if x[0]=='_GLOBAL_OFFSET_TABLE_': got=x[1]
if sys.argv[2]=='--find':
    for x in sorted({(dm(x[0]),'function' if x[3]==2 else 'data',x[2]) for x in syms if x[3] in (1,2) and not x[0].startswith('_GLOBAL_.')}):
        if re.search(sys.argv[3],x[0]): print(x[1],x[2],x[0])
    sys.exit()
if sys.argv[2]=='--data':
    data=sorted((x[1],x[2],x[0],sec[x[4]][1]==8) for x in syms if x[3] in (0,1) and x[0] and 0<x[4]<0xff00 and not sec[x[4]][2]&4)
    count=int(sys.argv[4]) if len(sys.argv)>4 else 20
    for i,x in enumerate(data):
        if x[2]==sys.argv[3]:
            for y in data[max(0,i-count//4):i+count]: print('%#x %5d %s%s'%(y[0],y[1],dm(y[2]),' (.bss)' if y[3] else ''))
    sys.exit()
listing = sys.argv[2] == "--asm"
if listing and len(sys.argv) < 4: sys.exit(__doc__)
for w in sys.argv[3 if listing else 2].split(','):
    for x in syms:
        if x[3]==2 and not x[0].startswith('_GLOBAL_.') and dm(x[0]).split('(')[0].split(' ')[-1]==w:
            out=[]; code=b[off(x[1]):off(x[1])+x[2]]
            if listing: print("##", dm(x[0]), x[2])
            for i in md.disasm(code,x[1]):
                t=i.op_str; r=None
                for k in range(i.size):
                    if i.address+k in rel:
                        ty,sy=rel[i.address+k]
                        r=name(sy[1]) if sy and sy[4] else (dm(sy[0]).split('(')[0] if sy else name(u('I',off(i.address+k))[0]))
                if r is None and i.mnemonic=='call' and t.startswith('0x'): r=name(int(t,16))
                m=re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]',t)
                if r is None and m and got:
                    v=got+(1 if m[1]=='+' else -1)*int(m[2],16)
                    if v in rel and rel[v][1]: r=dm(rel[v][1][0]).split('(')[0]
                    else: r=name(v)
                if listing:
                    line = f"{i.address:8x}  {i.mnemonic:8} {t:35}"
                    print(line + f"  {r}" if r else line.rstrip())
                    continue
                if i.mnemonic=='call': out.append('CALL '+(r or t))
                elif r: out.append(i.mnemonic+' '+r)
                elif i.mnemonic in('cmp','test','and','or','shl','shr','sar','imul') and re.search(r'0x|, \d',t) and 'esp' not in t: out.append(i.mnemonic+' '+t.replace('dword ptr ','').replace('byte ptr ','b'))
                elif i.mnemonic[0]=='j' or i.mnemonic=='ret': out.append(i.mnemonic)
            if listing: continue
            print('##',dm(x[0]),x[2]); print('; '.join(y for y in out if y!='CALL PC')[:int(sys.argv[3]) if len(sys.argv)>3 else 1200])
