"""Private in-memory mutation controls for the whole-image proof predicates."""

from dataclasses import replace
import struct
from types import SimpleNamespace
import unittest

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from imageproof import (Findings, ObjectBytes, Pair, Relation, Site, biased_loop, compare_imports, guarded_byte,
                        compare_resources, digest, level, physical, range_map, reference_graph,
                        validate_receipt, verify_object)


def payload(*words):
    return struct.pack('<' + 'I' * len(words), *words)


class BytesImage:
    def __init__(self, data, *, logical=16, raw=16):
        self.data = bytes(16) + data
        sec = SimpleNamespace(Name=b'.text', VirtualAddress=32, PointerToRawData=16,
                              SizeOfRawData=raw, Misc_VirtualSize=logical, Characteristics=0x20)
        self.sections = {'.text': sec}
        self.pe = SimpleNamespace(sections=[sec])

    def hdr(self, name):
        return {'SizeOfHeaders': 16, 'SizeOfImage': 4096, 'FileAlignment': 16}[name]


class ProofTests(unittest.TestCase):
    def setUp(self):
        self.out = Findings()
        self.relation = Relation([Pair(a, b, 4, 'first-party code', 'unit.obj', (name,), 'fixture', True)
                                  for a, b, name in ((100, 300, 'f'), (104, 304, 'g'))],
                                 {120: 320})

    def assert_downgraded(self, kind):
        self.assertIn(kind, [item['kind'] for item in self.out.items])
        self.assertNotEqual(level(self.out.items, True, True, True, True), 'IMAGE_BIT_EXACT')

    def check_value(self, kind, a, b):
        left = ObjectBytes(160, len(a), kind, a)
        right = ObjectBytes(360, len(b), kind, b)
        self.assertTrue(verify_object(left, replace(left, start=360), self.relation, self.out, 'data'))
        self.assertEqual(level(self.out.items, True, True, True, True), 'IMAGE_BIT_EXACT')
        self.assertFalse(verify_object(left, right, self.relation, self.out, 'data'))

    def check_targets(self, kind, a, b):
        old = ObjectBytes(160, 4 * len(a), kind, payload(*a),
                          tuple((4 * i, 6, 0, t) for i, t in enumerate(a)))
        right = ObjectBytes(360, 4 * len(b), kind, payload(*b),
                            tuple((4 * i, 6, 0, t) for i, t in enumerate(b)))
        good = replace(old, start=360, payload=payload(*(t + 200 for t in a)),
                       targets=tuple((off, k, add, t + 200) for off, k, add, t in old.targets))
        self.assertTrue(verify_object(old, good, self.relation, self.out, 'data'))
        self.assertFalse(verify_object(old, right, self.relation, self.out, 'data'))

    def test_initial_value(self):
        self.check_value('initialised data', payload(42), payload(43))
        self.assert_downgraded('VALUE')

    def test_float_bit(self):
        self.check_value('constant pool', payload(0x80000000), payload(0))
        self.assert_downgraded('VALUE')

    def test_wrong_pointer_equal_code(self):
        self.check_targets('initialised data', [100], [304])
        self.assert_downgraded('TARGET')

    def test_vtable_slots_swapped(self):
        self.check_targets('vtable', [100, 104], [304, 300])
        self.assert_downgraded('TARGET')

    def test_wrong_callback(self):
        self.check_targets('table', [104], [300])
        self.assert_downgraded('TARGET')

    def test_missing_constructor(self):
        self.check_targets('constructor table', [100, 104], [300])
        self.assert_downgraded('EXTENT')

    def test_constructor_order(self):
        self.check_targets('constructor table', [100, 104], [304, 300])
        self.assert_downgraded('ORDER')

    def test_changed_import(self):
        self.check_targets('IAT', [120], [324])
        self.assert_downgraded('TARGET')

    def test_import_identity_changes(self):
        old = SimpleNamespace(imports=lambda: [('kernel32.dll', ['CloseHandle'])])
        new = SimpleNamespace(imports=lambda: [('kernel32.dll', ['ReadFile'])])
        compare_imports(old, new, self.out)
        self.assert_downgraded('TARGET')

    def test_missing_resource_payload(self):
        self.check_value('resource', b'image', b'')
        self.assert_downgraded('EXTENT')

    def test_missing_resource_id(self):
        table = {(10, 52, 1033): (4096, b'resource', 1252, 0)}
        compare_resources(table, {}, [], [[], []], self.out)
        self.assert_downgraded('MISSING')

    def test_bss_extent(self):
        a = ObjectBytes(100, 8, '.bss extent', b'')
        b = replace(a, start=300, size=12)
        self.assertTrue(verify_object(a, replace(a, start=300), self.relation, self.out, 'data'))
        self.assertFalse(verify_object(a, b, self.relation, self.out, 'data'))
        self.assert_downgraded('EXTENT')

    def range_control(self, image, covered, side='linked'):
        claims = [(0, 16, 'headers', 'PE', (), True),
                  (32, covered, 'first-party code', 'unit.obj', ('f',), True)]
        return range_map(image, physical(image, self.out), claims, self.out, side)

    def test_extra_code(self):
        image = BytesImage(b'\xc3' * 16)
        _, coverage = self.range_control(image, 16)
        self.assertEqual(coverage['proven'], coverage['bytes'])
        self.range_control(BytesImage(b'\xc3' * 17, logical=17, raw=17), 16)
        self.assert_downgraded('UNEXPECTED')

    def test_missing_original_region(self):
        _, coverage = self.range_control(BytesImage(b'\xc3' * 16), 15, 'original')
        self.assertEqual(coverage['bytes'], 32)
        self.assert_downgraded('MISSING')

    def test_wrong_padding_class(self):
        image = BytesImage(b'\xc3' + bytes(15), logical=1)
        self.range_control(image, 16)
        self.assert_downgraded('MERGED')

    def test_outside_inventory(self):
        image = BytesImage(b'\xc3' * 16 + b'\x11')
        rows, _ = self.range_control(image, 16)
        self.assertEqual(rows[-1]['section'], 'overlay/gap')
        self.assert_downgraded('UNEXPECTED')

    def test_bad_rename_and_split(self):
        site = Site('write.obj', 'write.cpp', 'write', 1, 21, 41, 96, 196, 6, 'object', 8)
        use = replace(site, owner='read.obj', source='read.cpp', function='read', linked=200, symbol='member', addend=0)
        reference_graph([site, use], self.relation, self.out, lambda _: [])
        self.assert_downgraded('SPLIT')

    def test_stale_map(self):
        current = {'game.dll': digest(b'image'), 'game.map': digest(b'current'), 'a.obj': digest(b'object')}
        receipt = {'artifacts': dict(current), 'sources': 'tree'}
        self.assertTrue(validate_receipt(receipt, current, 'tree'))
        current['game.map'] = digest(b'older build')
        self.assertFalse(validate_receipt(receipt, current, 'tree'))
        self.out.add('TARGET', 'input', problem='stale map')
        self.assert_downgraded('TARGET')
        self.assertEqual(level(self.out.items, True, True, True, True), 'UNPROVEN')

    def test_review_cannot_raise_level(self):
        self.out.add('VALUE', 'data', original=10, linked=20)
        self.out.finish({})
        self.out.finish({self.out.items[0]['id']: 'reviewed'})
        self.assertEqual(self.out.items[0]['review'], 'reviewed')
        self.assert_downgraded('VALUE')

    def test_biased_loop_proof_and_bad_stride(self):
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        code = bytes.fromhex('bbf4ffffff8b830c00000083c30475f5c3')
        self.assertEqual(biased_loop(list(md.disasm(code, 0)), 7, 12), (0, 12, 12))
        bad = code[:13] + b'\x08' + code[14:]
        self.assertIsNone(biased_loop(list(md.disasm(bad, 0)), 7, 12))

    def test_a_range_check_bounds_a_character_index(self):
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        # libcmt __output: cmp bl,' ' / jl / cmp bl,'x' / jg / movsx eax,bl / mov al,[eax+table-32] / ret / nop / ret
        good = bytes.fromhex('80fb207c1280fb787f0d0fbec38a80e0ffffffc3909090c3')
        run = lambda code, entries=(), size=None: guarded_byte(list(md.disasm(code, 0)), 15, -32, size or len(code), set(entries))
        self.assertEqual(run(good), (0, 89, 89))
        change = lambda at, value: good[:at] + bytes.fromhex(value) + good[at + len(value) // 2:]
        for name, code in (('another register is checked', change(5, '80f9')), ('another register is widened', change(10, '0fbec1')),
                           ('unsigned lower check', change(3, '72')), ('no upper check', change(8, '9090')),
                           ('zero extension', change(10, '0fb6c3')), ('empty range', change(7, '10')),
                           ('a check that stays inside', change(9, '00')), ('a branch behind the checks', change(20, 'ebf4'))):
            with self.subTest(name):
                self.assertIsNone(run(code))
        self.assertIsNone(run(good, entries=[10]))                      # a jump table leads behind the checks
        self.assertIsNone(run(good, size=len(good) + 4))                # unread bytes could hold a branch
        self.assertEqual(run(good, entries=[len(good)], size=len(good) + 4), (0, 89, 89))

    def test_a_signed_loop_may_have_x87_code_between_comparison_and_branch(self):
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        # model_ops: xor eax,eax / add eax,4 / cmp eax,16 / faddp / fstp [eax+table-4] / jl
        good = bytes.fromhex('33c083c00483f810dec1d998fcffffff7cf0c3')
        run = lambda code: biased_loop(list(md.disasm(code, 0)), 12, -4)
        self.assertEqual(run(good), (0, 16, 16))
        for name, at, value in (('fcomip sets the flags', 8, 'dff1'), ('the flags are changed', 8, '85c0'),
                                ('no whole number of steps', 7, '11'), ('unsigned less or equal', 16, '76'),
                                ('the index changes again', 8, '8bc1')):
            with self.subTest(name):
                self.assertIsNone(run(good[:at] + bytes.fromhex(value) + good[at + len(value) // 2:]))

    def test_proven_boundary_vs_adjacent_global(self):
        pair = Pair(100, 200, 8, '.bss extent', 'array.obj', ('array',), 'checked extent', True)
        rel = Relation([pair], {})
        end = Site('a.obj', 'a.cpp', 'f', 1, 12, 22, 108, 208, 6, 'array', 8)
        self.assertEqual(rel.boundary_base(end), (100, 200))
        self.assertEqual(rel.boundary_base(replace(end, symbol='other')), (108, 208))


if __name__ == '__main__':
    unittest.main()
