"""Build receipts and opt-in comparison of staged historical programs.

  python scripts/historical_build.py
  python scripts/historical_build.py --against PREVIOUS_BUILD.json
"""
import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
from functools import lru_cache
from pathlib import Path

import pefile

import build
from coff import CoffObj
import pecompare
import suites

ROOT = Path(__file__).resolve().parents[1]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def digest(path):
    return sha(path.read_bytes())


@lru_cache(maxsize=None)
def tool_facts(path):
    path = Path(path)
    pe = pefile.PE(str(path), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_RESOURCE']])
    fixed = getattr(pe, 'VS_FIXEDFILEINFO', [])
    version = None
    if fixed:
        ms, ls = fixed[0].FileVersionMS, fixed[0].FileVersionLS
        version = '.'.join(map(str, (ms >> 16, ms & 65535, ls >> 16, ls & 65535)))
    elif path.name.lower() in ('icl.exe', 'mcpcom.exe') and 'intel_cc_3.0_p98309' in path.parts:
        version = '3.0 P98309'
    return {'version': version, 'sha256': digest(path)}


def resource_payloads(image):
    def walk(directory, keys):
        for entry in directory.entries:
            path = keys + [str(entry.name) if entry.name is not None else entry.id]
            if hasattr(entry, 'directory'):
                yield from walk(entry.directory, path)
            else:
                data = entry.data.struct
                yield path, image.get(data.OffsetToData, data.Size), data.CodePage

    root = getattr(image.pe, 'DIRECTORY_ENTRY_RESOURCE', None)
    return {json.dumps(key): (data, code_page) for key, data, code_page in walk(root, [])} if root else {}


def ignored_fields(image):
    pe = image.pe
    fields = {'coff_timestamp': pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp'),
              'checksum': pe.OPTIONAL_HEADER.get_field_absolute_offset('CheckSum')}
    export = getattr(pe, 'DIRECTORY_ENTRY_EXPORT', None)
    if export:
        fields['export_timestamp'] = export.struct.get_field_absolute_offset('TimeDateStamp')
    for i, debug in enumerate(getattr(pe, 'DIRECTORY_ENTRY_DEBUG', [])):
        fields[f'debug_timestamp_{i}'] = debug.struct.get_field_absolute_offset('TimeDateStamp')

    def visit(directory, path):
        fields[path] = directory.struct.get_field_absolute_offset('TimeDateStamp')
        for i, entry in enumerate(directory.entries):
            if hasattr(entry, 'directory'):
                visit(entry.directory, f'{path}/{i}')

    if hasattr(pe, 'DIRECTORY_ENTRY_RESOURCE'):
        visit(pe.DIRECTORY_ENTRY_RESOURCE, 'resource_timestamp')
    return fields


def image_identity(image):
    return {
        'sha256': sha(image.data),
        'comparison_sha256': sha(pecompare.normalized(image)),
        'metadata': {name: image.data[offset:offset + 4].hex()
                     for name, offset in ignored_fields(image).items()},
    }


LINKER_510 = 2      # Rich header product of LINK 5.10; the build number is in the low word


def without_linker_build(data):
    """(headers and sections, linker build): the file without the build number that LINK 5.10 writes into its Rich header.

    The Rich block is encoded with a key made from its contents, and the PE header follows it, so another build number
    changes the whole block and can move the header. Everything is decoded and compared at its own offset from the PE
    signature; any other record, a byte in the gap or a changed header field stays a difference."""
    new = struct.unpack_from('<I', data, 0x3c)[0]
    end = data.find(b'Rich', 0x80, new)
    if end < 0:
        return data, None
    key = struct.unpack_from('<I', data, end + 4)[0]
    words = [struct.unpack_from('<I', data, i)[0] ^ key for i in range(0x80, end, 4)]
    if words[:4] != [0x536e6144, 0, 0, 0] or any(data[end + 8:new]):
        return data, None
    build, records = None, []
    for ident, count in zip(words[4::2], words[5::2]):
        if ident >> 16 == LINKER_510:
            build, ident = ident & 0xffff, LINKER_510 << 16
        records.append((ident, count))
    size = struct.unpack_from('<I', data, new + 24 + 60)[0]
    head = bytes(data[new:size]).rstrip(b'\0')
    return (bytes(data[:0x3c]) + bytes(data[0x40:0x80]), records, head, bytes(data[size:])), build


def compare_images(original, candidate):
    fields = ignored_fields(original)
    changed = [name for name, off in fields.items()
               if original.data[off:off + 4] != candidate.data[off:off + 4]]
    exact = original.data == candidate.data
    images = original, candidate
    normalized = [pecompare.normalized(image) for image in images]
    state = 'different'
    if exact:
        state = 'exact'
    elif normalized[0] == normalized[1]:
        state = 'equal except timestamps and checksum' if 'checksum' in changed else 'equal except timestamps'
    stripped = [without_linker_build(data) for data in normalized]
    builds = [build for _, build in stripped]
    if state == 'different' and None not in builds and stripped[0][0] == stripped[1][0]:
        state = 'equal except timestamps and linker build number'
    sections = {}
    for name in sorted(original.sections.keys() | candidate.sections.keys()):
        pair = [image.sections.get(name) for image in (original, candidate)]
        raw = [image.sec_bytes(section) if section is not None else None for image, section in zip(images, pair)]
        stable = [data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData] if s is not None else None
                  for data, s in zip(normalized, pair)]
        sections[name] = {
            'equal_raw': raw[0] == raw[1],
            'equal_excluding_metadata': stable[0] == stable[1],
            'sha256': [sha(data) if data is not None else None for data in raw],
            'rva_size_flags': [[s.VirtualAddress, s.Misc_VirtualSize, s.Characteristics] if s is not None
                               else None for s in pair],
        }
    a, b = resource_payloads(original), resource_payloads(candidate)
    resources = {}
    for key in sorted(a.keys() | b.keys()):
        pair = [values.get(key) for values in (a, b)]
        resources[key] = {'equal': pair[0] == pair[1],
                          'payload_equal': key in a and key in b and a[key][0] == b[key][0],
                          'entries': [
            {'size': len(entry[0]), 'sha256': sha(entry[0]), 'code_page': entry[1]} if entry else None
            for entry in pair]}
    return {'result': state, 'original_sha256': sha(original.data),
            'metadata_differences': changed if state != 'different' else None,
            'image_headers_equal_excluding_metadata': (
                normalized[0][:original.hdr('SizeOfHeaders')] == normalized[1][:candidate.hdr('SizeOfHeaders')]),
            'linker_builds': builds,
            'rich_equal': ((original.pe.parse_rich_header() or {}).get('values') ==
                           (candidate.pe.parse_rich_header() or {}).get('values')),
            'headers': {f: [original.hdr(f), candidate.hdr(f)] for f in pecompare.HDR_FIELDS
                        if original.hdr(f) != candidate.hdr(f)},
            'imports_equal': original.imports() == candidate.imports(),
            'exports_equal': original.exports() == candidate.exports(),
            'sections': sections, 'resources': resources}


def write_json(path, data):
    temporary = path.with_suffix('.tmp')
    temporary.write_text(json.dumps(data, indent=2) + '\n', encoding='utf-8')
    temporary.replace(path)


def source_revision():
    def git(*args):
        return subprocess.check_output(['git', *args], cwd=ROOT, text=True)
    paths = git('ls-files', '-z', '--cached', '--others', '--exclude-standard', '--',
                'src', 'scripts', 'tools', 'recon/manifests').split('\0')
    inputs = hashlib.sha256()
    for name in sorted(set(filter(None, paths))):
        source = ROOT / name
        if source.is_file():
            inputs.update(name.encode('utf-8') + b'\0' + bytes.fromhex(digest(source)))
    return {'commit': git('rev-parse', 'HEAD').strip(), 'input_tree_sha256': inputs.hexdigest(),
            'working_tree_dirty': bool(git('status', '--porcelain', '--untracked-files=normal'))}


def map_libraries(path):
    # VC5 public symbol rows end in "library:member.obj" or "object.obj".
    text = path.read_text(errors='replace')
    return {match.casefold() + '.lib' for match in
            re.findall(r'(?m)^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+.*\s([\w.\-$]+):\S+\s*$', text, re.I)}


class BuildRecord:
    def __init__(self, out):
        self.out = out
        self.data = {'source': source_revision(), 'programs': {}}
        self.tools = Path(os.environ.get('B2_TOOLS') or build.toolchain_env('msvc5_sp3', None)['B2_TOOLS'])

    def portable(self, value):
        text = str(value).replace('\\', '/')
        for folder, label in ((ROOT, '.'), (self.tools, '$B2_TOOLS')):
            text = re.sub(re.escape(folder.as_posix()), lambda _: label, text, flags=re.I)
        return text

    def artifact(self, path):
        return {'path': self.portable(path), 'sha256': digest(path)}

    def add(self, name, problem, image, work, dx=None, host='stock', shared=None, compile_commands=()):
        programs = self.data['programs']
        if problem:
            programs[name] = {'status': 'failed', 'problem': self.portable(problem)}
            return
        mapfile, = work.glob('*.map')
        env = build.toolchain_env('msvc5_sp3', dx)
        rsp = (work / 'link.rsp').read_text()
        flags = [token.replace('"', '') for token in re.findall(r'(?:[^\s"]|"[^"]*")+', rsp)]
        libdirs = [Path(arg[9:].strip('"')) for arg in flags if arg.lower().startswith('/libpath:')]
        roots = [work, *libdirs, *map(Path, env['LIB'].split(';'))]
        if name.endswith('.ren'):
            roots += list(map(Path, build.toolchain_env('intel_cc_3.0', dx)['LIB'].split(';')))
        explicit = [arg for arg in flags if not arg.startswith('/') and arg.lower().endswith('.lib')]
        libraries = {}
        archive_commands = {}
        objects = set(work.rglob('*.obj'))
        implicit = set()
        for path in objects:
            obj = CoffObj(path.read_bytes())
            for index, section in enumerate(obj.sections):
                if section['name'] == '.drectve':
                    implicit.update(name.decode('ascii').lower().removesuffix('.lib') + '.lib'
                                    for name in re.findall(rb'[-/]defaultlib:"?([\w.\-$]+)',
                                                           obj.section_data(index), re.I))
        suppressed = {arg.partition(':')[2].lower() for arg in flags
                      if arg.lower().startswith('/nodefaultlib:')}
        for arg in [*explicit, *sorted(map_libraries(mapfile) | (implicit - suppressed))]:
            file = Path(arg)
            found = (file if file.is_absolute() and file.is_file() else
                     next((root / file for root in roots if (root / file).is_file()), None))
            if found:
                key = self.portable(found).casefold()
                libraries[key] = self.artifact(found)
                libraries[key]['distribution'] = (found.relative_to(self.tools).parts[0]
                                                  if found.is_relative_to(self.tools) else 'project build')
                if shared and found.parent in (shared / 'barelist', shared / 'ltguimgr'):
                    objects.update(found.parent.rglob('*.obj'))
                    logs = (('compile.log', 'archive.log') if found.parent.name == 'barelist'
                            else ('commands.log',))
                    archive_commands[found.name.lower()] = {
                        log: self.portable((found.parent / log).read_text(errors='replace'))
                        for log in logs if (found.parent / log).is_file()
                    }
            else:
                libraries[arg] = {'unresolved': True}

        log = (work / 'build.log').read_text(encoding='utf-8', errors='replace')
        full_commands = work / 'compile_commands.json'
        if full_commands.exists():
            compile_commands = json.loads(full_commands.read_text(encoding='utf-8'))
        tools = {Path(cmd[0]) for cmd in compile_commands}
        tools.update(Path(build.tool(env, tool)) for tool in ('link', 'lib', 'cl', 'rc', 'cvtres'))
        for tool in list(tools):
            siblings = {'cl.exe': ('c1.dll', 'c1xx.dll', 'c2.exe'),
                        'icl.exe': ('mcpcom.exe',), 'rc.exe': ('rcdll.dll',)}
            tools.update(p for name in siblings.get(tool.name.lower(), ())
                         if (p := tool.with_name(name)).is_file())
        if host == 'vc5-sp3':
            tools.add(Path(env['MSVC_ROOT']) / 'VC/REDIST/msvcrt.dll')
        artwork = {}
        if name == 'Client.exe':
            from link.pictures import NAMES, OUT
            artwork = {picture: digest(OUT / picture) if (OUT / picture).is_file() else None
                       for picture in NAMES}
        programs[name] = {
            'status': 'built', 'output': self.portable(image),
            **image_identity(pecompare.Image(image)),
            'map': self.artifact(mapfile), 'link_host': host,
            'tools': {self.portable(p): tool_facts(p) for p in sorted(tools)},
            'libraries': list(libraries.values()),
            'compile_commands': [[self.portable(arg) for arg in cmd] for cmd in compile_commands],
            'link_response': self.portable(rsp),
            'archive_responses': {p.name: self.portable(p.read_text()) for p in sorted(work.glob('*.rsp'))
                                  if p.name != 'link.rsp'},
            'archive_commands': archive_commands,
            'other_tool_commands': [self.portable(line) for line in log.splitlines()
                                    if re.match(r'^"?[A-Za-z]:.*\.(exe|EXE)"? ', line)],
            'objects': [self.artifact(p) for p in sorted(objects)],
            'resources': [self.artifact(p) for p in sorted(work.rglob('*.res'))],
            'artwork': artwork,
            'comparison': {'result': 'pending'},
        }

    def write(self, elapsed):
        self.data['elapsed_seconds'] = round(elapsed, 2)
        write_json(self.out / 'BUILD.json', self.data)


def main(argv=None):
    from measure import TARGETS
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--against', type=Path, help='also compare the previous build receipt')
    args = parser.parse_args(argv)
    path = ROOT / 'build/game/BUILD.json'
    receipt = json.loads(path.read_text(encoding='utf-8'))
    previous = json.loads(args.against.read_text(encoding='utf-8'))['programs'] if args.against else {}
    game = {target[0]: Path(target[4]).relative_to(ROOT) for target in TARGETS}
    failed = False
    for name, row in receipt['programs'].items():
        if row['status'] != 'built':
            failed = True
            continue
        candidate = pecompare.Image(ROOT / row['output'])
        if sha(candidate.data) != row['sha256']:
            raise SystemExit(f'{name}: staged file changed after build')
        oracle = Path(suites.input_path(game.get(name, Path('assets/b2.1') / name)))
        try:
            row['comparison'] = compare_images(pecompare.Image(oracle), candidate)
        except FileNotFoundError:
            row['comparison'] = {'result': 'original missing'}
            failed = True
        if args.against:
            before = previous.get(name, {})
            row['repeat'] = ('exact' if before.get('sha256') == row['sha256'] else
                             'equal except timestamp/checksum fields'
                             if before.get('comparison_sha256') == row['comparison_sha256'] else
                             'different' if 'sha256' in before else 'previous output missing')
            row['repeat_metadata_differences'] = [
                field for field, value in row['metadata'].items()
                if field in before.get('metadata', {}) and before['metadata'][field] != value]
            failed |= row['repeat'] in ('different', 'previous output missing')
        print(f"{name:<16} {row['comparison']['result']}" +
              (f" | repeat: {row['repeat']}" if args.against else ''))
    write_json(path, receipt)
    return int(failed)


if __name__ == '__main__':
    raise SystemExit(main())
