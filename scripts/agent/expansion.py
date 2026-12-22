"""Did an include change alter what the unchanged lines of a source file mean?

The syntax gate finds macros that could expand to asm, pragmas or other protected constructs. When a file's includes
change, such a macro might bind to another definition. This module answers that by measurement: the unit's own
historical compiler preprocesses it before and after, in every build configuration that contains the file, and every
unchanged source line must produce the same tokens. Lines that changed may not mention any of those macros at all.

ordinary() answers the question for a new or changed macro call itself: does it expand to ordinary code everywhere?
An ASSERT of a release build expands to nothing.

absent() answers it for a header that another program starts to include: a declspec that only stands in a macro nobody
calls there never reaches that program's compiler.
"""
import difflib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import suites

MARKER = re.compile(r'^#line (\d+)(?: "([^"]*)")?\s*$')
WORD = re.compile(r'[A-Za-z_$][\w$]*', re.ASCII)


def command(man, tu, module, root):
    import vc5phase
    return vc5phase._cmdline(man, tu, module, root=str(root), exact=True)


def preprocess(root, man, tu, module):
    """The preprocessed text of one unit in one configuration, compiled from its own directory like the builds do."""
    env, cmd = command(man, tu, module, root)
    source = Path(root) / tu['source']
    r = subprocess.run([cmd[0], '/E', *cmd[1:], source.name], env=env, cwd=source.parent, capture_output=True, text=True,
                       encoding='latin-1')
    if r.returncode:
        raise ValueError('preprocessing %s for %s failed: %s' % (tu['source'], module, (r.stderr or r.stdout)[-300:].strip()))
    return r.stdout


def lines_of(text, path, cwd):
    """{source line: [its expansion at each inclusion]} for PATH in preprocessed TEXT."""
    path, known, out = os.path.normcase(os.path.realpath(path)), {}, {}
    line, inside = 0, False
    for raw in text.split('\n'):
        marker = MARKER.match(raw.strip())      # VC5 indents a marker inside an indented macro call
        if marker:
            line = int(marker[1])
            if marker[2] is not None:
                name = marker[2]
                if name not in known:
                    known[name] = os.path.normcase(os.path.realpath(os.path.join(cwd, name.replace('\\\\', '\\')))) == path
                inside = known[name]
            continue
        if inside and raw.strip():
            out.setdefault(line, []).append(' '.join(raw.split()))
        line += 1
    return out


def difference(before, after, old, new, risky):
    """Why the unchanged lines of BEFORE and AFTER cannot be shown to mean the same ('' = shown). OLD/NEW: lines_of."""
    a, b = before.splitlines(), after.splitlines()
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
        if tag != 'equal':
            for text in a[i1:i2] + b[j1:j2]:
                words = set(WORD.findall(text)) & risky
                if words:
                    return 'a changed line uses %s' % ', '.join(sorted(words))
            continue
        for i, j in zip(range(i1, i2), range(j1, j2)):
            if old.get(i + 1) != new.get(j + 1):
                return 'line %d now expands to %r, before %r' % (j + 1, new.get(j + 1), old.get(i + 1))
    return ''


def call_lines(text, words):
    """Lines (from 1) that mention one of WORDS, with the lines up to the closing bracket of the macro call."""
    out, lines = set(), text.splitlines()
    for n, line in enumerate(lines):
        if words & set(WORD.findall(line)):
            depth = 0
            for k in range(n, len(lines)):
                out.add(k + 1)
                depth += lines[k].count('(') - lines[k].count(')')
                if depth <= 0:
                    break
    return out


def ordinary(rel, after, words, special, root, consumers):
    """'' when the lines of REL that use the macros WORDS expand to ordinary code, without any of the SPECIAL words and
    without a pragma, in every build configuration; otherwise the reason. Anything that cannot be measured is a reason."""
    root = Path(root)
    if (root / rel).read_bytes() != after:
        return 'the tree does not hold the submitted text'
    import agentlib
    wanted = call_lines(after.decode('latin-1'), set(words))
    jobs = [(man, t, module) for s, man in ((s, suites.manifest(s, root)) for s in suites.SUITES) for t in man['translation_units']
            if (s, agentlib.tu_key(t)) in consumers for module in t['modules']]
    if not jobs or not wanted:
        return 'no build configuration contains the macro call'

    def one(job):
        man, tu, module = job
        seen = lines_of(preprocess(root, man, tu, module), root / rel, (root / tu['source']).parent)
        if not seen:
            return '%s emits no line of the file' % module
        for n in sorted(wanted):
            for text in seen.get(n, ()):
                found = set(WORD.findall(text)) & set(special) or '#pragma' in text and {'#pragma'}
                if found:
                    return '%s: line %d expands to %s' % (module, n, ', '.join(sorted(found)))
        return ''
    try:
        with ThreadPoolExecutor(8) as pool:
            return next((r for r in pool.map(one, jobs) if r), '')
    except (OSError, ValueError) as error:
        return str(error)


def absent(rel, data, word, root, consumers, modules):
    """'' when WORD does not occur in anything the source tree contributes to the preprocessed units that contain REL in the
    builds MODULES; otherwise the reason. Anything that cannot be measured is a reason."""
    root = Path(root)
    if (root / rel).read_bytes() != data:
        return 'the tree does not hold the submitted text'
    import agentlib
    jobs = [(man, t, module) for s, man in ((s, suites.manifest(s, root)) for s in suites.SUITES) for t in man['translation_units']
            if (s, agentlib.tu_key(t)) in consumers for module in t['modules'] if module in modules]
    if {module for _, _, module in jobs} != set(modules):
        return 'not every build that gains the file has a unit to measure'
    ours = os.path.normcase(os.path.realpath(root / 'src')) + os.sep

    def one(job):
        man, tu, module = job
        cwd, inside, mapped = (root / tu['source']).parent, True, False
        for raw in preprocess(root, man, tu, module).split('\n'):
            marker = MARKER.match(raw.strip())
            if marker:
                if marker[2] is not None:
                    name = os.path.normcase(os.path.realpath(os.path.join(cwd, marker[2].replace('\\\\', '\\'))))
                    inside = name.startswith(ours)
                    mapped |= name == os.path.normcase(os.path.realpath(root / tu['source']))
            elif inside and word in WORD.findall(raw):
                return '%s: %s contains %s' % (module, tu['source'], word)
        return '' if mapped else '%s: the lines of %s are not recognized' % (module, tu['source'])        # the markers must be understood
    try:
        with ThreadPoolExecutor(8) as pool:
            return next((r for r in pool.map(one, jobs) if r), '')
    except (OSError, ValueError) as error:
        return str(error)


def proof(rel, before, after, risky, base, root, consumers):
    """'' when every configuration of REL in CONSUMERS {(suite, TU key)} keeps its unchanged lines' expansions between
    the trees BASE and ROOT; otherwise the reason. Anything that cannot be measured is a reason."""
    base, root = Path(base), Path(root)
    if (base / rel).read_bytes() != before or (root / rel).read_bytes() != after:
        return 'the trees do not hold the compared texts'
    import agentlib
    jobs = []
    for suite in suites.SUITES:
        old_man, new_man = suites.manifest(suite, base), suites.manifest(suite, root)
        old_tus = {agentlib.tu_key(t): t for t in old_man['translation_units']}
        for t in new_man['translation_units']:
            key = agentlib.tu_key(t)
            if (suite, key) not in consumers:
                continue
            for module in t['modules']:
                if module not in old_tus.get(key, {}).get('modules', ()):
                    return '%s is new in %s' % (key, module)
                jobs.append((old_man, old_tus[key], new_man, t, module))
    if not jobs:
        return 'no build configuration contains the file'
    texts = before.decode('latin-1'), after.decode('latin-1')

    def one(job):
        old_man, old_tu, new_man, new_tu, module = job
        sides = []
        for tree, man, tu in ((base, old_man, old_tu), (root, new_man, new_tu)):
            sides.append(lines_of(preprocess(tree, man, tu, module), tree / rel, (tree / tu['source']).parent))
        if not sides[0] or not sides[1]:
            return '%s emits no line of the file' % module
        reason = difference(*texts, *sides, risky)
        return reason and '%s: %s' % (module, reason)
    try:
        with ThreadPoolExecutor(8) as pool:
            return next((r for r in pool.map(one, jobs) if r), '')
    except (OSError, ValueError) as error:
        return str(error)
