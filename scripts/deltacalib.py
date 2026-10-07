"""Calibrate deltaclass with strict cross-module positives and nearest-size negatives.

Usage: python scripts/deltacalib.py

Every positive is the same strict object function built into both Server.dll and Client.exe.
Each negative pairs its Server.dll function with a different shared strict function of nearest size
in Client.exe. This calibrates an exploratory classifier; it does not change strict verification.
"""
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import deltaclass as D

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')


def strict_rows(module):
    status = json.load(open(os.path.join(ROOT, 'analysis', 'engine_recon_status.json'), encoding='utf-8'))
    rows = {}
    for row in status[module]['results']:
        if row.get('status') not in STRICT or not row.get('rva'):
            continue
        key = (row['obj'], row.get('qfunc') or row['func'])
        rows.setdefault(key, []).append(row)
    # If a same object function is emitted more than once, use the lowest-RVA proven occurrence.
    return {key: sorted(items, key=lambda r: int(r['rva'], 16))[0] for key, items in rows.items()}


def summarize(title, results):
    counts = collections.Counter()
    sizes = collections.Counter()
    total = 0
    for cls, nbytes in results:
        counts[cls] += 1
        sizes[cls] += nbytes
        total += nbytes
    print('%s: %d pairs, %d target bytes' % (title, len(results), total))
    for cls in sorted(counts):
        print('  %-28s %5d pairs %9d B' % (cls, counts[cls], sizes[cls]))
    good = sum(sizes[c] for c in D.NEAR_CLASSES)
    print('  NEAR/EXACT total           %5d pairs %9d B (%5.1f%%)' %
          (sum(counts[c] for c in D.NEAR_CLASSES), good, 100.0 * good / total if total else 0.0))
    return good, total, 100.0 * good / total if total else 0.0


def main():
    server = strict_rows('Server.dll')
    client = strict_rows('Client.exe')
    common = sorted(server.keys() & client.keys())
    print('Strict functions: Server.dll %d; Client.exe %d; same-source pairs %d; Server-only %d; Client-only %d' %
          (len(server), len(client), len(common), len(server.keys() - client.keys()), len(client.keys() - server.keys())))
    if not common:
        raise SystemExit('no same-source strict pairs found')

    images = {m: os.path.join(ROOT, 'assets', 'b2.1', m) for m in ('Server.dll', 'Client.exe')}
    names = {m: D.atlas_names(m) for m in images}
    positives = []
    for key in common:
        s, c = server[key], client[key]
        A = D.insns_pe(images['Server.dll'], int(s['rva'], 16), s['size'], names['Server.dll'])
        B = D.insns_pe(images['Client.exe'], int(c['rva'], 16), c['size'], names['Client.exe'])
        r = D.classify(A, B, asserted=True)
        positives.append((key, r['class'], r['bytes_target']))

    negatives = []
    for key in common:
        s = server[key]
        candidates = [other for other in client if other != key]
        if not candidates:
            continue
        other = min(candidates, key=lambda k: (abs(server[key]['size'] - client[k]['size']), k))
        A = D.insns_pe(images['Server.dll'], int(s['rva'], 16), s['size'], names['Server.dll'])
        c = client[other]
        B = D.insns_pe(images['Client.exe'], int(c['rva'], 16), c['size'], names['Client.exe'])
        r = D.classify(A, B, asserted=True)
        negatives.append((key, other, r['class'], r['bytes_target'], abs(s['size'] - c['size'])))

    print('Positive pair meaning: same object + decorated function, independently strict in both modules.')
    print('Negative pair meaning: each Server.dll target vs a different strict Client.exe function of nearest size.')
    pgood, ptotal, ppct = summarize('Positive', [(cls, nbytes) for _, cls, nbytes in positives])
    ngood, ntotal, npct = summarize('Negative', [(cls, nbytes) for _, _, cls, nbytes, _ in negatives])
    print('Negative nearest-size delta: max %d B; mean %.1f B' %
          (max((d for *_, d in negatives), default=0),
           sum(d for *_, d in negatives) / len(negatives) if negatives else 0.0))
    print('Expected calibration: positive near/exact 86-88%%; negative below 1%%. Observed: %.1f%% / %.1f%% (%s).' %
          (ppct, npct, 'within band' if 86.0 <= ppct <= 88.0 and npct < 1.0 else 'outside band'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
