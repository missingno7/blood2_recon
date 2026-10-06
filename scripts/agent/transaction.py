"""Atomic multi-file publication with a durable rollback journal; fail-closed readers; --recover.

Ported from icytower_rerecon tools/transaction.py. A promotion publishes several files at once (a plain
TU source or a seeded unit's seed.json/edits.json/own files, optionally the manifest, and the generated
status file). Before the first write a journal holding every file's before/after bytes is written
durably; any failure rolls all files back; a crashed process leaves the journal, which every reader
(context/search/promote) refuses until `promote.py --recover` rolls it back. Rollback refuses to
overwrite a file whose current bytes are neither the before nor the after version (a concurrent edit is
preserved for manual resolution).
"""
import base64, ctypes, json, os
from pathlib import Path

import agentlib as A

ALLOWED_PREFIXES = ('recon/engine/', 'recon/seeded/')
ALLOWED_FILES = ('analysis/engine_recon_status.json',)


def safe(root, rel):
    rel = Path(rel)
    p = (Path(root) / rel).resolve()
    if not p.is_relative_to(Path(root).resolve()) or '..' in rel.parts:
        raise ValueError('Unsafe journal path: %s' % rel)
    r = rel.as_posix()
    if not (r.startswith(ALLOWED_PREFIXES) or r in ALLOWED_FILES):
        raise ValueError('Path outside the publishable set: %s' % r)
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


def running(pid):
    if os.name == 'nt':
        kernel = ctypes.WinDLL('kernel32', use_last_error=True)
        kernel.OpenProcess.restype = ctypes.c_void_p
        handle = kernel.OpenProcess(0x00100000, False, pid)        # SYNCHRONIZE only, never terminate
        if not handle:
            return ctypes.get_last_error() == 5                    # access denied: conservatively live
        kernel.WaitForSingleObject.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
        kernel.CloseHandle.argtypes = [ctypes.c_void_p]
        try:
            return kernel.WaitForSingleObject(handle, 0) != 0
        finally:
            kernel.CloseHandle(handle)
    try:
        os.kill(pid, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True


def rollback(root, journal):
    data = json.loads(Path(journal).read_text())
    changes = []
    for row in data['files']:
        p = safe(root, row['path'])
        old, new, cur = _u(row['before']), _u(row['after']), _read(p)
        if cur != old and cur != new:
            raise RuntimeError('Concurrent edit preserved; journal recovery needs manual resolution: %s' % p)
        changes.append((p, old))
    for p, old in changes:
        _write(p, old)
    Path(journal).unlink()


def publish(changes, root=None, journal=None, failpoint=None):
    """changes: [(relpath, expected_before_bytes | None for absent, new_bytes | None to delete)]."""
    root = Path(root or A.ROOT).resolve()
    journal = Path(journal or A.JOURNAL)
    if journal.exists():
        raise RuntimeError('Pending publication journal: %s' % journal)
    rows, files = [], []
    for rel, before, after in changes:
        p = safe(root, rel)
        if _read(p) != before:
            raise RuntimeError('Canonical file changed before commit: %s' % rel)
        files.append((p, before, after))
        rows.append({'path': Path(rel).as_posix(), 'before': _b(before), 'after': _b(after)})
    A.atomic_bytes(journal, json.dumps({'pid': os.getpid(), 'files': rows}).encode())
    try:
        for p, _, after in files:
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
