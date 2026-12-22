"""Assemble the directory layout that Monolith's game project files expect.

The game source is src/game. Its projects also use the engine's public headers and the shared library
headers through ..\\AppHeaders and ..\\Misc, which live once, under src/engine/public and src/libraries.
This script copies all of them into build/src/game (git-ignored) in the released layout. StdLith.lib and
GameSpyMgr.lib are the prebuilt files of Monolith's source release. The builds make BareList.lib and
LTGUIMgr.lib from source; the released copies are added only when assets/blood2src has them.

Usage:
  python scripts/mktree.py [--out DIR]
"""
import argparse, contextlib, os, shutil, subprocess, sys
from pathlib import Path

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
GIT_PATCH = r'C:\Program Files\Git\usr\bin\patch.exe'
GAME = 'src/game'
HEADERS = {'AppHeaders': ('src/engine/public',),
           'Misc': ('src/libraries/stdlith', 'src/libraries/stdlith/game', 'src/libraries/barelist',
                    'src/libraries/gamespy', 'src/libraries/ltguimgr/include')}
LIBRARIES = ('BareList.lib', 'GameSpyMgr.lib', 'LTGUIMgr.lib', 'StdLith.lib')
PREBUILT = {'GameSpyMgr.lib': 'src/libraries/gamespy', 'StdLith.lib': 'src/libraries/stdlith'}
RELEASED = 'assets/blood2src'


def shared_headers(root=ROOT):
    """{tree path: repository path} of the headers that the game shares with the engine and libraries."""
    out = {}
    for folder, sources in HEADERS.items():
        for source in sources:
            for p in sorted((Path(root) / source).glob('*.h')):
                rel = folder + '/' + p.name
                if rel.casefold() in (k.casefold() for k in out):
                    raise ValueError('Two shared headers have the same name in the game tree: ' + rel)
                out[rel] = source + '/' + p.name
    return out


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


def library_inputs(root, released=None):
    import suites

    if released is None:
        try:
            released = suites.input_path(RELEASED)
        except RuntimeError:                    # no original files on this computer
            released = Path(ROOT) / RELEASED
    released = Path(released)
    for name in LIBRARIES:
        source = Path(root) / PREBUILT.get(name, 'src/libraries') / name
        if not source.is_file():
            source = released / 'Misc' / name
        if source.is_file():
            yield 'Misc/' + name, source
        elif name in PREBUILT:
            raise FileNotFoundError(source)


def make(dst=None, root=ROOT, released=None):
    """Assemble the tree from the sources under root. released: the released package that holds the libraries."""
    dst = str(dst or os.path.join(ROOT, 'build', 'src', 'game'))
    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(Path(root) / GAME, dst)
    for rel, source in shared_headers(root).items():
        target = Path(dst) / rel
        if target.exists():
            raise ValueError('A game file hides the shared header ' + source)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(Path(root) / source, target)
    (Path(dst) / 'Misc').mkdir(exist_ok=True)
    for rel, source in library_inputs(root, released):
        shutil.copyfile(source, Path(dst) / rel)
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


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out')
    print(make(ap.parse_args(argv).out))


if __name__ == '__main__':
    main(sys.argv[1:])
