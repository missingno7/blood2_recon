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
import argparse, contextlib, difflib, filecmp, glob, os, shutil, subprocess, sys
from pathlib import Path

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
PRISTINE = os.path.join(ROOT, 'assets', 'blood2src')
PATCHES = os.path.join(ROOT, 'recon', 'patches')
GIT_PATCH = r'C:\Program Files\Git\usr\bin\patch.exe'


def series_files(series, upto=None):
    from agent import agentlib
    agentlib.ensure_consistent()
    fs = sorted(glob.glob(os.path.join(PATCHES, series, '*.patch')))
    if upto:
        fs = [f for f in fs if os.path.basename(f)[:4] <= upto]
    return fs


def apply_patch(patch, dst, quiet=False, backend='patch', strict=False):
    if backend == 'git':
        # Diagnostics only. Suppress checkout config and index discovery in the
        # materialized tree, and let git apply enforce its normal path checks.
        env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
        env.update(GIT_CEILING_DIRECTORIES=str(Path(dst).resolve().parent),
                   GIT_CONFIG_NOSYSTEM='1', GIT_CONFIG_GLOBAL=os.devnull)
        return subprocess.run(['git', '-c', 'core.autocrlf=false', 'apply', '--whitespace=nowarn',
                               os.path.abspath(patch)], cwd=dst, env=env, capture_output=True, text=True)
    options = ['--batch', '--forward', '--fuzz=0', '--no-backup-if-mismatch'] if strict else []
    return subprocess.run([GIT_PATCH, '-p1', '--binary', *options] + (['-s'] if quiet else []) +
                          ['-d', dst, '-i', os.path.abspath(patch)], capture_output=True, text=True)


def make(series, upto=None, dst=None, before=None, pristine=None, backend='patch', patches=None):
    dst = dst or os.path.join(ROOT, 'build', 'src', series)
    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(pristine or PRISTINE, dst)
    for p in series_files(series, upto) if patches is None else patches:
        if before and os.path.basename(p) >= before:
            continue
        r = apply_patch(p, dst, quiet=True, backend=backend)
        if r.returncode:
            raise SystemExit('patch failed: %s\n%s%s' % (p, r.stdout, r.stderr))
    return dst


@contextlib.contextmanager
def isolated_temp(temp):
    saved = {k: os.environ.get(k) for k in ('TEMP', 'TMP', 'PYTHONDONTWRITEBYTECODE')}
    os.environ.update(TEMP=str(temp), TMP=str(temp), PYTHONDONTWRITEBYTECODE='1')
    try:
        yield
    finally:
        for key, value in saved.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value


@contextlib.contextmanager
def private_output(directory, out, filename, local_temp=True):
    """Reserve new diagnostic storage and, by default, keep tool temp files inside it."""
    import suites

    if directory is None:
        yield None, out
        return
    requested = Path(os.path.abspath(directory))
    lane = requested.resolve()
    root = Path(ROOT).resolve()
    oracle = suites.oracle_root().resolve()
    if (lane != requested or root.is_relative_to(lane) or
        any(lane.is_relative_to(root / d) for d in ('assets', 'oracle', 'recon', 'analysis', 'scripts', '.git')) or
        (oracle != root and lane.is_relative_to(oracle))):
        raise ValueError('Private output directory must be outside canonical inputs: %s' % requested)
    report = Path(out).resolve() if out else lane / filename
    if not report.is_relative_to(lane) or report == lane:
        raise ValueError('The report must be a file inside the private output directory')
    lane.mkdir(parents=True, exist_ok=False)
    if local_temp:
        temp = lane / 'temp'
        temp.mkdir()
        with isolated_temp(temp):
            yield lane, str(report)
    else:
        yield lane, str(report)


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
        from agent import agentlib
        with agentlib.exclusive(agentlib.LOCK):
            agentlib.ensure_consistent()
            if agentlib.RECOVERY_LOCK.exists():
                raise RuntimeError('Publication recovery is in progress')
            diff(a.series, a.name, a.files)


if __name__ == '__main__':
    main(sys.argv[1:])
