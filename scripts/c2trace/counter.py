"""OURS: VC5 expression-key, symbol-counter, and count-probe diagnostics.

The expressions and compiler field names in this module are reconstructed
observations. The compiler is read-only; debugger changes are confined to its
child process. None of these diagnostics establishes strict matching.
"""
import hashlib
import json
import shutil
import struct
from pathlib import Path

import c2dbg

COMPARE = 0x408D58
FUNCTION = 0x4280E8
CURRENT_FUNCTION = 0x495F1C


def fold(symbol_id):
    return ((symbol_id & 0xFFFF) ^ (symbol_id >> 16)) & 0xFFFF


def _header_seed(cap):
    candidates = list(Path(cap).glob("a*gl")) or list(Path(cap).glob("*.gl"))
    for path in candidates:
        data = path.read_bytes()
        if data[:3] == b"\x11\x86\x03" and len(data) >= 11:
            return int.from_bytes(data[7:11], "little")
    raise ValueError("capture has no supported VC5 IL gl header")


def _symbol(p, address, seed):
    if not address:
        return None
    words = struct.unpack("<20I", p.rd(address, 80))
    strings = {}
    for offset, value in enumerate(words):
        if value <= 0x10000:
            continue
        try:
            raw = p.rd(value, 180).split(b"\0")[0]
        except OSError:
            continue
        if len(raw) > 2 and all(32 <= byte < 127 for byte in raw):
            strings[hex(offset * 4)] = raw.decode("ascii")
    ident = p.u32(address + 0x28)
    return {"id": ident, "domain": "back_end" if ident >= seed else "front_end",
            "strings": strings}


def _node(p, address, seed, depth=0):
    if not address:
        return None
    if depth > 10:
        return {"truncated": True}
    try:
        kind = p.rd(address + 8, 1)[0]
        op, key = p.u32(address + 4), p.u32(address + 12)
        result = {"op": op, "kind": kind, "key": key,
                  "type": int.from_bytes(p.rd(address+10,2),'little')}
        if kind in (1, 2, 3):
            live_range = p.u32(address + 0x14)
            result["lr"] = p.u32(live_range + 0x1C)
            result["lr_kind"] = p.rd(live_range + 4, 1)[0]
            definition = p.u32(live_range + 0x14)
            if definition:
                result["definition"] = _node(p, definition, seed, depth + 1)
            elif result["lr_kind"] == 3:
                result["lr_key"] = p.u32(live_range + 0x1C)
            else:
                result["symbol"] = _symbol(p, p.u32(p.u32(live_range + 8)), seed)
        elif kind == 4:
            result["symbol"] = _symbol(p, p.u32(address + 0x14), seed)
        elif kind in (5, 6):
            result["value"] = p.u32(address + 0x20)
            result["base"] = _node(p, p.u32(address + 0x24), seed, depth + 1)
            result["index"] = _node(p, p.u32(address + 0x28), seed, depth + 1)
        elif kind in (7, 10):
            result["value"] = [p.u32(address + 0x18), p.u32(address + 0x1C)]
        elif kind == 8:
            result["float"] = p.rd(p.u32(address + 0x14), 10).hex()
        else:
            children, child = [], p.u32(address + 0x18)
            while child and len(children) < 20:
                children.append(_node(p, child, seed, depth + 1))
                child = p.u32(child)
            result["children"] = children
        return result
    except OSError:
        return {"unreadable": address}


def keys(cap, refresh=False):
    """Trace all key comparisons once and cache them as ``keys.json``."""
    cap = Path(cap).resolve()
    output = cap / "keys.json"
    if output.is_file() and not refresh:
        return json.loads(output.read_text(encoding="utf-8"))
    seed = _header_seed(cap)
    events, names = [], {}

    def hit(proc, context, address):
        if address == FUNCTION:
            current = _symbol(proc, context.Ecx, seed)
            names[context.Ecx] = current
            events.append({"event": "function", "symbol": current})
        elif address == COMPARE:
            current_ptr = proc.u32(CURRENT_FUNCTION)
            if current_ptr not in names:
                names[current_ptr] = _symbol(proc, current_ptr, seed)
            left = _node(proc, context.Ecx, seed)
            right = _node(proc, context.Edx, seed)
            events.append({"event": "compare", "function": names[current_ptr],
                           "caller": proc.u32(context.Esp), "a": left, "b": right,
                           "result": (right["key"] > left["key"]) -
                                     (right["key"] < left["key"])})

    c2dbg.run(cap, [FUNCTION, COMPARE], hit)
    output.write_text(json.dumps(events, indent=2) + "\n", encoding="utf-8")
    return events


def selected_keys(events, function):
    """Return comparison rows whose current-function symbol contains FUNCTION."""
    rows = []
    for index, event in enumerate(events):
        if event.get("event") != "compare":
            continue
        name = event.get("function") or {}
        label = name.get("strings", {}).get("0x18", "")
        if function in label:
            rows.append(dict(event=index, caller=hex(event["caller"]),
                             function=label, a=event["a"], b=event["b"],
                             result=event["result"]))
    return rows


def _ids(node):
    found = []
    if isinstance(node, dict):
        symbol = node.get("symbol")
        if isinstance(symbol, dict) and "id" in symbol:
            name = symbol.get("strings", {}).get("0x18", "<anonymous>")
            found.append((symbol["id"], name, symbol.get("domain", "unknown")))
        for key, value in node.items():
            if key != "symbol":
                found.extend(_ids(value))
    elif isinstance(node, list):
        for value in node:
            found.extend(_ids(value))
    return list(dict.fromkeys(found))


def format_ids(node):
    values = _ids(node)
    return ", ".join("%d(%s,%s)" % row for row in values) if values else "none"


def dependencies(node):
    if node is None:
        return []
    if any(key in node for key in ("truncated", "unreadable")):
        raise ValueError("incomplete expression snapshot")
    kind = node["kind"]
    if kind in (1, 2, 3):
        if "definition" in node:
            return dependencies(node["definition"])
        if node.get("lr_kind") == 3 and kind in (1, 2):
            return []
        if "symbol" not in node or "id" not in node["symbol"]:
            raise ValueError("unknown symbol leaf")
        return [node["symbol"]]
    if kind == 4:
        if not node.get("symbol") or "id" not in node["symbol"]:
            raise ValueError("unknown address leaf")
        return [node["symbol"]]
    if kind in (5, 6):
        return dependencies(node.get("base"))
    if kind in (7, 8, 9, 10):
        return []
    children = node.get("children", [])
    if len(children) >= 20:
        raise ValueError("operand list may be truncated")
    return [symbol for child in children for symbol in dependencies(child)]


def recipe(node, seed):
    # A zero cache entry predates hash construction and must stay counter-free.
    if node["key"] == 0:
        return {"high": 0, "constant": 0, "terms": [], "cached_zero": True}
    by_id = {}
    for symbol in dependencies(node):
        ident = symbol["id"]
        if ident in by_id:
            del by_id[ident]
        else:
            by_id[ident] = symbol
    terms = [dict(id=ident, name=symbol.get("strings", {}).get("0x18", "<anonymous>"),
                  domain=symbol.get("domain", "back_end" if ident >= seed else "front_end"))
             for ident, symbol in sorted(by_id.items())]
    constant = node["key"] & 0xFFFF
    for term in terms:
        constant ^= fold(term["id"])
    return {"high": node["key"] & 0xFFFF0000, "constant": constant, "terms": terms}


def evaluate(row, front_end_delta, back_end_delta):
    low = row["constant"]
    for term in row["terms"]:
        delta = front_end_delta if term["domain"] == "front_end" else back_end_delta
        low ^= fold(term["id"] + delta)
    return row["high"] | low


def sign(a, b):
    return (b > a) - (b < a)


def period(sequence):
    for candidate in range(1, len(sequence) // 2 + 1):
        if all(sequence[index] == sequence[index % candidate] for index in range(len(sequence))):
            return candidate
    return None


def location(domain):
    return {
        "both": "Genuine declarations before every listed front-end symbol; their TU-total cost also shifts back-end IDs.",
        "back_end": "Genuine declarations after the affected front-end symbols, or changed earlier inline-expansion copies; preserve the listed front-end IDs.",
        "front_end": "Change declarations before the listed front-end symbols and compensate the total/backend count elsewhere; a simple addition also shifts the backend seed.",
    }[domain]


CALIBRATION = {"extern_or_typedef_or_local": 1, "prototype_two_named_parameters": 3,
               "enum_three_enumerators": 4, "plain_struct": 7}


def inspect(cap, function, maximum=64, domain="both", choice=None, target=None, overhead=0):
    cap = Path(cap).resolve()
    events = keys(cap)
    seed = _header_seed(cap)
    selected, incomplete, seen = [], 0, set()
    for index, event in enumerate(events):
        label = (event.get("function") or {}).get("strings", {}).get("0x18", "")
        if event.get("event") != "compare" or function not in label:
            continue
        if choice is not None and index != choice:
            continue
        try:
            left, right = recipe(event["a"], seed), recipe(event["b"], seed)
        except ValueError:
            incomplete += 1
            continue
        signature = json.dumps([left, right], sort_keys=True)
        if choice is None and signature in seen:
            continue
        seen.add(signature)
        predictions = []
        for k in range(maximum + 1):
            delta = k + overhead if k else 0
            fe = delta if domain in ("both", "front_end") else 0
            be = delta if domain in ("both", "back_end") else 0
            a, b = evaluate(left, fe, be), evaluate(right, fe, be)
            predictions.append({"k": k, "a": a, "b": b, "comparison": sign(a, b)})
        signs = [row["comparison"] for row in predictions]
        if len(set(signs)) == 1 and choice is None:
            continue
        row = {"event": index, "caller": hex(event["caller"]), "a": left, "b": right,
               "baseline": signs[0], "flip_k": [p["k"] for p in predictions if p["comparison"] != signs[0]],
               "sampled_period": period(signs),
               "period_scope": "0..%d, not a global period proof" % maximum,
               "target": target,
               "target_k": [p["k"] for p in predictions
                            if p["comparison"] == (-1 if target == "a-first" else 1)] if target else None}
        if target:
            row["required_key_order"] = "a > b" if target == "a-first" else "a < b"
            if left["high"] == right["high"] and left["terms"] == right["terms"]:
                different = left["constant"] ^ right["constant"]
                if different:
                    mask = 1 << (different.bit_length() - 1)
                    row["required_id_bit"] = {"mask": hex(mask),
                        "equation": "XOR(fold16(shifted id) for every term) & mask",
                        "equals": hex((left["constant"] & mask) ^ (mask if target == "a-first" else 0))}
        if choice is not None:
            row["predictions"] = predictions
        selected.append(row)
    return {"capture": str(cap), "function": function, "front_end_next_id": seed,
            "domain_shifted": domain, "forced_include_overhead": overhead,
            "choices": selected, "incomplete_comparisons": incomplete,
            "where_to_look": location(domain), "calibration_cost_examples": CALIBRATION,
            "conditions": ["Fixed expression topology and high16 costs",
                           "Definition-free per-function LR IDs held fixed",
                           "A changed comparison can change downstream topology; later choices are conditional",
                           "K denotes genuine added symbol cost unless --overhead explicitly models a diagnostic /FI probe"],
            "interpretation": "front_end: declarations before the affected local/parameter; back_end: whole-TU FE total or earlier inline expansion copies"}


def _constants(node):
    if not isinstance(node, dict):
        return []
    if node.get("kind") == 7:
        value = node.get("value")
        return [value[0] if isinstance(value, list) else value]
    result = []
    for key in ("definition", "base", "index"):
        result.extend(_constants(node.get(key)))
    for child in node.get("children", []):
        result.extend(_constants(child))
    return result


def native_profile(cap, function, maximum, domain, overhead):
    """Predict the recorded native PopSmallest or MaybeCollide operand profile."""
    cap = Path(cap).resolve()
    metadata = json.loads((cap / "capture.json").read_text(encoding="utf-8"))
    module = metadata.get("module")
    if module != "Client.exe" and not ("PopSmallest" in function and module == "Server.dll"):
        raise ValueError("no verified native operand profile for this image/function")
    info = inspect(cap, function, maximum, domain, overhead=overhead)
    events = keys(cap)
    seed = info["front_end_next_id"]
    candidates = [(index, event) for index, event in enumerate(events)
                  if event.get("event") == "compare" and
                  function in (event.get("function") or {}).get("strings", {}).get("0x18", "")]
    if "PopSmallest" in function:
        for index, event in candidates:
            left, right = recipe(event["a"], seed), recipe(event["b"], seed)
            names_a = {term["name"] for term in left["terms"]}
            names_b = {term["name"] for term in right["terms"]}
            if (left["constant"] == right["constant"] == 0x15 and
                    left["high"] == right["high"] == 0x01020000 and
                    "_nodes" in names_a and "_iSmallest" in names_b):
                result = inspect(cap, function, maximum, domain, index,
                                 "b-first" if module == "Client.exe" else "a-first", overhead)
                result["native_choice"] = ("Client SIB at +0x21: [ecx+ebx], byte 0x19" if module == "Client.exe"
                                           else "Server SIB at +0x26: [eax+edx], byte 0x10")
                result["scope"] = "Verified causal mapping for the recognized PopSmallest expression shape; peer safety still requires normal verification."
                return result
        raise ValueError("PopSmallest profile: recognized expression shape not found")
    if "MaybeCollideWorldModel" in function:
        terms = {}
        for _, event in candidates:
            for node in (event["a"], event["b"]):
                constants = _constants(node)
                if node.get("op") != 0x143 or constants not in ([48], [52], [56]):
                    continue
                current = recipe(node, seed)
                if any(term["name"] == "_pos2" for term in current["terms"]) and len(current["terms"]) == 2:
                    terms.setdefault(constants[0], current)
        if set(terms) != {48, 52, 56} or not terms[48]["terms"] == terms[52]["terms"] == terms[56]["terms"]:
            raise ValueError("MaybeCollide profile: recognized first matrix-row dot-product not found")
        if [terms[offset]["constant"] for offset in (48, 52, 56)] != [0x32, 0x36, 0x3A]:
            raise ValueError("MaybeCollide profile has changed expression opcodes/offsets")
        good, orders = [], []
        for k in range(maximum + 1):
            delta = k + overhead if k else 0
            fe = delta if domain in ("both", "front_end") else 0
            be = delta if domain in ("both", "back_end") else 0
            order = sorted(terms, key=lambda offset: evaluate(terms[offset], fe, be), reverse=True)
            orders.append(order)
            if order == [56, 48, 52]:
                good.append(k)
        return {"capture": str(cap), "function": function, "front_end_next_id": seed,
                "recipes": terms, "native_choice": "first matrix-row dot product: Z, X, Y (offsets 56,48,52)",
                "target_k": good, "domain_shifted": domain, "forced_include_overhead": overhead,
                "where_to_look": location(domain), "calibration_cost_examples": CALIBRATION,
                "required_id_bits": "(fold16(matrix_temp_id) XOR fold16(pos2_id)) & 0xC == 4",
                "sampled_period": period(orders), "period_scope": "0..%d; not a global proof" % maximum,
                "scope": "This predicts the specified operand group. Other groups and strict peers still require normal verification.",
                "conditions": info["conditions"]}
    raise ValueError("no verified native profile for this function; use --choice/--target or inspect potential choices")


def force(cap, metadata, function, event_index, forced_result):
    """Override one comparator result in the c2 child and report object deltas."""
    cap = Path(cap).resolve()
    events = keys(cap)
    selected = selected_keys(events, function)
    target = next((row for row in selected if row["event"] == event_index), None)
    if target is None:
        raise ValueError("event %d is not a comparison inside %r" % (event_index, function))
    state = {"index": -1, "pending": None, "hits": 0}

    def hit(proc, context, address):
        if address == state["pending"]:
            context.Eax = forced_result & 0xFFFFFFFF
            state["pending"] = None
            state["hits"] += 1
            return
        if address in (FUNCTION, COMPARE):
            state["index"] += 1
            if state["index"] == event_index:
                if address != COMPARE:
                    raise ValueError("selected event is not a comparator return")
                state["pending"] = proc.u32(context.Esp)
                proc.arm(state["pending"], oneshot=True)

    obj = c2dbg.run(cap, [FUNCTION, COMPARE], hit)
    if state["hits"] != 1:
        raise RuntimeError("expected one forced comparator return, observed %d" % state["hits"])
    original = Path(metadata.get("object", cap / "Huffman.obj"))
    if not original.is_file():
        # Lane captures predate the metadata's absolute object-path field.
        tu = metadata.get("tu", "Huffman.cpp")
        original = cap / (Path(tu).stem + ".obj")
    if not original.is_file():
        raise FileNotFoundError("original capture object not found for diagnostic comparison")
    stem = "forced-event%d-%d" % (event_index, forced_result)
    saved_obj = cap / (stem + ".obj")
    shutil.copyfile(obj, saved_obj)
    baseline = _object_functions(original)
    current = _object_functions(saved_obj)
    changes = {}
    for name in sorted(set(baseline) | set(current)):
        before, after = baseline.get(name), current.get(name)
        if before == after:
            continue
        left, right = before or b"", after or b""
        changes[name] = [[index, left[index] if index < len(left) else None,
                          right[index] if index < len(right) else None]
                         for index in range(max(len(left), len(right)))
                         if (left[index] if index < len(left) else None) !=
                            (right[index] if index < len(right) else None)]
    report = {"function": function, "event": event_index, "forced_result": forced_result,
              "hits": state["hits"], "comparison_caller": target["caller"],
              "changed_functions": sorted(changes), "differences": changes,
              "forced_object": str(saved_obj), "diagnostic_only": True}
    (cap / (stem + ".json")).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return report


def _object_functions(objpath):
    import coff
    import deltaclass
    obj = coff.CoffObj(Path(objpath).read_bytes())
    result = {}
    for name, section_index, start, end in deltaclass.obj_functions(obj):
        result.setdefault(name, obj.section_data(section_index)[start:end])
    return result


def probe(tu, module, k, at="top", source=None, tag=None):
    """Build a count-probe capture under build/c2trace/probes; never source output."""
    import vc5phase
    import c2trace
    if k < 0:
        raise ValueError("K must be nonnegative")
    if not c2trace.STUB.is_file():
        raise RuntimeError("run 'python c2trace.py build-stub' first")
    manifest, record = c2trace._find_tu(tu, module)
    original = Path(source).resolve() if source else (c2trace.ROOT / record["source"]).resolve()
    if not original.is_file():
        raise FileNotFoundError(original)
    at_name = at.replace(":", "_")
    name = "%s-%s-%s-k%d" % (Path(tu).stem, module.split(".")[0], at_name, k)
    if tag:
        if not tag or any(not (char.isalnum() or char in "-_") for char in tag):
            raise ValueError("tag may contain only letters, digits, dash and underscore")
        name += "-" + tag
    name = c2trace._safe_name(name)
    dest = c2trace.WORK / "probes" / name
    if dest.exists():
        raise FileExistsError("probe output already exists: %s" % dest)
    dest.mkdir(parents=True)
    transformed, forced_include = vc5phase._place(original.read_bytes(), at, k)
    copy = dest / original.name
    copy.write_bytes(transformed)
    env, command = vc5phase._cmdline(manifest, record, module)
    env = c2trace._capture_env(env, dest)
    include_args = []
    if forced_include:
        header = dest / "diagnostic-only.h"
        header.write_bytes(forced_include)
        include_args = ["/FI" + str(header)]
    obj = dest / (Path(tu).stem + ".obj")
    args = command + include_args + ["/B2" + str(c2trace.STUB), "/c", "/Fo" + str(obj),
                                     "/FAs", "/Fa" + str(dest) + "/", str(copy)]
    cwd = (c2trace.ROOT / record["source"]).resolve().parent
    result = c2trace.run_compiler(args, env=env, cwd=str(cwd), capture_output=True,
                                  text=True, errors="replace")
    (dest / "compile.log").write_text((result.stdout or "") + (result.stderr or ""),
                                      encoding="utf-8", errors="replace")
    metadata = {"tu": tu, "module": module, "k": k, "at": at, "source": str(original),
                "source_sha256": hashlib.sha256(original.read_bytes()).hexdigest(),
                "command": args, "returncode": result.returncode, "diagnostic_only": True}
    (dest / "capture.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    if result.returncode or not obj.is_file():
        raise RuntimeError("count-probe compile failed (exit %d); details: %s" %
                           (result.returncode, dest / "compile.log"))
    print(dest)
    return dest
