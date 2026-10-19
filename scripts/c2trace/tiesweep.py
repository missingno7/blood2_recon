"""Diagnostic port of Blupi tiesweep: enum/flip/sweep equal-priority insertions.
+0x0c signed priority, +0x40 unsigned rank; exact ties newest first.
Front sets rank to UINT_MAX; back subtracts one priority and may cross a group.
A negative sweep only excludes these individual endpoint perturbations; splits and requeues remain open.
"""
import argparse,json,time
import alloc_common as F
import freelist
SNAPSHOT,INSERT=0x42491e,0x41b6fa
def node(p, a):
    d = freelist.describe(p, a)
    d.update(prio=F.signed(p.u32(a + 0x0c)), rank=p.u32(a + 0x40))
    return d


def replay(a, flip=None):
    cap = F.load(a.name)[0]
    dest = F.clone(cap, "tiesweep")
    st = dict(active=False, k=0, rows=[], stop=False)
    started = time.monotonic()

    def hit(p, c, addr):
        if time.monotonic() - started > 300:
            raise KeyboardInterrupt("bounded replay")
        if addr == SNAPSHOT:
            st["active"] = a.function in freelist.function_name(p)
            if st["active"]:
                p.arm(INSERT)
            elif INSERT in p.orig:
                p.wr(INSERT, p.orig.pop(INSERT))
            return
        if not st["active"] or addr != INSERT:
            return
        me = node(p, c.Ecx)
        equal = [x for x in (node(p, q) for q in F.chain(p, c.Edx, 0x14))] if c.Edx else []
        equal = [x for x in equal if x["prio"] == me["prio"]]
        k = st["k"]
        st["k"] += 1
        if equal and not st["stop"]:
            st["rows"].append(dict(k=k, **me, equal=len(equal), peers=equal))
        if a.until_value is not None and me["value"] == a.until_value and me["refs"] == a.until_refs:
            st["stop"] = True
        if flip and k == flip[0]:
            if flip[1] == "front":
                p.wr(c.Ecx + 0x40, (0xffffffff).to_bytes(4, "little"))
            elif flip[1] == "back":
                p.wr(c.Ecx + 0x0c, ((me["prio"] - 1) & 0xffffffff).to_bytes(4, "little"))
            else:
                p.wr(c.Ecx + 0x0c, (int(flip[1]) & 0xffffffff).to_bytes(4, "little"))

    obj = F.owned_run(dest, (SNAPSHOT,), hit)
    return st["rows"], F.finish(a.name, a.function, obj, unperturbed=flip is None)


def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('cmd',choices=['enum','flip','sweep']);ap.add_argument('name');ap.add_argument('args',nargs='*');ap.add_argument('--function',required=True);ap.add_argument('--json',required=True);ap.add_argument('--until-value',type=int);ap.add_argument('--until-refs',type=int);ap.add_argument('--max',type=int,default=0);a=ap.parse_args()
 if a.cmd=='flip':
  rows,d=replay(a,(int(a.args[0]),a.args[1]));F.save(a.json,dict(rows=rows,result=d));print(json.dumps(d,indent=2));return
 rows,base=replay(a);out=dict(rows=rows,baseline=base,flips=[]);F.save(a.json,out);print('BASE',json.dumps(base),flush=True)
 for r in rows:print(json.dumps(r),flush=True)
 if a.cmd=='sweep':
  for r in rows[:a.max or None]:
   for mode in ('front','back'):
    _,d=replay(a,(r['k'],mode));out['flips'].append(dict(k=r['k'],lr=r['lr'],mode=mode,result=d));F.save(a.json,out);print(r['k'],mode,json.dumps(d),flush=True)
if __name__=='__main__':main()
