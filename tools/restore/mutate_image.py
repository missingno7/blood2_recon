"""Does the whole-image comparison notice a changed byte? Alter settled bytes of an original image in memory and compare again.

  python -B tools/restore/mutate_image.py MODULE [--seed N] [--runs N] [--places N] [--at OFFSET ...]

Every run alters PLACES bytes in ranges that the stored report (imageproof.py MODULE) calls proven or displaced: single bits,
and, where the image has relocations, addresses replaced by the address of another site. An altered place that stays settled is
an error of the comparison. A run in which almost nothing stays settled tests nothing and counts as an error too.
With --at, each run changes one bit at every supplied settled file offset.

The function check refuses a changed file by its identity alone. It gets the true file here, so that only the whole-image
comparison sees the change. The altered copy lies in a temporary folder; the original is only read."""
import argparse
from bisect import bisect_right
import json
from pathlib import Path
import random
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
import imageproof as P

SETTLED = ('proven', 'displaced', 'one_reference', 'derived')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('module')
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--runs', type=int, default=4)
    ap.add_argument('--places', type=int, default=20)
    ap.add_argument('--at', action='append', type=lambda s: int(s, 0),
                    help='mutate this settled file offset, repeat for more offsets')
    args = ap.parse_args()
    base = json.loads((P.REPORTS / (args.module + '.json')).read_text(encoding='utf-8'))
    original, *rest = P.paths_for(args.module)
    raw, image, rnd = Path(original).read_bytes(), P.Image(original), random.Random(args.seed)
    if P.digest(raw) != base['sha256']['original']:
        raise SystemExit('the stored report belongs to another file; run imageproof.py first')
    if args.at:
        settled = [(r['start'], r['end']) for r in base['ranges']['original']
                   if r['domain'] == 'file' and r['status'] in SETTLED]
        if any(not any(lo <= at < hi for lo, hi in settled) for at in args.at):
            ap.error('--at requires a settled file offset')
    proof = P.linkcheck.fresh_proof
    P.linkcheck.fresh_proof = lambda module, _, folder, **k: proof(module, image, folder, **k)
    rows = [r for r in base['ranges']['original'] if r['domain'] == 'file' and r['status'] in ('proven', 'displaced') and
            r['kind'] != 'alignment padding' and r['section'] in ('.text', '.data', '.rdata', '.data1')]
    weights = [r['end'] - r['start'] for r in rows]
    by_rva = sorted((r['rva'], r['end'] - r['start'], r['start']) for r in rows)
    sites = []
    for site in sorted(image.relocs or ()):
        i = bisect_right(by_rva, (site, 1 << 40)) - 1
        if i >= 0 and site + 4 <= by_rva[i][0] + by_rva[i][1]:
            sites.append(by_rva[i][2] + site - by_rva[i][0])
    bad = 0
    with tempfile.TemporaryDirectory() as folder:
        copy = Path(folder) / Path(original).name
        P.paths_for = lambda module: (copy, *rest)
        for run in range(args.runs):
            data, places = bytearray(raw), set(args.at or ())
            for at in sorted(places):
                data[at] ^= 1 << rnd.randrange(8)
            while not args.at and len(places) < args.places:
                if sites and rnd.random() < .3:
                    at, other = rnd.sample(sites, 2)
                    if raw[at:at+4] == raw[other:other+4] or places & set(range(at - 3, at + 4)):
                        continue
                    data[at:at+4] = raw[other:other+4]
                    # The low bytes of two addresses can agree, so report the first byte that did change.
                    places.add(next(i for i in range(at, at + 4) if data[i] != raw[i]))
                else:
                    r = rnd.choices(rows, weights)[0]
                    at = rnd.randrange(r['start'], r['end'])
                    if data[at] == raw[at]:
                        data[at] ^= 1 << rnd.randrange(8)
                        places.add(at)
            copy.write_bytes(data)
            report = P.audit(args.module)
            found = [r for r in report['ranges']['original'] if r['domain'] == 'file']
            starts = [r['start'] for r in found]
            kept = sum(report['coverage']['original'].get(s, 0) for s in SETTLED)
            missed = [(at, row) for at in sorted(places) if (row := found[bisect_right(starts, at) - 1])['status'] in SETTLED]
            for at, row in missed:
                print('  NOT NOTICED: file offset %#x, %s, %s %s' % (at, row['status'], row['owner'], list(row['symbols'])[:2]))
            weak = kept < len(raw) // 100
            if weak:
                print('  almost nothing stays settled, so this run tested nothing; use fewer places')
            bad += len(missed) + weak
            print('%s run %d: %d places altered, %d not noticed, %d bytes still settled' % (
                args.module, run + 1, len(places), len(missed), kept), flush=True)
    return int(bad > 0)


if __name__ == '__main__':
    sys.exit(main())
