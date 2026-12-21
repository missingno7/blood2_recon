"""Blood II engine units for matchkit. Reads the checkout, writes only build/mk."""
import csv,functools,hashlib,json,os,sys; from pathlib import Path
B=Path(__file__).resolve().parents[2]; sys.path[:0]=[str(B/'tools'), str(B/'scripts')]
import suites
from matchkit.compile import msvc as V; from matchkit.formats.pe import Image
R=Path('C:/tools/msvc5_sp3'); EXE=R/'VC/BIN/CL.EXE'
PINS=tuple((str(R/'VC/BIN'/n),hashlib.sha256((R/'VC/BIN'/n).read_bytes()).hexdigest()) for n in ('CL.EXE','C1.DLL','C1XX.DLL','C2.EXE'))
MAIN=suites.oracle_root()
MAN=suites.manifest('engine', B)
STRICT=('EXACT_MATCH','FUNCTION_MATCH_STRICT')
@functools.lru_cache()
def image(m): return Image((MAIN/MAN['modules'][m]['image']).read_bytes())
@functools.lru_cache()
def accepted(m): return list(csv.DictReader(open(B/f'recon/state/{m}.tsv',encoding='utf-8'),delimiter='\t'))
@functools.lru_cache()
def status(): return json.load(open(B/'analysis/engine_recon_status.json'))          # a build product: names only, never acceptance
@functools.lru_cache()
def places(m,obj):
    base=image(m).base; out={}
    for n,a in status()[m]['bindings'].items():
        o,_,s=n.rpartition('!')
        if (not o or o==obj) and isinstance(a,str): out[s]=base+int(a,16)
    for r in accepted(m):
        if '!' not in r['symbol'] and (r['object']==obj or r['symbol'] not in out): out[r['symbol']]=base+int(r['rva'],16)
    return out
def unit(source):
    source=suites.migrated_path(source, B)
    u=[t for t in MAN['translation_units'] if t['source'].lower().endswith(source.lower())]; assert len(u)==1,(source,[t['source'] for t in u]); return u[0]
def compiler(t,m):
    cfg=MAN['modules'][m]; lib=MAN['libraries'].get(t.get('lib'),{}); src=B/t['source']
    fl=t.get('cflags',{}).get(m,lib.get('cflags',cfg['cflags'])).split(); f=[]
    for x in fl:
        f.append('/I'+os.path.normpath(src.parent/x[2:]) if x.startswith('/I') and len(x)>2 else x)
    for d in t.get('defines',{}).get(m,[]): f+=['/D',d]
    for d in t.get('include_dirs',MAN['include_dirs']): f+=['/I',suites.include_path(B,d)]
    f=[x for x in f if x!='/nologo']
    return V.Compiler(str(EXE),PINS,tuple(f),src.name,(str(src.parent),),(str(R/'VC/INCLUDE'),str(R/'VC/MFC/INCLUDE'),str(R/'VC/ATL/INCLUDE')),(str(R/'SHAREDIDE/BIN'),),str(B/'build/mk'))
def text(t): return (B/t['source']).read_bytes().decode('latin1')
def strict(t,m): return {r['symbol']:r for r in accepted(m) if r['tu']==t['source']}
def want(t,m,sym):
    obj=Path(t['source']).stem+'.obj'; r=strict(t,m).get(sym); b=image(m).base
    if r: return V.target(image(m),b+int(r['rva'],16),int(r['size']),known(m))
    s=next(x for x in status()[m]['results'] if x['obj']==obj and x['func']==sym)          # position and size of an open function
    return V.target(image(m),b+int(s['expected'],16),extent(m,int(s['expected'],16)) or s['size'],known(m))
@functools.lru_cache()
def extents(m): return {int(f['rva'],16):f['size'] for f in json.load(open(MAIN/'analysis/engine_functions.json'))['functions'] if f['module']==m}
def extent(m,rva): return extents(m).get(rva)
@functools.lru_cache()
def known(m):
    import ordlookup
    return {a:('import',ordlookup.ordLookup(d.lower().encode(),int(n[1:]),make_name=True).decode()) for a,(d,n) in image(m).imports.items() if n[0]=='#'}
def open_functions(m): return [r for r in status()[m]['results'] if r['status']=='UNPROVEN' and r.get('expected')]
def args(source,names,m,symbols=None,**kw):
    """Arguments of msvc.Functions. The other image is a witness: what is exact there must stay exact."""
    t=unit(source); s=text(t); obj=Path(t['source']).stem+'.obj'; D=V.definitions(s.replace('\r\n','\n')); sy=dict(symbols or {}); ms=[m]+[x for x in t['modules'] if x!=m]
    allsym=[r['func'] for r in status()[m]['results'] if r['obj']==obj]
    for n in names:
        if n not in sy and any(V.plain(x)==n for x in allsym):
            g=[x for x in allsym if V.plain(x)==n]; assert len(g)==1,(n,g); sy[n]=g[0]
    def free(x): return tuple(r['func'] for r in status()[x]['results'] if r['obj']==obj and r['func'] not in strict(t,x))
    also=tuple(V.Build(compiler(t,x),{n:want(t,x,sy[n]) for n in names if sy.get(n) in strict(t,x)},places(x,obj),free(x)) for x in ms[1:])
    tg={n:want(t,m,sy[n]) for n in names if sy.get(n) in strict(t,m) or any(r['func']==sy.get(n) and r.get('expected') for r in status()[m]['results'])}
    return (compiler(t,m),s,list(names),tg,sy,kw.get('frame','esp'),'grade',(),free(m),places(m,obj),also)
