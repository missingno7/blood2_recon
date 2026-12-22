"""Build + measure every source-available target against its oracle; write analysis/match_status.json.

Usage:
  python scripts/measure.py [--tc msvc5_sp3] [--link-tc TC] [--stock-link-host]
                            [--dx dx6sdk] [--only NAME] [--no-build]

This is the single authoritative measurement of source-available modules. For each target it records:
  - whole-file / identical-except-timestamps / header-region / Rich identity
  - per-section sizes and identity, import/export/resource/reloc identity
  - linked-function matching (pecompare --map): bytes SAME_ADDR_EXACT / MASKED_MATCH / UNMATCHED
  - per-object unmatched bytes, and the list of unmatched functions
"""
import argparse, hashlib, json, os, subprocess, sys
from datetime import datetime, timezone
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(__file__))
import mktree
from pecompare import STRICT_CLASSES, display_pct
import suites

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
EX = os.path.join(ROOT, 'oracle', 'extracted')
TARGETS = [
    # name, project, config, output file, oracle path
    ('cres_2.1',     'cres',   'Release',       'CRes.dll',     os.path.join(EX, 'b2.1', 'BLOOD2P2.REZ', 'CRES.DLL')),
    ('cres_nm',      'cres',   'Release AddOn', 'CRes.dll',     os.path.join(EX, 'b2.1_nightmares', 'BLOOD2NM.REZ', 'CRES.DLL')),
    ('cshell_2.1',   'cshell', 'Release',       'CShell.dll',   os.path.join(EX, 'b2.1', 'BLOOD2P2.REZ', 'CSHELL.DLL')),
    ('cshell_nm',    'cshell', 'Release AddOn', 'CShell.dll',   os.path.join(EX, 'b2.1_nightmares', 'BLOOD2NM.REZ', 'CSHELL.DLL')),
    ('object_2.1',   'object', 'Release',       'Object.lto',   os.path.join(EX, 'b2.1', 'BLOOD2P2.REZ', 'OBJECT.LTO')),
    ('object_nm',    'object', 'Release AddOn', 'Object.lto',   os.path.join(EX, 'b2.1_nightmares', 'BLOOD2NM.REZ', 'OBJECT.LTO')),
    ('blood2sv_2.1', 'serv',   'Release',       'Blood2Sv.exe', os.path.join(ROOT, 'assets', 'b2.1', 'Blood2sv.exe')),
    ('b2nmsrv_nm',   'serv',   'Release AddOn', 'B2NmSrv.exe',  os.path.join(ROOT, 'assets', 'b2.1_nightmares', 'B2NMSRV.EXE')),
]


def target_oracle(path, lane):
    return suites.input_path(os.path.relpath(path, ROOT)) if (
        lane or os.environ.get('BLOOD2_ORACLE_ROOT') or not os.path.isfile(path)) else path


def toolchain_tag(a):
    return a.tc + ('+' + a.link_tc if a.link_tc else '')


def ltguimgr_pch(a):
    if a.released_ltguimgr:
        return 'released-library'
    return 'shared' if a.shared_pch else 'per-tu'


def build_directory(provenance):
    stock = '-stock' if provenance['link_host_selection'] == 'stock' else ''
    return provenance['toolchain'] + stock + '-ltgui-' + provenance['ltguimgr_pch']


def tree_files(tree):
    tree = Path(tree)
    return {p.relative_to(tree).as_posix(): p for p in tree.rglob('*') if p.is_file()}


def file_hash(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def files_hash(files):
    digest = hashlib.sha256()
    for rel, path in sorted(files.items()):
        digest.update(('%s %s\n' % (rel, file_hash(path))).encode())
    return digest.hexdigest()


def source_identity(src=None, root=None):
    root = Path(root or ROOT)
    if src is None:
        files = tree_files(root / mktree.GAME)
        for rel, path in mktree.shared_headers(root).items():
            if rel in files:
                raise ValueError('A game file hides the shared header ' + path)
            files[rel] = root / path
        files.update(mktree.library_inputs(root))
    else:
        files = tree_files(src)
    libraries = {}
    for component in (suites.source_component('barelist', root), 'src/libraries/gamespy', suites.source_component('ltguimgr', root)):
        libraries.update({f'{component}/{rel}': path
                          for rel, path in tree_files(root / component).items()})
    return {'source': mktree.GAME, 'source_sha256': files_hash(files),
            'library_source_sha256': files_hash(libraries)}


def metadata(a, src, root=None):
    overrides = {k: os.environ[k] for k in ('B2_TOOLS', 'B2_CL_DIR', 'B2_LINK_DIR',
                                            'CL', '_CL_', 'LINK', '_LINK_') if os.environ.get(k)}
    return {**source_identity(src, root), 'toolchain': toolchain_tag(a), 'dx': a.dx,
            'ltguimgr_pch': ltguimgr_pch(a),
            'ltguimgr_tc': None if a.released_ltguimgr else getattr(a, 'ltguimgr_tc', 'msvc5_sp3'),
            'link_host_selection': 'stock' if getattr(a, 'stock_link_host', False) else 'configured',
            'toolchain_overrides_sha256': hashlib.sha256(json.dumps(overrides, sort_keys=True).encode()).hexdigest(),
            **toolchain_inputs(a)}


def toolchain_inputs(a):
    """Fingerprint the selected tool files and their SDK inputs."""
    import build
    import shutil

    configurations = [(a.tc, a.dx), (a.link_tc or a.tc, a.dx), ('msvc5_sp3', None)]
    if not a.released_ltguimgr:
        configurations.append((getattr(a, 'ltguimgr_tc', 'msvc5_sp3'), None))
    identities = []
    for tc, dx in dict.fromkeys(configurations):
        try:
            env = build.toolchain_env(tc, dx)
        except (SystemExit, OSError):
            identities.append([tc, dx, None])
            continue
        files = {}
        dirs = []
        for name in ('cl', 'link', 'rc', 'lib'):
            path = shutil.which(name, path=env['PATH'])
            if path:
                dirs.append(Path(path).parent)
        for var in ('INCLUDE', 'LIB'):
            dirs.extend(Path(p) for p in env.get(var, '').split(os.pathsep) if p)
        if env.get('MSVC_ROOT'):
            dirs.append(Path(env['MSVC_ROOT']) / 'VC/REDIST')
        for i, directory in enumerate(dict.fromkeys(dirs)):
            files.update({f'{i}/{rel}': path for rel, path in tree_files(directory).items()})
        identities.append([tc, dx, files_hash(files)])
    return {'toolchain_inputs': identities}


def stamp(inputs):
    return {**inputs, 'generated': datetime.now(timezone.utc).isoformat(timespec='seconds')}


def cohort(provenance):
    return {k: v for k, v in provenance.items() if k != 'generated'}


def status_problem(status, names=None, current=None, root=None):
    """Return why these rows cannot be used together. Legacy rows remain readable."""
    names = [t[0] for t in TARGETS] if names is None else names
    if status.get('_meta', {}).get('exploratory'):
        return 'exploratory measurement'
    if any(name not in status for name in names):
        return 'missing targets'
    rows = [status[name] for name in names]
    if any(r.get('state') in ('BUILD_FAILED', 'MEASURE_FAILED') for r in rows):
        return 'failed targets'
    if any(not r.get('provenance', {}).get('generated') for r in rows):
        return 'legacy results lack per-target provenance'
    inputs = cohort(rows[0]['provenance'])
    if any(cohort(r['provenance']) != inputs for r in rows):
        return 'mixed target inputs'
    if current is None:
        current = source_identity(root=root)
    if any(inputs.get(k) != v for k, v in current.items()):
        return 'stale target inputs'
    return None


def status_summary(status, inputs, **extra):
    summary = status['_meta'] = {'schema': 2, **extra}
    problem = status_problem(status, current=inputs)
    summary['complete'] = problem is None
    if problem:
        summary['problem'] = problem
    else:
        summary.update(inputs, generated=max(status[t[0]]['provenance']['generated'] for t in TARGETS))


class BuildRound:
    """One released-game build configuration, shared by measurement and the gate."""
    def __init__(self, src, output, a, stock=False):
        self.src, self.output, self.a, self.stock = src, Path(output), a, stock
        self.barelist, self.gui_builds = None, 0

    def build(self, target, bdir):
        _, proj, cfg, _, _ = target
        a = self.a
        cmd = [sys.executable, os.path.join(ROOT, 'scripts', 'build.py'), proj, cfg, '--tc', a.tc,
               '--dx', a.dx, '--src', self.src, '--out', str(bdir), '--map']
        if a.link_tc:
            cmd += ['--link-tc', a.link_tc]
        if self.stock:
            cmd += ['--stock-link-host']
        if proj in ('cshell', 'object'):
            import build_barelist
            if (Path(ROOT) / build_barelist.SOURCE).is_file():
                bare = self.output / 'barelist'
                if self.barelist is None:
                    self.barelist = build_barelist.MeasurementBuilds(ROOT, bare, a.rebuild_libraries)
                self.barelist.ensure()
                cmd += ['--lib-first', str(bare)]
        if proj == 'cshell' and not a.released_ltguimgr:
            lt = self.output / 'ltguimgr'
            gui_cmd = [sys.executable, os.path.join(ROOT, 'scripts', 'build_ltguimgr.py'),
                       '--tree', self.src, '--tag', str(lt), '--tc', a.ltguimgr_tc, '--rev', 'b2_21', '--quiet']
            if a.shared_pch:
                gui_cmd += ['--shared-pch']
            subprocess.run(gui_cmd, check=True, capture_output=True, text=True)
            self.gui_builds += 1
            cmd += ['--lib-first', str(lt)]
        return subprocess.run(cmd, capture_output=True, text=True)

    def library_builds(self):
        return {'BareList': self.barelist.builds if self.barelist else 0,
                'BareList_reused': self.barelist.reuses if self.barelist else 0,
                'LTGUIMgr': self.gui_builds}


def compare_target(target, bdir):
    _, proj, _, outname, oracle = target
    built = Path(bdir) / outname
    js = built.parent / 'compare.json'
    cmd = [sys.executable, os.path.join(ROOT, 'scripts', 'pecompare.py'), oracle, str(built), '--json', str(js)]
    if proj != 'cres':
        cmd += ['--map', str(built.with_suffix('.map'))]
    subprocess.run(cmd, capture_output=True, text=True, check=True)
    return json.loads(js.read_text())


def artifacts(target, bdir):
    _, proj, _, outname, oracle = target
    image = bdir / outname
    hashes = {'image': file_hash(image), 'oracle': file_hash(oracle)}
    if proj != 'cres':
        hashes['map'] = file_hash(image.with_suffix('.map'))
    return hashes


def image_state(rep):
    if rep['whole_file_identical']:
        return 'EXACT'
    if rep['identical_except_timestamps']:
        return 'EXACT_EXCEPT_TIMESTAMP'
    return 'OTHER'


def target_status(target, rep, a, lane, stock=False):
    _, proj, cfg, _, oracle = target
    f = rep.get('functions', {})
    per_obj = {k: v[1] - v[0] for k, v in f.get('per_object', {}).items() if v[0] < v[1]}
    origin = {}
    for k, v in f.get('per_object', {}).items():
        o = k.split(':')[0] if ':' in k else 'game'
        origin.setdefault(o, [0, 0])
        origin[o][0] += v[0]
        origin[o][1] += v[1]
    state = image_state(rep)
    strict_bytes = sum(f.get('strict_bytes', {}).get(c, 0) for c in STRICT_CLASSES)
    strict_count = f.get('strict_count', 0)
    total, count = f.get('bytes', 0), f.get('count', 0)
    closed = total > 0 and count > 0 and strict_count == count and strict_bytes == total
    if state == 'OTHER':
        state = 'CODE_CLOSED' if closed else 'NEAR_MATCH' if total and strict_bytes * 10 >= total * 9 else 'PARTIAL'
    return {
        'project': proj, 'config': cfg,
        **({'ltguimgr_pch': ltguimgr_pch(a)} if proj == 'cshell' else {}),
        'oracle': os.path.relpath(oracle, suites.oracle_root()).replace(chr(92), '/'),
        'toolchain': toolchain_tag(a), 'link_host_selection': 'stock' if stock else 'configured', 'state': state,
        'identical_except_timestamps': rep['identical_except_timestamps'],
        'rich_identical': rep['rich_identical'], 'header_diffs': rep['header_diffs'],
        'sections': {k: {'identical': v.get('identical'), 'vsize': v.get('vsize')} for k, v in rep['sections'].items()},
        'imports_identical': rep['imports']['identical'], 'resources_differ': rep['resources']['data_differs'],
        'relocs': rep['relocs'],
        'function_bytes': f.get('bytes'), 'function_bytes_by_class': f.get('bytes_by_class'),
        'strict_match_pct': min(display_pct(strict_bytes, total), 100 if closed else 99.99) if f else None,
        'effective_match_pct': f.get('matched_byte_pct'),
        'function_bytes_strict': f.get('strict_bytes'),
        'function_count': f.get('count'), 'function_count_strict': f.get('strict_count'),
        'per_object': f.get('per_object', {}),
        'effective_only_functions': f.get('effective_only', []),
        'bytes_by_origin': origin,
        'unmatched_bytes_by_object': dict(sorted(per_obj.items(), key=lambda kv: -kv[1])),
        'unmatched_functions': f.get('unmatched', []),
    }


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--tc', default='msvc5_sp3')
    ap.add_argument('--link-tc')
    ap.add_argument('--stock-link-host', action='store_true', help='measure with the previous linker host selection')
    ap.add_argument('--dx', default='dx6sdk')
    ap.add_argument('--only', action='append', choices=[t[0] for t in TARGETS])
    ap.add_argument('--no-build', action='store_true',
                    help='recompare only artifacts recorded for the current inputs in this report')
    ap.add_argument('--released-ltguimgr', action='store_true', help='link the released Misc/LTGUIMgr.lib instead')
    ap.add_argument('--shared-pch', action='store_true', help='diagnostic LTGUIMgr automatic PCH reuse across TUs')
    ap.add_argument('--ltguimgr-tc', default='msvc5_sp3')
    ap.add_argument('--rebuild-libraries', action='store_true', help='repeat BareList even after in-run archive equivalence')
    ap.add_argument('--out')
    ap.add_argument('--lane-dir', type=Path, help='fresh private source, build and report directory')
    ap.add_argument('--candidate', type=Path, help='apply a diagnostic patch to the game source in --lane-dir')
    ap.add_argument('--patch-backend', choices=('patch', 'git'), default='patch',
                    help='git is an exploratory fallback for private diagnostics only')
    a = ap.parse_args(argv)
    if a.shared_pch and (not a.lane_dir or a.released_ltguimgr):
        ap.error('--shared-pch requires a private --lane-dir and source-built LTGUIMgr')
    if not a.lane_dir and (a.candidate or a.patch_backend != 'patch'):
        ap.error('--candidate and alternate patch application require --lane-dir')
    if a.lane_dir and a.no_build:
        ap.error('--lane-dir creates a fresh build and cannot be combined with --no-build')
    from agent import agentlib
    default = Path(ROOT) / 'analysis/match_status.json'
    with mktree.private_output(a.lane_dir, a.out, 'match_status.json') as (lane, report):
        report = Path(report) if report else default
        if lane is None:
            with agentlib.exclusive(agentlib.LOCK):
                agentlib.ensure_consistent()
                if agentlib.RECOVERY_LOCK.exists():
                    raise RuntimeError('Publication recovery is in progress')
                return run(a, lane, report)
        else:
            return run(a, lane, report)


def run(a, lane, report):
    if lane:
        src = mktree.make(lane / 'src')
        if a.candidate:
            p = mktree.apply_patch(a.candidate, src, backend=a.patch_backend)
            if p.returncode:
                raise SystemExit('REJECT: candidate does not apply\n' + p.stdout + p.stderr)
    else:
        src = mktree.make() if not a.no_build else os.path.join(ROOT, 'build', 'src', 'game')
    output = str(lane / 'measure') if lane else os.path.join(ROOT, 'build', 'measure')
    status = json.loads(Path(report).read_text()) if os.path.exists(report) else {}
    inputs = metadata(a, None if a.no_build else src)
    failed = False
    round_build = BuildRound(src, Path(output) / build_directory(inputs), a, a.stock_link_host)
    for target in TARGETS:
        name, _, _, _, oracle = target
        if a.only and name not in a.only:
            continue
        bdir = round_build.output / name
        phase = 'MEASURE_FAILED' if a.no_build else 'BUILD_FAILED'
        provenance = stamp(inputs)
        try:
            target = (*target[:4], target_oracle(oracle, lane))
            if not a.no_build:
                r = round_build.build(target, bdir)
                if r.returncode:
                    raise subprocess.CalledProcessError(r.returncode, r.args, r.stdout, r.stderr)
            phase = 'MEASURE_FAILED'
            hashes = artifacts(target, bdir)
            if a.no_build:
                before = status.get(name, {})
                if (before.get('artifacts') != hashes or
                        cohort(before.get('provenance', {})) != inputs):
                    raise ValueError('No matching build provenance. Rebuild this target first.')
                provenance = before['provenance']
            row = target_status(target, compare_target(target, bdir), a, lane, a.stock_link_host)
            if artifacts(target, bdir) != hashes:
                raise ValueError('Comparison inputs changed during measurement')
        except (OSError, RuntimeError, ValueError, subprocess.CalledProcessError) as exc:
            log = ((exc.stdout or '') + (exc.stderr or '')
                   if isinstance(exc, subprocess.CalledProcessError) else str(exc))
            print(name, phase, log[-2000:])
            if not a.no_build:
                status[name] = {'state': phase, 'log': log[-2000:], 'provenance': provenance}
            failed = True
            continue
        status[name] = {**row, 'provenance': provenance, 'artifacts': hashes}
        detail = (f" strict={row['strict_match_pct']}% effective={row['effective_match_pct']}%"
                  if row['strict_match_pct'] is not None else '')
        print(f"{name:<13} {row['state']}{detail}", flush=True)
    current = metadata(a, src) if lane else metadata(a, None)
    if inputs != current or (not lane and not a.no_build and
                             any(inputs[k] != v for k, v in source_identity(src).items())):
        raise RuntimeError('Measurement inputs changed during the run')
    extra = {}
    if lane:
        extra.update(patch_backend=a.patch_backend, exploratory=True,
                     candidate=a.candidate.name if a.candidate else None,
                     library_builds=round_build.library_builds())
    status_summary(status, inputs, **extra)
    from agent import agentlib
    agentlib.atomic_bytes(report, json.dumps(status, indent=1).encode())
    return int(failed)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
