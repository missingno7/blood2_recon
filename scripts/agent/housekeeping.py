"""Coordinator cleanup of retired lanes and rebuildable output. Default is read-only."""
import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass, field
import ctypes
import errno
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import sys
import time

sys.dont_write_bytecode = True
import agentlib as A
import receipts as R

DAY = 86400
EVIDENCE_LIMIT = 256 * 1024
CACHE_CAP = 256 * 1024**2
BUILD_AGE = {
    'agent/tmp': 2, 'agent/refusals': 30, 'candidates': 14, 'c2trace': 30,
    'vc5mine': 30, 'seedsweep': 30, 'seedpass': 30, 'tcrank': 30, 'gate': 30,
}
WORKER = re.compile(
    r'(?:^|[\s"\'/\\])(?:search|source_search|promote|context|scratch|build(?:_\w+)?)'
    r'\.py(?=$|[\s"\'])|(?:^|\s)-m\s+(?:scripts\.)?(?:agent\.)?(?:search|promote)(?=$|\s)',
    re.I,
)
RESULT_NAME = re.compile(r'^\d{8}T\d{12}Z-.+\.json$', re.I)
RESULT_REF = re.compile(r'recon/results/([\w./-]+\.json)\b', re.I)
LANE_PATH = re.compile(r'(?:^|/)candidates/([^/]+)/', re.I)


def git(root, *args):
    return subprocess.check_output(['git', '--no-optional-locks', '-C', str(root), *args])


def key(path):
    # A Windows checkout may contain Git paths entered with a different spelling.
    return str(path).replace('\\', '/').casefold()


def reparse(info):
    return stat.S_ISLNK(info.st_mode) or bool(
        getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)


def safe_path(root, relative):
    """Check all components without following links or junctions, including absent leaves."""
    path = root
    for part in Path(relative).parts:
        if part in ('..', '.') or Path(part).anchor:
            raise ValueError(f'path outside checkout: {relative}')
        path /= part
        try:
            if reparse(path.lstat()):
                raise ValueError(f'link or junction: {path}')
        except FileNotFoundError:
            pass
    return path


def inventory(root, relative):
    entries = {}
    base = safe_path(root, relative)
    if not base.exists():
        return entries
    pending = [base]
    while pending:
        path = pending.pop()
        try:
            info = path.lstat()
            rel = path.relative_to(root).as_posix()
            entries[rel] = info
            if stat.S_ISDIR(info.st_mode) and not reparse(info) and path.name.casefold() != '.git':
                pending.extend(path.iterdir())
        except FileNotFoundError:
            # A concurrent producer may remove its own scratch.
            entries.pop(path.relative_to(root).as_posix(), None)
    return entries


def windows_processes():
    """Enumerate local interpreters even when CIM/WMI access is unavailable."""
    from ctypes import wintypes as W

    class Entry(ctypes.Structure):
        _fields_ = [('size', W.DWORD), ('usage', W.DWORD), ('pid', W.DWORD),
                    ('heap', ctypes.c_size_t), ('module', W.DWORD), ('threads', W.DWORD),
                    ('parent', W.DWORD), ('priority', W.LONG), ('flags', W.DWORD),
                    ('name', W.WCHAR * 260)]

    class UnicodeString(ctypes.Structure):
        _fields_ = [('length', W.USHORT), ('maximum', W.USHORT), ('buffer', ctypes.c_void_p)]

    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    query = ctypes.WinDLL('ntdll').NtQueryInformationProcess
    query.argtypes = [W.HANDLE, W.ULONG, ctypes.c_void_p, W.ULONG, ctypes.POINTER(W.ULONG)]
    kernel.CreateToolhelp32Snapshot.restype = W.HANDLE
    kernel.Process32FirstW.argtypes = kernel.Process32NextW.argtypes = [W.HANDLE, ctypes.POINTER(Entry)]
    kernel.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
    kernel.OpenProcess.restype = W.HANDLE
    kernel.CloseHandle.argtypes = [W.HANDLE]

    snapshot = kernel.CreateToolhelp32Snapshot(2, 0)
    if snapshot == ctypes.c_void_p(-1).value:
        raise ctypes.WinError(ctypes.get_last_error())
    entry = Entry(size=ctypes.sizeof(Entry))
    try:
        if not kernel.Process32FirstW(snapshot, ctypes.byref(entry)):
            raise ctypes.WinError(ctypes.get_last_error())
        while True:
            name, pid = entry.name.casefold(), entry.pid
            if name in {'cl.exe', 'icl.exe', 'link.exe', 'rc.exe'}:
                yield pid, name, None
            elif re.fullmatch(r'(?:python[\d.w]*|py|pypy[\d.]*)\.exe', name) and pid != os.getpid():
                handle = kernel.OpenProcess(0x1000, False, pid)  # Query limited information
                cmd = None
                if handle:
                    try:
                        size = W.ULONG()
                        query(handle, 60, None, 0, ctypes.byref(size))  # ProcessCommandLineInformation
                        data = ctypes.create_string_buffer(size.value)
                        if size.value and query(handle, 60, data, size, ctypes.byref(size)) == 0:
                            value = UnicodeString.from_buffer(data)
                            cmd = ctypes.wstring_at(value.buffer, value.length // 2)
                    finally:
                        kernel.CloseHandle(handle)
                if cmd is not None or A.running(pid):
                    yield pid, name, cmd
            if not kernel.Process32NextW(snapshot, ctypes.byref(entry)):
                if ctypes.get_last_error() != 18:  # ERROR_NO_MORE_FILES
                    raise ctypes.WinError(ctypes.get_last_error())
                break
    finally:
        kernel.CloseHandle(snapshot)


def workload():
    if os.name == 'nt':
        for pid, name, cmd in windows_processes():
            if cmd is None:
                yield f'PID {pid} ({name}, compiler or command line unavailable)'
            elif WORKER.search(cmd):
                yield f'PID {pid} (reconstruction command)'
    else:
        listing = subprocess.check_output(['ps', '-eo', 'pid=,comm=,args='], text=True)
        for row in listing.splitlines():
            pid, name, *args = row.split(None, 2)
            if int(pid) != os.getpid() and args and re.fullmatch(r'(?:python[\d.]*|pypy[\d.]*)', name):
                if WORKER.search(args[0]):
                    yield f'PID {pid} (reconstruction command)'


def process_locations():
    """Yield process command lines and working directories when available.

    psutil is optional; the POSIX fallback reads procfs, while Windows uses the
    existing native process enumerator for command lines when psutil is unavailable.
    """
    try:
        import psutil
    except ImportError:
        psutil = None
    if psutil is not None:
        for process in psutil.process_iter(('pid', 'cmdline', 'cwd')):
            if process.info['pid'] == os.getpid():
                continue
            try:
                cmd = ' '.join(process.info.get('cmdline') or [])
                cwd = process.info.get('cwd')
                yield process.info['pid'], cmd, cwd
            except (psutil.Error, OSError):
                # Access denied or a process race means its lane cannot be cleared.
                yield process.info.get('pid'), None, None
        return
    if os.name == 'nt':
        # Native fallback includes reconstruction interpreters and compilers.
        for pid, name, cmd in windows_processes():
            if pid != os.getpid():
                yield pid, cmd, None
        return
    listing = subprocess.check_output(['ps', '-eo', 'pid=,comm=,args='], text=True)
    for row in listing.splitlines():
        fields = row.split(None, 2)
        if not fields or int(fields[0]) == os.getpid():
            continue
        pid = int(fields[0])
        try:
            cwd = os.readlink(f'/proc/{pid}/cwd')
        except OSError:
            cwd = None
        yield pid, fields[2] if len(fields) > 2 else '', cwd


def lane_process_matches(root, lane, locations=None):
    """Processes whose command line names this lane path or whose cwd is inside it."""
    lane_path = key((root / 'candidates' / lane).resolve())
    relative = re.compile(r'(?<![A-Za-z0-9_.-])candidates[/\\]' + re.escape(lane)
                          + r'(?=$|[/\\\s"\';,])', re.I)
    matches = []
    for pid, cmd, cwd in (process_locations() if locations is None else locations):
        cmd = cmd or ''
        cwd_key = key(cwd) if cwd else ''
        by_cwd = bool(cwd_key and (cwd_key == lane_path or cwd_key.startswith(lane_path + '/')))
        if relative.search(cmd) or by_cwd:
            matches.append((pid, cmd, cwd))
    return matches


def lane_process_references(root, lane, locations=None):
    return bool(lane_process_matches(root, lane, locations))


def live_lock(path):
    try:
        if reparse(path.lstat()):
            return True
        value = path.read_text().strip()
        pid = int(value)
        return not 0 < pid < 2**31 or A.running(pid)
    except FileNotFoundError:
        return False
    except (OSError, ValueError):
        return True


def busy_reasons(root):
    reasons = list(workload())
    agent = safe_path(root, 'build/agent')
    journal = agent / A.JOURNAL.name
    if os.path.lexists(journal):
        reasons.append(f'pending journal {journal.relative_to(root).as_posix()}')
    locks = safe_path(root, 'build/agent/locks')
    for lock in [agent / A.LOCK.name, agent / A.RECOVERY_LOCK.name, *locks.glob('*.lock')]:
        if live_lock(lock):
            reasons.append(f'live or unreadable lock {lock.relative_to(root).as_posix()}')
    if os.name == 'nt':
        import msvcrt
        for slot in safe_path(root, 'build/locks').glob('compile-*.lock'):
            try:
                with safe_path(root, slot.relative_to(root)).open('rb') as handle:
                    msvcrt.locking(handle.fileno(), msvcrt.LK_NBRLCK, 1)
                    msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
            except FileNotFoundError:
                continue
            except (OSError, ValueError):
                reasons.append(f'busy or unreadable compiler slot {slot.relative_to(root).as_posix()}')
    return reasons


def tree_blobs(root, *paths):
    records = git(root, 'ls-tree', '-rz', 'HEAD', '--', *paths)
    result = {}
    for entry in records.split(b'\0'):
        if entry:
            header, path = entry.split(b'\t', 1)
            result[key(os.fsdecode(path))] = header.split()[-1].decode()
    return result


def blob_matches(data, object_id):
    return bool(object_id) and any(
        hashlib.new('sha1' if len(object_id) == 40 else 'sha256',
                    b'blob %d\0' % len(raw) + raw).hexdigest() == object_id
        for raw in (data, data.replace(b'\r\n', b'\n')))


def json_refs(value):
    """Find explicit lane paths and result references in structured evidence."""
    pending = [value]
    while pending:
        item = pending.pop()
        if isinstance(item, dict):
            pending.extend(item.values())
        elif isinstance(item, list):
            pending.extend(item)
        elif isinstance(item, str):
            yield item.replace('\\', '/')


@dataclass
class Catalog:
    results: dict = field(default_factory=dict)
    lanes: dict = field(default_factory=lambda: defaultdict(set))
    handoffs: set = field(default_factory=set)
    winners: dict = field(default_factory=lambda: defaultdict(set))
    identities: set = field(default_factory=set)
    active: set = field(default_factory=set)
    publications: list = field(default_factory=list)
    current_publications: list = field(default_factory=list)
    promoted_sources: set = field(default_factory=set)
    errors: list = field(default_factory=list)


def read_catalog(root, blobs, baseline):
    catalog = Catalog()
    claims = {}
    fact_committed = {}
    results = inventory(root, 'recon/results')
    # Reuse the production lossless decoder without opening the writable derived index.
    old_knowledge = A.KNOWLEDGE
    A.KNOWLEDGE = safe_path(root, 'recon/knowledge')
    try:
        safe_path(root, 'recon/knowledge/receipt-facts')
        for rel in sorted(results, key=lambda p: (not Path(p).name.startswith(('legacy-', 'cold-')), p)):
            info = results[rel]
            if reparse(info):
                catalog.errors.append(f'link in result tree {rel}')
                continue
            if not stat.S_ISREG(info.st_mode) or Path(rel).suffix != '.json':
                continue
            path = root / rel
            try:
                raw = path.read_bytes()
                deps = set()
                value = R.read(path, deps)
                identity = A.digest(value)
                committed = blob_matches(raw, blobs.get(key(rel)))
                if committed:
                    for dep in deps:
                        if dep not in fact_committed:
                            fact = Path(dep).relative_to(root)
                            fact_committed[dep] = blob_matches(
                                safe_path(root, fact).read_bytes(), blobs.get(key(fact)))
                        if not fact_committed[dep]:
                            committed = False
                result_key = key(rel)
                catalog.results[result_key] = (identity, committed)
                if committed:
                    catalog.identities.add(identity)
                lanes = set()
                if isinstance(value.get('lane'), str):
                    lanes.add(key(value['lane']))
                handoff = value.get('handoff')
                if isinstance(handoff, dict):
                    if isinstance(handoff.get('owner'), str):
                        lanes.add(key(handoff['owner']))
                    if isinstance(value.get('scope'), str) and value.get('scope'):
                        claims[value['scope']] = (lanes, handoff.get('status', 'working'))
                for item in json_refs(value):
                    match = LANE_PATH.search(item)
                    if match:
                        lanes.add(key(match[1]))
                if value.get('kind') == 'claim':
                    continue
                if committed and value.get('kind') == 'handoff':
                    catalog.handoffs.update(lanes)
                if isinstance(handoff, dict) and isinstance(handoff.get('winner'), str):
                    winner = handoff['winner'].replace('\\', '/')
                    match = LANE_PATH.search(winner)
                    for lane in {key(match[1])} if match else lanes:
                        catalog.winners[lane].add(Path(winner).name.casefold())
                for lane in lanes:
                    catalog.lanes[lane].add(result_key)
                if value.get('kind') in {'promotion', 'resource-promotion', 'library-promotion'}:
                    report = value.get('report') or {}
                    resolved = [A.suites.migrated_path(p, root) for p in report.get('publish', []) if isinstance(p, str)]
                    sources = {p for p in resolved if p.startswith(A.suites.source_prefixes(root))}
                    if sources and committed:
                        catalog.publications.append(sources)
                    if sources and baseline and report.get('baseline_cache') == baseline:
                        catalog.current_publications.append(sources)
            except (OSError, ValueError, TypeError, KeyError, AttributeError) as exc:
                catalog.errors.append(f'{rel}: {exc}')
    finally:
        A.KNOWLEDGE = old_knowledge
    for lanes, status in claims.values():
        if status != 'returned':
            catalog.active.update(lanes)
    current = set().union(*catalog.current_publications)
    for rel in set().union(*catalog.publications, current):
        try:
            path = safe_path(root, rel)
            if path.is_file():
                raw = path.read_bytes()
                if rel in current or blob_matches(raw, blobs.get(key(rel))):
                    catalog.promoted_sources.add(A.sha(raw))
        except (OSError, ValueError):
            continue
    return catalog
def output_result(rel):
    path = Path(rel)
    name = path.name.casefold()
    local = key('/'.join(path.parts[2:]))
    if '/recon/results/' in '/' + local or '/recon/experiments/' in '/' + local:
        return path.suffix.casefold() in {'.json', '.jsonl', '.cpp', '.md', '.patch', '.diff'}
    if name.endswith('.expanded.json') or RESULT_NAME.fullmatch(name):
        return True
    if any(part in {'build', 'objcache', '.git', '__pycache__'} for part in key(path).split('/')[2:-1]):
        return False
    return bool(re.search(r'(?:^|[-_])(?:results?|handoffs?)(?:[-_.]|$)', name)
                and path.suffix.casefold() in {'.json', '.jsonl', '.md', '.txt'})


def archive_evidence(rel, info, winners):
    path = Path(rel)
    name = path.name.casefold()
    if info.st_size > EVIDENCE_LIMIT or name.endswith('.expanded.json'):
        return False
    directories = set(key(path).split('/')[2:-1])
    if directories & {'build', 'objcache', '.git', '__pycache__'}:
        return False
    if '/recon/results/' in '/' + key(path) or '/recon/experiments/' in '/' + key(path):
        return False
    if name in winners and path.suffix.casefold() in {'.patch', '.json', '.diff'}:
        return True
    if path.suffix.casefold() == '.json':
        return bool(re.search(r'(^|[-_])(?:round\d*|meta|brief|winner|handoff|result[-_]ref)(?:[-_.]|$)', name))
    if path.suffix.casefold() in {'.patch', '.diff'}:
        return bool(re.search(r'(^|[-_])winner(?:[-_.]|$)', name))
    return (path.suffix.casefold() in {'.md', '.txt'}
            and bool(re.search(r'(^|[-_])(?:brief|diagnos\w*|report|census|handoff)(?:[-_.]|$)', name)))


def preserved_result(root, rel, blobs, catalog):
    """Prove exact result preservation, or recognize an archived pointer to a Git receipt."""
    path = root / rel
    raw = path.read_bytes()
    if '/recon/experiments/' in '/' + key(rel):
        local = key(rel).split('/recon/experiments/', 1)[1]
        return blob_matches(raw, blobs.get('recon/experiments/' + local))
    name = path.name.casefold().replace('.expanded.json', '.json')
    direct = catalog.results.get('recon/results/' + name)
    if direct is None and '/recon/results/' in '/' + key(rel):
        direct = catalog.results.get('recon/results/' + key(rel).split('/recon/results/', 1)[1])
    if path.suffix.casefold() == '.json':
        try:
            value = json.loads(raw)
        except (ValueError, UnicodeError):
            return False
        if not isinstance(value, dict):
            return False
        identity = A.digest(value)
        if R.HEADER in value:
            if direct:
                # The committed canonical payload has already been decoded and verified.
                # A packed local copy must also be an exact copy of the committed blob.
                canonical = 'recon/results/' + name
                if canonical not in blobs and '/recon/results/' in '/' + key(rel):
                    canonical = 'recon/results/' + key(rel).split('/recon/results/', 1)[1]
                return direct[1] and blob_matches(raw, blobs.get(canonical))
            return False
        if identity in catalog.identities:
            return True
        # These small files are indices, and are themselves carried into the lane archive.
        if (archive_evidence(rel, path.stat(), set()) and 'observations' not in value
                and value.get('kind') not in {'search', 'region-search', 'handoff'}):
            pointers = [r for f in ('result_file', 'result_ref', 'receipt')
                        if isinstance(value.get(f), str) for r in RESULT_REF.findall(value[f].replace('\\', '/'))]
            if pointers and all(catalog.results.get(key('recon/results/' + ref), (None, False))[1]
                                for ref in pointers):
                return True
    return False


def published_winner(root, paths, catalog, blobs):
    """Recognize exact published source bytes or reverse a hash-checked replacement patch."""
    for path in paths:
        raw = path.read_bytes()
        if path.suffix.casefold() in {'.cpp', '.c', '.h', '.hpp', '.rc', '.inl'}:
            if A.sha(raw) in catalog.promoted_sources:
                return True
        elif path.suffix.casefold() in {'.json', '.patch'}:
            try:
                edits = A.load_patch(path)['edits']
                grouped = defaultdict(list)
                for edit in edits:
                    grouped[edit['file'].replace('\\', '/')].append(edit)
                current = any(grouped.keys() <= publication for publication in catalog.current_publications)
                if not current and not any(grouped.keys() <= publication for publication in catalog.publications):
                    continue
                for rel, changes in grouped.items():
                    raw = safe_path(root, rel).read_bytes()
                    if not current and not blob_matches(raw, blobs.get(key(rel))):
                        break
                    contents = raw.decode('latin-1')
                    if len(changes) == 1 and changes[0].get('create'):
                        if contents != changes[0]['new'] or changes[0]['old'] or changes[0].get('base_sha256'):
                            break
                        continue
                    for edit in reversed(changes):
                        if not edit['new'] or contents.count(edit['new']) != 1:
                            break
                        contents = contents.replace(edit['new'], edit['old'], 1)
                    else:
                        if A.sha(contents.encode('latin-1')) == changes[0].get('base_sha256'):
                            reconstructed = contents
                            for edit in changes:
                                if not edit['old'] or reconstructed.count(edit['old']) != 1:
                                    break
                                reconstructed = reconstructed.replace(edit['old'], edit['new'], 1)
                            else:
                                continue
                    break
                else:
                    return True
            except (OSError, ValueError, TypeError, KeyError, AttributeError):
                continue
    return False


def lane_plan(root, lane, entries, primary, catalog, blobs, now, protected, keep,
              process_matches):
    files = [rel for rel, info in entries.items() if not stat.S_ISDIR(info.st_mode) or reparse(info)]
    if (not stat.S_ISDIR(entries[primary].st_mode) or lane in {'_archive', 'sibling-survey'}
            or any(key(primary) == p or key(primary).startswith(p + '/')
                   or p.startswith(key(primary) + '/') for p in keep)):
        return 'protected path', {}, []
    if any(reparse(info) for info in entries.values()):
        return 'link or junction', {}, []
    if any(info.st_mtime >= now - DAY for info in entries.values()):
        return 'modified in the last 24 h', {}, []
    if lane in catalog.active:
        return 'latest claim or handoff still active', {}, []
    if process_matches:
        return 'running process references lane', {}, []
    if any(rel.casefold().endswith('.lock') and live_lock(root / rel) for rel in files):
        return 'live or unreadable lane lock', {}, []
    if catalog.errors:
        return 'result catalog incomplete', {}, []

    winners = catalog.winners[lane] | {
        Path(rel).name.casefold() for rel in files if 'winner' in Path(rel).stem.casefold()}
    outputs = [rel for rel in files if output_result(rel)]
    for rel in outputs:
        path = root / rel
        if (path.suffix.casefold() == '.json' and entries[rel].st_size <= EVIDENCE_LIMIT
                and not rel.casefold().endswith('.expanded.json')):
            try:
                value = json.loads(path.read_bytes())
                handoff = value.get('handoff') or value
                if isinstance(handoff.get('winner'), str):
                    winners.add(Path(handoff['winner'].replace('\\', '/')).name.casefold())
            except (ValueError, TypeError, AttributeError):
                pass

    references = catalog.lanes.get(lane, set())
    unknown = [rel for rel in outputs if key(rel) not in protected and
               not preserved_result(root, rel, blobs, catalog)]
    promotion = False
    if unknown or any(not catalog.results[ref][1] for ref in references):
        promotion = published_winner(root, [root / rel for rel in files
                                            if Path(rel).name.casefold() in winners], catalog, blobs)
    # Promotion proves a winner, but unique large results and unverified expanded
    # receipts must stay. Small handoff/result metadata travels in the archive.
    if any(not catalog.results[ref][1] for ref in references) and not promotion:
        return 'associated receipt or fact is absent from Git HEAD', {}, []
    for rel in unknown:
        is_handoff = 'handoff' in Path(rel).stem.casefold()
        if not ((promotion or (is_handoff and lane in catalog.handoffs))
                and archive_evidence(rel, entries[rel], winners)):
            return f'unpreserved result {rel}', {}, []

    moves, deletes = {}, []
    for rel in files:
        if key(rel) in protected or Path(rel).name.casefold() in {'.git', '.gitmodules'}:
            continue
        if archive_evidence(rel, entries[rel], winners):
            dest = 'candidates/_archive/' + rel.removeprefix('candidates/')
            target = safe_path(root, dest)
            if (key(dest) in protected or any(key(dest).startswith(p + '/') for p in keep)
                    or (target.exists() and
                        (not target.is_file() or target.read_bytes() != (root / rel).read_bytes()))):
                return f'archive conflict {dest}', {}, []
            moves[rel] = dest
        else:
            deletes.append(rel)
    return None, moves, deletes


def current_baseline(root):
    # Evaluate using the TARGET checkout's exact build-identity code, with bytecode writes disabled.
    program = ("import agentlib as A; print(A.digest([A.inputs_digest(A.build_inputs()), None]))")
    output = subprocess.run([sys.executable, '-B', '-c', program], cwd=root / 'scripts/agent',
                            capture_output=True, text=True, timeout=90, check=True).stdout.strip()
    if not re.fullmatch(r'[0-9a-f]{64}', output):
        raise ValueError('invalid current baseline identity')
    return output


def groups(entries, prefix):
    result = defaultdict(dict)
    for rel, info in entries.items():
        tail = rel.removeprefix(prefix + '/')
        if rel != prefix:
            result[tail.split('/', 1)[0]][rel] = info
    return result


def cache_deletions(entries, protected):
    cache = defaultdict(dict)
    for rel, info in entries.items():
        path = Path(rel)
        if path.parent.as_posix() == 'build/agent/objcache' and re.fullmatch(
                r'[0-9a-f]{64}\.(?:obj|json)', path.name):
            cache[path.stem][rel] = info
    used = sum(info.st_size for rel, info in entries.items()
               if stat.S_ISREG(info.st_mode) and not reparse(info))
    deletions = []
    for _, pair in sorted(cache.items(), key=lambda item: (
            max(max(s.st_atime_ns, s.st_mtime_ns) for s in item[1].values()), item[0])):
        if used <= CACHE_CAP:
            break
        if any(key(rel) in protected or reparse(s) or not stat.S_ISREG(s.st_mode)
               for rel, s in pair.items()):
            continue
        deletions.extend(pair)
        # Keep the object and its stdout sidecar together.
        used -= sum(s.st_size for s in pair.values())
    return deletions


@dataclass
class Plan:
    root: Path
    stats: dict = field(default_factory=lambda: defaultdict(Counter))
    changes: list = field(default_factory=list)
    refused: dict = field(default_factory=dict)
    notes: list = field(default_factory=list)
    busy: list = field(default_factory=list)
    guard: dict = field(default_factory=dict)
    head: bytes = b''
    index: set = field(default_factory=set)
    process_refs: dict = field(default_factory=dict)

    def category(self, category, primary, entries, moves, deletes, prune=()):
        delete_set = set(deletes)
        counts = self.stats[category]
        if moves or deletes or prune:
            self.changes.append((primary, entries, moves, deletes, prune))
        for rel, info in entries.items():
            if stat.S_ISDIR(info.st_mode) and not reparse(info):
                continue
            action = 'remove' if rel in delete_set else 'keep'
            counts[action] += 1
            counts[action + '_bytes'] += info.st_size
            if rel in moves:
                counts['archive'] += 1
                counts['archive_bytes'] += info.st_size


def make_plan(root, keep=(), now=None):
    if now is None:
        now = time.time()
    plan = Plan(root)
    plan.busy = busy_reasons(root)
    plan.head = git(root, 'rev-parse', 'HEAD')
    plan.index = index_paths(root)
    plan.guard = inventory(root, 'recon/results')
    blobs = tree_blobs(root, 'candidates', 'build', 'recon/results', 'recon/experiments',
                       'recon/knowledge/receipt-facts', *A.suites.LEGACY_SOURCE_DIRS,
                       A.suites.SOURCE_DIR, A.suites.MANIFEST_DIR, A.suites.CORRECTION_DIR)
    protected = set(blobs) | plan.index
    baseline = None
    if safe_path(root, 'build/agent/baseline').is_dir():
        try:
            baseline = current_baseline(root)
            plan.notes.append(f'Current unpinned baseline digest `{baseline}`.')
        except (OSError, subprocess.SubprocessError, ValueError) as exc:
            plan.notes.append(f'Baseline identity unavailable, baseline trees retained ({exc}).')
    catalog = read_catalog(root, blobs, baseline)
    process_locations_snapshot = list(process_locations())
    plan.notes.extend(catalog.errors)
    # A Git submodule or embedded repository can own files absent from the outer index.
    for name in ('candidates', 'build'):
        entries = inventory(root, name)
        embedded = [key(str(Path(rel).parent)) for rel in entries if Path(rel).name.casefold() == '.git']
        for rel in entries:
            if any(key(rel).startswith(parent + '/') for parent in embedded + list(keep)) or key(rel) in keep:
                protected.add(key(rel))
        if name == 'candidates':
            for folder, items in sorted(groups(entries, name).items()):
                primary = f'candidates/{folder}'
                lane = folder.casefold()
                process_matches = lane_process_matches(root, lane, process_locations_snapshot)
                if process_matches:
                    plan.process_refs[folder] = process_matches
                reason, moves, deletes = lane_plan(root, lane, items, primary, catalog, blobs,
                                                    now, protected, keep, process_matches)
                if reason:
                    plan.refused[folder] = reason
                plan.category('candidates (lanes)', primary, items, moves, deletes,
                              [] if reason else disposable_dirs(items, protected, keep))
            continue

        buckets = defaultdict(dict)
        for rel, info in entries.items():
            if rel in {'build', 'build/agent'}:
                continue
            tail = rel.split('/')[1:]
            count = 2 if tail[0] == 'agent' else 1
            if len(tail) == count and not stat.S_ISDIR(info.st_mode):
                target = '/'.join([*tail[:-1], '(loose files)'])
            else:
                target = '/'.join(tail[:count])
            buckets[target][rel] = info
        for category, items in sorted(buckets.items()):
            primary = 'build/' + category
            if category == 'agent/objcache':
                plan.category(primary, primary, items, {}, cache_deletions(items, protected))
            elif category in BUILD_AGE or (category == 'agent/baseline' and baseline):
                for folder, group in groups(items, primary).items():
                    unit = primary + '/' + folder
                    if category == 'agent/baseline':
                        remove = folder != baseline and re.fullmatch(r'[0-9a-f]{64}', folder)
                    else:
                        remove = all(info.st_mtime < now - BUILD_AGE[category] * DAY
                                     for info in group.values())
                    if any(reparse(info) for info in group.values()):
                        remove = False
                    if any(rel.casefold().endswith('.lock') and live_lock(root / rel) for rel in group):
                        remove = False
                    deletes = [rel for rel, info in group.items()
                               if remove and stat.S_ISREG(info.st_mode) and key(rel) not in protected]
                    plan.category(primary, unit, group, {}, deletes,
                                  disposable_dirs(group, protected, keep) if remove else [])
            else:
                plan.category(primary, primary, items, {}, [])
    plan.busy = list(dict.fromkeys([*plan.busy, *busy_reasons(root)]))
    return plan


def disposable_dirs(entries, protected, keep):
    return [rel for rel, info in entries.items() if stat.S_ISDIR(info.st_mode) and not reparse(info)
            and key(rel) not in protected and Path(rel).name.casefold() != '.git'
            and not any(p.startswith(key(rel) + '/') for p in keep)]


def stamp(info):
    return (info.st_mode, info.st_size, info.st_mtime_ns, info.st_ctime_ns,
            info.st_dev, info.st_ino, getattr(info, 'st_file_attributes', 0))


def checked_file(root, rel, expected):
    path = safe_path(root, rel)
    current = path.lstat()
    if not stat.S_ISREG(current.st_mode) or stamp(current) != stamp(expected):
        raise RuntimeError(f'file changed during housekeeping: {rel}')
    return path


def apply(plan):
    root = plan.root
    if git(root, 'rev-parse', 'HEAD') != plan.head or index_paths(root) != plan.index:
        raise RuntimeError('Git HEAD or indexed paths changed during planning')
    if stamps(inventory(root, 'recon/results')) != stamps(plan.guard):
        raise RuntimeError('result tree changed during planning')
    for primary, entries, moves, deletes, prune in plan.changes:
        busy = busy_reasons(root)
        is_lane = primary.startswith('candidates/') and primary != 'candidates/_archive'
        if busy and not is_lane:
            # Build retention remains idle-only. Skip it while workers or a compiler
            # slot are active, after any already-safe lane retirements.
            continue
        if is_lane and lane_process_references(root, primary.split('/', 1)[1]):
            raise RuntimeError(f'housekeeping stopped: running process references lane {primary}')
        if stamps(inventory(root, primary)) != stamps(entries):
            raise RuntimeError(f'tree changed during housekeeping: {primary}')
        # Finish preserving this lane before deleting any of its output. Exclusive
        # hard links keep both names if interrupted before unlink, making retries safe.
        for rel, dest in moves.items():
            source = checked_file(root, rel, entries[rel])
            target = safe_path(root, dest)
            target.parent.mkdir(parents=True, exist_ok=True)
            try:
                os.link(source, target)
            except FileExistsError:
                if target.read_bytes() != source.read_bytes():
                    raise RuntimeError(f'archive conflict: {dest}')
            source.unlink()
        for rel in deletes:
            checked_file(root, rel, entries[rel]).unlink()
        for directory in sorted(prune, key=lambda rel: (-rel.count('/'), rel)):
            try:
                safe_path(root, directory).rmdir()
            except OSError as exc:
                if exc.errno not in {errno.ENOTEMPTY, errno.EEXIST}:
                    raise


def stamps(entries):
    return {path: stamp(info) for path, info in entries.items()}


def index_paths(root):
    return {key(os.fsdecode(path)) for path in
            git(root, 'ls-files', '-z', '--', 'candidates', 'build').split(b'\0') if path}


def read_keep(root, paths):
    keep = set()
    for listing in paths:
        absolute = listing.resolve()
        if absolute.is_relative_to(root):
            keep.add(key(absolute.relative_to(root)))
        for line in listing.read_text(encoding='utf-8-sig').splitlines():
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            path = Path(line.replace('\\', '/'))
            if path.anchor or '..' in path.parts or not path.parts:
                raise ValueError(f'expected a lane name or checkout-relative path in {listing}: {line}')
            if key(path.parts[0]) not in {'candidates', 'build'}:
                path = Path('candidates') / path
            keep.add(key(path))
    return keep


def report(plan, applied=False):
    mode = 'Applied' if applied else 'Dry run'
    lines = [f'# Housekeeping {mode.lower()}', '', f'Checkout `{plan.root}`, Git `{plan.head.decode().strip()}`.',
             '', '| Category | Remove files | Remove bytes | Keep files | Keep bytes | Archive files | Archive bytes |',
             '|---|---:|---:|---:|---:|---:|---:|']
    total = Counter()
    for name, counts in sorted(plan.stats.items()):
        total.update(counts)
        lines.append(report_row(name, counts))
    lines += [report_row('Total', total), '',
              'Archive counts are included in kept totals. Byte counts are logical file sizes.',
              'Links and junctions are not traversed. Only candidates and build are counted.']
    if plan.busy:
        lines += ['', '**Work is running.** Lane retirements shown in the table are eligible '
                  'when their lane is independently proven inactive. Build retention is idle-only; '
                  'its counts are an idle-window forecast.', '']
        lines.extend(f'- {reason}' for reason in plan.busy)
    if plan.notes:
        lines += ['', '## Notes', ''] + [f'- {note}' for note in plan.notes]
    if plan.refused:
        reasons = Counter('unpreserved local result' if why.startswith('unpreserved result ') else why
                          for why in plan.refused.values())
        lines += ['', '## Retained lanes and paths', '']
        lines.extend(f'- {count} {why}' for why, count in reasons.most_common())
        lines += ['', '<details><summary>Names and reasons</summary>', '']
        lines.extend(f'- `{lane}` · {reason}' for lane, reason in sorted(plan.refused.items()))
        lines += ['', '</details>']
    if plan.process_refs:
        lines += ['', '## Process-referenced lanes', '']
        for lane, processes in sorted(plan.process_refs.items()):
            for pid, cmd, cwd in processes:
                preview = (cmd or f'<no command line; cwd={cwd or "unavailable"}>')[:120]
                lines.append(f'- `{lane}` · PID {pid if pid is not None else "?"} · `{preview}`')
    return '\n'.join(lines)


def report_row(name, counts):
    fields = ('remove', 'remove_bytes', 'keep', 'keep_bytes', 'archive', 'archive_bytes')
    values = ' | '.join(f'{counts[field]:,}' for field in fields)
    return f'| {name} | {values} |'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=A.ROOT, help='checkout to inspect')
    parser.add_argument('--keep', type=Path, action='append', default=[],
                        help='file of lane names or checkout-relative paths, one per line')
    parser.add_argument('--apply', action='store_true', help='coordinator only, after pausing workers')
    args = parser.parse_args()
    try:
        root = args.root.resolve(strict=True)
        if Path(os.fsdecode(git(root, 'rev-parse', '--show-toplevel').strip())).resolve() != root:
            raise ValueError('--root must be a Git checkout root')
        plan = make_plan(root, read_keep(root, args.keep))
        if args.apply:
            apply(plan)
        print(report(plan, applied=args.apply))
        return 0
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
        print(f'Housekeeping stopped: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.exit(main())
