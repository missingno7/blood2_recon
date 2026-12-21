"""OURS bounded Server gate failure tests; all publication fixtures are private."""
import contextlib
import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

LANE = Path(__file__).resolve().parent
ROOT = LANE.parents[1]
sys.path.insert(0, str(ROOT / 'scripts' / 'agent'))
sys.path.insert(0, str(ROOT / 'scripts'))
sys.path.insert(0, str(LANE))
import resource_gate as RG
import agentlib as A
import promote as P
import transaction as T
import knowledge as K

WINNER = Path(A.suites.input_path(RG.SEED_DIR))


class ResourceTests(unittest.TestCase):
    def test_native_resource_identity_is_pinned(self):
        resources = RG.native_resources()
        self.assertEqual({key: (len(data), A.sha(data)) for key, data in resources.items()}, RG.EXPECTED)
        with mock.patch.object(RG, 'ORACLE_SHA', 'changed'):
            with self.assertRaisesRegex(RuntimeError, 'oracle identity differs'):
                RG.native_resources()

    def test_source_identity_refuses_header_or_rc_changes(self):
        expected = RG.source_payload(WINNER)
        self.assertEqual(set(expected), {RG.SOURCE_DIR + '/' + name for name in RG.SOURCE_HASHES})
        with tempfile.TemporaryDirectory(dir=LANE) as td:
            directory = Path(td)
            for rel, data in expected.items():
                (directory / Path(rel).name).write_bytes(data)
            for name in RG.SOURCE_HASHES:
                original = (directory / name).read_bytes()
                (directory / name).write_bytes(original + b'\n')
                with self.assertRaisesRegex(ValueError, 'identity differs'):
                    RG.source_payload(directory)
                (directory / name).write_bytes(original)

    def test_resource_tuple_and_full_payload_mismatches_refuse(self):
        native = {(6, 7, 1033): b'abc', (16, 1, 1033): b'version'}
        self.assertEqual(RG.resource_guard(native, native.copy()), [])
        for changed in ({(6, 7, 1033): b'abc'}, dict(native, **{})):
            if changed == native:
                changed[(6, 8, 1033)] = b'abc'
            self.assertTrue(RG.resource_guard(native, changed))
        changed = native.copy(); changed[(6, 7, 1033)] = b'aXc'
        self.assertIn('first difference 1', RG.resource_guard(native, changed)[0])
        changed = native.copy(); changed[(6, 7, 1033)] = b'abcd'
        self.assertIn('first difference 3', RG.resource_guard(native, changed)[0])
        changed = {(6, 7, 1031): b'abc', (16, 1, 1033): b'version'}
        self.assertEqual(len(RG.resource_guard(native, changed)), 2)
        # Named IDs must never alias numeric IDs with the same spelling.
        self.assertTrue(RG.resource_guard({(6, 7, 1033): b'abc'}, {(6, '7', 1033): b'abc'}))

    def test_link_reproduction_keeps_all_normalized_image_bytes(self):
        before = {'image': 'before', 'object_inventory': ['server.obj'],
                  'resource_sha256': 'res', 'resources': ['payload']}
        after = dict(before, image='after')
        with mock.patch.object(RG.PC, 'Image', side_effect=lambda path: path):
            with mock.patch.object(RG.PC, 'normalized', return_value=b'same'):
                self.assertEqual(RG.linked_guard(before, after), [])
                for field, value in (('object_inventory', []), ('resource_sha256', 'changed'), ('resources', [])):
                    self.assertTrue(RG.linked_guard(before, dict(after, **{field: value})))
            with mock.patch.object(RG.PC, 'normalized', side_effect=[b'header/code/data/import/reloc', b'changed']):
                self.assertTrue(RG.linked_guard(before, after))

    def test_manifest_and_journal_paths_are_additive(self):
        with tempfile.TemporaryDirectory(dir=LANE) as td:
            root = Path(td)
            source = RG.source_payload(WINNER)
            with mock.patch.object(RG, 'rc_identity', return_value={'sha256': 'fixture'}):
                source[RG.MANIFEST] = A.json_bytes(RG.component_manifest(source))
            changes = [(rel, None, data) for rel, data in source.items()]
            journal = root / 'promotion.json'
            with self.assertRaisesRegex(RuntimeError, 'interrupt'):
                T.publish(changes, root=root, journal=journal,
                          failpoint=lambda path: (_ for _ in ()).throw(RuntimeError('interrupt')))
            self.assertFalse(journal.exists())
            self.assertTrue(all(not (root / rel).exists() for rel in source))
            T.publish(changes, root=root, journal=journal)
            self.assertTrue(all((root / rel).read_bytes() == data for rel, data in source.items()))
            self.assertEqual(set(source), {RG.MANIFEST, *(RG.SOURCE_DIR + '/' + name for name in RG.SOURCE_HASHES)})
            self.assertFalse(any(rel.startswith('recon/state/') for rel in source))


class GateTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(dir=LANE)
        self.root = Path(self.directory.name)
        self.images = {image for suite in A.suites.SUITES for image in A.suites.manifest(suite)['modules']}
        self.base = {image: {'results': [
            {'obj': 'server.obj', 'func': 'strict', 'status': 'EXACT_MATCH', 'rva': '0x100', 'size': 8},
            {'obj': 'server.obj', 'func': 'ignored', 'status': 'IGNORED', 'rva': None, 'size': 4},
            {'obj': 'server.obj', 'func': 'unlinked', 'status': 'NOT_LINKED', 'rva': None, 'size': 4},
        ], 'vtables': [{'vtable': 'v', 'rva': '0x200', 'slots': [[0, 0, 0, True]]}], 'conflicts': {}}
                     for image in self.images}
        self.ledger = {'images': {image: [['server.obj', 'strict', '0x100', 8, 'EXACT_MATCH', 'server.cpp']]
                                  for image in self.images}}
        self.builds = [{'rc': 0, 'status': copy.deepcopy(self.base), 'objects': {image: {'server.obj': 'fixture'} for image in self.images}}
                       for _ in range(3)]
        self.tree_number = 0

    def tearDown(self):
        self.directory.cleanup()

    @contextlib.contextmanager
    def tree(self, overrides=None, label=None):
        self.tree_number += 1
        root = self.root / ('tree-' + str(self.tree_number))
        root.mkdir()
        for rel, data in (overrides or {}).items():
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        yield root

    def invoke(self, resource_failure=None, linked_failure=None):
        build_result = {'resource_sha256': 'same', 'normalized_image_sha256': 'same',
                        'object_inventory': ['server.obj'], 'resources': [], 'linked_facts': {}}
        with contextlib.ExitStack() as stack:
            stack.enter_context(mock.patch.object(RG.A, 'ROOT', self.root))
            stack.enter_context(mock.patch.object(RG.A, 'LOCK', self.root / 'promotion.lock'))
            stack.enter_context(mock.patch.object(RG.A, 'ensure_consistent'))
            stack.enter_context(mock.patch.object(RG.A, 'canonical_inputs', return_value={'same': 'inputs'}))
            stack.enter_context(mock.patch.object(RG, 'resource_inputs', return_value={'same': 'resources'}))
            stack.enter_context(mock.patch.object(RG, 'rc_identity', return_value={'sha256': 'fixture'}))
            stack.enter_context(mock.patch.object(RG, 'native_resources', return_value={}))
            stack.enter_context(mock.patch.object(RG.L, 'load', return_value=self.ledger))
            stack.enter_context(mock.patch.object(RG.S, 'tree', side_effect=self.tree))
            core_build = stack.enter_context(mock.patch.object(RG.S, 'build', side_effect=self.builds))
            resources = stack.enter_context(mock.patch.object(RG, 'resource_build',
                        side_effect=resource_failure if resource_failure else None, return_value=build_result))
            stack.enter_context(mock.patch.object(RG, 'linked_guard', return_value=linked_failure or []))
            publish = stack.enter_context(mock.patch.object(RG.T, 'publish'))
            stack.enter_context(mock.patch.object(RG.K, 'write_receipt', return_value=self.root / 'receipt.json'))
            try:
                result = RG.promote(WINNER, allow_neutral=True)
                return result, core_build.call_count, resources.call_count, publish.call_args
            except RuntimeError:
                self.assertFalse(publish.called)
                raise

    def test_success_requires_three_all_eight_builds_and_no_ledger_publication(self):
        result, builds, resources, publication = self.invoke()
        self.assertEqual((builds, resources), (3, 3))
        self.assertEqual(set(result['baseline']), self.images)
        self.assertEqual(set(result['candidate']), self.images)
        self.assertEqual({change[0] for change in publication.args[0]},
                         {RG.MANIFEST, *(RG.SOURCE_DIR + '/' + name for name in RG.SOURCE_HASHES)})
        self.assertEqual(len(publication.args[0]), 3)

    def test_candidate_parent_loss_refuses_each_image_and_extent(self):
        for image in sorted(self.images):
            for field, value in (('status', 'FUNCTION_MATCH_STRICT'), ('rva', '0x101'), ('size', 7)):
                with self.subTest(image=image, field=field):
                    self.builds[1]['status'] = copy.deepcopy(self.base)
                    self.builds[1]['status'][image]['results'][0][field] = value
                    with self.assertRaisesRegex(RuntimeError, 'candidate refused'):
                        self.invoke()
        self.builds[1]['status'] = copy.deepcopy(self.base)

    def test_candidate_protected_rows_vtables_conflicts_refuse(self):
        image = sorted(self.images)[0]
        for family in ('IGNORED', 'NOT_LINKED', 'vtable', 'conflicts'):
            with self.subTest(family=family):
                self.builds[1]['status'] = copy.deepcopy(self.base)
                changed = self.builds[1]['status'][image]
                if family in ('IGNORED', 'NOT_LINKED'):
                    next(row for row in changed['results'] if row['status'] == family)['status'] = 'UNPROVEN'
                elif family == 'vtable':
                    changed['vtables'][0]['slots'][0][3] = False
                else:
                    changed['conflicts']['new'] = ['binding']
                with self.assertRaisesRegex(RuntimeError, 'candidate refused'):
                    self.invoke()

    def test_incomplete_image_inventory_refuses_all_rounds(self):
        image = sorted(self.images)[0]
        for index in range(3):
            with self.subTest(round=index):
                self.builds = [{'rc': 0, 'status': copy.deepcopy(self.base), 'objects': {m: {'server.obj': 'fixture'} for m in self.images}} for _ in range(3)]
                self.builds[index]['status'].pop(image)
                with self.assertRaises(RuntimeError):
                    self.invoke()

    def test_stored_source_reproduction_failure_refuses(self):
        image = sorted(self.images)[0]
        self.builds[2]['status'][image]['results'][0]['rva'] = '0x101'
        with self.assertRaisesRegex(RuntimeError, 'reproducibility failed'):
            self.invoke()
        self.builds[2]['status'] = copy.deepcopy(self.base)
        self.builds[2]['objects'][image]['extra.obj'] = 'fixture'
        with self.assertRaisesRegex(RuntimeError, 'reproducibility failed'):
            self.invoke()

    def test_resource_and_link_failures_never_publish(self):
        for message in ('Native resource payload differs', 'Fresh RC failed', 'Server natural link failed'):
            with self.subTest(failure=message):
                with self.assertRaisesRegex(RuntimeError, message):
                    self.invoke(resource_failure=RuntimeError(message))
        with self.assertRaisesRegex(RuntimeError, 'Linked Server resource candidate refused'):
            self.invoke(linked_failure=['linked header/data/export/import/relocation difference'])


if __name__ == '__main__':
    unittest.main()
