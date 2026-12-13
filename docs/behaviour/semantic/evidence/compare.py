from common import *
init={'clientde_impl_sys':[0xb030,0xb020,None,0xb050,0xb070,0xb060,0xb040],'console':[0x15ce0,0x15d70,0x15d60,0x15cd0],'intersect_line':[None,0x31a80],'gamemath':[0x27230,0x27250,0x27240,0x27220]}
def check(i):
 pe=getpe(i)
 base=pe.OPTIONAL_HEADER.ImageBase
 bind={k:int(v,16) for k,v in st[i]['bindings'].items() if type(v)==str}
 for r in rows(i):bind.setdefault(r['symbol'],int(r['rva'],16))
 if i==cl:
  bind.update({'?g_bDebugStructBanks@@3HA':0x91bb8,'__setjmp3':0x6c6a0,'?g_CV_HighPriority@@3HA':0x902a0,'?g_bShowRunningTime@@3HA':0x90298,'?g_CV_SCompressPackets@@3HA':0x87764,'?g_CV_MeasurePackets@@3HA':0x90248})
 else:bind.update({'__chkstk':0x2ce00,'?g_ClassifyFns@@3PAP6AHPAUClassifyPoints@@@ZA':0x471c8})
 for a in pe.DIRECTORY_ENTRY_IMPORT:
  for imp in a.imports:
   if imp.name:bind['IAT'+imp.name.decode()]=imp.address-base
 if i==cl:
  for ob,arr in init.items():
   for l,x in enumerate(arr):
    if x:bind[ob+'.obj!_$E'+str(l+1)]=x
  bind.update({'??0Math@@QAE@XZ':0x27260,'??1Math@@QAE@XZ':0x20b40,'?g_Math@@3VMath@@A':0x90388,'_g_OctantLookup$S30163':0x90390,'_atexit':0x6cb40})
 if i==sv:bind['?MatMul@@YAXPAUDMatrix@@00@Z']=0x8670
 inv={int(r['rva'],16):r['size'] for r in d['functions'] if r['module']==i}
 active={int(r['rva'],16) for r in uncovered(i) if (i==cl and int(r['rva'],16)<0x6c660 or i==sv and int(r['rva'],16) in (0x279a,0x2ee8,0x3503,0x36bb,0x37b0,0x3c19,0x8670,0x1134d))}
 allr=todo(i)
 if i==cl:allr+=[dict(obj='gamemath.obj',func=n) for n,*_ in pats(p/'gamemath.obj')]
 for row in allr:
  ob=row['obj'];f=row['func'];stem=ob[:-4]
  if row.get('expected'):r=int(row['expected'],16)
  else:r=bind.get(ob+'!'+f,bind.get(f))
  if r is None:continue
  if r not in active and not f.startswith(('?WriteType','?Insert@?$CMoArray','?MatVMul@@','?NumBytesToWrite')):continue
  obj=(p if stem=='gamemath' else b/i)/ob
  _,dat,mask,rel,o=next(z for z in pats(obj) if z[0]==f)
  nat=pe.get_data(r,inv[r])
  out=bytearray(dat)
  refs=[]
  for off,s,t in rel:
   nm=s['name'];dst=bind.get(ob+'!'+nm,bind.get(nm))
   add=struct.unpack_from('<i',dat,off)[0]
   method='bound'
   if nm.startswith('__imp_'):dst=bind.get('IAT'+nm[6:].lstrip('_').split('@')[0],bind.get('IAT'+nm[6:]))
   if dst is None and s['section']>0:
    sec=s['section']-1
    val=o.section_data(sec)[s['value']:]
    if nm.startswith(('??_C@','$SG')):val=val.split(b'\0')[0]+b'\0'
    elif nm.startswith(('$T','__real@')):val=val[:4]
    else:val=b''
    if val and t==6:
     hits=set()
     for x in md.disasm(nat,r):
      for op in x.operands:
       a=op.imm if op.type==2 else op.mem.disp if op.type==3 else 0
       if base<=a<base+pe.OPTIONAL_HEADER.SizeOfImage and pe.get_data(a-base-add,len(val))==val:hits.add(a-base-add)
     if len(hits)==1:dst=hits.pop();method='literal:'+val.hex()[:40]
   if dst is None and nm.startswith('?con_') and r==0x16870:method='outlined';dst=0
   if nm=='$T37582' and r==0x3200:
    assert struct.unpack_from('<d',o.section_data(s['section']-1),s['value'])[0]==struct.unpack('<f',pe.get_data(0x7f3b8,4))[0]
    method='widened-0.001f';dst=0
   if dst==None:method='?';dst=0
   struct.pack_into('<I',out,off,(dst+add+(base if t==6 else -r-off-4))&0xffffffff)
   refs.append('%04x %s %s%+d %s'%(off,method,hex(dst),add,nm))
  key='%x'%r+('' if r in active and not (i==sv and r==0x8670 and stem=='model_ops' or r in [0x23f70,0x491d0] and stem!='S_Net') else '-'+stem)
  n=dis(nat,r);m=dis(out,r)
  def strip(x):
   while x and x[-1][1].strip()=='nop':x.pop()
   return x
  m=strip(m)
  def diff(n,m):
   return '\n'.join(difflib.unified_diff([y.strip() for x,y in n],[y.strip() for x,y in m],n=1,lineterm=''))
  dd=diff(n,m)
  lines=['%04s %-49s %04s %s'%(*x,*y) for x,y in __import__('itertools').zip_longest(n,m,fillvalue=('',''))]
  (p/(key+'.txt')).write_text('\n'.join(lines)+'\n')
  (p/(key+'.diff')).write_text(dd)
  (p/(key+'.refs')).write_text('\n'.join(refs))
  z=[k for k in range(min(len(out),len(nat))) if nat[k]!=out[k]]
  yield dict(key=key,rva=hex(r),image=i,name=f,obj=ob,bytes=inv[r],size=len(dat),insns=[len(n),len(m)],diffs=len(z),first=hex(z[0]) if z else '-',unknown=sum(' ? ' in x for x in refs),sha=sha(obj),lines=len(dd.splitlines()))
if __name__=='__main__':
 rr=sorted([row for i in ims[:2] for row in check(i)],key=lambda r:(r['image'],int(r['rva'],16)))
 (p/'index.json').write_text(json.dumps(rr,indent=1))
 for a in rr:print(a['key'],a['obj'],a['insns'],a['first'],a['diffs'],'?',a['unknown'],'lines',a['lines'])

