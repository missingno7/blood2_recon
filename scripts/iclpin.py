"""Renderer compiler pin: compile candidate C with Intel C/C++ flag variants and check each function
against the shipping renderer at its expected RVA (relocation-wildcarded byte match).

Usage: python scripts/iclpin.py SOURCE.c IMAGE '{"FuncName": "0xRVA", ...}'
       (environment B2_ICL_TC=<scripts/env name> selects the compiler; default intel_cc_2.4)
Result 2026-10 (recon/renderer_pin/soft_slots.c vs assets/b2.1/soft.ren): ICL 2.4 -O2 -Qip reproduces
StartOptimized2D, EndOptimized2D, DeleteContext and UnbindTexture exactly; /G5 does not.
"""
import os, subprocess, sys, json
sys.path.insert(0, r'D:\Prog\blood2_recon\scripts')
import coff
from objmatch import patterns, find_all
import pefile

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'build', 'iclpin')
os.makedirs(HERE, exist_ok=True)
SRC, IMG, TARGETS = sys.argv[1], sys.argv[2], json.loads(sys.argv[3])
TC = os.environ.get('B2_ICL_TC', 'intel_cc_2.4')
VARIANTS = ['/O1', '/O2', '/O2 /G5', '/O2 /G6', '/Ox /G5', '/O2 /Qip', '/O2 /G5 /Qip', '/O3 /G5', '/O2 /G5 /Oy-']
pe = pefile.PE(IMG, fast_load=True)
ts = next(s for s in pe.sections if s.Characteristics & 0x20)
text = ts.get_data()[:ts.Misc_VirtualSize]
for v in VARIANTS:
    obj = os.path.join(HERE, 'o_' + v.replace('/', '').replace(' ', '_') + '.obj')
    cmd = 'call D:\\Prog\\blood2_recon\\scripts\\env\\%s.cmd >nul && icl /nologo -Qvc5 %s /c /Fo%s %s' % (TC, v, obj, SRC)
    r = subprocess.run(['cmd', '/d', '/c', cmd], capture_output=True, text=True)
    if r.returncode or not os.path.exists(obj):
        print('%-14s compile failed: %s' % (v, (r.stdout + r.stderr)[-300:].replace('\n', ' ')))
        continue
    o = coff.CoffObj(open(obj, 'rb').read())
    res = []
    for i, sname, funcs, data, mask in patterns(o):
        for fname, s0, e0 in funcs:
            name = fname.lstrip('_')
            if name not in TARGETS:
                continue
            hits = find_all(text, data[s0:e0], mask[s0:e0], limit=4)
            want = int(TARGETS[name], 16)
            ok = (want - ts.VirtualAddress) in hits
            res.append('%s:%s' % (name, 'MATCH' if ok else ('elsewhere' if hits else 'no')))
    print('%-14s %s' % (v, ' '.join(res)))
    os.remove(obj)
