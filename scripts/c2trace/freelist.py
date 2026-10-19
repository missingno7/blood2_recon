"""Diagnostic port of blupi_recon/tools/c2trace/freelist.py (Codex lane codex-alloc, 2026-10-19).
Free-list / first group split trace and forced-drop diagnostic (BLUPI-ALLOC-15 mechanism, vc5.json VC5-RA-14).
OURS: Blood II capture/comparison integration; compiler memory perturbations never candidates.
"""
import argparse,json,time,uuid
import alloc_common as F
FREEHEAD, SNAPSHOT, DROP_PASS, DROP_CHECK, DROP_PATH = 0x493230, 0x42491e, 0x41a6f8, 0x41a775, 0x41a73e
ALLOC, FREE, REBUILD, CHILD_RET = 0x40ebb6, 0x40ecd2, 0x437e67, 0x4386b9
def function_name(p):
    sy = p.u32(p.u32(0x48fb48))
    return p.rd(p.u32(sy + 24), 200).split(b"\0")[0].decode("ascii", "replace")


def describe(p, a):
    n = F.words(p, a, 17)
    d = n[0]
    kind = p.rd(d + 4, 1)[0] if d else None
    value = None
    if kind == 13:
        literal = p.u32(d + 0x28)
        if literal and p.rd(literal + 8, 1)[0] == 7:
            value = F.signed(p.u32(literal + 0x18))
    return dict(lr=n[7], kind=kind, source_id=p.u32(d + 28) if d else None, refs=n[9], value=value)


def free_list(p, limit=64):
    out, a = [], p.u32(FREEHEAD)
    while a and len(out) < limit:
        out.append(p.u32(a + 0x1c))
        a = p.u32(a + 0x2c)
    return out


def replay(name, selector, force=()):
    cap = F.load(name)[0]
    dest = F.clone(cap, "freelist")
    st = dict(active=False, passes=0, rebuilds=0, frees=[], forced=[], checked=[], group=None, top=None, children=[], boundaries=[], boundary_call=-1)
    pending, started = {}, time.monotonic()

    def hit(p, c, a):
        if time.monotonic() - started > 300:
            raise KeyboardInterrupt("bounded replay")
        if pending.get(a):
            pending[a].pop()(p, c)
            return
        if a == SNAPSHOT:
            st["active"] = selector in function_name(p)
            for q in (DROP_PASS, DROP_CHECK, FREE, ALLOC, REBUILD, 0x40fbfa, 0x40fcc9):
                if st["active"]:
                    p.arm(q)
                elif q in p.orig:
                    p.wr(q, p.orig.pop(q))
            return
        if not st["active"]:
            return
        if a == DROP_PASS:
            st["passes"] += 1
        elif a == DROP_CHECK and st["passes"] == 1:
            st['checked'].append(describe(p,c.Eax))
            if p.u32(c.Eax + 0x1c) in force:
                st["forced"].append(describe(p, c.Eax))
                c.Eip = DROP_PATH
        elif a == FREE and st["rebuilds"] == 0:
            st["frees"].append(dict(caller=hex(p.u32(c.Esp)), **describe(p, c.Ecx)))
        elif a == REBUILD:
            st["rebuilds"] += 1
            if st["rebuilds"] == 1:
                st["group"], st["top"] = F.bitset(p, c.Edx), free_list(p)
        elif a == ALLOC and st["rebuilds"] == 1 and p.u32(c.Esp) == CHILD_RET:
            pending.setdefault(CHILD_RET, []).append(lambda p, c: st["children"].append(describe(p, c.Eax)))
            p.arm(CHILD_RET)
        elif a == 0x40fbfa:
            st['boundary_call']+=1
        elif a == 0x40fcc9:
            st['boundaries'].append(dict(call=st['boundary_call'], boundary=hex(c.Ebp), mode=p.u32(c.Esp+0x34), **describe(p,c.Esi)))

    obj = F.owned_run(dest, (SNAPSHOT,), hit)
    return st, obj


def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('cmd',choices=['capture','trace','force']);ap.add_argument('name');ap.add_argument('ranges',nargs='*');ap.add_argument('--function');ap.add_argument('--json');ap.add_argument('--module',choices=['Client.exe','Server.dll']);ap.add_argument('--src');a=ap.parse_args()
 if a.cmd=='capture':
  if len(a.ranges)!=1:ap.error('capture requires NAME and one TU')
  return F.blood.capture(a.name,a.ranges[0],a.src,a.module)
 if not a.function or not a.json:ap.error('trace/force require --function and --json')
 reports=[]
 for forced in ([set()] if a.cmd=='trace' else [{int(n) for n in x.split(',')} for x in a.ranges]):
  state,obj=replay(a.name,a.function,forced);r=F.finish(a.name,a.function,obj,unperturbed=not forced);r.update(trace=state,force=sorted(forced));reports.append(r)
  print(json.dumps(r,indent=2),flush=True)
 F.save(a.json,reports)
if __name__=='__main__':main()
