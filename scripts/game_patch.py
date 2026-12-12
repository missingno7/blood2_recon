"""Validate released-game unified diffs against the active project source scope."""
import re
import shlex
from collections import defaultdict
from pathlib import Path

import agentlib as A
from build import PROJECTS
from dsp import Dsp
from measure import target_oracle

HEADER = re.compile(rb'([ab])/([a-zA-Z0-9_][a-zA-Z0-9_ .-]*(?:/[a-zA-Z0-9_][a-zA-Z0-9_ .-]*)*)')
HUNK = re.compile(rb'@@ -[0-9]+(?:,([0-9]+))? \+[0-9]+(?:,([0-9]+))? @@(?: .*)?')
CPP_INCLUDE = re.compile(r'^\s*# (?:ADD|SUBTRACT) CPP (.*)$')


def patch_files(data):
    """Read plain unified diff headers and hunk counts before invoking the patch program."""
    lines = data.split(b'\n')
    if (b'\0' in data or not lines[0].startswith(b'Evidence:') or
            lines[0][9:].strip() in (b'', b'<fill in>')):
        raise ValueError('Candidate patch needs an Evidence header')
    i = 1
    while i < len(lines) and not lines[i].startswith(b'--- '):
        if lines[i].lstrip().startswith((b'diff ', b'Index:', b'*** ', b'--- ', b'+++ ', b'@@ ', b'GIT binary patch')):
            raise ValueError('Expected evidence text followed by a plain unified diff')
        i += 1
    files = {}
    seen = set()
    while i < len(lines) and lines[i]:
        old = lines[i][4:].rstrip(b'\r') if lines[i].startswith(b'--- ') else b''
        new = lines[i + 1][4:].rstrip(b'\r') if i + 1 < len(lines) and lines[i + 1].startswith(b'+++ ') else b''
        m = HEADER.fullmatch(new)
        if not m or m[1] != b'b' or (old != b'/dev/null' and old != b'a/' + m[2]):
            raise ValueError('Patch requires paired in-tree a/ and b/ paths, or /dev/null for new headers')
        rel = m[2].decode('ascii')
        if any(Path(part).is_reserved() or part.endswith((' ', '.')) for part in rel.split('/')):
            raise ValueError('Unsafe patch path: ' + rel)
        if rel.casefold() in seen:
            raise ValueError('Repeated patch path: ' + rel)
        files[rel] = old == b'/dev/null'
        seen.add(rel.casefold())
        i += 2
        first = i
        while i < len(lines) and lines[i].startswith(b'@@ '):
            hunk = HUNK.fullmatch(lines[i].rstrip(b'\r'))
            if not hunk:
                raise ValueError('Invalid unified hunk for ' + rel)
            old_count, new_count = (int(n or 1) for n in hunk.groups())
            i += 1
            while old_count or new_count:
                mark = lines[i][:1] if i < len(lines) else b''
                if mark not in (b' ', b'+', b'-'):
                    raise ValueError('Incomplete unified hunk for ' + rel)
                old_count -= mark != b'+'
                new_count -= mark != b'-'
                if min(old_count, new_count) < 0:
                    raise ValueError('Incorrect unified hunk counts for ' + rel)
                i += 1
                if i < len(lines) and lines[i].rstrip(b'\r') == b'\\ No newline at end of file':
                    i += 1
        if i == first:
            raise ValueError('Patch has no hunks for ' + rel)
    if not files or any(lines[i:]):
        raise ValueError('Expected a nonempty plain unified diff')
    return files


def snapshot(root):
    root = Path(root)
    return {p.relative_to(root).as_posix(): A.sha(p.read_bytes()) for p in root.rglob('*') if p.is_file()}


def split_include_flags(flags):
    includes, other = [], []
    it = iter(flags)
    for flag in it:
        if not flag.startswith(('/I', '-I', '/i', '-i')):
            other.append(flag)
            continue
        includes.append((flag[2:] or next(it, '')).strip('"'))
    return includes, other


def project_include_edit(before, after, project, tree):
    """Keep the DSP input order and build settings fixed while allowing include lookup repairs."""
    def shape(data):
        result = []
        includes = set()
        for line in data.decode('latin-1').splitlines():
            match = CPP_INCLUDE.match(line)
            if not match:
                result.append(line)
                continue
            dirs, flags = split_include_flags(shlex.split(match[1], posix=False))
            includes.update(dirs)
            result.append((line[:match.start(1)], flags))
        return result, includes

    old_shape, old_dirs = shape(before)
    new_shape, new_dirs = shape(after)
    if old_shape != new_shape:
        raise ValueError('Project edits may change only CPP include paths: ' + project.name)
    for value in new_dirs - old_dirs:
        path = (project.parent / value).resolve()
        if not value or Path(value).is_absolute() or not path.is_relative_to(tree) or not path.is_dir():
            raise ValueError('Project CPP include directory outside the released source tree: ' + value)


def project_scope(tree, targets):
    sources, reachable = set(), set()
    projects = {}
    grouped = defaultdict(set)
    for _, proj, cfg, _, _ in targets:
        if proj not in projects:
            projects[proj] = Dsp(tree / PROJECTS[proj])
        dsp = projects[proj]
        folder = Path(dsp.dir)
        for src, kind, flags in dsp.sources(cfg):
            path = Path(src).resolve()
            if kind not in ('cpp', 'rc') or not path.is_relative_to(tree):
                continue
            sources.add(path.relative_to(tree).as_posix().casefold())
            incdirs, _ = split_include_flags(flags)
            grouped[tuple(folder / d for d in incdirs)].add(path)
    for incdirs, paths in grouped.items():
        reachable.update(p.casefold() for p in A.include_closure_many(tree, paths, incdirs))
    return sources, reachable


def validate_patch(base, candidate, files, baseline, targets, diagnostic=False, macro_dirs=()):
    """Scope and check the final byte-level edits, including newly reachable headers."""
    base, candidate = Path(base).resolve(), Path(candidate).resolve()
    candidate_hashes = snapshot(candidate)
    changed = {p.casefold(): p for p in baseline.keys() | candidate_hashes.keys()
               if baseline.get(p) != candidate_hashes.get(p)}
    if changed.keys() != {p.casefold() for p in files}:
        raise ValueError('Applied changes differ from declared patch paths: ' +
                         str(sorted(changed.keys() ^ {p.casefold() for p in files})))
    projects = {PROJECTS[t[1]].casefold() for t in targets}
    for path in changed:
        if path in projects:
            rel = changed[path]
            project_include_edit((base / rel).read_bytes(), (candidate / rel).read_bytes(),
                                 candidate / rel, candidate)
    sources, _ = project_scope(base, targets)
    _, new_headers = project_scope(candidate, targets)
    edits = {}
    dormant = []
    for path, create in files.items():
        key = path.casefold()
        rel = changed[key]
        old, new = base / rel, candidate / rel
        header = new.suffix.lower() in A.HEADER_SUFFIXES
        if create == old.exists() or not new.is_file():
            raise ValueError('Patch creation or removal does not match the declared scope: ' + rel)
        if header and key not in new_headers:
            dormant.append(rel)
        elif not (header or (not create and key in projects | sources)):
            raise ValueError('Patch outside active project sources and reachable headers: ' + rel)
        before, after = old.read_bytes() if not create else b'', new.read_bytes()
        if b'\0' in before or b'\0' in after:
            raise ValueError('Patch may edit only ordinary source text: ' + rel)
        if not create:
            A.preserve_line_endings(before, after, rel)
        if key not in projects:
            edits['assets/blood2src/' + rel] = before, after

    scopes = {}

    def scope(tree, target):
        key = tree, target[0]
        if key not in scopes:
            scopes[key] = set().union(*project_scope(tree, [target]))
        return scopes[key]

    def configurations(path):
        rel = path.removeprefix('assets/blood2src/').casefold()
        return {f'{t[0]}|{t[2]}': target_oracle(t[4], True) for t in targets if rel in scope(candidate, t)}

    def related_sources(path):
        rel = path.removeprefix('assets/blood2src/').casefold()
        peers = set().union(*(scope(candidate, t) | scope(base, t) for t in targets
                              if rel in scope(candidate, t) or rel in scope(base, t)))
        for actual in candidate_hashes:
            if actual.casefold() in peers:
                yield 'assets/blood2src/' + actual, (candidate / actual).read_bytes()

    def new_configurations():
        added = defaultdict(list)
        for t in targets:
            for rel in scope(candidate, t) - scope(base, t):
                added[rel].append(t)
        for actual in candidate_hashes:
            if actual.casefold() in added:
                images = {f'{t[0]}|{t[2]}': target_oracle(t[4], True) for t in added[actual.casefold()]}
                yield 'assets/blood2src/' + actual, (candidate / actual).read_bytes(), images

    A.acceptance_syntax(edits, configurations=configurations, macro_dirs=[base, *macro_dirs],
                        related_sources=related_sources, new_configurations=new_configurations,
                        reconfigured=bool(projects & changed.keys()))
    if dormant and not diagnostic:
        raise ValueError('Dormant header edits (no built TU reaches them): ' + ', '.join(dormant))
    return dormant
