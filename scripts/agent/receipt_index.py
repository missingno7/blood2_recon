"""Ignored SQLite input catalog for the derived knowledge fold, never accepted proof.

Readers use a read-only WAL connection. Hashing/folding holds no write transaction;
complete() publishes catalog changes in one short transaction. Lock contention retries
with bounded backoff (15 s per contested operation); other SQLite errors still fail closed.
A concurrent catalog commit marks the next fold for full replay, so a stale fold cannot
make newly indexed receipts disappear from the derived view.
"""
import collections, contextlib, json, os, sqlite3, stat, time
from pathlib import Path
import agentlib as A
import receipts as R


BUSY_SECONDS = 15.0
_REPLAY = '@concurrent-catalog-change'


def _retry(action):
    deadline, delay = time.monotonic() + BUSY_SECONDS, 0.02
    while True:
        try:
            return action()
        except sqlite3.OperationalError as e:
            code = getattr(e, 'sqlite_errorcode', 0) & 0xff
            if code not in (sqlite3.SQLITE_BUSY, sqlite3.SQLITE_LOCKED) and not any(
                    word in str(e).lower() for word in ('database is locked', 'database table is locked')):
                raise
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise
            time.sleep(min(delay, remaining))
            delay = min(0.25, delay * 2)


def _connect(path, readonly=False):
    uri = path.resolve().as_uri() + '?mode=ro' if readonly else str(path)
    db = sqlite3.connect(uri, uri=readonly, timeout=0.25, isolation_level=None)
    db.execute('PRAGMA busy_timeout=250')
    return db


def order(path):
    return (0 if path.name.startswith(('legacy-', 'cold-')) else 1, str(path))


def _stat_fact(path):
    try:
        info = os.stat(path)
    except FileNotFoundError:
        return None
    return info.st_size, info.st_mtime_ns


def _directory_identity(info):
    return info.st_dev, info.st_ino, info.st_mtime_ns, info.st_ctime_ns


def _shard_stamps(parent, names):
    """Use fresh stat metadata on POSIX. If the directory changed, use path lookups."""
    try:
        before = os.stat(parent, follow_symlinks=False)
        if not stat.S_ISDIR(before.st_mode):
            return {}
        stamps = {}
        with os.scandir(parent) as entries:
            for entry in entries:
                if entry.name in names and not entry.is_symlink():
                    try:
                        info = entry.stat()
                    except FileNotFoundError:
                        continue
                    if stat.S_ISREG(info.st_mode):
                        stamps[entry.name] = (info.st_size, info.st_mtime_ns)
        if _directory_identity(before) == _directory_identity(os.stat(parent, follow_symlinks=False)):
            return stamps
    except OSError:
        pass  # individual path lookups preserve missing-file and access error semantics
    return {}


def fact_stamps(paths):
    """Batch catalogued paths by shard where DirEntry.stat uses path stat semantics."""
    if os.name == 'nt':
        # Windows directory metadata can lag the file's metadata (e.g. a write through
        # another hard link). Keep exact path stat, avoiding Path construction per fact.
        return {p: _stat_fact(p) for p in paths}
    shards = collections.defaultdict(lambda: collections.defaultdict(list))
    for path in paths:
        parent, name = os.path.split(path)
        shards[parent][name].append(path)
    out = {}
    for parent, names in shards.items():
        stamps = _shard_stamps(parent, names)
        out.update((path, stamps[name] if len(paths) == 1 and name in stamps else _stat_fact(path))
                   for name, paths in names.items() for path in paths)
    return out


class Inputs:
    def __init__(self, source, rebuild=False):
        self.source, self.rebuild = list(source), rebuild
        self.started = time.perf_counter()
        self.stats = {'hashed_inputs': 0, 'parsed_inputs': 0, 'added_inputs': 0, 'full_rebuild_requested': rebuild}
        A.AGENT.mkdir(parents=True, exist_ok=True)
        self.path = A.AGENT/'knowledge-inputs.sqlite'
        self.updates, self.deleted, self.dependencies = [], set(), {}
        self.clear_dependencies = False
        # Schema setup and the one-time WAL migration are short, separately committed operations.
        db = _connect(self.path)
        try:
            if _retry(lambda: db.execute('PRAGMA journal_mode').fetchone())[0].lower() != 'wal':
                _retry(lambda: db.execute('PRAGMA journal_mode=WAL').fetchone())
            _retry(lambda: db.execute('CREATE TABLE IF NOT EXISTS inputs (path TEXT PRIMARY KEY, size INTEGER, mtime INTEGER, hash TEXT)'))
            _retry(lambda: db.execute('CREATE TABLE IF NOT EXISTS facts (path TEXT PRIMARY KEY, size INTEGER, mtime INTEGER)'))
        finally:
            db.close()
        self.db = _connect(self.path, readonly=True)
        self.version = _retry(lambda: self.db.execute('PRAGMA data_version').fetchone())[0]

    def scan(self):
        previous = {p: (size, mtime, sha) for p,size,mtime,sha in
                    _retry(lambda: self.db.execute('SELECT * FROM inputs').fetchall())}
        present = {str(p) for p in self.source}
        unchanged = not self.rebuild and not (set(previous) - present)
        hashes, additions = {}, []
        for p in self.source:
            key = str(p)
            stat = p.stat()
            old = previous.get(key)
            if old is None: additions.append(p)
            if self.rebuild or old is None or old[:2] != (stat.st_size, stat.st_mtime_ns):
                raw = p.read_bytes()
                sha = A.sha(raw)
                self.stats['hashed_inputs'] += 1
                if old is not None: unchanged = False
                self.updates.append((key, stat.st_size, stat.st_mtime_ns, sha))
            else:
                sha = old[2]
            hashes[key] = sha
        self.deleted.update(set(previous) - present)
        # Shared immutable fact edits invalidate the derived view. Normal additions
        # have no effect on existing dependencies and are ingested with their receipt.
        facts = _retry(lambda: self.db.execute('SELECT * FROM facts').fetchall())
        stamps = fact_stamps(key for key, _, _ in facts)
        if any(stamps[key] != (size, mtime) for key, size, mtime in facts):
            unchanged = False
        self.stats['added_inputs'] = len(additions)
        return hashes, additions, unchanged

    def read(self, p):
        dependencies = set()
        value = R.read(p, dependencies)
        self.stats['parsed_inputs'] += 1
        for key in dependencies:
            stat = Path(key).stat()
            self.dependencies[key] = (key,stat.st_size,stat.st_mtime_ns)
        return value

    def reset_dependencies(self):
        self.clear_dependencies = True
        self.dependencies.clear()

    def complete(self):
        if not (self.updates or self.deleted or self.dependencies or self.clear_dependencies):
            return
        db = _connect(self.path)
        def publish():
            try:
                db.execute('BEGIN IMMEDIATE')
                db.executemany('INSERT OR REPLACE INTO inputs VALUES (?,?,?,?)', self.updates)
                db.executemany('DELETE FROM inputs WHERE path=?', [(p,) for p in self.deleted])
                if self.clear_dependencies:
                    db.execute('DELETE FROM facts')
                db.executemany('INSERT OR REPLACE INTO facts VALUES (?,?,?)', self.dependencies.values())
                if self.db.execute('PRAGMA data_version').fetchone()[0] != self.version:
                    # Another fold may have published between our snapshot and this transaction.
                    # Preserve its catalog rows; force the next query to replay instead of appending
                    # to a possibly older JSON fold. This marker is derived cache metadata only.
                    db.execute('INSERT OR REPLACE INTO inputs VALUES (?,?,?,?)', (_REPLAY,0,0,''))
                db.commit()
            except BaseException:
                db.rollback()
                raise
        try:
            _retry(publish)
        finally:
            db.close()

    def close(self):
        self.db.close()
        self.stats['seconds'] = time.perf_counter()-self.started
        A.write_json(A.AGENT/'knowledge-index-ingest.json', self.stats)


@contextlib.contextmanager
def inputs(source, rebuild=False):
    value = Inputs(source, rebuild)
    try:
        yield value
    finally:
        value.close()
