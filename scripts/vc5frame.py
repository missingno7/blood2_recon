"""Read-only VC5 /FAs frame diagnostics. No result from this tool is matching proof.

Implementation and diagnostic names are ours. The proposed VC6 reference-weight
heuristic is an external idea, independently implemented here. Final assembly is
not the pre-tail-merge IR: counts are observed lower bounds, never repaired by
guessing hidden copies. Address escapes, overlapping lifetimes and unresolved
sizes are reported explicitly. Observed relative offsets never determine the
predicted order or reuse; their signs distinguish locals from parameters.

Examples (run from repository root):
  python scripts/vc5frame.py listing path/to/unit.asm Function --json frame.json
  python scripts/vc5frame.py compare path/to/unit.asm Function --object unit.obj
      --image path/to/Client.exe --rva 0x1234 --native-size 0x100 --json names.json
  python scripts/vc5frame.py bss unit.obj --declarations declarations.json

The three models are diagnostics: last-reference, observed-history, and an
exploratory total-frame density proxy. Read their coverage/exclusion fields.
Only complete compact scalar frames receive absolute offset predictions.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass, field
import itertools
import json
from pathlib import Path
import re


@dataclass
class Instruction:
    mnemonic: str
    operands: str
    line: int | None
    labels: list[str] = field(default_factory=list)
    accesses: list[dict] = field(default_factory=list)


@dataclass
class Function:
    name: str
    offsets: dict[str, int]
    instructions: list[Instruction]
    frame_bytes: int = 0
    auxiliary_instructions: list[Instruction] = field(default_factory=list)


EQUATE = re.compile(r"^(\S+)\s*=\s*(-?\d+)\s*(?:;.*)?$")
PROC = re.compile(r"^(\S+)\s+PROC\s+(?:NEAR|FAR)\b")
WIDTHS = {"BYTE": 1, "WORD": 2, "DWORD": 4, "QWORD": 8, "TBYTE": 10}
RMW = set("add adc sub sbb and or xor inc dec neg not shl shr sal sar rol ror rcl rcr bts btr btc xadd".split())
WRITE = set("mov movzx movsx pop fst fstp fist fistp fbstp fnstcw fnstsw stmxcsr".split())


def access_mode(mnemonic, operand_index):
    if mnemonic == "lea":
        return "A"
    if operand_index == 0:
        if mnemonic in RMW or mnemonic == "xchg":
            return "RW"
        if mnemonic in WRITE or mnemonic.startswith("set"):
            return "W"
    return "R"


def parse_listing(text: str) -> list[Function]:
    """Keep every equated occupant, including zero-reference aliases and temps.

    Equates are scoped to a PROC. Numeric raw homes get an invented diagnostic
    label; their offsets are unknown because ESP changes and callee pops are not
    reconstructible from an arbitrary /FAs listing alone.
    """
    functions, pending, current, labels = [], {}, None, []
    source_line, auxiliary = None, False
    for raw in text.splitlines():
        equate = EQUATE.match(raw)
        if equate and current is None:
            pending[equate[1]] = int(equate[2])
            continue
        start = PROC.match(raw)
        if start:
            current = Function(start[1], pending, [])
            functions.append(current)
            pending, labels, source_line = {}, [], None
            auxiliary = False
            continue
        if re.match(r"^\S+\s+ENDP\b", raw):
            current = None
            pending = {}
            continue
        if current is None:
            continue
        segment = re.match(r'^(\S+)\s+SEGMENT\b', raw)
        if segment:
            auxiliary = segment[1] != '_TEXT'
            labels = []
            continue
        source = re.match(r"\s*;\s*(?:Line\s+)?(\d+)\s*(?::|$)", raw)
        if source:
            source_line = int(source[1])
        code = raw.split(";", 1)[0].strip()
        if not code:
            continue
        if code.endswith(":"):
            labels.append(code[:-1])
            continue
        parts = code.split(None, 1)
        mn = parts[0].lower()
        if mn in {"npad", "align", "dd", "db", "dw", "dq"} or code.startswith(("PUBLIC", "EXTRN")):
            continue
        if not re.fullmatch(r"[a-z][a-z0-9]*", mn):
            continue
        ops = parts[1] if len(parts) == 2 else ""
        ins = Instruction(mn, ops, source_line, labels)
        labels = []
        if auxiliary:
            current.auxiliary_instructions.append(ins)
            continue
        current.instructions.append(ins)
        if mn == "sub" and re.fullmatch(r"esp,\s*\d+", ops):
            if len(current.instructions) < 10:
                current.frame_bytes = int(ops.split(",")[1])
        if mn == "call" and ops == "__chkstk" and len(current.instructions) > 1:
            prev = current.instructions[-2]
            if prev.mnemonic == "mov" and re.fullmatch(r"eax,\s*\d+", prev.operands):
                current.frame_bytes = int(prev.operands.split(",")[1])
    for function in functions:
        fixed_ebp = any(i.mnemonic == 'mov' and re.fullmatch(r'ebp,\s*esp', i.operands)
                        for i in function.instructions[:5])
        regions = [(i, False) for i in function.instructions] + [(i, True) for i in function.auxiliary_instructions]
        for ins, is_auxiliary in regions:
            ins.accesses = []
            for oi, operand in enumerate(ins.operands.split(',')):
                for match in re.finditer(r'([^\s,\[\]]*)\[(esp|ebp)([^\]]*)\]', operand):
                    prefix, base, suffix = match.groups()
                    if base == 'ebp' and not fixed_ebp and not is_auxiliary:
                        continue  # EBP is an ordinary register in many /Oy functions.
                    name = prefix
                    raw = re.fullmatch(r'(-?\d+)\+', prefix)
                    field_offset = None
                    if name not in function.offsets:
                        if raw:
                            # VC5's numeric prefix occupies the same canonical
                            # coordinate as a symbolic equate. Keep the ESP
                            # adjustment outside the diagnostic home identity.
                            name = 'OURS:raw-' + base + ':' + raw[1]
                            function.offsets[name] = int(raw[1])
                        elif not prefix and base == 'ebp' and re.fullmatch(r'(?:[+-]\d+)?', suffix):
                            name = 'OURS:raw-ebp:' + str(int(suffix or '0'))
                            function.offsets[name] = int(suffix or '0')
                            suffix = ''
                        elif not prefix:
                            name = 'OURS:raw:' + match[0]
                        else:
                            continue  # A non-equated symbol is not a frame home.
                    if base == 'ebp' and re.fullmatch(r'(?:[+-]\d+)?', suffix):
                        field_offset = int(suffix or '0')
                    w = re.search(r'\b(BYTE|WORD|DWORD|QWORD|TBYTE) PTR\b', operand)
                    ins.accesses.append({'name': name, 'mode': access_mode(ins.mnemonic, oi),
                                         'width': WIDTHS.get(w[1]) if w and ins.mnemonic != 'lea' else None,
                                         'indexed': bool(re.search(r'e(?:ax|bx|cx|dx|si|di)\b', suffix)),
                                         'operand': oi, 'expression': match[0], 'field_offset': field_offset})
    return functions


def control_flow(function):
    ins = function.instructions
    labels = {label: n for n, i in enumerate(ins) for label in i.labels}
    successors, unresolved = [], []
    for n, i in enumerate(ins):
        fall = [n + 1] if n + 1 < len(ins) else []
        if i.mnemonic.startswith("ret"):
            successors.append([])
        elif i.mnemonic.startswith("j") or i.mnemonic.startswith("loop"):
            target = re.sub(r"\b(?:SHORT|NEAR PTR)\s*", "", i.operands).strip()
            dest = [labels[target]] if target in labels else []
            if not dest:
                unresolved.append({"instruction": n, "target": target})
            successors.append(dest + ([] if i.mnemonic == "jmp" else fall))
        else:
            successors.append(fall)
    return successors, unresolved


def inventory(function):
    stats = {}
    for name, offset in function.offsets.items():
        stats[name] = {"name": name, "offset": offset, "kind": (
            "unlabelled_compiler_home" if name.startswith('OURS:raw') else
            "backend_temp" if name.startswith("tv") else "compiler_temp" if name.startswith("$T")
            else "inlined_or_numbered_local" if re.search(r"\$\d+", name) else "local_or_parameter"),
            "reads": 0, "writes": 0, "addresses": 0, "references": 0, "last": -1,
            "first": None, "widths": set(), "field_offsets": set(), "indexed": False, "events": []}
    for n, ins in enumerate(function.instructions):
        for a in ins.accesses:
            name, mode = a["name"], a["mode"]
            if name not in stats:
                stats[name] = {"name": name, "offset": None, "kind": "unresolved_raw_home",
                               "reads": 0, "writes": 0, "addresses": 0, "references": 0,
                               "last": -1, "first": None, "widths": set(), "field_offsets": set(), "indexed": False, "events": []}
            s = stats[name]
            for code, key in [("R", "reads"), ("W", "writes"), ("A", "addresses")]:
                s[key] += code in mode
            weight = 2 if mode == "RW" else 1
            s["references"] += weight
            s["last"] = n
            if s["first"] is None:
                s["first"] = n
            if a["width"]:
                s["widths"].add(a["width"])
            if a.get('field_offset') is not None:
                s['field_offsets'].add(a['field_offset'])
            s["indexed"] |= a["indexed"]
            s["events"].append({"instruction": n, "line": ins.line, "mode": mode, "expression": a["expression"]})
    return stats


def live_sets(function):
    successors, unresolved = control_flow(function)
    uses, kills = [], []
    for i in function.instructions:
        uses.append({a["name"] for a in i.accesses if a["mode"] in {"R", "RW", "A"}})
        kills.append({a["name"] for a in i.accesses if a["mode"] == "W"})
    before = [set() for _ in successors]
    after = [set() for _ in successors]
    changed = True
    while changed:
        changed = False
        for n in range(len(successors) - 1, -1, -1):
            outgoing = set().union(*(before[s] for s in successors[n]))
            incoming = uses[n] | (outgoing - kills[n])
            if incoming != before[n] or outgoing != after[n]:
                changed = True
                before[n], after[n] = incoming, outgoing
    interference = set()
    for n, i in enumerate(function.instructions):
        occupied = before[n] | {a["name"] for a in i.accesses}
        interference.update(frozenset(p) for p in itertools.combinations(sorted(occupied), 2))
        occupied = after[n] | kills[n]
        interference.update(frozenset(p) for p in itertools.combinations(sorted(occupied), 2))
    return interference, unresolved


def density_sort(slots):
    """Independent implementation of pinned VC5 c2 0x459eb7.

    Verified against the toolchain disassembly: inclusive lower midpoint pivot,
    strict greater-than partition, integer (weight * 1000) / size, no secondary
    key. Equal-density elements are deliberately unstable. The Python routine
    uses an explicit work stack and half-open ranges rather than recursion.
    """
    result = list(slots)
    pending = [(0, len(result))]
    while pending:
        start, stop = pending.pop()
        if stop - start < 2:
            continue
        middle = start + (stop - start - 1) // 2
        result[start], result[middle] = result[middle], result[start]
        pivot_density = result[start]['weight'] * 1000 // result[start]['width']
        boundary = start
        for cursor in range(start + 1, stop):
            candidate_density = result[cursor]['weight'] * 1000 // result[cursor]['width']
            if candidate_density > pivot_density:
                boundary += 1
                result[boundary], result[cursor] = result[cursor], result[boundary]
        result[start], result[boundary] = result[boundary], result[start]
        pending.extend([(boundary + 1, stop), (start, boundary)])
    return result


def prediction(function, stats, rule="last-reference"):
    """Predict scalar slot equivalence and relative order, not absolute offsets.

    Width is from instruction operands, never offset gaps. Escaped/aggregate,
    mixed-width, parameter and raw homes are deliberately outside the model.
    This is a falsifiable final-listing approximation, not a VC5 IR simulator.
    """
    eligible, excluded = [], {}
    for name, s in stats.items():
        reason = None
        if s["offset"] is None:
            reason = "unresolved raw home"
        elif s["offset"] >= 0:
            reason = "parameter (may be reused)"
        elif not s["references"]:
            reason = "no emitted memory references"
        elif s["addresses"] or s["indexed"]:
            reason = "address escape or aggregate; lifetime/size not recoverable"
        elif len(s['field_offsets']) > 1 or any(s['field_offsets']):
            reason = "aggregate/subfield accesses"
        elif len(s["widths"]) != 1:
            reason = "mixed or unknown access width"
        if reason:
            excluded[name] = reason
        else:
            eligible.append(name)
    interference, unresolved = live_sets(function)
    if unresolved:
        return {"rule": rule, "excluded": excluded, "unresolved_branches": unresolved,
                "refused": "incomplete control-flow graph", "slots": [], "comparisons": {}}
    first_order = sorted(eligible, key=lambda x: (next(iter(stats[x]['widths'])), stats[x]["first"], x))
    if rule == "history":
        # Stable insertion on each observed reference. Ties retain their history.
        order, weights = list(first_order), Counter()
        for ins in function.instructions:
            for a in ins.accesses:
                name = a["name"]
                if name not in weights and name not in eligible:
                    continue
                weights[name] += 2 if a["mode"] == "RW" else 1
                pos = order.index(name)
                while pos and next(iter(stats[order[pos - 1]]["widths"])) == next(iter(stats[name]["widths"])) and weights[order[pos - 1]] < weights[name]:
                    order[pos - 1], order[pos] = order[pos], order[pos - 1]
                    pos -= 1
        order.sort(key=lambda x: next(iter(stats[x]["widths"])))
    else:
        order = sorted(eligible, key=lambda x: (next(iter(stats[x]["widths"])), -stats[x]["references"], stats[x]["last"], x))
    slots = []
    for name in order:
        size = next(iter(stats[name]["widths"]))
        compatible = [s for s in slots if s["width"] == size and s["creator_weight"] >= stats[name]["references"]
                      and all(frozenset((name, other)) not in interference for other in s["members"])]
        if compatible:
            slot = min(compatible, key=lambda s: (s["creator_weight"], -s["creation"]))
            slot["members"].append(name)
        else:
            slots.append({"width": size, "creator_weight": stats[name]["references"],
                          "creation": len(slots), "members": [name]})
    for slot in slots:
        slot["weight"] = sum(stats[x]["references"] for x in slot["members"])
    packed_bytes = sum(s["width"] for s in slots)
    # This threshold concerns predicted scalar bytes; excluded homes can make
    # it an underestimate. The separately labelled frame-density variant uses
    # total frame size as an exploratory proxy, never as an established cutoff.
    if packed_bytes > 128 or (rule == 'frame-density' and function.frame_bytes > 128):
        slots = density_sort(slots)
    fixed_ebp = any(i.mnemonic == 'mov' and re.fullmatch(r'ebp,\s*esp', i.operands)
                    for i in function.instructions[:5])
    if fixed_ebp:
        slots.reverse()
    predicted = {name: n for n, slot in enumerate(slots) for name in slot["members"]}
    comparisons = Counter()
    mistakes = []
    for a, b in itertools.combinations(eligible, 2):
        # Restrict rank scoring to equal-width ordinary homes.
        if stats[a]["widths"] != stats[b]["widths"]:
            continue
        actual = (stats[a]["offset"] > stats[b]["offset"]) - (stats[a]["offset"] < stats[b]["offset"])
        forecast = (predicted[a] > predicted[b]) - (predicted[a] < predicted[b])
        comparisons["pairs"] += 1
        comparisons["correct"] += actual == forecast
        if actual != forecast:
            mistakes.append({"a": a, "b": b, "actual_relation": actual, "predicted_relation": forecast})
    # Absolute offsets are offered only for a complete compact scalar frame.
    # A partial rank score is never called a full frame prediction.
    missing_local = [name for name in excluded if stats[name]['references'] and
                     (stats[name]['offset'] is None or stats[name]['offset'] < 0)]
    complete = not missing_local and packed_bytes == function.frame_bytes and packed_bytes > 0
    predicted_offsets, cursor = {}, -function.frame_bytes
    if complete:
        for slot in slots:
            for name in slot['members']:
                predicted_offsets[name] = cursor
            cursor += slot['width']
    return {"rule": rule, "excluded": excluded, "unresolved_branches": unresolved,
            "slots": slots, "packed_scalar_bytes": packed_bytes, "comparisons": dict(comparisons),
            'orientation': 'ascending EBP displacement (heavy nearest EBP)' if fixed_ebp else 'ascending canonical local offset (heavy nearest post-prologue ESP)',
            'complete_compact_scalar_frame': complete, 'predicted_offsets': predicted_offsets,
            'correct_absolute_offsets': sum(stats[name]['offset'] == off for name, off in predicted_offsets.items()),
            "mistakes": mistakes, "scope": "relative equal-width scalar home order/equivalence only; absolute layout unproven"}


def analyse(function):
    stats = inventory(function)
    slots = defaultdict(list)
    for s in stats.values():
        if s["offset"] is not None:
            slots[s["offset"]].append(s["name"])
    successors, unresolved = control_flow(function)
    predecessors = defaultdict(list)
    for n, destinations in enumerate(successors):
        for destination in destinations:
            predecessors[destination].append(n)
    shared = []
    for destination, incoming in predecessors.items():
        if len(incoming) < 2:
            continue
        run = []
        cursor = destination
        while cursor < len(function.instructions):
            ins = function.instructions[cursor]
            if cursor != destination and ins.labels:
                break
            run.append(cursor)
            if ins.mnemonic.startswith(('j', 'ret')) or ins.mnemonic.startswith('loop'):
                break
            cursor += 1
        refs = Counter(a['name'] for n in run for a in function.instructions[n].accesses)
        if refs:
            shared.append({'instruction': destination, 'labels': function.instructions[destination].labels,
                           'predecessors': incoming, 'run': run, 'observed_memory_operands': dict(refs),
                           'extra_premerge_copies': None,
                           'uncertainty': 'A shared block need not be a merged tail. Final listing cannot recover pre-merge multiplicity.'})
    result = {"function": function.name, "frame_bytes": function.frame_bytes,
              'frame_bytes_scope': 'explicit SUB ESP or CHKSTK reservation; push-created EH/local homes are listed separately',
              'equate_extent_lower_bound': max([0] + [-v for v in function.offsets.values() if v < 0]),
              "instruction_count": len(function.instructions),
              "slots": [{"offset": off, "occupants": names} for off, names in sorted(slots.items())],
              "occupants": stats,
              'shared_block_candidates': shared, 'unresolved_control_flow': unresolved,
              'count_scope': 'emitted instruction operands; RW=2, LEA=1. Hidden pre-tail-merge references and pointer-indirect accesses are unknown.',
              'auxiliary_instruction_count': len(function.auxiliary_instructions),
              "models": [prediction(function, stats, r) for r in ("last-reference", "history", 'frame-density')]}
    for s in stats.values():
        s["widths"] = sorted(s["widths"])
        s['field_offsets'] = sorted(s['field_offsets'])
    if function.auxiliary_instructions:
        aux = Function(function.name + '#auxiliary', function.offsets, function.auxiliary_instructions)
        aux_stats = inventory(aux)
        for s in aux_stats.values():
            s['widths'] = sorted(s['widths'])
            s['field_offsets'] = sorted(s['field_offsets'])
        result['auxiliary_occupants'] = aux_stats
    return result


def identifier_bucket(identifier):
    """Candidate 1024-bucket recurrence, tested as a hypothesis on VC5."""
    value = 0
    for byte in identifier.encode("ascii"):
        value = (value * 4 + (value >> 4) + byte) % (1 << 32)
    return (value ^ (value >> 16)) % 1024


def bss_report(object_path, declarations):
    import coff
    obj = coff.CoffObj(Path(object_path).read_bytes())
    groups = defaultdict(list)
    for symbol in obj.defined():
        section = obj.sections[symbol["section"] - 1]
        if section["flags"] & 0x80:
            groups[symbol["section"]].append(symbol)
    result = []
    for sec, symbols in groups.items():
        observed = sorted(symbols, key=lambda s: (s["value"], s["index"]))
        entries = []
        for s in observed:
            # Explicit mapping avoids guessing names of class/namespace/local statics.
            spec = declarations.get(s['name'], {})
            key = spec.get("key")
            rank = spec.get("declaration")
            entries.append({"symbol": s["name"], "offset": s["value"], "key": key,
                            "declaration": rank, 'initialized_zero': bool(spec.get('initialized_zero')),
                            'definition': spec.get('definition', rank),
                            "bucket": identifier_bucket(key) if key else None})
        known = [e for e in entries if e["key"] is not None and e["declaration"] is not None]
        hashed = sorted(known, key=lambda e: (e['initialized_zero'],
                        e['definition'] if e['initialized_zero'] else e['bucket'],
                        0 if e['initialized_zero'] else -e['declaration']))
        declared = sorted(known, key=lambda e: e["declaration"])
        def score(order):
            pos = {e["symbol"]: i for i, e in enumerate(order)}
            pairs = list(itertools.combinations(known, 2))
            return {"correct": sum(pos[a["symbol"]] < pos[b["symbol"]] for a, b in pairs), "pairs": len(pairs),
                    "order": [e["symbol"] for e in order]}
        result.append({"section": sec, "entries": entries, "hash_rule": score(hashed), "declaration_rule": score(declared),
                       'fully_mapped': len(known) == len(entries),
                       'uninitialized_count': sum(not e['initialized_zero'] for e in known)})
    common = [s for s in obj.symbols if s["section"] == 0 and s["value"] and s["class"] == 2]
    return {"object": str(object_path), "sections": result, "common_symbols_not_section_layout": common}


def compare(function, object_path, image_path, rva, native_size=None):
    """Name native accesses only at unambiguous positional instruction alignments.

    No register renaming or operand masking can turn this report into proof.
    Non-stack differences are retained. The listing must describe this object.
    Names require equal instruction address, size and mnemonic; partial streams
    are labelled coordinate correspondence, not a proven variable identity.
    """
    import coff
    from objmatch import patterns
    import pefile
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    from capstone.x86_const import X86_OP_MEM

    obj = coff.CoffObj(Path(object_path).read_bytes())
    choices = [(idx, lo, hi, data, mask) for idx, _, funcs, data, mask in patterns(obj)
               for name, lo, hi in funcs if name == function.name]
    if len(choices) != 1:
        raise ValueError(f'{function.name}: {len(choices)} object definitions')
    sec, lo, hi, data, mask = choices[0]
    code = data[lo:hi]
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    ours = list(decoder.disasm(code, 0))
    pe = pefile.PE(str(image_path), fast_load=True)
    native_origin = pe.OPTIONAL_HEADER.ImageBase + rva
    native_bytes = pe.get_data(rva, native_size or len(code))
    pe.close()
    native = list(decoder.disasm(native_bytes, native_origin))
    source = function.instructions
    def mn(i):
        return {'sal': 'shl', 'retn': 'ret'}.get(i.mnemonic, i.mnemonic)
    def listing_mn(i):
        if i.mnemonic in ('rep', 'repe', 'repne'):
            return i.mnemonic + ' ' + i.operands.split()[0]
        return mn(i)
    def drop_padding(ins, count):
        while len(ins) > count and ins[-1].mnemonic in ('nop', 'int3'):
            ins.pop()
    drop_padding(ours, len(source))
    drop_padding(native, len(source))
    listing_aligned = [listing_mn(i) for i in source] == [mn(i) for i in ours]
    native_aligned = [mn(i) for i in native] == [mn(i) for i in ours]
    result = {'function': function.name, 'rva': hex(rva), 'object_extent': len(code),
              'native_extent': len(native_bytes), 'listing_instructions': len(source),
              'object_instructions': len(ours), 'native_instructions': len(native),
              'listing_aligned': listing_aligned, 'native_mnemonics_aligned': native_aligned,
              'scope': 'diagnostic correspondence only; no acceptance or normalization of strict verification'}
    if not listing_aligned:
        result['refused_names'] = 'listing and object mnemonic streams differ'
    maps, differences = [], []
    stat = inventory(function)
    fixed_ebp = any(i.mnemonic == 'mov' and re.fullmatch(r'ebp,\s*esp', i.operands) for i in source[:5])
    native_at = {i.address - native_origin: i for i in native}
    paired_count = 0
    for n, b in enumerate(ours):
        a = native_at.get(b.address)
        paired = a is not None and a.size == b.size
        named_pair = paired and mn(a) == mn(b)
        paired_count += bool(named_pair)
        if listing_aligned and named_pair:
            for oi, operand in enumerate(b.operands):
                if operand.type != X86_OP_MEM or b.reg_name(operand.mem.base) not in (('esp', 'ebp') if fixed_ebp else ('esp',)):
                    continue
                names = [x for x in source[n].accesses if x['operand'] == oi]
                other = a.operands[oi] if oi < len(a.operands) else None
                samebase = (other is not None and other.type == X86_OP_MEM and other.mem.base == operand.mem.base
                            and other.mem.index == operand.mem.index and other.mem.scale == operand.mem.scale
                            and other.size == operand.size)
                entry = {'instruction': n, 'ours_offset': hex(b.address), 'native_offset': hex(a.address - native_origin),
                         'source_line': source[n].line, 'names': [x['name'] for x in names],
                         'listing_expressions': [x['expression'] for x in names], 'operand': oi,
                         'ours': b.op_str, 'native': a.op_str,
                         'ours_displacement': operand.mem.disp,
                         'native_displacement': other.mem.disp if samebase else None,
                         'same_address_registers': samebase,
                         'identity_confidence': 'full mnemonic stream' if native_aligned else 'coordinate correspondence only',
                         'changed': not samebase or operand.mem.disp != other.mem.disp}
                maps.append(entry)
        raw_diff = [k for k in range(min(a.size, b.size)) if a.bytes[k] != b.bytes[k]
                    and b.address + lo + k < len(mask) and mask[b.address + lo + k]] if paired else []
        if raw_diff or not paired:
            differences.append({'instruction': n, 'native_offset': hex(a.address - native_origin) if a else None, 'ours_offset': hex(b.address),
                                'native': a.mnemonic + ' ' + a.op_str if a else 'no instruction boundary at this offset', 'ours': b.mnemonic + ' ' + b.op_str,
                                'ours_listing': (source[n].mnemonic + ' ' + source[n].operands) if listing_aligned else None,
                                'unmasked_byte_differences': len(raw_diff), 'same_instruction_coordinates': paired})
    moves = defaultdict(list)
    for row in maps:
        for name in row['names']:
            moves[name].append(row)
    explained = []
    for name, refs in moves.items():
        changed = [r for r in refs if r['changed']]
        if not changed:
            continue
        s = stat[name]
        deltas = sorted({r['native_displacement'] - r['ours_displacement'] for r in refs if r['same_address_registers']})
        fully_mapped = len(refs) == len(s['events'])
        explained.append({'name': name, 'ours_equate': s['offset'], 'references': s['references'],
                          'reads': s['reads'], 'writes': s['writes'], 'addresses': s['addresses'],
                          'mapped_accesses': len(refs), 'changed_accesses': len(changed),
                          'native_minus_ours_displacements': deltas,
                          'fully_mapped': fully_mapped,
                          'consistent_home_translation': fully_mapped and native_aligned and len(deltas) == 1 and len(changed) == len(refs),
                          'events': changed})
    byte_diffs = [k for k in range(min(len(code), len(native_bytes)))
                  if mask[lo + k] and code[k] != native_bytes[k]]
    result.update(different_unmasked_bytes=len(byte_diffs), first_unmasked_byte_offset=hex(byte_diffs[0]) if byte_diffs else None,
                  coordinate_aligned_instructions=paired_count, stack_accesses=maps, changed_occupants=explained, nonrelocation_differences=differences,
                  first_difference=differences[0] if differences else None)
    return result


def select(functions, query):
    exact = [f for f in functions if f.name == query]
    matches = exact or [f for f in functions if query in f.name]
    if len(matches) != 1:
        raise ValueError(f"function {query!r}: {len(matches)} matches")
    return matches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    listing = sub.add_parser("listing", help="inventory and frozen scalar-model predictions")
    listing.add_argument("listing", type=Path)
    listing.add_argument("function", nargs="?")
    listing.add_argument("--json", type=Path)
    bss = sub.add_parser("bss", help="test explicit declaration/hash-key map against COFF .bss")
    bss.add_argument("object", type=Path)
    bss.add_argument("--declarations", required=True, type=Path,
                     help='JSON {decorated_symbol: {key: identifier, declaration: first-declaration ordinal, '
                          'initialized_zero: bool, definition: optional definition ordinal}}')
    bss.add_argument("--json", type=Path)
    comparison = sub.add_parser('compare', help='map paired native frame operands to listing names; retain all other differences')
    comparison.add_argument('listing', type=Path)
    comparison.add_argument('function')
    comparison.add_argument('--object', required=True, type=Path)
    comparison.add_argument('--image', required=True, type=Path)
    comparison.add_argument('--rva', required=True, type=lambda s: int(s, 0))
    comparison.add_argument('--native-size', type=lambda s: int(s, 0))
    comparison.add_argument('--json', type=Path)
    a = parser.parse_args()
    if a.command == "listing":
        functions = parse_listing(a.listing.read_text(encoding="latin-1"))
        result = [analyse(f) for f in ([select(functions, a.function)] if a.function else functions)]
    elif a.command == 'bss':
        result = bss_report(a.object, json.loads(a.declarations.read_text(encoding="utf-8-sig")))
    else:
        functions = parse_listing(a.listing.read_text(encoding='latin-1'))
        result = compare(select(functions, a.function), a.object, a.image, a.rva, a.native_size)
    text = json.dumps(result, indent=2)
    if a.json:
        a.json.write_text(text + "\n", encoding="utf-8")
    else:
        print(text)


if __name__ == "__main__":
    main()
