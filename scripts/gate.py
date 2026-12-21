"""Verify an evidence-annotated released-game patch with three clean builds.

Only --promote publishes. It requires the complete current series, every game
target and the configured historical tools. --only, --upto, alternate tools
and Git patch application are available for private, nonpublishing diagnostics.
"""
import argparse
from collections import defaultdict
from contextlib import nullcontext
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent / 'agent'))
import agentlib as A
import transaction
import build
import game_patch
import measure
import mktree
import suites

ROOT = A.ROOT
STATUS = 'analysis/match_status.json'
IMAGE_RANK = {'OTHER': 0, 'EXACT_EXCEPT_TIMESTAMP': 1, 'EXACT': 2}


def build_round(src, out, targets, a, stock=False):
    runner = measure.BuildRound(str(src), out, a, stock)
    reports = {}
    for target in targets:
        name = target[0]
        dest = out / name
        try:
            r = runner.build(target, dest)
            if r.returncode:
                raise RuntimeError(r.stdout + r.stderr)
            reports[name] = measure.compare_target(target, dest)
            print(f'  {name}: {measure.image_state(reports[name])}', flush=True)
        except (OSError, RuntimeError, subprocess.CalledProcessError) as exc:
            detail = (exc.stdout or '') + (exc.stderr or '') if isinstance(exc, subprocess.CalledProcessError) else str(exc)
            reports[name] = {'error': detail[-3000:]}
            print(f'  {name}: build or comparison failed', flush=True)
    return reports, runner.library_builds()


def object_bytes(path, typeserver=False):
    data = path.read_bytes()
    if path.suffix.lower() != '.obj' or len(data) < 20 or data[:2] != b'\x4c\x01':
        return data
    result = bytearray(data)
    result[4:8] = b'\0' * 4
    if typeserver:
        from coff import CoffObj
        # VC5 /Zi records the PDB's creation time in its single LF_TYPESERVER
        # record in .debug$T. Preserve the age, path, and every other record byte.
        obj = CoffObj(data)
        for i, section in enumerate(obj.sections):
            if section['name'] != '.debug$T' or section['nreloc'] or section['flags'] & 0x20000020:
                continue
            record = obj.section_data(i)
            if len(record) < 17:
                continue
            signature, size, leaf = struct.unpack_from('<IHH', record)
            path_end = 17 + record[16]
            if (signature == 2 and leaf == 0x0016 and size + 6 == len(record) and path_end <= len(record)
                    and record[17:path_end].lower().endswith(b'\\release\\vc50.pdb')):
                offset = section['ptr'] + 8
                result[offset:offset + 4] = b'\0' * 4
    return bytes(result)


def reproducible(first, second, targets):
    """Compare both build inventories, ordinary COFF bytes, resources and full linked images."""
    from pecompare import Image, normalized

    def inventory(root):
        return {p.relative_to(root) for p in root.rglob('*') if p.suffix.lower() in ('.obj', '.res') and p.is_file()}

    left, right = inventory(first), inventory(second)
    bad = [p.as_posix() for p in sorted(left ^ right)]
    for path in sorted(left & right):
        typeserver = path.parts[:2] == ('ltguimgr', 'Release')
        if object_bytes(first / path, typeserver) != object_bytes(second / path, typeserver):
            bad.append(path.as_posix())
    for name, _, _, outname, _ in targets:
        path = Path(name) / outname
        if normalized(Image(first / path)) != normalized(Image(second / path)):
            bad.append(path.as_posix())
    return bad


def strict_rows(rows):
    strict = [r for r in rows if r['class'] in A.STRICT]
    if any(not isinstance(r['native_rva'], int) or r['native_rva'] < 0 or r['size'] <= 0
           or not r['owner'] or not r.get('native_sha256') for r in strict):
        raise ValueError('Strict function report contains an unowned or invalid native extent')
    return strict


def coverage(rows):
    """Union of independently proven native byte intervals, counting folded bytes once."""
    spans = sorted((r['native_rva'], r['native_rva'] + r['size']) for r in rows)
    merged = []
    for lo, hi in spans:
        if merged and lo <= merged[-1][1]:
            merged[-1] = (merged[-1][0], max(hi, merged[-1][1]))
        else:
            merged.append((lo, hi))
    return merged


def compare_rows(before, after):
    """Keep the same native bytes strict under a linked identity from the alias group."""
    old, new = strict_rows(before), strict_rows(after)
    by_extent = defaultdict(list)

    def extent(row):
        return row['native_rva'], row['size']

    def attribution(row):
        return row['symbol'], row['owner'], row['linked_rva'], {tuple(a) for a in row['aliases']}

    def symbols(row):
        return {symbol for symbol, _ in row['aliases']}

    for row in new:
        by_extent[extent(row)].append(row)
    lost, changes, class_changes = [], [], []
    for row in old:
        peers = by_extent[extent(row)]
        eligible = [other for other in peers if other['native_sha256'] == row['native_sha256']
                    and symbols(other) & symbols(row)]
        if eligible:
            # Several linked copies can prove the same native extent. Prefer the
            # original attribution when available, and never count the bytes twice.
            other = min(eligible, key=lambda r: (attribution(r) != attribution(row),
                                                 r['owner'] != row['owner'], r['symbol'] != row['symbol'],
                                                 r['linked_rva'] != row['linked_rva'], -A.RANK[r['class']]))
            if attribution(other) != attribution(row):
                changes.append({'before': row, 'after': other, 'preserved': True})
            if row['class'] != other['class']:
                class_changes.append({'native_rva': row['native_rva'], 'size': row['size'],
                                      'before': row['class'], 'after': other['class']})
        else:
            lost.append(row)
            observed = [r for r in after if extent(r) == extent(row) or symbols(r) & symbols(row)]
            if observed:
                changes.append({'before': row, 'candidates': observed, 'preserved': False})

    def duplicates(rows):
        by_name = defaultdict(set)
        for row in rows:
            for symbol, owner in row['aliases']:
                by_name[symbol].add((owner, row['linked_rva'], row['native_rva'], row['size'], row['class']))
        return {name: sorted(hits, key=repr) for name, hits in sorted(by_name.items()) if len(hits) > 1}

    previous = coverage(old)
    gained = [r for r in new if not any(lo <= r['native_rva'] and r['native_rva'] + r['size'] <= hi
                                       for lo, hi in previous)]
    return {'gained': gained, 'lost': lost, 'attribution_changes': changes, 'class_changes': class_changes,
            'duplicates': {'baseline': duplicates(before), 'candidate': duplicates(after)},
            'strict_rows': [len(old), len(new)],
            'strict_bytes': [sum(hi - lo for lo, hi in coverage(rows)) for rows in (old, new)]}


def source_inputs(pristine, targets):
    """Capture live inputs around promotion so a concurrent edit invalidates its builds."""
    files = [Path(t[4]) for t in targets]
    files += [ROOT / 'scripts' / p for p in ('gate.py', 'game_patch.py', 'build.py', 'measure.py', 'mktree.py',
                                             'dsp.py', 'suites.py', 'coff.py', 'pecompare.py', 'ledgercheck.py',
                                             'build_barelist.py', 'build_ltguimgr.py',
                                             'agent/agentlib.py', 'agent/syntax_gate.py', 'agent/transaction.py')]
    files += [ROOT / A.syntax_gate.REGISTER, ROOT / suites.PATH_MIGRATIONS, Path(mktree.GIT_PATCH)]
    barelist_header_dir = Path(suites.LEGACY_BARELIST_HEADER).parent.as_posix()
    dirs = (suites.source_component('ltguimgr', ROOT), suites.source_component('barelist', ROOT),
            *suites.migrated_directories(barelist_header_dir, ROOT), 'scripts/env')
    trees = [pristine, *(ROOT / directory for directory in dirs)]
    for tc, dx in [('msvc5_sp3', 'dx6sdk'), ('msvc5_rtm', None)]:
        env = build.toolchain_env(tc, dx)
        trees.extend(Path(part) for var in ('INCLUDE', 'LIB') for part in env[var].split(';') if part)
        trees.extend(Path(env['MSVC_ROOT']) / 'VC' / part for part in ('BIN', 'REDIST'))
        for tool in ('cl', 'link', 'rc', 'lib'):
            files.append(Path(build.tool(env, tool)))
    inputs = {str(p): A.sha(p.read_bytes()) for p in set(files) if p.is_file()}
    for tree in set(trees):
        inputs.update({str(tree / rel): digest for rel, digest in game_patch.snapshot(tree).items()})
    return inputs


def series_snapshot(a):
    return {Path(p).name: Path(p).read_bytes() for p in mktree.series_files(a.series, a.upto)}


def publication_path(a, series):
    directory = Path(mktree.PATCHES) / a.series
    if not directory.is_dir() or directory.resolve() != directory:
        raise ValueError('Promotion requires an existing in-tree series')
    name = a.name + '.patch'
    if any(not re.fullmatch(transaction.GAME_PATCH_NAME, p) for p in series):
        raise ValueError('Current series contains a patch without a valid numbered title')
    if series and int(name[:4]) <= max(int(p[:4]) for p in series):
        raise ValueError('Promotion name must append a new patch number to the complete current series')
    dest = directory / name
    if dest.exists():
        raise ValueError('Promotion patch already exists: ' + str(dest))
    return dest.relative_to(ROOT).as_posix()


def run(a, work, report):
    targets = [(*t[:4], measure.target_oracle(t[4], True)) for t in measure.TARGETS if not a.only or t[0] in a.only]
    scope = 'all targets' if not a.only else 'filtered targets'
    mode = 'promotion' if a.promote else 'exploratory dry run'
    prefix = 'complete series' if not a.upto else f'series through {a.upto}'
    print(f'{mode} ({scope}, {prefix}, {a.patch_backend}): {", ".join(t[0] for t in targets)}', flush=True)
    pristine = Path(suites.input_path('assets/blood2src'))
    series = series_snapshot(a)
    dest = publication_path(a, series) if a.promote else None
    status_path = transaction.safe(ROOT, STATUS) if dest else None
    previous_status = status_path.read_bytes() if dest and status_path.exists() else None
    inputs = source_inputs(pristine, targets) if dest else None
    stored = work / 'series'
    stored.mkdir()
    patches = []
    for name, data in series.items():
        path = stored / name
        path.write_bytes(data)
        patches.append(path)
    patch, files = None, {}
    if a.candidate:
        data = Path(a.candidate).read_bytes()
        files = game_patch.patch_files(data)
        patch = work / 'candidate.patch'
        patch.write_bytes(data)

    def materialize(tree, candidate=False):
        if tree.resolve() != tree:
            raise ValueError('Redirected gate source tree: ' + str(tree))
        mktree.make(a.series, dst=str(tree), pristine=pristine, backend=a.patch_backend, patches=patches)
        if candidate and patch:
            result = mktree.apply_patch(patch, str(tree), backend=a.patch_backend, strict=True)
            if result.returncode:
                raise ValueError('Candidate does not apply: ' + result.stdout + result.stderr)

    tree, base_tree = work / 'src', work / 'base-src'
    materialize(base_tree)
    materialize(tree, candidate=True)
    original = game_patch.snapshot(base_tree)
    dormant = []
    if patch:
        macro_dirs = A.syntax_include_dirs([(a.tc, a.dx), ('msvc5_rtm', None)])
        dormant = game_patch.validate_patch(base_tree, tree, files, original, measure.TARGETS,
                                           diagnostic=not a.promote, macro_dirs=macro_dirs)
        if dormant:
            print('Dormant header edits (no built TU reaches them):', ', '.join(dormant), flush=True)
    candidate = game_patch.snapshot(tree)
    # Use the same build and source path spellings for both candidate builds; VC5
    # embeds paths in debug records. Move the first outputs aside and rematerialize.
    shutil.rmtree(tree)
    base_tree.rename(tree)
    active = work / 'build'
    print('Baseline', flush=True)
    B, _ = build_round(tree, active, targets, a, stock=a.compare_link_hosts)
    if game_patch.snapshot(tree) != original:
        raise ValueError('Baseline source changed during the build')
    active.rename(work / 'baseline')
    materialize(tree, candidate=True)
    if game_patch.snapshot(tree) != candidate or (patch and patch.read_bytes() != data):
        raise ValueError('Candidate materialization changed before the build')
    print('Candidate', flush=True)
    C, libraries = build_round(tree, active, targets, a)
    if game_patch.snapshot(tree) != candidate:
        raise ValueError('Candidate source changed during the build')
    first = work / 'candidate'
    active.rename(first)
    if patch and patch.read_bytes() != data:
        raise ValueError('Stored candidate patch changed before reproduction')
    materialize(tree, candidate=True)
    if game_patch.snapshot(tree) != candidate:
        raise ValueError('Stored candidate materialization changed before reproduction')
    print('Reproduction', flush=True)
    R, _ = build_round(tree, active, targets, a)
    if game_patch.snapshot(tree) != candidate:
        raise ValueError('Reproduction source changed during the build')
    verdict, details, status = [], {}, {'_meta': measure.metadata(a, series)}
    gained = lost = 0
    for target in targets:
        name = target[0]
        b, c, r = B[name], C[name], R[name]
        failures = {label: item['error'] for label, item in [('baseline', b), ('candidate', c), ('reproduction', r)]
                    if 'error' in item}
        if failures:
            verdict.append(name + ': build or comparison failed in ' + ', '.join(failures))
            details[name] = {'errors': failures}
            continue
        b_rows, c_rows, r_rows = [item['functions']['rows'] if target[1] != 'cres' else [] for item in (b, c, r)]
        if target[1] != 'cres' and not all((b_rows, c_rows, r_rows)):
            verdict.append(name + ': incomplete function map')
        d = details[name] = compare_rows(b_rows, c_rows)
        bs, cs = d['image_states'] = [measure.image_state(item) for item in (b, c)]
        d['first_non_strict'] = [next((row for row in rows if row['class'] not in A.STRICT), None)
                                 for rows in (b_rows, c_rows)]
        gained += len(d['gained']) + (IMAGE_RANK[cs] > IMAGE_RANK[bs])
        lost += len(d['lost'])
        if IMAGE_RANK[cs] < IMAGE_RANK[bs]:
            verdict.append(f'{name}: whole-image state fell from {bs} to {cs}')
        if c_rows != r_rows:
            verdict.append(name + ': function rows differ in reproduction')
        status[name] = measure.target_status(target, c, a, True)
        status[name]['link_host'] = build.game_link_host(target[1], a.link_tc or a.tc, os.environ)
        print(f'  {name}: strict rows {d["strict_rows"]}, native bytes {d["strict_bytes"]}, '
              f'attribution changes {len(d["attribution_changes"])}, duplicate names '
              f'{len(d["duplicates"]["baseline"])} -> {len(d["duplicates"]["candidate"])}')
    repro = reproducible(first, active, [t for t in targets if 'error' not in C[t[0]] and 'error' not in R[t[0]]])
    if repro:
        verdict.append('Reproduction differs: ' + ', '.join(repro[:10]))
    if lost:
        verdict.append(f'{lost} strict function regressions')
    if dormant:
        verdict.append('Dormant header edits: ' + ', '.join(dormant))
    if not gained and not a.allow_neutral:
        verdict.append('No new strict coverage or stronger image state')
    summary = {'exploratory': not a.promote, 'filtered': bool(a.only), 'patch_backend': a.patch_backend,
               'compare_link_hosts': a.compare_link_hosts, 'baseline_patches': list(series),
               'targets': details, 'gained': gained, 'lost': lost, 'irreproducible': repro,
               'changed_files': list(files), 'dormant_headers': dormant, 'ltguimgr_pch': measure.ltguimgr_pch(a),
               'candidate_sha256': A.sha(data) if patch else None}
    changes = []
    if dest and not verdict:
        if series_snapshot(a) != series or source_inputs(pristine, targets) != inputs:
            verdict.append('Series or build inputs changed during verification')
        else:
            status['_meta']['patches'].append(Path(dest).name)
            status['_meta']['library_builds'] = libraries
            status['_meta']['gate'] = {
                'patch_sha256': summary['candidate_sha256'], 'inputs_sha256': A.digest(inputs),
                'baseline_patch_sha256': {name: A.sha(contents) for name, contents in series.items()},
                'gained': gained, 'lost': lost, 'reproduced_targets': len(targets), 'neutral_reason': a.allow_neutral,
            }
            changes = [(dest, None, data), (STATUS, previous_status, json_bytes(status))]
    summary.update(passed=not verdict, refusals=verdict)
    A.atomic_bytes(report, json_bytes(summary))
    if changes:
        transaction.publish(changes)
        print('Published', dest, 'and', STATUS)
    print(f'{gained} gains, {lost} losses. Report {report}')
    print('REFUSED: ' + ', '.join(verdict) if verdict else 'PASS' + (' (exploratory dry run)' if not a.promote else ''))
    return bool(verdict)


def json_bytes(value):
    return (json.dumps(value, indent=1) + '\n').encode()


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('candidate', nargs='?')
    ap.add_argument('--compare-link-hosts', action='store_true', help='compare stock and configured hosts on identical source')
    ap.add_argument('--series', default='b2_21')
    ap.add_argument('--upto', help='baseline = series patches up to this number (default: all)')
    ap.add_argument('--tc', default='msvc5_sp3')
    ap.add_argument('--link-tc')
    ap.add_argument('--only', action='append', choices=[t[0] for t in measure.TARGETS])
    ap.add_argument('--name')
    ap.add_argument('--promote', action='store_true')
    ap.add_argument('--allow-neutral', metavar='REASON', help='allow maintenance with no gain and every proof preserved')
    ap.add_argument('--shared-pch', action='store_true', help='diagnostic LTGUIMgr automatic PCH reuse across TUs')
    ap.add_argument('--lane-dir', type=Path, help='fresh private directory for a nonpublishing diagnostic')
    ap.add_argument('--out', help='diagnostic report path inside --lane-dir')
    ap.add_argument('--patch-backend', choices=('patch', 'git'), default='patch',
                    help='Git is an exploratory fallback for private diagnostics only')
    ap.set_defaults(dx='dx6sdk', rebuild_libraries=True, released_ltguimgr=False, ltguimgr_tc='msvc5_sp3')
    a = ap.parse_args(argv)
    if not re.fullmatch(r'[a-zA-Z0-9_-]+', a.series):
        ap.error('invalid series name')
    if a.upto is not None and not re.fullmatch(r'[0-9]{4}', a.upto):
        ap.error('--upto requires a four-digit patch number')
    if a.allow_neutral is not None and (not a.allow_neutral.strip() or a.compare_link_hosts):
        ap.error('--allow-neutral requires a maintenance reason and a candidate patch')
    if a.compare_link_hosts:
        if a.candidate or a.promote:
            ap.error('--compare-link-hosts compares build settings and takes no patch or --promote')
        if (a.link_tc or a.tc) != 'msvc5_sp3' or os.environ.get('B2_LINK_DIR'):
            ap.error('--compare-link-hosts requires the VC5 SP3 linker without a B2_LINK_DIR override')
    elif not a.candidate:
        ap.error('a candidate patch or --compare-link-hosts is required')
    if a.promote:
        if a.shared_pch:
            ap.error('--shared-pch is diagnostic only and incompatible with --promote')
        if a.only is not None or a.upto is not None or a.lane_dir is not None:
            ap.error('--only, --upto and --lane-dir are incompatible with --promote')
        if (a.tc != 'msvc5_sp3' or a.link_tc is not None or
                any(os.environ.get(k) for k in ('B2_CL_DIR', 'B2_LINK_DIR', 'CL', '_CL_', 'LINK', '_LINK_'))):
            ap.error('--promote requires the configured VC5 SP3 tools and link hosts without overrides')
        if not a.name or not re.fullmatch(transaction.GAME_PATCH_NAME, a.name + '.patch'):
            ap.error('--promote needs --name NNNN-title')
    if not a.lane_dir and (a.out or a.patch_backend != 'patch'):
        ap.error('--out and alternate patch application require --lane-dir')
    try:
        with (A.exclusive(A.LOCK) if a.promote else nullcontext()):
            A.ensure_consistent()
            if a.promote and A.RECOVERY_LOCK.exists():
                raise RuntimeError('Publication recovery is in progress')
            scratch = ROOT / 'build'
            if scratch.resolve() != scratch:
                raise ValueError('Redirected gate build directory')
            scratch.mkdir(exist_ok=True)
            # VC5's automatic PCH compilation fails with a long TMP path.
            with tempfile.TemporaryDirectory(dir=scratch, prefix='t-') as tmp, mktree.isolated_temp(tmp), \
                    mktree.private_output(a.lane_dir, a.out, 'gate.json', local_temp=False) as (lane, report):
                parent = scratch / 'gate'
                work = lane
                if work is None:
                    if parent.resolve() != parent:
                        raise ValueError('Redirected gate workspace')
                    parent.mkdir(parents=True, exist_ok=True)
                    work = Path(tempfile.mkdtemp(dir=parent, prefix='run-'))
                return run(a, work, Path(report) if report else work / 'gate.json')
    except (OSError, RuntimeError, ValueError) as exc:
        print('REFUSED:', exc, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
