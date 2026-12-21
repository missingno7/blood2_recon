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
import argparse, hashlib, json, os, subprocess, sys, time
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(__file__))
import mktree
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
    return suites.input_path(os.path.relpath(path, ROOT)) if lane or not os.path.isfile(path) else path


def toolchain_tag(a):
    return a.tc + ('+' + a.link_tc if a.link_tc else '')


def ltguimgr_pch(a):
    if a.released_ltguimgr:
        return 'released-library'
    return 'shared' if a.shared_pch else 'per-tu'


def metadata(a, src):
    """src: the assembled game tree that was built."""
    files = {p.relative_to(src).as_posix(): p.read_bytes() for p in sorted(Path(src).rglob('*')) if p.is_file()}
    digest = hashlib.sha256()
    for rel, data in files.items():
        digest.update(('%s %s\n' % (rel, hashlib.sha256(data).hexdigest())).encode())
    return {'source': mktree.GAME, 'source_sha256': digest.hexdigest(), 'toolchain': toolchain_tag(a), 'dx': a.dx,
            'ltguimgr_pch': ltguimgr_pch(a),
            'generated': time.strftime('%Y-%m-%d %H:%M:%S')}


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
    if state == 'OTHER':
        pct = f.get('strict_match_pct', 0)
        state = 'CODE_CLOSED' if pct >= 99.999 else 'NEAR_MATCH' if pct >= 90 else 'PARTIAL'
    return {
        'project': proj, 'config': cfg,
        **({'ltguimgr_pch': ltguimgr_pch(a)} if proj == 'cshell' else {}),
        'oracle': os.path.relpath(oracle, suites.oracle_root() if lane else ROOT).replace(chr(92), '/'),
        'toolchain': toolchain_tag(a), 'link_host_selection': 'stock' if stock else 'configured', 'state': state,
        'identical_except_timestamps': rep['identical_except_timestamps'],
        'rich_identical': rep['rich_identical'], 'header_diffs': rep['header_diffs'],
        'sections': {k: {'identical': v.get('identical'), 'vsize': v.get('vsize')} for k, v in rep['sections'].items()},
        'imports_identical': rep['imports']['identical'], 'resources_differ': rep['resources']['data_differs'],
        'relocs': rep['relocs'],
        'function_bytes': f.get('bytes'), 'function_bytes_by_class': f.get('bytes_by_class'),
        'strict_match_pct': f.get('strict_match_pct'),
        'effective_match_pct': f.get('matched_byte_pct'),
        'function_bytes_strict': f.get('strict_bytes'),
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
    ap.add_argument('--only', action='append')
    ap.add_argument('--no-build', action='store_true')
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
        if report.resolve() == default.resolve():
            with agentlib.exclusive(agentlib.LOCK):
                agentlib.ensure_consistent()
                if agentlib.RECOVERY_LOCK.exists():
                    raise RuntimeError('Publication recovery is in progress')
                run(a, lane, report)
        else:
            run(a, lane, report)


def run(a, lane, report):
    tag = toolchain_tag(a)
    build_tag = tag + ('-stock' if a.stock_link_host else '') + '-ltgui-' + ltguimgr_pch(a)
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
    status.setdefault('_meta', {})
    for stale in ('gate', 'series', 'patches'):
        status['_meta'].pop(stale, None)
    status['_meta'].update(metadata(a, src))
    if lane:
        status['_meta'].update(patch_backend=a.patch_backend, exploratory=True,
                               candidate=str(a.candidate.resolve()) if a.candidate else None)
    round_build = BuildRound(src, Path(output) / build_tag, a, a.stock_link_host)
    for target in TARGETS:
        name, _, _, _, oracle = target
        if a.only and name not in a.only:
            continue
        target = (*target[:4], target_oracle(oracle, lane))
        bdir = round_build.output / name
        if not a.no_build:
            r = round_build.build(target, bdir)
            if r.returncode:
                status[name] = {'state': 'BUILD_FAILED', 'log': (r.stdout + r.stderr)[-2000:]}
                print(name, 'BUILD_FAILED')
                continue
        status[name] = row = target_status(target, compare_target(target, bdir), a, lane, a.stock_link_host)
        print('%-13s %-22s strict=%s%% effective=%s%%' %
              (name, row['state'], row['strict_match_pct'], row['effective_match_pct']))
    if lane:
        status['_meta']['library_builds'] = round_build.library_builds()
    from agent import agentlib
    agentlib.atomic_bytes(report, json.dumps(status, indent=1).encode())


if __name__ == '__main__':
    main(sys.argv[1:])
