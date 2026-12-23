"""Compare our sources with the unoptimised builds of related Monolith programs, statement by statement.

  python -B tools/restore/odcompare.py build [--jobs 4]      compile every engine unit with /Od into build/od and compare
  python -B tools/restore/odcompare.py try UNIT [--all]      compile one source again and show its differences (--all: also large ones)
  (any of them) --program softsnd.dll|ima.dll               the sound or music driver in place of Server.dll
  python -B tools/restore/odcompare.py list [REGEX]          ratio, size and debug address of each compared function
  python -B tools/restore/odcompare.py diff NAME             the differing instructions of one function

Without optimization VC5 translates one statement after the other and gives every local variable its own place in the frame. So
equal instructions mean equal statements, conditions, temporaries and calls. The debug programs are the server of Shogo 2.2 (January
1999), the sound driver of the Shogo alpha patch (October 1998) and the music driver of the DirectEngine developer pack (May 1998).
They are other versions and check assertions, so a difference is a question, never a proof. The game's own bytes stay the only proof.
Frame places are numbered by first use, addresses and the offsets of members are masked for the ratio.
"""
import collections, csv, difflib, json, os, re, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import restore as R
import capstone, pefile

sys.path.insert(0, str(R.W / 'scripts'))
import debug_sibling as D

MAIN = Path(os.environ.get('BLOOD2_ORACLE_ROOT', D.ROOT))          # a workspace has no analysis/ and no build/engine_evidence/
D.FUNCTIONS = str(MAIN / Path(D.FUNCTIONS).relative_to(D.ROOT))
DEBUG = {'Server.dll': Path(D.DEBUG_DLL).relative_to(D.ROOT), 'softsnd.dll': 'build/candidates/shogo_patches/shogo_ap/SoftSnd.dll',
         'ima.dll': 'build/engine_evidence/os_ltdev/image/ima.dll'}
PROGRAM = 'Server.dll'
if '--program' in sys.argv:
    PROGRAM = sys.argv.pop(sys.argv.index('--program') + 1)
    sys.argv.remove('--program')
OUT = R.W / 'build' / 'od'
REPORT = OUT / (PROGRAM + '.json')
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
PUSHES = ('push ebx', 'push esi', 'push edi', 'pop edi', 'pop esi', 'pop ebx')


OURS = 0x70000000                              # the addresses of our objects while they are compared


def normal(code, masked=(), image=(OURS, OURS + 0x1000000)):
    """The instructions of CODE with frame places numbered by first use. MASKED: offsets of relocated words, IMAGE: address range of the program."""
    out, frame, code = [], {}, bytearray(code)
    for m in masked:
        code[m:m + 4] = (OURS + 0x1000).to_bytes(4, 'little')
    code = bytes(code)
    for i in MD.disasm(code, 0):
        s = ('%s %s' % (i.mnemonic, i.op_str)).strip()
        if i.mnemonic == 'int3' or i.mnemonic == 'nop':
            continue
        if i.mnemonic == 'call' and s.startswith('call 0x'):
            s = 'call ADDR'
        s = re.sub(r'0x[0-9a-f]{6,8}', lambda m: 'ADDR' if image[0] <= int(m[0], 16) < image[1] else m[0], s)
        if i.mnemonic.startswith('j'):
            s = i.mnemonic
        s = re.sub(r'\[ebp - (0x[0-9a-f]+|\d+)', lambda m: '[L%d' % frame.setdefault(m[1], len(frame)), s)
        out.append(s)
        if i.mnemonic == 'ret':
            break
    body = [s for s in out if s not in PUSHES]
    return ['frame' if s.startswith('sub esp,') and k < 4 else s for k, s in enumerate(body)]


def ours(jobs, unit=''):
    """{symbol: (source, instructions)} of the units of the program compiled without optimization."""
    todo = [j for j in R.jobs_of_manifests() if j[3] == PROGRAM and unit in j[2]['source']]

    def one(job):
        obj = OUT / R.suites.object_name(job[2])
        for more in (['/D_DEBUG'], []):                       # with the assertions of the debug build where the unit allows it
            done, err = R.vc5phase._compile_tu(job[1], job[2], job[3], str(R.W), str(obj), extra=['/Od', '/Ob0', *more])
            if done is not None:
                return job[2]['source'], {k: normal(c, [r[0] for r in refs]) for k, (c, refs) in R.functions(obj).items()}, None
        return job[2]['source'], None, err
    found, failed = {}, []
    with ThreadPoolExecutor(jobs) as pool:
        for src, fs, err in pool.map(one, todo):
            if fs is None:
                failed.append((src, err[-600:]))
            for k, v in (fs or {}).items():
                found.setdefault(k, (src, v))
    for f in failed:
        print('COMPILE FAILED', *f)
    return found


def debug_bodies():
    pe = pefile.PE(str(MAIN / DEBUG[PROGRAM]), fast_load=True)
    base, text = pe.OPTIONAL_HEADER.ImageBase, pe.sections[0]
    lo, data = text.VirtualAddress, text.get_data()
    span = (base, base + pe.OPTIONAL_HEADER.SizeOfImage)
    starts = [m.start() for m in re.finditer(rb'(?<=[\xcc\xc3\x00-\xff])\x55\x8b\xec', data)]
    starts = [s for s in starts if s == 0 or data[s - 1] == 0xcc or data[s - 1] == 0xc3 or data[s - 3] == 0xc2]
    return {lo + s: normal(data[s:min(s + 0x4000, starts[k + 1] if k + 1 < len(starts) else len(data))], image=span) for k, s in enumerate(starts)}


def loose(body):
    """BODY without the offsets of members, zero included: two versions of the engine have different layouts."""
    out = []
    for s in body:
        s = re.sub(r'\[(e..)(?: \+ (?:0x[0-9a-f]+|\d+))?\]', lambda m: m[0] if m[1] == 'ebp' else '[%s + MEMBER]' % m[1], s)
        s = re.sub(r'\[(?!L\d|ebp)(.*?) \+ (?:0x[0-9a-f]+|\d+)\]', r'[\1 + MEMBER]', s)
        s = re.sub(r'^add (e..), (?:0x[0-9a-f]+|\d+)$', r'add \1, MEMBER', s)
        out.append(re.sub(r'^call (?:0x[0-9a-f]+|\d+)$', 'call ADDR', s))           # a function that calls itself
    return out


def ratio(a, b):
    a, b = loose(a), loose(b)
    return 1.0 if a == b else min(0.9999, difflib.SequenceMatcher(None, a, b, autojunk=False).ratio())


def matched(mine):
    """[ratio, length, debug address, name, source, instructions] of each function: its most similar debug body."""
    debug = debug_bodies()
    exact, index = {}, {}
    for a, b in debug.items():
        exact.setdefault('\n'.join(loose(b)), []).append(a)
    grams = lambda x: set(zip(x, x[1:], x[2:]))
    for a, b in debug.items():
        for t in grams(b):
            index.setdefault(t, []).append(a)
    mapped = {int(r['rva'], 16): int(r['debug_sibling']['rva'], 16) for r in D.server_functions() if 'debug_sibling' in r} if PROGRAM == 'Server.dll' else {}
    rva = {}
    with (R.W / 'recon' / 'state' / (PROGRAM + '.tsv')).open(encoding='utf-8', newline='') as f:
        for row in csv.reader(f, delimiter='\t'):
            if len(row) > 3 and row[2].startswith('0x'):
                rva.setdefault(row[1], int(row[2], 16))
    rows = []
    for name, (src, body) in sorted(mine.items()):
        if len(body) < 6:
            continue
        same, at = exact.get('\n'.join(loose(body)), []), mapped.get(rva.get(name))
        if same:
            rows.append((1.0, len(body), at if at in same else same[0], name, src, body))
            continue
        votes = collections.Counter()
        for t in grams(body):
            hits = index.get(t, ())
            if len(hits) < 60:
                votes.update({a: 1.0 / len(hits) for a in hits})
        cand = [at] if at in debug else [a for a, _ in votes.most_common(6)]
        if cand:
            best = max(cand, key=lambda a: ratio(body, debug[a]))
            rows.append((round(ratio(body, debug[best]), 4), len(body), best, name, src, body))
    return rows, debug


def build(args):
    OUT.mkdir(parents=True, exist_ok=True)
    rows, debug = matched(ours(int(args[args.index('--jobs') + 1]) if '--jobs' in args else 4))
    REPORT.write_text(json.dumps({'rows': rows, 'debug': {str(k): v for k, v in debug.items()}}))
    n = lambda lo, hi: sum(lo < r[0] <= hi for r in rows)
    print('%d functions of ours, %d debug functions; %d have the same statements, %d are above 0.9, %d above 0.7'
          % (len(rows), len(debug), n(.99995, 1), n(.9, .99995), n(.7, .9)))


def show(r, debug, context=0):
    print('## %s  %s  debug %x  %.3f  %d instructions' % (r[3], r[4], r[2], r[0], r[1]))
    a, b = loose(debug[r[2]]), loose(r[5])
    for op, i, j, k, l in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op != 'equal':
            print('   at %d\n      SHOGO  %s\n      OURS   %s' % (i, ' | '.join(a[i:j]), ' | '.join(b[k:l])))


def attempt(args):
    OUT.mkdir(parents=True, exist_ok=True)
    rows, debug = matched(ours(4, args[0]))
    print('%d of %d functions have the same statements' % (sum(r[0] == 1 for r in rows), len(rows)))
    for r in sorted(rows, key=lambda r: -r[0]):
        if r[0] < 1 and (r[0] > .7 or '--all' in args):
            show(r, debug)


def load():
    d = json.loads(REPORT.read_text())
    return d['rows'], {int(k): v for k, v in d['debug'].items()}


def listing(args):
    rows, _ = load()
    for r in sorted(rows, key=lambda r: (-r[0], r[4])):
        if not args or re.search(args[0], r[3] + ' ' + r[4]):
            print('%.3f %5d %6x %s %s' % (r[0], r[1], r[2], r[3][:70], r[4]))


def diff(args):
    rows, debug = load()
    for r in rows:
        if args[0] in r[3]:
            show(r, debug)


if __name__ == '__main__':
    {'build': build, 'try': attempt, 'list': listing, 'diff': diff}.get(sys.argv[1] if len(sys.argv) > 1 else '', lambda a: sys.exit(__doc__))(sys.argv[2:])
