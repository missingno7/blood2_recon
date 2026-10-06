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
                                       [--map FILE=BASEPATH ...] [--own FILE ...]
                                                                       create from a verified candidate
  python scripts/materialize_seeded.py --recreate NAME --candidate DIR [--base REPO_DIR]
                                       [--map FILE=BASEPATH ...] [--own FILE ...]
                                       rewrite an existing unit from a candidate directory (all files of
                                       the unit; keeps the name, the base repository and every file's
                                       base unless overridden; new files are matched by name in the base
                                       repository unless --map/--own say otherwise)
  --extra FILE=BASEPATH (create/recreate, repeatable): a further file of the same base repository that
                                       FILE copies lines from (seed code kept in another file);
                                       recorded per file as 'extra_bases' (path -> SHA-256)
One base repository per unit: files derived from different seed repositories go into separate units.
Ops: ["copy", i, j] base lines [i, j); ["copy", i, j, PATH] lines of the extra base PATH; ["text", [..]]
our text. Copies need not be monotonic (reordered seed code is copied, not stored).

Alignment: candidate lines are matched to base lines modulo whitespace (runs collapsed, ends
stripped), and matched lines are materialized as the *base's* exact text (indentation, line endings).
This keeps seed text out of our 'text' ops when the candidate was re-typed or re-indented; the
materialized file may therefore differ from the candidate in whitespace only. The SHA-256 recorded
is that of the materialized file; verify that its object code is unchanged (scripts/build_engine.py).
--create/--recreate report, per derived file, our text lines that still occur verbatim in the base
(out-of-order seed lines; keep these few).
"""
import argparse, difflib, glob, hashlib, json, os, re, shutil, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SEEDED = os.path.join(ROOT, 'recon', 'seeded')
GIT_PATCH = r'C:\Program Files\Git\usr\bin\patch.exe'


def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


def git_head(repo):
    """HEAD of the base repository, or None when the directory is not itself a git clone (a plain copy
    inside another work tree must not be pinned to that tree's HEAD; base_sha256 pins the files)."""
    r = subprocess.run(['git', '-C', repo, 'rev-parse', '--show-toplevel'], capture_output=True, text=True)
    top = r.stdout.strip()
    if r.returncode or os.path.normcase(os.path.abspath(top)) != os.path.normcase(os.path.abspath(repo)):
        return None
    r = subprocess.run(['git', '-C', repo, 'rev-parse', 'HEAD'], capture_output=True, text=True)
    return r.stdout.strip() or None


def wsnorm(l):
    return re.sub(r'\s+', ' ', l.strip())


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


def substantive(l):
    s = wsnorm(l)
    return len(s) >= 25 and not s.startswith(('//', '/*', '*'))


def copy_ops(a, b, extras=None):
    """Copy-range ops building b from base a: ["copy", i, j] copies base lines [i, j); ["copy", i, j, P]
    copies lines of the extra base file P (same base repository); ["text", [...]] is our text. Lines are
    matched modulo whitespace; matched lines take the base's exact text. No base text is stored (unlike
    a unified diff, whose context and '-' lines would carry it). A first, monotonic pass aligns b with a;
    a second pass replaces runs of our text that occur elsewhere in a (reordered code) or in an extra
    base by copies, so that our text holds only our own lines."""
    extras = extras or {}
    na, nb = [wsnorm(x) for x in a], [wsnorm(x) for x in b]
    ops = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, na, nb, autojunk=False).get_opcodes():
        if tag == 'equal':
            ops.append(['copy', i1, i2, j1])
        elif j2 > j1:
            ops.append(['text', j1, j2])
    # second pass over our text: longest runs found anywhere in the base or an extra base
    srcs = [(None, a)] + sorted(extras.items())
    where = {}
    for key, src in srcs:
        for i, x in enumerate(src):
            n = wsnorm(x)
            if n:
                where.setdefault(n, []).append((key, i))
    srcmap = dict(srcs)
    refined = []
    for op in ops:
        if op[0] == 'copy':
            refined.append(op)
            continue
        k, end, pend = op[1], op[2], op[1]
        while k < end:
            best = None
            for key, i in where.get(nb[k], ()):
                src = srcmap[key]
                r = 0
                while k + r < end and i + r < len(src) and wsnorm(src[i + r]) == nb[k + r]:
                    r += 1
                if best is None or r > best[2]:
                    best = (key, i, r)
            if best and any(substantive(x) for x in b[k:k + best[2]]):
                if pend < k:
                    refined.append(['text', pend, k])
                refined.append(['copyx', best[0], best[1], best[1] + best[2], k])
                k += best[2]
                pend = k
            else:
                k += 1
        if pend < end:
            refined.append(['text', pend, end])
    out = []
    for op in refined:
        if op[0] == 'text':
            t = list(b[op[1]:op[2]])
            if out and out[-1][0] == 'text':
                out[-1][1] += t
            else:
                out.append(['text', t])
            continue
        if op[0] == 'copy':
            key, i1, i2, j = None, op[1], op[2], op[3]
        else:
            key, i1, i2, j = op[1], op[2], op[3], op[4]
        src = srcmap[key]
        jend = j + (i2 - i1)
        # a base line without a final newline can only end the file
        tail = None
        if not src[i2 - 1].endswith('\n') and jend < len(b):
            x = b[jend - 1]
            tail = x if x.endswith('\n') else x + '\n'
            i2 -= 1
        if i2 > i1:
            out.append(['copy', i1, i2] + ([key] if key else []))
        if tail is not None:
            if out and out[-1][0] == 'text':
                out[-1][1].append(tail)
            else:
                out.append(['text', [tail]])
    return out


def apply_ops(a, ops, extras=None):
    out = []
    for op in ops:
        if op[0] == 'copy':
            src = a if len(op) == 3 else extras[op[3]]
            out += src[op[1]:op[2]]
        else:
            out += op[1]
    return out


def create(name, base_repo, cand, explicit, own=(), extra=None):
    """extra: {file: [base paths]} -- further files of the base repository that a derived file copies
    lines from (code the seed keeps in another file)."""
    extra = extra or {}
    out = os.path.join(SEEDED, name)
    os.makedirs(os.path.join(out, 'own'), exist_ok=True)
    files, edits = {}, {}
    for f in sorted(os.listdir(cand)):
        cp = os.path.join(cand, f)
        if not os.path.isfile(cp):
            continue
        base = explicit.get(f)
        if base is None and f not in own:
            hits = find_base(base_repo, f)
            # prefer the copy with the smallest diff
            best = None
            for h in hits:
                a, b = lines(h), lines(cp)
                n = sum(1 for _ in difflib.unified_diff(a, b))
                if best is None or n < best[0]:
                    best = (n, h)
            base = os.path.relpath(best[1], base_repo).replace(os.sep, '/') if best else None
        if base:
            bp = os.path.join(base_repo, base)
            a, b = lines(bp), lines(cp)
            ex = {p: lines(os.path.join(base_repo, p)) for p in extra.get(f, [])}
            ops = copy_ops(a, b, ex)
            used = sorted(set(op[3] for op in ops if op[0] == 'copy' and len(op) == 4))
            res = apply_ops(a, ops, ex)
            if [wsnorm(x) for x in res] != [wsnorm(x) for x in b] or len(res) != len(b):
                raise SystemExit('internal error: %s does not reproduce the candidate' % f)
            files[f] = {'base': base, 'base_sha256': sha(bp),
                        'sha256': hashlib.sha256(''.join(res).encode('latin-1')).hexdigest()}
            if used:
                files[f]['extra_bases'] = {p: sha(os.path.join(base_repo, p)) for p in used}
            edits[f] = ops
            # our text that still occurs verbatim in the base(s): report (should be none)
            baseset = set(wsnorm(x) for s in [a] + list(ex.values()) for x in s if substantive(x))
            ours = [x for op in ops if op[0] == 'text' for x in op[1]]
            verb = [x for x in ours if wsnorm(x) in baseset]
            ncopy = sum(op[2] - op[1] for op in ops if op[0] == 'copy')
            print('  %-24s <- %s%s: %d lines copied, %d ours%s' % (f, base, (' + ' + ', '.join(used)) if used else '',
                  ncopy, len(ours), (', %d of ours verbatim in base' % len(verb)) if verb else ''))
            for x in verb:
                print('        verbatim:', x.strip()[:100])
            if b != res:
                print('        (materialized text differs from the candidate in whitespace only)')
        else:
            shutil.copyfile(cp, os.path.join(out, 'own', f))
            files[f] = {'base': None, 'sha256': sha(cp)}
            print('  %-24s own' % f)
    json.dump({'name': name, 'base_repo': os.path.relpath(base_repo, ROOT).replace(os.sep, '/'),
               'base_commit': git_head(base_repo), 'files': files}, open(os.path.join(out, 'seed.json'), 'w'), indent=1)
    json.dump(edits, open(os.path.join(out, 'edits.json'), 'w', encoding='latin-1'), indent=0)
    print('created', out, '(%d files, %d derived)' % (len(files), sum(1 for v in files.values() if v['base'])))


def recreate(name, cand, base_repo, explicit, own, extra=None):
    """Rewrite unit NAME from a candidate directory holding all of its files."""
    src = os.path.join(SEEDED, name)
    meta = json.load(open(os.path.join(src, 'seed.json')))
    if base_repo is None:
        base_repo = os.path.join(ROOT, meta['base_repo'])
    elif os.path.normcase(os.path.abspath(base_repo)) != os.path.normcase(os.path.join(ROOT, meta['base_repo'])):
        print('note: %s changes base repository %s -> %s' % (name, meta['base_repo'], base_repo))
        meta['files'] = {}
    keep = {f: i['base'] for f, i in meta['files'].items()}
    ext = {f: sorted(i.get('extra_bases', {})) for f, i in meta['files'].items() if i.get('extra_bases')}
    for f, ps in (extra or {}).items():
        ext[f] = sorted(set(ext.get(f, [])) | set(ps))
    mapping = {f: b for f, b in keep.items() if b and f not in own}
    mapping.update(explicit)
    own = set(own) | {f for f, b in keep.items() if not b and f not in explicit}
    gone = sorted(set(keep) - set(os.listdir(cand)))
    if gone:
        print('note: dropped from %s: %s' % (name, gone))
    shutil.rmtree(src)
    create(name, base_repo, cand, mapping, own, ext)


def materialize(name):
    src = os.path.join(SEEDED, name)
    meta = json.load(open(os.path.join(src, 'seed.json')))
    base_repo = os.path.join(ROOT, meta['base_repo'])
    head = git_head(base_repo)
    if head and meta['base_commit'] and head != meta['base_commit']:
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
        ex = {}
        for ep_rel, h in info.get('extra_bases', {}).items():
            ep = os.path.join(base_repo, ep_rel)
            if sha(ep) != h:
                raise SystemExit('base file changed: %s' % ep)
            ex[ep_rel] = lines(ep)
        out = apply_ops(lines(bp), edits[f], ex)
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
    ap.add_argument('--create'); ap.add_argument('--recreate'); ap.add_argument('--base'); ap.add_argument('--candidate')
    ap.add_argument('--map', action='append', default=[])
    ap.add_argument('--own', action='append', default=[])
    ap.add_argument('--extra', action='append', default=[], help='FILE=BASEPATH: a further base file FILE copies from')
    a = ap.parse_args(argv)
    extra = {}
    for m in a.extra:
        f, ep = m.split('=', 1)
        extra.setdefault(f, []).append(ep)
    if a.create:
        create(a.create, os.path.abspath(a.base), os.path.abspath(a.candidate),
               dict(m.split('=', 1) for m in a.map), set(a.own), extra)
        materialize(a.create)
        return
    if a.recreate:
        recreate(a.recreate, os.path.abspath(a.candidate), os.path.abspath(a.base) if a.base else None,
                 dict(m.split('=', 1) for m in a.map), set(a.own), extra)
        materialize(a.recreate)
        return
    for n in a.names or sorted(os.listdir(SEEDED)):
        materialize(n)


if __name__ == '__main__':
    main(sys.argv[1:])
