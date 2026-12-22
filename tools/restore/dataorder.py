"""Compare the order of the variables of each unit with the original addresses.

  python -B tools/restore/dataorder.py MODULE [TEXT]

Reads the last whole-image report of the module (python -B scripts/imageproof.py --build MODULE). Every reference
from matched code to a variable gives its original address. VC5 lays out the initialised variables of a unit in the
order of their definitions, and the zero ones likewise in .bss, so the original addresses are the original order. A gap
in the list means that another unit's variables stand there: these variables belong to another file.
"""
from collections import defaultdict
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]


def addresses(report):
    """(source, section) -> symbol -> (linked, sorted original addresses)"""
    nodes = {(n['object'], n['index']): n for n in report['graph']['nodes']}
    found = defaultdict(lambda: defaultdict(lambda: (set(), set())))
    for user in nodes.values():
        for _, _, _, target, offset, original, linked, symbol in user['edges']:
            node = nodes.get(tuple(target))
            if node and node['section'] in ('.data', '.bss', '.rdata', 'COMMON') and not symbol.startswith(('$T', '.')):
                row = found[node.get('source') or node['object'], node['section']][symbol]
                row[0].add(linked + offset)
                row[1].add(original + offset)
    return found


def inversions(rows):
    """Rows (linked, original, symbol) in linked order whose original address falls."""
    out, top = [], -1
    for linked, original, symbol in sorted(rows):
        if original < top:
            out.append(symbol)
        top = max(top, original)
    return out


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    report = json.loads((ROOT / 'build/imageproof' / (argv[0] + '.json')).read_text(encoding='utf-8'))
    text = argv[1].lower() if len(argv) > 1 else None
    for (source, section), symbols in sorted(addresses(report).items()):
        if not source.startswith('src/') or text and text not in source.lower():
            continue
        rows = [(min(new), min(old), s) for s, (new, old) in symbols.items() if len(new) == len(old) == 1]
        doubtful = [s for s, (new, old) in symbols.items() if len(new) != 1 or len(old) != 1]
        wrong = inversions(rows)
        shifts = {old - new for new, old, _ in rows}
        if text:
            print('%s %s' % (source, section))
            for new, old, s in sorted(rows, key=lambda r: r[1]):
                print('  %#x  linked %#x  %+d  %s' % (old, new, old - new, s))
            for s in doubtful:
                print('  several addresses  %s' % s)
        elif wrong or len(shifts) > 1:
            print('%-52s %-6s %3d variables, %2d out of order, %d distances' % (source, section, len(rows), len(wrong), len(shifts)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
