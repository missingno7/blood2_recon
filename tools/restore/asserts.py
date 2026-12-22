"""Assertions of debug builds of the same engine: original expressions, with original member and local names, file and line.

  python tools/restore/asserts.py [REGEX]      all, or those whose text, file or function matches

Builds: the server of Shogo 2.2 beta, and three tools that contain engine code: the sound driver of an early developer release
(softsound.dll), the world processor (Processor.exe) and the model converter (3ds2abc.exe).

The debug build of January 1999 keeps every ASSERT(expression) as text with its source file and line. The function is our Server.dll name
where the debug function is mapped (analysis/engine_functions.json), otherwise the debug address."""
import json, re, sys
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parents[2] / 'scripts')]
import bisect, capstone, pefile, suites


BUILDS = {'server': 'shogo22beta/server.dll', 'softsound': 'os_ltdev/image/softsound.dll', 'processor': 'os_ltdev/image/Processor.exe',
          '3ds2abc': 'ltsdk242/data/utils/3ds2abc.exe'}


def load(build):
    root = suites.oracle_root()
    path = root / 'build' / 'engine_evidence' / BUILDS[build]
    if not path.exists():
        return []
    pe = pefile.PE(str(path))
    base, img = pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image()
    text = next(s for s in pe.sections if s.Name.startswith(b'.text'))
    lo, hi = text.VirtualAddress, text.VirtualAddress + text.Misc_VirtualSize

    def string(va):
        o = va - base
        if hi <= o < len(img):
            s = img[o:img.find(b'\0', o)]
            return s.decode('latin-1') if s and all(32 <= c < 127 or c == 9 for c in s) else None
    known = sorted((int(f['debug_sibling']['rva'], 16), f['names'][0] if f.get('names') else f['rva'], f['rva'])
                   for f in json.load(open(root / 'analysis' / 'engine_functions.json', encoding='utf-8'))['functions']
                   if build == 'server' and f.get('debug_sibling') and f['module'] == 'Server.dll')
    state = {}
    for l in open(root / 'recon' / 'state' / 'Server.dll.tsv', encoding='utf-8').read().splitlines()[1:]:
        c = l.split('\t')
        state.setdefault(int(c[2], 16), c[1])
    starts = [k[0] for k in known]
    code, out = bytes(img[lo:hi]), []
    # push line; push file; push expression; call _assert
    for m in re.finditer(rb'(?:\x68(....)|\x6a(.))\x68(....)\x68(....)\xe8', code, re.S):
        line = int.from_bytes(m[1] or m[2], 'little')
        f, e = (string(int.from_bytes(m[k], 'little')) for k in (3, 4))
        if f and e and re.search(r'\.(cpp|h|c|inl)$', f, re.I) and line < 20000:
            at = lo + m.start()
            # the start of the debug function: the last `push ebp; mov ebp, esp` before the assert
            s = lo + max(code.rfind(b'\x55\x8b\xec', 0, m.start()), 0)
            i = bisect.bisect_left(starts, s)
            who = '%#x' % s
            if i < len(starts) and starts[i] == s:
                who = state.get(int(known[i][2], 16), known[i][1])
            out.append((f.split('\\')[-1], line, who, e, at))
    return sorted(out, key=lambda x: (x[0].lower(), x[1]))


if __name__ == '__main__':
    rx = re.compile(sys.argv[1], re.I) if len(sys.argv) > 1 else None
    last = None
    for b, (f, line, who, e, at) in ((b, x) for b in BUILDS for x in load(b)):
        if rx is None or rx.search(' '.join((b, f, who, e))):
            if (f, line, e) != last:
                print('%s %s:%d  %s  [%s]' % (b, f, line, e, who))
            last = (f, line, e)
