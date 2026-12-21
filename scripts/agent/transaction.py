"""Journaled ordinary-source and ledger publication; fail-closed readers and concurrent-edit-safe recovery."""
import base64, ctypes, json, os, re
from pathlib import Path

import agentlib as A

ALLOWED_PREFIXES = tuple(p + '/' for p in A.suites.LEGACY_SOURCE_DIRS[:-1]) + (
    A.suites.SOURCE_DIR + '/', A.suites.MANIFEST_DIR + '/', A.suites.CORRECTION_DIR + '/')
ALLOWED_FILES = ('analysis/engine_recon_status.json',
                 'analysis/renderer_recon_status.json', 'analysis/drivers_recon_status.json',
                 'analysis/match_status.json')
GAME_PATCH_NAME = r'[0-9]{4}-[a-zA-Z0-9][a-zA-Z0-9_-]*\.patch'


def safe(root, rel, migration=False):
    rel = Path(rel)
    p = (Path(root) / rel).resolve()
    if not p.is_relative_to(Path(root).resolve()) or '..' in rel.parts:
        raise ValueError('Unsafe journal path: %s' % rel)
    r = rel.as_posix()
    state_file = r.startswith('recon/state/') and rel.parent.as_posix() == 'recon/state' and rel.suffix == '.tsv'
    game_patch = re.fullmatch(r'recon/patches/[a-zA-Z0-9_-]+/' + GAME_PATCH_NAME, r)
    tree_change = migration and (
        r.startswith(A.suites.LEGACY_SOURCE_DIRS[-1] + '/')
        or r in ('.gitattributes', 'recon/provenance.json', A.suites.PATH_MIGRATIONS)
        or re.fullmatch(r'recon/results/tree-migration-[a-f0-9]{64}\.json', r))
    if not (r.startswith(ALLOWED_PREFIXES) or r in ALLOWED_FILES or state_file or game_patch or tree_change):
        raise ValueError('Path outside the publishable set: %s' % r)
    if (migration or game_patch or r == 'analysis/match_status.json') and (Path(root).resolve() / rel) != p:
        raise ValueError('Redirected game publication path: %s' % r)
    return p


def _b(data):
    return None if data is None else base64.b64encode(data).decode()


def _u(text):
    return None if text is None else base64.b64decode(text)


def _read(p):
    return p.read_bytes() if p.exists() else None


def _write(p, data):
    if data is None:
        p.unlink(missing_ok=True)
    else:
        A.atomic_bytes(p, data)


running = A.running                                                 # one liveness check (agentlib)


def rollback(root, journal):
    data = json.loads(Path(journal).read_text())
    changes = []
    for row in data['files']:
        p = safe(root, row['path'], migration=data.get('migration') is True)
        old, new, cur = _u(row['before']), _u(row['after']), _read(p)
        if cur != old and cur != new:
            raise RuntimeError('Concurrent edit preserved; journal recovery needs manual resolution: %s' % p)
        changes.append((p, old))
    for p, old in changes:
        _write(p, old)
    Path(journal).unlink()


def publish(changes, root=None, journal=None, failpoint=None, *, migration=False):
    """changes: [(relpath, expected_before_bytes | None for absent, new_bytes | None to delete)]."""
    root = Path(root or A.ROOT).resolve()
    journal = Path(journal or A.JOURNAL)
    if journal.exists():
        raise RuntimeError('Pending publication journal: %s' % journal)
    rows, files = [], []
    for rel, before, after in changes:
        p = safe(root, rel, migration=migration)
        if _read(p) != before:
            raise RuntimeError('Canonical file changed before commit: %s' % rel)
        files.append((p, before, after))
        rows.append({'path': Path(rel).as_posix(), 'before': _b(before), 'after': _b(after)})
    record = {'pid': os.getpid(), 'files': rows}
    if migration:
        record['migration'] = True
    A.atomic_bytes(journal, json.dumps(record).encode())
    try:
        for p, before, after in files:
            if _read(p) != before:
                raise RuntimeError('Canonical file changed during commit: %s' % p)
            if before is None and after is not None and (migration or p.relative_to(root).parts[:2] == ('recon', 'patches')):
                A.atomic_bytes(p, after, exclusive=True)
            else:
                _write(p, after)
            if failpoint:
                failpoint(p.relative_to(root).as_posix())
        if any(_read(p) != after for p, _, after in files):
            raise RuntimeError('Published files changed before the commit completed')
        journal.unlink()
    except BaseException:
        rollback(root, journal)
        raise


def recover(root=None, journal=None, lock=None, recovery_lock=None):
    root = Path(root or A.ROOT)
    journal, lock = Path(journal or A.JOURNAL), Path(lock or A.LOCK)
    recovery_lock = Path(recovery_lock or A.RECOVERY_LOCK)

    def check_lock():
        if lock.exists():
            try:
                pid = int(lock.read_text())
            except ValueError:
                raise RuntimeError('Invalid promotion lock; inspect %s before removing it' % lock)
            if running(pid):
                raise RuntimeError('Promotion process %d is still running' % pid)
    check_lock()
    with A.exclusive(recovery_lock):
        check_lock()
        rolled = journal.exists()
        if rolled:
            rollback(root, journal)
        lock.unlink(missing_ok=True)
    return rolled
