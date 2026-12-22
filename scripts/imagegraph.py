"""Build and check a bidirectional relation between COFF contributions in two PE images."""
from bisect import bisect_right
from collections import Counter, defaultdict, deque
from dataclasses import dataclass, field
import struct

from linkcheck import literals, target
from objmatch import find_all

KINDS = {6, 7, 20}
MEM = 0x20 | 0x40 | 0x80


@dataclass(frozen=True)
class Fixup:
    offset: int
    kind: int
    addend: int
    symbol: str
    local: tuple | None = None
    absolute: int | None = None
    external: bool = False


@dataclass
class Node:
    key: tuple
    name: str
    size: int
    flags: int
    body: bytes
    symbols: tuple
    fixups: tuple = ()
    places: list = field(default_factory=lambda: [set(), set()])
    source: str = ''
    synthetic: str = ''

    @property
    def scope(self):
        return 'code' if self.flags & 0x20 else 'data'

    @property
    def alignment(self):
        return 1 << max(0, ((self.flags >> 20) & 15) - 1)

    @property
    def zero_fill(self):
        return self.flags & 0x80 and not self.body

    def info(self):
        return dict(object=self.key[0], section=self.name, index=self.key[1],
                    source=self.source, symbols=self.symbols, size=self.size)


def decode(image, body, start, f):
    return target(image, body, start, f.offset, f.kind)


def sector(image, rva, size):
    s = image.pe.get_section_by_rva(rva)
    if s is None or rva + size > s.VirtualAddress + (s.Misc_VirtualSize or s.SizeOfRawData):
        return None
    return s


def packet(image, node, rva):
    s = sector(image, rva, node.size)
    if not s or bool(s.Characteristics & 0x20) != bool(node.flags & 0x20):
        return None
    offset = rva - s.VirtualAddress
    backed = max(0, min(node.size, s.SizeOfRawData - offset))
    body = image.get(rva, backed) if backed else b''
    if len(body) != backed or (backed != node.size and not node.zero_fill):
        return None
    return body + bytes(node.size - backed)


def mask_for(node):
    return [(f.offset, f.symbol, f.kind) for f in node.fixups]


def local_result(image, node, rva):
    buf = packet(image, node, rva)
    if buf is None:
        return 'EXTENT', 'outside a compatible PE section', None
    if node.synthetic == 'IAT':
        return None, None, buf
    try:
        fixups = mask_for(node)
        expected = bytes(node.size) if node.zero_fill else node.body
        a, b = literals(expected, fixups), literals(buf, fixups)
    except ValueError as err:
        return 'TARGET', str(err), None
    if a != b:
        offset = next(i for i, (x, y) in enumerate(zip(a, b)) if x != y)
        return 'VALUE', dict(offset=offset, coff=a[offset:offset+8].hex(), file=b[offset:offset+8].hex()), None
    if getattr(image.pe, 'DIRECTORY_ENTRY_BASERELOC', None):
        expected_sites = {rva + f.offset for f in node.fixups if f.kind == 6 and f.absolute is None}
        actual = set(image.relocations(rva - 3, rva + node.size))
        if expected_sites != actual:
            return 'TARGET', dict(missing_relocations=sorted(expected_sites - actual),
                                  extra_relocations=sorted(actual - expected_sites)), None
    for f in node.fixups:
        if f.absolute is not None:
            word, = struct.unpack_from('<I', buf, f.offset)
            if f.kind not in (6, 7) or word != (f.absolute + f.addend) & 0xffffffff:
                return 'TARGET', dict(absolute=f.symbol, offset=f.offset, value=word), None
    return None, None, buf


def unique_literal(image, node, cache):
    # A unique diagnostic literal match proposes a location. A paired node
    # still needs the entire fixup graph, the overlap check and local equality.
    if node.size < 12 or not node.body or node.synthetic:
        return None
    try:
        mask = bytearray(b'\x01' * node.size)
        literals(node.body, mask_for(node))
        for f in node.fixups:
            mask[f.offset:f.offset+4] = bytes(4)
    except ValueError:
        return None
    hits = []
    for rva, blob, flags in cache:
        if bool(node.flags & 0x20) != bool(flags & 0x20):
            continue
        if not node.flags & 0x20 and bool(node.flags & 0x80000000) != bool(flags & 0x80000000):
            continue
        candidates = find_all(blob, node.body, mask, limit=3)
        if len(candidates) >= 3:
            return None
        for p in candidates:
            if local_result(image, node, rva + p)[0] is None:
                hits.append(rva + p)
                if len(hits) > 1:
                    return None
    return hits[0] if hits else None


class Graph:
    def __init__(self, images, nodes, globals_, out):
        self.images = images
        self.nodes = nodes
        self.globals = globals_
        self.public_symbols = set()
        self.out = out
        self.claims = defaultdict(list)
        self.edges = defaultdict(list)
        self.bad = set()
        self.pending = deque()
        self.processed = set()
        self.local = set()
        self.folded = []
        self.blocked_by = {}
        self.bounded = set()
        self.bias_window = None

    def place(self, key, side, base, witness):
        node = self.nodes[key]
        if base not in node.places[side]:
            node.places[side].add(base)
            self.pending.append(key)
        if witness not in self.claims[key, side, base]:
            self.claims[key, side, base].append(witness)

    def complain(self, kind, key, **details):
        self.bad.add(key)
        node = self.nodes[key]
        self.out.add(kind, node.scope, **node.info(), **details)

    def check(self, key):
        node = self.nodes[key]
        if any(len(side) != 1 for side in node.places):
            return
        a, b = (next(iter(side)) for side in node.places)
        if (key, a, b) in self.processed:
            return
        self.processed.add((key, a, b))
        self.edges[key].clear()
        results = [local_result(img, node, start) for img, start in zip(self.images, (a, b))]
        for side, (kind, problem, _) in enumerate(results):
            if kind:
                self.complain(kind, key, side=('original', 'linked')[side], original=a, linked=b, problem=problem)
        if any(row[0] for row in results):
            return
        self.local.add(key)
        if node.synthetic == 'IAT':
            return
        for f in node.fixups:
            if f.absolute is not None:
                continue
            x, y = [decode(img, row[2], start, f)
                    for img, row, start in zip(self.images, results, (a, b))]
            linked_symbol = (y - f.addend) & 0xffffffff
            candidates = ([f.local] if f.local and not f.external else
                          self.globals.get((f.symbol, linked_symbol), ()))
            if not candidates and f.local and f.external:
                # The linker can redirect an external definition to the
                # selected COMDAT. A private or unlisted external section may
                # still be located by its own reference.
                if f.symbol not in self.public_symbols:
                    candidates = [f.local]
            if not candidates and f.symbol.startswith('??_E'):
                candidates = self.globals.get(('??_G' + f.symbol[4:], linked_symbol), ())
            # The map nominates a contribution. A link-folded alias contributes
            # the same slot, so keep all matching owners as equality obligations.
            candidates = list(dict.fromkeys(c for c in candidates if c[0] in self.nodes))
            if not candidates:
                self.complain('TARGET', key, original=a, linked=b, offset=f.offset, symbol=f.symbol,
                              original_target=x, linked_target=y, addend=f.addend,
                              problem='COFF destination absent from the selected inputs')
                continue
            for other, offset in candidates:
                u, v = ((coord - f.addend - offset) & 0xffffffff for coord in (x, y))
                dst = self.nodes[other]
                displacement = offset + f.addend
                if not 0 <= displacement <= dst.size:
                    bias = self.bias_window(node, f) if self.bias_window and node.scope == 'code' else None
                    if bias is None or not 0 <= offset + bias[0] < offset + bias[1] <= dst.size:
                        self.complain('TARGET',key,original=a,linked=b,offset=f.offset,symbol=f.symbol,
                                      original_target=x,linked_target=y,addend=f.addend,
                                      problem='address displacement outside contribution without a bounded access')
                self.place(other, 0, u, (key, f.offset))
                self.place(other, 1, v, (key, f.offset))
                self.edges[key].append((f.offset, f.kind, f.addend, other, offset, u, v, f.symbol))

    def drain(self):
        while self.pending:
            self.check(self.pending.popleft())

    def finish(self):
        self.drain()
        incoming = defaultdict(list)
        for user, edges in self.edges.items():
            for edge in edges:
                incoming[edge[3]].append(((user, edge[0]), edge))
        for key, node in self.nodes.items():
            for side, places in enumerate(node.places):
                if len(places) > 1:
                    observations = [(p, self.claims[key, side, p]) for p in sorted(places)]
                    self.complain('SHIFTED' if side == 0 and node.scope == 'data' and len(node.symbols) > 1
                                  else 'MERGED' if side == 0 else 'TARGET', key, side=side,
                                  places=observations, problem='one contribution has competing placements',
                                  references=[dict(**self.nodes[user].info(), site=at,
                                                   target_original=u+off, target_linked=v+off,
                                                   symbol=name, addend=add)
                                              for (user, at), (_, _, add, dst, off, u, v, name) in
                                              incoming[key]])
        # Overlap is evaluated as a relation on both sides. A fold requires the
        # exact same interval on both sides and an equal local fixup recipe.
        groups = [defaultdict(list), defaultdict(list)]
        for key in sorted(self.local, key=str):
            node = self.nodes[key]
            if any(len(p) != 1 for p in node.places):
                continue
            for side in (0, 1):
                groups[side][next(iter(node.places[side]))].append(key)
        for side, group in enumerate(groups):
            active = []
            for start, keys in sorted(group.items()):
                active = [(p, k) for p, k in active if p + self.nodes[k].size > start]
                for key in keys:
                    n = self.nodes[key]
                    for p, other in active:
                        m = self.nodes[other]
                        recipes = [tuple((e[0], e[1], e[2], e[5] + e[4], e[6] + e[4])
                                         for e in self.edges[k]) for k in (key, other)]
                        if (p == start and n.size == m.size and n.places == m.places and
                                recipes[0] == recipes[1] and
                                ((n.flags & m.flags & 0x1000) or n.synthetic == m.synthetic == 'IAT')):
                            continue
                        category = 'SPLIT' if side == 0 and p == start else 'MERGED' if p == start else 'EXTENT'
                        self.complain(category, key, side=side, rva=start, other=m.info(), other_rva=p,
                                      problem='contribution intervals overlap')
                        self.bad.add(other)
                    active.append((start, key))
        for start, keys in sorted(groups[1].items()):
            peers = [k for k in keys if k not in self.bad]
            if len(peers) > 1:
                self.folded.append(dict(original=next(iter(self.nodes[peers[0]].places[0])), linked=start,
                                        members=[self.nodes[k].info() for k in sorted(peers,key=str)]))
        # Greatest fixed point by reverse reachability. A fully checked cycle
        # survives. A cycle with one failed edge or node fails as a unit.
        alive = self.local - self.bad
        reverse = defaultdict(set)
        for key in alive:
            for _, _, _, other, _, _, _, _ in self.edges[key]:
                reverse[other].add(key)
        queue = deque(sorted(set(reverse) - alive, key=str))
        while queue:
            failed = queue.popleft()
            for user in sorted(reverse[failed], key=str):
                if user in alive:
                    alive.remove(user)
                    self.blocked_by[user] = self.blocked_by.get(failed, failed)
                    queue.append(user)
        starts = [defaultdict(set),defaultdict(set)]
        for key in alive:
            for side,p in enumerate(self.nodes[key].places):
                starts[side][next(iter(p))].add(key)
        for key in alive:
            node=self.nodes[key]
            if node.zero_fill:
                ends=[next(iter(p))+node.size for p in node.places]
                if starts[0][ends[0]] & starts[1][ends[1]]:
                    self.bounded.add(key)
        return alive

def make_graph(old, new, objects, entries, sources, endpoints, out):
    nodes, globals_ = {}, defaultdict(list)
    publics = defaultdict(list)
    for e in entries:
        publics[e.symbol].append(e)
    for owner, unit in objects.items():
        by_idx = {s['index']: s for s in unit.symbols}
        section_symbols = defaultdict(list)
        for sym in unit.symbols:
            if sym['section'] > 0 and sym['class'] in (2, 3):
                section_symbols[sym['section']].append(sym)
        for sec, section in enumerate(unit.sections, 1):
            flags, size, name = (section[k] for k in ('flags', 'size', 'name'))
            if not size or not flags & MEM or name.startswith(('.debug', '.idata', '.drectve')):
                continue
            syms = section_symbols[sec]
            key = owner, sec
            body = unit.section_data(sec - 1)
            fs = []
            for off, index, kind in unit.relocs(sec - 1):
                sym = by_idx[index]
                addend = struct.unpack_from('<i', body, off)[0] if 0 <= off <= len(body)-4 else 0
                absval = sym['value'] if sym['section'] == -1 or sym['name'] == '__except_list' else None
                local = ((owner, sym['section']), sym['value']) if sym['section'] > 0 else None
                fs.append(Fixup(off, kind, addend, sym['name'], local, absval, sym['class'] == 2))
            node = Node(key, name, size, flags, body, tuple(s['name'] for s in syms if s['name'] != name),
                        tuple(sorted(fs, key=lambda f: f.offset)), source=sources.get(owner.rsplit(':', 1)[-1], owner))
            nodes[key] = node
            for sym in syms:
                for e in publics[sym['name']]:
                    if e.owner == owner and sym['value'] < size:
                        node.places[1].add(e.rva - sym['value'])
                        globals_[sym['name'], e.rva].append((key, sym['value']))
    for owner, unit in objects.items():
        for sym in unit.symbols:
            if not (sym['section'] == 0 and sym['class'] == 2 and sym['value']):
                continue
            for e in publics[sym['name']]:
                key = e.owner, 'common:' + sym['name']
                if globals_.get((sym['name'], e.rva)) and key not in nodes:
                    continue
                node = nodes.setdefault(key, Node(key, '.bss', sym['value'], 0x80, b'', (sym['name'],),
                                                   source=sources.get(e.owner, e.owner)))
                node.size = max(node.size, sym['value'])
                node.places[1].add(e.rva)
                if (key, 0) not in globals_[sym['name'], e.rva]:
                    globals_[sym['name'], e.rva].append((key, 0))
    graph = Graph((old, new), nodes, globals_, out)
    graph.public_symbols = set(publics)
    starts = defaultdict(set)
    for (symbol, rva), locations in globals_.items():
        for key, offset in locations:
            starts[key[0],rva].add((key,offset))
    for e in entries:
        nearest = starts.get((e.owner,e.rva),set())
        if not globals_.get((e.symbol,e.rva)) and len(nearest)==1:
            globals_[e.symbol,e.rva].extend(nearest)
    for a, b, name in endpoints:
        key = 'PE', 'IAT:' + name
        nodes[key] = Node(key, 'IAT', 4, 0x40, b'', (name,), synthetic='IAT')
        graph.place(key, 0, a, ('import identity',))
        graph.place(key, 1, b, ('import identity',))
        for e in entries:
            if e.rva == b and e.symbol.startswith('__imp_'):
                globals_[e.symbol, b].append((key, 0))
    for k, node in nodes.items():
        if node.places[1]:
            graph.pending.append(k)
    return graph


def add_thunk(graph, pair):
    old, new = graph.images
    key = pair.owner, 'thunk:' + pair.symbols[0]
    target_rva, = struct.unpack_from('<I', new.get(pair.new + 2, 4))
    dst = ('PE', 'IAT:' + pair.symbols[1])
    if dst not in graph.nodes:
        return
    graph.nodes[key] = Node(key, 'import thunk', 6, 0x20, b'\xff\x25' + bytes(4), pair.symbols,
                            (Fixup(2, 6, 0, pair.symbols[1], (dst, 0)),))
    graph.globals[pair.symbols[0], pair.new].append((key, 0))
    graph.place(key, 0, pair.old, ('import thunk',))
    graph.place(key, 1, pair.new, ('import thunk',))


def seed(graph, anchors):
    for a, b, label in anchors:
        for key, off in graph.globals.get((label, b), ()):
            graph.place(key, 0, a - off, ('anchor', label))
    # Local procedure symbols can bypass the map under ICF or Intel funclets.
    owners = defaultdict(list)
    for key, n in graph.nodes.items():
        for sym in n.symbols:
            owners[sym].append(key)
    for a, b, label in anchors:
        for k in owners[label]:
            node = graph.nodes[k]
            if b in node.places[1]:
                graph.place(k, 0, a, ('anchor', label))
    graph.drain()


def seed_ordered_tables(graph, groups):
    """Place CRT contributions inside independently reached a/z table sentinels."""
    for kind in ('c','i','p','t'):
        start, stop = ('___x'+kind+'_'+letter for letter in ('a','z'))
        bounds = [[n for n in graph.nodes.values() if name in n.symbols and
                   all(len(p)==1 for p in n.places)] for name in (start,stop)]
        if any(len(x)!=1 for x in bounds):
            continue
        begin,end = (x[0] for x in bounds)
        a,b = (next(iter(p)) for p in begin.places)
        ae,be = (next(iter(p)) for p in end.places)
        if ae-a != be-b or not 0 <= be-b < 65536:
            graph.out.add('EXTENT','data',table=start,original=[a,ae],linked=[b,be])
            continue
        for name,base,size in groups:
            if not name.startswith('.CRT$X'+kind.upper()) or not b < base < be:
                continue
            for key,node in graph.nodes.items():
                if node.name!=name or node.places[1] or node.size>size or not node.fixups:
                    continue
                hits=[]
                for v in range(base,base+size-node.size+1,4):
                    err,_,buf=local_result(graph.images[1],node,v)
                    if err:
                        continue
                    for f in node.fixups:
                        y=decode(graph.images[1],buf,v,f)
                        target=(y-f.addend)&0xffffffff
                        opts=([f.local] if f.local and not f.external else graph.globals.get((f.symbol,target),()))
                        if not any(d in graph.nodes and target-off in graph.nodes[d].places[1] for d,off in opts):
                            break
                    else:
                        hits.append(v)
                if len(hits)==1:
                    v=hits[0]
                    graph.place(key,1,v,('ordered CRT contribution',name))
                    graph.place(key,0,a+v-b,('ordered CRT contribution',name))
    graph.drain()


def seed_unique(graph):
    old, new = graph.images
    images = [[(s.VirtualAddress, img.sec_bytes(s)[:s.Misc_VirtualSize or s.SizeOfRawData], s.Characteristics)
               for s in img.pe.sections if s.Name.startswith((b'.text', b'.data', b'.rdata', b'CONST'))]
              for img in graph.images]
    for key, node in graph.nodes.items():
        if not node.places[1] and node.scope == 'code' and not any(
                sym in graph.public_symbols for sym in node.symbols):
            b = unique_literal(new, node, images[1])
            if b is not None:
                graph.place(key, 1, b, ('unique selected code literal',))
        if node.places[1] and not node.places[0]:
            a = unique_literal(old, node, images[0])
            if a is not None:
                graph.place(key, 0, a, ('unique native literal',))
    graph.drain()


def state(graph, alive, key):
    node = graph.nodes[key]
    if key in graph.bad:
        return 'different'
    if key not in alive:
        return 'unexplained'
    if node.zero_fill:
        a = next(iter(node.places[0]))
        witnessed = [x for x in graph.claims[key, 0, a] if len(x) == 2 and isinstance(x[0], tuple)
                     and x[0] in alive]
        if len(witnessed) == 1 and key not in graph.bounded:
            return 'one_reference'
    return 'proven'

def archive_candidates(paths, analyses):
    """Diagnostic attribution of unowned executable ranges to masked archive members."""
    import coff
    from hashlib import sha256

    # Index just the unexplained executable bytes. Reuse a single index for
    # every archive version instead of searching every image for every member.
    index = defaultdict(list)
    for name, image, report in analyses:
        for row in report.get('ranges', {}).get('original', ()):
            if (row['status'] != 'unexplained' or row['domain'] != 'file' or
                    row['rva'] is None or row['owner']):
                continue
            section = image.sections.get(row['section'])
            if section is None or not section.Characteristics & 0x20:
                continue
            blob = image.data[row['start']:row['end']]
            for off in range(max(0,len(blob)-11)):
                index[blob[off:off+12]].append((name,row['rva'],blob,off,image))
    catalog, errors = defaultdict(list), []
    signatures = {}
    for path in paths:
        try:
            members = coff.read_archive(path.read_bytes())
        except (OSError,ValueError,UnicodeError) as err:
            errors.append((str(path),str(err)))
            continue
        for member,data in members:
            if len(data) < 20 or data[:2] != b'\x4c\x01':
                continue
            identity = sha256(data).digest()
            if identity not in signatures:
                results = []
                _,count,_,_,_,opt,_ = struct.unpack_from('<HHIIIHH',data)
                for sec in range(count):
                    hdr = 20 + opt + sec*40
                    if hdr+40 > len(data):
                        break
                    size,ptr,rel,_,nrel,_,flags = struct.unpack_from('<IIIIHHI',data,hdr+16)
                    if not flags & 0x20 or size<12 or ptr+size>len(data) or rel+nrel*10>len(data):
                        continue
                    body = data[ptr:ptr+size]
                    fixups = sorted(struct.unpack_from('<IIH',data,rel+k*10) for k in range(nrel))
                    if any(kind not in KINDS or off>size-4 for off,_,kind in fixups):
                        continue
                    prev=0
                    runs=[]
                    for off,_,_ in fixups:
                        if prev>off:
                            break
                        runs.append((off-prev,prev))
                        prev=off+4
                    else:
                        runs.append((size-prev,prev))
                        length,start=max(runs)
                        if length<12:
                            continue
                        for name,rva,blob,at,img in index.get(body[start:start+12],()):
                            pos=at-start
                            if pos<0 or pos+size>len(blob):
                                continue
                            va=rva+pos
                            relative_sites={off for off,_,kind in fixups if kind==6}
                            if img.relocs and set(img.relocations(va,va+size)) != {va+x for x in relative_sites}:
                                continue
                            if all(blob[pos+offset:pos+offset+n]==body[offset:offset+n] for n,offset in runs):
                                results.append((name,va,size,sec+1))
                signatures[identity]=results
            for name,rva,size,sec in signatures[identity]:
                catalog[name].append(dict(rva=rva,size=size,section=sec,archive=str(path),member=member))
    return dict(catalog), errors
