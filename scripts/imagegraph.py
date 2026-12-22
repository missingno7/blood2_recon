"""Build and check a bidirectional relation between COFF contributions in two PE images."""
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict, deque
from dataclasses import dataclass, field
from itertools import accumulate
import struct

from linkcheck import literals, target
from objmatch import find_all

KINDS = {6, 7, 20}
MEM = 0x20 | 0x40 | 0x80


@dataclass(frozen=True)
class Contribution:
    key: tuple
    size: int
    alignment: int


def replay(start, end, rows, known):
    """Lay out one map group. An address or extent disagreement invalidates the run."""
    cursor, placed = start, []
    for row in rows:
        at = (cursor + row.alignment - 1) & -row.alignment
        expected = known.get(row.key)
        if expected and expected != {at}:
            return None, dict(object=row.key[0], index=row.key[1], replayed=at, known=sorted(expected))
        placed.append((cursor, at, row))
        cursor = at + row.size
    if cursor != end:
        return None, dict(replayed_end=cursor, known_end=end)
    if missing := known.keys() - {row.key for row in rows}:
        return None, dict(missing=sorted(missing))
    return placed, None


def contribution_groups(inputs, entries, discarded):
    """Keep COFF section order inside each map group and input order across objects."""
    public = defaultdict(set)
    for e in entries:
        public[e.symbol].add(e.owner)
    groups = defaultdict(list)
    for owner, unit in inputs.items():
        symbols, parents, names = defaultdict(set), {}, defaultdict(set)
        symptr, = struct.unpack_from('<I', unit.data, 8)
        for sym in unit.symbols:
            i, name = sym['section'], sym['name']
            if i <= 0 or sym['class'] not in (2, 3):
                continue
            section = unit.sections[i - 1]
            if sym['class'] == 3 and name == section['name'] and sym['naux']:
                aux = symptr + 18 * (sym['index'] + 1)
                if unit.data[aux + 14] == 5:    # IMAGE_COMDAT_SELECT_ASSOCIATIVE
                    parents[i], = struct.unpack_from('<H', unit.data, aux + 12)
            elif name != section['name']:
                names[i].add(name)
                if sym['class'] == 2:
                    symbols[i].add(name)
        rejected = set()
        for i, section in enumerate(unit.sections, 1):
            if section['flags'] & 0x1000 and (
                    names[i] & discarded.get(owner, set()) or
                    symbols[i] and all(public[n] and owner not in public[n] for n in symbols[i])):
                rejected.add(i)
        for i, section in enumerate(unit.sections, 1):
            flags = section['flags']
            parent, seen = i, set()
            while parent in parents and parent not in rejected and parent not in seen:
                seen.add(parent)
                parent = parents[parent]
            if parent in seen:
                raise ValueError('cyclic associative COMDAT in ' + owner)
            if flags & MEM and not flags & 0xa00 and parent not in rejected:
                align = 1 << max(0, ((flags >> 20) & 15) - 1)
                groups[section['name']].append(Contribution((owner, i), section['size'], align))
    return groups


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
    values: tuple = ()          # offsets of the named symbols: where one variable or literal may end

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
        self.access_width = None    # (node, fixup) -> bytes that the instruction reads or writes there, None if unknown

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

    def destinations(self, f, linked_symbol):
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
        return list(dict.fromkeys(c for c in candidates if c[0] in self.nodes))

    def in_reach(self, node, f, other, offset):
        dst = self.nodes[other]
        if 0 <= offset + f.addend <= dst.size:
            return True
        bias = self.bias_window(node, f) if self.bias_window and node.scope == 'code' else None
        return bias is not None and 0 <= offset + bias[0] < offset + bias[1] <= dst.size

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
            candidates = self.destinations(f, linked_symbol)
            if not candidates:
                self.complain('TARGET', key, original=a, linked=b, offset=f.offset, symbol=f.symbol,
                              original_target=x, linked_target=y, addend=f.addend,
                              problem='COFF destination absent from the selected inputs')
                continue
            for other, offset in candidates:
                u, v = ((coord - f.addend - offset) & 0xffffffff for coord in (x, y))
                if not self.in_reach(node, f, other, offset):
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
    nodes, globals_, definers = {}, defaultdict(list), defaultdict(list)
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
                        tuple(sorted(fs, key=lambda f: f.offset)), source=sources.get(owner.rsplit(':', 1)[-1], owner),
                        values=tuple(sorted({s['value'] for s in syms if s['name'] != name and s['value'] < size})))
            nodes[key] = node
            for sym in syms:
                if sym['class'] == 2 and sym['value'] < size:
                    definers[sym['name']].append((key, sym['value']))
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
    # The map lists a merged function under the object whose copy survived, which need not define the name. The first object
    # that defines it and has no other place stands for it. Like every contribution it must then match in both images.
    for e in entries:
        if globals_.get((e.symbol, e.rva)):
            continue
        for key, value in definers[e.symbol]:
            node = nodes[key]
            if node.flags & 0x1000 and not node.places[1] - {e.rva - value} and local_result(new, node, e.rva - value)[0] is None:
                node.places[1].add(e.rva - value)
                globals_[e.symbol, e.rva].append((key, value))
                break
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
            equal=defaultdict(list)
            for key,node in graph.nodes.items():
                if node.name!=name or node.places[1] or node.size>size or not node.fixups:
                    continue
                hits,merged=[],[]
                for v in range(base,base+size-node.size+1,4):
                    err,_,buf=local_result(graph.images[1],node,v)
                    if err:
                        continue
                    direct=True
                    for f in node.fixups:
                        y=decode(graph.images[1],buf,v,f)
                        target=(y-f.addend)&0xffffffff
                        opts=([f.local] if f.local and not f.external else graph.globals.get((f.symbol,target),()))
                        opts=[(graph.nodes[d],target-off) for d,off in opts if d in graph.nodes]
                        if any(at in dst.places[1] for dst,at in opts):
                            continue
                        # A merged private function has no place yet: its complete body must stand at the target.
                        direct=False
                        if not any(not dst.places[1] and dst.scope=='code' and
                                   local_result(graph.images[1],dst,at)[0] is None for dst,at in opts):
                            break
                    else:
                        merged.append(v)
                        if direct:
                            hits.append(v)
                if merged:
                    equal[node.body,tuple(hits or merged)].append((not hits,key))
            # Entries of merged functions are equal: N of them fill N slots, and which one lies where makes no difference.
            for (_,hits),keys in equal.items():
                if len(keys)!=len(hits):
                    keys=[k for k in keys if not k[0]]
                if len(keys)==len(hits):
                    for (_,key),v in zip(sorted(keys),hits):
                        graph.place(key,1,v,('ordered CRT contribution',name))
                        graph.place(key,0,a+v-b,('ordered CRT contribution',name))
    graph.drain()


def section_bytes(image):
    return [(s.VirtualAddress, image.sec_bytes(s)[:s.Misc_VirtualSize or s.SizeOfRawData], s.Characteristics)
            for s in image.pe.sections if s.Name.startswith((b'.text', b'.data', b'.rdata', b'CONST'))]


def seed_unique(graph):
    old, new = graph.images
    images = [section_bytes(img) for img in graph.images]
    linked = {key[0] for key, node in graph.nodes.items() if node.places[1]}
    for key, node in graph.nodes.items():
        if not node.places[1] and node.scope == 'code' and not any(
                sym in graph.public_symbols for sym in node.symbols):
            b = unique_literal(new, node, images[1])
            if b is not None:
                graph.place(key, 1, b, ('unique selected code literal',))
        # /OPT:REF drops unused functions only. The plain data of a linked object stays, though nothing may refer to it.
        elif not node.places[1] and node.scope == 'data' and not node.flags & 0x1000 and key[0] in linked:
            b = unique_literal(new, node, images[1])
            if b is not None:
                graph.place(key, 1, b, ('unique linked data literal',))
        if node.places[1] and not node.places[0]:
            a = unique_literal(old, node, images[0])
            if a is not None:
                graph.place(key, 0, a, ('unique native literal',))
    graph.drain()
    seed_pointers(graph, images[1], linked)


def data_words(images):
    """{value: [address]} of the aligned words in the data sections."""
    words = defaultdict(list)
    for rva, blob, flags in images:
        if not flags & 0x20:
            for at in range(0, len(blob) - 3, 4):
                words[struct.unpack_from('<I', blob, at)[0]].append(rva + at)
    return words


def seed_pointers(graph, images, linked):
    """Place private plain data of a linked object that starts with an address: N equal contributions in the N free words
    of our image with that address."""
    image, words, equal = graph.images[1], data_words(images), defaultdict(list)
    taken = sorted((b, node.size) for node in graph.nodes.values() for b in node.places[1])
    starts, reach = [b for b, _ in taken], list(accumulate((b + size for b, size in taken), max))
    for key, node in graph.nodes.items():
        f = min(node.fixups, key=lambda f: f.offset, default=None)
        if node.places[1] or node.scope != 'data' or not node.body or node.flags & 0x1000 or key[0] not in linked or (
                f is None or f.offset or f.kind != 6 or f.absolute is not None or node.name.startswith('.CRT')):
            continue
        spots = {b for (symbol, at), found in graph.globals.items() if symbol == f.symbol for other, offset in found
                 if other in graph.nodes and at - offset in graph.nodes[other].places[1]
                 for b in words[(image.base + at + f.addend) & 0xffffffff]}
        free = tuple(sorted(b for b in spots if ((n := bisect_left(starts, b + node.size)) == 0 or reach[n-1] <= b) and
                            local_result(image, node, b)[0] is None))
        if free:
            equal[free, node.body].append(key)
    for (free, _), keys in equal.items():
        if len(free) == len(keys):
            for key, b in zip(sorted(keys), free):
                graph.place(key, 1, b, ('free word with its address',))
    graph.drain()


class Displaced:
    """Which contributions differ from the original only in placement. This never adds to the proven bytes.

    A data contribution is cut at its named symbols, and each part may lie anywhere. A read-only contribution may stand for
    several identical copies, as when one linker merged what the other kept apart. An instance is one part at one original
    address. It holds when its bytes equal the original's outside the fixups, its relocation sites agree, and every fixup
    leads to an instance that holds and that lies in both images where the reference points. A part ends after the last byte
    that any instruction can reach, if every reference is a direct access of known width and only zero bytes follow.
    COFF gives no size for the last variable of a zero-filled block: up to one alignment step less is its own fill. An
    address before or after its variable counts when a reference into the variable finds it at the same place. Writable parts have one original
    address each, and no two instances overlap, except identical read-only ones. What remains unknown is the position of the
    parts in their contribution, and parts that nothing refers to."""

    def __init__(self, graph):
        self.graph, self.parts, self.users = graph, {}, defaultdict(set)
        self.live, self.queue, self.checked = set(), deque(), {}
        self.outside, self.fill = {}, {}
        self.reason, self.origin = {}, {}               # why an instance fails by itself; the failed instance that took it down
        for key, node in graph.nodes.items():
            cuts = sorted({0, *node.values, node.size}) if node.scope == 'data' else [0, node.size]
            self.parts[key] = list(zip(cuts, cuts[1:]))
        self.used, self.inside = self.reached(), set()
        for key, node in graph.nodes.items():
            if len(node.places[1]) == 1 and (len(self.parts[key]) == 1 or len(node.places[0]) == 1):
                for a in node.places[0]:
                    if len(self.parts[key]) == 1 or key in graph.local:
                        for i, (lo, _) in enumerate(self.parts[key]):
                            self.add(key, i, a + lo)
            # A split contribution takes its places from the references alone, and an unused part from its unique content.
        for key, node in graph.nodes.items():
            if len(node.places[0]) > 1 and len(self.parts[key]) > 1:
                for a in node.places[0]:
                    for claim in graph.claims[key, 0, a]:
                        if isinstance(claim[0], tuple):
                            for edge in graph.edges[claim[0]]:
                                if edge[0] == claim[1] and edge[3] == key:
                                    i = self.part(key, edge[4], edge[2], edge[7])
                                    self.add(key, i, a + self.parts[key][i][0])
        self.drain()
        images, seen = section_bytes(graph.images[0]), {item[:2] for item in self.checked}
        for key, node in graph.nodes.items():
            if node.scope == 'data' and node.body and len(node.places[1]) == 1 and len(self.parts[key]) > 1:
                for i, (lo, hi) in enumerate(self.parts[key]):
                    if (key, i) not in seen and hi - lo >= 12:
                        piece = Node(key, node.name, hi - lo, node.flags, node.body[lo:hi], (), tuple(
                            Fixup(f.offset - lo, f.kind, f.addend, f.symbol, f.local, f.absolute, f.external)
                            for f in node.fixups if lo <= f.offset <= hi - 4))
                        a = unique_literal(graph.images[0], piece, images)
                        if a is not None:
                            self.add(key, i, a)
        self.drain()
        self.add_pointers(images)
        self.run()

    def add_pointers(self, images):
        """Propose places for unused variables that hold an address: the free words of the original data with that address.
        N equal variables need exactly N such words. Which one lies where makes no difference to the contents."""
        graph, seen, known = self.graph, {item[:2] for item in self.checked}, defaultdict(set)
        for key, i, a in self.checked:
            known[key, i].add(a)
        taken = sorted((a, self.end(key, i) - self.parts[key][i][0]) for key, i, a in self.checked)
        starts = [a for a, _ in taken]
        reach = list(accumulate((a + size for a, size in taken), max))
        words, equal = data_words(images), defaultdict(list)
        for key, node in graph.nodes.items():
            if node.scope != 'data' or not node.body or len(node.places[1]) != 1:
                continue
            for i, (lo, hi) in enumerate(self.parts[key]):
                fixups = [f for f in node.fixups if lo <= f.offset <= hi - 4 and f.kind == 6 and f.absolute is None]
                if (key, i) in seen or not fixups:
                    continue
                f, places = fixups[0], set()
                y, = struct.unpack('<I', graph.images[1].get(next(iter(node.places[1])) + f.offset, 4))
                for other, offset in graph.destinations(f, (y - graph.images[1].base - f.addend) & 0xffffffff):
                    j = self.part(other, offset, f.addend, f.symbol)
                    for a in known[other, j]:
                        value = graph.images[0].base + a - self.parts[other][j][0] + offset + f.addend
                        places.update(at - (f.offset - lo) for at in words[value & 0xffffffff])
                free = [a for a in places if (n := bisect_left(starts, a + hi - lo)) == 0 or reach[n-1] <= a]
                if free:
                    equal[tuple(sorted(free)), hi - lo, node.body[lo:hi]].append((next(iter(node.places[1])) + lo, key, i))
        for (free, _, _), parts in equal.items():
            if len(free) == len(parts):
                for a, (_, key, i) in zip(free, sorted(parts)):
                    self.add(key, i, a)

    def reached(self):
        """{(contribution, part): bytes up to the last one accessed, or None when an address escapes or is indexed}."""
        graph, used, image = self.graph, {}, self.graph.images[1]
        named = defaultdict(set)
        for (symbol, _), found in graph.globals.items():
            named[symbol].update(found)
        for key, node in graph.nodes.items():
            if node.synthetic or not node.fixups:
                continue
            if len(node.places[1]) != 1:            # discarded, or linked at an unknown address: assume the worst
                for f in node.fixups:
                    for other, offset in {*named[f.symbol], *([f.local] if f.local else [])}:
                        if other in graph.nodes:
                            used[other, self.part(other, offset, f.addend, f.symbol)] = None
                continue
            start = next(iter(node.places[1]))
            buf = packet(image, node, start)
            for f in node.fixups if buf else ():
                if f.absolute is not None:
                    continue
                try:
                    y = decode(image, buf, start, f)
                except ValueError:
                    continue
                width = graph.access_width(node, f) if graph.access_width and node.scope == 'code' and f.kind == 6 else None
                for other, offset in graph.destinations(f, (y - f.addend) & 0xffffffff):
                    i = self.part(other, offset, f.addend, f.symbol)
                    at = offset + f.addend - self.parts[other][i][0]
                    last = used.get((other, i), 0)
                    used[other, i] = None if width is None or last is None or at < 0 else max(last, at + width)
        return used

    def end(self, key, index):
        lo, hi = self.parts[key][index]
        hi -= self.fill.get((key, index), 0)
        node, last = self.graph.nodes[key], self.used.get((key, index))
        if node.scope != 'data' or not last or lo + last >= hi or any(node.body[lo+last:hi]) or any(
                lo + last < f.offset + 4 and f.offset < hi for f in node.fixups):
            return hi
        return lo + last

    @staticmethod
    def writable(node):
        return bool(node.flags & 0x80000080)

    def part(self, key, offset, addend, symbol):
        """The part that a reference names: the one of its symbol, or for a section symbol the one it points into."""
        node, parts = self.graph.nodes[key], self.parts[key]
        at = offset if offset in node.values and symbol != node.name else offset + addend
        at = min(max(at, 0), node.size - 1)
        return next(i for i, (lo, hi) in enumerate(parts) if lo <= at < hi)

    def add(self, key, index, original):
        item = key, index, original
        if item not in self.checked:
            self.checked[item] = None
            self.queue.append(item)
        return item

    def verify(self, item):
        """The instances ITEM leads to, or None when its own bytes or an address disagree."""
        key, index, a = item
        graph, node = self.graph, self.graph.nodes[key]
        lo, hi = self.parts[key][index][0], self.end(key, index)
        def fail(*why):
            self.reason[item] = why
        if len(node.places[1]) != 1:
            return fail('no single linked address')
        b = next(iter(node.places[1])) + lo
        if node.synthetic:
            return [] if key in graph.local and node.places[0] == {a} else fail('import slot')
        if any(f.offset < lo < f.offset + 4 or f.offset < hi < f.offset + 4 for f in node.fixups):
            return fail('a symbol starts inside a fixup')
        fixups = tuple(f for f in node.fixups if lo <= f.offset < hi)
        piece = Node(key, node.name, hi - lo, node.flags, node.body[lo:hi], node.symbols,
                     tuple(Fixup(f.offset - lo, f.kind, f.addend, f.symbol, f.local, f.absolute, f.external) for f in fixups))
        if node.zero_fill != piece.zero_fill:
            return fail('initialised and zero-filled bytes in one part')
        results = [local_result(img, piece, start) for img, start in zip(graph.images, (a, b))]
        for side, r in zip(('original', 'linked'), results):
            if r[0]:
                return fail(side + ' ' + r[0], r[1])
        out = []
        for f, moved in zip(fixups, piece.fixups):
            if f.absolute is not None:
                continue
            x, y = [decode(img, r[2], start, moved) for img, r, start in zip(graph.images, results, (a, b))]
            candidates = graph.destinations(f, (y - f.addend) & 0xffffffff)
            if not candidates:
                return fail('destination absent from the inputs', f.offset, f.symbol)
            for other, offset in candidates:
                dst = graph.nodes[other]
                if len(dst.places[1]) != 1 or (y - f.addend - offset) & 0xffffffff != next(iter(dst.places[1])):
                    return fail('address differs from its destination', f.offset, f.symbol, f.addend)
                i = self.part(other, offset, f.addend, f.symbol)
                first, last = self.parts[other][i]
                target = self.add(other, i, (x - f.addend - offset + first) & 0xffffffff)
                if first <= offset + f.addend < last:
                    self.inside.add(target)
                elif not graph.in_reach(node, f, other, offset):
                    if offset not in dst.values or f.symbol == dst.name:
                        return fail('address outside its destination', f.offset, f.symbol, f.addend)
                    self.outside[item] = target, f
                out.append(target)
        return out

    def drain(self):
        while self.queue:
            item = self.queue.popleft()
            self.checked[item] = self.verify(item)

    def run(self):
        self.drain()
        bad = {item for item, targets in self.checked.items() if targets is None}
        for item, (target, f) in self.outside.items():
            if target not in self.inside:
                bad.add(item)
                self.reason.setdefault(item, ('address outside its destination', f.offset, f.symbol, f.addend))
        originals = defaultdict(set)
        for key, i, a in self.checked:
            originals[key, i].add(a)
        for item in self.checked:
            if self.writable(self.graph.nodes[item[0]]) and len(originals[item[:2]]) != 1:
                bad.add(item)
                self.reason.setdefault(item, ('one variable at several original addresses', sorted(originals[item[:2]])))
        # A wrong guess of an address must not take a sound neighbour with it, so only checked instances compete.
        active = []
        extent = lambda item: self.end(*item[:2]) - self.parts[item[0]][item[1]][0]
        for item in sorted(set(self.checked) - bad, key=lambda t: (t[2], str(t))):
            start, size = item[2], extent(item)
            active = [other for other in active if other[2] + extent(other) > start]
            for other in active:
                block, over = self.graph.nodes[other[0]], other[2] + extent(other) - start
                if (block.zero_fill and self.parts[other[0]][other[1]][1] == block.size and block.size % block.alignment == 0 and
                        other[2] < start and over < block.alignment):
                    self.fill[other[:2]] = self.fill.get(other[:2], 0) + over
                    continue
                if not (other[2] == start and extent(other) == size and
                        (self.graph.nodes[item[0]].synthetic == self.graph.nodes[other[0]].synthetic == 'IAT' or
                         not (self.writable(self.graph.nodes[item[0]]) or self.writable(self.graph.nodes[other[0]])))):
                    bad |= {item, other}
                    for one, two in ((item, other), (other, item)):
                        self.reason.setdefault(one, ('overlaps in the original', self.graph.nodes[two[0]].info(), two[2]))
            active.append(item)
        for item, targets in self.checked.items():
            for t in targets or ():
                self.users[t].add(item)
        todo = deque(bad)
        while todo:
            failed = todo.popleft()
            for user in self.users[failed]:
                if user not in bad:
                    bad.add(user)
                    self.origin[user] = self.origin.get(failed, failed)
                    todo.append(user)
        self.live = set(self.checked) - bad

    def rows(self, key):
        """[(offset, size, original addresses that hold)] for every part of KEY; the zero bytes after a part stand by themselves."""
        found = defaultdict(list)
        for k, i, a in self.by_key().get(key, ()):
            found[i].append(a)
        out = []
        for i, (lo, hi) in enumerate(self.parts[key]):
            end = self.end(key, i) if found[i] else hi
            out += [(lo, end - lo, sorted(found[i]))] + ([(end, hi - end, [])] if end < hi else [])
        return out

    def causes(self):
        """{contribution: the first failure behind its open instances}."""
        out = {}
        for item in sorted(set(self.checked) - self.live, key=str):
            root = self.origin.get(item, item)
            out.setdefault(item[0], dict(**self.graph.nodes[root[0]].info(), offset=self.parts[root[0]][root[1]][0],
                                         original=root[2], reason=self.reason.get(root)))
        return out

    def by_key(self):
        if not hasattr(self, 'index'):
            self.index = defaultdict(list)
            for item in self.live:
                self.index[item[0]].append(item)
        return self.index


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
