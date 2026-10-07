"""Compact strict ledger, per-function migration checks and gate regression checks.

python scripts/ledgercheck.py --baseline build/refactor_baseline
Full successful builds update their suite's ledger rows; partial/ranking builds never do.
"""
import argparse, json, os, tempfile, re
from functools import lru_cache
from pathlib import Path
import suites

STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
RANK = {'EXACT_MATCH': 2, 'FUNCTION_MATCH_STRICT': 1}

@lru_cache(maxsize=None)
def generated_patterns():
    out = {}
    for suite in suites.SUITES:
        for t in suites.manifest(suite)['translation_units']:
            for m,fns in t.get('functions', {}).items():
                for n in fns:
                    if n.startswith('re:'): out.setdefault((m,suites.object_name(t)),set()).add(n)
    return out

def stable_symbol(module, obj, symbol):
    # Intel's initializer/destructor names have compiler-generated hashes. The manifest
    # already resolves these by a unique regex; use that declared identity, without
    # changing verification, bytes, RVAs, or accepting an unmatched generated symbol.
    names = [n for n in generated_patterns().get((module,obj),[]) if re.match(n[3:],symbol)]
    if len(names) == 1: return names[0]
    return symbol

def rows(status):
    out = {}
    for m,s in status.items():
        for r in s.get('results', []):
            key=(m,r['obj'],stable_symbol(m,r['obj'],r['func']))
            if key in out: raise RuntimeError('Ambiguous function identity: %r' % (key,))
            out[key]=r
    return out

def canonical_status(status):
    """Compare full details modulo only uniquely declared compiler-generated symbol names.
    Addresses, relocation-check results, conflict sets and every other field are preserved.
    """
    out = {}
    for module, detail in status.items():
        replacements = {}
        for r in detail.get('results', []):
            alias = stable_symbol(module,r['obj'],r['func'])
            if alias == r['func']: continue
            for old,new in [(r['func'],alias),(r['obj']+'!'+r['func'],r['obj']+'!'+alias)]:
                if old in replacements and replacements[old] != new:
                    raise RuntimeError('Ambiguous generated status identity: '+old)
                replacements[old]=new
        def walk(value):
            if isinstance(value,str): return replacements.get(value,value)
            if isinstance(value,list): return [walk(v) for v in value]
            if isinstance(value,dict):
                d={walk(k):walk(v) for k,v in value.items()}
                if len(d)!=len(value): raise RuntimeError('Generated-name normalization collision')
                return d
            return value
        out[module]=walk(detail)
    return out

def compare(before, after, exact=False):
    a, b = rows(before), rows(after)
    bad = []
    for key, r in a.items():
        c = b.get(key, {})
        if exact:
            fields = ('status', 'rva', 'size')
            mismatch = any(r.get(f) != c.get(f) for f in fields)
        else:
            mismatch = r['status'] in STRICT and (RANK.get(c.get('status'), 0) < RANK[r['status']] or
                       r.get('rva') != c.get('rva') or r['size'] != c.get('size'))
        if mismatch: bad.append('%s %s!%s: %s -> %s' % (*key, [r.get(f) for f in ('status','rva','size')], [c.get(f) for f in ('status','rva','size')]))
    if exact:
        bad += ['new row: %s %s!%s' % k for k in b.keys() - a.keys()]
    return bad

def compact(status, suite, root):
    man = suites.manifest(suite, root)
    owners = {suites.object_name(t): t['source'] for t in man['translation_units']}
    return {m: [[r['obj'], stable_symbol(m,r['obj'],r['func']), r.get('rva'), r['size'], r['status'], owners.get(r['obj'], 'ORIGINAL_BINARY_LIBRARY')]
                for r in sorted(s['results'], key=lambda r:(r['obj'],r['func'])) if r['status'] in STRICT]
            for m,s in status.items() if m in man['modules']}

def expand(ledger):
    return {m: {'results':[dict(obj=r[0],func=r[1],rva=r[2],size=r[3],status=r[4],tu=r[5]) for r in rr]}
            for m,rr in ledger.get('images',{}).items()}

def updated(ledger, status, suite, root):
    ledger = json.loads(json.dumps(ledger))
    ledger.setdefault('version',1)
    ledger.setdefault('columns',['object','symbol','rva','size','status','tu'])
    ledger.setdefault('images',{}).update(compact(status,suite,root))
    return ledger

def write_build(root, suite, status):
    p = Path(root)/'recon/strict_ledger.json'
    ledger = json.loads(p.read_text()) if p.exists() else {}
    # A build must not silently erase an existing strict claim.
    subset = {m:s for m,s in expand(ledger).items() if m in status and m in suites.manifest(suite,root)['modules']}
    bad = compare(subset,status)
    if bad: raise RuntimeError('Ledger regression; ledger unchanged:\n'+'\n'.join(bad[:20]))
    data = updated(ledger,status,suite,root)
    p.parent.mkdir(parents=True,exist_ok=True)
    fd,name = tempfile.mkstemp(dir=p.parent,prefix='.ledger-')
    try:
        with os.fdopen(fd,'w') as f: json.dump(data,f,separators=(',',':')); f.write('\n')
        os.replace(name,p)
    finally:
        Path(name).unlink(missing_ok=True)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--baseline',type=Path,required=True)
    ap.add_argument('--root',type=Path,default=suites.ROOT)
    a=ap.parse_args(); failures=[]
    for suite in suites.SUITES:
        b=json.loads((a.baseline/(suite+'.json')).read_text())
        c=json.loads((a.root/'analysis'/f'{suite}_recon_status.json').read_text())
        bad=compare(b,c,exact=True); failures+=bad
        print('%s: %d per-function differences'% (suite,len(bad)))
        for m,s in c.items():
            rr=[r for r in s['results'] if r['status'] in STRICT]
            print('  %s: %d / %d B strict'%(m,len(rr),sum(r['size'] for r in rr)))
    for x in failures[:30]: print(x)
    raise SystemExit(bool(failures))

if __name__=='__main__': main()
