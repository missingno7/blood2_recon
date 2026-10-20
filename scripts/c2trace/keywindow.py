#!/usr/bin/env python3
"""OURS: filter Blood II c2 key traces by cost half and event window (vc5.json VC5-DIA-03).

  python scripts/c2trace/c2trace.py keys NAME FUNC --module M        # writes build/c2trace/cap/NAME/keys.json
  python scripts/c2trace/keywindow.py NAME FUNC --equal-cost [--events A-B] [--force-results] [--json OUT]

Only comparisons whose cost (high) halves are equal can depend on symbol IDs, so only they can be TU-context
(count-window / header) decisions. Ported from blupi_recon tools/c2trace/keyforce.py `list --equal-cost --events`
by Codex lane codex-eqcost, 2026-10-20 (screen of 42 rows: docs/experiments/2026-10-20-key-context/).

Reads the immutable diagnostic capture's cap/NAME/keys.json and never alters
the compiler or any reconstructed source. Function-local event indices mirror
the Blupi keyforce interface; printed global indices are the values accepted
by Blood II's c2trace.py force command.
"""
import argparse
import csv
import json
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
DEFAULT_CAP = ROOT / "build" / "c2trace" / "cap"
DEFAULT_RESIDUES = ROOT / "candidates" / "codex-residues" / "residues.csv"
OFFSET = re.compile(r"(?:^|[\s|])(?:N|O)\s+([0-9a-fA-F]+)\s+")


def ranges(text):
    if not text:
        return None
    result = []
    for item in text.split(","):
        bounds = item.split("-", 1)
        lo = int(bounds[0], 0)
        hi = int(bounds[1], 0) if len(bounds) == 2 else lo
        if lo < 0 or hi < lo:
            raise ValueError("event windows must be nonnegative inclusive A-B ranges")
        result.append((lo, hi))
    return result


def read_residue(path, module, function):
    if not Path(path).is_file():
        return None, []
    with Path(path).open(encoding="utf-8-sig", newline="") as stream:
        rows = csv.DictReader(stream)
        for row in rows:
            if row.get("module") == module and row.get("function") == function:
                offsets = sorted({int(match.group(1), 16)
                                  for match in OFFSET.finditer(row.get("first diff", ""))})
                return row, offsets
    return None, []


def names(node):
    found = []
    if isinstance(node, dict):
        symbol = node.get("symbol")
        if isinstance(symbol, dict) and symbol.get("id") is not None:
            found.append("%s#%s[%s]" % (
                symbol.get("strings", {}).get("0x18", "<anonymous>"),
                symbol["id"], symbol.get("domain", "unknown")))
        for key, value in node.items():
            if key != "symbol":
                found.extend(names(value))
    elif isinstance(node, list):
        for value in node:
            found.extend(names(value))
    return list(dict.fromkeys(found))


def force_result_files(cap):
    result = {}
    for path in Path(cap).glob("forced-event*-*.json"):
        match = re.match(r"forced-event(\d+)-(-?\d+)\.json$", path.name)
        if match:
            result[int(match.group(1))] = json.loads(path.read_text(encoding="utf-8"))
    return result


def changed_offsets(force, function):
    if not force:
        return []
    diffs = force.get("differences", {})
    choices = [value for name, value in diffs.items()
               if function == name or function in name or name in function]
    return sorted({int(item[0]) for values in choices for item in values})


def intersects_instruction_region(changed, anchors):
    if not anchors:
        return None
    if not changed:
        return False
    # `first diff` supplies disassembler instruction starts, not lengths. Bound
    # each start conservatively by the next start and x86's 15-byte maximum.
    for start in anchors:
        later = [offset for offset in anchors if offset > start]
        end = min(start + 14, min(later) - 1 if later else start + 14)
        if any(start <= offset <= end for offset in changed):
            return True
    return False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", help="capture name under build/c2trace/cap")
    parser.add_argument("function", help="exact or unique decorated-function substring")
    parser.add_argument("--module", choices=("Client.exe", "Server.dll"),
                        help="expected module; checked against capture metadata")
    parser.add_argument("--cap-root", type=Path, default=DEFAULT_CAP)
    parser.add_argument("--residues", type=Path, default=DEFAULT_RESIDUES)
    parser.add_argument("--events", help="inclusive function-local event ranges, e.g. 0-12,30-36")
    parser.add_argument("--event-index", choices=("function", "global"), default="function")
    parser.add_argument("--equal-cost", action="store_true", help="show only equal high-half pairs")
    parser.add_argument("--force-results", action="store_true",
                        help="map existing forced-event reports to the residue instruction region")
    parser.add_argument("--json", type=Path, help="write the filtered report")
    args = parser.parse_args()

    cap = args.cap_root / args.name
    meta = json.loads((cap / "capture.json").read_text(encoding="utf-8"))
    module = meta.get("module")
    if args.module and module != args.module:
        raise ValueError("capture module is %r, requested %r" % (module, args.module))
    events = json.loads((cap / "keys.json").read_text(encoding="utf-8"))
    windows = ranges(args.events)
    force_reports = force_result_files(cap) if args.force_results else {}
    local_index = 0
    selected = []
    function_labels = set()

    for global_index, event in enumerate(events):
        if event.get("event") != "compare":
            continue
        label = (event.get("function") or {}).get("strings", {}).get("0x18", "")
        if args.function not in label:
            continue
        local = local_index
        local_index += 1
        function_labels.add(label)
        index = local if args.event_index == "function" else global_index
        if windows and not any(lo <= index <= hi for lo, hi in windows):
            continue
        left, right = event["a"]["key"], event["b"]["key"]
        equal = (left & 0xFFFF0000) == (right & 0xFFFF0000)
        if args.equal_cost and not equal:
            continue
        report = force_reports.get(global_index)
        changed = changed_offsets(report, label) if report else []
        residue, anchors = read_residue(args.residues, module, label)
        row = {
            "function_event": local,
            "global_event": global_index,
            "function": label,
            "module": module,
            "caller": hex(event.get("caller", 0)),
            "a_key": "0x%08x" % left,
            "b_key": "0x%08x" % right,
            "a_high": "0x%04x" % (left >> 16),
            "b_high": "0x%04x" % (right >> 16),
            "equal_cost": equal,
            "comparison": event.get("result"),
            "a_ids": names(event.get("a")),
            "b_ids": names(event.get("b")),
            "residue_bytes": int(residue["bytes"]) if residue else None,
            "residue_class": residue.get("class") if residue else None,
            "residue_instruction_starts": ["0x%x" % value for value in anchors],
            "force_report_present": report is not None,
            "forced_changed_offsets": ["0x%x" % value for value in changed],
            "forced_change_in_residue_instruction_region":
                intersects_instruction_region(changed, anchors),
        }
        selected.append(row)

    if not function_labels:
        raise ValueError("no comparisons found for %r" % args.function)
    result = {
        "capture": str(cap),
        "module": module,
        "function_selector": args.function,
        "functions": sorted(function_labels),
        "event_index_filter": args.event_index,
        "events_filter": args.events,
        "equal_cost_only": args.equal_cost,
        "function_comparisons": local_index,
        "selected_comparisons": len(selected),
        "equal_cost_selected": sum(row["equal_cost"] for row in selected),
        "rows": selected,
        "interpretation": "High-half inequality closes the symbol-ID/header-context path. Region attribution is only asserted after an existing single-event force changes a byte within a residue disassembly instruction span.",
    }
    output = json.dumps(result, indent=2)
    if args.json:
        args.json.write_text(output + "\n", encoding="utf-8")
    print("%d comparisons for %s; %d shown, %d equal-cost" %
          (local_index, ", ".join(sorted(function_labels)), len(selected),
           sum(row["equal_cost"] for row in selected)))
    for row in selected:
        print("local=%d global=%d caller=%s cost=%s/%s eq=%s compare=%+d ids=%s | %s force-region=%s" % (
            row["function_event"], row["global_event"], row["caller"],
            row["a_high"], row["b_high"], row["equal_cost"], row["comparison"],
            ",".join(row["a_ids"]), ",".join(row["b_ids"]),
            row["forced_change_in_residue_instruction_region"]))
    if args.json:
        print("json: %s" % args.json)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, json.JSONDecodeError) as error:
        print("error: %s" % error, file=sys.stderr)
        raise SystemExit(2)
