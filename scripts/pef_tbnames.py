#!/usr/bin/env python3
"""Extract CodeWarrior/PPC traceback-table function names from a PEF file.
usage: pef_tbnames.py file out.txt   -> lines 'startaddr(file-sec0-rel) size name'"""
import re, sys, struct
d=open(sys.argv[1],'rb').read()
assert d[:8]==b'Joy!peff'
nsec=struct.unpack_from('>H',d,32)[0]
off=size=None
for i in range(nsec):
    o=40+28*i
    nameOff,defAddr,tot,unp,pk,cont,kind=struct.unpack_from('>iIIIII B',d,o)[:7] if False else (None,)*7
    f=struct.unpack_from('>iIIIIIB',d,o)
    if f[6]==0 and off is None: off,size=f[5],f[4]
code=d[off:off+size]
res=[]
for m in re.finditer(b'\x4e\x80\x00\x20\x00\x00\x00\x00',code):
    p=m.end()                 # at tb header (version,lang,flags..)
    for q in range(p+8,p+28,2):   # name length u16 position
        if q+2>len(code): break
        L=struct.unpack_from('>H',code,q)[0]
        if 2<=L<=300:
            s=code[q+2:q+2+L]
            if re.fullmatch(rb'[\x21-\x7e]+',s) and re.match(rb'[.A-Za-z_~]',s):
                # codelen is 4 bytes before q (when no extra fields); best effort
                clen=struct.unpack_from('>I',code,q-4)[0]
                start=m.start()+4-clen if 0<clen<0x100000 else -1
                res.append((start,clen,s.decode())); break
with open(sys.argv[2],'w') as fo:
    for s,c,n in res: fo.write('%08x %d %s\n'%(s&0xffffffff,c,n))
print(sys.argv[1],'tb names:',len(res), 'markers:',len(re.findall(b'\x4e\x80\x00\x20\x00\x00\x00\x00',code)))
