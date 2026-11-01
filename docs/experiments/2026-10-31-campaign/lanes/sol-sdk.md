# SDK near-miss handoff — sol-sdk, 2026-11-01

STATUS: partial. Two of four target TUs have strict-gain renderer searches with no strict losses. No canonical source, manifest,
accepted rows, assets, or compiler executable was manually changed. No promotion or Git mutation was run.

## World-model winner

- Candidate: `candidates/sol-sdk/d3d_worldmodel_queues.cpp`.
- Receipt: `recon/results/20261101T113247540484Z-sol-sdk-eeff46ef7be5.json`.
- Renderer search: **safe=true**, whole-module/regression-checked, zero regressions, zero reference failures.
- SDK `d3d_DrawSolidWorldModels`: **UNPROVEN -> EXACT_MATCH**, RVA **0x2f2d0**, **3,808 B**, **40 -> 0 differing bytes**,
  first old difference **+0x108**. All 237 relocations participate in the strict result.
- Additional SDK row: this TU's `MatMul`, missing -> EXACT_MATCH, **0xfae0, 608 B**. This is another source-object
  copy of a known routine, not a claim of 608 additional unique image bytes.
- Retail target stays EXACT_MATCH at **0x35110**. Fixed source/output-path comparison proves the entire retail
  object equal after normalizing its COFF timestamp (`d3d_worldmodel_queues.preflight.json`).
- Search summary retains all 7 strict retail TU rows and all 2 prior strict SDK TU rows. The one structural mismatch
  is the still-UNPROVEN `ours_DrawTranslucentWorldModelsList` (1,815 differing bytes, first +5), which is also listed
  unchanged; it is not a new strict regression. The receipt reports safe=true and empty whole-module losses.
- Integrator command (not executed):
  `python -B scripts/agent/promote.py --suite renderer --tu d3d_worldmodel_queues.cpp candidates/sol-sdk/d3d_worldmodel_queues.cpp`

### Mechanism and limits

The SDK per-object draw is a separate inline expansion inside the list traversal. Its meaningful helper boundary
follows the Talon `d3d_DrawSolidWorldModel` / Shogo `r_DrawSolidWorldModel` ancestry; the exact historical SDK helper
boundary remains inferred and is labelled in the candidate. The retail branch is unchanged.

Before: `mSavedView` at ESP+0xfa4, inlined `vViewPos` at +0xfe4, `mSavedFullTransform` at +0xff0.
After/native: saved view +0xfa4, saved full +0xfe4, view position +0x1024. The nested expansion changes their
surviving operation references. Direct 2.4 graphs show the deciding minimum operation IDs changing from
saved-full **1155**, view-position **217** to saved-full **463**, view-position **943**. This is observed 2.4 evidence,
not application of the retail two-CSE formula. Explicit SDK inlining of the existing restore helper is also needed:
without it, the per-object expansion leaves a restore call at +0xd2a and emits only 3,456 B.

## Finalizer winner and SDK vertex-setup boundary

- Core candidate: `candidates/sol-sdk/d3d_model_core.cpp` (identical content to the searched `core-sdk-externaldispatch.cpp`).
- Added SDK-only source: `candidates/sol-sdk/d3d_model_sdk_vertices.cpp`.
- Required manifest delta: `candidates/sol-sdk/core-sdk-delta.json` (hash-pinned base; SDK-only add/move, no flag changes).
- Receipt: `recon/results/20261101T115519150365Z-sol-sdk-c1977ee2944b.json`.
- Renderer search: **safe=true**, whole-module/regression-checked, empty protected failures and whole-module losses.
- SDK `ours_ModelShadowFinalize_11210`: **UNPROVEN -> EXACT_MATCH**, **0x10d30, 48 B**, **11 -> 0 differences**.
  The old 32 B census extent was the old candidate extent, ending at the native CALL; native RET is at +0x23 and
  its complete emitted extent including alignment is 48 B. No extent was trimmed to obtain this result.
- Retail core object is timestamp-normalized byte-identical (`core-sdk-externaldispatch.preflight.json`). Search
  retains 22 strict retail region rows and 8 prior strict SDK region rows.
- Search's single `regressed` item is the **non-strict** dispatcher row missing from the old core object after its
  declared SDK move. It is emitted by the new object at the same native locator and remains UNPROVEN. No strict
  row was lost. No NOT_LINKED/IGNORED, vtable, conflict, relocation or address protection was relaxed.
- Integrator command (not executed):
  `python -B scripts/agent/promote.py --suite renderer --tu d3d_model_core.cpp candidates/sol-sdk/d3d_model_core.cpp --manifest-delta candidates/sol-sdk/core-sdk-delta.json`

The SDK dispatcher at 0x10d60 contains no indirect callback calls and does not read incoming stack parameters.
Its transform is expanded `MatVMul_H`, unlike the retail callback implementation. The three legacy address slots
passed by the wrapper are directly supported by native instructions; their source types and original purpose remain
uncertain and are labelled. No dummy stores initialize them, and no invented asm is used.

The accepted reconstruction keeps SDK vertex setup outside its callers' TU. This is a compiler-context inference
from the native plain-stack calls at 0x10d30 and 0x1267c, followed by strict verification of the wrapper; it is **not**
proof of the historical source filename/boundary. Retail stays in its existing TU under the existing SDK guards.
The added source copies the model record views and adapts the actual vertex-setup algorithm to the older direct
projection form. It contains no unused callback locals or filler prototypes. The dispatcher itself now emits the
correct **1,264 B** extent, but remains **33 differing bytes**, first **+0x91**, with a 1,040-byte equal suffix.
Its remaining differences are in end-pointer EDX/EDI choice and scheduling the frame-light color loads/copies
around +0x90..+0xdf; the projection, palette loop and both vertex walks agree thereafter. It is not claimed strict.

In-TU direct projection and explicit `__cdecl` did not fix the ABI (32 B wrapper / 23 differences); explicit dispatcher
inlining instead expanded the whole 1,264 B body into the wrapper and removed the required dispatcher copy. The
separate-TU discriminator produced the complete 48 B / zero-difference wrapper and then passed whole-image search.

## Remaining original targets

| SDK target | Baseline / retained source | First residual | Precise remaining mechanism |
|---|---:|---:|---|
| `r_DrawPanningSkyPolies`, 0xb9a0 | UNPROVEN, 336 B, 17 different | +0xeb | Integer offset load and initial queue test are scheduled between the first division and second x87 load. Native performs both divisions first, loads offset X at +0xf6 and offset Z at +0xf9, stores X at +0xfc, then tests the queue at +0x102. |
| `ours_BlendFrameVertices_03f200`, 0x34d30 | UNPROVEN, 400 B, 14 different | +0xfd | Native stores the packed Z integer at +0xfc, copies it to the FILD temporary at +0xff, clears EDX at +0x103, then converts/multiplies. Ours converts/multiplies at +0x100/+0x104 before storing packed Z at +0x106 and clearing EDX at +0x109. Arithmetic, frame, and remaining instructions agree. |

No winner and no renderer search is claimed for these two TUs: CODEX_COMMON permits search only after a
zero-loss local gain. Their returned `d3d_model_pose.cpp` and `d3d_panning_sky.cpp` remain unchanged baseline copies.
All other `sky-*.cpp` and `pose-*.cpp` variants are rejected diagnostics. The two core source files and required
manifest delta listed above are the core winner; other `core-sdk-*.cpp` forms are rejected diagnostics.

## Compiler tooling applicability

See `compat.json`, `compat-2.4.log`, `compat-3.0.log`, `graph.py`, `trace24.py`, and `obj/*24.{graph,e24,traceout}`.

- ICL 2.4 mcpcom SHA-256: `bb669984c9cb4c154dceae5b948a5674102e499a412465dbc92aad3960be67ad`.
- ICL 3.0 mcpcom SHA-256: `e91f52e238f84185a40384531440e204bd274008be503174045ec813221890c9`.
- Archived tracers hardcode the retail executable, command extractor, VAs, vector and DAG layout. Their breakpoint
  bytes differ in 2.4; they were not run against 2.4 unchanged. The 2.4 driver warns that both `-Qoption,2,...`
  graph flags are unknown and ignores them.
- A private direct-pass harness uses the manifest driver's `-#` command and passes the compiler's own supported
  `-mP2OPT_show_graph_pre_phase{2,3}=TRUE` options directly to unmodified 2.4 mcpcom. Its world baseline object equals
  the normal driver's object under the existing timestamp normalization. Diagnostic only, never gate input.
- A bounded private trace ports only generic allocation/free and pass boundaries, independently checked by
  disassembly: allocator 0x40bcf0 (allocation observation 0x40bd3b), free 0x40bdb0, pass runner 0x4ff530,
  operation vector 0x7b8730. The micro and every routine of the sky/pose TUs execute **one** CSE pass. Example micro
  operation-vector trace: frees 0,14,1..12, then allocations 12..5; IDs use a LIFO free list.
- Retail `opids.py` explicitly needs two CSE passes and its two-reversal alignment formula therefore does not apply
  to these 2.4 routines. The retail DAG emission tracer has not been ported/validated; no emission-model conclusion
  is claimed. This is the next bounded compiler investigation for the two scheduling residues.

## Tested families and falsifiers

Every experiment is a whole-TU manifest-command compile followed by renderer scratch comparison; these masked
diagnostics are never strict proof. `EXPERIMENTS.md` and `experiments.json` retain sizes, first differences and all
manifest peer responses for the individual variants. Candidate files and diff files retain exact source/results.

| Family / prediction | Observation / falsifier outcome |
|---|---|
| World save order / initialization changes packet order only | Swapping saves: 186 differences. Initializing matrices in-loop: unchanged 40. Falsified. |
| World matrix copy/pointer/ref/save helper forms preserve instruction shape and fix packet order | MAT_COPY, memcpy, pointer/ref and save helper: 3,152–3,712 B, broad changes. Falsified. |
| World vector pointer definition / DOT spelling fixes view-position packet | Pointer definition moves and DOT macro: unchanged 40; direct-vector DOT: 3,824 B and 2,633 differences. Falsified. |
| World per-object source helper boundary | Static ordinary helper not inlined: 80 B. Explicit inline: correct packet order but restore call. Explicit inline restore: 3,808 B / 0 differences; strict search passes. |
| Sky UV statement order, temporaries, direct stores, cached info pointer, genuine UV helper | Inert cases retain 17; other forms change 20–61 bytes, none zero. Falsified for tested forms. |
| Sky binder source merge, cached node, void return, assignment condition | 17–195 differences, no zero. Falsified. |
| Sky original array types | Provider and all three consumers were copied and changed consistently in the private lane, following Shogo `g_SkyPanOffsets`/`g_SkyPanScale` names. Target still 17 differences, so no package/search proposed. No apparent-type-only global view used. |
| Sky loop/cursor source order and reciprocal divisions | All tested forms retain the 17-byte residue. Falsified. |
| Pose axis/store order, dst pointer placement, integer vector vs array, int/long, float/double conversion, reciprocal/division spelling | No gain; inert families stay 14, changed families worsen size/order. Falsified. |
| Pose weighted sum, compound/two-stage integer interpolation, component/conversion helpers, initializer, loops, DVector position/float temporary, commuted terms, interleaved conversion | No gain; detailed per-variant responses retained. Falsified for tested forms. |
| Pose indirect packed-Z dependency and inline per-node point/frame helper boundaries | Component pointers broaden register/frame changes (255 differences); point/frame helper boundaries retain exactly 14. Falsified. |
| Sky combined texture/UV setup helper boundary | Retains exactly 17 differences. Falsified. |
| SDK CPU/precision scheduling settings | `-G5`, `-G6`, `-Op` alter many bytes and/or size in both TUs. Native is not recovered by these settings. No manifest changes. |
| Scratch path content drives these target residues | Three equal-length private roots give identical effective target outputs: pose 14, sky 17, world baseline 40. No path choice used as a candidate. |
| Core older direct projection / legacy output slots / explicit cdecl | Wrapper 32 B / 23 differences, no gain. This confirms that changing projection semantics alone does not resolve the stack-vs-register ABI. Rejected. |
| Core SDK-only dispatcher TU boundary | Wrapper 48 B / zero differences; whole-image search safe=true, no strict loss. Dispatcher retained as a measured 33-byte residue in the new object. |

Retail fixed-path checks: winner world object equal; the rejected SDK core direct form and SDK sky inline-helper
form also have equal retail objects. The rejected pose DVector form has identical code, data patterns and relocation
targets, but one byte changes in an internal anonymous guard symbol spelling (`__20a54fc.0.4` vs `__20454fc.0.4`);
it does **not** meet whole-object identity and is not a winner. Final retained pose source is the unchanged baseline.

## Every image and gate boundary

Baseline identity from the successful search: `c5b7d4809142db1a1cb89431d21d19473f921d94504fe9ea9b8273908343fd68`.
Counts below are strict source-object rows / bytes, not deduplicated unique image coverage.

| Image | Successful all-eight baseline strict rows / bytes | Candidate scope/result |
|---|---:|---|
| Client.exe | 2,286 / 358,314 | No source/configuration change. |
| Server.dll | 1,678 / 189,199 | No source/configuration change. |
| d3d.ren | 383 / 250,688 | Both independent renderer whole-image searches: no strict loss; both changed retail TU objects equal. |
| soft.ren | 154 / 29,680 | No source/configuration change. |
| d3d.ren@sdk24.2a | 260 / 87,568 | Independent searches: world +2 rows / 4,416 row bytes; core +1 row / 48 row bytes; no strict loss. Combined publication still needs the gate. |
| soft.ren@sdk24.2a | 139 / 26,016 | No source/configuration change. |
| softsnd.dll | 182 / 21,462 | No source/configuration change. |
| ima.dll | 90 / 7,055 | No source/configuration change. |

An initial expanded context query failed while producing its all-eight baseline; it supplied no accepted evidence.
The later search produced the successful fresh baseline above and a safe renderer candidate result. The cause of
the earlier baseline failure was not established; it was not bypassed or normalized into success.

**Promotion gate: not run.** CODEX_COMMON delegates publication to the coordinator. The immutable searches are
exploratory evidence and do not substitute for the three clean all-eight promotion rounds. The commands above
are the final required integrator actions for the winners, with all normal strict, RVA/size, relocation, NOT_LINKED/IGNORED, vtable,
linker and conflict protections intact. No verify-only run was performed.
