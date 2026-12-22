"""Check VC5 ordinary function order against the original RVAs in recon/state.

Run from the checkout with the usual compiler environment. Optional source
substrings and --module restrict the scan. function_order.tsv records reviewed
exceptions by module, source, decorated symbol and original RVA. COMDAT bodies
emitted with SELECT_ANY have no reliable ordinary source ordering.
"""
import argparse
from bisect import bisect_left
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import os
from pathlib import Path
import sys
import tempfile

import restore
from objcompare import Obj
import suites


EXCEPTIONS = 'recon/knowledge/semantics/function_order.tsv'
COLUMNS = ('module', 'source', 'symbol', 'rva', 'reason')


def ordinary_symbols(data):
    obj = Obj(data)
    symbols = sorted(obj.o.defined(), key=lambda s: (s['section'], s['value']))
    for symbol in symbols:
        section = symbol['section'] - 1
        if (symbol['type'] == 0x20 and obj.o.sections[section]['flags'] & 0x20
                and obj.comdat.get(section, (None,))[0] != 2):
            yield symbol['name']


def folded_rvas(rows):
    symbols = defaultdict(set)
    for (_, symbol), row in rows.items():
        if row['rva'].startswith('0x'):
            symbols[int(row['rva'], 16)].add(symbol)
    return {rva for rva, names in symbols.items() if len(names) > 1}


def differences(symbols, addresses, folded, documented=()):
    """Return symbols outside one longest ascending subsequence of original RVAs."""
    seq = [(s, addresses[s]) for s in symbols
           if s in addresses and addresses[s] not in folded
           and not s.startswith('_$E') and (s, addresses[s]) not in documented]
    tails, tail_indices, previous = [], [], []
    for i, (_, rva) in enumerate(seq):
        k = bisect_left(tails, rva)
        previous.append(tail_indices[k - 1] if k else -1)
        tails[k:k + 1] = [rva]
        tail_indices[k:k + 1] = [i]
    keep = set()
    i = tail_indices[-1] if tail_indices else -1
    while i != -1:
        keep.add(i)
        i = previous[i]
    return [item for i, item in enumerate(seq) if i not in keep]


def exceptions(path):
    out = defaultdict(dict)
    if path.exists():
        with path.open(encoding='utf-8', newline='') as stream:
            rows = csv.DictReader(stream, delimiter='\t')
            if tuple(rows.fieldnames or ()) != COLUMNS:
                raise ValueError(f'{path}: expected columns {COLUMNS}')
            for row in rows:
                if not all(row.get(c, '').strip() for c in COLUMNS):
                    raise ValueError(f'{path}:{rows.line_num}: incomplete exception')
                key = (row['symbol'], int(row['rva'], 16))
                unit = out[row['module'], row['source']]
                if key in unit:
                    raise ValueError(f'{path}:{rows.line_num}: duplicate exception')
                unit[key] = row['reason']
    return out


def main(argv=None):
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source', nargs='*', help='source path substrings')
    cli.add_argument('--module', action='append', help='image name (repeatable)')
    cli.add_argument('--jobs', type=int, default=6)
    args = cli.parse_args(argv)
    if args.jobs < 1:
        cli.error('--jobs must be positive')
    root = restore.W
    accepted = restore.accepted()
    jobs = []
    for job in restore.jobs_of_manifests():
        _, manifest, tu, module = job
        toolchain = tu.get('toolchain', {}).get(module, manifest['modules'][module]['toolchain'])
        if toolchain != 'msvc5_sp3' or module not in accepted:
            continue
        if args.module and module not in args.module:
            continue
        if args.source and not any(s.lower() in tu['source'].lower() for s in args.source):
            continue
        jobs.append(job)
    if not jobs:
        cli.error('no VC5 translation units selected')
    modules = {job[3] for job in jobs}
    folded = {module: folded_rvas(accepted[module]) for module in modules}
    known = exceptions(root / EXCEPTIONS)
    by_object = defaultdict(dict)
    for module in folded:
        for (obj, symbol), row in accepted[module].items():
            if row['status'] in restore.STRICT and row['rva'].startswith('0x'):
                by_object[module, obj][symbol] = int(row['rva'], 16)

    scratch = root / '.trial'
    scratch.mkdir(exist_ok=True)
    workers = min(args.jobs, 6, int(os.environ.get('BLOOD2_COMPILE_SLOTS', 6)))
    os.environ['BLOOD2_COMPILE_SLOTS'] = str(workers)
    with tempfile.TemporaryDirectory(prefix='funcorder-', dir=scratch) as work:
        def scan(index_job):
            index, job = index_job
            _, _, tu, module = job
            source = tu['source']
            obj = suites.object_name(tu).lower()
            path, error = restore.compile_job(job, root, Path(work) / f'{index}.obj')
            if path is None:
                return module, source, [], error
            bad = differences(ordinary_symbols(Path(path).read_bytes()), by_object[module, obj],
                              folded[module], known.get((module, source), {}))
            return module, source, bad, None

        bad_count = failures = 0
        with ThreadPoolExecutor(workers) as pool:
            for module, source, bad, error in pool.map(scan, enumerate(jobs)):
                if error is not None:
                    failures += 1
                    print(f'{module}\t{source}: {error}', file=sys.stderr)
                for symbol, rva in bad:
                    print(f'{module}\t{source}\t{symbol}\t{rva:#x}')
                bad_count += len(bad)
    print(f'{len(jobs)} units checked, {bad_count} unexplained order differences, {failures} compile failures',
          file=sys.stderr)
    return 2 if failures else int(bool(bad_count))


if __name__ == '__main__':
    sys.exit(main())
