"""Private source trees, guarded historical compilation and whole-module verification.

Exploratory VC5 SP3 object-only compiles may reuse keys across equal-length scratch roots.
Only rooted path operands and scratch-owned TEMP/TMP are substituted. Compiler identities,
flags, ordered include paths and the recursive byte-hashed closure still key the object.
Unresolved dependencies bypass caching. Path-sensitive macros and flags keep absolute keys.
A debug-only macro use is inactive only under the supported release defines with no redefinition
in the closure. ICL builds bypass the cache.

The 2026-12-12 control compiled all 112 Client.exe and 77 Server.dll objects in two roots
with distinct scratch TEMP/TMP directories. 154 pairs matched byte for byte and 35 differed
only in the COFF TimeDateStamp at offsets 4 through 7. CoffObj parses that field.
build_engine and engverify do not use its value. VC5 /Z7 and /Zi changed debug sections,
and a header's active __FILE__ changed .rdata. /Fd, /FR and /Fa controls kept equal objects
apart from the timestamp and remain excluded from cross-root reuse.
"""
import argparse, contextlib, io, json, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import compiler_process


@contextlib.contextmanager
def tree(overrides=None, man=None, keep=False, label='scratch'):
    """Yield a populated scratch root. overrides: {scratch-relative path: bytes} applied last;
    man: manifest dict replacing the selected suite's canonical manifests."""
    A.TMP.mkdir(parents=True, exist_ok=True)
    # Every scratch root has the same path length: VC5's symbol-table order (not its code) depends on the
    # length of the include paths it probes (recon/engine/LOG.md; observed: vtable relocation symbol
    # indices of Packet.obj / serverde_impl.obj). Equal length is not a reproducibility guarantee:
    # ICL can vary code even at one fixed path; clean strict verification remains mandatory.
    folder = tempfile.mkdtemp(prefix='s-', dir=A.TMP)
    root = Path(folder)
    try:
        (root / '.label').write_text(label)
        populate(root, overrides, man)
        yield root
    finally:
        if not keep:
            resolved = Path(folder).resolve()
            if resolved.parent != A.TMP.resolve() or resolved != Path(folder).absolute():
                raise RuntimeError('Scratch directory redirected: %s' % folder)
            shutil.rmtree(resolved, ignore_errors=True)


def populate(root, overrides=None, man=None):
    root = Path(root)
    shutil.copytree(A.ROOT / 'recon', root / 'recon', ignore=shutil.ignore_patterns('experiments', 'results', 'knowledge', 'LOG.md'))
    source = A.ROOT / A.suites.SOURCE_DIR
    if source.is_dir():
        shutil.copytree(source, root / source.name)
    # The selected suite can override its manifest (e.g. an evidence-supported RVA).
    if man is not None:
        p = A.suites.manifest_path(A.SUITE, root)
        for old in A.suites.manifest_paths(A.SUITE, root): old.unlink()
        p.write_text(json.dumps(man, indent=1))
    dirs = set()
    for suite in A.suites.SUITES:
        dirs.update(A.external_include_dirs(A.suites.manifest(suite, root)))
    for d in sorted(dirs, key=len):
        if not (root / d).exists():
            shutil.copytree(A.suites.input_path(d), root / d, dirs_exist_ok=True)
    (root / 'analysis').mkdir(exist_ok=True)
    for rel, data in (overrides or {}).items():
        p = root / rel
        if not p.resolve().is_relative_to(root.resolve()):
            raise ValueError('override outside scratch root: %s' % rel)
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    return root


PINNED = ('build_engine.py', 'build_renderer.py', 'build_drivers.py', 'engverify.py', 'suites.py', 'ledgercheck.py')


def pin_tools(root, rev):
    """Copy build_engine.py / engverify.py as committed at git REV into ROOT/_pinned (the worker imports
    them first). Returns {file: sha256}."""
    d = Path(root) / '_pinned'
    d.mkdir(exist_ok=True)
    out = {}
    files = list(PINNED)
    for f in files:
        r = subprocess.run(['git', '-c', 'safe.directory=' + str(A.ROOT), '-C', str(A.ROOT), 'show', '%s:scripts/%s' % (rev, f)], capture_output=True)
        if r.returncode:
            raise RuntimeError('cannot pin scripts/%s at %s: %s' % (f, rev, r.stderr.decode(errors='replace')))
        if f == 'engverify.py' and b'import coff_alias' in r.stdout:
            files.append('coff_alias.py')  # older pinned verifiers predate this dependency
        (d / f).write_bytes(r.stdout)
        out[f] = A.sha(r.stdout)
    return out


def tool_identity(root=None):
    """sha256 of the build_engine.py / engverify.py a build of ROOT uses (pinned copy or working tree)."""
    out = {}
    for f in (*PINNED, 'coff_alias.py'):
        p = Path(root) / '_pinned' / f if root and (Path(root) / '_pinned' / f).exists() else A.SCRIPTS / f
        out[f] = A.sha(p.read_bytes())
    return out


def build(root, modules=None, cache=None, timeout=3600, pin_rev=None, tu_filter=None, include_trace=False):
    """Run build_engine.py on scratch ROOT in a worker process. Returns {'rc', 'status', 'log', 'cache',
    'objects': {module: {obj: path}}, 'seconds', 'tools'}. pin_rev: use build_engine.py/engverify.py as
    committed at that git revision instead of the working tree."""
    out = Path(root) / 'agent_build.json'
    cmd = [sys.executable, os.path.abspath(__file__), '--worker', str(root), str(out)]
    if pin_rev:
        pin_tools(root, pin_rev)
        cmd += ['--pin', str(Path(root) / '_pinned')]
    if cache:
        cmd += ['--cache', str(cache)]
    for m in modules or []:
        cmd += ['--module', m]
    if tu_filter:
        cmd += ['--tu', tu_filter]
    if include_trace:
        if cache or pin_rev:
            raise ValueError('Include proof requires an uncached build with the current tools')
        cmd += ['--include-trace']
    t0 = time.time()
    env = None
    if A.LANE_DIR is not None or include_trace:
        temp = str(Path(root) / 'temp')
        Path(temp).mkdir(exist_ok=True)
        env = dict(os.environ, TEMP=temp, TMP=temp, PYTHONDONTWRITEBYTECODE='1')
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=timeout, env=env)
    if r.returncode or not out.exists():
        raise RuntimeError('scratch build worker failed (%d): %s %s' % (r.returncode, r.stdout[-3000:], r.stderr[-3000:]))
    res = json.loads(out.read_text())
    res['seconds'] = round(time.time() - t0, 1)
    res['tools'] = tool_identity(root)
    res['build_root'] = str(Path(root).resolve())
    res['status'] = {}
    for suite in A.suites.SUITES:
        res['status'].update(A.read_status(Path(root) / 'analysis' / (suite + '_recon_status.json')))
    res['objects'] = {}
    for mod in res['status']:
        suite = next(k for k in A.suites.SUITES if mod in A.suites.manifest(k, root)['modules'])
        d = Path(root) / 'build' / suite / mod
        res['objects'][mod] = {p.name: str(p) for p in sorted(d.glob('*.obj'))} if d.exists() else {}
    return res


# ------------------------------------------------------------------------------------------------
# worker

# VC5 SP3 driver and passes used in the cross-root object comparison.
_VC5_SP3 = {
    'cl.exe': 'bf9f9c74f756fed96e13f7f9a4273495c7dde0a1fb968e3ef6d760ad6d73dfeb',
    'c1.dll': '7f12a4a889c5a0277f12c391ca462657dc81ef7be769faf629331bd117983d5d',
    'c1xx.dll': 'e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9',
    'c2.exe': 'e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae',
}
_PLAIN_VC5_FLAGS = {'/nologo', '-nologo', '/c', '/MT', '/W3', '/O1', '/O2', '/GX'}
_SIMPLE_DEFINE = re.compile(r'[A-Za-z_]\w*(?:=[+-]?[0-9]+)?', re.ASCII)
_PATH_MACROS = ('__FILE__', '__DATE__', '__TIME__', '__TIMESTAMP__', '_Pragma', '__pragma')
_TRIGRAPH = re.compile(r"\?\?[=/'()!<>-]")
_COMMENTS = re.compile(r"""(?:"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')|//[^\n]*|/\*.*?\*/""", re.S)
_DIRECTIVE = re.compile(r'^[^\S\n]*#[^\S\n]*([A-Za-z_]+)([^\n]*)', re.M)
_LITERAL_INCLUDE = re.compile(r'\s*(?:"([^"\n]+)"|<([^>\n]+)>)\s*')
_MACRO_PARTS = {m[i:j] for m in _PATH_MACROS for i in range(len(m)) for j in range(i + 1, len(m) + 1)}


def _include_options(cmd):
    """Return argument indices and prefixes for the compiler's /I operands."""
    args = iter(enumerate(cmd[1:-1], 1))
    for i, arg in args:
        if arg[:2].lower() not in ('/i', '-i'):
            continue
        if len(arg) > 2:
            yield i, arg[:2]
        else:
            operand = next(args, None)
            if operand is not None:
                yield operand[0], ''


def _plain_vc5_defines(cmd, includes):
    """Return defines for the suite's object-only command shape, or None."""
    defines = set()
    args = iter(enumerate(cmd[1:-1], 1))
    for i, arg in args:
        if i in includes or arg in _PLAIN_VC5_FLAGS or arg.startswith('/Fo'):
            continue
        if arg in ('/I', '-I') and i + 1 in includes:
            continue
        if arg.startswith(('/D', '-D')):
            operand = arg[2:] or next(args, (None, ''))[1]
            if _SIMPLE_DEFINE.fullmatch(operand) and not any(m in operand for m in _PATH_MACROS):
                defines.add(operand.partition('=')[0])
                continue
        return None
    # VC5's .file record contains the basename with this invocation shape.
    return defines if cmd[-1] == Path(cmd[-1]).name else None


def _release_has_path_macro(text):
    """Only prove simple debug guards inactive. All other branches remain possible."""
    release = {'_DEBUG': False, 'NDEBUG': True}
    branches = []
    for line in text.split('\n'):
        match = _DIRECTIVE.match(line)
        if match:
            directive, arg = match.groups()
            if directive in ('if', 'ifdef', 'ifndef'):
                value = release.get(arg.strip()) if directive != 'if' else None
                if value is not None and directive == 'ifndef':
                    value = not value
                branches.append((value is not False, value is not True))
            elif directive in ('else', 'elif') and branches:
                _, remaining = branches[-1]
                branches[-1] = (remaining, remaining)
            elif directive == 'endif' and branches:
                branches.pop()
        if any(m in line for m in _PATH_MACROS) and all(active for active, _ in branches):
            return True
    return False


def _paste_chains(operand):
    """List token-paste chains as literal tokens and substitutable macro parameters."""
    m = re.fullmatch(r'\s*[A-Za-z_]\w*(?:\(([^)]*)\))?(.*)', operand)
    if not m:
        return [(None, None)]
    params = set(re.findall(r'[A-Za-z_]\w*', m[1] or ''))
    tokens = re.findall(r'##|[A-Za-z_0-9$]+|[^\s]', m[2])
    chains = []
    i = 1
    while i < len(tokens) - 1:
        if tokens[i] != '##':
            i += 1
            continue
        chain = [tokens[i - 1]]
        while i < len(tokens) - 1 and tokens[i] == '##':
            chain.append(tokens[i + 1])
            i += 2
        if all(t in params or t in _MACRO_PARTS for t in chain):
            chains.append(tuple(None if t in params else t for t in chain))
    return chains


def _source_inputs(data):
    """Read literal dependencies after line splicing and comment removal."""
    text = data.decode('latin-1').replace('\r\n', '\n').replace('\r', '\n')
    if '\0' in text or _TRIGRAPH.search(text):
        return None
    text = text.replace('\\\n', '')
    text = _COMMENTS.sub(lambda m: ' ' if m[0].startswith('/') else m[0], text)
    if '%:' in text:
        return None
    includes, pastes = [], set()
    sensitive = any(m in text for m in _PATH_MACROS)
    assigns_debug = has_line = False
    for directive, operand in _DIRECTIVE.findall(text):
        if directive == 'include':
            match = _LITERAL_INCLUDE.fullmatch(operand)
            if match is None:
                return None
            quote, angle = match.groups()
            includes.append((bool(quote), quote or angle))
        if directive in ('import', 'using', 'include_next') or (
                directive == 'pragma' and re.match(r'\s*(include_alias|hdrstop)\b', operand, re.I)):
            return None
        if directive in ('define', 'undef') and re.match(r'\s*(?:_DEBUG|NDEBUG)\b', operand):
            assigns_debug = True
        if directive == 'define' and '##' in operand:
            pastes.update(_paste_chains(operand))
        if directive == 'line':
            has_line = True
    parts = _MACRO_PARTS.intersection(re.findall(r'[A-Za-z_0-9$]+', text))
    return (includes, has_line or sensitive, has_line or (sensitive and _release_has_path_macro(text)),
            assigns_debug, pastes, parts)


def _pasted_macro(parts, pastes):
    """A pasted builtin can only be made from its own substrings."""
    parts = parts | {''}  # An empty macro argument can disappear from a paste.
    while True:
        produced = set()
        for chain in pastes:
            candidates = {''}
            for token in chain:
                operands = parts if token is None else (token,)
                candidates = {a + b for a in candidates for b in operands if not a + b or a + b in _MACRO_PARTS}
            produced.update(candidates)
        if produced.intersection(_PATH_MACROS):
            return True
        if produced <= parts:
            return False
        parts.update(produced)


def _tree_key(root, src, incdirs, arguments, toolchain_ids, parsed):
    """Hash the include closure and carry the evidence needed to relocate the key."""
    root = Path(root).resolve()
    files, seen = {}, set()
    todo = [(Path(src), ())]
    sensitive = release_sensitive = assigns_debug = False
    pastes = set()
    parts = _MACRO_PARTS.intersection(re.findall(r'[A-Za-z_0-9$]+', arguments))
    probes = {}
    while todo:
        path, parents = todo.pop()
        state = (path, parents)
        if state in seen:
            continue
        seen.add(state)
        if path not in files:
            try:
                data = path.read_bytes()
            except OSError:
                return None
            digest = A.sha(data)
            if digest not in parsed:
                parsed[digest] = _source_inputs(data)
            inputs = parsed[digest]
            if inputs is None:
                return None
            includes, uses_path, uses_release_path, assigns, uses_paste, tokens = inputs
            files[path] = digest, includes
            sensitive |= uses_path
            release_sensitive |= uses_release_path
            assigns_debug |= assigns
            pastes.update(uses_paste)
            parts.update(tokens)
        # VC5 quoted includes search the current header, then its open parents, then /I and INCLUDE.
        # Keep distinct parent chains when a header can be reached from more than one directory.
        chain = (path.parent,) + tuple(d for d in parents if d != path.parent)
        for quoted, name in files[path][1]:
            dirs = chain + incdirs if quoted else incdirs
            for directory in dirs:
                probe = (directory, name)
                if probe not in probes:
                    header = Path(os.path.abspath(directory / name))
                    probes[probe] = header if header.is_file() else None
                if probes[probe] is not None:
                    todo.append((probes[probe], chain))
                    break
            else:
                return None
    rows = {}
    for path, (digest, _) in files.items():
        try:
            name = path.relative_to(root).as_posix()
        except ValueError:
            name = path.as_posix()
        rows[name] = digest
    if pastes and _pasted_macro(parts, pastes):
        release_sensitive = sensitive = True
    return (A.digest({'files': rows, 'toolchains': sorted(set(toolchain_ids))}),
            sensitive, release_sensitive, assigns_debug)


def _toolchain_lookup_key(exe, include):
    return os.path.normcase(os.path.abspath(str(exe))).lower() + '|' + str(include or '').casefold()


_LINE_MARKER = re.compile(r'^\s*#\s*line\s+(\d+)\s+"([^"\r\n]+)"\s*$', re.M)
_SOURCE_LINE_NAME = re.compile(rb'^\s*#\s*line\s+\d+\s+"([^"\r\n]+)"', re.M)
_INCLUDE_GUARD = re.compile(rb'^\s*#\s*ifndef\s+([A-Za-z_]\w*)\s*#\s*define\s+\1\b')


def compiler_include_trace(cmd, cwd, run_options):
    """Ordered preprocessor line markers emitted by the same historical front end."""
    opts = [arg for arg in cmd[1:] if arg != '/c' and not arg.startswith('/Fo')]
    r = subprocess.run([cmd[0], '/E', *opts], **run_options)
    if r.returncode:
        raise RuntimeError('Include trace failed for %s: %s' % (cmd[-1], r.stderr[-2000:] or r.stdout[-2000:]))
    markers, paths, logical_names, guards = [], {}, set(), set()
    matches = list(_LINE_MARKER.finditer(r.stdout))
    for i, marker in enumerate(matches):
        line, filename = marker.groups()
        if filename not in paths:
            p = Path(cwd) / filename.replace('\\\\', '\\')
            try:
                path = p.resolve(strict=True)
            except OSError as error:
                if filename not in logical_names and filename.replace('\\\\', '\\') not in logical_names:
                    raise ValueError(f'Cannot resolve preprocessor marker {filename!r} in {cmd[-1]}') from error
                paths[filename] = '#line ' + filename
            else:
                if not path.is_file():
                    raise ValueError('Non-file include trace marker: %s' % path)
                paths[filename] = path.as_posix()
                data = path.read_bytes()
                logical_names.update(name.decode('latin-1') for name in _SOURCE_LINE_NAME.findall(data))
                bare = re.sub(rb'/\*.*?\*/|//[^\r\n]*', b'', data, flags=re.S)
                if _INCLUDE_GUARD.match(bare):
                    guards.add(path.as_posix())
        end = matches[i + 1].start() if i + 1 < len(matches) else len(r.stdout)
        markers.append((int(line), paths[filename], bool(r.stdout[marker.end():end].strip())))
    if not markers or markers[0][:2] != (1, (Path(cwd) / cmd[-1]).resolve().as_posix()):
        raise ValueError('Missing source marker in preprocessor trace for %s' % cmd[-1])
    return guarded_trace(markers, guards)


def guarded_trace(markers, guards):
    """Account for empty ICL guard reopens separately from the active include trace."""
    seen, reopens, active = set(), [], []
    i = 0
    while i < len(markers):
        line, path, tokens = markers[i]
        if active and line == 1 and path in seen and path in guards and active[-1][1] != path:
            j = i
            while j < len(markers) and markers[j][1] == path and not markers[j][2]:
                j += 1
            if j > i and j < len(markers) and markers[j][1] == active[-1][1]:
                reopens.append({'included': path, 'including': active[-1][1], 'return_line': markers[j][0]})
                # The return marker adds no independent edge. If it emits code,
                # leave it in the active stream instead.
                i = j + (not markers[j][2])
                continue
        seen.add(path)
        active.append((line, path))
        i += 1
    return active, reopens


class _Guard:
    """Stands in for build_engine's subprocess module: only cl.exe/icl.exe may run; optional object cache."""
    CompletedProcess = subprocess.CompletedProcess

    def __init__(self, root, cache, toolchain_ids=None, include_trace=False):
        self.root, self.cache = str(root), cache
        self.toolchain_ids = toolchain_ids or {}
        self.hits = self.misses = 0
        self.compiled = []
        self._tool = {}
        self._parsed = {}
        self.traces = {} if include_trace else None
        self.reopens = {}
        self.compilers = {}

    def _rooted(self, value):
        # Keep the prefix length. VC5 can reorder COFF symbols when its include path lengths change.
        # The tuple distinguishes a relocated path from a literal argument of identical spelling.
        suffix = value[len(self.root):]
        if (value.startswith(self.root) and (not suffix or suffix[0] in '/\\')
                and '..' not in Path(suffix).parts):
            return ('scratch', len(self.root), suffix)
        return value

    def _key(self, cmd, cwd, env):
        cwd = str(cwd)
        env = {k.upper(): v for k, v in env.items()}
        # Response files, injected flags, forced includes and PCHs can have untracked dependencies.
        if env.get('CL') or env.get('_CL_') or any(
                a.startswith(('@', '/FI', '-FI', '/Y', '-Y')) for a in cmd[1:-1]):
            return None
        if cmd[0] not in self._tool:
            self._tool[cmd[0]] = A.sha(Path(cmd[0]).read_bytes())
        passes = A.compiler_dependencies(cmd[0])
        include = env.get('INCLUDE', '')
        include_paths = include.split(';')
        includes = dict(_include_options(cmd))
        incdirs = [cmd[i][len(prefix):] for i, prefix in includes.items()] + include_paths
        incdirs = tuple(Path(os.path.abspath(Path(cwd) / p)) for p in incdirs if p)
        tc = self.toolchain_ids.get(_toolchain_lookup_key(cmd[0], include), ())
        tree = _tree_key(self.root, Path(cwd) / cmd[-1], incdirs, ' '.join(cmd[1:-1]), tc, self._parsed)
        if tree is None:
            return None

        closure, sensitive, release_sensitive, assigns_debug = tree
        # The release suites pass /D NDEBUG and use no _DEBUG flag. Ignore uses
        # behind those known inactive branches only when the closure cannot change either macro.
        defines = _plain_vc5_defines(cmd, includes)
        if defines is not None and 'NDEBUG' in defines and '_DEBUG' not in defines and not assigns_debug:
            sensitive = release_sensitive
        compiler = {Path(p).name.lower(): digest for p, digest in passes.items()}
        args = list(cmd[1:])
        compile_env = {k: env.get(k, '') for k in ('PATH', 'TEMP', 'TMP', '__COMPAT_LAYER', '_NO_DEBUG_HEAP')}
        if (not sensitive and self.root.isascii() and self._rooted(cwd) != cwd and defines is not None
                and self._tool[cmd[0]] == _VC5_SP3['cl.exe']
                and all(compiler.get(name) == digest for name, digest in _VC5_SP3.items())):
            for i, prefix in includes.items():
                args[i - 1] = (prefix, self._rooted(cmd[i][len(prefix):]))
            for i, arg in enumerate(args):
                if isinstance(arg, str) and arg.startswith('/Fo'):
                    args[i] = ('/Fo', self._rooted(arg[3:]))
            cwd = self._rooted(cwd)
            include = [self._rooted(p) for p in include_paths]
            for k in ('TEMP', 'TMP'):
                path = compile_env[k]
                if self._rooted(path) != path and Path(path).is_dir():
                    compile_env[k] = ('scratch-temp', len(path))
        return A.digest({'cmd': args, 'cwd': cwd,
                         'compiler': str(cmd[0]), 'cl': self._tool[cmd[0]], 'compiler_passes': passes,
                         'INCLUDE': include, 'compile_environment': compile_env, 'tree': closure})

    def run(self, cmd, **kw):
        exe = os.path.basename(str(cmd[0])).lower()
        if exe not in ('cl.exe', 'icl.exe'):
            raise RuntimeError('agent scratch build refuses to run %s (only cl.exe/icl.exe)' % cmd[0])
        cwd = kw.get('cwd') or os.getcwd()
        fo = os.path.join(cwd, next(a for a in cmd if str(a).startswith('/Fo'))[3:])
        src = os.path.join(cwd, str(cmd[-1]))
        self.compiled.append(os.path.basename(src))
        if self.traces is not None:
            key = Path(fo).relative_to(self.root).as_posix()
            if key in self.traces:
                raise ValueError('Duplicate include trace for %s' % key)
            self.traces[key], self.reopens[key] = compiler_include_trace(cmd, cwd, kw)
            self.compilers[key] = exe
        key = None
        # ICL output can depend on more than commands, paths and input bytes (compiler_process.py fixes the
        # known influences). Cache reuse must not hide a remaining variation from exploratory verification.
        if self.cache and exe != 'icl.exe':
            env = kw.get('env')
            key = self._key(cmd, cwd, os.environ if env is None else env)
            hit = Path(self.cache) / (key + '.obj') if key else None
            if hit and hit.exists():
                shutil.copyfile(hit, fo)
                self.hits += 1
                return subprocess.CompletedProcess(cmd, 0, json.loads(hit.with_suffix('.json').read_text())['stdout'], '')
        r = compiler_process.compile(cmd, **kw)
        self.misses += 1
        if key and r.returncode == 0 and os.path.exists(fo):
            A.atomic_bytes(Path(self.cache) / (key + '.json'), json.dumps({'stdout': r.stdout}).encode())
            A.atomic_bytes(Path(self.cache) / (key + '.obj'), Path(fo).read_bytes())
        return r


def worker(root, out, cache=None, modules=None, pin=None, tu_filter=None, include_trace=False):
    if pin:
        sys.path.insert(0, os.path.abspath(pin))
    import importlib, engverify
    engverify.ROOT = A.suites.input_path('.')
    root = os.path.abspath(root)
    combined = {'translation_units': [], 'include_dirs': []}
    toolchain_ids = {}
    from build import toolchain_env, tool
    for suite in A.suites.SUITES:
        man = A.suites.manifest(suite, root)
        combined['translation_units'] += man['translation_units']
        combined['include_dirs'] += A.external_include_dirs(man)
        for mod, cfg in man['modules'].items():
            if modules and mod not in modules:
                continue
            for tu in man['translation_units']:
                if mod not in tu.get('modules', []):
                    continue
                tc = tu.get('toolchain', {}).get(mod) or cfg['toolchain']
                cc = tu.get('compiler', {}).get(mod, cfg.get('compiler', 'cl.exe'))
                env = toolchain_env(tc, cfg.get('dx'))
                exe = tool(env, cc)
                key = _toolchain_lookup_key(exe, env.get('INCLUDE', ''))
                toolchain_ids.setdefault(key, set()).add(tc)
    guard = _Guard(root, cache, {k: sorted(v) for k, v in toolchain_ids.items()}, include_trace)
    buf = io.StringIO(); rc = 0
    with contextlib.redirect_stdout(buf):
        for suite in A.suites.SUITES:
            man = A.suites.manifest(suite, root)
            selected = [m for m in (modules or []) if m in man['modules']]
            if modules and not selected: continue
            be = importlib.import_module('build_' + suite)
            be.subprocess = guard
            be.compile_process = guard.run
            argv = ['--root', root] + [x for m in selected for x in ('--module', m)]
            if tu_filter:
                argv += ['--tu', tu_filter]
            try:
                rc |= be.main(argv) or 0
            except Exception as e:
                rc = 1; print('worker exception: %r' % (e,))
    if not guard.compiled and not rc:
        rc = 1; buf.write('No guarded historical compiler calls made.\n')
    result = {'rc': rc or 0, 'log': buf.getvalue(), 'cache': {'hits': guard.hits, 'misses': guard.misses},
              'compiled': guard.compiled}
    if guard.traces is not None:
        result['include_trace'] = guard.traces
        result['include_reopens'] = guard.reopens
        result['compilers'] = guard.compilers
    Path(out).write_text(json.dumps(result))


# ------------------------------------------------------------------------------------------------
# comparison of one function against the oracle

_PE = {}


def image_text(path):
    path = str(path)
    if path not in _PE:
        import pefile
        pe = pefile.PE(path, fast_load=True)
        ts = next(s for s in pe.sections if s.Characteristics & 0x20)
        _PE[path] = (ts.VirtualAddress, ts.get_data()[:ts.Misc_VirtualSize])
    return _PE[path]


def islands(offsets):
    out = []
    for i in offsets:
        if out and i == out[-1][1]:
            out[-1][1] += 1
        else:
            out.append([i, i + 1])
    return out


def obj_function(objpath, sym):
    """Return the named COMDAT or exact anonymous section identity used by engverify."""
    import coff
    from objmatch import patterns
    o = coff.CoffObj(Path(objpath).read_bytes())
    by = {s['index']: s for s in o.symbols}
    for i, sname, funcs, data, mask in patterns(o):
        fname = funcs[0][0] if funcs else '%s#%d' % (sname, i + 1)
        if fname == sym or A.ledgercheck.stable_symbol(Path(objpath).parent.name,Path(objpath).name,fname) == A.ledgercheck.stable_symbol(Path(objpath).parent.name,Path(objpath).name,sym):
            rel = [(va, by.get(si, {'name': '?'})['name']) for va, si, typ in o.relocs(i)]
            return o, i, data, mask, rel
    return None


def original_size(module, rva):
    p = A.ROOT / 'analysis' / 'engine_functions.json'
    key = ('_sizes', module)
    if key not in _PE:
        sizes = {}
        try:
            for f in json.loads(p.read_text())['functions']:
                if f['module'] == module:
                    sizes[int(f['rva'], 16)] = f['size']
        except (OSError, ValueError):
            pass
        _PE[key] = sizes
    return _PE[key].get(rva)


def compare(module, image, objpath, sym, rva, with_delta=True, expected_size=None):
    """Byte/instruction response of SYM in OBJPATH against the image at RVA (masked comparison like
    engverify: relocation fields are wildcards). Guidance only -- never a status."""
    got = obj_function(objpath, sym)
    if got is None:
        return {'present': False}
    o, secidx, data, mask, rel = got
    res = {'present': True, 'candidate_size': len(data), 'relocations': len(rel)}
    if rva is None:
        res['note'] = 'no expected RVA (manifest) for this module'
        return res
    trva, text = image_text(image)
    off = rva - trva
    # Accepted claims have independently verified COMDAT extents. Inventory extents
    # may coalesce an initializer stub with the following ret/body; they remain
    # useful exploratory guidance but cannot extend an existing proof's boundary.
    osize = expected_size if expected_size is not None else original_size(module, rva)
    res['original_size'] = osize
    diffs = [k for k in range(len(data)) if mask[k] and not (0 <= off + k < len(text) and text[off + k] == data[k])]
    if osize is not None and osize > len(data):
        # trailing original bytes the candidate does not cover (alignment padding excluded: int3/nop runs)
        tail = text[off + len(data):off + osize]
        pad = len(tail) - len(tail.rstrip(b'\xcc\x90'))
        diffs += list(range(len(data), osize - pad))
    prefix = 0
    for k in range(len(data)):
        if mask[k] and not (0 <= off + k < len(text) and text[off + k] == data[k]):
            break
        prefix += 1
    suffix = 0
    for k in range(len(data) - 1, -1, -1):
        if mask[k] and not (0 <= off + k < len(text) and text[off + k] == data[k]):
            break
        suffix += 1
    isl = islands(diffs)
    masked = bytes(b if m else 0 for b, m in zip(data, mask))
    res.update({'differing_bytes': len(diffs), 'first_difference': diffs[0] if diffs else None,
                'exact_prefix': prefix, 'exact_suffix': suffix, 'mismatch_island_count': len(isl),
                'mismatch_islands': isl[:24],
                'effective_output_id': A.digest([masked.hex(), [[va, s] for va, s in rel]])})
    if with_delta:
        try:
            import deltaclass as D
            size = osize or len(data)
            pa = D.insns_pe(image, rva, size, D.atlas_names(module))
            pb = D.insns_obj(o, secidx, 0, len(data))
            r = D.classify(pa, pb, asserted=True)
            res['deltaclass'] = {'class': r.get('class'), 'flags': r.get('flags')}
            from knowledge import residual
            first = diffs[0] if diffs else None
            def window(insns):
                if first is None: return []
                pos = next((i for i,x in enumerate(insns) if x.off + x.size > first), len(insns) - 1)
                return [x.l1 for x in insns[max(0,pos-2):pos+3]]
            res['residual'] = residual(res, [window(pa), window(pb)] if diffs else None)
        except Exception as e:                       # exploratory layer only
            res['deltaclass'] = {'error': repr(e)[:200]}
    if 'residual' not in res:
        from knowledge import residual
        res['residual'] = residual(res)
    return res


def delta_show(module, image, objpath, sym, rva):
    """deltaclass --show text of oracle function vs candidate object function."""
    import deltaclass as D
    got = obj_function(objpath, sym)
    if got is None or rva is None:
        return None
    o, secidx, data, mask, rel = got
    pa = D.insns_pe(image, rva, original_size(module, rva) or len(data), D.atlas_names(module))
    pb = D.insns_obj(o, secidx, 0, len(data))
    r = D.classify(pa, pb, asserted=True)
    buf = io.StringIO()
    D.show(pa, pb, r, buf)
    return {'class': r.get('class'), 'flags': r.get('flags'), 'diff': buf.getvalue()}


# ------------------------------------------------------------------------------------------------
# status helpers

def rows(status, module):
    return {(r['obj'], A.ledgercheck.stable_symbol(module,r['obj'],r['func'])): r for r in status.get(module, {}).get('results', [])}


def strict_set(status, module):
    return {k for k, r in rows(status, module).items() if r['status'] in A.STRICT}


def peer_delta(before, after, module, obj=None):
    """Strict gains / losses between two statuses of MODULE (optionally only one object)."""
    a, b = strict_set(before, module), strict_set(after, module)
    prior, current = A.ledgercheck.rows(before), A.ledgercheck.rows(after)
    for key, row in prior.items():
        if key[0] != module or row['status'] not in A.STRICT: continue
        corrected = A.ledgercheck.proof_key(key, row, current)
        if corrected != key:
            a.discard(key[1:]); a.add(corrected[1:])
    if obj:
        a = {k for k in a if k[0] == obj}
        b = {k for k in b if k[0] == obj}
    return sorted('%s!%s' % k for k in b - a), sorted('%s!%s' % k for k in a - b)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--worker', nargs=2, metavar=('ROOT', 'OUT'), required=True)
    ap.add_argument('--cache')
    ap.add_argument('--module', action='append')
    ap.add_argument('--pin')
    ap.add_argument('--tu')
    ap.add_argument('--include-trace', action='store_true')
    a = ap.parse_args(argv)
    worker(a.worker[0], a.worker[1], a.cache, a.module, a.pin, a.tu, a.include_trace)


if __name__ == '__main__':
    main(sys.argv[1:])
