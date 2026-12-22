"""Private controls for the COFF contribution graph and the PE witnesses."""
from dataclasses import replace
from pathlib import Path
import shutil
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock

import imagegraph as g
import imageproof as proof
from pecompare import Image


def word(value):
    return struct.pack('<I', value)


class MemoryImage:
    base = 0x10000000

    def __init__(self, packets, *, relocs=(), limit=0x2000, raw=None, code=None):
        data = bytearray(limit-0x1000)
        for rva, body in packets.items():
            pos = rva - 0x1000
            data[pos:pos+len(body)] = body
        self.data = bytes(data)
        self.relocs = set(relocs)
        self.section = SimpleNamespace(VirtualAddress=0x1000, SizeOfRawData=len(data) if raw is None else raw,
                                       Misc_VirtualSize=len(data), Characteristics=0xc0000040, Name=b'.data')
        text = SimpleNamespace(**{**vars(self.section), 'Characteristics': 0x60000020})     # everything from CODE on
        self.pe = SimpleNamespace(get_section_by_rva=lambda r: None if not 0x1000 <= r < limit else
                                  text if code is not None and r >= code else self.section,
                                  DIRECTORY_ENTRY_BASERELOC=bool(relocs), sections=[self.section])

    def sec_bytes(self, section):
        return self.data

    def get(self, start, size):
        if start < 0x1000 or start + size > 0x1000 + self.section.SizeOfRawData:
            return b''
        return self.data[start-0x1000:start-0x1000+size]

    def relocations(self, start, end):
        return sorted(r for r in self.relocs if start <= r < end)


def node(name, body, fixups=(), *, size=None, flags=0x40):
    return g.Node((name + '.obj', 1), '.data', len(body) if size is None else size,
                  flags, body, (name,), fixups, source=name + '.cpp')


class GraphTests(unittest.TestCase):
    def run_graph(self, nodes, old, new, locations, *, old_relocs=(), new_relocs=()):
        out = proof.Findings()
        graph = g.Graph((MemoryImage(old, relocs=old_relocs), MemoryImage(new, relocs=new_relocs)),
                        {n.key:replace(n, places=[set(),set()]) for n in nodes}, {}, out)
        for n,a,b in locations:
            if a is not None:
                graph.place(n.key,0,a,('test anchor',))
            if b is not None:
                graph.place(n.key,1,b,('test anchor',))
        alive = graph.finish()
        return alive, out, graph

    def assert_kind(self, out, kind):
        self.assertIn(kind,{f['kind'] for f in out.items})

    def test_cycle_is_proven_then_pruned_by_changed_float_bit(self):
        akey,bkey=('a.obj',1),('b.obj',1)
        a=node('a',bytes(4),(g.Fixup(0,6,0,'b',(bkey,0)),))
        b=node('b',bytes(4)+word(0x80000000),(g.Fixup(0,6,0,'a',(akey,0)),))
        old={0x1000:word(MemoryImage.base+0x1010),0x1010:word(MemoryImage.base+0x1000)+word(0x80000000)}
        new={0x1100:word(MemoryImage.base+0x1110),0x1110:word(MemoryImage.base+0x1100)+word(0x80000000)}
        live,out,_=self.run_graph([a,b],old,new,[(a,0x1000,0x1100)],old_relocs=(0x1000,0x1010),
                                  new_relocs=(0x1100,0x1110))
        self.assertEqual(live,{akey,bkey})
        self.assertFalse(out.items)
        changed=dict(new); changed[0x1110]=changed[0x1110][:4]+word(0)
        live,out,_=self.run_graph([a,b],old,changed,[(a,0x1000,0x1100)],old_relocs=(0x1000,0x1010),
                                  new_relocs=(0x1100,0x1110))
        self.assertFalse(live)
        self.assert_kind(out,'VALUE')

    def test_string_swap(self):
        a,b=node('a',b'one\0'),node('b',b'two\0')
        _,out,_=self.run_graph([a,b],{0x1000:a.body,0x1004:b.body},
                                {0x1100:b.body,0x1104:a.body},[(a,0x1000,0x1100),(b,0x1004,0x1104)])
        self.assert_kind(out,'VALUE')

    def displaced_pointer(self, name, changed, addend=0, old_target=0x1020):
        dst=node('callback',b'\xc3\x90\x90\x90')
        other=node('other',dst.body)
        src=node(name,bytes(4),(g.Fixup(0,6,addend,'callback',(dst.key,0)),))
        old={0x1000:word(MemoryImage.base+old_target+addend),0x1020:dst.body,0x1040:other.body}
        new={0x1100:word(MemoryImage.base+changed+addend),0x1120:dst.body,0x1140:other.body}
        return self.run_graph([dst,other,src],old,new,[(src,0x1000,0x1100),(dst,0x1020,0x1120),(other,0x1040,0x1140)],
                             old_relocs=(0x1000,),new_relocs=(0x1100,))

    def test_same_signature_callback_exchange(self):
        live,out,_=self.displaced_pointer('callbacks',0x1140)
        self.assert_kind(out,'TARGET')
        self.assertNotIn(('callbacks.obj',1),live)

    def test_vtable_slot(self):
        _,out,_=self.displaced_pointer('vtable',0x1140)
        self.assert_kind(out,'TARGET')

    def test_wrong_addend(self):
        _,out,_=self.displaced_pointer('table',0x1124,addend=8)
        self.assert_kind(out,'TARGET')

    def test_two_globals_exchanged(self):
        _,out,_=self.displaced_pointer('global_users',0x1140,old_target=0x1040)
        self.assert_kind(out,'MERGED')

    def test_one_global_split_in_two(self):
        a,b=node('a',b'abcd'),node('b',b'abcd')
        live,out,_=self.run_graph([a,b],{0x1000:a.body},{0x1100:a.body,0x1110:b.body},
                                  [(a,0x1000,0x1100),(b,0x1000,0x1110)])
        self.assertFalse(live)
        self.assert_kind(out,'SPLIT')

    def test_bss_extent(self):
        z=node('z',b'',size=8,flags=0x80)
        before=MemoryImage({},limit=0x1007,raw=0)
        after=MemoryImage({},limit=0x1008,raw=0)
        self.assertEqual(g.local_result(before,z,0x1000)[0],'EXTENT')
        self.assertIsNone(g.local_result(after,z,0x1000)[0])

    def test_symmetric_zero_targets_remain_one_reference(self):
        x,y=node('x',b'',size=4,flags=0x80),node('y',b'',size=4,flags=0x80)
        a=node('a',bytes(8),(g.Fixup(0,6,0,'x',(x.key,0)),g.Fixup(4,6,0,'y',(y.key,0))))
        old={0x1000:word(MemoryImage.base+0x1040)+word(MemoryImage.base+0x1020)}
        new={0x1100:word(MemoryImage.base+0x1120)+word(MemoryImage.base+0x1140)}
        alive,out,graph=self.run_graph([a,x,y],old,new,[(a,0x1000,0x1100)],
                                       old_relocs=(0x1000,0x1004),new_relocs=(0x1100,0x1104))
        self.assertFalse(out.items)
        self.assertEqual(g.state(graph,alive,x.key),'one_reference')
        self.assertEqual(g.state(graph,alive,y.key),'one_reference')

    def test_removed_relocation(self):
        dst=node('dst',b'abcd')
        a=node('a',bytes(4),(g.Fixup(0,6,0,'dst',(dst.key,0)),))
        old={0x1000:word(MemoryImage.base+0x1020),0x1020:dst.body}
        new={0x1100:word(MemoryImage.base+0x1120),0x1120:dst.body}
        live,out,_=self.run_graph([a,dst],old,new,[(a,0x1000,0x1100)],
                                  old_relocs=(0x1000,),new_relocs=(0x1108,))
        self.assertFalse(live)
        self.assert_kind(out,'TARGET')

    def test_changed_padding_byte(self):
        img=MemoryImage({0x1002:b'\x11'})
        out=proof.Findings()
        proof.graph_padding(img,{(0x1000,2,1,'a'),(0x1004,2,4,'b')},[],out,0)
        self.assert_kind(out,'VALUE')

    def test_changed_import(self):
        out=proof.Findings()
        proof.compare_imports(SimpleNamespace(imports=lambda:[('x.dll',['Orig'])]),
                              SimpleNamespace(imports=lambda:[('x.dll',['New'])]),out)
        self.assert_kind(out,'TARGET')

    def test_changed_resource(self):
        out=proof.Findings()
        proof.compare_resources({(1,2,3):(0x1000,b'a',0,0)},{(1,2,3):(0x1100,b'b',0,0)},
                                [],[[],[]],out)
        self.assert_kind(out,'VALUE')

    def test_extra_and_missing_function_bytes(self):
        img=SimpleNamespace(data=b'\xc3'*16,sections={'.text':SimpleNamespace(Characteristics=0x20)})
        base=[proof.Range('file',0,16,'.text',0x1000,'unexplained')]
        for side, kind in (('original','MISSING'),('linked','UNEXPECTED')):
            out=proof.Findings()
            proof.range_map(img,base,[(0x1000,8,'first-party code','a.obj',('a',),True)],out,side)
            self.assert_kind(out,kind)


class DisplacedTests(unittest.TestCase):
    """The status 'displaced': equal contents and references at other addresses, and nothing weaker."""
    B = MemoryImage.base

    def graph(self, nodes, old, new, places, old_relocs, new_relocs):
        out = proof.Findings()
        graph = g.Graph((MemoryImage(old, relocs=old_relocs), MemoryImage(new, relocs=new_relocs)),
                        {n.key: replace(n, places=[set(), set()]) for n in nodes}, {}, out)
        for n, a, b in places:
            graph.place(n.key, 0, a, ('test anchor',))
            graph.place(n.key, 1, b, ('test anchor',))
        alive = graph.finish()
        return graph, alive, g.Displaced(graph)

    def split(self, x=0x1040, y=0x1060, content=None, writable=True, third=None):
        """A user with references to two variables of one contribution, which the original keeps at X and Y."""
        key = ('vars.obj', 1)
        data = replace(node('vars', b'AAAABBBB', flags=0xc0000040 if writable else 0x40000040), values=(0, 4))
        fix = [g.Fixup(0, 6, 0, 'a', (key, 0)), g.Fixup(4, 6, 0, 'b', (key, 4))] + ([g.Fixup(8, 6, 0, 'b', (key, 4))] if third else [])
        user = node('user', bytes(4 * len(fix)), tuple(fix))
        old = {0x1000: b''.join(word(self.B + v) for v in (x, y, third) if v), x: b'AAAA', y: content or b'BBBB'}
        if third:
            old[third] = b'BBBB'
        new = {0x1100: b''.join(word(self.B + v) for v in (0x1140, 0x1144, 0x1144)[:len(fix)]), 0x1140: b'AAAABBBB'}
        relocs = [tuple(base + 4 * i for i in range(len(fix))) for base in (0x1000, 0x1100)]
        return user, data, self.graph([user, data], old, new, [(user, 0x1000, 0x1100)], *relocs)

    def test_two_variables_of_one_contribution_may_move_apart(self):
        user, data, (graph, alive, placed) = self.split()
        self.assertFalse(alive)                                                     # never proven
        self.assertEqual(placed.rows(data.key), [(0, 4, [0x1040]), (4, 4, [0x1060])])
        self.assertEqual(placed.rows(user.key), [(0, 8, [0x1000])])
        self.assertEqual(self.split(x=0x1060, y=0x1040)[2][2].rows(user.key), [(0, 8, [0x1000])])         # other order

    def test_changed_content_is_not_displaced(self):
        user, data, (_, _, placed) = self.split(content=b'BBBC')
        self.assertEqual(placed.rows(user.key), [(0, 8, [])])
        self.assertEqual(placed.rows(data.key), [(0, 4, [0x1040]), (4, 4, [])])
        self.assertIn('VALUE', placed.causes()[user.key]['reason'][0])

    def test_parts_must_not_overlap(self):
        user, _, (_, _, placed) = self.split(x=0x1040, y=0x1042, content=b'BBBB')
        self.assertEqual(placed.rows(user.key), [(0, 8, [])])
        data = replace(node('vars', b'', size=8, flags=0xc0000080), values=(0, 4))    # zero-filled: only the overlap can tell
        user = node('user', bytes(8), (g.Fixup(0, 6, 0, 'a', (data.key, 0)), g.Fixup(4, 6, 0, 'b', (data.key, 4))))
        for y, holds in ((0x1048, [0x1000]), (0x1042, [])):
            _, _, placed = self.graph([user, data], {0x1000: word(self.B + 0x1040) + word(self.B + y)},
                                      {0x1100: word(self.B + 0x1140) + word(self.B + 0x1144)}, [(user, 0x1000, 0x1100)],
                                      (0x1000, 0x1004), (0x1100, 0x1104))
            self.assertEqual(placed.rows(user.key), [(0, 8, holds)])

    def test_fill_at_the_end_of_a_zero_filled_block(self):
        big = replace(node('big', b'', size=32, flags=0xc0500080), values=(0,))                         # aligned to 16
        far = node('far', b'', size=4, flags=0xc0300080)
        user = node('user', bytes(8), (g.Fixup(0, 6, 0, 'big', (big.key, 0)), g.Fixup(4, 6, 0, 'far', (far.key, 0))))
        for at, holds in ((0x1060, [0x1000]), (0x1054, [0x1000]), (0x1051, [0x1000]), (0x1050, []), (0x1044, [])):
            _, alive, placed = self.graph([user, big, far], {0x1000: word(self.B + 0x1040) + word(self.B + at)},
                                          {0x1100: word(self.B + 0x1140) + word(self.B + 0x1180)}, [(user, 0x1000, 0x1100)],
                                          (0x1000, 0x1004), (0x1100, 0x1104))
            with self.subTest(at=hex(at)):
                self.assertEqual(placed.rows(user.key), [(0, 8, holds)])

    def test_access_width(self):
        md = proof.Cs(proof.CS_ARCH_X86, proof.CS_MODE_32)
        md.detail = True
        for code, offset, width in ((b'\xd9\x05' + bytes(4), 2, 4), (b'\xdd\x05' + bytes(4), 2, 8), (b'\xa1' + bytes(4), 1, 4),
                                    (b'\x66\xc7\x05' + bytes(6), 3, 2), (b'\xb8' + bytes(4), 1, None), (b'\x68' + bytes(4), 1, None),
                                    (b'\x8d\x05' + bytes(4), 2, None), (b'\xd9\x04\x85' + bytes(4), 3, None),
                                    (b'\xd9\x80' + bytes(4), 2, None), (b'\xc7\x05' + bytes(8), 6, None), (b'\xd9\x05' + bytes(4), 3, None)):
            with self.subTest(code=code.hex()):
                self.assertEqual(proof.access_width(list(md.disasm(code, 0)), offset), width)

    def test_only_unread_zero_bytes_are_left_out(self):
        """A 4-byte constant with fill behind it: the fill may differ, a byte that is read may not, nor bytes that are not zero."""
        for tail, original, width, holds in ((bytes(4), b'AAAAxxxx', 4, [0x1000]), (bytes(4), b'AAAAxxxx', 8, []), (bytes(4), b'AAAAxxxx', None, []),
                                             (b'\0\0\0c', b'AAAAxxxx', 4, []), (bytes(4), b'AAABxxxx', 4, [])):
            data = replace(node('vars', b'AAAA' + tail, flags=0x40000040), values=(0,))
            user = replace(node('user', bytes(4), (g.Fixup(0, 6, 0, 'a', (data.key, 0)),)), flags=0x40)
            out = proof.Findings()
            graph = g.Graph((MemoryImage({0x1000: word(self.B + 0x1040), 0x1040: original}, relocs=(0x1000,)),
                             MemoryImage({0x1100: word(self.B + 0x1140), 0x1140: data.body}, relocs=(0x1100,))),
                            {n.key: replace(n, places=[set(), set()]) for n in (user, data)}, {}, out)
            graph.place(user.key, 0, 0x1000, ('test',)); graph.place(user.key, 1, 0x1100, ('test',))
            alive = graph.finish()
            with mock.patch.object(g.Displaced, 'reached', lambda self: {(data.key, 0): width}), self.subTest(original=original, width=width, tail=tail):
                self.assertNotIn(user.key, alive)
                self.assertEqual(g.Displaced(graph).rows(user.key), [(0, 4, holds)])

    def test_an_unused_variable_is_found_by_its_unique_content(self):
        for old, places in (({0x1200: b'0123456789abcdef'}, [0x1200]), ({}, []),
                            ({0x1200: b'0123456789abcdef', 0x1300: b'0123456789abcdef'}, []), ({0x1200: b'0123456789abcdeX'}, [])):
            data = replace(node('vars', b'AAAA0123456789abcdef', flags=0xc0000040), values=(0, 4))
            user = node('user', bytes(4), (g.Fixup(0, 6, 0, 'a', (data.key, 0)),))
            _, _, placed = self.graph([user, data], {0x1000: word(self.B + 0x1040), 0x1040: b'AAAA', **old},
                                      {0x1100: word(self.B + 0x1140), 0x1140: data.body}, [(user, 0x1000, 0x1100)], (0x1000,), (0x1100,))
            with self.subTest(old=old):
                self.assertEqual(placed.rows(data.key)[1], (4, 16, places))

    def test_a_merged_name_is_found_in_the_object_that_defines_it(self):
        """The map gives g the object of f, which survived. Only an equal body of g's own object may stand for it."""
        def unit(body, *names):
            return SimpleNamespace(symbols=[dict(index=i, name=n, value=0, section=i + 1, **{'class': 2}) for i, n in enumerate(names)],
                                   sections=[dict(flags=0x60501020, size=len(body), name='.text')] * len(names),
                                   section_data=lambda i: body, relocs=lambda i: [])
        entry = lambda symbol: SimpleNamespace(rva=0x1100, symbol=symbol, owner='a.obj')
        same = b'\x33\xc0\xc3\x90'
        for body, found in ((same, True), (b'\x33\xc0\xc3\xcc', False)):
            image = MemoryImage({0x1100: same})
            image.section.Characteristics = 0x60000020
            graph = g.make_graph(image, image, {'a.obj': unit(same, 'e', 'f'), 'b.obj': unit(body, 'g')},
                                 [entry('e'), entry('f'), entry('g')], {}, [], proof.Findings())
            with self.subTest(found=found):
                self.assertEqual(graph.nodes['b.obj', 1].places[1], {0x1100} if found else set())

    def pointers(self, cells, twin=False):
        """The user refers to 'known'; nothing refers to 'p', which holds the address of 'known'. The original has CELLS."""
        known = node('known', b'0123456789abcdef', flags=0xc0000040)
        p = node('p', bytes(4), (g.Fixup(0, 6, 0, 'known', (known.key, 0)),), flags=0xc0000040)
        user = node('user', bytes(4), (g.Fixup(0, 6, 0, 'known', (known.key, 0)),))
        old = {0x1000: word(self.B + 0x1040), 0x1040: known.body}
        old.update({a: word(self.B + v) for a, v in cells.items()})
        new = {0x1100: word(self.B + 0x1140), 0x1140: known.body, 0x1180: word(self.B + 0x1140)}
        q = replace(p, key=('q.obj', 1))
        if twin:
            new[0x1190] = new[0x1180]
        out = proof.Findings()
        graph = g.Graph((MemoryImage(old, relocs=(0x1000, *cells)), MemoryImage(new, relocs=[a for a in new if a != 0x1140])),
                        {n.key: replace(n, places=[set(), set()]) for n in (user, known, p, *([q] if twin else []))}, {}, out)
        for key, side, at in ((user.key, 0, 0x1000), (user.key, 1, 0x1100), (p.key, 1, 0x1180), *([(q.key, 1, 0x1190)] if twin else [])):
            graph.place(key, side, at, ('test anchor',))
        graph.finish()
        placed = g.Displaced(graph)
        return placed.rows(p.key) + (placed.rows(q.key) if twin else [])

    def test_an_unused_pointer_is_found_by_its_target(self):
        self.assertEqual(self.pointers({0x1080: 0x1040}), [(0, 4, [0x1080])])

    def test_an_unused_pointer_needs_the_only_free_word_with_its_target(self):
        for cells in ({}, {0x1080: 0x1044}, {0x1080: 0x1040, 0x1090: 0x1040}):
            with self.subTest(cells=cells):
                self.assertEqual(self.pointers(cells), [(0, 4, [])])

    def test_equal_unused_pointers_need_as_many_words(self):
        cell = 0x1040
        self.assertEqual(self.pointers({0x1080: cell, 0x1090: cell}, twin=True), [(0, 4, [0x1080]), (0, 4, [0x1090])])
        for cells in ({0x1080: cell}, {0x1080: cell, 0x1090: cell, 0x10a0: cell}):
            self.assertEqual(self.pointers(cells, twin=True), [(0, 4, []), (0, 4, [])])

    def test_equal_startup_entries_fill_equal_slots(self):
        """LINK merged two equal initialisers. Their two entries fill two slots; a third slot, or another target, is not explained."""
        def entries(old, new, twin=None):
            f = node('f', b'0123456789abcdef')
            ends = [replace(node(n, bytes(4)), key=(n, 1), symbols=('___xc_' + n,)) for n in 'az']
            f = replace(f, name='.text', flags=0x60001020)
            merged = replace(f, key=('merged.obj', 1), body=twin or f.body)
            items = [replace(node(n, bytes(4), (g.Fixup(0, 6, 0, 'f', (to.key, 0)),)), name='.CRT$XCU') for n, to in (('p', f), ('q', merged))]
            size = 4 * len(new)
            images = [MemoryImage({at + 4: b''.join(word(self.B + v) for v in row), 0x1300: f.body, 0x1400: f.body},
                                  relocs=[at + 4 + 4 * i for i in range(len(row))], code=0x1300) for at, row in ((0x1000, old), (0x1100, new))]
            graph = g.Graph(images, {n.key: replace(n, places=[set(), set()]) for n in (f, merged, *ends, *items)}, {}, proof.Findings())
            for n, a, b in ((f, 0x1300, 0x1300), (ends[0], 0x1000, 0x1100), (ends[1], 0x1004 + size, 0x1104 + size)):
                graph.place(n.key, 0, a, ('test anchor',))
                graph.place(n.key, 1, b, ('test anchor',))
            g.seed_ordered_tables(graph, [('.CRT$XCU', 0x1104, size)])
            alive = graph.finish()
            return sorted(next(iter(graph.nodes[n.key].places[0])) for n in items if n.key in alive)
        self.assertEqual(entries((0x1300, 0x1300), (0x1300, 0x1300)), [0x1004, 0x1008])
        self.assertEqual(entries((0x1300, 0x1300, 0x1300), (0x1300, 0x1300, 0x1300)), [])
        self.assertEqual(entries((0x1300, 0x1300), (0x1300, 0x1300), twin=b'0123456789abcdeX'), [])

    def test_a_completely_merged_library_member_is_read(self):
        """The map gives g the object of f. Only a single unread member that defines g may explain it."""
        import linkcheck
        unit = lambda *names: SimpleNamespace(is_import=False, symbols=[{'name': n, 'class': 2, 'section': 1} for n in names])
        entries = [SimpleNamespace(symbol=n, owner='lib:a.obj') for n in 'fg']
        for members, expected in (((('lib:b.obj', 'g'),), ['lib:b.obj']), ((('lib:b.obj', 'h'),), []),
                                  ((('lib:b.obj', 'g'), ('lib:c.obj', 'g')), []), ((('lib:b.obj', 'f'),), [])):
            with mock.patch.object(linkcheck, 'archive_members', lambda path: [(o, n.encode()) for o, n in members]), \
                    mock.patch.object(linkcheck.coff, 'CoffObj', lambda data: unit(data.decode())), self.subTest(members=members):
                self.assertEqual(sorted(linkcheck.merged_members([Path('x.lib')], entries, {'lib:a.obj': unit('f')})), expected)

    def test_only_zero_bytes_may_follow_the_relocation_table(self):
        table = struct.pack('<IIHH', 0x1000, 12, 0x3004, 0)
        for tail, sites, expected in ((bytes(8), {0x1004}, [(0x2000, 12), (0x200c, 8)]), (b'\0\0\1' + bytes(5), {0x1004}, [(0x2000, 12)]),
                                      (bytes(8), {0x1008}, [])):
            body = table + tail
            section = SimpleNamespace(Name=b'.reloc', VirtualAddress=0x2000, Misc_VirtualSize=len(body), SizeOfRawData=len(body))
            header = SimpleNamespace(DATA_DIRECTORY=[None] * 5 + [SimpleNamespace(VirtualAddress=0x2000, Size=12)])
            image = SimpleNamespace(pe=SimpleNamespace(DIRECTORY_ENTRY_BASERELOC=True, sections=[section], OPTIONAL_HEADER=header),
                                    relocs={0x1004}, sec_bytes=lambda s: body, get=lambda a, n: body[a-0x2000:a-0x2000+n])
            claims = []
            proof.graph_relocations(image, sites, claims, proof.Findings(), 0)
            with self.subTest(tail=tail, sites=sites):
                self.assertEqual([c[:2] for c in claims], expected)

    def test_a_code_page_does_not_decide_about_the_payload(self):
        for payload, page, proven, findings in ((b'same', 1252, 1, ['VALUE']), (b'same', 0, 1, []), (b'diff', 0, 0, ['VALUE']),
                                                (b'diff', 1252, 0, ['VALUE', 'VALUE'])):
            out, pairs, claims = proof.Findings(), [], [[], []]
            proof.compare_resources({(1, 2, 3): (0x1000, payload, page, 0)}, {(1, 2, 3): (0x1100, b'same', 0, 0)}, pairs, claims, out)
            with self.subTest(payload=payload, page=page):
                self.assertEqual((len(pairs), [f['kind'] for f in out.items]), (proven, findings))

    def test_one_writable_variable_has_one_original(self):
        self.assertEqual(self.split(third=0x1080)[2][2].rows(('user.obj', 1)), [(0, 12, [])])
        self.assertEqual(self.split(third=0x1080, writable=False)[2][2].rows(('user.obj', 1)), [(0, 12, [0x1000])])

    def test_copies_of_a_merged_function(self):
        """One linked function stands for two original copies. Each copy must match by itself, with its own references."""
        f = replace(node('f', b'\xc3\x90\x90\x90'), flags=0x1040)
        user = node('user', bytes(8), (g.Fixup(0, 6, 0, 'f', (f.key, 0)), g.Fixup(4, 6, 0, 'f', (f.key, 0))))
        for second, holds in ((b'\xc3\x90\x90\x90', [0x1000]), (b'\xc3\x90\x90\xcc', [])):
            graph, alive, placed = self.graph(
                [user, f], {0x1000: word(self.B + 0x1040) + word(self.B + 0x1060), 0x1040: f.body, 0x1060: second},
                {0x1100: word(self.B + 0x1140) * 2, 0x1140: f.body}, [(user, 0x1000, 0x1100)], (0x1000, 0x1004), (0x1100, 0x1104))
            self.assertNotIn(user.key, alive)
            self.assertEqual(placed.rows(user.key), [(0, 8, holds)])

    def test_reference_into_the_middle_of_another_part(self):
        """The original address of a table entry has to fit the entry the linked image uses."""
        key = ('vars.obj', 1)
        data = replace(node('vars', b'AAAABBBB', flags=0xc0000040), values=(0, 4))
        user = node('user', bytes(8), (g.Fixup(0, 6, 0, 'a', (key, 0)), g.Fixup(4, 6, 4, 'a', (key, 0))))       # b through a + 4
        _, _, placed = self.graph([user, data], {0x1000: word(self.B + 0x1040) + word(self.B + 0x1060), 0x1040: b'AAAA', 0x105c: b'AAAABBBB'},
                                  {0x1100: word(self.B + 0x1140) + word(self.B + 0x1144), 0x1140: b'AAAABBBB'},
                                  [(user, 0x1000, 0x1100)], (0x1000, 0x1004), (0x1100, 0x1104))
        self.assertEqual(placed.rows(user.key), [(0, 8, [])])


class LayoutTests(unittest.TestCase):
    def setUp(self):
        self.rows = [g.Contribution((name, 1), size, align) for name, size, align in
                     [('a.obj', 10, 4), ('empty.obj', 0, 16), ('hidden.obj', 3, 1), ('b.obj', 4, 4)]]
        self.known = {self.rows[0].key: {0x1000}, self.rows[-1].key: {0x1014}}

    def replay(self, rows):
        return g.replay(0x1000, 0x1018, rows, self.known)

    def test_alignment_and_unnamed_payload(self):
        rows, error = self.replay(self.rows)
        self.assertIsNone(error)
        self.assertEqual([(lo, at) for lo, at, _ in rows],
                         [(0x1000, 0x1000), (0x100a, 0x1010), (0x1010, 0x1010), (0x1013, 0x1014)])

    def test_bad_layouts(self):
        a, empty, hidden, b = self.rows
        for rows in ([replace(a, size=17), empty, hidden, b],
                     [a, replace(empty, alignment=4), hidden, b],
                     [b, empty, hidden, a], [a, hidden, b]):
            with self.subTest(rows=rows):
                placed, error = self.replay(rows)
                self.assertIsNone(placed)
                self.assertTrue(error)

    def test_changed_gap_bytes(self):
        payloads = [b'abcdefghij', b'', b'XYZ', b'1234']
        units = {row.key[0]: SimpleNamespace(section_data=lambda _, b=body: b, sections=[
            dict(name='.data', nreloc=0, flags=0x40, ptr=1)]) for row, body in zip(self.rows, payloads)}
        placed, _ = self.replay(self.rows)
        for at, value in ((None, b''), (0x100c, b'!'), (0x1011, b'!')):
            with self.subTest(at=at):
                data = dict(zip((0x1000, 0x100a, 0x1010, 0x1014), payloads))
                if at is not None:
                    data[at] = value
                out = proof.Findings()
                claims = [(0x1000, 10, 'initialised data', 'a.obj', (), 'proven'),
                          (0x1014, 4, 'initialised data', 'b.obj', (), 'proven')]
                proof.replay_claims(MemoryImage(data), placed, units, claims, out, 'original')
                self.assertEqual([row[-1] for row in claims[2:]],
                                 ['different' if at == 0x100c else 'derived',
                                  'different' if at == 0x1011 else 'proven', 'derived'])
                self.assertEqual([f['rva'] for f in out.items], [] if at is None else [at])


class RichTests(unittest.TestCase):
    def image(self, build=7303, unmarked=10, bad_key=False):
        # VC5 sums rol(product/build, count), starting at the stub length.
        key = 0x80 + 2 * (0x20000 | build) + int(bad_key)
        words = [0x536e6144, 0, 0, 0, 0, unmarked, 0x20000 | build, 1]
        region = b''.join(word(w ^ key) for w in words) + b'Rich' + word(key)
        region += bytes(8 * (1 + (key >> 5) % 3))
        end = 0x80 + len(region)
        data = bytes(0x3c) + word(end) + bytes(0x40) + region + b'PE\0\0'
        return SimpleNamespace(data=data, pe=SimpleNamespace(DOS_HEADER=SimpleNamespace(e_lfanew=end)),
                               hdr={'MajorLinkerVersion': 5, 'MinorLinkerVersion': 10, 'SizeOfHeaders': 512}.get)

    def test_equal_record(self):
        out, claims = proof.Findings(), [[], []]
        records = proof.checked_rich(self.image(), self.image(), claims, out)
        self.assertEqual(records['original']['unmarked_objects'], 10)
        self.assertTrue(records['original']['valid'])
        self.assertEqual(claims[0][-1][-1], 'derived')
        self.assertFalse(out.items)

    def test_changed_entries_regenerate(self):
        out, claims = proof.Findings(), [[], []]
        records = proof.checked_rich(self.image(7287, 11), self.image(), claims, out)
        self.assertTrue(all(r['valid'] for r in records.values()))
        self.assertEqual([f['tool'] for f in out.items if f['kind'] == 'RICH'], [0, 2])
        self.assertEqual(out.items[1]['original'][0]['build'], 7287)
        self.assertEqual(out.items[1]['linked'][0]['build'], 7303)
        self.assertTrue(all(rows[-1][-1] == 'different' for rows in claims))

    def test_wrong_checksum(self):
        out, claims = proof.Findings(), [[], []]
        records = proof.checked_rich(self.image(bad_key=True), self.image(), claims, out)
        self.assertFalse(records['original']['valid'])
        self.assertEqual(out.items[0]['kind'], 'RICH')
        self.assertTrue(all(rows[-1][-1] == 'unexplained' for rows in claims))


@unittest.skipUnless('--ima' in sys.argv, 'enable private linked-image controls with --ima')
class ImaTests(unittest.TestCase):
    def test_mutated_literal_and_removed_site(self):
        _, image, _, _=proof.paths_for('ima.dll')
        report=proof.REPORTS/'ima.dll.json'
        import json
        baseline=json.loads(report.read_bytes())
        witness=next(n for n in baseline['graph']['nodes'] if n['state']=='proven' and n['linked'] and
                     n['section']=='.text' and n['size']>20 and n['edges'])
        rva=witness['linked'][0]
        _, _, mapfile, folder=proof.paths_for('ima.dll')
        original=Image(image)
        entries,_=proof.linkcheck.linker_map(mapfile.read_text(encoding='latin1'),original)
        objects=proof.linkcheck.read_objects(folder,proof.libraries_for('ima.dll',folder),entries)
        graph=g.make_graph(original,original,objects,entries,{},[],proof.Findings())
        node_=graph.nodes[witness['object'],witness['index']]
        cover={p for f in node_.fixups for p in range(f.offset,f.offset+4)}
        delta=next(p for p in range(node_.size) if p not in cover)
        self.assertIsNone(g.local_result(original,node_,rva)[0])
        scratch=proof.ROOT/'.trial'
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch,prefix='imagegraph-') as temp:
            path=Path(temp)/'ima.dll'
            shutil.copyfile(image,path)
            data=bytearray(path.read_bytes())
            data[original.pe.get_offset_from_rva(rva+delta)]^=1
            path.write_bytes(data)
            self.assertEqual(g.local_result(Image(path),node_,rva)[0],'VALUE')
            with_fixup=next(n for n in graph.nodes.values() if len(n.places[1])==1 and
                            any(f.kind==6 and f.absolute is None for f in n.fixups) and
                            g.local_result(original,n,next(iter(n.places[1])))[0] is None)
            start=next(iter(with_fixup.places[1]))
            site=start+next(f.offset for f in with_fixup.fixups if f.kind==6 and f.absolute is None)
            data=bytearray(original.data)
            for block in original.pe.DIRECTORY_ENTRY_BASERELOC:
                for i,entry in enumerate(block.entries):
                    if entry.rva==site and entry.type==3:
                        at=block.struct.get_file_offset()+8+2*i
                        struct.pack_into('<H',data,at,site&0xfff)
            path.write_bytes(data)
            self.assertEqual(g.local_result(Image(path),with_fixup,start)[0],'TARGET')
            entry=original.pe.DIRECTORY_ENTRY_IMPORT[0].imports[0]
            descriptor=original.pe.DIRECTORY_ENTRY_IMPORT[0].struct
            ilt=descriptor.OriginalFirstThunk or descriptor.FirstThunk
            record,=struct.unpack('<I',original.get(ilt,4))
            self.assertTrue(entry.name and record<0x80000000)
            data=bytearray(original.data)
            at=original.pe.get_offset_from_rva(record)+2
            data[at]=ord('Z') if data[at]!=ord('Z') else ord('Y')
            path.write_bytes(data)
            out=proof.Findings()
            proof.compare_imports(original,Image(path),out)
            self.assertIn('TARGET',{f['kind'] for f in out.items})


if __name__=='__main__':
    if '--ima' in sys.argv:
        sys.argv.remove('--ima')
    unittest.main()
