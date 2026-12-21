"""Fast scored tries and search for one engine function (Client.exe / Server.dll), on the pinned copy of ai_decomp's matchkit.

  python tools/mk/mk.py list                              open functions that have source: score of the accepted text, facts that differ
  python tools/mk/mk.py asm NAME                          original instructions with the names they refer to
  python tools/mk/mk.py try NAME FILE...                  score each FILE (0 = exact) and show the differing regions of the best
  python tools/mk/mk.py solve NAME [FILE] [--seconds 60] [--jobs 6] [--out FILE]   mechanical search from that body
  options: --module Client.exe|Server.dll (default: the image where NAME is open), --symbol DECORATED, --quiet

FILE holds a body, from { to }, or a whole candidate copy of the translation unit. A body keeps the signature and everything around it.
Every result says whether accepted neighbours and the other image keep their code. Diagnostic only: nothing here accepts a match.
A hit still goes through scripts/agent/search.py and the promotion gate. Header changes need search.py --patch.
Listing helpers `named` and `regions` come from ai_decomp@02c30a5:tools/probes/drafts.py.
"""
import argparse
import difflib
import multiprocessing
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import adapter as A                                                    # noqa: E402
import capstone                                                        # noqa: E402
from ctypes_table import types                                         # noqa: E402
from matchkit.compile import msvc as V                                 # noqa: E402
from matchkit.search import auto, driver                               # noqa: E402
from matchkit.x86.facts import told                                    # noqa: E402
from matchkit.x86.score import decode, shapes                          # noqa: E402


def named(code, frame='esp', names=None):
    refs, out, at = dict(code.refs), [], 0
    to = {a: int(op, 0) for a, _, name, op in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm_lite(code.data, 0)
          if name[0] == 'j' and re.fullmatch(r'0x[0-9a-f]+|\d+', op)}
    for i in decode(code.data, frame):
        ref, more = next((refs[k] for k in range(at, at+i.size) if k in refs), None), ''
        if ref is not None:
            if isinstance(ref[1], tuple) and ref[1] and isinstance(ref[1][0], tuple):                              # alternatives: a constant and its address, shown as our side shows it
                ref = next((x for x in ref[1] if x[0] == 'constant'), ref[1][0])
            what = (names or {}).get(ref[1], ref[1]) if ref[0] == 'at' else ref[1]
            more = f' <{hex(what) if isinstance(what, int) else what}>'
        out.append((at, f'{i.name} {i.operands}'+(f' slot{"_".join(f"{h:x}" for h in i.homes)}' if i.homes else '')+more+(f' ->+{to[at]:04x}' if at in to else '')))
        at += i.size
    return out


def bare(s):
    return s.split(' slot')[0].split(' ->')[0]


def regions(want, got, names, frame='esp', most=90):
    a, b, n = named(want, frame, names), named(got, frame, names), 0
    print(f'original {len(want.data)} bytes {len(a)} instructions, yours {len(got.data)} bytes {len(b)}. Regions, original | yours:')
    for op, i, j, u, v in difflib.SequenceMatcher(None, shapes(want.data, frame), shapes(got.data, frame), autojunk=False).get_opcodes():
        if n >= most:
            return print('  ... more regions')
        if op == 'equal':
            bad = [k for k in range(j-i) if bare(a[i+k][1]) != bare(b[u+k][1])]
            if bad:
                print(f'  same instructions, other registers or references: {len(bad)} from +{a[i+bad[0]][0]:04x}')
                for k in bad[:4]:
                    print(f'      {a[i+k][1][:60]:62}| {b[u+k][1][:60]}')
                n += 5
            continue
        print(f'  @+{a[min(i, len(a)-1)][0]:04x}')
        for k in range(min(max(j-i, v-u)+2, 32)):
            x = a[i-1+k] if 0 <= i-1+k < min(j+1, len(a)) else None
            y = b[u-1+k] if 0 <= u-1+k < min(v+1, len(b)) else None
            if x or y:
                print(f"    {x[1][:64] if x else '-':66}| {y[1][:64] if y else '-'}")
                n += 1


def find(name, module=None, symbol=None):
    """(module, source, name, symbol) of an open function, or of an accepted one when --module and --symbol say which"""
    if module and symbol:
        for t in A.MAN['translation_units']:
            if module in t['modules'] and any(r['obj'] == Path(t['source']).stem+'.obj' and r['func'] == symbol for r in A.status()[module]['results']):
                return module, t['source'], name, symbol
    got = [c for c in cases() if c[2].split('::')[-1] == name.split('::')[-1] and (not module or c[0] == module) and (not symbol or c[3] == symbol)]
    if len(got) != 1:
        raise SystemExit(f'{len(got)} open functions are called {name}: {got}. Use --module and --symbol')
    return got[0]


def cases():
    out = []
    for m in ('Client.exe', 'Server.dll'):
        for r in A.open_functions(m):
            tu = [t for t in A.MAN['translation_units'] if Path(t['source']).stem+'.obj' == r['obj'] and m in t['modules']]
            if len(tu) == 1:
                out.append((m, tu[0]['source'], V.plain(r['func']), r['func']))
    return out


def args_of(case, text=None):
    m, source, name, symbol = case
    a = list(A.args(source, [name], m, {name: symbol}))
    if text is not None:
        a[1] = text
    return tuple(a)


def peers(case, text):
    """Accepted functions of the unit that this whole-file candidate loses, in each image (the target itself in the other image)"""
    m, source, name, symbol = case
    t, lost = A.unit(source), []
    for x in [m]+[y for y in t['modules'] if y != m]:
        data, log = A.compiler(t, x)([text.replace('\r\n', '\n')], real=True)[0]
        old, _ = A.compiler(t, x)([A.text(t).replace('\r\n', '\n')], real=True)[0]
        if data is None:
            return [f'{x}: does not compile: {log[-600:]}']
        new, old = V.Object(data), V.Object(old)
        lost += [f'{x}: {s}' for s in A.strict(t, x) if s in old.where and (x != m or s != symbol) and (s not in new.where or new.code(s) != old.code(s))]
    return lost


def score(case, text):
    """(score or None, message, problem, its code)"""
    body = text.replace('\r\n', '\n').strip()
    m, source, name, symbol = case
    if body.startswith('{'):
        p = V.Functions(*args_of(case))
        got = p.evaluate([body]).get(body)
        if not got:
            return None, 'not compiled or refused: '+str(p.refusal(body))[:1500], p, None
        return got.score, p.confirm(body) or 'target, neighbours and other image hold', p, p.batch([body])[0][name]
    if name not in V.definitions(text.replace('\r\n', '\n')):
        return None, 'the file neither starts with { nor defines '+name, None, None
    data, log = A.compiler(A.unit(source), m)([text.replace('\r\n', '\n')], real=True)[0]
    if data is None:
        return None, 'does not compile: '+log[-1500:], None, None
    p = V.Functions(*args_of(case, text))
    s = p.start()
    got = p.evaluate([s]).get(s)
    lost = peers(case, text)
    return got.score, 'neighbours changed: '+', '.join(lost[:12]) if lost else 'neighbours and other image hold', p, p.batch([s])[0][name]


def attempt(case, files, quiet):
    names = {a: n for n, a in sorted(A.places(case[0], Path(case[1]).stem+'.obj').items(), reverse=True)}
    rows = []
    for f in files:
        try:
            s, why, p, code = score(case, Path(f).read_bytes().decode('latin1'))
        except ValueError as e:
            s, why, p, code = None, str(e)[:800], None, None
        print(f'{f}: score {"-" if s is None else format(s, "g")}; {why}', flush=True)
        if s is not None:
            rows.append((s, f, p, code))
    if rows and not quiet:
        s, f, p, code = min(rows, key=lambda r: r[0])
        want = p.target[case[2]]
        facts = told(want, code, 'esp', names)
        print(f'best {f}'+(f'. ANOTHER PROGRAM? times in the original:yours  {facts}' if facts else ''))
        regions(want, code, names)


def solve(case, file, seconds, jobs, out):
    p = V.Functions(*args_of(case))
    _, b, e = p.places[case[2]]
    body = Path(file).read_bytes().decode('latin1').replace('\r\n', '\n').strip() if file else p.source[b:e]
    ty = types()
    r = driver.relay(V.Functions, args_of(case), body, lambda t, full: auto.template(t, ty, full, []), seconds/60, types=ty, jobs=jobs)
    print(str(r)[:5000])
    text = r.exact[0][0] if r.exact else (r.faithful or r.best[0])[2] if r.best else ''
    if out and text:
        Path(out).write_text(text, 'latin1')


def row(c):
    p = V.Functions(*args_of(c))
    s = p.start()
    return f'{c[0]:11}{c[2]:36}{len(p.target[c[2]].data):5} B  score {p.evaluate([s])[s].score:8.1f}  {c[1]}  {p.facts([s]).get(s) or ""}'[:260]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=('list', 'asm', 'try', 'solve'))
    ap.add_argument('name', nargs='?')
    ap.add_argument('files', nargs='*')
    ap.add_argument('--module')
    ap.add_argument('--symbol')
    ap.add_argument('--seconds', type=float, default=60)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--out')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args()
    (A.B/'build/mk').mkdir(parents=True, exist_ok=True)
    if a.mode == 'list':
        with multiprocessing.Pool(a.jobs) as pool:
            for line in pool.imap(row, cases(), chunksize=1):
                print(line, flush=True)
        return
    case = find(a.name, a.module, a.symbol)
    if a.mode == 'asm':
        code = args_of(case)[3][case[2]]
        names = {x: n for n, x in sorted(A.places(case[0], Path(case[1]).stem+'.obj').items(), reverse=True)}
        print(f'{case}\n{len(code.data)} bytes')
        for o, t in named(code, 'esp', names):
            print(f'+{o:04x}  {t}')
    elif a.mode == 'try':
        attempt(case, a.files, a.quiet)
    else:
        solve(case, a.files[0] if a.files else None, a.seconds, a.jobs, a.out)


if __name__ == '__main__':
    multiprocessing.freeze_support()
    main()
