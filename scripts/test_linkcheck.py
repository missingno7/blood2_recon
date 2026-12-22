import struct
from types import SimpleNamespace
import unittest

import linkcheck as L


class Image:
    def __init__(self, base, start, body):
        self.base, self.start, self.body = base, start, body
        self.relocs = {start + 1}

    def get(self, start, size):
        offset = start - self.start
        return self.body[offset:offset + size]

    def relocations(self, start, stop):
        return [r for r in self.relocs if start <= r < stop]


class LinkCheckTests(unittest.TestCase):
    def test_equal_relocated_bytes_and_wrong_target(self):
        def image(base, start, target):
            return Image(base, start, b'\x68' + struct.pack('<I', base + target) + b'\xc3')

        old, new = image(0x400000, 0x1000, 0x2040), image(0x500000, 0x2000, 0x3070)
        same = lambda _, sym, kind, a, b: None if (sym, kind, a, b) == (3, 6, 0x2040, 0x3070) else 'wrong target'
        args = (0x1000, 0x2000, 6, [(1, 3, 6)], same)
        self.assertIsNone(L.identical_span(old, new, *args))
        bad = image(0x500000, 0x2000, 0x3074)
        self.assertIn('wrong target', L.identical_span(old, bad, *args))
        new.relocs.add(0x2003)
        self.assertEqual(L.identical_span(old, new, *args), 'relocation sites')
        new.relocs.remove(0x2003)
        new.body = new.body[:-1] + b'\x90'
        self.assertIn('literal bytes +0x5', L.identical_span(old, new, *args))

    def test_an_absolute_symbol_has_no_relocation_but_keeps_its_value(self):
        same = lambda *_: 'wrong target'
        old, new = (Image(0x400000, 0x1000, b'\x64\xa1' + bytes(4)) for _ in range(2))
        old.relocs, new.relocs = {0x9000}, {0x9000}
        args = (0x1000, 0x1000, 6, [(2, 7, 6)], same)
        self.assertEqual(L.identical_span(old, new, *args), 'relocation sites')
        self.assertIsNone(L.identical_span(old, new, *args, absolute={7}))
        new.body = b'\x64\xa1\x04\0\0\0'
        self.assertIn('absolute value', L.identical_span(old, new, *args, absolute={7}))

    def test_map_keeps_aliases_and_checks_entry(self):
        image = SimpleNamespace(base=0x400000,
                                pe=SimpleNamespace(sections=[SimpleNamespace(VirtualAddress=0x1000)]),
                                hdr=lambda _: 0x1004)
        source = """Preferred load address is 00400000
 0001:00000000 00000010H .text CODE
 0001:00000004 _one 00401004 f i Unit.obj
 0001:00000004 _two 00401004 f lib:Unit.obj
 entry point at 0001:00000004
"""
        entries, groups = L.linker_map(source, image)
        self.assertEqual([e.owner for e in entries], ['unit.obj', 'lib:unit.obj'])
        self.assertEqual(groups, [('.text', 0x1000, 16)])
        with self.assertRaisesRegex(ValueError, 'entry point differs'):
            L.linker_map(source.replace('at 0001:00000004', 'at 0001:00000005'), image)

    def test_review_only_matches_the_reported_difference(self):
        finding = {'kind': 'data_different', 'key': 'table', 'original': 3, 'linked': 5}
        first = dict(finding)
        self.assertEqual(L.findings_exit([first], {}), 1)
        reviewed = {first['id']: 'Reviewed source mismatch.'}
        self.assertEqual(L.findings_exit([dict(finding)], reviewed), 0)
        self.assertEqual(L.findings_exit([dict(finding, linked=7)], reviewed), 1)

    def test_negative_search_uses_even_short_literal_anchors(self):
        body = b'\x68\0\0\0\0\xc3'
        fixups = [(1, 0, 6)]
        self.assertTrue(L.has_literal_match(b'\x90\x68\x01\x02\x03\x04\xc3', body, fixups))
        self.assertFalse(L.has_literal_match(b'\x90\x68\x01\x02\x03\x04\xc2', body, fixups))

    def test_bad_first_slot_does_not_hide_later_bad_slots(self):
        body = lambda a, b: b'\x90' + struct.pack('<II', a, b)
        old = Image(0x400000, 0x1000, body(0x404000, 0x405000))
        new = Image(0x500000, 0x2000, body(0x506000, 0x507000))
        old.relocs.add(0x1005)
        new.relocs.add(0x2005)
        seen = []
        reason = L.identical_span(old, new, 0x1000, 0x2000, 9, [(1, 3, 6), (5, 4, 6)],
                                  lambda *_: 'wrong target', lambda *args: seen.append(args))
        self.assertIn('+0x1', reason)
        self.assertEqual([(off, symbol, verdict) for off, symbol, _, _, verdict in seen],
                         [(1, 3, 'wrong target'), (5, 4, 'wrong target')])

    def test_folded_deleting_stub_checks_both_calls(self):
        body = bytes.fromhex('568bf1e800000000f644240801740956e80000000083c4048bc65ec204009090')

        def image(rva, first, second):
            code = bytearray(body)
            struct.pack_into('<i', code, 4, first - rva - 8)
            struct.pack_into('<i', code, 17, second - rva - 21)
            return Image(0x400000, rva, code)

        old, linked = image(0x1000, 0x3000, 0x3100), image(0x2000, 0x4000, 0x4100)
        a = {'??1Context@@': {0x3000}, '??3@YAXPAX@Z': {0x3100}}
        b = {'??1Context@@': {0x4000}, '??3@YAXPAX@Z': {0x4100}}
        self.assertTrue(L.deleting_stub(old, linked, 0x1000, 0x2000, a, b))
        struct.pack_into('<i', linked.body, 17, 0)
        self.assertFalse(L.deleting_stub(old, linked, 0x1000, 0x2000, a, b))


if __name__ == '__main__':
    unittest.main()
