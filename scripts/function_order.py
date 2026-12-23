"""Compare the function order of our linked programs with the original order, object by object.

The original position of a function shows where its source stood. The compilers keep the order of global functions,
and place static and inline functions by fixed rules (recon/knowledge/compiler: VC5-CTX-13, 15 and 16, ICL-CTX-02 and 06 to 08).
A difference here is a lead for the source, not an error in a function: every body can match in the wrong order.

  python scripts/function_order.py [IMAGE ...]          functions that stand at another place in the original
  python scripts/function_order.py --names [IMAGE ...]  renderer names that the original compiler would have placed
                                                        elsewhere (see COLD_WORDS)

Reads the reports of `python scripts/imageproof.py --build`. Never part of the strict verdict.
"""

import argparse
from bisect import bisect_left
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
REPORTS = ROOT / 'build/imageproof'
IMAGES = ('Client.exe', 'Server.dll', 'd3d.ren', 'soft.ren')
RENDERERS = ('d3d.ren', 'soft.ren')

# Words in the string table of Intel's compiler (mcpcom.exe 3.0 at 0x3ef28f, 2.4 at 0x3ac9df). A function whose
# decorated name contains one, in any case, goes to the end of the object, behind the static initializer.
COLD_WORDS = ('abort', 'denied', 'err', 'exit', 'fail', 'fatal', 'fault', 'halt', 'init', 'interrupt', 'invalid',
              'quit', 'rare', 'stop', 'timeout', 'trace', 'trap', 'warn')

# Our labels for functions that the compiler generated; the original names are unknown.
GENERATED = ('__exit_callback_', '___sti__')


def cold_word(symbol):
    """The first cold word in a decorated name, or None."""
    if symbol.startswith(GENERATED):
        return None
    name = symbol.lower()
    return next((word for word in COLD_WORDS if word in name), None)


def out_of_order(values):
    """Indexes to move so that the rest is increasing. The set is as small as possible."""
    tails, at, previous = [], [], []
    for i, value in enumerate(values):
        k = bisect_left(tails, value)
        tails[k:k + 1] = [value]
        at[k:k + 1] = [i]
        previous.append(at[k - 1] if k else None)
    keep, i = set(), at[-1] if at else None
    while i is not None:
        keep.add(i)
        i = previous[i]
    return [i for i in range(len(values)) if i not in keep]


def _functions(ranges):
    return sorted((r['rva'], r['owner'], tuple(r['symbols'])) for r in ranges
                  if r['section'] == '.text' and r['symbols'] and 'padding' not in r['kind'])


def original_orders(report):
    """{object: [(rva, symbols)]} in address order.

    Identical functions of several objects share one address. Such a function stays in an object's list only when a
    direct neighbour in the image belongs to that object too; otherwise the linker kept another object's copy."""
    rows = _functions(report['ranges']['original'])
    owners = [set(owner.split(', ')) for _, owner, _ in rows]
    result = {}
    for i, (rva, owner, symbols) in enumerate(rows):
        for name in owners[i]:
            if ':' in name:
                continue
            near = [j for j in (i - 2, i - 1, i + 1, i + 2) if 0 <= j < len(rows)]
            if any(name in owners[j] for j in near):
                result.setdefault(name, []).append((rva, symbols))
    return result


def order_differences(report):
    """[(object, function count, [(symbol, original rva, previous symbol, next symbol)])]"""
    linked = {}
    for rva, owner, symbols in _functions(report['ranges']['linked']):
        for name in owner.split(', '):
            for symbol in symbols:
                linked.setdefault((name, symbol), rva)
    result = []
    for name, functions in sorted(original_orders(report).items()):
        rows = []
        for rva, symbols in functions:
            symbol = next((s for s in symbols if (name, s) in linked), None)
            if symbol:
                rows.append((linked[name, symbol], rva, symbol))
        rows.sort()
        moved = out_of_order([row[1] for row in rows])
        if not moved:
            continue
        native = sorted(rows, key=lambda row: row[1])
        rank = {row: i for i, row in enumerate(native)}
        found = []
        for i in moved:
            k = rank[rows[i]]
            found.append((rows[i][2], rows[i][1], native[k - 1][2] if k else None,
                          native[k + 1][2] if k + 1 < len(native) else None))
        result.append((name, len(rows), found))
    return result


def name_conflicts(report):
    """[(object, rva, symbol, word)]: a name with a cold word whose function is followed by one without."""
    result = []
    for name, functions in sorted(original_orders(report).items()):
        ordinary = [rva for rva, symbols in functions if not any(cold_word(s) for s in symbols)]
        for rva, symbols in functions:
            if all(cold_word(s) for s in symbols) and ordinary and rva < ordinary[-1]:
                result.append((name, rva, symbols[0], cold_word(symbols[0])))
    return result


def load(image):
    path = REPORTS / (image + '.json')
    if not path.exists():
        raise SystemExit('%s: no report; run python scripts/imageproof.py --build %s' % (image, image))
    return json.loads(path.read_text(encoding='utf-8'))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--names', action='store_true')
    parser.add_argument('images', nargs='*', metavar='IMAGE')
    args = parser.parse_args(argv)
    for image in args.images or (RENDERERS if args.names else IMAGES):
        report = load(image)
        if args.names:
            rows = name_conflicts(report)
            print('%s: %d names against the original position' % (image, len(rows)))
            for name, rva, symbol, word in rows:
                print('  %s %#x %s ("%s")' % (name, rva, symbol, word))
            continue
        rows = order_differences(report)
        print('%s: %d functions in %d objects stand elsewhere in the original'
              % (image, sum(len(r[2]) for r in rows), len(rows)))
        for name, count, found in rows:
            print('  %s (%d of %d functions)' % (name, len(found), count))
            for symbol, rva, before, after in found:
                print('    %#x %s\n        after  %s\n        before %s' % (rva, symbol, before, after))


if __name__ == '__main__':
    main()
