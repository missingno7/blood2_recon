"""Historical suite registry and read-only inputs shared by builds and the agent gate."""
import json, os, subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUITES = ('engine', 'renderer', 'drivers')

def oracle_root():
    """Ignored assets may live in the main checkout when running in a git worktree."""
    if os.environ.get('BLOOD2_ORACLE_ROOT'):
        return Path(os.environ['BLOOD2_ORACLE_ROOT']).resolve()
    if (ROOT / 'assets/b2.1').is_dir():
        return ROOT
    r = subprocess.run(['git', '-c', 'safe.directory=' + str(ROOT), '-C', str(ROOT),
                        'rev-parse', '--path-format=absolute', '--git-common-dir'], capture_output=True, text=True)
    if r.returncode == 0:
        return Path(r.stdout.strip()).parent
    raise RuntimeError('Set BLOOD2_ORACLE_ROOT to the checkout holding assets/ and build/src/.')

def input_path(path):
    p = Path(path)
    return str(p if p.is_absolute() else oracle_root() / p)

def manifest(suite, root=ROOT):
    out = {'modules': {}, 'include_dirs': [], 'libraries': {}, 'translation_units': []}
    for p in sorted((Path(root) / 'recon' / suite).glob('manifest*.json')):
        m = json.loads(p.read_text())
        for k in ('modules', 'libraries'): out[k].update(m.get(k, {}))
        for k in ('include_dirs', 'translation_units'): out[k] += m.get(k, [])
    return out

def object_name(tu):
    return tu.get('obj') or (tu.get('object') or Path(tu['source']).stem) + '.obj'


def inventory_state(row, cfg):
    """Effective attribution for native coverage. Never supplies binding names to engverify."""
    override = cfg.get('classifications', {}).get(row['rva'])
    if override is None:
        return row.get('discovered_state', row['state'])
    if override['size'] != row['size']:
        raise ValueError('Stale native classification at %s %s' % (row['module'], row['rva']))
    return override['state']


def inventory_modules(root=ROOT):
    return {m: cfg for suite in SUITES for m, cfg in manifest(suite, root)['modules'].items()}

def external_dirs(man):
    dirs = list(man.get('include_dirs', []))
    for t in man['translation_units']: dirs += t.get('include_dirs', [])
    for c in man.get('modules', {}).values(): dirs += c.get('include_dirs', [])
    for c in man.get('libraries', {}).values(): dirs += c.get('include_dirs', [])
    return sorted({d for d in dirs if not d.startswith('recon/')})

def include_path(root, path):
    p = Path(root) / path
    return str(p if p.exists() or path.startswith('recon/') else Path(input_path(path)))
