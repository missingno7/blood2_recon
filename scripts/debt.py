"""Measure reconstruction debt for every first-party executable module of the primary target.

Usage: python scripts/debt.py [--libs-tc msvc5_sp3,msvc5_rtm]

Inputs: analysis/components.json (classification), analysis/match_status.json (source-available
modules, from scripts/measure.py), oracle binaries.
For modules without source, statically linked Microsoft library code is identified by objmatch
against LIBCMT.LIB / NAFXCW.LIB / LIBC.LIB of every toolchain listed (union) -- a lower bound,
since exact library revisions may be missing (unmatched library code stays in UNKNOWN_OR_MISSING).
Output: analysis/reconstruction_debt.json and docs/reconstruction_debt.md
"""
import argparse, json, os, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
A = os.path.join(ROOT, 'assets')
EX = os.path.join(ROOT, 'oracle', 'extracted')

# Primary target: Blood II 2.1 (+ Nightmare Levels addon modules)
MODULES = [
    # module, oracle path, status key (match_status) or None
    ('CShell.dll (2.1)',   os.path.join(EX, 'b2.1', 'BLOOD2P2.REZ', 'CSHELL.DLL'), 'cshell_2.1'),
    ('Object.lto (2.1)',   os.path.join(EX, 'b2.1', 'BLOOD2P2.REZ', 'OBJECT.LTO'), 'object_2.1'),
    ('CRes.dll (2.1)',     os.path.join(EX, 'b2.1', 'BLOOD2P2.REZ', 'CRES.DLL'), 'cres_2.1'),
    ('Blood2Sv.exe (2.1)', os.path.join(A, 'b2.1', 'Blood2sv.exe'), 'blood2sv_2.1'),
    ('CShell.dll (NM)',    os.path.join(EX, 'b2.1_nightmares', 'BLOOD2NM.REZ', 'CSHELL.DLL'), 'cshell_nm'),
    ('Object.lto (NM)',    os.path.join(EX, 'b2.1_nightmares', 'BLOOD2NM.REZ', 'OBJECT.LTO'), 'object_nm'),
    ('CRes.dll (NM)',      os.path.join(EX, 'b2.1_nightmares', 'BLOOD2NM.REZ', 'CRES.DLL'), 'cres_nm'),
    ('B2NmSrv.exe (NM)',   os.path.join(A, 'b2.1_nightmares', 'B2NMSRV.EXE'), 'b2nmsrv_nm'),
    ('Client.exe',         os.path.join(A, 'b2.1', 'Client.exe'), None),
    ('Server.dll',         os.path.join(A, 'b2.1', 'Server.dll'), None),
    ('d3d.ren',            os.path.join(A, 'b2.1', 'd3d.ren'), None),
    ('soft.ren',           os.path.join(A, 'b2.1', 'soft.ren'), None),
    ('softsnd.dll',        os.path.join(A, 'b2.1', 'softsnd.dll'), None),
    ('ima.dll',            os.path.join(A, 'b2.1', 'ima.dll'), None),
    ('DE_Msg.dll',         os.path.join(A, 'b2.1', 'DE_Msg.dll'), None),
    ('Blood2.exe (2.1)',   os.path.join(A, 'b2.1', 'Blood2.exe'), None),
    ('Blood2.exe (NM)',    os.path.join(A, 'b2.1_nightmares', 'BLOOD2.EXE'), None),
    ('Launch.dll',         os.path.join(A, 'b2.1', 'Launch.dll'), None),
    ('AutoRun.exe',        os.path.join(A, 'b2.1', 'AutoRun.exe'), None),
]
# docs/GOALS.md section 5: launchers/autorun are documented and classified, reconstructed only when
# their value justifies it; everything else is first-party runtime the port needs as source.
LOW_PRIORITY = ('Blood2.exe (2.1)', 'Blood2.exe (NM)', 'Launch.dll', 'AutoRun.exe')
LIBS = ['VC/LIB/LIBCMT.LIB', 'VC/LIB/LIBC.LIB', 'VC/MFC/LIB/NAFXCW.LIB',
        'VC/LIB/LIBCMTD.LIB', 'VC/LIB/LIBCD.LIB', 'VC/MFC/LIB/NAFXCWD.LIB']


def text_size(path):
    import pefile
    pe = pefile.PE(path, fast_load=True)
    return sum(s.Misc_VirtualSize for s in pe.sections if s.Characteristics & 0x20)


def lib_coverage(path, tcs):
    """Union of library-matched byte ranges over toolchains."""
    ranges = []
    for tc in tcs:
        libs = [os.path.join('C:\\tools', tc, *l.split('/')) for l in LIBS]
        libs = [l for l in libs if os.path.exists(l)]
        js = os.path.join(ROOT, 'build', 'debt', os.path.basename(path) + '.' + tc + '.json')
        os.makedirs(os.path.dirname(js), exist_ok=True)
        subprocess.run([sys.executable, os.path.join(ROOT, 'scripts', 'objmatch.py'), path] + libs +
                       ['--json', js, '--quiet', '--min', '16'], capture_output=True, check=True)
        ranges += json.load(open(js))['ranges']
    ranges.sort()
    merged = []
    for s, e in ranges:
        if merged and s <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], e)
        else:
            merged.append([s, e])
    return sum(e - s for s, e in merged)


def main(argv):
    import measure
    ap = argparse.ArgumentParser()
    ap.add_argument('--libs-tc', default='msvc5_sp3,msvc5_rtm')
    a = ap.parse_args(argv)
    tcs = a.libs_tc.split(',')
    status = json.load(open(os.path.join(ROOT, 'analysis', 'match_status.json')))
    problem = measure.status_problem(status)
    if problem:
        sys.exit('Game measurements unavailable: ' + problem)
    rows = []
    for name, path, key in MODULES:
        t = text_size(path)
        row = {'module': name, 'oracle': os.path.relpath(path, ROOT).replace('\\', '/'), 'text_bytes': t,
               'scope': 'LOW_PRIORITY' if name in LOW_PRIORITY else 'RUNTIME'}
        cols = dict.fromkeys(COLS, 0)
        if key:
            st = status.get(key, {})
            row['state'] = st.get('state')
            for origin, (m, tot) in (st.get('bytes_by_origin') or {}).items():
                if origin == 'game':
                    cols['src_matched'] += m; cols['src_unmatched'] += tot - m
                elif origin in FIRST_PARTY_LIBS:
                    cols['fplib_matched'] += m; cols['fplib_unmatched'] += tot - m
                else:
                    cols['thirdparty_matched'] += m; cols['thirdparty_unmatched'] += tot - m
        else:
            lib = lib_coverage(path, tcs)
            row['state'] = 'NO_SOURCE'
            cols['thirdparty_matched'] = lib
            cols['missing'] = t - lib
        row.update(cols)
        rows.append(row)
        print(name, row['state'], cols)
    tot = {c: sum(r[c] for r in rows if not r['module'].endswith('(NM)')) for c in COLS + ['text_bytes']}
    json.dump({'_doc': __doc__, 'columns': COL_DOC, 'totals_2.1': tot, 'modules': rows},
              open(os.path.join(ROOT, 'analysis', 'reconstruction_debt.json'), 'w'), indent=1)
    render(rows, tot, status['cshell_2.1']['provenance'])


COLS = ['src_matched', 'src_unmatched', 'fplib_matched', 'fplib_unmatched',
        'thirdparty_matched', 'thirdparty_unmatched', 'missing']
COL_DOC = {
    'src_matched': 'first-party code built from the released source that matches the shipping bytes (reloc-normalized)',
    'src_unmatched': 'first-party code built from released source that does not match yet (toolchain or revision)',
    'fplib_matched': 'first-party static-library code (LTGUIMgr/BareList/GameSpyMgr/StdLith .lib) matching',
    'fplib_unmatched': 'first-party static-library code whose released .lib differs from what shipped (no source)',
    'thirdparty_matched': 'Microsoft CRT/MFC/CTL3D/import-thunk code matched to VC5 library objects',
    'thirdparty_unmatched': 'Microsoft library code not matched by available library revisions',
    'missing': 'no-source modules: code bytes not identified as Microsoft library code '
               '(first-party engine/launcher code + any unidentified library code) = reverse-engineering upper bound',
}
FIRST_PARTY_LIBS = ('LTGUIMgr', 'StdLith', 'BareList', 'GameSpyMgr')


def render(rows, tot, meta):
    L = ['# Reconstruction debt', '',
         'Generated by `scripts/debt.py` from `analysis/match_status.json` (toolchain `%s`, source `%s`) '
         'and library matching of no-source modules. Byte counts are code-section bytes of the shipping '
         'binaries. Do not edit by hand.' % (meta.get('toolchain'), meta.get('source')), '',
         '## Column meaning', '']
    L += ['- `%s`: %s' % (c, COL_DOC[c]) for c in COLS]
    L += ['', '## Per module', '', '| module | state | .text | ' + ' | '.join(COLS) + ' |', '|' + '---|' * (3 + len(COLS))]
    for r in rows:
        L.append('| %s | %s | %d | ' % (r['module'], r['state'], r['text_bytes']) + ' | '.join(str(r[c]) for c in COLS) + ' |')
    L.append('| **Blood II 2.1 total (excl. NM rows)** | | %d | ' % tot['text_bytes'] + ' | '.join('**%d**' % tot[c] for c in COLS) + ' |')
    fp_total = tot['src_matched'] + tot['src_unmatched'] + tot['fplib_matched'] + tot['fplib_unmatched'] + tot['missing']
    L += ['', '## Summary (Blood II 2.1)', '',
          '- first-party code (upper bound, includes unidentified library code in no-source modules): **%d** bytes' % fp_total,
          '- of which built from released source and already matching: **%d** (%.1f%%)' % (tot['src_matched'], 100.0 * tot['src_matched'] / fp_total),
          '- built from released source, not yet matching: **%d**' % tot['src_unmatched'],
          '- first-party static libraries (no source; .lib only): %d matching, **%d** differing' % (tot['fplib_matched'], tot['fplib_unmatched']),
          '- no-source modules, not Microsoft library code: **%d** (%.1f%%) -- the genuine reverse-engineering debt (upper bound)'
          % (tot['missing'], 100.0 * tot['missing'] / fp_total),
          '- Microsoft library code (out of reconstruction scope, supplied by the toolchain): %d matched, %d not yet matched'
          % (tot['thirdparty_matched'], tot['thirdparty_unmatched']),
          '- of the missing bytes, runtime modules (engine/renderers/sound; must become source): **%d**; '
          'low-priority launchers/autorun (classify only): %d'
          % (sum(r['missing'] for r in rows if r['scope'] == 'RUNTIME' and not r['module'].endswith('(NM)')),
             sum(r['missing'] for r in rows if r['scope'] == 'LOW_PRIORITY' and not r['module'].endswith('(NM)')))]
    open(os.path.join(ROOT, 'docs', 'reconstruction_debt.md'), 'w', newline='\n').write('\n'.join(L) + '\n')


if __name__ == '__main__':
    main(sys.argv[1:])
