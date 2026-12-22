"""Historical suite registry and read-only inputs shared by builds and the agent gate."""
import csv, json, os, subprocess
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUITES = ('engine', 'renderer', 'drivers')
LEGACY_SOURCE_DIRS = ('recon/engine', 'recon/renderer', 'recon/drivers', 'recon/libs', 'recon/ltguimgr')
SOURCE_DIR = 'src'
MANIFEST_DIR = 'recon/manifests'
CORRECTION_DIR = 'recon/corrections'
PATH_MIGRATIONS = 'recon/path_migrations.tsv'
LEGACY_BARELIST_SOURCE = 'recon/libs/barelist/BareList.cpp'
LEGACY_BARELIST_HEADER = 'recon/libs/misc/common/BareList.h'
LEGACY_LTGUI_DIR = 'recon/ltguimgr'
LEGACY_RENDERER_ABI = 'recon/renderer/include/lt1_port_abi.h'
LEGACY_COMPONENT_MANIFESTS = {
    'de_msg': 'recon/engine/resources/DE_Msg/manifest.json',
    'server_resources': 'recon/engine/resources/Server/manifest.json',
    'barelist': 'recon/libs/barelist/manifest.json',
}


def new_manifest_path(name, root=ROOT):
    return Path(root) / MANIFEST_DIR / (name + '.json')


def manifest_paths(suite, root=ROOT):
    canonical = new_manifest_path(suite, root)
    if (Path(root) / MANIFEST_DIR).is_dir():
        return [canonical]
    return sorted((Path(root) / 'recon' / suite).glob('manifest*.json'))


def manifest_path(name, root=ROOT):
    canonical = new_manifest_path(name, root)
    if (Path(root) / MANIFEST_DIR).is_dir():
        return canonical
    legacy = LEGACY_COMPONENT_MANIFESTS.get(name, 'recon/' + name + '/manifest.json')
    return Path(root) / legacy


def migrated_path(path, root=ROOT):
    """Resolve a historical repository path in the current tree."""
    table = Path(root) / PATH_MIGRATIONS
    if not table.is_file():
        return path
    return _path_migrations(table, table.stat().st_mtime_ns).get(path.replace('\\', '/').casefold(), path)


@lru_cache(maxsize=8)
def _path_migrations(table, mtime):
    with table.open(encoding='utf-8', newline='') as stream:
        return {r['old'].casefold(): r['new'] for r in csv.DictReader(stream, delimiter='\t')}


def local_include(path):
    return path == SOURCE_DIR or path.startswith(('recon/', SOURCE_DIR + '/'))


def source_prefixes(root=ROOT):
    if (Path(root) / PATH_MIGRATIONS).is_file():
        return (SOURCE_DIR + '/',)
    return tuple(path + '/' for path in LEGACY_SOURCE_DIRS[:-1])


def correction_path(suite, name, root=ROOT):
    if (Path(root) / MANIFEST_DIR).is_dir():
        return (Path(CORRECTION_DIR) / suite / name).as_posix()
    return (Path('recon') / suite / 'corrections' / name).as_posix()


def source_component(name, root=ROOT):
    """Source directory of a component whose files remain colocated."""
    manifest = LEGACY_COMPONENT_MANIFESTS.get(name)
    legacy = (Path(manifest).parent.as_posix() if manifest else LEGACY_LTGUI_DIR)
    representative = {
        'ltguimgr': 'LTGUIMgr.cpp', 'barelist': 'BareList.cpp',
        'server_resources': 'server.rc', 'de_msg': 'Init.cpp',
    }[name]
    return Path(migrated_path(legacy + '/' + representative, root)).parent.as_posix()


def migrated_directories(directory, root=ROOT):
    """Directories that now contain files from a historical source subtree."""
    table = Path(root) / PATH_MIGRATIONS
    if not table.is_file():
        return (directory,)
    prefix = directory.casefold().rstrip('/') + '/'
    paths = _path_migrations(table, table.stat().st_mtime_ns)
    return tuple(sorted({Path(after).parent.as_posix() for before, after in paths.items()
                         if before.startswith(prefix) and after.startswith(SOURCE_DIR + '/')}))


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description='Locate canonical inputs for the build tools')
    parser.add_argument('--renderer-abi-includes', action='store_true', required=True)
    parser.parse_args()
    print(Path(migrated_path(LEGACY_RENDERER_ABI)).parent)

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
    for p in manifest_paths(suite, root):
        m = json.loads(p.read_text())
        for k in ('modules', 'libraries'): out[k].update(m.get(k, {}))
        for k in ('include_dirs', 'translation_units'): out[k] += m.get(k, [])
    return out

def fresh_pch(flags, obj):
    # VC5 reusing a previous automatic PCH can change inline emission order.
    # Give each compilation its own cache beside its object, as in build_all.
    if '/YX' in flags:
        pch = Path(obj).resolve().with_suffix('.pch')
        pch.unlink(missing_ok=True)
        return ['/Fp' + str(pch)]
    return []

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
    return sorted({d for d in dirs if not local_include(d)})

def relative_include(root, path, source):
    """The include directory as the Intel compiler gets it: from the folder of SOURCE up to the root and down again. Its code
    depends on the length of these paths (r_DrawBSP changed when the root had 33 to 37 characters), so an absolute path would make
    the result depend on where the repository lies."""
    full = include_path(root, path)
    if os.path.normcase(os.path.abspath(full)) != os.path.normcase(os.path.abspath(os.path.join(root, path))):
        return full
    return os.path.join(os.path.relpath(root, os.path.dirname(os.path.join(root, source))), os.path.normpath(path))


def relative_object(obj, source_dir):
    """The object as the Intel compiler gets it, for the same reason; absolute only when it lies on another drive."""
    try:
        return os.path.relpath(obj, source_dir)
    except ValueError:
        return str(obj)


def include_path(root, path):
    p = Path(root) / path
    return str(p if p.exists() or local_include(path) else Path(input_path(path)))
