"""Seed pass (managers): try source variants of one function against its Blood II counterpart.

Usage:
  python scripts/seed_mgr_try.py SRC.cpp MODULE RVA FUNC_SUBSTR VARIANTS.txt [--define X] [--apply N]
  (--apply N writes variant N back into SRC.cpp)

VARIANTS.txt: blocks separated by lines '====', each block '<old text>\n----\n<new text>' applied to
a copy of SRC (the first block is the baseline 'as is' if it is empty). Each variant is compiled
with the module's engine flags (same include path as scripts/seed_mgr_build.py) and the number of
differing unmasked bytes at RVA is printed. Read-only for SRC; scratch files go to
build/seedpass/managers/try/.
"""
import json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool
import coff, pefile
from objmatch import patterns

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
MGR = os.path.join(ROOT, 'build', 'seedpass', 'managers')


def diffcount(image, rva, obj, sub):
    pe = pefile.PE(image, fast_load=True)
    o = coff.CoffObj(open(obj, 'rb').read())
    for i, sname, funcs, data, mask in patterns(o):
        fname = funcs[0][0] if funcs else sname
        if sub in fname:
            img = pe.get_data(rva, len(data))
            return sum(1 for k in range(len(data)) if mask[k] and img[k] != data[k]), len(data), fname
    return None, 0, None


def main(argv):
    src, mod, rva, sub, vf = argv[:5]
    apply_n = int(argv[argv.index('--apply') + 1]) if '--apply' in argv else None
    defs = []
    if '--define' in argv:
        defs = ['/D', argv[argv.index('--define') + 1]]
    rva = int(rva, 16)
    eng = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    cfg = eng['modules'][mod]
    env = toolchain_env(cfg['toolchain'], None)
    incs = []
    for d in ['build/seedpass/managers/layouts', 'build/seedpass/managers/src',
              'build/seedpass/managers/patched_misc'] + eng['include_dirs']:
        incs += ['/I', os.path.join(ROOT, d)]
    base = open(src).read()
    blocks = open(vf).read().split('\n====\n')
    out = os.path.join(MGR, 'try'); os.makedirs(out, exist_ok=True)
    for n, b in enumerate(blocks):
        text = base
        if b.strip():
            old, new = b.split('\n----\n')
            if old not in text:
                print('variant %d: old text not found' % n); continue
            text = text.replace(old, new)
        f = os.path.join(out, 'v%d_%s' % (n, os.path.basename(src)))
        open(f, 'w').write(text)
        obj = f[:-4] + '.obj'
        r = subprocess.run([tool(env, 'cl')] + cfg['cflags'].split() + defs + incs + ['/c', '/Fo' + obj, f],
                           env=env, capture_output=True, text=True, errors='replace')
        if r.returncode:
            print('variant %d: compile failed %s' % (n, r.stdout[-400:])); continue
        d, size, fname = diffcount(os.path.join(ROOT, cfg['image']), rva, obj, sub)
        print('variant %d: %s differing bytes (size %d) %s' % (n, d, size, fname))
        if apply_n == n:
            open(src, 'w').write(text)
            print('variant %d written back to %s' % (n, src))


if __name__ == '__main__':
    main(sys.argv[1:])
