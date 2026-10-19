# Header-chain recovery R3: world, matrices and effects

OURS: reconstruction analysis and source-placement hypotheses. Worktree `D:/Prog/blood2_recon_wt_r3`, baseline `3518dacd`; canonical comparison uses the explicitly requested read-only `D:/Prog/blood2_recon_wt_comb/candidates/hc-comb/canonical` snapshots. No commit, push, reset, checkout, promotion, accepted-state, manifest, provenance-index, compiler or oracle changes. Shared headers are unchanged.

**STATUS: partial.** Five strict rows gained versus the starting combined state: four canonical losses recovered and one new Client geometry row. Every starting strict row and both listed R3 gains remain strict, at the same RVA and extent. Twelve assigned canonical losses remain. This is a safe recovery increment versus hc-comb, not a canonical-safe completed combined state.

## All eight images

All builds used explicit `--root D:/Prog/blood2_recon_wt_r3`, one suite/build at a time. The last full build is `candidates/hc-r3/final/`; the three earlier verified increments are `checkpoint-geom`, `checkpoint-types`, and `checkpoint-model`. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count.

| image | canonical rows / RVAs / bytes | start | final | final vs start rows |
|---|---:|---:|---:|---:|
| Server.dll | 1650 / 1485 / 176554 | 1632 / 1467 / 171735 | 1634 / 1469 / 172153 | +2 |
| Client.exe | 2239 / 2089 / 333034 | 2215 / 2069 / 317898 | 2218 / 2072 / 319434 | +3 |
| d3d.ren | 350 / 281 / 169712 | 352 / 282 / 179168 | 352 / 282 / 179168 | +0 |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 | +0 |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 | +0 |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 | +0 |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 | +0 |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 | +0 |

Protection versus start: 0 strict row/RVA/extent/rank failures; 0 NOT_LINKED/IGNORED/NOT_LINKED_UNCONFIRMED changes; 0 formerly verified-vtable changes; 0 changed conflict sets. All other six complete statuses equal start under the verifier's existing generated-symbol normalization. Raw hdrimpact retains the ICL generated-name differences. The two d3d strict rows already present at start relative to the older canonical snapshot are not R3 gains.
Canonical protection comparison still refuses this combined state: 69 strict failures across all lanes and 14 formerly verified-vtable losses. Of these, 12 row losses are in the exclusive R3 set. The expanded comparison also records 11 pre-existing IGNORED-row location/extent metadata differences versus canonical (statuses unchanged), including the Client serverde_impl quat_ConvertFromMatrix extent 368→352. All already existed at start; none is waived. Full details are in facts.json. No promotion gate was run: the owner prohibited promote.py. Strict verification, relocations, call/data/IAT binding checks, native extents and duplicate ownership rules are unchanged.

## Retained reconstruction changes

* `geomroutines_includes.cpp`: restore the public gr_SetupTransformation declaration form evidenced by Jupiter geomroutines.h; its float-pointer LT1 signature is independently present in the Shogo Mac call-list names. Original LT1 textual placement remains unproven. This restores Server 0xe2c6/141 and gains Client 0x272a0/576. The inherited physics/common/implementation include-context hypothesis remains unresolved; dropping it with or without the public declaration does not retain these gains.
* `de_objects.cpp`: group the existing measured world-transform views with the other world/object declarations, then place quaternion implementations after the complete declaration block. No fields, data initializers or arithmetic were added. This restores the Server quaternion copy 0x8532/277. Descendant dependency structure supports grouping; exact original LT1 placement is unproven.
* `render.cpp`: place quaternion implementations after the complete reconstructed renderer-facing type/interface group. This restores Client quat_ConvertToMatrix 0x44ca0/400. Original LT1 placement remains unproven.
* `model_construct.cpp`: Shogo debug 0x2f12d has separate vertex and matrix-pointer locals, including the matrix store at 0x2f26f to ebp-0x28; all six vector constructions precede the work. Restore the used matrix local and function-scope declarations, grouping pointers together. This restores Client 0x36730/560 while retaining Server 0x13d5e/372. Variable names and declaration grouping remain reconstructed hypotheses.

## Per-row before and after

Canonical statuses/extents, starting statuses/extents and final statuses/extents are preserved per exact object/symbol identity. `first / count` is the first unmasked differing byte and diagnostic byte count, not strict proof.

| image / object / exact symbol | RVA | canonical → start → final (status, extent) | start → final first / count | result |
|---|---:|---|---|---|
| Client.exe / de_mainworld.obj / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x1c410 | EXACT_MATCH 144 → UNPROVEN 144 → UNPROVEN 144 | 0x20 / 68 → 0x20 / 68 | unresolved |
| Client.exe / de_mainworld.obj / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x1b380 | EXACT_MATCH 1024 → UNPROVEN 1024 → UNPROVEN 1024 | 0x152 / 15 → 0x152 / 15 | unresolved |
| Server.dll / de_mainworld.obj / `?MatVMul_3x3@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z` | 0x7d0b | EXACT_MATCH 83 → UNPROVEN 83 → UNPROVEN 83 | 0xe / 12 → 0xe / 12 | unresolved |
| Server.dll / de_mainworld.obj / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x7d5e | EXACT_MATCH 111 → UNPROVEN 111 → UNPROVEN 111 | 0x9 / 2 → 0x9 / 2 | unresolved |
| Server.dll / de_mainworld.obj / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x73b1 | EXACT_MATCH 654 → UNPROVEN 658 → UNPROVEN 658 | 0x51 / 407 → 0x51 / 407 | unresolved |
| Server.dll / de_mainworld.obj / `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | 0x7b5d | EXACT_MATCH 338 → UNPROVEN 340 → UNPROVEN 340 | 0x1d / 85 → 0x1d / 85 | unresolved |
| Client.exe / de_objects.obj / `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 | EXACT_MATCH 720 → UNPROVEN 720 → UNPROVEN 720 | 0x3 / 148 → 0x3 / 148 | unresolved |
| Client.exe / de_objects.obj / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x1ce10 | EXACT_MATCH 1216 → UNPROVEN 1232 → UNPROVEN 1232 | 0x3a / 933 → 0x3a / 933 | unresolved |
| Server.dll / de_objects.obj / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x838a | EXACT_MATCH 424 → UNPROVEN 428 → UNPROVEN 428 | 0x9f / 237 → 0x9f / 237 | unresolved |
| Server.dll / de_objects.obj / `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | 0x8532 | EXACT_MATCH 277 → UNPROVEN 277 → EXACT_MATCH 277 | 0x39 / 11 → None / 0 | recovered |
| Client.exe / effects.obj / `?Rotate_Init@@YAPAXPAUSurfaceData_t@@HPAPAD@Z` | 0x22d40 | EXACT_MATCH 128 → UNPROVEN 128 → UNPROVEN 128 | 0x39 / 4 → 0x39 / 4 | unresolved |
| Client.exe / effects.obj / `?Warble_Update@@YAHPAUSurfaceData_t@@PAX@Z` | 0x23060 | UNPROVEN 176 → EXACT_MATCH 176 → EXACT_MATCH 176 | None / 0 → None / 0 | gain retained |
| Server.dll / geomroutines_includes.obj / `?gr_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z` | 0xe2c6 | EXACT_MATCH 141 → UNPROVEN 141 → EXACT_MATCH 141 | 0x27 / 6 → None / 0 | recovered |
| Client.exe / model_construct.obj / `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 | EXACT_MATCH 720 → UNPROVEN 720 → UNPROVEN 720 | 0x3 / 148 → 0x3 / 148 | unresolved |
| Client.exe / model_construct.obj / `?model_GenerateGeometry@@YAXPAUModel_t@@KK@Z` | 0x36730 | EXACT_MATCH 560 → UNPROVEN 560 → EXACT_MATCH 560 | 0xb7 / 82 → None / 0 | recovered |
| Server.dll / model_construct.obj / `?model_GenerateGeometry@@YAXPAUModel_t@@KK@Z` | 0x13d5e | UNPROVEN 374 → EXACT_MATCH 372 → EXACT_MATCH 372 | None / 0 → None / 0 | gain retained |
| Server.dll / model_construct.obj / `?quat_ConvertToMatrixTransposed@@YAXPAMQAY03M@Z` | 0x14e40 | EXACT_MATCH 277 → UNPROVEN 277 → UNPROVEN 277 | 0x39 / 11 → 0x39 / 11 | unresolved |
| Client.exe / render.obj / `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | 0x44ca0 | EXACT_MATCH 400 → UNPROVEN 400 → EXACT_MATCH 400 | 0x2 / 291 → None / 0 | recovered |
| Client.exe / geomroutines_includes.obj / `?gr_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z` | 0x272a0 | UNPROVEN 576 → UNPROVEN 576 → EXACT_MATCH 576 | 0x1cd / 2 → None / 0 | new strict row |

## Exact unresolved relations

Let F(id)=(id XOR (id>>16)) & 0xffff. Each operand key is `high | (constant XOR F(ids...))`; sorting is unsigned descending. Inequalities below are required native key orders, not C++ source spelling requirements. They hold with operand topology and internal live-range numbers fixed. No declaration-count probe, forced object, filler or ID-window selection is retained. Fresh event/ID mappings are used for changed TUs; unchanged world/effects mappings remain pinned to the complete hc-comb captures in docs/header_chain_comb_data.json.


### Client.exe / de_mainworld.obj / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 12926: `0x1020000 | (0xc7 XOR F(31795:front_end:_vTemp))` < `0x1020000 | (0xdf XOR F(31795:front_end:_vTemp))`.

### Client.exe / de_mainworld.obj / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 8482: `0x10000 | (0x0 XOR F(31507:front_end:_objectPos))` < `0x10000 | (0x135 XOR F(31509:front_end:_objectDataLen))`.

### Server.dll / de_mainworld.obj / `?MatVMul_3x3@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 10957: `0x1020000 | (0x185 XOR F(30282:front_end:_pMat))` < `0x1020000 | (0x180 XOR F(30282:front_end:_pMat))`.
* hc-comb 01-dsys23 de_mainworld.obj, event 10995: `0x1020000 | (0x195 XOR F(30282:front_end:_pMat))` < `0x1020000 | (0x190 XOR F(30282:front_end:_pMat))`.
* hc-comb 01-dsys23 de_mainworld.obj, event 11035: `0x1020000 | (0x1a5 XOR F(30282:front_end:_pMat))` < `0x1020000 | (0x1a0 XOR F(30282:front_end:_pMat))`.

### Server.dll / de_mainworld.obj / `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 11302: `0x1010000 | (0x36 XOR F(31701:front_end:_pPoly))` < `0x1010000 | (0x34 XOR F(31701:front_end:_pPoly))`.

### Server.dll / de_mainworld.obj / `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 8485: `0x10000 | (0x0 XOR F(31486:front_end:_objectPos))` < `0x10000 | (0x135 XOR F(31488:front_end:_objectDataLen))`.

### Server.dll / de_mainworld.obj / `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z`

* hc-comb 01-dsys23 de_mainworld.obj, event 10449: `0x1020000 | (0x1b3 XOR F(31684:front_end:_planePt))` < `0x1020000 | (0x1d4 XOR F(31684:front_end:_planePt))`.

### Client.exe / de_objects.obj / `?MatMul@@YAXPAUDMatrix@@00@Z`

* r3-final-objects-Client, event 1842: `0x1010000 | (0x14d XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x171 XOR F(30262:front_end:_pMat2))`.
* r3-final-objects-Client, event 1841: `0x1010000 | (0x149 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x161 XOR F(30262:front_end:_pMat2))`.
* r3-final-objects-Client, event 1840: `0x1010000 | (0x145 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x151 XOR F(30262:front_end:_pMat2))`.

### Client.exe / de_objects.obj / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z`

* r3-final-objects-Client, event 1438: `0x10000 | (0x122 XOR F(36584:front_end:_pWorldTranslation))` < `0x10000 | (0x0 XOR F(36585:front_end:_pos))`.

### Server.dll / de_objects.obj / `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z`

* r3-final-objects-Server, event 1542: `0x10000 | (0x122 XOR F(36570:front_end:_pWorldTranslation))` < `0x10000 | (0x0 XOR F(36571:front_end:_pos))`.

### Client.exe / effects.obj / `?Rotate_Init@@YAPAXPAUSurfaceData_t@@HPAPAD@Z`

* hc-comb 01-dsys23 effects.obj, event 496: `0x1010000 | (0x155 XOR F(37325:front_end:_pSurfaceData))` < `0x1010000 | (0x15d XOR F(37325:front_end:_pSurfaceData))`.
* hc-comb 01-dsys23 effects.obj, event 499: `0x1010000 | (0x161 XOR F(37325:front_end:_pSurfaceData))` < `0x1010000 | (0x151 XOR F(37325:front_end:_pSurfaceData))`.

### Client.exe / model_construct.obj / `?MatMul@@YAXPAUDMatrix@@00@Z`

* r3-final-model-Client, event 7130: `0x1010000 | (0x14d XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x171 XOR F(30262:front_end:_pMat2))`.
* r3-final-model-Client, event 7129: `0x1010000 | (0x149 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x161 XOR F(30262:front_end:_pMat2))`.
* r3-final-model-Client, event 7128: `0x1010000 | (0x145 XOR F(30261:front_end:_pMat1))` < `0x1010000 | (0x151 XOR F(30262:front_end:_pMat2))`.

### Server.dll / model_construct.obj / `?quat_ConvertToMatrixTransposed@@YAXPAMQAY03M@Z`

* r3-final-model-Server, event 7167: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32300:front_end:<anonymous>))`.
* r3-final-model-Server, event 7206: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32301:front_end:_xs))`.
* r3-final-model-Server, event 7210: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32302:front_end:_ys))`.
* r3-final-model-Server, event 7214: `0x10000 | (0x122 XOR F(32296:front_end:_pQuat))` < `0x10000 | (0x0 XOR F(32303:front_end:_zs))`.

The original six incompatible FE/BE relations of Client model_GenerateGeometry are resolved by the debug-evidenced matrix local and source scope. The intermediate two-byte residue was independently reduced to zero only by reversing the matrix/vertex zero-offset comparison (r3-model-function-locals event3359); that forced object is diagnostic only. The retained ordinary source subsequently passes full strict verification. The remaining losses require genuine earlier declarations/include context or different genuine source/local/inline history. The matrix helpers occur inside the released basedefs include chain; later quaternion placement cannot repair their front-end parameter IDs.

## Tested families and falsifiers

Each probe compiled serially and used the unchanged full-image verifier with the starting cached peer objects; final all-eight builds supersede these experiments. Complete gained/lost lists and compile failures are in facts.json and each candidate report. Positive byte-distance changes alone were never retained as strict gains.

| family | hypothesis / discriminator | result / disposition |
|---|---|---|
| CRT include order in effects/object/render; world ancestor CRT group | Real dependency ordering may restore x87 context; any protected loss rejects it. | Effects/object/render give no strict gain. World recovers both light initializers but loses protected loaders; rejected. |
| Geometry reduced public-only includes, with and without declaration | Replace the inherited uncertain implementation/physics include family by public types. | No gains versus start; would lose the retained two geometry rows. Rejected. |
| Geometry public declaration | Genuine API declaration should restore term ordering while preserving peers. | Both images strict, all-eight safe versus start; retained. |
| World server-object/utility interfaces | Descendant includes should improve missing world API context. | Both light initializers recover but CreateLightTable/InitFogTable and Client loaders regress; rejected. |
| Effects world header | Descendant world dependency should supply genuine surface/world types. | Compile failure: existing manager WorldBsp/WorldData/MainWorld/WorldModelInstance views conflict with the full world header. No compiled result claimed; shared world reconciliation remains open. |
| Object reference quaternion wrapper | Mac calls the DRotation&/DMatrix& overload; ordinary forwarding wrapper tests that call form. | No strict gain. The wrapper implementation is unproven and is not retained. |
| Effects Cross() versus VEC_CROSS | Ancestor member call tests macro/source-form distinction. | Rotate_Init grows 128→192 with 180 differing bytes; rejected. Mac InitRotate has no Cross call, supporting the current macro. |
| Model matrix local / scope / pointer group | Debug has a separate used matrix local and function-scope vectors. | Client residue 82→14→2; all locals with interleaved declarations gives12; grouping pointers gives0 and strict. Server gain retained throughout. Pointer/vector view-only refinements are inert. Retain final pointer-group source. |
| Object direct parameter view | Debug has no extra pInstance alias. | Complete cast substitution gives no strict gain. An initial partial-replacement preparation failed to compile and is excluded from conclusions. |
| Model quaternion include consolidation | Group related helpers, or consolidate the include at the TU start. | Adjacent grouping gives no gain; top placement loses Server geometry. Rejected. |
| Renderer interface grouping | Descendant render/world interfaces precede math implementations. | Moving only render_host is insufficient; the complete existing type/interface group restores quat_ConvertToMatrix with no peer loss. Retained. |
| Object type/declaration grouping | Complete measured types and declarations precede quaternion implementations. | Type-only and all-type grouping alone give no gain; complete declaration grouping restores Server quaternion with no peer loss. Retained. |
| World redundant static prototypes | Remove the entire unnecessary forward-declaration block; all helpers precede first use. | Three rows recover but Server NodeForIndex and Client LoadWorldBsp regress. Ancestor prototype family also regresses; rejected. |
| World compile-only layout assertions | Separate all TU-local assertion instrumentation into a diagnostic, keeping the same offset assertions. | Two Server rows recover, two Client loaders regress. Rejected; original source assertions remain intact. No selective assertion/window repair retained. |
| Effects private helper linkage | Complete callback TU may use ancestor static linkage for InitPan/se_CreateData. | No strict gain; rejected. |

## Remaining non-strict changes

All changed non-strict rows, first unmasked differences and extents are in facts.json (`other_nonstrict_changes`). No newly weakened strict row is present.

## Header proposals and handoff

No shared header was changed or proposed for integration. `candidates/hc-r3/header.patch` is empty. The conflicting reduced/full world views are diagnosed above; the known regressive whole-world family was not reintroduced. No template/header count repair is asserted.
`candidates/hc-r3/rec.patch` is the requested `git diff 3518dacd` TU-local patch. Final winner sources remain in recon/ and are copied under candidates/hc-r3/final/source/recon/engine/. The patch changes only the four owned C++ files. Diagnostics and reports remain in the lane; this report is docs/header_chain_r3.md. `facts.json` pins per-row data, exact fresh remaining relations, source hashes, every probe result and full protection diagnostics.
Full-build logs: candidates/hc-r3/{start,checkpoint-geom,checkpoint-types,checkpoint-model,final}-{engine,renderer,drivers}.log. The first attempted driver build lacked historical AppHeaders; read-only historical include dependencies were copied into this worktree build/ and the complete baseline was rebuilt. No failed partial build is used as baseline evidence.
Context workflow: context.py next eventually failed on missing local analysis/leverage.json; the HOT/claim requests hit the documented SQLite lock. No receipt index or missing evidence was repaired or bypassed. The assigned region, triage supplement and fresh full builds supplied the working context.
No stronger-model re-review, sub-agent, compiler patch, oracle edit, asset mutation or history operation was used. Promotion remains forbidden; the coordinator must reconcile this increment with the remaining canonical losses.

Immutable handoff receipt: `recon/results/20261018T183255364968Z-hc-r3-f7fe991c8967.json`. The source patch passes a reverse application check; CRLF-aware diff whitespace validation passes.
