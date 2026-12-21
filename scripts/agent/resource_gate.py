"""OURS additive Server resource-source publication; core strict claims remain unchanged.

The bounded component is the unmodified surviving Jupiter Server RC/header pair.
Shipping PE resources are read-only comparison data, never linker inputs.
"""
import json
import subprocess
import sys
from pathlib import Path

import pefile
import agentlib as A
import scratch as S
import knowledge as K
import transaction as T
import ledgercheck as L
import pecompare as PC
from build import toolchain_env, tool

COMPONENT = 'Server'
MODULE = 'Server.dll'
SOURCE_DIR = A.suites.source_component('server_resources')
MANIFEST = A.suites.manifest_path('server_resources').relative_to(A.ROOT).as_posix()
ORACLE = 'assets/b2.1/Server.dll'
ORACLE_SHA = '4f56e6d9729c1b07e387eb9e5b1dd06344c53dd543071df7baa543ddd95ccfa5'
SEED_DIR = 'assets/external/jupiter_jsj2008/runtime/winbuild/server'
SOURCE_HASHES = {
    'server.rc': '2bc8ae2ddd26373404c4f7d2f6a80c5da3eeb50bb6d95df681a6757ea833acb0',
    'resource.h': 'fb3cf30d40a3195bf9ae91149e8d6d38c85c08a271051161402c62ed6568a821',
}
EXPECTED = {
    (6, 7, 1033): (44, '12b62edc614d8090f9f64ed25d0775d86284ffc748abdb769d90c75ca54c911a'),
    (16, 1, 1033): (716, 'a097aacc9953ca0d4bf6f3bf1e8d1db9e37c2ed37fe306a34c94e3414872865c'),
}
# OURS recipe derived from the successful ordinary-source Server diagnostic link.
# These are historical Microsoft/DirectX platform libraries, with no game code.
LINK_LIBRARIES = (
    'kernel32.lib', 'user32.lib', 'gdi32.lib', 'winspool.lib', 'comdlg32.lib',
    'advapi32.lib', 'shell32.lib', 'ole32.lib', 'oleaut32.lib', 'uuid.lib',
    'winmm.lib', 'wsock32.lib', 'ddraw.lib', 'dsound.lib', 'dplayx.lib',
    'dxguid.lib', 'dinput.lib',
)


def source_payload(winner):
    """Read exactly the reviewed source pair; no binary resource input is accepted.

    Pinning this bounded source component also preserves the inherited code_page
    pragma. It is authentic seed text, not an invented compiler directive.
    """
    directory = Path(winner).resolve()
    if not directory.is_dir():
        raise ValueError('Server resource winner must be a source directory')
    payload = {}
    for name, digest in SOURCE_HASHES.items():
        path = directory / name
        if not path.is_file() or not path.resolve().is_relative_to(directory):
            raise ValueError('Missing or external Server resource source: ' + name)
        data = path.read_bytes()
        if A.sha(data) != digest:
            raise ValueError('Reviewed surviving Server resource source identity differs: ' + name)
        payload[SOURCE_DIR + '/' + name] = data
    return payload


def payloads(path):
    """Full native typed resource keys and bytes, refusing malformed/duplicate leaves."""
    pe = pefile.PE(str(path))
    result = {}
    try:
        for typ in getattr(pe, 'DIRECTORY_ENTRY_RESOURCE', ()).entries if hasattr(pe, 'DIRECTORY_ENTRY_RESOURCE') else ():
            if not hasattr(typ, 'directory'):
                raise RuntimeError('Malformed native resource type')
            kind = str(typ.name) if typ.name is not None else typ.id
            for entry in typ.directory.entries:
                if not hasattr(entry, 'directory'):
                    raise RuntimeError('Malformed native resource ID')
                name = str(entry.name) if entry.name is not None else entry.id
                for lang in entry.directory.entries:
                    if not hasattr(lang, 'data') or lang.name is not None:
                        raise RuntimeError('Malformed native resource language')
                    leaf = lang.data.struct
                    raw = pe.get_data(leaf.OffsetToData, leaf.Size)
                    key = (kind, name, lang.id)
                    if len(raw) != leaf.Size or key in result:
                        raise RuntimeError('Truncated or duplicated native resource: ' + str(key))
                    result[key] = raw
        return result
    finally:
        pe.close()


def resource_facts(resources):
    return [{'type': key[0], 'id': key[1], 'language': key[2],
             'size': len(data), 'sha256': A.sha(data)}
            for key, data in sorted(resources.items(), key=lambda item: repr(item[0]))]


def resource_guard(native, candidate):
    bad = []
    for key in sorted(set(native) - set(candidate), key=repr):
        bad.append('Missing native resource ' + str(key))
    for key in sorted(set(candidate) - set(native), key=repr):
        bad.append('Extra native resource ' + str(key))
    for key in sorted(set(native) & set(candidate), key=repr):
        if native[key] != candidate[key]:
            old, new = native[key], candidate[key]
            first = next((i for i, (a, b) in enumerate(zip(old, new)) if a != b), min(len(old), len(new)))
            bad.append('Native resource payload differs %s: size %d -> %d; first difference %d' %
                       (key, len(old), len(new), first))
    return bad


def native_resources():
    path = Path(A.suites.input_path(ORACLE))
    if A.sha(path.read_bytes()) != ORACLE_SHA:
        raise RuntimeError('Server resource oracle identity differs')
    resources = payloads(path)
    if {key: (len(data), A.sha(data)) for key, data in resources.items()} != EXPECTED:
        raise RuntimeError('Server native resource component inventory differs')
    return resources


def resource_inputs():
    """Additional proof/build identities beyond the normal core canonical inputs."""
    env = toolchain_env('msvc5_sp3', 'dx6sdk')
    result = {'gate': A.sha(Path(__file__).read_bytes()), 'INCLUDE': env.get('INCLUDE'),
              'LIB': env.get('LIB'), 'oracle': A.sha(Path(A.suites.input_path(ORACLE)).read_bytes())}
    for name in ('rc', 'link'):
        exe = Path(tool(env, name))
        result[str(exe)] = A.sha(exe.read_bytes())
        result.update(A.compiler_dependencies(exe))
    for field, suffix in (('INCLUDE', '.h'), ('LIB', '.lib')):
        for directory in env.get(field, '').split(';'):
            if directory:
                for path in sorted(Path(directory).rglob('*')):
                    if path.is_file() and path.suffix.lower() == suffix:
                        result[str(path)] = A.sha(path.read_bytes())
    for rel in (*(SOURCE_DIR + '/' + name for name in SOURCE_HASHES), MANIFEST):
        path = A.ROOT / rel
        result[rel] = A.sha(path.read_bytes()) if path.exists() else None
    for suite in A.suites.SUITES:
        path = A.ROOT / 'analysis' / (suite + '_recon_status.json')
        result['analysis/' + path.name] = A.sha(path.read_bytes()) if path.exists() else None
    return result


def rc_identity():
    """Pin the resolved SDK/MFC literal include closure used by this RC source."""
    env = toolchain_env('msvc5_sp3', 'dx6sdk')
    include_dirs = [Path(path) for path in env['INCLUDE'].split(';') if path]
    pending = [('"', 'winres.h', None)]
    headers = {}
    while pending:
        kind, name, parent = pending.pop()
        directories = ([parent] if parent is not None and kind == '"' else []) + include_dirs
        path = next((directory / name for directory in directories if (directory / name).is_file()), None)
        if path is None:
            raise RuntimeError('Unresolved Server RC include: ' + name)
        path = path.resolve()
        if str(path) in headers:
            continue
        data = path.read_bytes()
        headers[str(path)] = A.sha(data)
        pending.extend((kind, name, path.parent) for kind, name in A.INCLUDE.findall(data.decode('latin-1')))
    compiler = Path(tool(env, 'rc'))
    return {'tool': str(compiler), 'sha256': A.sha(compiler.read_bytes()),
            'include': env['INCLUDE'], 'header_closure': headers,
            'compiler_dependencies': A.compiler_dependencies(compiler)}


def run(command, env, directory, logname):
    completed = subprocess.run(command, env=env, cwd=str(directory), capture_output=True,
                               text=True, errors='replace')
    (directory / logname).write_text(completed.stdout + completed.stderr, encoding='utf-8')
    if completed.returncode:
        raise RuntimeError('Server resource compile/link failed (rc %d): %s\n%s' %
                           (completed.returncode, command[0], completed.stdout + completed.stderr))


def resource_build(root, core, native):
    """One fresh RC compile and a natural Server link from this round's core objects."""
    root = Path(root).resolve()
    directory = root / 'server-resource-check'
    if directory.exists() or not directory.resolve().is_relative_to(root):
        raise RuntimeError('Server resource output is not fresh private storage')
    directory.mkdir()
    # All linker inputs come from this clean core build, never a cached diagnostic.
    manifest = A.suites.manifest('engine', root)
    expected = [A.tu_obj(t) for t in manifest['translation_units'] if MODULE in t['modules']]
    objects = core['objects'].get(MODULE, {})
    if len(expected) != len(set(expected)) or set(objects) != set(expected):
        raise RuntimeError('Incomplete Server source object inventory')
    for path in objects.values():
        if not Path(path).resolve().is_relative_to(root) or not Path(path).is_file():
            raise RuntimeError('Server linker input is outside the current clean build')
    env = toolchain_env('msvc5_sp3', 'dx6sdk')
    source = root / SOURCE_DIR / 'server.rc'
    source_payload(source.parent)
    resource = directory / 'server.res'
    rc_command = [tool(env, 'rc'), '/l', '0x409', '/d', 'NDEBUG', '/fo', str(resource), str(source)]
    run(rc_command, env, directory, 'rc.log')
    if not resource.is_file():
        raise RuntimeError('Fresh Server RC compile produced no resource output')
    image = directory / MODULE
    flags = ['/nologo', '/machine:I386', '/subsystem:windows', '/incremental:no',
             '/opt:ref', '/opt:icf', '/dll', '/export:CreateServer', '/export:DeleteServer',
             '/out:' + str(image), '/map:' + str(directory / 'Server.map'),
             '/implib:' + str(directory / 'Server.lib')]
    args = flags + [objects[name] for name in expected] + [str(resource)] + list(LINK_LIBRARIES)
    response = directory / 'link.rsp'
    response.write_text('\n'.join('"' + str(arg) + '"' for arg in args) + '\n', encoding='ascii')
    link_command = [tool(env, 'link'), '@' + str(response)]
    run(link_command, env, directory, 'link.log')
    resources = payloads(image)
    bad = resource_guard(native, resources)
    if bad:
        raise RuntimeError('Server native resources refused: ' + '; '.join(bad))
    linked = PC.Image(str(image))
    linked_facts = {'headers': {field: linked.hdr(field) for field in PC.HDR_FIELDS},
                    'sections': {name: {'rva': section.VirtualAddress, 'virtual_size': section.Misc_VirtualSize,
                                        'raw_size': section.SizeOfRawData, 'raw_sha256': A.sha(linked.sec_bytes(section))}
                                 for name, section in linked.sections.items()},
                    'imports': linked.imports(), 'exports': linked.exports(),
                    'relocations': sorted(linked.relocs)}
    return {'image': str(image), 'resource_sha256': A.sha(resource.read_bytes()),
            'resources': resource_facts(resources), 'normalized_image_sha256': A.sha(PC.normalized(linked)),
            'object_inventory': expected, 'rc_command': rc_command, 'link_command': link_command,
            'linked_facts': linked_facts}


def linked_guard(before, after):
    if before['object_inventory'] != after['object_inventory']:
        return ['Server source object inventory differs between resource rounds']
    if PC.normalized(PC.Image(before['image'])) != PC.normalized(PC.Image(after['image'])):
        return ['Linked Server image differs beyond existing timestamp/checksum normalization']
    if before['resource_sha256'] != after['resource_sha256'] or before['resources'] != after['resources']:
        return ['Fresh Server RC product or native payload facts are not reproducible']
    return []


def component_manifest(payload):
    return {'version': 1, 'kind': 'first-party-source-resource-component', 'component': COMPONENT,
            'source_files': {name: {'path': SOURCE_DIR + '/' + name, 'sha256': A.sha(payload[SOURCE_DIR + '/' + name]),
                                  'ancestry': SEED_DIR + '/' + name, 'ancestry_sha256': digest}
                             for name, digest in SOURCE_HASHES.items()},
            'classification': 'SIBLING_SOURCE_GUIDED_NATIVE_RESOURCE_PAYLOAD_MATCHED',
            'oracle': ORACLE, 'oracle_sha256': ORACLE_SHA,
            'native_resources': [{'type': key[0], 'id': key[1], 'language': key[2], 'size': value[0], 'sha256': value[1]}
                                 for key, value in EXPECTED.items()],
            'build': {'gate': 'scripts/agent/resource_gate.py', 'toolchain': 'msvc5_sp3', 'dx': 'dx6sdk',
                      'rc_flags': ['/l', '0x409', '/d', 'NDEBUG'], 'linked_module': MODULE,
                      'libraries': list(LINK_LIBRARIES), 'rc_identity': rc_identity()},
            'limits': 'Resource payload evidence only; zero new strict code ledger claims. Natural Server link is not gameplay or portable closure.'}


def promote(winner, allow_neutral=False, failpoint=None, component='Server'):
    import promote as P
    if component == 'Server':
        gate = sys.modules[__name__]
    elif component == 'DE_Msg':
        import message_resource_gate as gate
    else:
        raise ValueError('Unknown resource component: ' + str(component))
    if not allow_neutral:
        raise ValueError(gate.COMPONENT + ' resource closure adds no core ledger claim; use --allow-neutral')
    A.ensure_consistent()
    payload = gate.source_payload(winner)
    payload[gate.MANIFEST] = (json.dumps(gate.component_manifest(payload), indent=1) + '\n').encode()
    with A.exclusive(A.LOCK):
        A.ensure_consistent()
        if A.RECOVERY_LOCK.exists():
            raise RuntimeError('Publication recovery is in progress')
        inputs = A.canonical_inputs()
        external = gate.resource_inputs()
        ledger = L.load()
        native = gate.native_resources()
        images = {image for suite in A.suites.SUITES for image in A.suites.manifest(suite)['modules']}
        if len(images) != 8:
            raise RuntimeError('Resource gate requires the normal all-eight core image inventory')
        # First publication has no canonical RC pair. Stage only this pinned
        # non-code source component; the baseline core remains canonical.
        existing = [A.ROOT / gate.SOURCE_DIR / name for name in gate.SOURCE_HASHES]
        if any(path.exists() for path in existing) and not all(path.exists() for path in existing):
            raise RuntimeError('Incomplete canonical ' + gate.COMPONENT + ' resource source component')
        baseline_overrides = None if all(path.exists() for path in existing) else payload
        with S.tree(overrides=baseline_overrides, label='resources-base') as broot:
            B = S.build(broot)
            if B['rc'] or set(B['status']) != images or L.compare(L.expand(ledger), B['status']):
                raise RuntimeError('Fresh core baseline failed')
            BG = gate.resource_build(broot, B, native)
            with S.tree(overrides=payload, label='resources-cand') as croot:
                for rel, data in payload.items():
                    if (croot / rel).read_bytes() != data:
                        raise RuntimeError('Stored ' + gate.COMPONENT + ' resource candidate source differs: ' + rel)
                C = S.build(croot)
                bad = P.protect(B['status'], C['status'], {}) + L.compare(L.expand(ledger), C['status'])
                if C['rc'] or set(C['status']) != images or bad:
                    raise RuntimeError('Core resource candidate refused: ' + str(bad[:20]))
                CG = gate.resource_build(croot, C, native)
                bad = gate.linked_guard(BG, CG)
                if bad:
                    raise RuntimeError('Linked ' + gate.COMPONENT + ' resource candidate refused: ' + str(bad))
                with S.tree(overrides=payload, label='resources-repro') as rroot:
                    for rel, data in payload.items():
                        if (rroot / rel).read_bytes() != data:
                            raise RuntimeError('Stored ' + gate.COMPONENT + ' resource reproduction source differs: ' + rel)
                    R = S.build(rroot)
                    bad = P.protect(B['status'], R['status'], {}) + L.compare(L.expand(ledger), R['status'])
                    if (R['rc'] or set(R['status']) != images or bad or P.reproducibility_status(C['status']) != P.reproducibility_status(R['status'])
                            or not P.same_object_inventory(C['objects'], R['objects'])):
                        raise RuntimeError('Normal core stored-source reproducibility failed: ' + str(bad[:20]))
                    RG = gate.resource_build(rroot, R, native)
                    bad = gate.linked_guard(CG, RG)
                    if bad:
                        raise RuntimeError('Linked ' + gate.COMPONENT + ' resource stored-source reproducibility failed: ' + str(bad))
                if A.canonical_inputs() != inputs or gate.resource_inputs() != external:
                    raise RuntimeError('Canonical/resource build inputs changed during resource gate')
                report = {'kind': 'resources', 'component': gate.COMPONENT, 'scope': gate.SOURCE_DIR,
                          'source_identity': {rel: A.sha(data) for rel, data in payload.items()},
                          'build_inputs_sha256': A.digest(inputs), 'resource_inputs_sha256': A.digest(external),
                          'result': 'PROMOTED ' + gate.COMPONENT + ' resource source closure; zero new core strict claims',
                          'baseline': {m: {'strict': sum(row['status'] in A.STRICT for row in detail['results'])}
                                       for m, detail in B['status'].items()},
                          'candidate': {m: {'strict': sum(row['status'] in A.STRICT for row in detail['results'])}
                                        for m, detail in C['status'].items()},
                          'native_resources': resource_facts(native),
                          'resource_rounds': [{'round': label, 'resource_sha256': result['resource_sha256'],
                                               'normalized_linked_sha256': result['normalized_image_sha256'],
                                               'object_inventory': result['object_inventory'], 'resources': result['resources'],
                                               'linked_facts': result['linked_facts'], 'component_facts': result.get('component_facts') }
                                              for label, result in (('baseline', BG), ('candidate', CG), ('reproduction', RG))],
                          'protected_failures': [], 'publish': list(payload),
                          'gate': 'Three clean all-eight core builds; three fresh component source/RC compiles and natural ' + gate.COMPONENT + ' links; exact typed native resource tuple/payload equality and linked reproduction.',
                          'limits': gate.component_manifest(payload)['limits']}
                A.json_bytes(report)
                changes = [(rel, (A.ROOT / rel).read_bytes() if (A.ROOT / rel).exists() else None, data)
                           for rel, data in payload.items()]
                T.publish(changes, failpoint=failpoint)
                report['result_file'] = str(K.write_receipt({'version': 1, 'kind': 'resource-promotion',
                                                           'lane': gate.COMPONENT.lower() + '-resources-integrator', 'report': report}))
                return report
