# Renderer knowledge closure (LithTech 1 / Blood II 2.1)

Status: closure pass of 2026-10-12. This document is the entry point for anyone building a new renderer, either a
legacy `.ren` plugin for the unmodified 32-bit `Client.exe` or the native x64/SDL3 port. It consolidates and
adjudicates the renderer knowledge in this repository. It does not start the new renderer, does not touch strict
reconstruction state, and does not claim matching progress.

| Deliverable | Location |
|---|---|
| A. Closure report (this file) plus five detailed sections | `docs/renderer_closure.md`, `docs/renderer_closure/{A..E}_*.md` |
| B. Machine-readable knowledge map (103 records, adjudications, readiness) | `analysis/renderer_knowledge.json` |
| C. Canonical port ABI header with compile-time layout checks | `recon/renderer/include/lt1_port_abi.h` (+ `tools/renderer_trace/abi_check.cpp`) |
| D. Tracing and validation tools | `tools/renderer_trace/` (trace.ren, self-test), `scripts/renderer_trace.py`, `scripts/renderer_trace_run.py`; usage in `tools/renderer_trace/README.md` |
| E. Modern renderer interface specification | `docs/renderer_modern_interface.md` |
| F. Readiness matrix and recommendation | section 9 below and `readiness` in the JSON |

## 1. How to read the evidence

Every claim carries one of these evidence classes (same labels in the JSON):

| class | meaning |
|---|---|
| STRICT | established by a function that is EXACT_MATCH / FUNCTION_MATCH_STRICT in `recon/state/<image>.tsv` |
| RELEASED | released original SDK header or game source (`assets/blood2src`, not tracked) |
| NATIVE | read directly from original instructions or data, with the instruction quoted |
| CROSS_VERSION | the same bytes or layout in another original build (B2.0, Nightmares, SDK 24.2a) |
| WRITTEN_UNPROVEN | reconstructed source that is not strict; never proof |
| BEHAVIORAL | observed at runtime with trace.ren in the isolated original game |
| SIBLING_HYPOTHESIS | AVP2/Jupiter/NOLF/Shogo sources or the independent D renderer, not confirmed natively |
| INFERENCE | reasoning; the record says what it rests on |

Closure statuses: CLOSED (settled, nothing renderer-relevant open), CLOSED_WITH_LIMITATIONS (settled for a renderer;
the listed limitation does not block, or blocks only the named target), OPEN, BLOCKED. Open issues use the six-point
format: unknown / why it matters / affected targets / already checked / experiment that resolves it / blocks now?

Images: Blood II 2.1 `Client.exe`, `Server.dll`, `d3d.ren`, `soft.ren`. RVAs are image-relative.

## 2. What was known before this pass

- `docs/seed_pass/renderer_port_abi.md` and `renderer.md` (seed-pass tables, partly MEASURED from written source),
  `docs/seed_pass/port_notes/*.md`, the reconstructed renderer (`recon/renderer`, d3d.ren largely strict), the
  reconstructed engine (`recon/engine`, render host and object manager mostly strict).
- `lt1_port_abi.h` already carried most interface layouts, with the RMode error (X3) and several gaps.
- The independent D/Vulkan renderer (`D:/Prog/LithTech-1-Renderer`) runs the game; it is a behavioural reference
  only and disagrees with native evidence in several places (A.9 #13, X1).
- There was no runtime instrumentation of the renderer boundary.

## 3. Contradictions resolved

### 3.1 Coordinator adjudications

| id | topic | conflict | resolution | evidence |
|---|---|---|---|---|
| X1 | Model directional light | D: world-fixed `normalize(0,2,1)`. E, port_notes/model.md, D renderer: camera-relative | **World-fixed.** The lighting pose is `(ViewParams+0x9c)·obj·node`, and the light is `-L` passed through `+0x9c` and then the transposed node pose, so the view rotation cancels. `+0x9c` is world→camera, `S·Rᵀ·T(−pos)`, despite the source label `m_mInvView`. CLOSED_WITH_LIMITATIONS: runtime orbit check still wanted (D open 1). | NATIVE d3d 0x1199d..0x119d6 (`push 0x100525f8` = g_ViewParams+0x9c, MatMul 0xfb60), 0x121a0..0x1227f, 0x122b5, 0x143b6..0x14621; STRICT 0x12840 |
| X2 | SharedTexture +0x00 | A: no user. B: engine used-tag | **Engine used-tag, bit 0.** The flush walks CClientMgr+0xa54, `test byte ptr [tex],1`, and frees untagged textures. Never write it. | NATIVE Client 0x2357..0x2364; STRICT 0x2340 |
| X3 | RMode layout | old header/doc: `int m_bHardware`, strings at +4/+0xcc/+0x130 | **DBOOL = char.** Strings at +0x001/+0x0c9/+0x12d, `m_Width` at +0x194, size 0x1a4 (unchanged). | NATIVE d3d 0x15d36 `mov byte ptr [ebx],1`, 0x15d46/0x15d65; Client 0x452b7 `lea esi,[ebp+1]`; RELEASED basetypes_de.h:18 |
| X4 | Frame-code cadence | D.13 "+1 per cm_Render" was readable as consecutive codes per scene | om_IncFrameCode has **two** Client callers: cm_Render 0xfd8b and sm_IterateVisList 0x5849e. The code seen by RenderScene advances by 2 (701×) or 3 (23×). **Compare for equality only.** | NATIVE call-site scan; STRICT 0x425a0, 0x58450; BEHAVIORAL |

### 3.2 Contradictions settled inside the sections

All are NATIVE- or STRICT-backed; details are in the cited section.
- **BlitRequest** is 0x14, with no +0x14 pointer (A.1 #2).
- **BindTexture** takes one argument (A.1 #3).
- **SharedTexture** is exactly 0x24, with an engine DLink at +0x0c and renderer queues at +0x18/+0x1c (A.1 #4).
- **SceneDesc +0x6c** is a u16 (A.1 5a). The tick slots are Objects, Models, Sprites, WorldModels, Particles,
  **Lighting** (not PolyGrids) (A.1 5b).
- **RenderContextInit** is one pointer (A.1 5c).
- **WorldData**: +0x00 is the transformed BSP and +0x04 the original (A.4).
- **ParticleSystem** radius is at +0x1c0 (A.6).
- **PolyGrid** indices are u16 and the dimensions are integers (A.6).
- **Sprite clipper**: 0xffffffff means no clip, and the low word is a node index (A.6).
- **AnimTracker** holds two bracket-key records, A (+0x20) and B (+0x30) (A.6, D.2).
- **Model per-face UVs** take 0x18 bytes per face (A.10 #4, D.5).
- **Engine quaternion→matrix** at Server 0x14e40 is the transposed form, like d3d.ren 0x3e1d0. The written engine
  source is wrong here (D corrections #8).
- **SURF_PANNINGSKY** is a cloud-shadow overlay, not a sky (E.1.8).
- **Fullbright** is a texture property, not a surface flag (E.1.4).

## 4. Phase results (summary; the sections hold every row and its evidence)

### Phase 1: ABI ([A_abi_fields](renderer_closure/A_abi_fields.md); 14 records, 10 CLOSED, 4 CLOSED_WITH_LIMITATIONS)
- RenderStruct (0x110) has three parts:
  - 13 engine callbacks at +0x00..+0x30;
  - data at +0x34..+0x4c (the renderer writes the memory counters at +0x40..+0x4c);
  - 34 renderer slots at +0x50..+0xd4, then engine data at +0xd8..+0x10c.
- Every slot and callback signature is settled from the STRICT engine call sites plus the renderer stack reads
  (A.3a/A.3b). All are cdecl. The float callback returns in st(0) and CPrint is varargs.
- **DBOOL rule:** where the engine tests only `al`, a renderer may return an int 0/1, but never a value whose low byte
  is 0 when it means "true".
- All interface, world, texture, object, model and sprite layouts are in the canonical header, with offset and size
  assertions. The header now covers:
  - FogTable, FastNode, WorldPortal, Attachment, Camera;
  - Model, ModelNode, ModelAnim, AnimNode, AnimKeyFrame, AnimPos;
  - Sprite, SpriteAnim, SpriteTracker, SpriteInstance;
  - full LineSystem and PolyGrid colour tables;
  - flexible TextureData mips.
- **x64 note:** every layout is 32-bit. A native port declares its own structures (A.10 #7).

### Phase 2: Lifecycle and ownership ([B_contracts_lifecycle](renderer_closure/B_contracts_lifecycle.md); 20 records)
- **Ordering.** r_InitRender (B.3.2) and r_TermRender (B.3.3) have an exact step order, both STRICT.
- **Discovery and resets.** The section covers discovery by `*.ren` enumeration (B.3.1), full and soft reset (B.3.4),
  focus loss and Alt+Tab (B.3.5), mode switches, failure paths and device loss.
- **Threading and re-entry.** There is one engine thread. Callbacks run only synchronously inside slot calls. Nothing
  guards against r_TermRender running while a slot is on the stack, so a renderer must not pump Win32 messages inside
  a slot (B-O1).
- **Ownership.** B.5 tabulates ownership per structure. B.4 lists every place d3d.ren writes engine memory.
- **Caching (B.6).** Cache by context and by SharedTexture identity. Snapshot engine data inside the slot call. Poll
  the unsignalled state.
- **Mandatory side effects (B.6.9).** Set FLAG_INTERNAL1 on drawn particle systems and polygrids. Stamp DObject +0x6c
  only with SceneDesc +0x6c. Write the device name back into the RMode.

### Phase 3: Scene, visibility, order, RT ([C_scene_visibility](renderer_closure/C_scene_visibility.md); 15 records)
- Frame codes, the viewer leaf, PVS leaf lists, the bitstream format and portal gating are covered and STRICT
  (C.1–C.2).
- **Object collection** (C.3) walks the fast-node lists from the tail and stops at the first server object. Polygrids
  come from leaf links, attachments follow their parent, and the sky list is separate.
- **Frame order** (C.7.1) has 17 steps with Z, blend and fog state per step. Queues are DLinks drawn head-first, so
  within a group the draw order is the reverse of processing order. There is no depth sort anywhere.
- **Global render state** (C.9): no alpha test, no Z bias, no depth clear, CULLMODE NONE.
- **Ordering hazards** for batching or sorting renderers are listed in C.10.
- **Feedback flag** (C.5): FLAG_INTERNAL1 drives the engine's FLAG_WASDRAWN.
- **RT classification** (C.11):
  - the static world is one immutable BLAS;
  - world models are instanced via `m_Transform`;
  - models and polygrids are refit per frame;
  - billboards, lines and the PV weapon stay raster-only;
  - invisible and sky-portal surfaces do not occlude rays.

### Phase 4: Models, animation, temporal ([D_models_temporal](renderer_closure/D_models_temporal.md); 17 records)
- **Pose evaluation.** The renderer owns it: pose builder 0x3e710 with pre-order nodes and parent·local matrices. The
  engine keeps its own copy for sockets. Both use the same transposed quaternion convention.
- **LOD.** LOD is an edge-collapse progressive mesh. LOD 0 is chosen by distance, and models beyond LODMaxDist are not
  drawn.
- **Near and far paths.** Below `+0xd8` the near path is used (per-face UVs, software back-face test); at or beyond it,
  the far path (indexed, per-vertex UVs).
- **Model lighting.**
  - The ambient term is object colour plus ModelAdd plus dynamic lights at the origin.
  - The directional term is the grid sample plus ModelDirAdd, capped at 255−A and scaled by the cloud factor.
  - A 16-step half-Lambert ramp applies, and the direction is world-fixed (X1).
- **Other model features.** Warble, env map, shadows (three world directions) and FLAG_REALLYCLOSE (near plane 0.01,
  depth bias +7) are covered with their native quirks.
- **Temporal contract** (D.13). The ABI exposes current state only. There are no reuse-safe IDs (client objects all
  have ID 0xffff) and no destroy, teleport or cut events. A legacy adapter must keep its own history.

### Phase 5: Materials, lighting, PT ([E_materials_lighting](renderer_closure/E_materials_lighting.md); 28 records)
- **Shading arithmetic.** All shading is 8-bit, display-referred and clamped. There is no linearisation. Gamma is a
  hardware colour control.
- **Light colours are signed:** each channel contributes 2c−255.
- **Lightmaps** are two-pass by default (texture × lightmap × lightScale at 1x; `Saturate` makes it 2x). Lightmaps use
  20-unit texels, at most 16×16 per poly, packed into 64×64 RGB565 pages.
- **The model light grid** is built by the engine at level load from light objects. It is not stored in the file.
- **Remaining material behaviour:**
  - the blend and render-state table (E.1.13);
  - the panning cloud-shadow and fog-layer pans;
  - fullbright via palette indices 246..255;
  - signed dynamic lightmap rebuilds.
- **A normalised material description** is proposed in E.1.14.
- **Path tracing.** The original data does not contain physically meaningful lights. A calibrated mapping is open
  (E-open-10), so PT is an extension, not a faithful mode.

## 5. Phase 6: tracing tools and executed tests

### 5.1 Tools
- **trace.ren** (`tools/renderer_trace/trace_ren.cpp`) is a forwarding renderer. The engine loads it as its `.ren`; it
  loads the real renderer named in `trace_ren.ini` and forwards all 34 slots and 13 callbacks. Each slot and callback
  goes through an x86 thunk that pushes its index and jumps to a common entry. The return address is swapped through a
  per-thread shadow stack, so the design needs no arity table:
  - varargs CPrint and st(0) float returns pass through untouched;
  - re-entry through the RenderStruct works;
  - engine callbacks are restored at Term's return, and the real renderer is freed there.

  Logging levels:
  - level 0 is pure pass-through;
  - level 1 logs lifecycle and resources;
  - level 2 logs every call and fully decoded scenes;
  - level 3 adds world and object snapshots after RenderScene (fast-node walk, a drawn flag from the +0x6c stamp,
    polygrids via leaves).

  It also provides:
  - an optional frame cap (`max_fps`, default 60);
  - a command script (wait, key, console, mark, snapshot, untilscene, quit);
  - an opt-in background mode;
  - a crash filter that records the faulting module, RVA and innermost traced call.
- **Self-test** (`selftest/`): a mock renderer plus a mock engine that exercise every forwarding hazard.
- **`scripts/renderer_trace.py`:**
  - `check` validates sequence order and call/ret pairing, and runs the self-test expectations;
  - `summary` prints lifecycle, call counts, textures, scenes and snapshots;
  - `diff` compares two captures: lifecycle, callback counts, per-scene camera drift and scene fields, and the
    per-snapshot object sets.
- **`scripts/renderer_trace_run.py`** drives one capture in an isolated copy of the game. It never touches the user's
  play install and never modifies binaries. It sets the frame cap, writes the ini and command file, launches the game
  with launcher-equivalent arguments, and restores every touched file afterwards.

### 5.2 Tests executed (all passed)

| test | result |
|---|---|
| `tools\renderer_trace\build.cmd test`: builds trace.ren, mock.ren, host_test and abi_check (all header layout assertions), then the self-test at levels 0..3 | SELFTEST PASSED at every level; `renderer_trace.py check` OK |
| d3d.ren capture, level 3, 60 fps cap, `worlds\04_steamtunnels` (292,678 records) | check OK (145,960 call/ret pairs) |
| d_ren.ren capture, same script (174,582 records) | check OK |
| `renderer_trace.py diff` of the two | lifecycle identical, 725 vs 725 scenes, snapshot object counts and types identical |
| Repeat d3d.ren capture with the final trace.ren build, diffed against the first | lifecycle identical, 725 vs 725 scenes; every snapshot has identical object counts and types **and identical drawn counts** (59/55/53/37/37) |

### 5.3 Runtime findings (BEHAVIORAL; the JSON records are `T.*`)

1. **Lifecycle.** The sequence is RenderDLLSetup → Init → CreateContext (at world load) → 725 RenderScene →
   DeleteContext → Term, then release.
   - Init registers d3d.ren's console variables through 77 RunConsoleString callbacks.
   - GetSupportedModes is not called when a mode is configured.
   - The d_ren sequence is identical.
2. **Textures.** There were 383 BindTexture/UnbindTexture pairs. Each bind triggers exactly one GetTexture and one
   FreeTexture callback: the renderer uploads the texture and releases the engine copy.
3. **Frame grammar.**
   - 834 SwapBuffers, 833 Clear and 818 Start3D/End3D pairs.
   - Gameplay renders exactly one DRAWMODE_NORMAL RenderScene per presented frame; 109 loading frames have none.
   - No RenderScene runs outside Start3D/End3D.
   - UnknownFunc_5 runs 9 times per RenderScene under d3d.ren and never under d_ren.
4. **Visibility.**
   - Snapshots after RenderScene found 92/86/82/61/61 client objects, of which 59/55/53/37/37 were stamped as drawn.
   - Every drawn object has FLAG_VISIBLE, and none is a sky object.
   - The frame code advances by 2 or 3 per scene (X4).
   - d_ren does not stamp +0x6c, so it does not use the native collector. This is allowed: B.6.9 requires "only
     SceneDesc +0x6c", not stamping.
5. **Differential.** d_ren never calls UnknownFunc_5, the palette callbacks or CPrint. It polls GetConsoleVar about
   30.9k times, against 177 for d3d.ren. Camera drift between runs has a median of 0.39 units, because the simulation
   uses wall-clock frame time.
6. **Game speed.** The server clamps its frame time to [0.01, 0.2] s (NATIVE Server 0x42ba8/0x42bac), so above
   100 fps the simulation runs fast. The first, uncapped capture ran at a mean 4 ms frame time and is superseded.
   **Every behavioural capture must be frame-capped (60 fps)**, and comparisons must state the cap.

### 5.4 Behavioural tests not yet run
- Alt+Tab or focus loss (needs background=0), video mode switch, level change, menus with interface models,
  cutscenes.
- Model-light orbit (X1).
- A D3D state capture of a translucent draw (C O3).
- Fog depth basis (C O7).
- Per-object replay of the reconstructed walker against the stamped set (C.6).

Each is listed with its experiment in the JSON `open_questions`.

## 6. Phase 7: modern interface
See `docs/renderer_modern_interface.md`. It covers:
- a legacy adapter and a native frontend over one normalised, engine-pointer-free scene API;
- stable handles with generations, and explicit invalidation;
- temporal, RT and PT inputs;
- what cannot be had through the `.ren` ABI.

## 7. Structures and semantics corrected in this pass
- **`lt1_port_abi.h`.** RMode (X3); SceneDesc tick names and the u16 frame-code assertion; RenderContextInit size;
  MainWorld `m_FogTable` struct and `+0x9c m_pLightmapStream`; SharedTexture full layout and size (X2);
  TextureData `m_nSections`, `m_pSections` and flexible mips; the AnimTracker bracket records (`LT1AnimPos`); and the
  new structures listed in phase 1.
- **trace.ren** now reads the bracket records under their corrected names.
- **Seed docs.** `docs/seed_pass/renderer_port_abi.md` and `docs/seed_pass/port_notes/model.md` carry a pointer to this
  closure. Their superseded rows are listed in A.9, B.8, C "Corrections", D "Corrections" and E.5. They are corrected
  by reference rather than rewritten, so the frozen history stays readable.
- **Recorded only, not edited (strict or unproven source must not be hand-edited):**
  - misleading labels in reconstructed renderer source: ViewParams `m_mInvView`/`m_mView`, `ours_Model*` LOD names,
    and the console-variable globals (D corrections #2, #4–#6);
  - `servermgr_lt1.h:438` WorldData naming;
  - `de_world_lt1.h` MainWorld +0x9c/+0xc8;
  - `ClientMgr.cpp:146` tick name;
  - the written engine `quat_ConvertToMatrix` form.

## 8. Open issues and blockers (consolidated)

Every OPEN item is attached to a CLOSED_WITH_LIMITATIONS record. **No record is OPEN or BLOCKED as a whole.** Items
that block a target now:

| id | unknown | blocks | resolves |
|---|---|---|---|
| C O3 | hardware texture-alpha source for translucent groups (1555 format, ALPHAOP MODULATE) | classic translucent parity | D3D state + texture capture of one translucent draw (the trace.ren hooks stop at the .ren boundary; needs a D3D-level capture under the wrapper) |
| B-O1 | which Vulkan/WSI calls inside slots can dispatch WM_ACTIVATEAPP | legacy plugin robustness (design rule, not knowledge) | rule: no message pumping inside slots; test Alt+Tab under trace.ren with background=0 |
| E-open-10 / E-open-7 | lamp → physical light mapping; unfitted bake parameters | a *faithful* PT mode | offline fit over all shipped levels |

Non-blocking items, each with its experiment, are in the section tables: A.10, B.9, C "Open issues", D "Open issues",
E.6.

## 9. Readiness matrix (deliverable F)

| target | verdict | basis | conditions |
|---|---|---|---|
| legacy_plugin (.ren for unmodified Client.exe) | **READY** | All slots, callbacks and interface layouts are closed and asserted. trace.ren reproduces the lifecycle with the real Client.exe and two different renderers. | DBOOL rule; never write engine-owned fields; no message pumping in slots; u16 frame codes compared for equality only |
| classic (d3d.ren-faithful look) | **CONDITIONALLY READY** | Frame order, states, visibility, lighting and materials are specified from STRICT/NATIVE evidence. Runtime visible sets obey the rules. | C O3 translucent alpha; X1 runtime check; unproven sprite and model bodies specified natively; fog basis |
| x64 (native SDL3 port) | **CONDITIONALLY READY** | The normalised interface is defined and every input it needs is known. | Depends on the reconstructed engine linking natively. Structures are re-declared for 64-bit. |
| temporal (TAA/DLSS) | **CONDITIONALLY READY** | Per-frame data is enumerated (D.13). There is one gameplay scene per frame. | The legacy path infers identity and cuts heuristically; the native path supplies IDs and events; menus and cutscenes are not yet traced |
| rt | **CONDITIONALLY READY** | Classification and ray-visibility rules are in C.11. | Off-PVS objects may be stale; LOD topology changes; camera-relative objects need proxies |
| pt | **NOT READY as a faithful mode** | Lighting is baked and display-referred, with signed lights. | Calibration (E-open-7/10). Available as a non-faithful extension. |

**Recommendation: CONDITIONALLY READY.**
- Implementation of the C++20/Vulkan renderer can start now with the legacy-plugin frontend and the classic mode,
  against this knowledge base and the canonical header.
- trace.ren serves as the regression harness: run `renderer_trace.py diff` against d3d.ren captures at a 60 fps cap.
- Classic translucent parity is not signed off until the C O3 capture exists. The model-light orbit check (X1) is
  needed before the shading is signed off.
- Path tracing ships as an explicitly non-faithful option.

## 10. Constraints honoured in this pass
- No new renderer was implemented.
- No reconstructed engine or gameplay code was edited.
- No strict state, manifest or provenance file was touched.
- No original binary was patched. The original game ran only in the isolated test copy, through trace.ren and
  dgVoodoo2.
- Captures (which contain proprietary content such as texture names and world data) stay under the ignored `build/`
  and are not committed.
- Speculative names are labelled as ours. Sibling and D-renderer behaviour is marked SIBLING_HYPOTHESIS wherever it is
  not natively confirmed.
