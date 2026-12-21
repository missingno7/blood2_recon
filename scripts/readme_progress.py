"""Regenerate the progress section of README.md (between the progress:begin/end markers).

    python scripts/readme_progress.py           # rewrite README.md
    python scripts/readme_progress.py --print   # print the section only

Inputs:
  recon/state/*.tsv               accepted strict rows (EXACT_MATCH / FUNCTION_MATCH_STRICT), authoritative
  analysis/engine_functions.json  native function inventory (scripts/engine_inventory.py): fixed denominators
  analysis/match_status.json      game modules built from the released source (scripts/measure.py)

Only strict rows count. Denominators are the original images' first-party native functions (identified
CRT/MFC/DirectX/Intel math runtime code is excluded), never candidate sizes, so a bar can only grow
by proving more of the original. Strict row extents are merged per image (emitted COMDAT copies at one
address count once) and clipped to native function extents. SDK 24.2a renderer oracles have no native
inventory and are listed without a percentage.
"""
import argparse
import collections
import csv
import json
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ANALYSIS_ROOT = Path(os.environ.get('BLOOD2_ANALYSIS_ROOT', ROOT / 'analysis')).resolve()
README = ROOT / 'README.md'
BEGIN, END = '<!-- progress:begin -->', '<!-- progress:end -->'
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')

ENGINE = [  # (label, shipping image with a native inventory)
    ('LithTech engine client (Client.exe)', 'Client.exe'),
    ('LithTech engine server (Server.dll)', 'Server.dll'),
    ('Direct3D renderer (d3d.ren)', 'd3d.ren'),
    ('Software renderer (soft.ren)', 'soft.ren'),
    ('Sound driver (softsnd.dll)', 'softsnd.dll'),
    ('Interactive music driver (ima.dll)', 'ima.dll'),
]
ORACLES = ['d3d.ren@sdk24.2a', 'soft.ren@sdk24.2a']
GAME = [  # match_status key -> first-party origins (the rest is CRT/MFC/system library code)
    ('cshell_2.1', 'CShell.dll', ('game', 'BareList', 'LTGUIMgr')),
    ('object_2.1', 'Object.lto', ('game', 'BareList')),
    ('blood2sv_2.1', 'Blood2sv.exe', ('game', 'GameSpyMgr')),
]
LAUNCHERS = ['Blood2.exe', 'Launch.dll', 'DE_Msg.dll', 'AutoRun.exe']


def bar(done, total, width=30):
    frac = done / total if total else 0.0
    n = round(frac * width)
    return f"`{'█' * n}{'░' * (width - n)}` {100 * frac:5.1f}%"


def strict_rows(image):
    with open(ROOT / 'recon/state' / f'{image}.tsv', encoding='utf-8', newline='') as f:
        return [r for r in csv.DictReader(f, delimiter='\t') if r['status'] in STRICT]


def merged(rows):
    out = []
    for s, n in sorted({(int(r['rva'], 16), int(r['size'])) for r in rows}):
        if out and s <= out[-1][1]:
            out[-1][1] = max(out[-1][1], s + n)
        else:
            out.append([s, s + n])
    return out


def covered(extents, s, e):
    return sum(min(b, e) - max(a, s) for a, b in extents if a < e and b > s)


def collect():
    import suites
    modules = suites.inventory_modules(ROOT)
    inv = json.load(open(ROOT / 'analysis/engine_functions.json', encoding='utf-8'))['functions']
    native = collections.defaultdict(list)
    for f in inv:
        if suites.inventory_state(f, modules.get(f['module'], {})) != 'THIRD_PARTY_EXTERNAL':
            native[f['module']].append((int(f['rva'], 16), f['size']))
    rows = []
    for label, image in ENGINE:
        ext = merged(strict_rows(image))
        funcs = native[image]
        done = [covered(ext, s, s + n) for s, n in funcs]
        rows.append((label, sum(done), sum(n for _s, n in funcs),
                     sum(d == n for d, (_s, n) in zip(done, funcs)), len(funcs)))
    ms = json.load(open(ANALYSIS_ROOT / 'match_status.json', encoding='utf-8'))
    game = [0, 0]
    for key, _name, origins in GAME:
        for o in origins:
            s, t = ms[key]['bytes_by_origin'].get(o, (0, 0))
            game[0] += s
            game[1] += t
    oracles = [(img, rs) for img in ORACLES for rs in [strict_rows(img)]]
    launch = sum(n for m in LAUNCHERS for _s, n in native[m])
    return rows, game, ms['_meta'].get('generated', '?')[:10], oracles, launch


def render():
    rows, game, game_date, oracles, launch = collect()
    names = ', '.join(n for _k, n, _o in GAME)
    lines = [BEGIN, '', '| Part | Byte-identical (STRICT) | Functions | Bytes |', '|---|---|---:|---:|']
    for label, done, total, fd, ft in rows:
        lines.append(f'| {label} | {bar(done, total)} | {fd:,} / {ft:,} | {done:,} / {total:,} |')
    lines.append(f'| Game code from the released source ({names}) | {bar(game[0], game[1])} | — | '
                 f'{game[0]:,} / {game[1]:,} |')
    eng = [sum(r[i] for r in rows) for i in (1, 2)]
    lines.append(f'| **LithTech engine, renderers and drivers** | {bar(*eng)} | {sum(r[3] for r in rows):,} / '
                 f'{sum(r[4] for r in rows):,} | {eng[0]:,} / {eng[1]:,} |')
    whole = (eng[0] + game[0], eng[1] + game[1])
    lines.append(f'| **Whole game (engine + game code)** | {bar(*whole)} | — | {whole[0]:,} / {whole[1]:,} |')
    lines.append('')
    lines.append('- Engine rows: strict extents from `recon/state/*.tsv` against the first-party native functions of '
                 'the shipping 2.1 images (`scripts/engine_inventory.py`); identified CRT/MFC/DirectX/Intel math runtime code is '
                 'excluded. A function counts when every byte of it is covered by strict rows.')
    lines.append('- The compiler puts some small functions into several objects, and the linker keeps one copy. Any exact copy of ours '
                 'counts. `python scripts/agent/discarded.py` shows where the kept copy is not the exact one. '
                 '`recon/discarded_copies.tsv` lists our discarded copies that differ; they never count.')
    lines.append(f'- Game code: strict FUNCTION_MATCH bytes of first-party objects in full builds of the released '
                 f'source (`scripts/measure.py`, measured {game_date}); CRT/MFC objects are not counted.')
    lines.append('- SDK 24.2a renderer oracles (comparison images, no native inventory): ' + '; '.join(
        f'{img} {len(rs):,} strict functions, {sum(int(r["size"]) for r in rs):,} bytes' for img, rs in oracles) + '.')
    lines.append(f'- Launcher and setup programs ({", ".join(LAUNCHERS)}; {launch:,} first-party bytes) are classified '
                 'but not counted; GOALS.md reconstructs them only when their value justifies it.')
    lines.append('- Linking runnable executables, first-party resources and gameplay validation are separate closure '
                 'steps; `recon/state` lists the strict functions per image.')
    lines += ['', END]
    return '\n'.join(lines)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--print', action='store_true', help='print the section instead of rewriting README.md')
    a = ap.parse_args()
    section = render()
    if a.print:
        sys.stdout.buffer.write((section + '\n').encode('utf-8'))
        return
    raw = README.read_bytes().decode('utf-8')
    nl = '\r\n' if '\r\n' in raw else '\n'
    text = raw.replace('\r\n', '\n')
    if BEGIN not in text or END not in text:
        sys.exit('README.md has no progress markers')
    head, rest = text.split(BEGIN, 1)
    tail = rest.split(END, 1)[1]
    README.write_bytes((head + section + tail).replace('\n', nl).encode('utf-8'))
    print('README.md progress section updated')


if __name__ == '__main__':
    main()
