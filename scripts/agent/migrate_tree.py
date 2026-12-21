"""Verify and publish a path-only migration of the canonical source tree."""
import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
import contextlib
import csv
from datetime import date
from functools import lru_cache
import hashlib
import itertools
import json
import os
from pathlib import Path, PurePosixPath
import re
import runpy
import struct
import subprocess
import sys

import agentlib as A
import baseline
import coff
import objmatch
import promote
import scratch
import transaction
import vc5phase

suites = A.suites
ATTRIBUTES = '.gitattributes'
PROVENANCE = 'recon/provenance.json'
CANONICAL = (*suites.LEGACY_SOURCE_DIRS, suites.SOURCE_DIR, suites.MANIFEST_DIR,
             suites.CORRECTION_DIR, 'recon/state', PROVENANCE, ATTRIBUTES, suites.PATH_MIGRATIONS)
COMPONENTS = suites.LEGACY_COMPONENT_MANIFESTS
BASELINE = 'recon/baselines/2026-12-21-before-consolidation.json.gz'
HISTORY = {f'recon/{s}/LOG.md' for s in suites.SUITES}
MANIFEST_FRAGMENT = re.compile(r'manifest[\w.-]*\.json')


def git(root, *args):
    p = subprocess.run(['git', '--no-optional-locks', '-C', str(root), *args],
                       capture_output=True, check=True)
    return p.stdout.decode('utf-8')


def checked_path(text):
    path = PurePosixPath(text)
    if (path.as_posix() != text or path.is_absolute() or any(
            p in ('..', '.') or p.endswith(('.', ' ')) or re.search(r'[<>:"\\|?*\x00-\x1f]', p)
            or re.fullmatch(r'(?i)(AUX|CON|NUL|PRN|COM[1-9]|LPT[1-9])(?:\..*)?', p)
            for p in path.parts)):
        raise ValueError(f'Unsafe migration path {text!r}')
    return path


def under(path, directories):
    return any(path.startswith(d + '/') for d in directories)


def read_map(path):
    mapping = {}
    with Path(path).open(encoding='utf-8', newline='') as stream:
        reader = csv.reader(stream, delimiter='\t')
        if next(reader, None) != ['old', 'new']:
            raise ValueError('Expected old and new columns in the migration map')
        seen_old, seen_new = set(), set()
        for old, new in reader:
            src, dst = checked_path(old), checked_path(new)
            if not under(old, suites.LEGACY_SOURCE_DIRS) or not under(new, (suites.SOURCE_DIR,)):
                raise ValueError(f'Move outside canonical source roots: {old} -> {new}')
            if src.name != dst.name:
                raise ValueError(f'Migration changes basename: {old} -> {new}')
            if old.casefold() in seen_old or new.casefold() in seen_new:
                raise ValueError(f'Case-insensitive duplicate in migration map: {old} -> {new}')
            if old in HISTORY or correction_path(old) or suite_fragment(old):
                raise ValueError(f'Source map names separately managed metadata: {old}')
            seen_old.add(old.casefold())
            seen_new.add(new.casefold())
            mapping[old] = new
    names = {path.casefold() for path in mapping.values()}
    directories = {}
    for path in mapping.values():
        for parent in PurePosixPath(path).parents:
            spelling = parent.as_posix()
            key = spelling.casefold()
            if key in names:
                raise ValueError(f'File/directory clash in migration map: {path}')
            if directories.setdefault(key, spelling) != spelling:
                raise ValueError(f'Case-insensitive directory collision: {spelling}')
    return mapping


def refresh_map(path, mapping, root, tracked):
    """Apply the supplied directory rules to files added since the map was generated."""
    inventory = {p for p in tracked if under(p, suites.LEGACY_SOURCE_DIRS)
                 and p not in HISTORY and not correction_path(p) and not suite_fragment(p)}
    if inventory == mapping.keys():
        return mapping
    generator = path.with_name('mapping.py')
    if not generator.is_file():
        return mapping
    generated, unplaced, _, clashes = runpy.run_path(str(generator))['build'](str(root))
    omitted = mapping.keys() - inventory
    unknown = [p for p in omitted if not git(root, 'log', '-1', '--format=%H', '--', p).strip()]
    if unplaced or clashes or unknown:
        raise ValueError(f'Cannot refresh map: unplaced {unplaced}, clashes {clashes}, unknown entries {unknown}')
    drift = [p for p in mapping.keys() & inventory if mapping[p] != generated.get(p)]
    if drift:
        raise ValueError(f'Directory rules would change reviewed placements: {drift}')
    return generated


def suite_fragment(path):
    parts = PurePosixPath(path).parts
    return len(parts) == 3 and parts[0] == 'recon' and parts[1] in suites.SUITES and MANIFEST_FRAGMENT.fullmatch(parts[2])


def correction_path(path):
    parts = PurePosixPath(path).parts
    if len(parts) >= 4 and parts[0] == 'recon' and parts[1] in suites.SUITES and parts[2] == 'corrections':
        return '/'.join((suites.CORRECTION_DIR, parts[1], *parts[3:]))
    return None


def physical_file(root, relative):
    p = root / relative
    if p.resolve() != p or p.is_symlink() or not p.is_file():
        raise ValueError(f'Expected an ordinary canonical file: {relative}')
    return p


def clean_inventory(root):
    dirty = git(root, 'status', '--porcelain=v1', '-z', '--untracked-files=all', '--', *CANONICAL)
    if dirty:
        raise ValueError('Dirty canonical tree: ' + ', '.join(filter(None, dirty.split('\0'))))
    tracked = {}
    for entry in filter(None, git(root, 'ls-files', '-s', '-z', '--', *CANONICAL).split('\0')):
        fields, path = entry.split('\t', 1)
        mode, digest, stage = fields.split()
        if mode != '100644' or stage != '0':
            raise ValueError(f'Unexpected canonical Git entry: {entry}')
        tracked[path] = digest
    for folder in suites.LEGACY_SOURCE_DIRS:
        for path in (root / folder).rglob('*'):
            if path.resolve() != path or path.is_symlink():
                raise ValueError(f'Redirected canonical path: {path}')
            if path.is_file() and path.relative_to(root).as_posix() not in tracked:
                raise ValueError(f'Unplaced file: {path.relative_to(root)}')
    return tracked


def rewrite_manifest(man, mapping):
    dirs = defaultdict(list)
    for old, new in sorted(mapping.items()):
        if old in COMPONENTS.values():
            continue
        parent = posix_parent(new)
        if parent not in dirs[posix_parent(old)]:
            dirs[posix_parent(old)].append(parent)

    def translate(value):
        if isinstance(value, dict):
            result = {}
            for key, child in value.items():
                if key == 'include_dirs':
                    expanded = {}
                    for directory in child:
                        if directory in suites.LEGACY_SOURCE_DIRS or under(directory, suites.LEGACY_SOURCE_DIRS):
                            names = [name for old, targets in dirs.items()
                                     if old == directory or old.startswith(directory + '/') for name in targets]
                        else:
                            names = [directory]
                        for item in names:
                            expanded.setdefault(item.casefold(), item)
                    result[key] = list(expanded.values())
                else:
                    result[key] = translate(child)
            return result
        if isinstance(value, list):
            return [translate(x) for x in value]
        if isinstance(value, str) and under(value, suites.LEGACY_SOURCE_DIRS):
            if value not in mapping:
                raise ValueError(f'Unplaced manifest path: {value}')
            return mapping[value]
        return value

    return translate(man)


def posix_parent(path):
    return PurePosixPath(path).parent.as_posix()


def json_bytes(value):
    return (json.dumps(value, indent=1) + '\n').encode()


def rewrite_state(data, mapping):
    lines = A._source_lines(data)
    column = lines[0][0].split(b'\t').index(b'tu')
    out = [b''.join(lines[0])]
    for line, ending in lines[1:]:
        fields = line.split(b'\t')
        old = fields[column].decode('utf-8')
        if under(old, suites.LEGACY_SOURCE_DIRS):
            if old not in mapping:
                raise ValueError(f'Unplaced accepted TU: {old}')
            fields[column] = mapping[old].encode()
        out.append(b'\t'.join(fields) + ending)
    return b''.join(out)


_INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*(?:"([^"\r\n]+)"|<([^>\r\n]+)>)', re.M)
_COMMENTS = re.compile(rb"""(?:"(?:\\.|[^"\\\r\n])*"|'(?:\\.|[^'\\\r\n])*')|//[^\r\n]*|/\*.*?\*/""", re.S)
_SOURCE_SUFFIXES = {'.c', '.cpp', '.h', '.hpp', '.inl', '.rc'}


def include_directives(data):
    """Return original-byte offsets of literal include operands, including dormant arms."""
    text = _COMMENTS.sub(lambda m: re.sub(rb'[^\r\n]', b' ', m[0]) if m[0].startswith(b'/') else m[0], data)
    for m in _INCLUDE.finditer(text):
        group = 1 if m[1] else 2
        yield m.start(group), m.end(group), group == 1, m[group].decode('latin-1')


def include_edits(root, source_map, old_manifests, new_manifests):
    """Translate qualified project includes and append their directories to consuming units."""
    old_files = {p.casefold(): p for p in source_map}
    new_files = {p.casefold(): p for p in source_map.values()}
    targets = {}
    touched = defaultdict(set)
    edges = []
    mismatches = set()

    @lru_cache(maxsize=None)
    def directives(file):
        return list(include_directives((root / file).read_bytes()))

    @lru_cache(maxsize=None)
    def resolve(project, dirs, operand):
        files = new_files if project else old_files
        for folder in dirs:
            p = Path(os.path.abspath(root / folder / operand.replace('\\', '/')))
            if p.is_relative_to(root):
                rel = p.relative_to(root).as_posix()
                if rel.casefold() in files:
                    return files[rel.casefold()]
                if suites.local_include(rel):
                    continue
                p = Path(suites.input_path(rel))
            if p.is_file():
                return p.as_posix()
        return None

    def dirs(man, tu, image):
        env, cmd = vc5phase._cmdline(man, tu, image, root=root, exact=True)
        compile_dirs = []
        for index, prefix in scratch._include_options([*cmd, tu['source']]):
            p = Path(cmd[index][len(prefix):])
            if p.is_absolute() and p.is_relative_to(root):
                p = p.relative_to(root)
            elif not p.is_absolute():
                p = PurePosixPath(tu['source']).parent / p
            compile_dirs.append(p.as_posix())
        return tuple(compile_dirs + list(filter(None, env.get('INCLUDE', '').split(';'))))

    def visit(file, parents, seen, options, image, unit):
        if file in parents:
            return
        chain = (file, *parents)
        state = (file, chain)
        if state in seen:
            return
        seen.add(state)
        for start, end, quote, operand in directives(file):
            parent_dirs = tuple(dict.fromkeys(posix_parent(path) for path in chain)) if quote else ()
            target = resolve(False, parent_dirs + options, operand)
            key = file, start, end
            if target:
                edges.append((image, unit, file, chain, key, quote, operand, target))
            if target in source_map:
                if '/' in operand or '\\' in operand:
                    expected = targets.setdefault(key, target)
                    if expected != target:
                        raise ValueError(f'{file}: {operand} resolves to different headers in different units')
                    touched[key].add(f'{image}/{unit}')
                visit(target, chain, seen, options, image, unit)

    units = {}
    for suite in suites.SUITES:
        old, new = old_manifests[suite], new_manifests[suite]
        for old_tu, new_tu in zip(old['translation_units'], new['translation_units'], strict=True):
            source = old_tu['source']
            for image in old_tu['modules']:
                visit(source, (), set(), dirs(old, old_tu, image), image, source)
                units[image, source] = new, new_tu

    def append_dir(image, unit, directory):
        manifest, tu = units[image, unit]
        include_dirs = tu.get('include_dirs', manifest['include_dirs'])
        if directory in include_dirs:
            return False
        # Keep the source-root fallback last, including when a later edge adds a directory.
        ordered = [p for p in include_dirs if p != suites.SOURCE_DIR]
        if directory != suites.SOURCE_DIR:
            ordered.append(directory)
        if directory == suites.SOURCE_DIR or suites.SOURCE_DIR in include_dirs:
            ordered.append(suites.SOURCE_DIR)
        tu['include_dirs'] = ordered
        return True

    full_path = set()
    project_edges = defaultdict(set)
    for image, unit, file, chain, key, quote, operand, target in edges:
        if target in source_map:
            project_edges[key].add(target)
    while True:
        options = {k: dirs(*v, k[0]) for k, v in units.items()}
        changed = False
        for image, unit, file, chain, key, quote, operand, target in edges:
            if target not in source_map:
                continue
            expected = source_map[target]
            mapped_chain = tuple(dict.fromkeys(posix_parent(source_map[p]) for p in chain)) if quote else ()
            name = (expected.removeprefix(suites.SOURCE_DIR + '/') if key in full_path else
                    PurePosixPath(expected).name if key in targets else operand)
            actual = resolve(True, mapped_chain + options[image, unit], name)
            if actual == expected:
                continue
            if key in full_path:
                changed |= append_dir(image, unit, suites.SOURCE_DIR)
            elif actual is None:
                changed |= append_dir(image, unit, posix_parent(expected))
            else:
                if project_edges[key] != {target}:
                    raise ValueError(f'{file}: {operand!r} has different project targets across units')
                full_path.add(key)
                targets[key] = target
                changed = True
        if not changed:
            break
    for image, unit, _, _, key, _, _, target in edges:
        if key in targets and target == targets[key]:
            touched[key].add(f'{image}/{unit}')

    # Resource compilers also consume ordinary includes. Their containing component is
    # the include root when the entry point is in a language subdirectory.
    for file in source_map:
        if file.lower().endswith('.rc'):
            for start, end, quote, operand in directives(file):
                if '/' not in operand and '\\' not in operand:
                    continue
                target = resolve(False, (posix_parent(file),), operand)
                if target not in source_map:
                    raise ValueError(f'{file}: unplaced resource include {operand}')
                targets[file, start, end] = target
                touched[file, start, end].add('resource compiler')
                new_file, new_target = source_map[file], source_map[target]
                filename = PurePosixPath(new_target).name
                chosen = resolve(True, (posix_parent(new_file), posix_parent(new_target)), filename)
                if chosen != new_target:
                    line = (root / file).read_bytes()[:start].count(b'\n') + 1
                    mismatches.add((file, line, operand, filename, new_target, chosen or '<unresolved>',
                                    'resource compiler', file))

    # LTGUIMgr also builds against the released project headers. Preserve their identity
    # when moving a source beside a canonical header with the same spelling.
    for file in source_map:
        if not under(file, (suites.LEGACY_LTGUI_DIR,)) or PurePosixPath(file).suffix.lower() != '.cpp':
            continue
        for start, _, quote, operand in directives(file):
            if not quote:
                continue
            directory = posix_parent(source_map[file])
            candidate = new_files.get(f'{directory}/{operand}'.casefold())
            if candidate is None:
                continue
            for tree in ('assets/blood2src', 'build/src/b2_21'):
                old_dirs = (posix_parent(file), *(f'{tree}/{d}' for d in ('Misc', 'AppHeaders', 'Shared')))
                old = resolve(False, old_dirs, operand)
                if old and source_map.get(old, old) != candidate:
                    line = (root / file).read_bytes()[:start].count(b'\n') + 1
                    mismatches.add((file, line, operand, operand, source_map.get(old, old), candidate,
                                    'LTGUIMgr', file))

    for file in source_map:
        if PurePosixPath(file).suffix.lower() not in _SOURCE_SUFFIXES:
            continue
        for start, end, quote, operand in directives(file):
            if (file, start, end) in targets or '/' not in operand and '\\' not in operand:
                continue
            project_path = operand.replace('\\', '/').casefold()
            if any(path.endswith('/' + project_path.lstrip('./')) for path in old_files):
                raise ValueError(f'{file}: no build context proved the project include {operand!r}')

    for image, unit, file, chain, key, quote, operand, target in edges:
        if key in full_path:
            name = source_map[targets[key]].removeprefix(suites.SOURCE_DIR + '/')
        else:
            name = PurePosixPath(source_map[targets[key]]).name if key in targets else operand
        mapped_chain = tuple(dict.fromkeys(posix_parent(source_map[path]) for path in chain))
        actual = resolve(True, (mapped_chain if quote else ()) + options[image, unit], name)
        expected = source_map.get(target, target)
        if actual != expected:
            raw = (root / file).read_bytes()
            line = raw[:key[1]].count(b'\n') + 1
            mismatches.add((file, line, operand, name, expected, actual or '<unresolved>', image, unit))

    edits, receipt = {}, []
    grouped = defaultdict(list)
    for (old, start, end), target in targets.items():
        grouped[old].append((start, end, target))
    for old, spans in sorted(grouped.items()):
        raw = (root / old).read_bytes()
        data = raw
        for start, end, target in sorted(spans, reverse=True):
            name = source_map[target].removeprefix(suites.SOURCE_DIR + '/') if (old, start, end) in full_path else PurePosixPath(source_map[target]).name
            replacement = name.encode('latin-1')
            data = data[:start] + replacement + data[end:]
            receipt.append({'old': old, 'new': source_map[old], 'line': raw[:start].count(b'\n') + 1,
                            'before': raw[start:end].decode('latin-1'), 'after': replacement.decode('latin-1'),
                            'target': source_map[target], 'src_relative': (old, start, end) in full_path,
                            'units': sorted(touched[old, start, end])})
        edits[old] = data
    return edits, sorted(receipt, key=lambda x: (x['old'], x['line'])), sorted(mismatches)


def plan(root, mapping, tracked=None):
    tracked = clean_inventory(root) if tracked is None else tracked
    expected = {p for p in tracked if under(p, suites.LEGACY_SOURCE_DIRS)
                and p not in HISTORY and not correction_path(p) and not suite_fragment(p)}
    if expected != set(mapping):
        raise ValueError(f'Unplaced files: {sorted(expected - mapping.keys())}; '
                         f'unknown map entries: {sorted(mapping.keys() - expected)}')
    for folder in (suites.MANIFEST_DIR, suites.CORRECTION_DIR, suites.SOURCE_DIR):
        destination = root / folder
        if destination.exists() and (destination.resolve() != destination or not destination.is_dir()
                                     or any(p.is_symlink() or p.resolve() != p or not p.is_dir()
                                            for p in destination.rglob('*'))):
            raise ValueError(f'Migration destination already exists: {folder}')
    if (root / suites.PATH_MIGRATIONS).exists():
        raise ValueError(f'Migration destination already exists: {suites.PATH_MIGRATIONS}')
    final_map = dict(mapping)
    # Resource and library manifests in the generated map are classified separately by the brief.
    for name, old in COMPONENTS.items():
        final_map[old] = suites.new_manifest_path(name, root).relative_to(root).as_posix()
    changes = []
    algorithm = git(root, 'rev-parse', '--show-object-format').strip()
    previous = {suite: suites.manifest(suite, root) for suite in suites.SUITES}
    manifests = {suite: rewrite_manifest(man, final_map) for suite, man in previous.items()}
    sources = {old: new for old, new in mapping.items() if old not in COMPONENTS.values()}
    edits, include_changes, mismatches = include_edits(root, sources, previous, manifests)
    if mismatches:
        messages = set()
        for file, line, operand, name, expected, actual, image, unit in mismatches:
            messages.add(f'{file}:{line} {operand!r} -> {name!r}: expected {expected}, found {actual} '
                         f'({image}/{PurePosixPath(unit).name})')
        raise ValueError(f'{len(include_changes)} qualified project includes identified. '
                         'Include identity changed:\n' + '\n'.join(sorted(messages)))

    def move(old, new, content=None, source=False):
        before = physical_file(root, old).read_bytes()
        if source or content is None:
            raw_id = hashlib.new(algorithm, f'blob {len(before)}\0'.encode() + before).hexdigest()
            if raw_id != tracked[old]:
                raise ValueError(f'Canonical bytes differ from Git: {old}')
        changes.extend(((old, before, None), (new, None, before if content is None else content)))

    for old, new in sorted(final_map.items()):
        if old in COMPONENTS.values():
            manifest = rewrite_manifest(A.read_json(root / old), final_map)
            if old in (COMPONENTS['de_msg'], COMPONENTS['server_resources']):
                for info in manifest['source_files'].values():
                    original = next(p for p, mapped in final_map.items() if mapped == info['path'])
                    if original in edits:
                        info['sha256'] = A.sha(edits[original])
            move(old, new, json_bytes(manifest))
        else:
            move(old, new, edits.get(old), source=True)
    for old in sorted(tracked):
        new = correction_path(old)
        if new:
            move(old, new)
            final_map[old] = new
    for suite in suites.SUITES:
        paths = suites.manifest_paths(suite, root)
        if not paths:
            raise ValueError(f'Missing suite manifest: {suite}')
        new = suites.new_manifest_path(suite, root).relative_to(root).as_posix()
        changes.append((new, None, json_bytes(manifests[suite])))
        for p in paths:
            old = p.relative_to(root).as_posix()
            changes.append((old, physical_file(root, old).read_bytes(), None))
            final_map[old] = new

    for path in sorted(p for p in tracked if under(p, ('recon/state',)) and p.endswith('.tsv')):
        data = physical_file(root, path).read_bytes()
        changes.append((path, data, rewrite_state(data, final_map)))
    raw = physical_file(root, PROVENANCE).read_bytes()
    provenance = json.loads(raw)
    files = provenance['files']
    provenance['files'] = {final_map.get(p, p): info for p, info in files.items()}
    if len(provenance['files']) != len(files):
        raise ValueError('Provenance path collision')
    changes.append((PROVENANCE, raw, json_bytes(provenance)))
    attrs = physical_file(root, ATTRIBUTES).read_bytes()
    ending = b'\r\n' if b'\r\n' in attrs else b'\n'
    changes.append((ATTRIBUTES, attrs, attrs.rstrip(b'\r\n') + ending + b'src/** -text' + ending))
    table = 'old\tnew\tdate\n' + ''.join(f'{old}\t{new}\t{date.today()}\n'
                                           for old, new in sorted(final_map.items()))
    changes.append((suites.PATH_MIGRATIONS, None, table.encode()))
    keys = [path.casefold() for path, _, _ in changes]
    if len(keys) != len(set(keys)):
        raise ValueError('Case-insensitive migration publication clash')
    return changes, final_map, include_changes


def stage(root, changes):
    retired = set()
    for path, before, after in changes:
        p = root / path
        if (p.read_bytes() if p.exists() else None) != before:
            raise ValueError(f'Scratch tree differs from migration input: {path}')
        if after is None:
            p.unlink()
            retired.update(p.parent.parents)
            retired.add(p.parent)
        else:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(after)
    for folder in sorted(retired, key=lambda p: len(p.parts), reverse=True):
        if folder.is_relative_to(root / 'recon') and folder.is_dir() and not any(folder.iterdir()):
            folder.rmdir()


def compare_include_traces(before, after, old_root, new_root, mapping):
    def relative(filename, root):
        p = Path(filename)
        if p.is_relative_to(root):
            return p.relative_to(root).as_posix()
        return p.as_posix()

    if before.keys() != after.keys():
        raise ValueError(f'Include trace coverage changed: {sorted(before.keys() ^ after.keys())}')
    summary = {}
    for unit in before:
        expected = [(line, mapping.get(path, path))
                    for line, path in ((n, relative(f, old_root)) for n, f in before[unit])]
        actual = [(n, relative(f, new_root)) for n, f in after[unit]]
        if not expected or actual != expected:
            first = next((pair for pair in itertools.zip_longest(expected, actual) if pair[0] != pair[1]), None)
            raise ValueError(f'Include resolution changed for {unit}: {first}')
        summary[unit] = {'markers': len(actual), 'sha256': A.digest(actual)}
    return summary


def verifier_rows(detail):
    rows = {}
    for row in detail['results']:
        key = row['obj'], row['func'], row.get('rva'), row['size'], row['status']
        if key in rows:
            raise ValueError(f'Duplicate verifier row: {key}')
        rows[key] = row
    return rows


def compare_status(before, after):
    before = A.ledgercheck.canonical_status(before)
    after = A.ledgercheck.canonical_status(after)
    if before.keys() != after.keys():
        raise ValueError(f'Verifier image coverage changed: {sorted(before.keys() ^ after.keys())}')
    counts = {}
    for image, old in before.items():
        new = after[image]
        expected, actual = verifier_rows(old), verifier_rows(new)
        changed = expected.keys() ^ actual.keys()
        if changed:
            raise ValueError(f'{image}: verifier row changed: {sorted(changed, key=repr)[:8]}')
        for key in expected:
            if expected[key] != actual[key]:
                raise ValueError(f'{image}: verifier row details changed: {key}')
        if {k: v for k, v in old.items() if k != 'results'} != {k: v for k, v in new.items() if k != 'results'}:
            raise ValueError(f'{image}: verifier bindings, conflicts, vtables or other facts changed')
        counts[image] = Counter(k[-1] for k in expected)
    return counts


def coff_order_signature(data):
    """Canonicalize only the timestamp, COFF symbol order and its index references."""
    header = struct.unpack_from('<HHIIIHH', data)
    machine, _, _, symptr, count, opt, _ = header
    string_at = symptr + count * 18
    if machine != 0x14c or opt or not symptr or string_at + 4 > len(data):
        raise ValueError('Unsupported object format for COFF symbol-order comparison')
    string_size, = struct.unpack_from('<I', data, string_at)
    if string_size != len(data) - string_at:
        raise ValueError('Invalid COFF string table size')
    obj = coff.CoffObj(data)
    entries = {s['index']: (s['name'], s['value'], s['section'], s['type'], s['class']) for s in obj.symbols}
    symbols = {}
    for s in obj.symbols:
        start = symptr + 18 * (s['index'] + 1)
        aux = bytes(data[start:start + 18 * s['naux']])
        default = ()
        if s['class'] == 105 and len(aux) == 18:
            # A weak external stores its default symbol as a table index in its auxiliary record.
            index, = struct.unpack_from('<I', aux)
            default = entries[index]
            aux = aux[4:]
        symbols[s['index']] = (*entries[s['index']], aux, default)
    prefix = bytearray(data[:symptr])
    prefix[4:8] = bytes(4)
    targets = []
    for i, sec in enumerate(obj.sections):
        _, _, _, _, _, lineptr, _, nlines, _ = struct.unpack_from('<IIIIIIHHI', data, 28 + i * 40)
        if lineptr or nlines:
            raise ValueError('COFF line records require byte-for-byte equality')
        # A long section name can also carry a string-table offset.
        name_at = 20 + i * 40
        if prefix[name_at:name_at + 1] == b'/':
            prefix[name_at:name_at + 8] = bytes(8)
        relocations = []
        for j, (_, index, _) in enumerate(obj.relocs(i)):
            offset = sec['relptr'] + j * 10 + 4
            if not 20 + len(obj.sections) * 40 <= offset <= symptr - 6:
                raise ValueError('COFF relocation records overlap other tables')
            prefix[offset:offset + 4] = bytes(4)
            relocations.append(symbols[index])
        targets.append((sec['name'], relocations))
    strings = Counter(bytes(data[string_at + 4:]).split(b'\0'))
    return bytes(prefix), targets, Counter(symbols.values()), strings


def intel_signature(path, image, name):
    """Keep stable symbols, section sizes, and every code byte and relocation addend."""
    obj = coff.CoffObj(Path(path).read_bytes())
    symbols = {
        s['index']: (A.ledgercheck.stable_symbol(image, name, s['name']), s['section'],
                     s['value'], s['type'], s['class'])
        for s in obj.symbols
    }
    referenced = {index for i in range(len(obj.sections)) for _, index, _ in obj.relocs(i)}
    anonymous = defaultdict(list)
    for s in obj.symbols:
        index, section, offset = s['index'], s['section'], s['value']
        match = re.fullmatch(r'__[0-9a-f]+(\.\d+\.\d+)', s['name'])
        if (match and index not in referenced and section > 0 and s['class'] == 3 and not s['type']
                and not s['naux'] and obj.sections[section - 1]['name'] == '.bss'):
            anonymous[f'{section}:{offset}:{match[1]}'].append(index)
    private = {key: symbols[indices[0]][0] for key, indices in anonymous.items() if len(indices) == 1}
    aliases = {indices[0]: key for key, indices in anonymous.items() if len(indices) == 1}
    sections, code = [], []
    for i, section in enumerate(obj.sections):
        sections.append((section['name'], section['size'], section['flags']))
        if not section['flags'] & 0x20:
            continue
        raw = obj.section_data(i)
        if len(raw) != section['size']:
            raise ValueError(f'{image}/{name}: truncated code section {i}')
        data, fixups, covered = bytearray(raw), [], set()
        for address, index, kind in obj.relocs(i):
            width = objmatch.FIXUP_LEN.get(kind)
            if width is None or address + width > len(raw) or any(
                    j in covered for j in range(address, address + width)):
                raise ValueError(f'{image}/{name}: unsupported code fixup {kind:#x} at {address:#x}')
            covered.update(range(address, address + width))
            addend = raw[address:address + width]
            data[address:address + width] = bytes(width)
            fixups.append((address, kind, symbols[index], addend.hex()))
        code.append((i, A.sha(data), sorted(fixups)))
    layout = sorted((aliases.get(index, entry[0]), *entry[1:]) for index, entry in symbols.items())
    return {'symbols': A.digest(sorted(symbols.values())), 'sections': A.digest(sections), 'code': A.digest(code),
            'symbol_layout': A.digest(layout), 'private_labels': private}


def parent_variant(candidate, parents):
    """Observe identical code/data layout and the same anonymous-label variance at each slot."""
    if candidate in parents:
        return True
    fields = ('sections', 'code', 'symbol_layout')
    controls = [p for p in parents if all(p[f] == candidate[f] for f in fields)]
    if len(controls) < 2:
        return False
    old = controls[0]['private_labels']
    new = candidate['private_labels']
    if old.keys() != new.keys() or not any(old[key] != new[key] for key in old):
        return False
    return all(old[key] == new[key] or len({p['private_labels'][key] for p in controls}) > 1 for key in old)


def object_proof(parents, candidates):
    """Refuse candidate-only Intel variants and non-order changes to VC5 objects."""
    inventories = [r['objects'] for r in [*parents, *candidates]]
    expected = {image: set(objs) for image, objs in inventories[0].items()}
    if any({image: set(objs) for image, objs in inv.items()} != expected for inv in inventories[1:]):
        raise ValueError('Object inventory changed between clean builds')
    expected_tools = parents[0]['compilers']
    if any(r['compilers'] != expected_tools for r in [*parents, *candidates]):
        raise ValueError('Compiler selection changed between clean builds')
    compilers = {(Path(key).parent.name, Path(key).name): tool for key, tool in expected_tools.items()}
    receipt, pending = [], []
    for image, names in expected.items():
        for name in sorted(names):
            old = [p['objects'][image][name] for p in parents]
            new = [c['objects'][image][name] for c in candidates]
            paths = [*old, *new]
            normalized = [promote.normalized_object(path) for path in paths]
            if all(body == normalized[0] for body in normalized[1:]):
                continue
            info = {'image': image, 'object': name, 'normalized_sha256': [A.sha(b) for b in normalized]}
            if compilers.get((image, name)) == 'icl.exe':
                signatures = [intel_signature(path, image, name) for path in paths]
                before, after = signatures[:len(old)], signatures[len(old):]
                differences = sorted({key for s in after for key in s if s[key] != before[0][key]})
                info.update(reason='ICL object metadata' if not differences else 'ICL code-generation variation',
                            differing_facts=differences, parent=before, candidate=after)
                if any(not parent_variant(signature, before) for signature in after):
                    pending.append(f'{image}/{name}: candidate-only ICL variation in {", ".join(differences)}')
            else:
                if (image, name) not in compilers:
                    raise ValueError(f'{image}/{name}: imported object bytes changed')
                order = [coff_order_signature(body) for body in normalized]
                if any(value != order[0] for value in order[1:]):
                    raise ValueError(f'{image}/{name}: VC5 code, data, symbols or relocation targets changed')
                info['reason'] = 'VC5 COFF symbol-table order with identical code, data and relocation targets'
            receipt.append(info)
    return receipt, pending


def clean_build(root, *, trace=True):
    build = scratch.build(root, include_trace=trace)
    if build['rc']:
        failures = [line for line in build['log'].splitlines()
                    if 'error' in line.lower() or 'failed' in line.lower() or 'exception' in line.lower()]
        raise ValueError('Clean build refused:\n' + '\n'.join(failures))
    images = suites.inventory_modules(root)
    if len(images) != 8 or images.keys() != build['status'].keys():
        raise ValueError(f'Incomplete image coverage: {sorted(build["status"])}')
    if not trace:
        return build
    expected_traces = set()
    for suite in suites.SUITES:
        man = suites.manifest(suite, root)
        for unit in man['translation_units']:
            for image in unit['modules']:
                obj = suites.object_name(unit)
                key = f'build/{suite}/{image}/{obj}'
                if key in expected_traces or obj not in build['objects'][image]:
                    raise ValueError(f'Invalid compiled object coverage: {key}')
                expected_traces.add(key)
    if expected_traces != build['include_trace'].keys() or expected_traces != build['compilers'].keys():
        raise ValueError(f'Incomplete include proof: {sorted(expected_traces ^ build["include_trace"].keys())}')
    return build


def migrate(path, verify_only=False):
    if A.JOURNAL.exists() or A.RECOVERY_LOCK.exists():
        raise ValueError('Pending publication journal or recovery')
    mapping = read_map(path)
    map_hash = A.sha(Path(path).read_bytes())
    proof_files = [Path(__file__), A.SCRIPTS / 'baseline.py', A.SCRIPTS / 'vc5phase.py',
                   Path(path).with_name('mapping.py'), A.ROOT / BASELINE]
    proof_hashes = {p: A.sha(p.read_bytes()) for p in proof_files if p.is_file()}
    with A.exclusive(A.LOCK):
        if A.JOURNAL.exists() or A.RECOVERY_LOCK.exists():
            raise ValueError('Pending publication journal or recovery')
        tracked = clean_inventory(A.ROOT)
        mapping = refresh_map(Path(path), mapping, A.ROOT, tracked)
        changes, final_map, include_changes = plan(A.ROOT, mapping, tracked)
        inputs = A.canonical_inputs()
        revision = git(A.ROOT, 'rev-parse', 'HEAD').strip()
        with contextlib.ExitStack() as stack:
            def tree(label, migrated):
                root = stack.enter_context(scratch.tree(label='source-migration-' + label))
                (root / ATTRIBUTES).write_bytes((A.ROOT / ATTRIBUTES).read_bytes())
                if migrated:
                    stage(root, changes)
                return root

            old, new, repeat = tree('old', False), tree('new', True), tree('repeat', True)
            slots = max(1, int(os.environ.get('BLOOD2_COMPILE_SLOTS') or max(2, (os.cpu_count() or 4) // 2)))
            pool = stack.enter_context(ThreadPoolExecutor(max_workers=min(3, slots)))
            print(f'Planned {len(mapping)} map entries and {len(include_changes)} include edits. Building three clean trees.', flush=True)
            parent, candidate, replay = pool.map(clean_build, (old, new, repeat))
            print('Parent rows ' + ', '.join(f'{image} {len(detail["results"])}'
                                            for image, detail in parent['status'].items()), flush=True)
            traces = compare_include_traces(parent['include_trace'], candidate['include_trace'], old, new, final_map)
            compare_include_traces(candidate['include_trace'], replay['include_trace'], new, repeat, {})
            counts = compare_status(parent['status'], candidate['status'])
            compare_status(candidate['status'], replay['status'])
            parents, candidates, mapped_roots = [parent], [candidate, replay], [new, repeat]
            object_proofs, pending = object_proof(parents, candidates)
            for attempt in range(1, 3):
                if not pending:
                    break
                print(f'{len(pending)} ICL object variants need a parent witness. Retrying both trees ({attempt}/2).',
                      flush=True)
                a, b = tree(f'old-{attempt}', False), tree(f'new-{attempt}', True)
                parent_retry, mapped_retry = pool.map(clean_build, (a, b))
                compare_include_traces(parent['include_trace'], parent_retry['include_trace'], old, a, {})
                compare_include_traces(candidate['include_trace'], mapped_retry['include_trace'], new, b, {})
                compare_status(parent['status'], parent_retry['status'])
                compare_status(parent['status'], mapped_retry['status'])
                parents.append(parent_retry)
                candidates.append(mapped_retry)
                mapped_roots.append(b)
                object_proofs, pending = object_proof(parents, candidates)
            if pending:
                raise ValueError('ICL variants absent from clean parent builds:\n' + '\n'.join(pending))
            print(f'{len(object_proofs)} normalized object differences accounted for.', flush=True)
            claims = A.ledgercheck.expand(A.ledgercheck.load(A.ROOT))
            accepted = A.ledgercheck.compare(claims, parent['status'])
            if accepted:
                raise ValueError(f'Parent did not reproduce accepted rows: {accepted}')
            baseline_logs = {}
            records = [baseline.record(b['status'], b['objects'], [], promote.object_identity, revision)
                       for b in (parent, candidate)]
            paired = baseline_logs['clean_parent'] = []
            if baseline.compare(*records, log=paired.append):
                raise ValueError('Additional baseline comparison failed:\n' + '\n'.join(paired))
            snapshot = A.ROOT / BASELINE
            if snapshot.is_file():
                historical = baseline_logs['pre_consolidation'] = []
                original = baseline.load(snapshot)
                if baseline.compare(original, records[1], log=historical.append) and original['commit'] == revision:
                    raise ValueError('Pinned baseline comparison failed:\n' + '\n'.join(historical))
            reopen_proof = []
            for root, built, mapping_used in [(old, parent, final_map), (new, candidate, {}), (repeat, replay, {})]:
                for unit, events in built['include_reopens'].items():
                    for event in events:
                        names = {}
                        for label in ('included', 'including'):
                            file = Path(event[label])
                            rel = file.relative_to(root).as_posix() if file.is_relative_to(root) else file.as_posix()
                            names[label] = mapping_used.get(rel, rel)
                        reopen_proof.append({'build': (root / '.label').read_text(), 'unit': unit,
                                             'reason': 'previously opened guarded header emitted no tokens',
                                             'return_line': event['return_line'], **names})
            for root in mapped_roots:
                for moved, _, expected in changes:
                    if expected is not None and (root / moved).read_bytes() != expected:
                        raise ValueError(f'Content changed during build: {moved}')
        if (plan(A.ROOT, mapping) != (changes, final_map, include_changes) or git(A.ROOT, 'rev-parse', 'HEAD').strip() != revision
                or inputs != A.canonical_inputs() or map_hash != A.sha(Path(path).read_bytes())
                or proof_hashes != {p: A.sha(p.read_bytes()) for p in proof_files if p.is_file()}):
            raise ValueError('Canonical inputs changed during migration proof')
        receipt = {'kind': 'source_tree_migration', 'parent': revision, 'date': str(date.today()),
                   'mapping_sha256': map_hash, 'effective_map_sha256': A.digest(final_map), 'rows': counts,
                   'source_paths': len(mapping) - len(COMPONENTS), 'traces': traces,
                   'include_changes': include_changes,
                   'guarded_reopens': reopen_proof,
                   'baseline_compare': baseline_logs,
                   'object_differences': object_proofs,
                   'objects': {image: len(objs) for image, objs in parent['objects'].items()}}
        data = json_bytes(receipt)
        if not verify_only:
            name = f'recon/results/tree-migration-{A.sha(data)}.json'
            transaction.publish([*changes, (name, None, data)], migration=True)
            print(name)
        return receipt


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('map', type=Path)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args(argv)
    try:
        result = migrate(args.map, args.verify_only)
    except (ValueError, RuntimeError, OSError, subprocess.CalledProcessError) as error:
        print(f'Migration refused. {error}', file=sys.stderr)
        return 1
    print(json.dumps({key: result[key] for key in ('source_paths', 'rows', 'objects')}, indent=1))
    return 0


if __name__ == '__main__':
    sys.exit(main())
