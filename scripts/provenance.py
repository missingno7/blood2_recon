"""Pinned source ancestry: diff FILE, or optional sanitized copy-range export DIR.

Export is a distribution preparation step, not part of compilation or promotion.
It fails if pinned bases cannot be recovered or the optional export audit fails.
"""
import argparse, difflib, hashlib, json, shutil, subprocess
from pathlib import Path
import suites, export_ranges as ranges

ROOT = suites.ROOT

def sha(data): return hashlib.sha256(data).hexdigest()

def base_bytes(info, path=None, expected=None):
    path = path or info['base_path']; expected = expected or info['base_sha256']
    repo = Path(suites.input_path(info['base_repo']))
    commit = info.get('base_commit')
    if commit:
        p = subprocess.run(['git', '-c', 'safe.directory=' + str(repo), '-C', str(repo),
                            'show', commit + ':' + path], capture_output=True)
        if p.returncode: raise RuntimeError('Pinned base unavailable: %s:%s' % (commit,path))
        data = p.stdout
    else:
        data = (repo/path).read_bytes()
    if sha(data) != expected:
        # Historical seed hashes pin worktree bytes, including Git CRLF conversion.
        local = repo/path
        if local.exists() and sha(local.read_bytes()) == expected: data = local.read_bytes()
        else: raise RuntimeError('Pinned base hash mismatch: %s' % path)
    return data

def lines(data):
    text = data.decode('latin-1'); parts = text.split('\n')
    return [p+'\n' for p in parts[:-1]] + ([parts[-1]] if parts[-1] else [])

def export(dst, index):
    dst = dst.resolve()
    if dst.exists(): raise RuntimeError('Export destination must be new: %s' % dst)
    if any(dst.is_relative_to(ROOT / path) for path in ('recon', 'assets', suites.SOURCE_DIR)):
        raise RuntimeError('Export must stay outside canonical source and oracle trees')
    for rel,info in index['files'].items():
        current=(ROOT/rel).read_bytes()
        unit=dst/rel
        unit.mkdir(parents=True)
        name=Path(rel).name
        if not info.get('base_path'):
            (unit/'own').mkdir(); (unit/'own'/name).write_bytes(current)
            edits={}; metadata={'base':None,'sha256':sha(current)}
        else:
            a=lines(base_bytes(info)); b=lines(current)
            extras={p:lines(base_bytes(info,p,h)) for p,h in info.get('extra_bases',{}).items()}
            ops=ranges.copy_ops(a,b,extras)
            reproduced=''.join(ranges.apply_ops(a,ops,extras)).encode('latin-1')
            # Alignment can change whitespace; this export is not a verified historical build.
            metadata={'base':info['base_path'],'base_sha256':info['base_sha256'],
                      'sha256':sha(reproduced),'extra_bases':info.get('extra_bases',{})}
            edits={name:ops}
        (unit/'seed.json').write_text(json.dumps({'base_repo':info.get('base_repo'),
             'base_commit':info.get('base_commit'),'files':{name:metadata}},indent=1))
        (unit/'edits.json').write_text(json.dumps(edits,indent=1))
    import seedtext_audit
    rc=seedtext_audit.audit_edits(str(dst))
    rc |= seedtext_audit.audit_plain([str(dst)])
    if rc: raise RuntimeError('Optional public-export audit failed; inspect export, do not distribute it')
    print('Export prepared; historical builds of the export require independent verification:', dst)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    sub=ap.add_subparsers(dest='command',required=True)
    sub.add_parser('diff').add_argument('file',type=Path)
    sub.add_parser('export').add_argument('directory',type=Path)
    a=ap.parse_args(); index=json.loads((ROOT/'recon/provenance.json').read_text())
    if a.command=='export': export(a.directory,index); return
    rel=suites.migrated_path(a.file.resolve().relative_to(ROOT).as_posix(), ROOT)
    p=ROOT/rel; info=index['files'][rel]
    print(json.dumps(info,indent=1))
    if not info.get('base_path'):
        print('No pinned seed base; consult the retained source header and evidence reference.'); return
    for line in difflib.unified_diff(lines(base_bytes(info)), lines(p.read_bytes()),
                                    info['base_path']+' @ '+str(info.get('base_commit')),rel):
        print(line,end='')

if __name__=='__main__': main()
