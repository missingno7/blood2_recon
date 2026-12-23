"""Duplicate function copies that the linker discards, and which of them differ from the original.

Visual C++ compiles an inline or template function into every object that uses it, as an external select-any COMDAT. The linker keeps one
copy. The original objects are lost, so the original bytes of a discarded copy are unknown: only the kept copy can be compared with the
original program. A reviewed correction (docs/CORRECTIONS.md, "A discarded copy that differs") may therefore let one of our discarded
copies differ. recon/discarded_copies.tsv lists every such copy for good. It is no strict match and is never counted as one.

This module reads that list and proves, with a real link, which copy ends up in the program.

  python scripts/agent/discarded.py      build and link the engine programs, then name every linked copy that is not exact although
                                         another copy is. The object that owns the original address is the one to correct.
"""
import contextlib, re, tempfile
from pathlib import Path

import agentlib as A
import build_all, pefile
import ledgercheck as L

TABLE = 'recon/discarded_copies.tsv'
COLUMNS = ('image', 'object', 'symbol', 'rva', 'size', 'prior_status', 'linked_object', 'correction', 'reason')
HEADER = '# Discarded duplicate copies that differ from the original. Not strict matches. See docs/CORRECTIONS.md.\n'


def load(root=None):
    path = Path(root or A.ROOT) / TABLE
    if not path.exists():
        return []
    lines = [l for l in path.read_text(encoding='utf-8').splitlines() if l and not l.startswith('#')]
    if not lines or tuple(lines[0].split('\t')) != COLUMNS:
        raise RuntimeError('Invalid header: ' + TABLE)
    out = [dict(zip(COLUMNS, l.split('\t'))) for l in lines[1:]]
    keys = [key(r) for r in out]
    if any(len(r) != len(COLUMNS) or not all(r.values()) for r in out) or len(set(keys)) != len(keys) or keys != sorted(keys):
        raise RuntimeError('Invalid, repeated or unsorted row: ' + TABLE)
    return out


def key(row):
    return row['image'], row['object'], row['symbol']


def text(rows):
    lines = ['\t'.join(COLUMNS)] + ['\t'.join(str(r[c]) for c in COLUMNS) for r in sorted(rows, key=key)]
    if any(l.count('\t') != len(COLUMNS) - 1 or '\n' in l or '\r' in l for l in lines):
        raise ValueError('Not a table row: ' + TABLE)
    return (HEADER + '\n'.join(lines) + '\n').encode()


def differing(rows, table):
    """The listed copies that ROWS contain and that are not strict. One that matches again, or that the source no longer makes, stays
    listed as a record; the linker cannot select what is not there."""
    return [r for r in table if key(r) in rows and rows[key(r)]['status'] not in A.STRICT]


def map_symbols(text_):
    """{symbol: [(RVA in the linked program, object)]} of a VC5 map file."""
    base = re.search(r'Preferred load address is ([0-9a-fA-F]+)', text_)
    if not base:
        raise RuntimeError('No load address in the linker map')
    out = {}
    for line in text_.splitlines():
        m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:[fi]\s+)*(\S+)\s*$', line)
        if m:
            out.setdefault(m[1], []).append((int(m[2], 16) - int(base[1], 16), m[3].split(':')[-1]))
    return out


def code(section):
    """(bytes, mask of the bytes that no relocation fills) of a section from correction.section."""
    return section[3], section[4]


def same(image, start, data, mask):
    found = image.get_data(start, len(data))
    return len(found) == len(data) and all(a == b for a, b, keep in zip(found, data, mask) if keep)


@contextlib.contextmanager
def program(built, module):
    """Link MODULE from the objects of the clean build BUILT. Yields (map_symbols of its map, the linked image)."""
    if module not in build_all.SUITE:
        raise ValueError('Cannot link %s, so no discarded copy can be proven there' % module)
    man = A.suites.manifest(build_all.SUITE[module], built['build_root'])
    A.TMP.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='link-', dir=A.TMP) as folder:
        out = Path(folder)
        problem = build_all.link_program(module, man, built['objects'][module], out, out / module)
        if problem:
            raise RuntimeError('The program does not link: ' + problem)
        yield map_symbols((out / (module + '.map')).read_text(errors='replace')), pefile.PE(data=(out / module).read_bytes())


def linked(built, module, symbols, section):
    """Find the copy of every symbol that the linker selects.

    Returns {symbol: {object, rva}}. The linked bytes must be the bytes of the object that the map names. SECTION(built, key) returns
    the compiled section of a copy (correction.section)."""
    with program(built, module) as (table, image):
        result = {}
        for symbol in sorted(symbols):
            entries = table.get(symbol, [])
            if len(entries) != 1:
                raise RuntimeError('The linker map does not name one copy of %s: %s' % (symbol, entries))
            (rva, obj), = entries
            objects = {n.lower(): n for n in built['objects'][module]}
            obj = objects.get(obj.lower())
            if not obj or not same(image, rva, *code(section(built, (module, obj, symbol)))):
                raise RuntimeError('The linked bytes of %s are not those of %s' % (symbol, obj))
            result[symbol] = dict(object=obj, rva=hex(rva))
        return result


def verify(built, table, section, link=None):
    """Every listed copy that differs is still discarded: the linked program has an exact copy instead. Returns the selections."""
    rows, out = L.rows(built['status']), []
    todo = differing(rows, [r for r in table if r['image'] in built['status']])
    for module in sorted({r['image'] for r in todo}):
        mine = [r for r in todo if r['image'] == module]
        chosen = (link or linked)(built, module, {r['symbol'] for r in mine}, section)
        for r in mine:
            pick = chosen[r['symbol']]
            kept = rows.get((module, pick['object'], r['symbol']))
            if not kept or [kept['status'], kept.get('rva'), str(kept['size'])] != ['EXACT_MATCH', r['rva'], r['size']]:
                raise RuntimeError('The linker selects %s for %s, which is not an exact copy of %s' % (
                    pick['object'], r['symbol'], r['rva']))
            out.append(dict(key=list(key(r)), linked_object=pick['object'], linked_rva=pick['rva']))
    return out


def current(table, checked):
    """TABLE with the object that VERIFY found in the linked program now: a kept copy can move to another file of the source."""
    picks = {tuple(c['key']): c['linked_object'] for c in checked}
    return [dict(r, linked_object=picks.get(key(r), r['linked_object'])) for r in table]


def inexact(rows, module, table):
    """[(symbol, linked object, its status, {object: RVA} of the exact copies)] of the symbols where another copy is exact."""
    out, copies = [], {}
    for (m, obj, symbol), r in rows.items():
        if m == module:
            copies.setdefault(symbol, {})[obj.lower()] = r
    for symbol, c in sorted(copies.items()):
        strict = {o: r['rva'] for o, r in c.items() if r['status'] in A.STRICT}
        picks = {o.lower() for _, o in table.get(symbol, [])}
        if strict and len(picks) == 1 and picks <= set(c) - set(strict):
            obj, = picks
            out.append((symbol, obj, c[obj]['status'], strict))
    return out


def main():
    import scratch
    A.configure('engine')
    modules = sorted(A.manifest()['modules'])
    with scratch.tree(label='discarded') as root:
        built = scratch.build(root, modules=modules)
        if built['rc']:
            raise SystemExit('The build failed:\n' + built['log'][-3000:])
        rows = L.rows(built['status'])
        for module in modules:
            with program(built, module) as (table, _):
                for symbol, obj, status, strict in inexact(rows, module, table):
                    print('%s %s: linked from %s (%s), exact in %s' % (module, symbol, obj, status, strict))


if __name__ == '__main__':
    main()
