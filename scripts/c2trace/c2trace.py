"""c2trace: trace VC5 SP3 c2.exe register assignment for a Blood II TU.

Ported from blupi_recon/tools/c2trace/c2trace.py at origin/main
(bcbe197cb6fa182e51bd6a98258aa6817ab0cd3f), with Blood II build and native
image comparison integration.

Diagnostic only: traces and perturbations are run in the external compiler's
child process. They do not alter source or establish a match.

Usage (run one compiler/debugger command at a time):
  python c2trace.py build-stub
  python c2trace.py capture NAME TU [--module Client.exe|Server.dll] [--src CANDIDATE]
  python c2trace.py capture-micro NAME SOURCE
  python c2trace.py assigns NAME SYMBOL [--module Client.exe|Server.dll]
  python c2trace.py shift NAME SYMBOL [--module Client.exe|Server.dll]
  python c2trace.py map NAME SYMBOL K [K ...] [--module Client.exe|Server.dll]

TU is a unique source-name substring such as Huffman.cpp. SYMBOL is an exact
decorated name or a unique substring of a function in the captured object.
Captures, compiler objects and debugger outputs live under build/c2trace/.
"""
import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SCRIPTS = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS))
sys.path.insert(0, str(SCRIPTS / "agent"))

import c2dbg  # noqa: E402
import suites  # noqa: E402
import vc5phase  # noqa: E402
from build import run_compiler, tool, toolchain_env  # noqa: E402

WORK = ROOT / "build" / "c2trace"
STUB = WORK / "stub" / "c2stub.exe"


def _safe_name(name):
    if not name or name in (".", "..") or any(ch not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-" for ch in name):
        raise ValueError("capture NAME may contain only letters, digits, dot, underscore and hyphen")
    return name


def capture_dir(name):
    return WORK / "cap" / _safe_name(name)


def _compiler_error(label, result, log):
    text = (result.stdout or "") + (result.stderr or "")
    Path(log).write_text(text, encoding="utf-8", errors="replace")
    raise RuntimeError("%s failed (exit %d); details: %s\n%s" % (label, result.returncode, log, text[-2500:]))


def _temp_env(base):
    env = dict(base)
    tmp = WORK / "tmp"
    tmp.mkdir(parents=True, exist_ok=True)
    env["TMP"] = env["TEMP"] = str(tmp)
    return env


def build_stub():
    """Build the /B2 capture stub once with the pinned VC6 RTM toolchain."""
    if STUB.is_file():
        print(STUB)
        return
    work = STUB.parent
    work.mkdir(parents=True, exist_ok=True)
    src = HERE / "c2stub.c"
    obj = work / "c2stub.obj"
    env = _temp_env(toolchain_env("msvc6_rtm", None))
    comp = run_compiler([tool(env, "cl"), "/nologo", "/O1", "/c", "/Fo" + str(obj), str(src)],
                        env=env, cwd=str(work), capture_output=True, text=True, errors="replace")
    if comp.returncode or not obj.is_file():
        _compiler_error("VC6 c2stub compile", comp, work / "compile.log")
    link = subprocess.run([tool(env, "link"), "/nologo", "/subsystem:console", "/out:" + str(STUB),
                           str(obj), "kernel32.lib"], env=env, cwd=str(work),
                          capture_output=True, text=True, errors="replace")
    if link.returncode or not STUB.is_file():
        _compiler_error("VC6 c2stub link", link, work / "link.log")
    print(STUB)


def _find_tu(key, module=None):
    man = suites.manifest("engine", str(ROOT))
    if module:
        return vc5phase._tu(module, key)
    hits = [t for t in man.get("translation_units", []) if key.lower() in t.get("source", "").lower()]
    if len(hits) != 1:
        raise ValueError("TU %r: expected one engine translation unit, found %d: %s" %
                         (key, len(hits), [t.get("source") for t in hits[:12]]))
    if not hits[0].get("modules"):
        raise ValueError("TU %r has no image modules" % key)
    return vc5phase._tu(hits[0]["modules"][0], key)


def _capture_env(base, cap):
    env = _temp_env(base)
    env["C2STUB_OUT"] = str(cap)
    env["C2STUB_REAL"] = str(c2dbg.C2)
    return env


def _prepare_capture(name):
    if not STUB.is_file():
        raise RuntimeError("run 'python c2trace.py build-stub' first")
    cap = capture_dir(name)
    if cap.exists():
        shutil.rmtree(cap)
    cap.mkdir(parents=True)
    return cap


def _write_metadata(cap, **metadata):
    (cap / "capture.json").write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n",
                                      encoding="utf-8")


def capture(name, tu_key, src=None, module=None):
    """Capture one complete engine TU using its manifest VC5 command line."""
    man, tu = _find_tu(tu_key, module)
    module = module or tu["modules"][0]
    if module not in tu["modules"]:
        raise ValueError("%s is not a build image for %s" % (module, tu_key))
    env, base_cmd = vc5phase._cmdline(man, tu, module)
    source = Path(src).resolve() if src else (ROOT / tu["source"]).resolve()
    if not source.is_file():
        raise FileNotFoundError(source)
    cap = _prepare_capture(name)
    obj = cap / (Path(tu["source"]).stem + ".obj")
    cmd = base_cmd + ["/B2" + str(STUB), "/c", "/Fo" + str(obj), str(source)]
    compile_cwd = (ROOT / tu["source"]).resolve().parent
    result = run_compiler(cmd, env=_capture_env(env, cap), cwd=str(compile_cwd),
                          capture_output=True, text=True, errors="replace")
    (cap / "compile.log").write_text((result.stdout or "") + (result.stderr or ""),
                                     encoding="utf-8", errors="replace")
    if result.returncode or not obj.is_file():
        raise RuntimeError("VC5 TU capture compile failed (exit %d); details: %s" %
                           (result.returncode, cap / "compile.log"))
    if not (cap / "flags.txt").is_file():
        raise RuntimeError("/B2 stub did not save MSC_CMD_FLAGS; see " + str(cap / "compile.log"))
    _write_metadata(cap, name=name, mode="tu", module=module, tu=tu_key, source=tu["source"],
                    source_path=str(source), object=str(obj), modules=tu["modules"])
    print(cap)


def capture_micro(name, source):
    """Capture a standalone source using the upstream VC5 SP3 /O2 micro-TU flags."""
    if not STUB.is_file():
        raise RuntimeError("run 'python c2trace.py build-stub' first")
    source = Path(source).resolve()
    if not source.is_file():
        raise FileNotFoundError(source)
    cap = _prepare_capture(name)
    env = toolchain_env("msvc5_sp3", None)
    obj = cap / (source.stem + ".obj")
    cmd = [tool(env, "cl"), "/nologo", "/W3", "/GX", "/O2", "/ML", "/Gd", "/Gy",
           "/B2" + str(STUB), "/c", "/Fo" + str(obj), str(source)]
    result = run_compiler(cmd, env=_capture_env(env, cap), cwd=str(source.parent),
                          capture_output=True, text=True, errors="replace")
    (cap / "compile.log").write_text((result.stdout or "") + (result.stderr or ""),
                                     encoding="utf-8", errors="replace")
    if result.returncode or not obj.is_file():
        raise RuntimeError("VC5 micro capture compile failed (exit %d); details: %s" %
                           (result.returncode, cap / "compile.log"))
    if not (cap / "flags.txt").is_file():
        raise RuntimeError("/B2 stub did not save MSC_CMD_FLAGS; see " + str(cap / "compile.log"))
    _write_metadata(cap, name=name, mode="micro", module=None, source_path=str(source), object=str(obj))
    print(cap)


def resolve_symbol(symbol, names):
    """Resolve exact decorated names first, then require a unique substring hit."""
    unique = list(dict.fromkeys(names))
    exact = [name for name in unique if name == symbol]
    if len(exact) == 1:
        return exact[0]
    hits = [name for name in unique if symbol in name]
    if len(hits) == 1:
        return hits[0]
    if not hits:
        raise ValueError("no object function matches %r" % symbol)
    raise ValueError("ambiguous symbol %r: %s" % (symbol, ", ".join(hits[:20])))


def _object_functions(objpath):
    import coff
    import deltaclass
    obj = coff.CoffObj(Path(objpath).read_bytes())
    by_name = {}
    for name, secidx, start, end in deltaclass.obj_functions(obj):
        section = obj.section_data(secidx)
        by_name.setdefault(name, section[start:end])
    return by_name


def _load_capture(name, module=None):
    cap = capture_dir(name)
    meta_path = cap / "capture.json"
    if not meta_path.is_file():
        raise FileNotFoundError("capture metadata missing; run capture first: %s" % cap)
    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    actual_module = module or meta.get("module")
    if module and meta.get("module") and module != meta["module"]:
        raise ValueError("capture was compiled for %s; requested --module %s. Capture the TU for that module first." %
                         (meta["module"], module))
    return cap, meta, actual_module


def find_index(name, symbol, module=None):
    """Find the c2 compile-order function index corresponding to SYMBOL.

    The match is discovered by perturbing each c2 function's first assignment
    and observing which COFF function changes; the result is cached per capture.
    """
    cap, meta, _ = _load_capture(name, module)
    cache_path = cap / "index.json"
    cache = json.loads(cache_path.read_text(encoding="utf-8")) if cache_path.is_file() else {}
    funcs, obj = c2dbg.assigns(cap)
    base = _object_functions(obj)
    target = resolve_symbol(symbol, list(base))
    if target in cache:
        return cache[target], target
    for i in sorted(range(len(funcs)), key=lambda index: -len(funcs[index])):
        if not funcs[i]:
            break
        _, obj2 = c2dbg.assigns(cap, perturb=(i, 0, 1))
        cur = _object_functions(obj2)
        changed = [name for name, data in base.items() if cur.get(name) != data]
        if target in changed:
            cache[target] = i
            cache_path.write_text(json.dumps(cache, indent=2, sort_keys=True) + "\n", encoding="utf-8")
            return i, target
    raise ValueError("%s: no c2 function with temp assignments changes it" % target)


def cmd_assigns(name, symbol, module=None):
    i, target = find_index(name, symbol, module)
    funcs, _ = c2dbg.assigns(capture_dir(name))
    print("%s: c2 function %d, %d assignments" % (target, i, len(funcs[i])))
    for k, a in enumerate(funcs[i]):
        print("%4d %-5s %-4s op=%#x lr=%s rotor=%s pref=%s" %
              (k, a["path"], str(a["reg"] or "?"), a["op"], a["lr"], a["rotor"], a["pref"]))


def _native_rva(module, symbol, meta):
    import agentlib
    import compiler_kb

    compiler_kb.ROOT = str(ROOT)
    rva = compiler_kb._native_rvas(module).get(symbol)
    if rva is not None:
        return rva
    agentlib.configure("engine")
    man = suites.manifest("engine", str(ROOT))
    try:
        resolved = agentlib.resolve(symbol, module=module, tu_hint=meta.get("tu"), man=man)
        return resolved["modules"].get(module, {}).get("expected")
    except (ValueError, KeyError):
        return None


def _compare(cap, meta, module, symbol, obj):
    if not module:
        raise ValueError("capture is not associated with an engine module; --module cannot be inferred")
    rva = _native_rva(module, symbol, meta)
    if rva is None:
        raise ValueError("no native RVA for %s in %s (manifest/state lookup failed)" % (symbol, module))
    import scratch
    man = suites.manifest("engine", str(ROOT))
    image = suites.input_path(man["modules"][module]["image"])
    return scratch.compare(module, image, obj, symbol, rva, with_delta=False)


def cmd_shift(name, symbol, module=None):
    cap, meta, module = _load_capture(name, module)
    i, target = find_index(name, symbol, module)
    funcs, obj = c2dbg.assigns(cap)
    base = _compare(cap, meta, module, target, obj)
    if not base.get("present"):
        raise ValueError("%s is not present in the traced object" % target)
    first = base.get("first_difference")
    first_text = "" if first is None else "; first at +%#x" % first
    print("base: %s differing bytes%s; %d assignments; target image %s" %
          (base.get("differing_bytes"), first_text, len(funcs[i]), module))
    matches = []
    for k in range(len(funcs[i])):
        out = []
        for slots in (1, 2):
            _, perturbed_obj = c2dbg.assigns(cap, perturb=(i, k, slots))
            diff = _compare(cap, meta, module, target, perturbed_obj)
            count = diff.get("differing_bytes")
            if count == 0:
                matches.append((k, slots))
            out.append("+%d: %s%s" % (slots, count,
                        "  <== MATCH" if count == 0 else "" if count is not None else " (unavailable)"))
        print("%4d  " % k + "   ".join(out), flush=True)
    if matches:
        print("zero-difference shifts: " + ", ".join("assignment %d +%d" % x for x in matches))
    else:
        print("zero-difference shifts: none of %d perturbations" % (2 * len(funcs[i])))


def cmd_map(name, symbol, ks, module=None):
    try:
        import capstone
    except ImportError as exc:
        raise RuntimeError("map requires the capstone Python package") from exc
    _, target = find_index(name, symbol, module)
    i, _ = find_index(name, target, module)
    cap = capture_dir(name)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def code(perturb):
        _, obj = c2dbg.assigns(cap, perturb=perturb)
        funcs = _object_functions(obj)
        raw = funcs[target]
        return list(md.disasm(raw, 0))

    base = code(None)
    for k in ks:
        moved = code((i, k, 1))
        for a, b in zip(base, moved):
            if (a.mnemonic, a.op_str) != (b.mnemonic, b.op_str):
                print("assign %d: +%#x  %s %s  ->  %s %s" %
                      (k, a.address, a.mnemonic, a.op_str, b.mnemonic, b.op_str))
                break
        else:
            print("assign %d: no change" % k)


def build_parser():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("build-stub", help="build the /B2 capture stub with VC6 RTM")
    p = sub.add_parser("capture", help="compile a manifest TU and retain its c2 IL")
    p.add_argument("name")
    p.add_argument("tu", help="unique source-name substring, e.g. Huffman.cpp")
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    p.add_argument("--src", help="candidate TU source file; defaults to the manifest source")
    p = sub.add_parser("capture-micro", help="capture a standalone source with VC5 /O2 micro-TU flags")
    p.add_argument("name")
    p.add_argument("source")
    p = sub.add_parser("assigns", help="print assignment path, chosen register and rotor state")
    p.add_argument("name")
    p.add_argument("symbol")
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    p = sub.add_parser("shift", help="shift the temp rotor and compare against the native function RVA")
    p.add_argument("name")
    p.add_argument("symbol")
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    p = sub.add_parser("map", help="show the first instruction changed by rotor shifts")
    p.add_argument("name")
    p.add_argument("symbol")
    p.add_argument("k", nargs="+", type=int)
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    return parser


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "build-stub":
            build_stub()
        elif args.command == "capture":
            capture(args.name, args.tu, args.src, args.module)
        elif args.command == "capture-micro":
            capture_micro(args.name, args.source)
        elif args.command == "assigns":
            cmd_assigns(args.name, args.symbol, args.module)
        elif args.command == "shift":
            cmd_shift(args.name, args.symbol, args.module)
        elif args.command == "map":
            cmd_map(args.name, args.symbol, args.k, args.module)
    except (OSError, RuntimeError, ValueError) as exc:
        parser.exit(2, "c2trace: %s\n" % exc)


if __name__ == "__main__":
    main()
