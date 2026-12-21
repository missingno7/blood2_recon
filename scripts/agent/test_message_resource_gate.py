"""OURS DE_Msg component tests, reusing the unchanged all-eight gate refusal fixtures."""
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
sys.path.insert(0, str(ROOT / 'scripts/agent'))
sys.path.insert(0, str(ROOT / 'scripts'))
sys.path.insert(0, str(LANE))
import resource_gate as R
import message_resource_gate as M
import agentlib as A
import test_resource_gate as SG
import coff

WINNER = ROOT / 'candidates/fullgame-message-resources-1012/source'
if (ROOT / M.SOURCE_DIR).is_dir():
    WINNER = ROOT / M.SOURCE_DIR


class MessageTests(unittest.TestCase):
    def test_native_all_eight_payloads_are_pinned(self):
        resources = M.native_resources()
        self.assertEqual({key: (len(data), A.sha(data)) for key, data in resources.items()}, M.EXPECTED)
        self.assertEqual(len(resources), 8)
        with mock.patch.object(M, 'ORACLE_SHA', 'changed'):
            with self.assertRaisesRegex(RuntimeError, 'oracle identity differs'):
                M.native_resources()

    def test_source_header_and_init_identity_changes_refuse(self):
        source = M.source_payload(WINNER)
        with tempfile.TemporaryDirectory(dir=LANE) as td:
            root = Path(td)
            for rel, data in source.items():
                path = root / Path(rel).relative_to(M.SOURCE_DIR)
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
            for name in M.SOURCE_HASHES:
                path = root / name
                original = path.read_bytes()
                path.write_bytes(original + b'\n')
                with self.assertRaisesRegex(ValueError, 'identity differs'):
                    M.source_payload(root)
                path.write_bytes(original)

    def test_manifest_distinguishes_adapted_rc_from_seed_hash(self):
        source = M.source_payload(WINNER)
        with mock.patch.object(M, 'build_identity', return_value={'fixture': 'tools'}):
            manifest = M.component_manifest(source)
        rc = manifest['source_files']['Lang/EN/ltmsg.rc']
        self.assertNotEqual(rc['sha256'], rc['ancestry_sha256'])
        self.assertIn('BINARY_GUIDED', rc['classification'])
        for name in ('Init.cpp', 'resource.h'):
            self.assertEqual(manifest['source_files'][name]['sha256'], manifest['source_files'][name]['ancestry_sha256'])
        self.assertIn('unrecovered', manifest['uncertainty'])
        self.assertIn('zero new strict code ledger claims', manifest['limits'])

    def test_init_object_requires_no_implementation_data_or_symbols(self):
        with tempfile.TemporaryDirectory(dir=LANE) as td:
            directory = Path(td)
            env = M.toolchain_env('msvc5_sp3', None)
            init = directory / 'Init.obj'
            M.run([M.tool(env, 'cl')] + M.CL_FLAGS + ['/c', '/Fo' + str(init), 'Init.cpp'], env,
                  directory, 'Init.compile.log', cwd=WINNER)
            proof = M.init_object_proof(init)
            self.assertEqual(proof['code_bytes'], 0)
            self.assertEqual(proof['initialized_data_bytes'], 0)
            original = coff.CoffObj(init.read_bytes())
            for family in ('code', 'data', 'extra_section', 'relocation', 'external', 'static', 'directives'):
                changed = copy.deepcopy(original)
                if family == 'code': changed.sections[0]['flags'] |= 0x20
                elif family == 'data': changed.sections[0]['flags'] |= 0x40
                elif family == 'extra_section': changed.sections.append(dict(changed.sections[0], name='.bss'))
                elif family == 'relocation': changed.sections[0]['nreloc'] = 1
                elif family == 'external': changed.symbols[1]['class'] = 2
                elif family == 'static': changed.symbols.append(dict(changed.symbols[1], name='.invented'))
                else: changed.section_data = lambda index: b'-defaultlib:GAMECODE '
                with self.subTest(family=family), mock.patch.object(M.coff, 'CoffObj', return_value=changed):
                    with self.assertRaisesRegex(RuntimeError, 'implementation/data/relocations'):
                        M.init_object_proof(init)

    def test_message_object_reproduction_refuses(self):
        before = {'image': 'a', 'object_inventory': ['Init.obj'], 'resource_sha256': 'same', 'resources': [],
                  'component_facts': {'init_object': {'code_bytes': 0, 'normalized_object_sha256': 'first'}}}
        after = copy.deepcopy(before)
        after['component_facts']['init_object']['normalized_object_sha256'] = 'second'
        with mock.patch.object(R, 'linked_guard', return_value=[]):
            self.assertTrue(M.linked_guard(before, after))

    def test_unknown_component_refuses_before_building(self):
        with mock.patch.object(R.S, 'build') as build:
            with self.assertRaisesRegex(ValueError, 'Unknown resource component'):
                R.promote(WINNER, allow_neutral=True, component='Unknown')
            build.assert_not_called()


class MessageGateTests(SG.GateTests):
    def invoke(self, resource_failure=None, linked_failure=None):
        build_result = {'resource_sha256': 'same', 'normalized_image_sha256': 'same',
                        'object_inventory': ['Init.obj'], 'resources': [], 'linked_facts': {},
                        'component_facts': {'init_object': {'code_bytes': 0}}}
        with contextlib.ExitStack() as stack:
            stack.enter_context(mock.patch.object(R.A, 'ROOT', self.root))
            stack.enter_context(mock.patch.object(R.A, 'LOCK', self.root / 'promotion.lock'))
            stack.enter_context(mock.patch.object(R.A, 'ensure_consistent'))
            stack.enter_context(mock.patch.object(R.A, 'canonical_inputs', return_value={'same': 'inputs'}))
            stack.enter_context(mock.patch.object(M, 'resource_inputs', return_value={'same': 'resources'}))
            stack.enter_context(mock.patch.object(M, 'build_identity', return_value={'fixture': 'tools'}))
            stack.enter_context(mock.patch.object(M, 'native_resources', return_value={}))
            stack.enter_context(mock.patch.object(R.L, 'load', return_value=self.ledger))
            stack.enter_context(mock.patch.object(R.S, 'tree', side_effect=self.tree))
            core_build = stack.enter_context(mock.patch.object(R.S, 'build', side_effect=self.builds))
            resources = stack.enter_context(mock.patch.object(M, 'resource_build',
                         side_effect=resource_failure if resource_failure else None, return_value=build_result))
            stack.enter_context(mock.patch.object(M, 'linked_guard', return_value=linked_failure or []))
            publish = stack.enter_context(mock.patch.object(R.T, 'publish'))
            stack.enter_context(mock.patch.object(R.K, 'write_receipt', return_value=self.root / 'receipt.json'))
            try:
                result = R.promote(WINNER, allow_neutral=True, component='DE_Msg')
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
                         {M.MANIFEST, *(M.SOURCE_DIR + '/' + name for name in M.SOURCE_HASHES)})
        self.assertEqual(len(publication.args[0]), 4)

    def test_resource_and_link_failures_never_publish(self):
        for message in ('Native resource payload differs', 'Fresh Init compile failed', 'Fresh RC failed', 'DE_Msg natural link failed'):
            with self.subTest(failure=message), self.assertRaisesRegex(RuntimeError, message):
                self.invoke(resource_failure=RuntimeError(message))
        with self.assertRaisesRegex(RuntimeError, 'Linked DE_Msg resource candidate refused'):
            self.invoke(linked_failure=['linked header/data/export/import/relocation difference'])

    def test_each_resource_build_round_failure_never_publishes(self):
        good = {'resource_sha256': 'same', 'normalized_image_sha256': 'same',
                'object_inventory': ['Init.obj'], 'resources': [], 'linked_facts': {},
                'component_facts': {'init_object': {'code_bytes': 0}}}
        for index in range(3):
            results = [copy.deepcopy(good) for _ in range(3)]
            results[index] = RuntimeError('resource round failure ' + str(index))
            with self.subTest(round=index), self.assertRaisesRegex(RuntimeError, 'resource round failure'):
                self.invoke(resource_failure=results)


if __name__ == '__main__':
    unittest.main()
