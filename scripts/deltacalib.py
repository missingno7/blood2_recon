"""Calibrate deltaclass with strict cross-module positives and nearest-size negatives.

Usage: python scripts/deltacalib.py [--min-size N] [--exclude-ifdef] [--json PATH]

Every raw positive is the same strict object function built into both Server.dll and Client.exe.
Each raw negative pairs its Server.dll function with a different strict Client.exe function of nearest
size. Raw calibration always includes every eligible pair; the filtered calibration applies the
requested minimum target size and/or drops pairs whose source function contains DE_CLIENT_COMPILE or
DE_SERVER_COMPILE conditional blocks. Unexpanded summaries provide a before/after comparison on the
same snapshot and pairings. --json writes per-pair baseline classes and expansion evidence, plus the
strict-status snapshot hash. This is exploratory only; it does not change strict verification.
"""
import argparse
import collections
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import deltaclass as D

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
MACRO = re.compile(r'\bDE_(?:CLIENT|SERVER)_COMPILE\b')
BUCKETS = ((0, 16, '0-16'), (17, 32, '17-32'), (33, 64, '33-64'),
           (65, 128, '65-128'), (129, 256, '129-256'), (257, 512, '257-512'),
           (513, None, '513+'))


def strict_rows(module):
    status = D._strict_status()
    rows = {}
    for row in status[module]['results']:
        if row.get('status') not in STRICT or not row.get('rva'):
            continue
        key = (row['obj'], row.get('qfunc') or row['func'])
        rows.setdefault(key, []).append(row)
    # If a same-object function is emitted more than once, use the lowest-RVA proven occurrence.
    return {key: sorted(items, key=lambda r: int(r['rva'], 16))[0] for key, items in rows.items()}


def source_lines(path):
    with open(path, encoding='latin-1', newline='') as f:
        parts = f.read().split('\n')
    out = [line + '\n' for line in parts[:-1]]
    if parts[-1]:
        out.append(parts[-1])
    return out


def translation_sources():
    """Map compiler object names to TU sources, reconstructing seeded sources in memory only."""
    manifest = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json'), encoding='utf-8'))
    result = {}
    for tu in manifest['translation_units']:
        source = tu['source']
        obj = os.path.splitext(os.path.basename(source))[0].lower() + '.obj'
        if obj in result:
            result[obj] = None
            continue
        if not tu.get('seeded'):
            p = source if os.path.isabs(source) else os.path.join(ROOT, source.replace('/', os.sep))
            result[obj] = (source, source_lines(p) if os.path.isfile(p) else None)
            continue
        unit_dir = os.path.join(ROOT, 'recon', 'seeded', tu['seeded'])
        try:
            meta = json.load(open(os.path.join(unit_dir, 'seed.json'), encoding='utf-8'))
            edits = json.load(open(os.path.join(unit_dir, 'edits.json'), encoding='utf-8'))
            info = meta.get('files', {}).get(source, {})
            ops = edits.get(source, [])
            if not info.get('base'):
                lines = source_lines(os.path.join(unit_dir, 'own', source))
            else:
                repo = os.path.join(ROOT, meta['base_repo'].replace('/', os.sep))
                primary = source_lines(os.path.join(repo, info['base'].replace('/', os.sep)))
                extras = {p: source_lines(os.path.join(repo, p.replace('/', os.sep)))
                          for p in info.get('extra_bases', {})}
                lines = []
                for op in ops:
                    if op[0] == 'copy':
                        src = primary if len(op) == 3 else extras[op[3]]
                        lines.extend(src[op[1]:op[2]])
                    elif op[0] == 'text':
                        lines.extend(op[1])
                    else:
                        raise ValueError('unknown seeded edit operation')
            result[obj] = (source, lines)
        except (OSError, ValueError, KeyError, TypeError):
            result[obj] = (source, None)
    return result


def _directive_macro_ranges(source):
    """Source offsets covered by an if/ifdef branch mentioning client/server compile macros."""
    ranges, stack, offset = [], [], 0
    for line in source.splitlines(True):
        m = re.match(r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)', line)
        if m:
            kind, expr = m.groups()
            if kind in ('if', 'ifdef', 'ifndef'):
                stack.append([offset, bool(MACRO.search(expr))])
            elif kind == 'elif' and stack and MACRO.search(expr):
                stack[-1][1] = True
            elif kind == 'endif' and stack:
                start, flagged = stack.pop()
                if flagged:
                    ranges.append((start, offset + len(line)))
        offset += len(line)
    for start, flagged in stack:
        if flagged:
            ranges.append((start, len(source)))
    return ranges


def _skip_string_comment(s, i):
    """Return next index after a C/C++ comment or quoted literal, else i."""
    if s.startswith('//', i):
        j = s.find('\n', i + 2)
        return len(s) if j < 0 else j
    if s.startswith('/*', i):
        j = s.find('*/', i + 2)
        return len(s) if j < 0 else j + 2
    if s[i] in ('"', "'"):
        quote, j = s[i], i + 1
        while j < len(s):
            if s[j] == '\\':
                j += 2
            elif s[j] == quote:
                return j + 1
            else:
                j += 1
        return len(s)
    return i


def _body_end(source, opening):
    depth, i = 1, opening + 1
    while i < len(source):
        skip = _skip_string_comment(source, i)
        if skip != i:
            i = skip
            continue
        if source[i] == '{':
            depth += 1
        elif source[i] == '}':
            depth -= 1
            if not depth:
                return i + 1
        i += 1
    return len(source)


def function_span(source, decorated):
    """Locate a plausible C++ definition by source name; None means source mapping was inconclusive."""
    name = D.name_key(decorated)
    if not name:
        return None
    simple = name.split('::')[-1]
    if simple.startswith('operator'):
        return None
    # Try exact class qualification first, then the simple spelling for global/typedef variants.
    patterns = []
    if '::' in name:
        cls = name.split('::')[-2]
        patterns.append(re.compile(r'\b' + re.escape(cls) + r'\s*::\s*' + re.escape(simple) + r'\s*\(', re.IGNORECASE))
    patterns.append(re.compile(r'(?<![A-Za-z0-9_~])' + re.escape(simple) + r'\s*\(', re.IGNORECASE))
    for pattern in patterns:
        for m in pattern.finditer(source):
            i = source.find('(', m.start(), m.end())
            depth, j = 1, i + 1
            while j < len(source) and depth:
                skip = _skip_string_comment(source, j)
                if skip != j:
                    j = skip
                    continue
                if source[j] == '(':
                    depth += 1
                elif source[j] == ')':
                    depth -= 1
                j += 1
            if depth:
                continue
            # Skip qualifiers, exception specs and initializer text; declarations end at ';'.
            limit = min(len(source), j + 1000)
            k, opening = j, None
            while k < limit:
                skip = _skip_string_comment(source, k)
                if skip != k:
                    k = skip
                    continue
                if source[k] == '{':
                    opening = k
                    break
                if source[k] == ';':
                    break
                k += 1
            if opening is not None:
                return m.start(), _body_end(source, opening)
    return None


def source_facts(sources, key):
    obj = key[0].lower()
    entry = sources.get(obj)
    if not entry or entry[1] is None:
        return None, None
    tu, lines = entry
    source = ''.join(lines)
    span = function_span(source, key[1])
    if span is None:
        return tu, None
    a, b = span
    conditional = any(x < b and y > a for x, y in _directive_macro_ranges(source))
    return tu, conditional


def size_bucket(size):
    for lo, hi, label in BUCKETS:
        if size >= lo and (hi is None or size <= hi):
            return label
    return 'unknown'


def summarize(title, results):
    counts, sizes = collections.Counter(), collections.Counter()
    total = 0
    for row in results:
        cls, nbytes = row['class'], row['bytes']
        counts[cls] += 1
        sizes[cls] += nbytes
        total += nbytes
    good = sum(sizes[c] for c in D.NEAR_CLASSES)
    print('%s: %d pairs, %d target bytes' % (title, len(results), total))
    for cls in sorted(counts):
        print('  %-28s %5d pairs %9d B' % (cls, counts[cls], sizes[cls]))
    print('  NEAR/EXACT total           %5d pairs %9d B (%5.1f%%)' %
          (sum(counts[c] for c in D.NEAR_CLASSES), good, 100.0 * good / total if total else 0.0))
    return good, total, 100.0 * good / total if total else 0.0


def _breakdown(title, rows, group):
    counts, bytes_ = collections.Counter(), collections.Counter()
    for row in rows:
        key = group(row)
        counts[key] += 1
        bytes_[key] += row['bytes']
    print('%s:' % title)
    for key in sorted(counts, key=str):
        print('  %-42s %5d pairs %9d B' % (key, counts[key], bytes_[key]))


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--min-size', type=int, default=0,
                    help='filtered calibration requires both paired functions to be at least N bytes (default 0)')
    ap.add_argument('--exclude-ifdef', action='store_true',
                    help='filtered calibration drops source functions containing DE_CLIENT/DE_SERVER compile blocks')
    ap.add_argument('--json', metavar='PATH', help='write per-pair classes and expansion evidence for review')
    args = ap.parse_args(argv)
    if args.min_size < 0:
        ap.error('--min-size must be non-negative')

    server, client = strict_rows('Server.dll'), strict_rows('Client.exe')
    common = sorted(server.keys() & client.keys())
    print('Strict functions: Server.dll %d; Client.exe %d; same-source pairs %d; Server-only %d; Client-only %d' %
          (len(server), len(client), len(common), len(server.keys() - client.keys()), len(client.keys() - server.keys())))
    if not common:
        raise SystemExit('no same-source strict pairs found')

    sources = translation_sources()
    facts = {key: source_facts(sources, key) for key in (server.keys() | client.keys())}
    fact_counts = collections.Counter('unknown' if cond is None else 'conditional' if cond else 'no conditional'
                                      for _tu, cond in facts.values())
    print('Source mapping: %d object/TU entries; function source facts: %s' %
          (sum(1 for _, lines in sources.values() if lines is not None) if sources else 0,
           ', '.join('%s=%d' % (k, v) for k, v in sorted(fact_counts.items()))))

    images = {m: os.path.join(ROOT, 'assets', 'b2.1', m) for m in ('Server.dll', 'Client.exe')}
    names = {m: D.atlas_names(m) for m in images}
    insn_cache = {}
    classification_cache = {}

    def instructions(module, key, row):
        ck = (module, key)
        if ck not in insn_cache:
            insn_cache[ck] = D.insns_pe(images[module], int(row['rva'], 16), row['size'], names[module])
        return insn_cache[ck]

    def classify_pair(key, other):
        ck = (key, other)
        if ck not in classification_cache:
            classified = D.classify(instructions('Server.dll', key, server[key]),
                                    instructions('Client.exe', other, client[other]), asserted=True)
            classification_cache[ck] = {'class': classified['class'], 'bytes': classified['bytes_target'],
                                        'unexpanded_class': classified.get('unexpanded_class', classified['class']),
                                        'expansion': classified.get('expansion')}
        return classification_cache[ck]

    positives = []
    for key in common:
        s, c = server[key], client[key]
        classified = classify_pair(key, key)
        tu, cond = facts.get(key, (None, None))
        positives.append(dict(classified, **{'key': key, 'size': s['size'],
                          'tu': tu or key[0], 'ifdef': cond}))

    negatives = []
    for key in common:
        s = server[key]
        candidates = [other for other in client if other != key]
        other = min(candidates, key=lambda k: (abs(s['size'] - client[k]['size']), k)) if candidates else None
        if other is None:
            continue
        c = client[other]
        classified = classify_pair(key, other)
        negatives.append(dict(classified, **{'key': key, 'other': other, 'size': s['size'],
                          'other_size': c['size'], 'delta': abs(s['size'] - c['size']),
                          'tu': facts.get(key, (None, None))[0] or key[0],
                          'ifdef': facts.get(key, (None, None))[1],
                          'other_ifdef': facts.get(other, (None, None))[1]}))

    print('Positive meaning: same object + decorated function, independently strict in both modules.')
    print('Negative meaning: each Server.dll target vs a different strict Client.exe function of nearest size.')
    print('\nUNEXPANDED raw calibration (same pairs, original metrics):')
    summarize('Positive', [dict(r, **{'class': r['unexpanded_class']}) for r in positives])
    summarize('Negative', [dict(r, **{'class': r['unexpanded_class']}) for r in negatives])
    print('\nRAW calibration (all strict pairs):')
    _pgood, _ptotal, ppct = summarize('Positive', positives)
    _ngood, _ntotal, npct = summarize('Negative', negatives)
    print('Negative nearest-size delta: max %d B; mean %.1f B' %
          (max((r['delta'] for r in negatives), default=0),
           sum(r['delta'] for r in negatives) / len(negatives) if negatives else 0.0))

    misses = [r for r in positives if r['class'] not in D.NEAR_CLASSES]
    neg_hits = [r for r in negatives if r['class'] in D.NEAR_CLASSES]
    print('\nPositive misses (non-NEAR/EXACT), raw, by source conditional:')
    _breakdown('conditional status', misses,
               lambda r: 'conditional' if r['ifdef'] is True else 'no conditional' if r['ifdef'] is False else 'unknown')
    print('Positive misses by Server function size:')
    _breakdown('size bucket', misses, lambda r: size_bucket(r['size']))
    print('Positive misses by translation unit:')
    _breakdown('TU', misses, lambda r: r['tu'])
    print('Negative near/exact hits by Server function size:')
    _breakdown('size bucket', neg_hits, lambda r: size_bucket(r['size']))

    def keep(key, size):
        if size < args.min_size:
            return False
        if args.exclude_ifdef and facts.get(key, (None, None))[1] is True:
            return False
        return True

    filtered_pos = [r for r in positives if keep(r['key'], r['size']) and
                    client[r['key']]['size'] >= args.min_size]
    filtered_neg = []
    eligible_client = [k for k, row in client.items() if row['size'] >= args.min_size and
                       not (args.exclude_ifdef and facts.get(k, (None, None))[1] is True)]
    for r in negatives:
        if not keep(r['key'], r['size']):
            continue
        candidates = [k for k in eligible_client if k != r['key']]
        if not candidates:
            continue
        other = min(candidates, key=lambda k: (abs(server[r['key']]['size'] - client[k]['size']), k))
        s, c = server[r['key']], client[other]
        classified = classify_pair(r['key'], other)
        filtered_neg.append(dict(classified, **{'key': r['key'], 'other': other,
                             'size': s['size'], 'other_size': c['size'],
                             'delta': abs(s['size'] - c['size'])}))

    print('\nFILTERED calibration (--min-size %d%s):' %
          (args.min_size, ', --exclude-ifdef' if args.exclude_ifdef else ''))
    _fgood, _ftotal, fpct = summarize('Positive', filtered_pos)
    _fgoodn, _ftotaln, fnpct = summarize('Negative', filtered_neg)
    print('\nUNEXPANDED filtered calibration (same pairs):')
    summarize('Positive', [dict(r, **{'class': r['unexpanded_class']}) for r in filtered_pos])
    summarize('Negative', [dict(r, **{'class': r['unexpanded_class']}) for r in filtered_neg])
    print('Expected reference band: positive 86-88%% near/exact bytes; negative below 1%%. Raw %.1f%% / %.1f%%; filtered %.1f%% / %.1f%%.' %
          (ppct, npct, fpct, fnpct))
    if args.json:
        with open(args.json, 'w', encoding='utf-8') as f:
            json.dump({'status_sha256': D._STATUS_SHA256, 'min_size': args.min_size,
                       'exclude_ifdef': args.exclude_ifdef, 'positive': positives, 'negative': negatives,
                       'filtered_positive': filtered_pos, 'filtered_negative': filtered_neg}, f, indent=1)
            f.write('\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
