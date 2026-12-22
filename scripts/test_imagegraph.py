"""Private controls for the COFF contribution graph and the PE witnesses."""
from dataclasses import replace
from pathlib import Path
import shutil
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest

import imagegraph as g
import imageproof as proof
from pecompare import Image


def word(value):
    return struct.pack('<I', value)


class MemoryImage:
    base = 0x10000000

    def __init__(self, packets, *, relocs=(), limit=0x2000, raw=None):
        data = bytearray(limit-0x1000)
        for rva, body in packets.items():
            pos = rva - 0x1000
            data[pos:pos+len(body)] = body
        self.data = bytes(data)
        self.relocs = set(relocs)
        self.section = SimpleNamespace(VirtualAddress=0x1000, SizeOfRawData=len(data) if raw is None else raw,
                                       Misc_VirtualSize=len(data), Characteristics=0xc0000040)
        self.pe = SimpleNamespace(get_section_by_rva=lambda r: self.section if 0x1000 <= r < limit else None,
                                  DIRECTORY_ENTRY_BASERELOC=bool(relocs))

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
