"""c2trace: trace VC5 SP3 c2.exe register assignment for a Blood II TU.

Ported from blupi_recon/tools/c2trace/c2trace.py at origin/main
(bcbe197cb6fa182e51bd6a98258aa6817ab0cd3f), with Blood II build and native
image comparison integration.

Diagnostic only: traces and perturbations are run in the external compiler's
child process. They do not alter source or establish a match.

Usage (run one compiler/debugger command at a time):
  python c2trace.py build-stub
  python c2trace.py capture NAME TU [--suite engine|drivers] [--module M] [--src CANDIDATE]
  python c2trace.py capture-micro NAME SOURCE
  python c2trace.py assigns NAME SYMBOL [--suite engine|drivers] [--module M]
  python c2trace.py shift NAME SYMBOL [--suite engine|drivers] [--module M]
  python c2trace.py map NAME SYMBOL K [K ...] [--module Client.exe|Server.dll]
  python c2trace.py colour NAME SYMBOL [--suite engine|drivers] [--module M] [--json OUT]
  python c2trace.py keys NAME SYMBOL [--suite engine|drivers] [--module M]
  python c2trace.py predict NAME SYMBOL [--suite engine|drivers] [--module M] [--native-profile] [--choice N] [--max-shift N] [--domain both|front_end|back_end]
  python c2trace.py sweep NAME SYMBOL [--suite engine|drivers] [--module M] [--only-change] [--json OUT]
  python c2trace.py force NAME SYMBOL EVENT RESULT
  python c2trace.py probe TU MODULE K [--at top|end|line:N]

TU is a unique source-name substring such as Huffman.cpp. SYMBOL is an exact
decorated name or a unique substring of a function in the captured object.
Captures, compiler objects, debugger outputs, and probes live under build/c2trace/.
Colour, key, predictor, force, and count-probe results are diagnostic only.
"""
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent
ROOT = next(p for p in HERE.parents if (p / "scripts").is_dir())
SCRIPTS = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS))
sys.path.insert(0, str(SCRIPTS / "agent"))

import c2dbg  # noqa: E402
import suites  # noqa: E402
import vc5phase  # noqa: E402
from build import run_compiler, tool, toolchain_env  # noqa: E402

C2TRACE_SUITES = ("engine", "drivers")
WORK = ROOT / "build" / "c2trace"
SHARED_STUB = WORK / "stub" / "c2stub.exe"
STUB = SHARED_STUB if SHARED_STUB.is_file() else WORK / "stub" / "c2stub.exe"
c2dbg.ROOT = ROOT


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
    # OURS: build new artifacts inside the private lane; the shared stub is read-only.
    work = WORK / "stub"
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


def _find_tu(key, module=None, suite="engine"):
    man = suites.manifest(suite, str(ROOT))
    hits = [t for t in man.get("translation_units", [])
            if key.lower() in t.get("source", "").lower()
            and (module is None or module in t.get("modules", []))]
    if len(hits) != 1:
        raise ValueError("TU %r: expected one %s translation unit, found %d: %s" %
                         (key, suite,
                         len(hits), [t.get("source") for t in hits[:12]]))
    if not hits[0].get("modules"):
        raise ValueError("TU %r has no image modules" % key)
    return man, hits[0]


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


def capture(name, tu_key, src=None, module=None, suite="engine"):
    """Capture one complete suite TU using its manifest VC5 command line."""
    man, tu = _find_tu(tu_key, module, suite)
    module = module or tu["modules"][0]
    if module not in tu["modules"]:
        raise ValueError("%s is not a build image for %s" % (module, tu_key))
    # Match build_drivers.py's exact command for canonical driver captures. Keep
    # the existing diagnostic form for engine captures to preserve its behavior;
    # explicit --src candidates still need their own source path for compilation.
    exact_driver = suite == "drivers" and src is None
    env, base_cmd = vc5phase._cmdline(man, tu, module, exact=exact_driver)
    source = Path(src).resolve() if src else (ROOT / tu["source"]).resolve()
    if not source.is_file():
        raise FileNotFoundError(source)
    cap = _prepare_capture(name)
    source_bytes=source.read_bytes()
    (cap/'source-snapshot.cpp').write_bytes(source_bytes)
    obj = cap / (Path(tu["source"]).stem + ".obj")
    source_arg = Path(tu["source"]).name if exact_driver else str(source)
    cmd = base_cmd + ["/B2" + str(STUB), "/c", "/Fo" + str(obj), source_arg]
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
    _write_metadata(cap, name=name, mode="tu", suite=suite, module=module, tu=tu_key, source=tu["source"],
                    source_path=str(source), source_sha256=hashlib.sha256(source_bytes).hexdigest(),
                    object=str(obj), modules=tu["modules"],command=cmd,
                    compiler_sha256=hashlib.sha256(c2dbg.C2.read_bytes()).hexdigest())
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
    _write_metadata(cap, name=name, mode="micro", module=None, source_path=str(source),
                    object=str(obj), command=cmd,
                    compiler_sha256=hashlib.sha256(c2dbg.C2.read_bytes()).hexdigest())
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


def _load_capture(name, module=None, suite="engine"):
    cap = capture_dir(name)
    meta_path = cap / "capture.json"
    if not meta_path.is_file():
        raise FileNotFoundError("capture metadata missing; run capture first: %s" % cap)
    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    captured_suite = meta.get("suite", "engine")
    if suite and captured_suite != suite:
        raise ValueError("capture belongs to the %s suite; requested --suite %s" % (captured_suite, suite))
    actual_module = module or meta.get("module")
    if module and meta.get("module") and module != meta["module"]:
        raise ValueError("capture was compiled for %s; requested --module %s. Capture the TU for that module first." %
                         (meta["module"], module))
    return cap, meta, actual_module


def find_index(name, symbol, module=None, suite="engine"):
    """Find the c2 compile-order function index corresponding to SYMBOL.

    OURS: resolve the decorated name directly from c2's current-function symbol.
    This also handles functions whose first temp assignment is inert or absent.
    The legacy perturbation fallback remains for captures with differing names.
    """
    cap, meta, _ = _load_capture(name, module, suite)
    cache_path = cap / "index.json"
    cache = json.loads(cache_path.read_text(encoding="utf-8")) if cache_path.is_file() else {}
    names, named_obj = c2dbg.function_names(cap)
    named_functions = _object_functions(named_obj)
    target = resolve_symbol(symbol, list(named_functions))
    indices = [i for i, n in enumerate(names) if n == target]
    if len(indices) == 1:
        cache[target] = indices[0]
        cache_path.write_text(json.dumps(cache,indent=2,sort_keys=True)+'\n',encoding='utf8')
        return indices[0], target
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


def cmd_assigns(name, symbol, module=None, suite="engine"):
    i, target = find_index(name, symbol, module, suite)
    funcs, _ = c2dbg.assigns(capture_dir(name))
    print("%s: c2 function %d, %d assignments" % (target, i, len(funcs[i])))
    for k, a in enumerate(funcs[i]):
        print("%4d %-5s %-4s op=%#x lr=%s rotor=%s pref=%s" %
              (k, a["path"], str(a["reg"] or "?"), a["op"], a["lr"], a["rotor"], a["pref"]))


def _native_rva(module, symbol, meta, suite="engine"):
    import agentlib
    import compiler_kb

    agentlib.configure(suite)
    compiler_kb.ROOT = str(ROOT)
    rva = compiler_kb._native_rvas(module).get(symbol)
    if rva is not None:
        return rva
    man = suites.manifest(suite, str(ROOT))
    try:
        resolved = agentlib.resolve(symbol, module=module, tu_hint=meta.get("tu"), man=man)
        return resolved["modules"].get(module, {}).get("expected")
    except (ValueError, KeyError):
        return None


def _compare(cap, meta, module, symbol, obj, suite="engine"):
    if not module:
        raise ValueError("capture is not associated with a %s module; --module cannot be inferred" % suite)
    rva = _native_rva(module, symbol, meta, suite)
    if rva is None:
        raise ValueError("no native RVA for %s in %s (manifest/state lookup failed)" % (symbol, module))
    import scratch
    man = suites.manifest(suite, str(ROOT))
    image = suites.input_path(man["modules"][module]["image"])
    return scratch.compare(module, image, obj, symbol, rva, with_delta=False)


def cmd_shift(name, symbol, module=None, suite="engine"):
    cap, meta, module = _load_capture(name, module, suite)
    i, target = find_index(name, symbol, module, suite)
    funcs, obj = c2dbg.assigns(cap)
    base = _compare(cap, meta, module, target, obj, suite)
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
            diff = _compare(cap, meta, module, target, perturbed_obj, suite)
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


def cmd_colour(name, symbol, module=None, json_out=None, suite="engine"):
    """OURS: print measured graph register choices and SIB input order."""
    import colour
    colour.check_compiler()
    cap, meta, module = _load_capture(name, module, suite)
    index, target = find_index(name, symbol, module, suite)
    result, obj = colour.trace(cap, index, target)
    result.update(symbol=target, capture=str(cap), module=module)
    baseline = _object_functions(meta['object'])
    current = _object_functions(obj)
    result['unperturbed_functions_equal'] = baseline == current
    if baseline != current:
        raise ValueError('unperturbed debugger output differs from the captured object')
    if module:
        result['native_comparison'] = _compare(cap, meta, module, target, obj, suite)
    if json_out:
        Path(json_out).write_text(json.dumps(result,indent=2)+'\n',encoding='utf8')
    print('%s: c2 function %d; unperturbed function bytes equal' % (target,index))
    for e in result['events']:
        if e['kind']=='colour':
            scores=','.join('%s:%d'%(c2dbg.REG.get(r,r),colour.signed(e['scores'][r]))
                            for r in e['order'] if r in e['available'])
            print('COLOUR lr=%d sym=%d priority=%d reverse_tuple=%d allowed={%s} -> %s predicted=%s' %
                  (e['lr'],e['source_symbol']['id_1c'],e['priority_0c'],e['tie_40'],scores,
                   c2dbg.REG.get(e['chosen'],e['chosen']),c2dbg.REG.get(e['predicted'],e['predicted'])))
        elif e['kind']=='formation':
            def sid(o):
                return str(o['symbol']['id_1c']) if o and o.get('symbol') else '?'
            inp=e.get('input') or {}
            print('FORM tuple=%#x inputs=[%s] -> base sym=%s index sym=%s' %
                  (inp.get('tuple_op') or 0,','.join(sid(o) for o in inp.get('inputs',[])),sid(e['base']),sid(e['index'])))
        elif e['kind']=='sib':
            b,ix=e['address']['base'],e['address']['index']
            print('SIB base=%s(sym %d) index=%s(sym %d) scale=%d disp=%d -> %#04x predicted=%#04x' %
                  (c2dbg.REG.get(b['range']['id_1c'],'?'),b['symbol']['id_1c'],
                   c2dbg.REG.get(ix['range']['id_1c'],'?'),ix['symbol']['id_1c'],
                   1<<e['address']['scale_log2'],e['address']['displacement'],e['observed'],e['predicted']))
    graph=[e for e in result['events'] if e['kind']=='colour']
    sib=[e for e in result['events'] if e['kind']=='sib']
    inserts=[e for e in result['events'] if e['kind']=='queue_insert']
    expressions=[e for e in result['events'] if e['kind']=='expression_compare']
    mismatches=(sum(e['predicted']!=e['chosen'] or e['predicted_scores']!=e['scores'] for e in graph)
                +sum(e['predicted']!=e['observed'] for e in sib)
                +sum(e['predicted']!=e['observed'] for e in inserts+expressions))
    print('model: %d colour, %d SIB, %d queue insertions, %d expression comparisons, %d mismatches' %
          (len(graph),len(sib),len(inserts),len(expressions),mismatches))
    if result.get('native_comparison'):
        d=result['native_comparison']
        print('native: %s differing bytes; first=%s (diagnostic, no acceptance gate)' % (d.get('differing_bytes'),d.get('first_difference')))
    if mismatches:
        raise ValueError('decision model disagrees with trace')
    return result


def cmd_keys(name, symbol, module=None, json_out=None, refresh=False, suite="engine"):
    import counter
    cap, _, _ = _load_capture(name, module, suite)
    events = counter.keys(cap, refresh=refresh)
    result = counter.selected_keys(events, symbol)
    if not result:
        raise ValueError("no expression-key comparisons found for %r" % symbol)
    if json_out:
        Path(json_out).write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print("%d expression-key comparisons for %s" % (len(result), symbol))
    for row in result:
        print("KEY event=%d caller=%s left=%#010x right=%#010x compare=%+d" %
              (row["event"], row["caller"], row["a"]["key"], row["b"]["key"], row["result"]))
        print("    left IDs:  %s" % counter.format_ids(row["a"]))
        print("    right IDs: %s" % counter.format_ids(row["b"]))
    return result


def cmd_predict(name, symbol, module=None, native_profile=False, choice=None,
                max_shift=64, domain="both", target=None, overhead=0, json_out=None, x87_profile=False,
                suite="engine"):
    import counter
    cap, _, _ = _load_capture(name, module, suite)
    if native_profile and x87_profile:   # x87 operand-order native profiles (x87.py)
        import x87
        result=x87.native_profile(cap,symbol,max_shift,domain,overhead)
    else:
        result = (counter.native_profile(cap, symbol, max_shift, domain, overhead)
                  if native_profile else
                  counter.inspect(cap, symbol, max_shift, domain, choice, target, overhead))
    text = json.dumps(result, indent=2)
    if json_out:
        Path(json_out).write_text(text + "\n", encoding="utf-8")
    print(text)
    return result


def cmd_force(name, symbol, event, result, module=None):
    import counter
    cap, meta, _ = _load_capture(name, module)
    report = counter.force(cap, meta, symbol, event, result)
    print(json.dumps(report, indent=2))
    return report


def cmd_sweep(name, symbol, module=None, only_change=False, json_out=None, suite="engine"):
    """Force every expression-key comparison of SYMBOL in turn (result flipped) and compare the forced object
    with the shipping image. A single closing event with unequal key halves points at source shape, not context:
    the equal-cost screen (VC5-DIA-03) cannot see it. Ported from lane sonnet-lmsg (2026-10-31). Diagnostic only."""
    import counter
    sys.path.insert(0, str(ROOT / "scripts" / "agent"))
    sys.path.insert(0, str(ROOT / "scripts"))
    import agentlib as A, scratch as S, suites
    cap, meta, module = _load_capture(name, module, suite)
    A.configure(suite)
    events = counter.selected_keys(counter.keys(cap), symbol)
    if not events:
        raise ValueError("no key comparisons recorded for " + symbol)
    sym = events[0]["function"]
    man = suites.manifest(suite, str(ROOT))
    image = suites.input_path(man["modules"][module]["image"])
    rva = _native_rva(module, sym, meta, suite)
    if rva is None:
        raise ValueError("no native RVA known for " + sym)
    rows = []
    for e in events:
        for forced in ((-e["result"],) if e["result"] else (1, -1)):
            rep = counter.force(cap, meta, symbol, e["event"], forced)
            cmp = S.compare(module, image, rep["forced_object"], sym, rva, with_delta=False)
            row = {"event": e["event"], "forced": forced, "differing_bytes": cmp.get("differing_bytes"),
                   "changed_functions": rep.get("changed_functions")}
            rows.append(row)
            if not only_change or row["changed_functions"]:
                print("event %5d force %+d -> %s B  changed=%s" % (e["event"], forced, row["differing_bytes"],
                                                                   row["changed_functions"]))
                sys.stdout.flush()
    closing = [r for r in rows if r["differing_bytes"] == 0]
    print("%d events, %d forced builds, %d closing" % (len(events), len(rows), len(closing)))
    if json_out:
        Path(json_out).write_text(json.dumps(rows, indent=1) + "\n", encoding="utf-8")
    return rows


def cmd_probe(tu, module, k, at="top", source=None, tag=None):
    import counter
    return counter.probe(tu, module, k, at, source, tag)


def cmd_x87(name, symbol, module=None, json_out=None, physical_stack=False):
    import x87
    cap, _, module = _load_capture(name,module)
    if physical_stack:
        import physical
        result=physical.trace(cap,symbol)
    else:
        result=x87.trace(cap,symbol)
    result.update(capture=str(cap),module=module)
    output=Path(json_out) if json_out else cap / (('physical-' if physical_stack else 'x87-')+_safe_name(symbol)+'.json')
    output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf8')
    if result['mismatches']:
        raise ValueError('x87 model disagrees with captured inputs; evidence saved to '+str(output))
    if physical_stack and not result['physical_checks']:
        raise ValueError('physical permutation pass was not invoked for this function; no physical checks claimed')
    print('%s: %d %s checks, %d disagreements; all captured function bytes reproduced' %
          (symbol,result.get('binary_checks',result.get('physical_checks')), 'physical stack' if physical_stack else 'arithmetic lowering',result['mismatches']))
    if result.get('spill_plan_checks'):
        print('SPILL plans checked: %d' % result['spill_plan_checks'])
    for event in result['events']:
        if event.get('kind')=='binary':
            t=event['before']
            print('X87 op=%#x left kind=%d resident=%s right kind=%d resident=%s calls=%s' %
                  (t['op'],t['left']['kind'],t['left']['resident'],t['right']['kind'],
                   t['right']['resident'],event['predicted_calls']))
    print(output)
    return result


def build_parser():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("build-stub", help="build the /B2 capture stub with VC6 RTM")

    suite_modules = ("Client.exe", "Server.dll", "softsnd.dll", "ima.dll")

    def add_suite(p):
        p.add_argument("--suite", choices=C2TRACE_SUITES, default="engine",
                       help="source and image manifest suite (default: engine)")

    def add_suite_module(p):
        p.add_argument("--module", choices=suite_modules)

    p = sub.add_parser("capture", help="compile a manifest TU and retain its c2 IL")
    p.add_argument("name")
    p.add_argument("tu", help="unique source-name substring, e.g. Huffman.cpp")
    add_suite_module(p)
    add_suite(p)
    p.add_argument("--src", help="candidate TU source file; defaults to the manifest source")
    p = sub.add_parser("capture-micro", help="capture a standalone source with VC5 /O2 micro-TU flags")
    p.add_argument("name")
    p.add_argument("source")
    p = sub.add_parser("assigns", help="print assignment path, chosen register and rotor state")
    p.add_argument("name")
    p.add_argument("symbol")
    add_suite_module(p)
    add_suite(p)
    p = sub.add_parser("shift", help="shift the temp rotor and compare against the native function RVA")
    p.add_argument("name")
    p.add_argument("symbol")
    add_suite_module(p)
    add_suite(p)
    p = sub.add_parser("map", help="show the first instruction changed by rotor shifts")
    p.add_argument("name")
    p.add_argument("symbol")
    p.add_argument("k", nargs="+", type=int)
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    p = sub.add_parser("colour", help="print graph-colour scores and SIB/address-formation inputs (OURS)")
    p.add_argument("name")
    p.add_argument("symbol")
    add_suite_module(p)
    add_suite(p)
    p.add_argument("--json", dest="json_out", help="write full measured decisions and input snapshots")
    p = sub.add_parser("keys", help="trace expression-key comparisons and FE/BE symbol IDs (diagnostic)")
    p.add_argument("name")
    p.add_argument("symbol")
    add_suite_module(p)
    add_suite(p)
    p.add_argument("--json", dest="json_out")
    p.add_argument("--refresh", action="store_true", help="rerun the read-only c2 trace")
    p = sub.add_parser("x87", help="trace and model x87 arithmetic residence/reversal choices (OURS)")
    p.add_argument("name")
    p.add_argument("symbol")
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    p.add_argument("--json", dest="json_out")
    p.add_argument("--physical", action="store_true", help="trace physical stack permutations, descriptors and fxch insertion")
    for command, help_text in (
        ("pool", "trace literal-pooling eligibility, interning and initial webs"),
        ("split", "verify live-range masks and component splitting"),
        ("cut", "trace allocator pressure, cuts, adoption and rematerialization"),
        ("sched", "trace scheduling windows and replay the P5 decision model"),
        ("costs", "verify priority writes, pooled live-range read counts and block costs"),
        ("registers", "verify colour selection, temporary eviction and late saved-register demotion"),
    ):
        p = sub.add_parser(command, help=help_text)
        p.add_argument("name")
        p.add_argument("symbol")
        add_suite_module(p)
        add_suite(p)
        p.add_argument("--json", dest="json_out")
        if command == "sched":
            p.add_argument("--line-min", type=int, default=0)
            p.add_argument("--line-max", type=int, default=65535)
    p = sub.add_parser("predict", help="predict counter-sensitive expression ordering (diagnostic)")
    p.add_argument("name")
    p.add_argument("symbol")
    add_suite_module(p)
    add_suite(p)
    p.add_argument("--native-profile", action="store_true")
    p.add_argument("--x87", action="store_true", help="with --native-profile: use the x87 operand-order profile")
    p.add_argument("--choice", type=int, help="comparison event index from keys output")
    p.add_argument("--max-shift", type=int, default=64)
    p.add_argument("--domain", choices=("both", "front_end", "back_end"), default="both")
    p.add_argument("--target", choices=("a-first", "b-first"))
    p.add_argument("--overhead", type=int, default=0,
                   help="measured diagnostic symbol overhead; positive K means K+overhead")
    p.add_argument("--json", dest="json_out")
    p = sub.add_parser("force", help="override one comparison return in the c2 child process (diagnostic)")
    p.add_argument("name")
    p.add_argument("symbol")
    p.add_argument("event", type=lambda value: int(value, 0))
    p.add_argument("result", type=lambda value: int(value, 0))
    p.add_argument("--module", choices=("Client.exe", "Server.dll"))
    p = sub.add_parser("sweep", help="force every key comparison of a function in turn; report closing events")
    p.add_argument("name")
    p.add_argument("symbol")
    add_suite_module(p)
    add_suite(p)
    p.add_argument("--only-change", action="store_true")
    p.add_argument("--json", dest="json_out")
    p = sub.add_parser("probe", help="capture a TU with a diagnostic count probe")
    p.add_argument("tu")
    p.add_argument("module", choices=("Client.exe", "Server.dll"))
    p.add_argument("k", type=int)
    p.add_argument("--at", default="top", help="count-probe placement accepted by vc5phase, e.g. top, end, line:N")
    p.add_argument("--source", help="optional candidate source to probe")
    p.add_argument("--tag", help="optional safe suffix for the probe directory")
    return parser


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "build-stub":
            build_stub()
        elif args.command == "capture":
            capture(args.name, args.tu, args.src, args.module, args.suite)
        elif args.command == "capture-micro":
            capture_micro(args.name, args.source)
        elif args.command == "assigns":
            cmd_assigns(args.name, args.symbol, args.module, args.suite)
        elif args.command == "shift":
            cmd_shift(args.name, args.symbol, args.module, args.suite)
        elif args.command == "map":
            cmd_map(args.name, args.symbol, args.k, args.module)
        elif args.command == "colour":
            cmd_colour(args.name, args.symbol, args.module, args.json_out, args.suite)
        elif args.command == "keys":
            cmd_keys(args.name, args.symbol, args.module, args.json_out, args.refresh, args.suite)
        elif args.command == "x87":
            cmd_x87(args.name,args.symbol,args.module,args.json_out,args.physical)
        elif args.command in ("pool", "split", "cut", "sched", "costs", "registers"):
            import importlib
            import observe

            module_name = {"sched": "sched_trace", "costs": "costs",
                           "registers": "register_trace"}.get(args.command, args.command + "_trace")
            observer = importlib.import_module(module_name)
            options = {}
            if args.command == "sched":
                options = dict(line_min=args.line_min, line_max=args.line_max)
            result = observer.trace(args.name, args.symbol, args.module, args.suite, **options)
            observe.report(result, args.json_out, detail=("events", "trace"))
        elif args.command == "predict":
            cmd_predict(args.name, args.symbol, args.module, args.native_profile, args.choice,
                        args.max_shift, args.domain, args.target, args.overhead, args.json_out, args.x87,
                        args.suite)
        elif args.command == "force":
            cmd_force(args.name, args.symbol, args.event, args.result, args.module)
        elif args.command == "sweep":
            cmd_sweep(args.name, args.symbol, args.module, args.only_change, args.json_out, args.suite)
        elif args.command == "probe":
            cmd_probe(args.tu, args.module, args.k, args.at, args.source, args.tag)
    except (OSError, RuntimeError, ValueError) as exc:
        parser.exit(2, "c2trace: %s\n" % exc)


if __name__ == "__main__":
    main()
