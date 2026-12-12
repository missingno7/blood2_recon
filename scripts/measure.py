"""Build + measure every source-available target against its oracle; write analysis/match_status.json.

Usage:
  python scripts/measure.py [--series b2_21] [--tc msvc5_sp3] [--link-tc TC] [--stock-link-host]
                            [--dx dx6sdk] [--only NAME] [--no-build]

This is the single authoritative measurement of source-available modules. For each target it records:
  - whole-file / identical-except-timestamps / header-region / Rich identity
  - per-section sizes and identity, import/export/resource/reloc identity
  - linked-function matching (pecompare --map): bytes SAME_ADDR_EXACT / MASKED_MATCH / UNMATCHED
  - per-object unmatched bytes, and the list of unmatched functions
"""
import argparse, json, os, subprocess, sys, time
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
    return suites.input_path(os.path.relpath(path, ROOT)) if lane else path


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--series', default='b2_21')
    ap.add_argument('--tc', default='msvc5_sp3')
    ap.add_argument('--link-tc')
    ap.add_argument('--stock-link-host', action='store_true', help='measure with the previous linker host selection')
    ap.add_argument('--dx', default='dx6sdk')
    ap.add_argument('--only', action='append')
    ap.add_argument('--no-build', action='store_true')
    ap.add_argument('--released-ltguimgr', action='store_true', help='link the released Misc/LTGUIMgr.lib instead')
    ap.add_argument('--ltguimgr-tc', default='msvc5_rtm')
    ap.add_argument('--rebuild-libraries', action='store_true', help='repeat BareList even after in-run archive equivalence')
    ap.add_argument('--out')
    ap.add_argument('--lane-dir', type=Path, help='fresh private source, build and report directory')
    ap.add_argument('--candidate', type=Path, help='apply a diagnostic patch after the series in --lane-dir')
    ap.add_argument('--patch-backend', choices=('patch', 'git'), default='patch',
                    help='git is an exploratory fallback for private diagnostics only')
    a = ap.parse_args(argv)
    if not a.lane_dir and (a.candidate or a.patch_backend != 'patch'):
        ap.error('--candidate and alternate patch application require --lane-dir')
    if a.lane_dir and a.no_build:
        ap.error('--lane-dir creates a fresh build and cannot be combined with --no-build')
    with mktree.private_output(a.lane_dir, a.out, 'match_status.json') as (lane, report):
        run(a, lane, report or os.path.join(ROOT, 'analysis', 'match_status.json'))


def run(a, lane, report):
    tag = a.tc + ('+' + a.link_tc if a.link_tc else '')
    build_tag = tag + ('-stock' if a.stock_link_host else '')
    if lane:
        src = mktree.make(a.series, dst=str(lane / 'src'), pristine=suites.input_path('assets/blood2src'),
                          backend=a.patch_backend)
        if a.candidate:
            p = mktree.apply_patch(a.candidate, src, backend=a.patch_backend)
            if p.returncode:
                raise SystemExit('REJECT: candidate does not apply\n' + p.stdout + p.stderr)
    else:
        src = mktree.make(a.series) if not a.no_build else os.path.join(ROOT, 'build', 'src', a.series)
    output = str(lane / 'measure') if lane else os.path.join(ROOT, 'build', 'measure')
    status = json.loads(Path(report).read_text()) if os.path.exists(report) else {}
    status.setdefault('_meta', {})
    status['_meta'].update({'series': a.series, 'toolchain': tag, 'dx': a.dx,
                            'patches': [os.path.basename(p) for p in mktree.series_files(a.series)],
                            'generated': time.strftime('%Y-%m-%d %H:%M:%S')})
    if lane:
        status['_meta'].update(patch_backend=a.patch_backend, exploratory=a.patch_backend != 'patch',
                               candidate=str(a.candidate.resolve()) if a.candidate else None)
    barelist, gui_builds = None, 0
    for name, proj, cfg, outname, oracle in TARGETS:
        if a.only and name not in a.only:
            continue
        bdir = os.path.join(output, build_tag, name)
        oracle = target_oracle(oracle, lane)
        if not a.no_build:
            cmd = [sys.executable, os.path.join(ROOT, 'scripts', 'build.py'), proj, cfg, '--tc', a.tc,
                   '--dx', a.dx, '--src', src, '--out', bdir, '--map']
            if a.link_tc:
                cmd += ['--link-tc', a.link_tc]
            if a.stock_link_host:
                cmd += ['--stock-link-host']
            if proj in ('cshell','object'):
                import build_barelist
                if os.path.isfile(os.path.join(ROOT,build_barelist.SOURCE)):
                    bare = os.path.join(output, tag, 'barelist')
                    if barelist is None:
                        barelist = build_barelist.MeasurementBuilds(ROOT, bare, a.rebuild_libraries)
                    barelist.ensure()
                    cmd += ['--lib-first',bare]
            if proj == 'cshell' and not a.released_ltguimgr:
                # LTGUIMgr: reconstructed source (recon/ltguimgr), shipping revision, built with the
                # back end that reproduces most of it (see docs/STATUS.md); the released .lib is newer
                lt = os.path.join(output, tag, 'ltguimgr')
                subprocess.run([sys.executable, os.path.join(ROOT, 'scripts', 'build_ltguimgr.py'), '--tree', src,
                                '--tag', lt if lane else os.path.relpath(lt, os.path.join(ROOT, 'build', 'ltguimgr')),
                                '--tc', a.ltguimgr_tc, '--rev', 'b2_21', '--quiet'], check=True, capture_output=True)
                gui_builds += 1
                cmd += ['--lib-first', lt]
            r = subprocess.run(cmd, capture_output=True, text=True)
            if r.returncode:
                status[name] = {'state': 'BUILD_FAILED', 'log': (r.stdout + r.stderr)[-2000:]}
                print(name, 'BUILD_FAILED'); continue
        built = os.path.join(bdir, outname)
        mp = os.path.splitext(built)[0] + '.map'
        js = os.path.join(bdir, 'compare.json')
        cmd = [sys.executable, os.path.join(ROOT, 'scripts', 'pecompare.py'), oracle, built, '--json', js]
        if os.path.getsize(oracle) and proj != 'cres':
            cmd += ['--map', mp]
        subprocess.run(cmd, capture_output=True, text=True, check=True)
        rep = json.load(open(js))
        f = rep.get('functions', {})
        per_obj = {k: v[1] - v[0] for k, v in f.get('per_object', {}).items() if v[0] < v[1]}
        origin = {}
        for k, v in f.get('per_object', {}).items():
            o = k.split(':')[0] if ':' in k else 'game'
            origin.setdefault(o, [0, 0])
            origin.setdefault(o, [0, 0])
            origin[o][0] += v[0]; origin[o][1] += v[1]   # [strict FUNCTION_MATCH bytes, total]
        if rep['whole_file_identical']:
            state = 'EXACT'
        elif rep['identical_except_timestamps']:
            state = 'EXACT_EXCEPT_TIMESTAMP'
        elif f and f.get('strict_match_pct', 0) >= 99.999:
            # every function strict; remaining differences are linker layout/metadata (docs/toolchain.md)
            state = 'CODE_CLOSED'
        else:
            state = 'NEAR_MATCH' if f.get('strict_match_pct', 0) >= 90 else 'PARTIAL'
        status[name] = {
            'project': proj, 'config': cfg,
            'oracle': os.path.relpath(oracle, suites.oracle_root() if lane else ROOT).replace('\\', '/'),
            'toolchain': tag, 'link_host_selection': 'stock' if a.stock_link_host else 'configured', 'state': state,
            'identical_except_timestamps': rep['identical_except_timestamps'],
            'rich_identical': rep['rich_identical'], 'header_diffs': rep['header_diffs'],
            'sections': {k: {'identical': v.get('identical'), 'vsize': v.get('vsize')} for k, v in rep['sections'].items()},
            'imports_identical': rep['imports']['identical'], 'resources_differ': rep['resources']['data_differs'],
            'relocs': rep['relocs'],
            'function_bytes': f.get('bytes'), 'function_bytes_by_class': f.get('bytes_by_class'),
            'strict_match_pct': f.get('strict_match_pct'),          # FUNCTION_MATCH: bytes + targets proven
            'effective_match_pct': f.get('matched_byte_pct'),      # equal under relocation masking only
            'function_bytes_strict': f.get('strict_bytes'),
            'effective_only_functions': f.get('effective_only', []),
            'bytes_by_origin': origin,
            'unmatched_bytes_by_object': dict(sorted(per_obj.items(), key=lambda kv: -kv[1])),
            'unmatched_functions': f.get('unmatched', []),
        }
        print('%-13s %-22s strict=%s%% effective=%s%%' % (name, state, f.get('strict_match_pct', '-'), f.get('matched_byte_pct', '-')))
    if lane:
        status['_meta']['library_builds'] = {'BareList': barelist.builds if barelist else 0,
                                             'BareList_reused': barelist.reuses if barelist else 0,
                                             'LTGUIMgr': gui_builds}
    Path(report).parent.mkdir(parents=True, exist_ok=True)
    Path(report).write_text(json.dumps(status, indent=1))


if __name__ == '__main__':
    main(sys.argv[1:])
