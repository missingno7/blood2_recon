"""Measure LINK 5.10 ICF using small C++ inputs or existing project objects."""

import re
import struct
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / '.trial' / 'icf'
sys.path.insert(0, str(ROOT / 'scripts'))
import build
import build_all
import suites
from coff import CoffObj


def run(exe, args):
    result = subprocess.run([exe, *args], cwd=WORK, env=ENV, capture_output=True,
                            text=True, errors='replace', timeout=10)
    if result.returncode:
        raise RuntimeError(f'{args}\n{result.stdout}{result.stderr}')
    return result.stdout + result.stderr


def compile_obj(name, source, *flags):
    (WORK / f'{name}.cpp').write_text(source, encoding='ascii')
    with build.compile_slot():
        run(build.tool(ENV, 'cl'), ['/nologo', '/c', '/Fdvc50.pdb', *flags, f'{name}.cpp'])
    return name + '.obj'


def metadata(path, names):
    data = path.read_bytes()
    obj = CoffObj(data)
    symbols = {symbol['section']: symbol for symbol in obj.symbols
               if symbol['naux'] and symbol['name'].startswith('.text')}
    table = struct.unpack_from('<I', data, 8)[0]
    for symbol in obj.defined():
        name = symbol['name']
        if not any(n in name for n in names):
            continue
        index = symbol['section'] - 1
        section = obj.sections[index]
        aux = symbols[index + 1]['index'] + 1
        _, rels, lines, checksum, _, selection = struct.unpack_from('<IHHIHB', data, table + 18 * aux)
        body = obj.section_data(index).hex()
        print(f'{path.name}:{name} {section["name"]} {section["flags"]:08x} '
              f'sel={selection} storage={symbol["class"]} rel={rels} lines={lines} '
              f'sum={checksum:08x} body={body}')


def link(label, objs, names, flags=('/opt:ref,icf',), host='vc5-sp3', linker=None):
    args = ['/nologo', '/machine:ix86', '/subsystem:console', '/nodefaultlib',
            '/entry:entry', '/incremental:no', f'/map:{label}.map',
            f'/out:{label}.exe', *flags, *objs]
    if linker is None:
        with build.game_link_executable(ENV, host) as exe:
            output = run(exe, args)
    else:
        output = run(linker, args)
    by_address = {}
    for line in (WORK / f'{label}.map').read_text().splitlines():
        row = re.match(r'^\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]+).*?\s+(\S+\.obj)\s*$', line, re.I)
        if row and any(n in row[1] for n in names):
            by_address.setdefault(int(row[2], 16), []).append(f'{row[1]}@{row[3]}')
    print(label, '|'.join(','.join(group) for group in by_address.values()), output.strip())
    return list(by_address.values())


def empty_functions():
    names = ('?probe_',)
    variants = {
        'a': ('void probe_a() {}', '/O2', '/Gy'),
        'b': ('inline void probe_b() {}', '/O2', '/Gy'),
        'c': ('void probe_c() {}', '/O2', '/Gy'),
        'd': ('void probe_d() {}', '/O1', '/Gy'),
        'e': ('void probe_e() {}', '/O2', '/Gy', '/Z7'),
        'f': ('void probe_f() {}', '/O2', '/Gy', '/Zi'),
        'g': ('void probe_g() {}', '/O1', '/Gy', '/Z7'),
        'h': ('inline void probe_h() {}', '/O2', '/Gy'),
        'i': ('void probe_i() {}', '/Og', '/Oy', '/Ob0'),
    }
    for key, (body, *flags) in variants.items():
        obj = compile_obj(key, body + f'\nvoid (*ptr_{key})() = probe_{key};\n', *flags)
        metadata(WORK / obj, names)
    refs = '\n'.join(f'extern void (*ptr_{key})();' for key in variants)
    calls = '\n'.join(f'    ptr_{key}();' for key in variants)
    entry = compile_obj('entry', refs + '\nextern "C" void entry() {\n' + calls + '\n}\n', '/O2')
    objects = [v + '.obj' for v in variants]
    lib = build.tool(ENV, 'lib')
    run(lib, ['/nologo', '/out:hf.lib', 'h.obj', 'f.obj'])
    run(lib, ['/nologo', '/out:fh.lib', 'f.obj', 'h.obj'])
    direct_groups = link('direct', [entry, *objects], names)
    assert sorted(map(len, direct_groups)) == [1, 2, 2, 4], direct_groups
    link('reverse', [entry, *reversed(objects)], names)
    link('stock', [entry, *objects], names, host='stock')
    direct = [obj for obj in objects if obj not in ('f.obj', 'h.obj')]
    link('archive', [entry, *direct, 'hf.lib'], names, ['/opt:ref,icf', '/verbose'])
    link('archive_reverse', [entry, *direct, 'fh.lib'], names, ['/opt:ref,icf', '/verbose'])
    reverse_calls = '\n'.join(f'    ptr_{key}();' for key in reversed(variants))
    reverse_entry = compile_obj('reverse_entry', refs + '\nextern "C" void entry() {\n' + reverse_calls + '\n}\n', '/O2')
    link('archive_request_reverse', [reverse_entry, *direct, 'hf.lib'], names, ['/opt:ref,icf', '/verbose'])
    link('debug', [entry, *objects], names, ['/opt:ref,icf', '/debug'])
    no_icf = link('noicf', [entry, *objects], names, ['/opt:ref,noicf'])
    assert len(no_icf) == len(objects), no_icf
    for passes in range(4):
        link(f'passes_{passes}', [entry, *objects], names, [f'/opt:ref,icf,{passes}'])
    try:
        link('equals_syntax', [entry, *objects], names, ['/opt:ref,icf=2'])
    except RuntimeError as error:
        if 'LNK1117' not in str(error):
            raise
        print(str(error).splitlines()[-1])
    for version in ('msvc5_link_ce_beta1_7255', 'msvc5_link_ce200_7351'):
        exe = Path(ENV['B2_TOOLS']) / version / 'bin' / 'link.exe'
        if exe.is_file():
            link(version, [entry, *objects], names, linker=str(exe))


def relocations():
    names = ('?probe_',)
    obj = compile_obj('relocs', '''
int target_a = 7;
int target_b = 7;
int probe_a() { return target_a; }
int probe_b() { return target_a; }
int probe_c() { return target_b; }
int probe_d() { return 7; }
extern "C" int entry() { return 0; }
int (*pointers[])() = { probe_a, probe_b, probe_c, probe_d };
''', '/O2', '/Gy')
    metadata(WORK / obj, names)
    groups = link('relocs', [obj], names, ['/opt:ref,icf', '/include:?pointers@@3PAP6AHXZA'])
    assert sorted(map(len, groups)) == [1, 1, 2], groups


def relocation_count():
    # The array offset and the fixed address have the same encoded value.
    # These inputs are linked for inspection and never executed.
    names = ('?probe_',)
    obj = compile_obj('count', """
int values[1025];
int probe_array() { return values[1024]; }
int probe_address() { return *reinterpret_cast<int*>(0x1000); }
extern "C" int entry() { return probe_array() ^ probe_address(); }
""", '/O2', '/Gy', '/Ob0')
    metadata(WORK / obj, names)
    groups = link('count', [obj], names)
    assert len(groups) == 2, groups


def visibility():
    names = ('?probe_',)
    obj = compile_obj('visibility', """
void probe_external() {}
static void probe_private() {}
static inline void probe_static_inline() {}
inline void probe_external_inline() {}
void (*private_callback)() = probe_static_inline;
void (*external_callback)() = probe_external_inline;
extern "C" void entry() {
    probe_external();
    probe_private();
    private_callback();
    external_callback();
}
""", '/O2', '/Gy', '/Ob0')
    metadata(WORK / obj, names)
    groups = link('visibility', [obj], names)
    assert sorted(map(len, groups)) == [1, 1, 2], groups


def alignment():
    names = ('?probe_',)
    objects = []
    for key, flag in [('aligned', '/O2'), ('unaligned', '/O1'), ('peer', '/O1')]:
        source = f'int probe_{key}(int x, int y) {{ return ((x+1)*3)^(x<<4); }}'
        obj = compile_obj('align_' + key, source, flag, '/Gy')
        metadata(WORK / obj, names)
        objects.append(obj)
    entry = compile_obj('align_entry', """
extern int probe_aligned(int,int), probe_unaligned(int,int), probe_peer(int,int);
extern "C" int entry(int a, int b) {
    return probe_aligned(a,b) ^ probe_unaligned(a,b) ^ probe_peer(a,b);
}
""", '/O2')
    groups = link('align', [entry, *objects], names)
    assert sorted(map(len, groups)) == [1, 2], groups


def text_section(path):
    data = path.read_bytes()
    pe, = struct.unpack_from('<I', data, 60)
    header = pe + 24 + struct.unpack_from('<H', data, pe + 20)[0]
    assert data[header:header+8].rstrip(b'\x00') == b'.text', path
    _, _, size, offset = struct.unpack_from('<4I', data, header+8)
    return data[offset:offset+size]


def symbol_groups(path):
    groups = defaultdict(list)
    for line in path.read_text().splitlines():
        match = re.match(r'^\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]+)\s+f\s+(?:i\s+)?(\S+)', line, re.I)
        if match:
            groups[int(match[2], 16)].append((match[1], match[3]))
    return {tuple(sorted(items)) for items in groups.values() if len(items) > 1}


def relink(name):
    source = ROOT / 'build' / 'game' / 'work' / name
    env = dict(build.toolchain_env('msvc5_sp3', 'dx6sdk'))
    env['LIB'] = str(source) + ';' + env['LIB']
    if name.endswith('.ren'):
        cfg = suites.manifest(build_all.SUITE[name])['modules'][name]
        env['LIB'] += ';' + build.toolchain_env(cfg['toolchain'], cfg.get('dx'))['LIB']
    rows = (source / 'link.rsp').read_text().splitlines()
    inputs = [re.sub(r'^"[A-Z]:[^"]*?(?=\\build\\game\\work\\)', lambda _: '"'+str(ROOT), row, flags=re.I)
              for row in rows if not row.lower().startswith(('/map:', '/out:', '/implib:', '/opt:'))]
    oracle = text_section(Path(env['BLOOD2_ORACLE_ROOT']) / 'assets' / 'b2.1' / name)
    before = None
    for variant, option, host in (('default', '/opt:ref,icf', 'vc5-sp3'), ('p0', '/opt:ref,icf,0', 'vc5-sp3'),
                                  ('p1', '/opt:ref,icf,1', 'vc5-sp3'), ('p2', '/opt:ref,icf,2', 'vc5-sp3'),
                                  ('p3', '/opt:ref,icf,3', 'vc5-sp3'), ('stock', '/opt:ref,icf', 'stock')):
        dest = WORK / 'links' / name / variant
        dest.mkdir(parents=True, exist_ok=True)
        image, mapfile = dest / name, dest / 'output.map'
        response = dest / 'link.rsp'
        response.write_text('\n'.join([*inputs, option, f'/map:"{mapfile}"', f'/out:"{image}"',
                                      f'/implib:"{dest / "output.lib"}"']) + '\n')
        with build.game_link_executable(env, host) as linker:
            result = subprocess.run([linker, '@'+str(response)], cwd=source, env=env,
                                    capture_output=True, text=True, timeout=10)
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)
        groups = symbol_groups(mapfile)
        code = text_section(image)
        before = (groups, code) if before is None else before
        positional = sum(a == b for a, b in zip(code, oracle))
        print(f'{name:12} {variant:7} raw_text={len(code):6} equal_original={positional:6} '
              f'shared_groups={len(groups):3} delta_to_default={len(groups ^ before[0]):3} '
              f'text_equal_to_default={code == before[1]}')


if __name__ == '__main__':
    if len(sys.argv) > 1:
        for name in sys.argv[1:]:
            relink(name)
    else:
        WORK.mkdir(parents=True, exist_ok=True)
        ENV = dict(build.toolchain_env('msvc5_sp3', None), TMP=str(WORK), TEMP=str(WORK))
        empty_functions()
        visibility()
        alignment()
        relocations()
        relocation_count()
