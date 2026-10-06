"""Materialize a reconstruction source tree: pristine released source + ordered patch series.

The released Blood II source may not be redistributed (EULA section 8b), so the repository stores
only our changes, as unified diffs in recon/patches/<series>/NNNN-*.patch, each with a header that
records the evidence for the change. Trees are materialized under build/src/<series>/ (git-ignored).

Usage:
  python scripts/mktree.py make [--series NAME] [--upto NNNN]   # -> build/src/NAME
  python scripts/mktree.py diff --series NAME --name 0001-short-title FILE [FILE...]
       # writes recon/patches/NAME/<name>.patch from the edited files in build/src/NAME
       # (relative to the tree root) against the tree state *before* this patch.
"""
import argparse, difflib, filecmp, glob, os, shutil, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
PRISTINE = os.path.join(ROOT, 'assets', 'blood2src')
PATCHES = os.path.join(ROOT, 'recon', 'patches')
GIT_PATCH = r'C:\Program Files\Git\usr\bin\patch.exe'


def series_files(series, upto=None):
    fs = sorted(glob.glob(os.path.join(PATCHES, series, '*.patch')))
    if upto:
        fs = [f for f in fs if os.path.basename(f)[:4] <= upto]
    return fs


def make(series, upto=None, dst=None, before=None):
    dst = dst or os.path.join(ROOT, 'build', 'src', series)
    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(PRISTINE, dst)
    for p in series_files(series, upto):
        if before and os.path.basename(p) >= before:
            continue
        r = subprocess.run([GIT_PATCH, '-p1', '--binary', '-s', '-d', dst, '-i', p], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit('patch failed: %s\n%s%s' % (p, r.stdout, r.stderr))
    return dst


def diff(series, name, files):
    work = os.path.join(ROOT, 'build', 'src', series)
    base = make(series, dst=os.path.join(ROOT, 'build', 'src', '_base_' + series), before=name + '.patch')
    out = []
    for f in files:
        rel = f.replace('\\', '/')
        a = open(os.path.join(base, rel), encoding='latin-1', newline='').read().splitlines(True) if os.path.exists(os.path.join(base, rel)) else []
        b = open(os.path.join(work, rel), encoding='latin-1', newline='').read().splitlines(True)
        out += difflib.unified_diff(a, b, 'a/' + rel, 'b/' + rel)
    os.makedirs(os.path.join(PATCHES, series), exist_ok=True)
    path = os.path.join(PATCHES, series, name + '.patch')
    hdr = ''
    if os.path.exists(path):   # keep an existing evidence header
        old = open(path, encoding='latin-1', newline='').read()
        hdr = old[:old.find('--- a/')] if '--- a/' in old else ''
    with open(path, 'w', encoding='latin-1', newline='') as g:
        g.write(hdr or 'Evidence: <fill in>\n\n')
        g.writelines(out)
    shutil.rmtree(base)
    print('wrote', path)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['make', 'diff'])
    ap.add_argument('--series', default='b2_21')
    ap.add_argument('--upto')
    ap.add_argument('--name')
    ap.add_argument('files', nargs='*')
    a = ap.parse_intermixed_args(argv)
    if a.cmd == 'make':
        print(make(a.series, a.upto))
    else:
        diff(a.series, a.name, a.files)


if __name__ == '__main__':
    main(sys.argv[1:])
