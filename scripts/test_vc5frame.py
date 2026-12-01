"""Synthetic parser/model counterexamples, independent of game/oracle assets."""
from pathlib import Path
import struct
import tempfile
import unittest

import vc5frame as F

TEST_SCRATCH = Path(__file__).resolve().parents[1] / 'build' / 'vc5frame-tests'
TEST_SCRATCH.mkdir(parents=True, exist_ok=True)


def listing(body, equates='_a$ = -4\n_b$ = -8\ntv42 = -12\n$T99 = -16', name='_f'):
    return equates + '\n' + name + ' PROC NEAR\n' + body + '\n' + name + ' ENDP\n'


class ListingTests(unittest.TestCase):
    def test_vc5_density_sort_equal_ties_use_lower_midpoint(self):
        items = [{'creation': i, 'weight': 2, 'width': 4} for i in range(6)]
        self.assertEqual([s['creation'] for s in F.density_sort(items)], [2, 3, 1, 4, 0, 5])
        self.assertEqual([s['creation'] for s in items], list(range(6)))
        mixed = [{'weight': 4, 'width': 4}, {'weight': 8, 'width': 4}, {'weight': 2, 'width': 4}]
        self.assertEqual([s['weight'] for s in F.density_sort(mixed)], [8, 4, 2])

    def test_scoped_equates_aliases_and_temp_names(self):
        text = listing('mov eax, DWORD PTR _a$[esp+16]\nret 0', '_a$ = -4\n_alias$ = -4\ntv42 = -8\n$T99 = -12')
        text += listing('ret 0', '_different$ = -4', '_g')
        first, second = F.parse_listing(text)
        result = F.analyse(first)
        self.assertEqual(result['slots'][-1]['occupants'], ['_a$', '_alias$'])
        self.assertEqual(result['occupants']['_alias$']['references'], 0)
        self.assertEqual(result['occupants']['tv42']['kind'], 'backend_temp')
        self.assertEqual(result['occupants']['$T99']['kind'], 'compiler_temp')
        self.assertEqual(second.offsets, {'_different$': -4})

    def test_read_modify_write_x87_and_address(self):
        f = F.parse_listing(listing('''; 10 : own test
mov DWORD PTR _a$[esp+16], eax
inc DWORD PTR _a$[esp+16]
fld DWORD PTR _a$[esp+16]
fstp DWORD PTR tv42[esp+16]
lea ecx, DWORD PTR $T99[esp+16]
ret 0'''))[0]
        s = F.inventory(f)
        self.assertEqual((s['_a$']['references'], s['_a$']['reads'], s['_a$']['writes']), (4, 2, 2))
        self.assertEqual(s['tv42']['writes'], 1)
        self.assertEqual(s['$T99']['addresses'], 1)
        self.assertEqual(s['$T99']['widths'], set())  # LEA's PTR width is not object size.
        self.assertEqual(s['_a$']['events'][0]['line'], 10)

    def test_general_ebp_is_not_a_frame(self):
        f = F.parse_listing(listing('mov ebp, eax\nfld DWORD PTR [ebp+4]\nret 0'))[0]
        self.assertEqual(sum(s['references'] for s in F.inventory(f).values()), 0)

    def test_numeric_fpo_prefix_survives_esp_adjustments(self):
        f = F.parse_listing(listing('''mov DWORD PTR -4+[esp+16], eax
push ecx
mov ecx, DWORD PTR -4+[esp+20]
ret 0'''))[0]
        s = F.inventory(f)
        self.assertEqual(s['OURS:raw-esp:-4']['offset'], -4)
        self.assertEqual(s['OURS:raw-esp:-4']['references'], 2)

    def test_raw_ebp_homes_and_aggregate_fields(self):
        f = F.parse_listing(listing('''push ebp
mov ebp, esp
sub esp, 16
fst DWORD PTR -4+[ebp]
fld DWORD PTR -8+[ebp]
mov eax, DWORD PTR _a$[ebp+4]
mov ecx, DWORD PTR _a$[ebp]
ret 0'''))[0]
        s = F.inventory(f)
        self.assertEqual(s['OURS:raw-ebp:-4']['offset'], -4)
        self.assertEqual(s['OURS:raw-ebp:-8']['offset'], -8)
        self.assertEqual(s['_a$']['field_offsets'], {0, 4})
        self.assertEqual(F.prediction(f, s)['excluded']['_a$'], 'aggregate/subfield accesses')
        self.assertEqual(f.frame_bytes, 16)

    def test_chkstk_large_frame(self):
        f = F.parse_listing(listing('mov eax, 8192\ncall __chkstk\nret 0'))[0]
        self.assertEqual(f.frame_bytes, 8192)

    def test_eh_funclet_is_not_main_function_instructions(self):
        text = listing('''push ecx
mov DWORD PTR $T99[esp+4], eax
ret 0
_TEXT ENDS
text$x SEGMENT
$Lcleanup:
mov eax, DWORD PTR $T99[ebp-4]
ret 0
text$x ENDS''')
        f = F.parse_listing(text)[0]
        self.assertEqual(len(f.instructions), 3)
        self.assertEqual(len(f.auxiliary_instructions), 2)
        report = F.analyse(f)
        self.assertEqual(report['occupants']['$T99']['references'], 1)
        self.assertEqual(report['auxiliary_occupants']['$T99']['references'], 1)
        text = listing('''mov eax, DWORD PTR [ebp+4]
ret 0
_TEXT ENDS
text$x SEGMENT
mov eax, DWORD PTR [ebp+4]
ret 0
text$x ENDS''')
        f = F.parse_listing(text)[0]
        self.assertEqual(f.instructions[0].accesses, [])
        self.assertEqual(len(f.auxiliary_instructions[0].accesses), 1)

    def test_disjoint_lifetimes_reuse_but_simultaneous_values_interfere(self):
        disjoint = F.parse_listing(listing('''mov DWORD PTR _a$[esp+16], eax
push DWORD PTR _a$[esp+16]
mov DWORD PTR _b$[esp+16], eax
push DWORD PTR _b$[esp+16]
ret 0'''))[0]
        p = F.prediction(disjoint, F.inventory(disjoint))
        self.assertEqual(len(p['slots']), 1)
        simultaneous = F.parse_listing(listing('''mov DWORD PTR _a$[esp+16], eax
mov DWORD PTR _b$[esp+16], eax
push DWORD PTR _a$[esp+16]
push DWORD PTR _b$[esp+16]
ret 0'''))[0]
        p = F.prediction(simultaneous, F.inventory(simultaneous))
        self.assertEqual(len(p['slots']), 2)

    def test_loops_and_unknown_switch_refusal(self):
        f = F.parse_listing(listing('''mov DWORD PTR _a$[esp+16], eax
$L1:
inc DWORD PTR _a$[esp+16]
cmp DWORD PTR _a$[esp+16], 4
jne SHORT $L1
ret 0'''))[0]
        self.assertFalse(F.control_flow(f)[1])
        f.instructions[-1] = F.Instruction('jmp', 'DWORD PTR $Lswitch[eax*4]', None)
        self.assertIn('refused', F.prediction(f, F.inventory(f)))

    def test_prediction_does_not_read_offsets_for_its_slot_order(self):
        f = F.parse_listing(listing('''mov DWORD PTR _a$[esp+16], eax
mov DWORD PTR _b$[esp+16], eax
push DWORD PTR _a$[esp+16]
push DWORD PTR _a$[esp+16]
push DWORD PTR _b$[esp+16]
ret 0'''))[0]
        first = F.prediction(f, F.inventory(f))
        f.offsets['_a$'], f.offsets['_b$'] = f.offsets['_b$'], f.offsets['_a$']
        second = F.prediction(f, F.inventory(f))
        self.assertEqual(first['slots'], second['slots'])
        self.assertNotEqual(first['comparisons'], second['comparisons'])


def object_with_bss(entries):
    """Minimal synthetic i386 COFF, short names only; section bytes are absent."""
    symptr = 60
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, symptr, len(entries), 0, 0)
    section = b'.bss\0\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, 64, 0, 0, 0, 0, 0, 0xc0300080)
    symbols = b''.join(name.encode().ljust(8, b'\0') + struct.pack('<IhHBB', off, sec, 0, 2, 0)
                       for name, off, sec in entries)
    return header + section + symbols + struct.pack('<I', 4)


def code_object(code):
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + len(code), 1, 0, 0)
    section = b'.text\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, len(code), 60, 0, 0, 0, 0, 0x60000020)
    symbol = b'_f\0\0\0\0\0\0' + struct.pack('<IhHBB', 0, 1, 0x20, 2, 0)
    return header + section + code + symbol + struct.pack('<I', 4)


def code_pe(code):
    data = bytearray(1024)
    data[:2] = b'MZ'
    struct.pack_into('<I', data, 0x3c, 0x80)
    data[0x80:0x84] = b'PE\0\0'
    struct.pack_into('<HHIIIHH', data, 0x84, 0x14c, 1, 0, 0, 0, 224, 0x102)
    optional = 0x98
    struct.pack_into('<H', data, optional, 0x10b)
    for offset, value in [(16, 0x1000), (20, 0x1000), (28, 0x400000), (32, 0x1000),
                          (36, 0x200), (56, 0x2000), (60, 0x200), (92, 16)]:
        struct.pack_into('<I', data, optional + offset, value)
    start = optional + 224
    data[start:start + 8] = b'.text\0\0\0'
    struct.pack_into('<IIIIIIHHI', data, start + 8, len(code), 0x1000, 0x200, 0x200, 0, 0, 0, 0, 0x60000020)
    data[0x200:0x200 + len(code)] = code
    return data


class ComparisonTests(unittest.TestCase):
    def test_slot_names_and_nonstack_differences_remain_visible(self):
        # OURS: synthetic i386 fixtures, never original game code.
        ours = bytes.fromhex('83ec08 89442404 8b4c2404 83c408 c3')
        native = bytes.fromhex('83ec08 89442400 8b4c2400 83c408 c3')
        fn = F.parse_listing(listing('''sub esp, 8
mov DWORD PTR _a$[esp+8], eax
mov ecx, DWORD PTR _a$[esp+8]
add esp, 8
ret 0'''))[0]
        with tempfile.TemporaryDirectory(dir=TEST_SCRATCH) as directory:
            obj, pe = Path(directory) / 'ours.obj', Path(directory) / 'native.exe'
            obj.write_bytes(code_object(ours))
            pe.write_bytes(code_pe(native))
            result = F.compare(fn, obj, pe, 0x1000)
            self.assertTrue(result['listing_aligned'])
            self.assertEqual(result['different_unmasked_bytes'], 2)
            self.assertEqual(result['changed_occupants'][0]['name'], '_a$')
            self.assertTrue(result['changed_occupants'][0]['consistent_home_translation'])
            self.assertEqual(result['changed_occupants'][0]['native_minus_ours_displacements'], [-4])
            fn.instructions[1].mnemonic = 'push'
            result = F.compare(fn, obj, pe, 0x1000)
            self.assertFalse(result['listing_aligned'])
            self.assertFalse(result['changed_occupants'])


class BssTests(unittest.TestCase):
    def test_hash_recurrence_and_overflow(self):
        self.assertEqual(F.identifier_bucket('a'), 97)
        self.assertEqual(F.identifier_bucket('ab'), 492)
        # A separate big-integer reference folds to uint32 after every character.
        h = 0
        for ch in 'our_long_diagnostic_identifier':
            h = (h * 4 + h // 16 + ord(ch)) & 0xffffffff
        self.assertEqual(F.identifier_bucket('our_long_diagnostic_identifier'), (h ^ (h >> 16)) & 1023)

    def test_object_order_zero_tail_and_common_separation(self):
        with tempfile.TemporaryDirectory(dir=TEST_SCRATCH) as directory:
            p = Path(directory) / 'probe.obj'
            p.write_bytes(object_with_bss([('a', 0, 1), ('ab', 4, 1), ('zero', 8, 1), ('common', 4, 0)]))
            specs = {'a': {'key': 'a', 'declaration': 1}, 'ab': {'key': 'ab', 'declaration': 0},
                     'zero': {'key': 'zero', 'declaration': -1, 'initialized_zero': True}}
            result = F.bss_report(p, specs)
            section = result['sections'][0]
            self.assertEqual(section['hash_rule']['correct'], 3)
            self.assertEqual(section['declaration_rule']['correct'], 0)
            self.assertTrue(section['fully_mapped'])
            self.assertEqual(result['common_symbols_not_section_layout'][0]['name'], 'common')
            p.write_bytes(object_with_bss([('a', 0, 1), ('ab', 4, 1), ('zero_a', 8, 1), ('zero_b', 12, 1)]))
            specs = {'a': {'key': 'a', 'declaration': 0}, 'ab': {'key': 'ab', 'declaration': 1},
                     'zero_a': {'key': 'zero_a', 'declaration': 2, 'initialized_zero': True},
                     'zero_b': {'key': 'zero_b', 'declaration': -1, 'definition': 3, 'initialized_zero': True}}
            section = F.bss_report(p, specs)['sections'][0]
            self.assertEqual(section['hash_rule']['order'], ['a', 'ab', 'zero_a', 'zero_b'])


if __name__ == '__main__':
    unittest.main()
