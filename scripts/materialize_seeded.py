"""Seeded reconstruction sources: descendant/sibling seed text + our back-evolution edits.

Seed text of unclear licence (e.g. LithTech Jupiter) is never stored in this repository. A seeded
unit is stored as recon/seeded/<name>/:
  seed.json    base repository (local clone path under assets/external), pinned commit, and per
               output file: base file path (or null for files that are wholly ours) + SHA-256 of the
               materialized result
  edits.json   per derived file: copy-range ops on the base and our own text (no base text stored;
               our header comments carry provenance and evidence)
  own/         files that are wholly ours (no base)
Materialized trees go to build/seeded/<name>/ (git-ignored). Any hash mismatch is an error, so a
materialized unit is exactly the verified candidate.

Usage:
  python scripts/materialize_seeded.py [NAME ...]                      materialize (default: all)
  python scripts/materialize_seeded.py --create NAME --base REPO_DIR --candidate DIR
                                       [--map FILE=BASEPATH ...]       create from a verified candidate
"""
import argparse, difflib, glob, hashlib, json, os, shutil, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SEEDED = os.path.join(ROOT, 'recon', 'seeded')
GIT_PATCH = r'C:\Program Files\Git\usr\bin\patch.exe'


def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


def git_head(repo):
    r = subprocess.run(['git', '-C', repo, 'rev-parse', 'HEAD'], capture_output=True, text=True)
    return r.stdout.strip()


def lines(path):
    """Split on \n only (str.splitlines would also split on \v, \f, \x1c...)."""
    t = open(path, encoding='latin-1', newline='').read()
    parts = t.split(chr(10))
    out = [p + chr(10) for p in parts[:-1]]
    if parts[-1]:
        out.append(parts[-1])
    return out


def udiff(a, b, fa, fb):
    """Unified diff that is valid for patch(1) also when a file lacks a final newline."""
    out = []
    for line in difflib.unified_diff(a, b, fa, fb):
        if line.startswith(('---', '+++', '@@')) or line.endswith('\n'):
            out.append(line)
        else:
            out.append(line + '\n')
            out.append('\\ No newline at end of file\n')
    return out


def find_base(repo, fname):
    hits = [p for p in glob.glob(os.path.join(repo, '**', '*'), recursive=True)
            if os.path.basename(p).lower() == fname.lower() and os.path.isfile(p)]
    return hits


def create(name, base_repo, cand, explicit):
    out = os.path.join(SEEDED, name)
    os.makedirs(os.path.join(out, 'own'), exist_ok=True)
    files, edits = {}, {}
    for f in sorted(os.listdir(cand)):
        cp = os.path.join(cand, f)
        if not os.path.isfile(cp):
            continue
        base = explicit.get(f)
        if base is None:
            hits = find_base(base_repo, f)
            # prefer the copy with the smallest diff
            best = None
            for h in hits:
                a, b = lines(h), lines(cp)
                n = sum(1 for _ in difflib.unified_diff(a, b))
                if best is None or n < best[0]:
                    best = (n, h)
            base = os.path.relpath(best[1], base_repo).replace(os.sep, '/') if best else None
        ops = None
        if base:
            bp = os.path.join(base_repo, base)
            a, b = lines(bp), lines(cp)
            # copy-range ops: ["copy", i, j] copies base lines [i, j); ["text", [...]] is our text.
            # No base text is stored (unlike a unified diff, whose context and '-' lines would carry it).
            ops = []
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
                if tag == 'equal':
                    ops.append(['copy', i1, i2])
                elif j2 > j1:
                    ops.append(['text', b[j1:j2]])
            files[f] = {'base': base, 'base_sha256': sha(bp), 'sha256': sha(cp)}
        else:
            shutil.copyfile(cp, os.path.join(out, 'own', f))
            files[f] = {'base': None, 'sha256': sha(cp)}
        if ops is not None:
            edits[f] = ops
    json.dump({'name': name, 'base_repo': os.path.relpath(base_repo, ROOT).replace(os.sep, '/'),
               'base_commit': git_head(base_repo), 'files': files}, open(os.path.join(out, 'seed.json'), 'w'), indent=1)
    json.dump(edits, open(os.path.join(out, 'edits.json'), 'w', encoding='latin-1'), indent=0)
    print('created', out, '(%d files, %d derived)' % (len(files), sum(1 for v in files.values() if v['base'])))


def materialize(name):
    src = os.path.join(SEEDED, name)
    meta = json.load(open(os.path.join(src, 'seed.json')))
    base_repo = os.path.join(ROOT, meta['base_repo'])
    head = git_head(base_repo)
    if head and head != meta['base_commit']:
        print('WARNING: %s is at %s, seed pinned to %s' % (meta['base_repo'], head, meta['base_commit']))
    dst = os.path.join(ROOT, 'build', 'seeded', name)
    if os.path.exists(dst):
        shutil.rmtree(dst)
    os.makedirs(dst)
    edits = json.load(open(os.path.join(src, 'edits.json'), encoding='latin-1'))
    for f, info in meta['files'].items():
        if not info['base']:
            shutil.copyfile(os.path.join(src, 'own', f), os.path.join(dst, f))
            continue
        bp = os.path.join(base_repo, info['base'])
        if sha(bp) != info['base_sha256']:
            raise SystemExit('base file changed: %s' % bp)
        a, out = lines(bp), []
        for op in edits[f]:
            out += a[op[1]:op[2]] if op[0] == 'copy' else op[1]
        with open(os.path.join(dst, f), 'w', encoding='latin-1', newline='') as g:
            g.writelines(out)
    bad = [f for f, info in meta['files'].items() if sha(os.path.join(dst, f)) != info['sha256']]
    if bad:
        raise SystemExit('materialized %s differs from the verified candidate: %s' % (name, bad))
    print('materialized', dst)
    return dst


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('names', nargs='*')
    ap.add_argument('--create'); ap.add_argument('--base'); ap.add_argument('--candidate')
    ap.add_argument('--map', action='append', default=[])
    a = ap.parse_args(argv)
    if a.create:
        create(a.create, os.path.abspath(a.base), os.path.abspath(a.candidate),
               dict(m.split('=', 1) for m in a.map))
        return
    for n in a.names or sorted(os.listdir(SEEDED)):
        materialize(n)


if __name__ == '__main__':
    main(sys.argv[1:])
