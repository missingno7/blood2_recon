"""Ignored SQLite input catalog for the derived knowledge fold, never accepted proof."""
import contextlib, json, sqlite3, time
from pathlib import Path
import agentlib as A
import receipts as R


def order(path):
    return (0 if path.name.startswith(('legacy-', 'cold-')) else 1, str(path))


class Inputs:
    def __init__(self, source, rebuild=False):
        self.source, self.rebuild = source, rebuild
        self.started = time.perf_counter()
        self.stats = {'hashed_inputs': 0, 'parsed_inputs': 0, 'added_inputs': 0, 'full_rebuild_requested': rebuild}
        A.AGENT.mkdir(parents=True, exist_ok=True)
        # Parallel workers share this catalog: wait for a writer's transaction instead of failing after
        # sqlite's 5 s default with "database is locked".
        self.db = sqlite3.connect(A.AGENT/'knowledge-inputs.sqlite', timeout=120)
        self.db.execute('CREATE TABLE IF NOT EXISTS inputs (path TEXT PRIMARY KEY, size INTEGER, mtime INTEGER, hash TEXT)')
        self.db.execute('CREATE TABLE IF NOT EXISTS facts (path TEXT PRIMARY KEY, size INTEGER, mtime INTEGER)')

    def scan(self):
        previous = {p: (size, mtime, sha) for p,size,mtime,sha in self.db.execute('SELECT * FROM inputs')}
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
                self.db.execute('INSERT OR REPLACE INTO inputs VALUES (?,?,?,?)',
                                (key, stat.st_size, stat.st_mtime_ns, sha))
            else:
                sha = old[2]
            hashes[key] = sha
        for p in set(previous) - present:
            self.db.execute('DELETE FROM inputs WHERE path=?', (p,))
        # Shared immutable fact edits invalidate the derived view. Normal additions
        # have no effect on existing dependencies and are ingested with their receipt.
        for key,size,mtime in self.db.execute('SELECT * FROM facts'):
            try:
                stat = Path(key).stat()
            except FileNotFoundError:
                unchanged = False
                continue
            if (stat.st_size, stat.st_mtime_ns) != (size,mtime): unchanged = False
        self.stats['added_inputs'] = len(additions)
        return hashes, additions, unchanged

    def read(self, p):
        dependencies = set()
        value = R.read(p, dependencies)
        self.stats['parsed_inputs'] += 1
        for key in dependencies:
            stat = Path(key).stat()
            self.db.execute('INSERT OR REPLACE INTO facts VALUES (?,?,?)', (key,stat.st_size,stat.st_mtime_ns))
        return value

    def reset_dependencies(self):
        self.db.execute('DELETE FROM facts')

    def complete(self):
        self.db.commit()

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
