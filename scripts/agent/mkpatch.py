"""Turn candidate files into a hash-checked edit patch for search.py / promote.py `--patch`.

  python scripts/agent/mkpatch.py OUT.json --worktree DIR [--paths recon/...]   files that differ between a worktree and
                                                                                this checkout (reconstructed trees only)
  python scripts/agent/mkpatch.py OUT.json --file REL=CANDIDATE [--file ...]    explicit pairs
  python scripts/agent/mkpatch.py OUT.json --noop REL                           a no-op edit of a claimed text

Each changed file becomes one edit: old = the canonical text (its base_sha256 pins it), new = the candidate text, both
byte-exact (line endings kept). Files absent here become `create` edits (headers only; the gate requires that some
manifest TU includes them). Files deleted in the worktree are reported and not supported (the gate has no delete).
--noop REL adds a hash-checked edit that replaces one line of REL by itself: the candidate of a locate-only manifest
delta over several TUs (`--tu A,B --patch`), which changes no text; the gate drops it.
"""
import argparse, json, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import agentlib as A


def noop_edit(rel):
    """The hash-checked edit that replaces the first line of REL occurring exactly once by itself."""
    data = (A.ROOT / rel).read_bytes()
    text = data.decode('latin-1')
    line = next((l for l in text.splitlines(True) if l.strip() and text.count(l) == 1), None)
    if line is None:
        sys.exit('no line of %s occurs exactly once' % rel)
    return {'file': rel, 'base_sha256': A.sha(data), 'old': line, 'new': line}


def edits_for(pairs):
    out = []
    for rel, new in pairs:
        cur = A.ROOT / rel
        if cur.exists():
            old = cur.read_bytes()
            if old == new:
                continue
            out.append({'file': rel, 'base_sha256': A.sha(old), 'old': old.decode('latin-1'), 'new': new.decode('latin-1')})
        else:
            out.append({'file': rel, 'create': True, 'old': '', 'new': new.decode('latin-1')})
    return out


def worktree_pairs(wt, paths):
    wt = Path(wt).resolve()
    names = subprocess.run(['git', '-C', str(wt), 'ls-files', '--cached', '--others', '--exclude-standard', '--', *paths],
                           capture_output=True, text=True, check=True).stdout.split()
    pairs, deleted = [], []
    for rel in names:
        if not rel.startswith(A.SOURCE_TREES):
            continue
        src = wt / rel
        if src.is_file():
            new = src.read_bytes()
            if not (A.ROOT / rel).exists() or (A.ROOT / rel).read_bytes() != new:
                pairs.append((rel, new))
    here = subprocess.run(['git', '-C', str(A.ROOT), 'ls-files', '--', *paths], capture_output=True, text=True,
                          check=True).stdout.split()
    deleted = [r for r in here if r.startswith(A.SOURCE_TREES) and not (wt / r).exists()]
    return pairs, deleted


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('out')
    ap.add_argument('--worktree')
    ap.add_argument('--paths', nargs='*', default=['recon'])
    ap.add_argument('--file', action='append', default=[], metavar='REL=CANDIDATE')
    ap.add_argument('--noop', action='append', default=[], metavar='REL', help='a hash-checked no-op edit of REL (a locate-only '
                    'manifest delta over several TUs needs a non-empty --patch)')
    a = ap.parse_args(argv)
    pairs, deleted = [], []
    if a.worktree:
        pairs, deleted = worktree_pairs(a.worktree, a.paths)
    for spec in a.file:
        rel, cand = spec.split('=', 1)
        pairs.append((rel.replace('\\', '/'), Path(cand).read_bytes()))
    edits = edits_for(pairs) + [noop_edit(rel.replace('\\', '/')) for rel in a.noop]
    if not edits:
        sys.exit('no changed files')
    A.write_json(Path(a.out), {'edits': edits})
    for e in edits:
        print('%-7s %s' % ('create' if e.get('create') else 'edit', e['file']))
    if deleted:
        print('NOT INCLUDED (deleted in the worktree; the gate has no delete): ' + ', '.join(deleted))


if __name__ == '__main__':
    main(sys.argv[1:])
