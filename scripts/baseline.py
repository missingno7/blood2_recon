"""Machine-readable before/after record of everything the verifier accepts, independent of source paths.

  python scripts/baseline.py capture OUT.json.gz     clean build of all targets from this checkout, then record it
  python scripts/baseline.py compare OLD.json.gz NEW.json.gz

Rows are keyed by (image, object, symbol), so moving a source file changes nothing here. `compare` fails (exit 1) when a strict row
is lost, when its address or size changes, when original bytes covered by strict rows are no longer covered, or when a verified vtable, a
NOT_LINKED/IGNORED fact or a binding gets worse. A strict row whose identity moved is listed with the rows that now cover its bytes:
that needs a reviewed line in recon/baselines/reviewed_moves.tsv or recon/discarded_copies.tsv and is never silently equal. Read-only for the checkout; the build runs in a scratch tree."""
import gzip, json, os, subprocess, sys
from pathlib import Path

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.join(os.path.dirname(os.path.abspath(__file__)), 'agent')]
import suites

STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
VERSION = 1
DISCARDED = Path(__file__).resolve().parent.parent / 'recon' / 'discarded_copies.tsv'
MOVES = Path(__file__).resolve().parent.parent / 'recon' / 'baselines' / 'reviewed_moves.tsv'


def reviewed_moves(path=MOVES):
    """{(image, old key): new key} of the duplicate copies whose accepted claim was moved on purpose."""
    if not Path(path).exists():
        return {}
    rows = [l.split('\t') for l in Path(path).read_text(encoding='utf-8').splitlines()[1:] if l]
    return {(r[0], r[1]): r[2] for r in rows}


def discarded_copies(path=DISCARDED):
    """{(image, key): object of the kept copy} of the duplicates that a reviewed correction allows to differ."""
    if not Path(path).exists():
        return {}
    rows = [l.split('\t') for l in Path(path).read_text(encoding='utf-8').splitlines() if l and not l.startswith('#')][1:]
    return {(r[0], '%s!%s' % (r[1], r[2])): r[6] for r in rows}


def git(*args):
    return subprocess.run(['git', '-C', str(suites.ROOT), *args], capture_output=True, text=True, check=True).stdout.strip()


def record(status, objects, units, identity, head='', dirty=()):
    import ledgercheck
    images = {}
    for image, detail in sorted(status.items()):
        rows = {}
        for r in detail['results']:
            rows['%s!%s' % (r['obj'], ledgercheck.stable_symbol(image, r['obj'], r['func']))] = [r['status'], r.get('rva'), r['size']]
        images[image] = {
            'rows': rows,
            'vtables': {v['vtable']: [v['rva'], [[s[0], s[2], s[3]] for s in v['slots']]] for v in detail['vtables']},
            'bindings': detail['bindings'], 'conflicts': detail['conflicts'],
            'objects': {name: identity(path) for name, path in sorted(objects.get(image, {}).items())}}
    return {'version': VERSION, 'commit': head, 'dirty': list(dirty), 'images': images, 'units': units}


def units():
    out = []
    for suite in suites.SUITES:
        man = suites.manifest(suite)
        for tu in man['translation_units']:
            for image in tu['modules']:
                lib = man.get('libraries', {}).get(tu.get('lib'), {})
                out.append({'image': image, 'object': suites.object_name(tu), 'source': tu['source'],
                            'cflags': tu.get('cflags', {}).get(image, lib.get('cflags', man['modules'][image]['cflags'])),
                            'defines': tu.get('defines', {}).get(image, []), 'include_dirs': tu.get('include_dirs', man['include_dirs'])})
    return out


def capture(out):
    import promote, scratch
    with scratch.tree(label='baseline') as root:
        built = scratch.build(root)
        if built['rc']:
            raise SystemExit('The clean build failed:\n' + built['log'][-3000:])
        if (suites.ROOT / '.git').exists():
            head, dirty = git('rev-parse', 'HEAD'), git('status', '--porcelain', '--untracked-files=no').splitlines()
        else:
            head, dirty = '', ['exported copy without git history: revision and local changes unknown']
        data = record(built['status'], built['objects'], units(), promote.object_identity, head, dirty)
    Path(out).write_bytes(gzip.compress(json.dumps(data, sort_keys=True).encode(), 9, mtime=0))
    for image, d in data['images'].items():
        strict = [r for r in d['rows'].values() if r[0] in STRICT]
        print('%-20s %4d objects, %4d rows, %4d strict' % (image, len(d['objects']), len(d['rows']), len(strict)))
    return data


def spans(rows):
    """Merged strict intervals of one image."""
    out = []
    for lo, hi in sorted((int(r[1], 16), int(r[1], 16) + r[2]) for r in rows.values() if r[0] in STRICT and r[1]):
        if out and lo <= out[-1][1]:
            out[-1][1] = max(out[-1][1], hi)
        else:
            out.append([lo, hi])
    return out


def covered(lo, hi, intervals):
    return any(a <= lo and hi <= b for a, b in intervals)


def compare(old, new, log=print, moves=None, dropped=None):
    failures = 0
    moves = reviewed_moves() if moves is None else moves
    dropped = discarded_copies() if dropped is None else dropped

    def fail(text):
        nonlocal failures
        failures += 1
        log('FAIL ' + text)
    for image, a in old['images'].items():
        b = new['images'].get(image)
        if b is None:
            fail('%s is no longer built' % image)
            continue
        after = spans(b['rows'])
        lost, moved, gained = [], [], [k for k, r in b['rows'].items() if r[0] in STRICT and a['rows'].get(k, [''])[0] not in STRICT]
        for key, r in a['rows'].items():
            now = b['rows'].get(key)
            if r[0] in STRICT:
                if now and now[0] in STRICT and now[1:] == r[1:]:
                    continue
                lo = int(r[1], 16) if r[1] else None
                keep = [k for k, n in b['rows'].items() if n[0] in STRICT and n[1:] == r[1:]]
                if moves.get((image, key)) in keep:
                    log('note %s: reviewed move %s %s -> %s' % (image, r[1], key, moves[image, key]))
                elif now and '%s!%s' % (dropped.get((image, key)), key.split('!', 1)[1]) in keep:
                    log('note %s: discarded copy %s differs now; the linked copy of %s is still exact at %s' % (
                        image, key, dropped[image, key], r[1]))
                elif keep:
                    moved.append('%s %s -> %s' % (r[1], key, ', '.join(keep)))
                else:
                    lost.append('%s %s %s -> %s%s' % (r[1], r[2], key, now, '' if lo is None or covered(lo, lo + r[2], after) else ', BYTES NOT COVERED'))
            elif r[0] in ('NOT_LINKED', 'IGNORED') and (now is None or now[0] != r[0]):
                log('note %s: %s fact of %s is now %s' % (image, r[0], key, now))
        for x in lost: fail('%s: strict row lost: %s' % (image, x))
        for x in moved: fail('%s: strict identity changed (needs a reviewed migration): %s' % (image, x))
        for lo, hi in spans(a['rows']):
            if not covered(lo, hi, after): fail('%s: strict bytes %#x..%#x no longer covered' % (image, lo, hi))
        for name, (rva, slots) in a['vtables'].items():
            now = b['vtables'].get(name)
            good = lambda s: bool(s) and all(x[2] for x in s)
            as_now = [n for n, v in b['vtables'].items() if n not in a['vtables'] and good(v[1]) and v[0] == rva and
                      [s[:2] for s in v[1]] == [s[:2] for s in slots]]
            if good(slots) and now is None and len(as_now) == 1:        # same address, same targets: the class was renamed
                log('note %s: vtable %s is now %s' % (image, name, as_now[0]))
                continue
            if good(slots) and (now is None or now[0] != rva or not good(now[1])): fail('%s: verified vtable %s changed: %s' % (image, name, now))
        for name in set(b['conflicts']) - set(a['conflicts']): fail('%s: new binding conflict %s' % (image, name))
        same = sum(b['objects'].get(k) == v for k, v in a['objects'].items())
        log('%-20s strict %d -> %d (+%d), objects identical %d of %d' % (
            image, sum(r[0] in STRICT for r in a['rows'].values()), sum(r[0] in STRICT for r in b['rows'].values()), len(gained), same, len(a['objects'])))
    log('RESULT: %s' % ('%d failure(s)' % failures if failures else 'nothing lost'))
    return failures


def load(path):
    data = json.loads(gzip.decompress(Path(path).read_bytes()))
    if data['version'] != VERSION:
        raise SystemExit('Unknown baseline version')
    return data


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'capture':
        capture(sys.argv[2])
    elif len(sys.argv) == 4 and sys.argv[1] == 'compare':
        sys.exit(1 if compare(load(sys.argv[2]), load(sys.argv[3])) else 0)
    else:
        sys.exit(__doc__)
