from common import *
import re
def trace(k,j,choices):
 r=int(k,16);lines={}
 for l in (p/(k+'.txt')).read_text().splitlines():
  a=l[j:j+54].strip()
  if not a:continue
  off,op,*rest=a.split(' ');src=' '.join(rest).replace('dword ptr ','')
  lines[int(off,16)]=(op,src)
 pc={'28a40':0x270,'29290':0x155,'28fe0':0}[k]
 reg={'esp':0x1000};s=[];out=[];cmps=[];it=iter(choices)
 m={0x488298:1,0x48829c:2,0x4882a0:0,0x47f9ac:'-1',0x47f9b0:'eps',0x47f9b4:'half'}
 m.update({0x1000+({'28a40':0xc8-(4 if j else 0),'29290':0x5c,'28fe0':4}[k]):0x3000})
 m[0x1008]=0x2000
 mat=0x2000 if k=='28fe0' else 0x1018
 for t in range(12):m[mat+4*t]='M%d%d'%(t//4,t%4)
 m[0x1060]='trace'
 def addr(a):
  def val(x):return reg[x] if x in reg else int(x,0)
  return sum(__import__('math').prod(val(u) for u in term.split('*')) for term in a[1:-1].split(' + '))
 def get(a):
  if a.startswith('st('):return s[int(a[3])]
  if a.startswith('['):return m[addr(a)]
  return reg[a] if a in reg else int(a,0)
 while True:
  op,src=lines[pc];q=src.split(', ')
  if op=='ret':break
  if op in ['je','jne']:
   if next(it):pc=int(src,16)-r;continue
  elif op=='push':reg['esp']-=4
  elif op=='pop':reg['esp']+=4;reg[src]=-100
  elif op=='fnstsw':reg['eax']=-100
  elif op=='test':pass
  elif op=='fld':s.insert(0,get(src))
  elif op=='fxch':
   v=int(src[3]);s[0],s[v]=s[v],s[0]
  elif op in ['fcomp','fcom']:
   cmps.append((s[0],get(src)))
   if op=='fcomp':s.pop(0)
  elif op=='fstp':
   if not src.startswith('st('):
    z=addr(src)
    if z>=0x3000:out.append((z-0x3000,s[0]))
    else:m[z]='F32('+s[0]+')'
   s.pop(0)
  elif op=='fsqrt':s[0]='sqrt('+s[0]+')'
  elif op.startswith('f'):
   a,b1=s[0],get(src)
   if op in ['fadd','fmul']:a,b1=sorted([a,b1])
   if op=='fsubr':a,b1=b1,a
   s[0]='('+a+{'fmul':'*','fdiv':'/','fsub':'-','fsubr':'-','fadd':'+'}[op]+b1+')'
  elif op=='xor':reg[q[0]]=0
  elif op=='mov':
   if q[0].startswith('['):m[addr(q[0])]=get(q[1])
   else:reg[q[0]]=get(q[1])
  elif op=='lea':reg[q[0]]=addr(q[1])
  elif op in ['add','sub']:reg[q[0]]+=(1 if op=='add' else -1)*get(q[1])
  else:raise Exception((op,src))
  pc=next(u for u in lines if u>pc)
 assert len(out)==4 and not s
 return cmps,out
for k in ['28a40','28fe0','29290']:
 for path in [(1,),(0,0,0),(0,0,1),(0,1,0),(0,1,1)]:
  a,c=[trace(k,j,path) for j in [0,55]]
  print(k,path,a==c,a)
  if a!=c:print('object',c)

