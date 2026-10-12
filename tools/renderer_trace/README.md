# trace.ren: LithTech 1 renderer boundary tracer

OURS: a diagnostic tool, not part of the reconstruction, and never linked into a strict-verified unit. It forwards
the Blood II 2.1 `.ren` ABI to a real renderer and records the traffic as JSON lines. Use it for behavioural evidence
(the BEHAVIORAL class in `docs/renderer_closure.md`) and as the regression harness for new renderers. It never
modifies the game binaries. Run it only in an isolated test copy of the game, never in a play install.

## Files

| file | purpose |
|---|---|
| `trace_ren.cpp`, `trace_ren.def` | the forwarding plugin (32-bit x86 DLL named `trace.ren`) |
| `abi_check.cpp` | compiles `recon/renderer/include/lt1_port_abi.h` with modern MSVC; every `LT1P_CHECK`/`LT1P_SIZE` is a layout assertion |
| `selftest/mock_ren.cpp`, `selftest/host_test.cpp`, `selftest/trace_ren.ini` | mock renderer + mock engine exercising every forwarding hazard |
| `commands/world_smoke.txt` | example command script: load a world, enter the game, two snapshots, quit |
| `build.cmd` | builds everything into `build/renderer_trace/`; `build.cmd test` also runs the self-test |
| `../../scripts/renderer_trace.py` | `check` / `summary` / `diff` analyser |
| `../../scripts/renderer_trace_run.py` | drives one capture in a test copy of the game and restores it afterwards |

## Build and self-test

Requires the Visual Studio 2022 (or newer) C++ x86 tools.

```bash
cmd //c "tools\renderer_trace\build.cmd test"
```

The script builds `trace.ren`, `mock.ren`, `host_test.exe` and `abi_check.obj`, then runs the self-test at levels
0..3. At each level ≥ 1 it validates the log with `renderer_trace.py check --expect-selftest L`. Every level must
print `SELFTEST PASSED`.

The self-test covers:
- the Init return value;
- varargs CPrint;
- BindTexture with the renderer's +0x08 write;
- a renderer→engine callback;
- re-entry through the RenderStruct;
- UnknownFunc_5;
- a nested callback;
- the st(0) float return;
- callbacks restored after Term;
- both DLLs unloaded.

## How it forwards

1. The engine loads `trace.ren` as its renderer. RenderDLLSetup loads the target named in `trace_ren.ini` (from the
   same directory) and lets it fill the engine's RenderStruct.
2. At level ≥ 1, trace.ren saves the 34 slots and 13 callbacks and replaces each with a naked thunk. The thunk pushes
   its index and jumps to a common entry, which logs the call and transfers to the real function with the caller's
   stack untouched. Any arity works, varargs included.
3. The return value is captured by swapping the return address through a per-thread shadow stack. eax/edx and, for
   GetVarValueFloat, st(0) are preserved.
4. Term's post-hook restores the engine callbacks and releases the real renderer. The engine always follows Term
   with FreeLibrary.
5. Level 0 installs no thunks at all: it is pure pass-through.

## trace_ren.ini (`[trace]` section)

| key | default | meaning |
|---|---|---|
| `target` | `d3d.ren` | real renderer file, in trace.ren's directory (never `trace.ren`) |
| `output` | `trace_ren.jsonl` | JSONL output (relative to trace.ren's directory, or absolute) |
| `level` | 1 | 0 pass-through; 1 lifecycle and resources; 2 every call plus decoded scenes; 3 also world/object snapshots |
| `scene_every` | 1 | decode every Nth RenderScene (level ≥ 2) |
| `snapshot_every` | 300 | snapshot every Nth RenderScene (level ≥ 3); `snapshot` commands force one |
| `max_objects` | 4096 | snapshot object cap |
| `max_records` | 2000000 | stop *logging* (forwarding continues) after N records; 0 = unlimited |
| `max_fps` | 60 | frame cap after SwapBuffers (level ≥ 1); 0 = none. **Keep it at 60 for behavioural work:** the server clamps its frame time to ≥ 10 ms (Server.dll 0x42ba8), so above 100 fps the game runs faster than real time |
| `background` | 0 | 1 = swallow WM_ACTIVATEAPP(FALSE) so a capture can run behind other windows. This changes engine behaviour (no focus-loss renderer reset) and is recorded in the log; turn it off to test Alt+Tab |
| `commands` | `trace_ren_cmd.txt` | command script, run after each SwapBuffers |

The environment variable `TRACE_REN_LEVEL` overrides `level`.

## Command language

Commands run one per line after SwapBuffers. `#` starts a comment.

| command | effect |
|---|---|
| `wait MS` | pause the script for MS milliseconds |
| `waitctx [MS]` | wait until a world context exists (default timeout 120 s). **Never send keys before this**: a key on the title splash cancels `+runworld` |
| `untilscene [MS]` | press Space every 3 s until the first RenderScene (the "press a key" screen) |
| `key NAME` | post a key down/up pair: `space`, `enter`, `escape`, `tab`, arrows (`up` `down` `left` `right`), `f1` `f2` `f5` `f6` `f9` `f10`, or a single letter or digit |
| `console TEXT` | run a console string through the engine callback (for example `FogEnable 0`) |
| `mark TEXT` | write a marker record (use it to align runs) |
| `snapshot` | force a snapshot after the next RenderScene |
| `quit` | flush and post WM_CLOSE |

## One capture

Use a test copy of the game with dgVoodoo2 (the D3D6 renderers need a wrapper on Windows 10/11). The runner refuses
paths containing `blood2_test`, the user play install.

```bash
python scripts/renderer_trace_run.py /d/Prog/blood2_check d3d.ren build/renderer_trace/captures/d3d.jsonl --width 640 --height 480 --level 3 --snapshot-every 300 --seconds 240
```

The runner:
- copies `trace.ren`;
- writes the ini (`max_fps` from `--max-fps`, default 60) and the command file (default
  `commands/world_smoke.txt`);
- sets `"RenderDLL" "trace.ren"` and the resolution in `autoexec.cfg`;
- launches CLIENT.EXE with the launcher's arguments plus `+runworld`;
- waits for the script's `quit` (or kills only that process after `--seconds`);
- copies the capture out, then restores every file it touched.

For `d_ren.ren`, the runner also passes `+d_MaxFPS N +d_GameSpeedFix 0 +d_MouseFix 0`, so the engine stays vanilla.
`--windowed` makes dgVoodoo windowed for the run.

## Analysis

```bash
python scripts/renderer_trace.py check build/renderer_trace/captures/d3d.jsonl
```

```bash
python scripts/renderer_trace.py summary build/renderer_trace/captures/d3d.jsonl
```

```bash
python scripts/renderer_trace.py diff build/renderer_trace/captures/d3d.jsonl build/renderer_trace/captures/dren.jsonl
```

- `check`: per-session sequence order, call/ret pairing and nesting.
- `summary`: lifecycle, call and callback counts, texture bind/unbind balance, scenes, snapshots (with the drawn
  subset).
- `diff`: lifecycle equality, callback count differences, per-scene camera drift (median, p95, max) and scene-field
  differences, per-snapshot object counts and type histograms.

Record types: `load`, `setup`, `call`, `ret`, `scene` (decoded SceneDesc), `snapshot` (objects with type, flags,
colour, transform, the drawn flag from the +0x6c frame-code stamp, and per-type extras), `mark`, `cmd`, `cmdwait`,
`background`, `exception` (faulting module, RVA and innermost traced call), `released`, `unload`.

## Do not commit captures

Captures contain texture and world file names, object data and timings from the proprietary game. Keep them under
`build/`, which git ignores. Commit the conclusions instead (`analysis/renderer_knowledge.json`, the closure docs).
