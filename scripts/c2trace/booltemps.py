"""Classify VC5 SP3 SETcc temporary register routes in Blood II captures (vc5.json VC5-RA-16).

  python -B scripts/c2trace/booltemps.py CAPNAME [CAPNAME ...] [--out FILE] [--debug]

Captures come from `c2trace.py capture NAME TU --module M`; rows (route pref | rotor | rotor-skip | first |
rotor-neutral-unclassified, rotor before/after, consumers, compare-input kind, native register agreement) are
written to build/c2trace/booltemps.jsonl by default. Ported from blupi_recon tools/c2trace/booltemps.py
(claude/final-blockers) by Codex lane codex-booltemps, 2026-10-19 (census: candidates/codex-booltemps/REPORT.md).
Under Server.dll /O1 the rotor flag 0x48fb60 is 0, so temps route `first`.

OURS: diagnostic only. This port reads captured IL and replays the pinned c2
compiler. It does not change game sources or establish a strict match.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
WORK = ROOT / "build" / "c2trace"
sys.path.insert(0, str(ROOT / "scripts" / "c2trace"))
sys.path.insert(0, str(ROOT / "scripts"))
import c2dbg  # noqa: E402
import c2trace  # noqa: E402
from c2dbg import ASSIGN, FUNC_MARK, REG, ROTOR, ROTOR_LIST, SET  # noqa: E402

PREF_FROM, PREF_INTO, PREF_CLR, PREF_TUPLE = 0x42ACF4, 0x42B051, 0x42AFE5, 0x42AFDB
SETCC = 271
CAPS = ROOT / "build" / "c2trace" / "cap"
STATUS_FILE = ROOT / "analysis" / "engine_recon_status.json"


def _chain(p, head, off=0, limit=512):
    seen = set()
    while head and head not in seen and len(seen) < limit:
        seen.add(head)
        yield head
        try:
            head = p.u32(head + off)
        except OSError:
            return


def _reg(ptr):
    return REG.get((ptr - ROTOR_LIST) // 4 + 1) if ptr >= ROTOR_LIST else None


def _name(p):
    try:
        sy = p.u32(p.u32(0x48FB48))
        return p.rd(p.u32(sy + 24), 256).split(b"\0", 1)[0].decode("ascii", "replace")
    except Exception:
        return "?"


def _operand_kind(p, operand):
    """Best-effort c2 operand tag summary; field interpretation stays explicit."""
    try:
        tag = p.rd(operand + 8, 1)[0]
        payload = p.u32(operand + 0x18)
        # IL operand tags observed in the inherited classifier: 1 is a range
        # reference; 7 with a zero payload is an integer literal zero.
        if tag == 7:
            return "immediate", {"tag": tag, "value": payload}
        if tag == 1:
            lr_kind = p.rd(payload + 8, 1)[0] if payload else None
            # Live-range metadata distinguishes an address/frame base only in
            # compiler-owned descriptors; do not infer memory from this alone.
            return "range", {"tag": tag, "lr": p.u32(payload + 0x1C) if payload else None,
                             "lr_tag": lr_kind}
        return "other", {"tag": tag, "payload": payload}
    except Exception as exc:
        return "unknown", {"error": str(exc)}


def _setcc_for(p, t, lr):
    """Find the nearby SETcc tuple that writes the zeroed result range."""
    for n in _chain(p, p.u32(t), 0, 8):
        if p.u32(n + 4) != SETCC:
            continue
        for u in _chain(p, p.u32(n + 0x1C), 0, 8):
            if p.rd(u + 8, 1)[0] == 1 and p.u32(u + 0x18) == lr:
                return n
    return None


def _expression_uses_lr(p, root, lr, max_nodes=96):
    """Walk c2 expression nodes and linked operand lists for a range reference."""
    pending, seen = [root], set()
    while pending and len(seen) < max_nodes:
        node = pending.pop()
        if not node or node in seen:
            continue
        seen.add(node)
        try:
            if p.u32(node + 0x14) == lr or p.u32(node + 0x18) == lr:
                return True
            operands = p.u32(node + 0x1C)
            for operand in _chain(p, operands, 0, 16):
                tag = p.rd(operand + 8, 1)[0]
                left, right = p.u32(operand + 0x18), p.u32(operand + 0x1C)
                if tag == 1 and left == lr:
                    return True
                if tag == 11:
                    pending.extend((left, right))
        except OSError:
            continue
    return False


def _tuple_outputs(p, t):
    values = []
    for operand in _chain(p, p.u32(t + 0x1C), 0, 16):
        try:
            tag = p.rd(operand + 8, 1)[0]
            lr = p.u32(operand + 0x18) if tag == 1 else None
            reg = None
            if lr:
                pref = p.u32(lr + 0x2C)
                reg = REG.get(p.u32(pref + 0x1C)) if pref else None
            values.append({"tag": tag, "range": p.u32(lr + 0x1C) if lr else None,
                           "register": reg})
        except OSError:
            continue
    return values


def _consumers(p, setcc_tuple, lr):
    """Read uses from the IL expression graph after SETcc.

    An assignment tuple with output tag 2 is treated as a memory store; tag 1
    is a range copy. Other opcodes are kept numeric until a source or native
    instruction establishes their meaning.
    """
    found = []
    start = p.u32(setcc_tuple)
    for t in _chain(p, start, 0, 512):
        op = p.u32(t + 4)
        line = p.u32(t + 0x10) & 0xFFFF
        if not _expression_uses_lr(p, p.u32(t + 0x18), lr):
            continue
        outputs = _tuple_outputs(p, t)
        if op == 1:
            if any(x["tag"] == 2 for x in outputs):
                kind = "memory-store"
            elif any(x["tag"] == 1 for x in outputs):
                kind = "return" if any(x.get("range") == 1 for x in outputs) else "copy-to-range"
            else:
                kind = "assignment-use-unresolved"
        elif op == 14:
            kind = "call-argument-or-push"
        else:
            kind = "tuple-use"
        found.append({"kind": kind, "op": op, "line": line, "outputs": outputs})
        # In the C2 linked tuple order the first source-expression use follows
        # the SETcc definition. Later graph edges can reach unrelated blocks;
        # keep the direct consumer as the reliable classification boundary.
        break
    return found


def _source_location(meta, symbol, c2_line):
    source = Path(meta.get("source_path", ""))
    try:
        lines = source.read_text(encoding="cp1252", errors="replace").splitlines()
    except OSError:
        return None, ""
    match = re.match(r"\?([^@]+)(?:@([^@]+))?", symbol)
    name = match.group(1) if match else symbol
    owner = match.group(2) if match else None
    patterns = ([re.compile(r"\b" + re.escape(owner) + r"\s*::\s*" + re.escape(name) + r"\s*\(")]
                if owner else [])
    patterns.append(re.compile(r"\b" + re.escape(name) + r"\s*\("))
    for pattern in patterns:
        for i, line in enumerate(lines):
            if not pattern.search(line):
                continue
            tail = "\n".join(lines[i:min(i + 16, len(lines))])
            brace, semi = tail.find("{"), tail.find(";")
            if brace < 0 or (semi >= 0 and semi < brace):
                continue
            body_line = i + tail[:brace].count("\n") + 1
            source_line = body_line + c2_line - 1
            text = lines[source_line - 1].strip() if 0 < source_line <= len(lines) else ""
            return source_line, text
    return None, ""


def _disassemble(obj):
    exe = shutil.which("objdump") or r"C:\msys64\mingw64\bin\objdump.exe"
    if not Path(exe).is_file():
        return {}
    result = subprocess.run([exe, "-d", str(obj)], capture_output=True, text=True,
                            errors="replace", check=False)
    if result.returncode:
        return {}
    functions, current = {}, None
    label_re = re.compile(r"^[0-9a-fA-F]+ <(.+)>:$")
    insn_re = re.compile(r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{2}\s+)+\s*([A-Za-z][A-Za-z0-9.]*)\s*(.*)$")
    for line in result.stdout.splitlines():
        label = label_re.match(line.strip())
        if label:
            name = label.group(1)
            # GNU objdump emits local branch labels as separate symbols. Keep
            # their instructions with the enclosing function so SETcc order
            # and nearby uses remain visible.
            if name.startswith("$L"):
                continue
            current = name
            functions.setdefault(current, [])
            continue
        if current is None:
            continue
        insn = insn_re.match(line)
        if insn:
            functions[current].append((int(insn.group(1), 16), insn.group(2).lower(), insn.group(3).strip()))
    return functions


def _asm_facts(instructions):
    setcc = []
    byte_to_full = {"al": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx"}
    for i, (offset, mnemonic, operands) in enumerate(instructions):
        if not mnemonic.startswith("set"):
            continue
        dest = re.search(r"%(al|bl|cl|dl)\b", operands)
        if not dest:
            setcc.append({"offset": hex(offset), "instruction": mnemonic + " " + operands,
                          "destination": None, "compare_input_kind": "unknown", "compare": None,
                          "_instruction_index": i})
            continue
        prior = next(((m, o) for _, m, o in reversed(instructions[max(0, i - 12):i])
                      if m.startswith("cmp") or m.startswith("test") or "cmps" in m or
                      "cmps" in o or "scas" in m), (None, None))
        kind = "unknown"
        if prior[0]:
            ops = prior[1]
            memory = re.findall(r"(?:[-+]?0x[0-9a-fA-F]+|[-+]?\d+)?\(%([a-z0-9]+)\)", ops)
            if memory or "cmps" in prior[0] or "cmps" in ops or "scas" in prior[0]:
                kind = "frame" if any(reg in ("ebp", "esp") for reg in memory) else "memory-with-base"
            elif "$" in ops:
                kind = "immediate"
            elif re.search(r"%[a-z]{2,3}", ops):
                kind = "register"
        setcc.append({"offset": hex(offset), "instruction": mnemonic + " " + operands,
                      "destination": byte_to_full[dest.group(1)],
                      "compare_input_kind": kind,
                      "compare": (prior[0] + " " + prior[1]) if prior[0] else None,
                      "_instruction_index": i})
    return setcc


def _native_store_after(instructions, asm):
    """Find a direct store of this SETcc result when tuple output is opaque."""
    index = asm.get("_instruction_index")
    register = asm.get("destination")
    if index is None or not register:
        return None
    byte = {"eax": "al", "ebx": "bl", "ecx": "cl", "edx": "dl"}[register]
    for offset, mnemonic, operands in instructions[index + 1:index + 9]:
        fields = [part.strip() for part in operands.split(",", 1)]
        if mnemonic.startswith("mov") and len(fields) == 2:
            source, destination = fields
            if source in ("%" + register, "%" + byte) and "(" in destination and ")" in destination:
                return {"kind": "memory-store", "native_offset": hex(offset),
                        "native_instruction": mnemonic + " " + operands}
        # Flag-only operations can sit between SETcc and its materialization.
        if mnemonic.startswith(("call", "ret", "j")):
            break
    return None


def run(capdir: Path):
    state = {"rows": [], "pending": None, "prefs": {}, "cur_tuple": None}

    def on_watch(p, ctx, index):
        pending = state["pending"]
        if pending is not None:
            pending["rotor_written"] = True

    def hit(p, ctx, addr):
        if addr == FUNC_MARK:
            state["pending"] = None
            state["cur_tuple"] = None
            return
        if addr == PREF_TUPLE:
            state["cur_tuple"] = p.u32(ctx.Esp + 0x10)
            return
        if addr in (PREF_FROM, PREF_INTO, PREF_CLR):
            lr = ctx.Esi if addr == PREF_FROM else ctx.Ebp
            t = state["cur_tuple"] if addr != PREF_FROM else p.u32(ctx.Esp + 0x10)
            reg = REG.get(p.u32(ctx.Ecx + 0x1C)) if addr != PREF_CLR else None
            info = {"rule": {PREF_FROM: "from", PREF_INTO: "into", PREF_CLR: "clear"}[addr],
                    "reg": reg}
            if t:
                info.update(op=p.u32(t + 4), line=p.u32(t + 0x10) & 0xFFFF)
            entries = state["prefs"].setdefault(lr, [])
            if info["rule"] == "clear" or not entries or entries[-1].get("done"):
                entries.clear()
            entries.append(info)
            return
        if addr == ASSIGN:
            t = ctx.Edx
            lr = p.u32(ctx.Ecx + 0x18)
            state["pending"] = None
            if p.u32(t + 4) != 1:
                return
            src = p.u32(t + 0x18)
            if not src or p.rd(src + 8, 1)[0] != 7 or p.u32(src + 0x18) != 0:
                return
            setcc_tuple = _setcc_for(p, t, lr)
            if not setcc_tuple:
                return
            pref = p.u32(lr + 0x2C)
            ptr = p.u32(ROTOR)
            prefs = [dict(x) for x in state["prefs"].get(lr, [])]
            state["pending"] = {
                "function": _name(p),
                "line": p.u32(t + 0x10) & 0xFFFF,
                "lr": p.u32(lr + 0x1C),
                "rotor_pointer_before": hex(ptr),
                "rotor_register_before": _reg(ptr),
                "rotor_enabled": bool(p.u32(0x48FB60)),
                "rotor_written": False,
                "preference_register": REG.get(p.u32(pref + 0x1C)) if pref else None,
                "preference_events": prefs,
                "setcc_tuple": setcc_tuple,
                "result_lr_address": lr,
            }
            for x in state["prefs"].get(lr, []):
                x["done"] = True
            return
        if addr == SET and state["pending"] is not None:
            row = state["pending"]
            state["pending"] = None
            row["register"] = REG.get(ctx.Ecx, ctx.Ecx)
            after = p.u32(ROTOR)
            row["rotor_pointer_after"] = hex(after)
            row["rotor_register_after"] = _reg(after)
            row["rotor_write_observed"] = row.pop("rotor_written")
            row["rotor_advanced"] = int(row["rotor_pointer_before"], 16) != after
            pref = row["preference_register"]
            if pref and pref == row["register"]:
                row["route"] = "pref"
            elif not row["rotor_write_observed"]:
                row["route"] = "first" if not row["rotor_enabled"] else "rotor-neutral-unclassified"
            elif row["register"] == row["rotor_register_before"]:
                row["route"] = "rotor"
            else:
                row["route"] = "rotor-skip"
            row["consumers"] = _consumers(p, row["setcc_tuple"], row["result_lr_address"])
            for pref_event in row["preference_events"]:
                if pref_event["rule"] == "into":
                    row["consumers"].append({"kind": "copy-into-register-range",
                                             "register": pref_event.get("reg"),
                                             "preference_rule": "0x42b051",
                                             "tuple_op": pref_event.get("op"),
                                             "line": pref_event.get("line")})
            row.pop("setcc_tuple", None)
            row.pop("result_lr_address", None)
            state["rows"].append(row)
            state["pending"] = None

    obj = c2dbg.run(capdir, [FUNC_MARK, PREF_TUPLE, PREF_FROM, PREF_INTO, PREF_CLR, ASSIGN, SET], hit,
                    watch=(ROTOR,), on_watch=on_watch)
    return state["rows"], obj


def _strict_statuses(module):
    data = json.loads(STATUS_FILE.read_text(encoding="utf-8"))
    out = {}
    for row in data.get(module, {}).get("results", []):
        out[row["func"]] = row.get("status", "UNKNOWN")
    return out


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("captures", nargs="+", help="capture names under build/c2trace/cap")
    parser.add_argument("--out", default=str(WORK / "booltemps.jsonl"))
    parser.add_argument("--debug", action="store_true", help="print all row details")
    args = parser.parse_args(argv)
    output = Path(args.out)
    output.parent.mkdir(parents=True, exist_ok=True)
    for name in args.captures:
        capdir = CAPS / name
        meta_path = capdir / "capture.json"
        if not meta_path.is_file():
            parser.error("missing capture metadata: %s" % meta_path)
        meta = json.loads(meta_path.read_text(encoding="utf-8"))
        statuses = _strict_statuses(meta.get("module", "Client.exe"))
        rows, traced_obj = run(capdir)
        captured_obj = Path(meta["object"])
        captured_functions = c2trace._object_functions(captured_obj)
        traced_functions = c2trace._object_functions(traced_obj)
        if captured_functions != traced_functions:
            raise RuntimeError("unperturbed c2 replay differs from captured object: %s" % name)
        disassembly = _disassemble(traced_obj)
        by_function = {}
        for row in rows:
            by_function.setdefault(row["function"], []).append(row)
        for symbol, function_rows in by_function.items():
            asm_rows = _asm_facts(disassembly.get(symbol, []))
            for i, row in enumerate(function_rows):
                source_line, construct = _source_location(meta, symbol, row["line"])
                row["source_line"] = source_line
                row["source_construct"] = construct
                asm = asm_rows[i] if i < len(asm_rows) else None
                row["native_setcc"] = asm
                if asm:
                    native_store = _native_store_after(disassembly.get(symbol, []), asm)
                    if native_store and any(c.get("kind") == "assignment-use-unresolved"
                                            for c in row.get("consumers", [])):
                        row["consumers"] = [native_store]
                        row["consumer_decode"] = "Traced object disassembly fallback: direct store of the SETcc result; IL output tag was unresolved."
                    asm.pop("_instruction_index", None)
                    row["native_register_agreement"] = asm["destination"] == row["register"]
                    row["compare_input_kind"] = asm["compare_input_kind"]
                    row["compare_instruction"] = asm["compare"]
                else:
                    row["native_register_agreement"] = None
                    row["compare_input_kind"] = "unknown"
                    row["compare_instruction"] = None
                row.setdefault("consumer_decode", "IL expression graph after SETcc; op=1 output tag 2 => memory store, tag 1 => range copy")
        retained = []
        if output.is_file():
            for line in output.read_text(encoding="utf-8").splitlines():
                try:
                    old = json.loads(line)
                except json.JSONDecodeError:
                    continue
                if old.get("capture") != name:
                    retained.append(old)
        for row in rows:
            row.update(capture=name, tu=meta.get("tu"), tu_source=meta.get("source"),
                       module=meta.get("module"), strict_status=statuses.get(row["function"], "NOT_IN_STATUS"),
                       source_sha256=meta.get("source_sha256"))
            retained.append(row)
        output.write_text("".join(json.dumps(row, sort_keys=True) + "\n" for row in retained),
                          encoding="utf-8")
        if True:
            scope_path = output.with_name(output.stem + "-scope.jsonl")
            scope_rows = []
            if scope_path.is_file():
                for line in scope_path.read_text(encoding="utf-8").splitlines():
                    try:
                        old = json.loads(line)
                    except json.JSONDecodeError:
                        continue
                    if old.get("capture") != name:
                        scope_rows.append(old)
            scope_rows.append({"capture": name, "tu": meta.get("tu"), "source": meta.get("source"),
                               "module": meta.get("module"), "functions": len(captured_functions),
                               "setcc_rows": len(rows), "source_sha256": meta.get("source_sha256")})
            scope_path.write_text("".join(json.dumps(row, sort_keys=True) + "\n" for row in scope_rows),
                                  encoding="utf-8")
        route_counts = {k: sum(r["route"] == k for r in rows)
                        for k in ("pref", "rotor", "rotor-skip", "first", "rotor-neutral-unclassified")}
        print("%s: %d functions, %d SETcc rows %s; replay identical" %
              (name, len(captured_functions), len(rows), route_counts), flush=True)
        for row in rows:
            if args.debug or row["route"] != "rotor":
                print(json.dumps(row, sort_keys=True), flush=True)


if __name__ == "__main__":
    main()
