"""Seeded-unit storage for promotions: re-derive copy-range edits from a candidate text, and audit the
stored forms for verbatim seed text.

A candidate edit to a seeded file is never stored as text: rederive() recomputes that file's ops with
scripts/materialize_seeded.py's own copy_ops/apply_ops (the logic of --create/--recreate), keeps every
other file's ops byte-for-byte, and records the SHA-256 of the *materialized* result (matched lines take
the base's exact text, so the materialization may differ from the candidate in whitespace only; promotion
builds and verifies that materialization, never the raw candidate).
"""
import json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A


def split_lines(data):
    t = data.decode('latin-1')
    parts = t.split('\n')
    out = [p + '\n' for p in parts[:-1]]
    if parts[-1]:
        out.append(parts[-1])
    return out


FORMATS = [(i, crlf, tail) for i in (0, 1, 2, None) for crlf in (False, True) for tail in (False, True)]


def json_format(raw):
    """(indent, crlf, trailing newline) that reproduces RAW from its parsed value, else None."""
    obj = json.loads(raw.decode('latin-1'))
    for f in FORMATS:
        if dump_like(obj, f) == raw:
            return f
    return None


def dump_like(obj, fmt):
    indent, crlf, tail = fmt
    t = json.dumps(obj, indent=indent)
    if tail:
        t += '\n'
    if crlf:
        t = t.replace('\n', '\r\n')
    return t.encode('latin-1')


def rederive(unit, changes, src=None):
    """New stored form of seeded UNIT with files CHANGES {fname: candidate bytes}. Returns
    (directory holding seed.json/edits.json/own, {repo-relative path: new bytes or None}, report)."""
    import materialize_seeded as ms
    src = Path(src or (A.SEEDED / unit))
    raw_meta, raw_edits = (src / 'seed.json').read_bytes(), (src / 'edits.json').read_bytes()
    fm, fe = json_format(raw_meta), json_format(raw_edits)
    if fm is None or fe is None:
        raise RuntimeError('recon/seeded/%s json files do not round-trip; refusing to re-serialize them' % unit)
    meta = json.loads(raw_meta.decode('latin-1'))
    edits = json.loads(raw_edits.decode('latin-1'))
    base_repo = A.ROOT / meta['base_repo']
    out = Path(tempfile.mkdtemp(prefix='seeded-%s-' % unit, dir=A.TMP))
    shutil.copytree(src, out / unit)
    dst = out / unit
    publish, report = {}, {}
    for fname, data in sorted(changes.items()):
        info = meta['files'].get(fname)
        if info is None:
            raise ValueError('%s is not a file of seeded unit %s (new files need materialize_seeded.py --recreate)' % (fname, unit))
        if not info['base']:
            (dst / 'own' / fname).write_bytes(data)
            info['sha256'] = A.sha(data)
            publish['recon/seeded/%s/own/%s' % (unit, fname)] = data
            report[fname] = {'kind': 'own'}
            continue
        a = ms.lines(str(base_repo / info['base']))
        if A.sha((base_repo / info['base']).read_bytes()) != info['base_sha256']:
            raise RuntimeError('seed base changed: %s' % info['base'])
        extras = {p: ms.lines(str(base_repo / p)) for p in info.get('extra_bases', {})}
        b = split_lines(data)
        ops = ms.copy_ops(a, b, extras)
        res = ms.apply_ops(a, ops, extras)
        if [ms.wsnorm(x) for x in res] != [ms.wsnorm(x) for x in b] or len(res) != len(b):
            raise RuntimeError('copy-range ops do not reproduce the candidate %s' % fname)
        used = sorted(set(op[3] for op in ops if op[0] == 'copy' and len(op) == 4))
        info['sha256'] = A.sha(''.join(res).encode('latin-1'))
        if used:
            info['extra_bases'] = {p: A.sha((base_repo / p).read_bytes()) for p in used}
        else:
            info.pop('extra_bases', None)
        edits[fname] = ops
        ours = [x for op in ops if op[0] == 'text' for x in op[1]]
        report[fname] = {'kind': 'derived', 'copied_lines': sum(op[2] - op[1] for op in ops if op[0] == 'copy'),
                         'our_lines': len(ours), 'whitespace_only_differences': ''.join(res).encode('latin-1') != data}
    new_meta, new_edits = dump_like(meta, fm), dump_like(edits, fe)
    (dst / 'seed.json').write_bytes(new_meta)
    (dst / 'edits.json').write_bytes(new_edits)
    if new_meta != raw_meta:
        publish['recon/seeded/%s/seed.json' % unit] = new_meta
    if new_edits != raw_edits:
        publish['recon/seeded/%s/edits.json' % unit] = new_edits
    return dst, publish, report


# ------------------------------------------------------------------------------------------------
# stored-form audit (scripts/seedtext_audit.py on what the repository would store)

def stored_forms(unit_dir, files, out):
    """Write the stored text of seeded FILES (our 'text' ops; own files) under OUT for the audit."""
    unit_dir, out = Path(unit_dir), Path(out)
    meta = json.loads((unit_dir / 'seed.json').read_bytes().decode('latin-1'))
    edits = json.loads((unit_dir / 'edits.json').read_bytes().decode('latin-1'))
    for f in files:
        info = meta['files'][f]
        out.mkdir(parents=True, exist_ok=True)
        if info['base']:
            text = ''.join(x for op in edits[f] if op[0] == 'text' for x in op[1])
            (out / f).write_bytes(text.encode('latin-1'))
        else:
            shutil.copyfile(unit_dir / 'own' / f, out / f)


def audit(*directories):
    """One scripts/seedtext_audit.py run over DIRECTORIES (it loads every seed tree, ~30 s) ->
    [{file relative to that directory: (verbatim, substantive, ratio)} per directory]."""
    dirs = [Path(d).resolve() for d in directories]
    outs = [{} for _ in dirs]
    present = [str(d) for d in dirs if d.exists()]
    if not present:
        return outs
    r = subprocess.run([sys.executable, str(A.SCRIPTS / 'seedtext_audit.py'), *present],
                       capture_output=True, text=True, errors='replace')
    if r.returncode:
        raise RuntimeError('seedtext_audit failed: %s' % r.stderr[-2000:])
    for line in r.stdout.splitlines():
        m = re.match(r'\s*([\d.]+)%\s+(\d+)/(\d+)\s+(\S+)', line)
        if not m:
            continue
        p = Path(os.path.join(A.ROOT, m.group(4))).resolve()
        for d, out in zip(dirs, outs):
            if p.is_relative_to(d):
                out[p.relative_to(d).as_posix()] = (int(m.group(2)), int(m.group(3)), float(m.group(1)) / 100)
    return outs


def audit_gate(before, after, threshold=0.25, limit=10):
    """Refusal reasons: a stored file may not gain verbatim seed lines unless it stays below LIMIT lines
    and below the seedtext_audit THRESHOLD ratio."""
    bad = []
    for f, (v, n, r) in after.items():
        v0 = before.get(f, (0, 0, 0))[0]
        if v > v0 and (v >= limit or r >= threshold):
            bad.append('%s: %d verbatim seed lines (was %d), %.0f %% of %d substantive lines' % (f, v, v0, 100 * r, n))
    return bad
