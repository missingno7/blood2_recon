"""Measure in the shipped programs whether a whole source file was compiled without optimization.

usage: python scripts/agent/optimize_evidence.py SOURCE [--expanded NAME=REASON]...

Prints the evidence for the 'optimize-unit' record of SOURCE in recon/syntax_evidence.json: for each program the compiler flags, the
address of every function that the setting covers, and three functions of other files as a control. The accepted ledger gives the
addresses; the bytes come from the program. syntax_gate.unit_optimization checks all of it again whenever the setting or the
list of functions changes. A function that has no code of its own, because it is always expanded inline, needs a reason.
Exit status 1: the file does not show the setting in some program, so no record can be made.
"""
import argparse
import csv
import json
import sys

import agentlib as A
import syntax_gate as gate


def rows_of(image):
    with open(A.ROOT / 'recon' / 'state' / (image + '.tsv'), encoding='utf-8', newline='') as f:
        return [r for r in csv.DictReader(f, delimiter='\t') if r['rva'].startswith('0x')]


def measure(source, expanded):
    from pecompare import Image
    text = (A.ROOT / source).read_bytes().decode('latin-1')
    units = [i for i in gate.inspect(gate.preprocess(text), set()) if i.kind == 'optimize-unit']
    if not units:
        raise SystemExit('no optimization setting covers every function of ' + source)
    functions = json.loads(units[0].construct)[2]
    man = A.suites.manifest('engine') if source.startswith('src/engine') else A.suites.manifest('renderer')
    tu, = [t for t in man['translation_units'] if t['source'].lower() == source.lower()]
    native, bad = {}, []
    for module in tu['modules']:
        path = A.suites.input_path(man['modules'][module]['image'])
        image, rows = Image(str(path)), rows_of(module)
        framed = lambda r: bytes(image.get(int(r['rva'], 16), 3)) == gate.FRAME
        name = lambda r: A.undecorate(r['symbol'], True)
        ours = {name(r): r for r in rows if r['tu'].lower() == source.lower()}
        control = [r for r in rows if r['tu'].lower() != source.lower() and not framed(r) and int(r['size']) >= 64
                   and name(r) not in functions][:3]
        bad += [f'{module}: {f} ' + ('is optimized' if f in ours else 'has no accepted code; give --expanded') for f in functions
                if f not in expanded and not (f in ours and framed(ours[f]))]
        native[module] = {'image_sha256': gate.sha(image.data), 'cflags': tu.get('cflags', {}).get(module, man['modules'][module]['cflags']),
                          'functions': {f: ours[f]['rva'] for f in functions if f in ours and f not in expanded},
                          **({'expanded': {f: w for f, w in expanded.items() if f in functions}} if expanded else {}),
                          'control': {r['symbol']: r['rva'] for r in control}}
    item = units[0]
    return {'path': source, 'owner': item.owner, 'kind': item.kind, 'images': tu['modules'], 'construct': json.loads(item.construct),
            'range_sha256': item.range_sha256, 'multiplicity': 1, 'native': native}, bad


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('source')
    ap.add_argument('--expanded', action='append', default=[])
    a = ap.parse_args()
    record, bad = measure(a.source.replace('\\', '/'), dict(x.split('=', 1) for x in a.expanded))
    print(json.dumps(record, indent=1))
    for line in bad:
        print(line, file=sys.stderr)
    sys.exit(bool(bad))
