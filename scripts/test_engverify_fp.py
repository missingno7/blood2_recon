"""Regression tests for initialized Intel scalar FP-pool references.

Load/return fixture bytes are compiler output from this ordinary test-only source:
  extern "C" float fp_fixture_float() { return 0.001f; }
  extern "C" double fp_fixture_double() { return 0.001; }
Historical ICL3 -Qvc5 -O2 -Qip emitted the two 16-byte sections below. They are
test fixtures only: no shipping code is copied or altered and no reconstruction
build consumes these bytes. Native operand addresses are resolved by the fake PE.
"""
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import mock_open, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'scripts'))
import engverify as E

FLOAT_CODE = bytes.fromhex('d90500000000c38bf68dbc2700000000')
DOUBLE_CODE = bytes.fromhex('dd0508000000c38bf68dbc2700000000')


class ObjectFixture:
    def __init__(self, code, pool, symbol='.data1', pool_flags=0x40):
        local = symbol == '.data1' or symbol.startswith('$T')
        self.code, self.pool = code, pool
        self.sections = [{'flags': 0x20, 'size': len(code), 'name': '.text'},
                         {'flags': pool_flags, 'size': len(pool), 'name': '.data1'}]
        self.symbols = [{'index': 0, 'name': '_fixture', 'value': 0, 'section': 1,
                         'class': 2, 'type': 0x20},
                        {'index': 1, 'name': symbol, 'value': 0,
                         'section': 2 if local else 0,
                         'class': 3 if local else 2, 'type': 0}]

    def section_data(self, section):
        return [self.code, self.pool][section]

    def relocs(self, section):
        return [(2, 1, 6)] if section == 0 else []


class TextFixture:
    Characteristics = 0x20
    VirtualAddress = 0x1000

    def __init__(self, code):
        self.code = code
        self.Misc_VirtualSize = len(code)

    def get_data(self):
        return self.code


class ImageFixture:
    class Header:
        ImageBase = 0x10000000
    OPTIONAL_HEADER = Header()

    def __init__(self, code, pool):
        self.code = bytearray(code)
        addend = struct.unpack_from('<I', code, 2)[0]
        struct.pack_into('<I', self.code, 2, self.Header.ImageBase + 0x2000 + addend)
        self.sections = [TextFixture(bytes(self.code))]
        self.pool = pool

    def get_data(self, rva, size):
        if 0x1000 <= rva < 0x1000 + len(self.code):
            return bytes(self.code[rva-0x1000:rva-0x1000+size])
        if 0x2000 <= rva < 0x2000 + len(self.pool):
            return self.pool[rva-0x2000:rva-0x2000+size]
        return b''


class FpLiteralTests(unittest.TestCase):
    def verify(self, code, source_pool, native_pool, symbol='.data1', ignored=False, pool_flags=0x40):
        obj = ObjectFixture(code, source_pool, symbol, pool_flags)
        image = ImageFixture(code, native_pool)
        with patch.object(E, 'open', mock_open(read_data=b'test-only object fixture'), create=True), \
                patch.object(E.coff, 'CoffObj', return_value=obj), \
                patch.object(E.pefile, 'PE', return_value=image), \
                patch.object(E, 'load_atlas_names', return_value={}):
            rows, bindings, conflicts = E.verify('test-only PE', 'fixture', ['fixture.obj'],
                                                {('fixture.obj', '_fixture'): 0x1000},
                                                ignore={'_fixture'} if ignored else ())
        self.assertEqual(conflicts, {})
        return rows[0], bindings

    def test_correct_float_retains_address_binding_and_strict_match(self):
        pool = struct.pack('<f', 0.001)
        row, bindings = self.verify(FLOAT_CODE, pool, pool)
        self.assertEqual(row['status'], 'EXACT_MATCH')
        self.assertEqual(bindings['.data1'], '0x2000')
        self.assertTrue(any(check[2] == 'FP literal ok' for check in row['checks']))

    def test_same_code_and_address_with_wrong_float_is_not_strict(self):
        row, bindings = self.verify(FLOAT_CODE, struct.pack('<f', 0.01), struct.pack('<f', 0.001))
        self.assertEqual(row['status'], 'CODEGEN_EQUIVALENT')
        self.assertEqual(bindings['.data1'], '0x2000')
        self.assertTrue(any('FP literal differs (4 bytes' in p for p in row['problems']))

    def test_double_checks_full_width_at_nonzero_addend(self):
        source = bytes(8) + struct.pack('<d', 0.001)
        actual = bytes(8) + struct.pack('<d', 0.002)
        self.assertEqual(source[8:12], actual[8:12])
        row, _ = self.verify(DOUBLE_CODE, source, actual)
        self.assertEqual(row['status'], 'CODEGEN_EQUIVALENT')
        self.assertTrue(any('FP literal differs (8 bytes' in p for p in row['problems']))
        row, _ = self.verify(DOUBLE_CODE, source, source)
        self.assertEqual(row['status'], 'EXACT_MATCH')

    def test_vc5_pool_literal_value_is_compared(self):
        good, bad = struct.pack('<f', 0.001), struct.pack('<f', 0.01)
        row, _ = self.verify(FLOAT_CODE, good, good, symbol='$T1234')
        self.assertEqual(row['status'], 'EXACT_MATCH')
        self.assertTrue(any(check[2] == 'FP literal ok' for check in row['checks']))
        row, _ = self.verify(FLOAT_CODE, bad, good, symbol='$T1234')
        self.assertEqual(row['status'], 'CODEGEN_EQUIVALENT')
        self.assertTrue(any('FP literal differs (4 bytes' in p for p in row['problems']))

    def test_uninitialized_vc5_temporary_is_not_a_literal(self):
        row, _ = self.verify(FLOAT_CODE, bytes(4), struct.pack('<f', 1.0), symbol='$T1234', pool_flags=0x80)
        self.assertFalse(any('FP literal' in check[2] for check in row['checks']))

    def test_truncated_initialized_literal_fails_closed(self):
        row, _ = self.verify(FLOAT_CODE, bytes(2), struct.pack('<f', 0.001))
        self.assertEqual(row['status'], 'CODEGEN_EQUIVALENT')

    def test_external_mutable_global_is_not_treated_as_a_pool_literal(self):
        row, _ = self.verify(FLOAT_CODE, b'', struct.pack('<f', 50.0), symbol='_runtime_value')
        self.assertEqual(row['status'], 'EXACT_MATCH')
        self.assertFalse(any('FP literal' in check[2] for check in row['checks']))

    def test_declared_ignored_copy_does_not_bind_another_tus_pool(self):
        row, bindings = self.verify(FLOAT_CODE, struct.pack('<f', 0.01), struct.pack('<f', 0.001), ignored=True)
        self.assertFalse(any('FP literal' in check[2] for check in row['checks']))
        self.assertNotIn('.data1', bindings)


class LabelFixture(ObjectFixture):
    """mov eax, offset $L7 / ret, padded; the label stands at VALUE of its own section."""
    def __init__(self, code, name, value=5):
        super().__init__(code, b'', '$L7')
        self.symbols = [dict(self.symbols[0], name=name),
                        {'index': 1, 'name': '$L7', 'value': value, 'section': 1, 'class': 6, 'type': 0}]

    def relocs(self, section):
        return [(1, 1, 6)] if section == 0 else []


class LabelTests(unittest.TestCase):
    CODE = bytes.fromhex('b800000000c38bf6')

    def verify(self, *values):
        native = b''.join(b'\xb8' + struct.pack('<I', 0x10001005 + 8*k) + self.CODE[5:] for k in range(len(values)))
        image = ImageFixture(native, b'')
        image.code = bytearray(native)
        image.sections = [TextFixture(native)]
        objects = [LabelFixture(self.CODE, '_f%d' % k, v) for k, v in enumerate(values)]
        with patch.object(E, 'open', mock_open(read_data=b'test-only object fixture'), create=True), \
                patch.object(E.coff, 'CoffObj', side_effect=objects), \
                patch.object(E.pefile, 'PE', return_value=image), \
                patch.object(E, 'load_atlas_names', return_value={}):
            return E.verify('test-only PE', 'fixture', ['o%d.obj' % k for k in range(len(values))],
                            {('o%d.obj' % k, '_f%d' % k): 0x1000 + 8*k for k in range(len(values))})

    def test_equal_label_numbers_of_two_objects_are_two_labels(self):
        rows, bindings, conflicts = self.verify(5, 5)
        self.assertEqual([r['status'] for r in rows], ['EXACT_MATCH'] * 2)
        self.assertEqual((bindings, conflicts), ({'o0.obj!$L7': '0x1005', 'o1.obj!$L7': '0x100d'}, {}))

    def test_label_of_one_object_keeps_its_name(self):
        self.assertEqual(self.verify(5)[1], {'$L7': '0x1005'})

    def test_label_must_stand_at_its_own_offset(self):
        rows, _, _ = self.verify(5, 4)
        self.assertEqual([r['status'] for r in rows], ['EXACT_MATCH', 'CODEGEN_EQUIVALENT'])
        self.assertIn('label mismatch: 0x100c', rows[1]['problems'][0])


if __name__ == '__main__':
    unittest.main()
