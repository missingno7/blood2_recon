"""OURS bounded DE_Msg resource component for the unchanged all-eight publication funnel.

The adapted RC carries BINARY_GUIDED dialogs and native DirectEngine wording.
Init.cpp is the authentic empty Jupiter TU; implementation comes from Microsoft CRT.
No native code match is claimed or manufactured from the diagnostic raw .text comparison.
"""
import json
import subprocess
from pathlib import Path

import agentlib as A
import resource_gate as R
import coff
from build import toolchain_env, tool

COMPONENT = 'DE_Msg'
MODULE = 'DE_Msg.dll'
SOURCE_DIR = A.suites.source_component('de_msg')
MANIFEST = A.suites.manifest_path('de_msg').relative_to(A.ROOT).as_posix()
ORACLE = 'assets/b2.1/DE_Msg.dll'
ORACLE_SHA = '9e3635d7320d1e732d741658a3eb6e6d11facedc42c2a255623f69c602a684a5'
SEED_DIR = 'assets/external/jupiter_jsj2008/runtime/winbuild/ltmsg'
SOURCE_HASHES = {
    'Lang/EN/ltmsg.rc': 'ff3ac55e9136185cc6625b424ffb51dbc53d1697a7b44a46447675dd38e96064',
    'resource.h': 'be9c11c870f887f0a0881279117b59b092ba0a14b74062dbedf5b536ffec40c9',
    'Init.cpp': '42828b3c36a59d356553afe7b268f47a961be1415e5d640879686140175c6a6e',
}
RC_NAME = 'Lang/EN/ltmsg.rc'
OLD_RC_INCLUDE = b'#include "..\\..\\resource.h"'
MAPPED_RC_INCLUDE = b'#include "resource.h"'
ANCESTRY_HASHES = dict(SOURCE_HASHES, **{
    'Lang/EN/ltmsg.rc': '78434d8d1468d425d6ad70d09593ef8e139584d24513ae3d56d0974470abdbc4',
})
EXPECTED = {
    (5, 130, 1033): (708, 'b20f03ed5b7e6f381534ce71b98a181c77584f5dfb6b281b616992ff0208045d'),
    (5, 131, 1033): (370, '01c425a9543e3bb32e817baa18ea50e436a3e217f0be0d0329b8a3510a64edf6'),
    (5, 139, 1033): (182, '498cb1782b9936160bf92781dfba4121bd5e807647efb36fd6a725371ff56001'),
    (6, 1, 1033): (882, 'e2e68d4f125230feaea971fd9b75b52e01307232a07ce50b968b832c93c5e5a9'),
    (6, 2, 1033): (144, '9507e2658a8168d4aac972bcb4c271df97030da34a3bf0af8144fda7a682dc11'),
    (6, 3, 1033): (92, '0ff0948fb2916d73cfbe72dc2daaaaf195048ff9eae1b5d2e1ce668dfdfd6765'),
    (6, 5, 1033): (446, '012c5ef59730dcb09f496ff5015495d059232efa5c6c35cdbc94398d2e0cbb13'),
    (6, 6, 1033): (498, 'af8126fdb10a76eb524b871e5c8fe40fdf4d0a163a792287b61425a547fbda33'),
}
CL_FLAGS = ['/nologo', '/MT', '/W3', '/O2', '/D', 'WIN32', '/D', 'NDEBUG',
            '/D', '_WINDOWS', '/D', '_MBCS']
INIT_DIRECTIVES = b'-defaultlib:LIBCMT -defaultlib:OLDNAMES '


def source_payload(winner):
    directory = Path(winner).resolve()
    if not directory.is_dir():
        raise ValueError('DE_Msg resource winner must be a source directory')
    result = {}
    for name, digest in SOURCE_HASHES.items():
        path = directory / name
        if not path.is_file() or not path.resolve().is_relative_to(directory):
            raise ValueError('Missing or external DE_Msg source: ' + name)
        data = path.read_bytes()
        pinned = data
        if (name == RC_NAME and SOURCE_DIR != Path(A.suites.LEGACY_COMPONENT_MANIFESTS['de_msg']).parent.as_posix()
                and data.count(MAPPED_RC_INCLUDE) == 1):
            pinned = data.replace(MAPPED_RC_INCLUDE, OLD_RC_INCLUDE)
        if A.sha(pinned) != digest:
            raise ValueError('Reviewed DE_Msg source identity differs: ' + name)
        result[SOURCE_DIR + '/' + name] = data
    return result


def native_resources():
    path = Path(A.suites.input_path(ORACLE))
    if A.sha(path.read_bytes()) != ORACLE_SHA:
        raise RuntimeError('DE_Msg resource oracle identity differs')
    resources = R.payloads(path)
    if {key: (len(data), A.sha(data)) for key, data in resources.items()} != EXPECTED:
        raise RuntimeError('DE_Msg native resource component inventory differs')
    return resources


def build_identity():
    """Pin tools, all installed include headers (a conservative closure), and CRT inputs."""
    env = toolchain_env('msvc5_sp3', None)
    headers = {}
    for directory in env.get('INCLUDE', '').split(';'):
        if directory:
            for path in sorted(Path(directory).rglob('*')):
                if path.is_file() and path.suffix.lower() in ('.h', '.hpp', '.inl'):
                    headers[str(path.resolve())] = A.sha(path.read_bytes())
    tools = {}
    for name in ('cl', 'rc', 'link'):
        exe = Path(tool(env, name))
        tools[name] = {'path': str(exe), 'sha256': A.sha(exe.read_bytes()),
                       'dependencies': A.compiler_dependencies(exe)}
    libraries = {}
    for name in ('libcmt.lib', 'oldnames.lib', 'kernel32.lib'):
        path = next((Path(directory) / name for directory in env['LIB'].split(';')
                     if directory and (Path(directory) / name).is_file()), None)
        if path is None:
            raise RuntimeError('Missing authentic DE_Msg CRT/platform dependency: ' + name)
        libraries[name] = {'path': str(path.resolve()), 'sha256': A.sha(path.read_bytes())}
    return {'toolchain': 'msvc5_sp3', 'INCLUDE': env['INCLUDE'], 'LIB': env['LIB'],
            'tools': tools, 'header_closure_kind': 'Conservative superset: every installed header in the effective include roots.',
            'header_closure': headers, 'libraries': libraries}


def resource_inputs():
    result = {'shared_gate': A.sha(Path(R.__file__).read_bytes()), 'component_gate': A.sha(Path(__file__).read_bytes()),
              'build_identity': build_identity(), 'oracle': A.sha(Path(A.suites.input_path(ORACLE)).read_bytes())}
    for rel in (*(SOURCE_DIR + '/' + name for name in SOURCE_HASHES), MANIFEST):
        path = A.ROOT / rel
        result[rel] = A.sha(path.read_bytes()) if path.exists() else None
    for suite in A.suites.SUITES:
        path = A.ROOT / 'analysis' / (suite + '_recon_status.json')
        result['analysis/' + path.name] = A.sha(path.read_bytes()) if path.exists() else None
    return result


def init_object_proof(path):
    """Refuse all emitted implementation, global definitions and nonstandard directives."""
    data = Path(path).read_bytes()
    obj = coff.CoffObj(data)
    if (obj.is_import or obj.machine != 0x14c or len(obj.sections) != 1
            or obj.sections[0]['name'] != '.drectve'
            or obj.sections[0]['flags'] & (0x20 | 0x40 | 0x80)
            or obj.sections[0]['nreloc'] != 0 or obj.defined()
            or any(symbol['class'] == 2 for symbol in obj.symbols)
            or [(symbol['name'], symbol['section'], symbol['type'], symbol['class'], symbol['naux']) for symbol in obj.symbols]
               != [('.file', -2, 0, 103, 1), ('.drectve', 1, 0, 3, 1)]
            or obj.section_data(0) != INIT_DIRECTIVES):
        raise RuntimeError('DE_Msg Init object contains implementation/data/relocations or unsupported directives')
    normalized = bytearray(data)
    normalized[4:8] = b'\0' * 4
    return {'machine': obj.machine, 'code_bytes': 0, 'initialized_data_bytes': 0,
            'uninitialized_data_bytes': 0, 'defined_functions_or_globals': [], 'relocations': [],
            'directives': INIT_DIRECTIVES.decode('ascii'), 'normalized_object_sha256': A.sha(normalized),
            'sections': obj.sections, 'symbols': obj.symbols}


def run(command, env, directory, logname, cwd=None):
    result = subprocess.run(command, env=env, cwd=str(cwd or directory), capture_output=True, text=True, errors='replace')
    (directory / logname).write_text(result.stdout + result.stderr, encoding='utf-8')
    if result.returncode:
        raise RuntimeError('DE_Msg source compile/RC/link failed (rc %d): %s\n%s' %
                           (result.returncode, command[0], result.stdout + result.stderr))


def raw_text_difference(image):
    original = R.PC.Image(A.suites.input_path(ORACLE))
    rebuilt = R.PC.Image(str(image))
    def text(value):
        section = value.sections['.text']
        return value.get(section.VirtualAddress, section.Misc_VirtualSize)
    a, b = text(original), text(rebuilt)
    differences = [index for index in range(max(len(a), len(b)))
                   if (a[index] if index < len(a) else None) != (b[index] if index < len(b) else None)]
    return {'oracle_size': len(a), 'candidate_size': len(b), 'oracle_sha256': A.sha(a), 'candidate_sha256': A.sha(b),
            'different_bytes': len(differences), 'first_difference': differences[0] if differences else None,
            'byte_differences': [{'offset': index, 'oracle_byte': a[index] if index < len(a) else None,
                                  'candidate_byte': b[index] if index < len(b) else None} for index in differences],
            'strict_code_claim': False,
            'limits': 'Raw diagnostic of authentic Microsoft CRT link only. Differences remain unmasked; no strict code/data/reference or runtime claim.'}


def resource_build(root, core, native):
    root = Path(root).resolve()
    directory = root / 'message-resource-check'
    if directory.exists() or not directory.resolve().is_relative_to(root):
        raise RuntimeError('DE_Msg resource output is not fresh private storage')
    directory.mkdir()
    source = root / SOURCE_DIR
    source_payload(source)
    env = toolchain_env('msvc5_sp3', None)
    init = directory / 'Init.obj'
    cl_command = [tool(env, 'cl')] + CL_FLAGS + ['/c', '/Fo' + str(init), 'Init.cpp']
    run(cl_command, env, directory, 'Init.compile.log', cwd=source)
    proof = init_object_proof(init)
    resource = directory / 'ltmsg.res'
    rc_source = source / RC_NAME
    rc_dirs = ['/i', str(source)] if MAPPED_RC_INCLUDE in rc_source.read_bytes() else []
    rc_command = [tool(env, 'rc'), '/l', '0x409', '/d', 'NDEBUG', *rc_dirs, '/fo', str(resource), str(rc_source)]
    run(rc_command, env, directory, 'rc.log', cwd=rc_source.parent)
    if not resource.is_file():
        raise RuntimeError('Fresh DE_Msg RC compile produced no resource output')
    image = directory / MODULE
    link_command = [tool(env, 'link'), '/nologo', '/dll', '/subsystem:windows', '/machine:I386',
                    '/incremental:no', '/opt:ref', '/opt:icf', '/out:' + str(image),
                    '/map:' + str(directory / 'DE_Msg.map'), str(init), str(resource), 'kernel32.lib']
    run(link_command, env, directory, 'link.log')
    resources = R.payloads(image)
    bad = R.resource_guard(native, resources)
    if bad:
        raise RuntimeError('DE_Msg native resources refused: ' + '; '.join(bad))
    linked = R.PC.Image(str(image))
    facts = {'headers': {field: linked.hdr(field) for field in R.PC.HDR_FIELDS},
             'sections': {name: {'rva': section.VirtualAddress, 'virtual_size': section.Misc_VirtualSize,
                                'raw_size': section.SizeOfRawData, 'raw_sha256': A.sha(linked.sec_bytes(section))}
                          for name, section in linked.sections.items()},
             'imports': linked.imports(), 'exports': linked.exports(), 'relocations': sorted(linked.relocs)}
    return {'image': str(image), 'resource_sha256': A.sha(resource.read_bytes()), 'resources': R.resource_facts(resources),
            'normalized_image_sha256': A.sha(R.PC.normalized(linked)), 'object_inventory': ['Init.obj'],
            'cl_command': cl_command, 'rc_command': rc_command, 'link_command': link_command, 'linked_facts': facts,
            'component_facts': {'init_object': proof, 'raw_oracle_text_difference': raw_text_difference(image)}}


def linked_guard(before, after):
    bad = [message.replace('Server', COMPONENT) for message in R.linked_guard(before, after)]
    if before['component_facts']['init_object'] != after['component_facts']['init_object']:
        bad.append('Fresh DE_Msg Init object proof is not reproducible')
    return bad


def component_manifest(payload):
    return {'version': 1, 'kind': 'first-party-source-resource-component', 'component': COMPONENT,
            'source_files': {name: {'path': SOURCE_DIR + '/' + name, 'sha256': A.sha(payload[SOURCE_DIR + '/' + name]),
                                  'ancestry': SEED_DIR + '/' + name, 'ancestry_sha256': ANCESTRY_HASHES[name],
                                  'classification': 'SIBLING_SOURCE_GUIDED_AND_BINARY_GUIDED_NATIVE_WORDING_DIALOGS' if name.endswith('.rc') else 'SIBLING_SOURCE_GUIDED_UNMODIFIED'}
                             for name in SOURCE_HASHES},
            'classification': 'SIBLING_SOURCE_GUIDED_BINARY_GUIDED_NATIVE_RESOURCE_PAYLOAD_MATCHED',
            'adaptation': 'Native DirectEngine wording and three BINARY_GUIDED dialogs expressed as ordinary RC CONTROL definitions.',
            'uncertainty': 'Original symbolic dialog/control names are unrecovered; native numeric identifiers are preserved.',
            'oracle': ORACLE, 'oracle_sha256': ORACLE_SHA, 'native_resources': R.resource_facts(native_resources()),
            'build': {'gate': 'scripts/agent/message_resource_gate.py', 'cl_flags': CL_FLAGS,
                      'rc_flags': ['/l', '0x409', '/d', 'NDEBUG'], 'identity': build_identity(),
                      'linked_module': MODULE, 'source_object': 'Init.obj',
                      'object_requirement': 'Only authentic LIBCMT/OLDNAMES directives; zero emitted implementation/data/globals/relocations.'},
            'limits': 'Eight native resource payloads only; zero new strict code ledger claims. Authentic empty Init.cpp plus Microsoft CRT DLL link is not code matching, runtime, gameplay, or portable closure.'}
