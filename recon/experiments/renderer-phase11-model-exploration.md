# Phase 11 model drawing TU inventory (private, provisional)

Environment: worktree `D:\Prog\blood2_recon_wt_renderer`; read-only oracle root `D:\Prog\blood2_recon`; `PYTHONHASHSEED=0`. This is an ownership/evidence inventory, not a recovered-source claim.

## Build boundary

`recon/renderer/manifest.json` currently builds `common/drawmodel.cpp` into B2.1 D3D and software only. The toolchain is ICL 3.0 P98309 with `-O2 -Qip`; software adds `-Qrcd`. SDK 24.2a images use ICL 2.4 P98012 and `-O2 -Qip`, but this TU is not mapped into those images. SDK semantic candidates require static evidence before manifest changes.

Canonical TU SHA-256: `195FDADDA394EA158A9766DF29AD5CD3E41882E60B143AF21F56C19A0BB938B2`. The private `drawmodel.cpp` begins as an identical copy. Current strict project/warble/reset peers: D3D `0x10c50/0x10cd0/0x10d10`, software `0xf190/0xf210/0xf230`.

Only those three entries have proven TU ownership. Later AVP2/Jupiter separates D3D `drawmodel.cpp`, `setupmodel.cpp`, per-piece callbacks, and `drawmodelshadows.cpp`; wholesale import would conflate object boundaries.

## B2.1 model-related static target inventory

| Image/RVA | Extent | Current role evidence |
|---|---:|---|
| D3D `0x10c50` | 127 B | Existing strict plain vertex projection. |
| D3D `0x10cd0` | 59 B | Existing strict warble reset. |
| D3D `0x10d10` | 201 B | Existing strict warble projection. |
| soft `0xf770` | 5,111 B | Outer per-model path; phase 10 observed current object/model/transformed-vertex globals and matrix/view setup. Owner unproven. |
| soft `0x10b70` | 227 B | Provisional model clip-mask/frustum helper. |
| soft `0x10c60` | 94 B | Provisional model entry/registration callback. |
| soft `0x10cc0` | 237 B | Provisional vertex-list/state setup. |
| soft `0x10db0` | 220 B | Provisional model pre-frame/reset. |
| soft `0x10eb0` | 316 B | Provisional warble-table setup. |
| soft `0x15de0` | 161 B | Dispatcher; phase 10 identifies callees `0x15f70`, `0x18130`, `0x19830`. |
| soft `0x15f70` | 7,739 B | Large software model callback. |
| soft `0x17db0` | 895 B | Additional function between the two large callbacks; phase 10 had not accounted for it. Caller/callee role unresolved. |
| soft `0x18130` | 5,873 B | Second large software model callback. |
| soft `0x19830` | 374 B | Face loop: 10-byte face records, three WORD indices, material filtering, front-face area check, 24-byte UV advancement. Raster state and DrawTriangle call unresolved. |

The sizes/RVAs are B2 static extents from phase-10 ranking/atlas and phase-11 baseline. Entries beyond the three manifest anchors are an audit boundary candidate, not proven TU members. Do not use proximity alone to assign ownership.

## SDK 24.2a

Phase 10 recorded provisional soft SDK candidates `0x16440/4,836 B` for B2 `0x15f70` and `0x17730/4,031 B` for B2 `0x18130`, based on size/link order. These are not confirmed name/source mappings. No SDK counterpart is established for `0xf770`, `0x15de0`, `0x17db0`, or `0x19830`. SDK images remain independent ICL 2.4 evidence; this audit added no manifest entries.

## Provenance and source boundaries

Authentic D3D descendants:

* AVP2 `src/d3dren/sys/d3d/drawmodel.cpp`, SHA-256 `D4B73162B92091635A11F1403BCC2A7F7B51DC756AB34F29DCF739778EC9D05D`.
* AVP2 `src/d3dren/sys/d3d/setupmodel.cpp`, SHA-256 `221190E86006CBEE8B2E35D880EB88D2A216389FBE3ECEA5AA5622D6EDBB51EC`.
* Jupiter `Engine/runtime/render_a/src/sys/d3d/drawmodel.cpp`, SHA-256 `08281EDBE68EA16D9E013FB404EDE74ED34645FB06A09FE36A391DFD04911786`.
* Jupiter `Engine/runtime/render_a/src/sys/d3d/setupmodel.cpp`, SHA-256 `6D5E96FBB2FDC8A97353C8CD644B99EFBC240938DDBAC895297F8C5C44B0D7B8`.

They support model rendering ancestry, lighting, state selection, per-piece transforms, queues, and D3D callbacks. They do not establish the B2 software raster algorithm. The existing projection has stronger LT1 released AppHeaders provenance (`MatVMul_H`/`VEC_MULSCALAR`); AVP2 projection is only `NEAR_CODEGEN_ONLY` per `docs/seed_pass/renderer_phase10.md`.

Shogo Linux symbols (static name evidence, not bodies or B2 proof):

* `D:\Prog\blood2_recon\build\candidates\shogo_linux\symbols\soft.ren.nm.txt`, SHA-256 `382AB23D004229676A569A4CB2E922C0B81DA75799B92625D9E4614AB4F60E1A`.
* `D:\Prog\blood2_recon\build\candidates\shogo_linux\symbols\glx.ren.nm.txt`, SHA-256 `6E277E0083EA6554FE237EFEAE1A0E893022B9941A49DF2059A2B99172A39AF0`.

Linux software symbols expose `TransformWarble` `0x23000`, `r_SetupVertexLists` `0x230ec`, `r_DrawModelObject` `0x238bc`, `r_GetModelClipMask` `0x263f8`, `r_DrawModel` `0x265e0`, `r_ModelPreFrame` `0x26690`, `r_SetupWarbleTable` `0x26828`, `r_InitModelDraw` `0x269a4`, `r_TermModelDraw` `0x26a9c`, `r_DoModelDrawing` `0x2bd70`, `r_SetModelTextureInfo` `0x2beb4`, `r_ProcessModel` `0x2bf80`, `r_DrawSolidModels` `0x2c004`, and `r_DrawModelTrisBiased/Clipped/Unclipped` `0x2c060/0x2ced8/0x2dc18`. Linux GL has `r_SetupModelLight` at `0x34770` and related queue/triangle names. The Shogo source archive contains no matching soft drawmodel/setupmodel source; its renderer binary was not executed.

## ABI/layout and uncertainty

`docs/seed_pass/renderer.md` confirms LT1 `ModelFace` stride 10 B, `ModelVertex` stride 28 B, and used `ModelData` offsets `+0x98/+0x9c/+0xa0/+0xa4/+0xa8`. Face indices/material filtering/UV records have B2 static access evidence. Current object/model/transformed-vertex globals, material filter, raster-state type, texture scale, matrix selection, alpha/normal/fog paths remain OURS or unproven.

The phase-10 face helper candidate is 368 B versus a 374 B B2 target and differs at 265/288 unmasked bytes, first +7; 288 B was only the diagnostic mask window, not the true extent. Its aggregate raster-object stand-in was rejected. The neighboring software rasterizer target `0xa2d0` (`CPolyRasterize::DrawTriangle`) has no canonical body. No software callback/setup body is strict. The 5,111/7,739/5,873 B paths and state/raster tails still need operational ordinary bodies and explicit provenance before claiming closure.

## Private artifacts

`drawmodel.cpp` currently contains the three unchanged strict anchors plus the phase-10 ordinary face-loop candidate `r_DrawSimpleModelTriangles10` (SHA-256 `D28BE3A34BAE2AE838019D85E2A16605A81DB4D469A111EF9A966B500787F251`). It compiles into the B2 D3D and software image candidate harness; the helper is UNPROVEN and does not yet close the large model paths. Only this scratch directory has been edited; canonical sources, manifests, ledger, provenance, verifier, oracle files, and history remain untouched.

## D3D static call-topology extension

The B2 D3D code range following the strict projection anchors contains additional model candidates. Static x86disc extents and direct calls:

| B2.1 D3D target | Extent | Direct calls | Role / uncertainty |
|---|---:|---|---|
| `0x10de0` | 139 B | none | Adjacent model helper; likely frame/transform setup. |
| `0x10e7c` | 915 B | `0x3f200` | Model state/matrix helper. |
| `0x11210` | 25 B | `0x10e7c` | Thin wrapper into the model helper. |
| `0x11230` | 4,943 B | `0xfb60`, `0x10840`, `0x10e7c`, `0x12e60`, `0x16430`, `0x164a0`, `0x29190`, `0x3e710`, `0x411b0` | Large model lighting/setup path. It calls same-image model helpers and world/light/array services; exact owner/name remains provisional. |
| `0x12580` | 227 B | none | Model helper; semantics unresolved. |
| `0x12670` | 94 B | `0x11230`, `0x12580`, `0x16680`, `0x16690`, `0x166a0` | Wrapper/dispatch path into model setup and small state helpers. |
| `0x126d0` | 112 B | `0xc390` | Model light/shadow-plane helper candidate. |
| `0x12740` | 247 B | none | Model helper; semantics unresolved. |
| `0x12840` | 540 B | `0x411b0` | Candidate model helper; exact owner unresolved. |

SDK 24.2a D3D has a probable counterpart for the largest path at `0x11250` / 5,389 B. It calls corresponding near-neighbor helpers `0x108f0`, `0x10d60`, `0x12760`, `0x12e60`, `0x13440`, `0x14330`, `0x179a0`, `0x17a30`, `0x27300`, `0x34220`, and `0x36e60`; it directly calls `0x10d60` from the likely model helper sequence. This is a strong subsystem candidate but needs instruction-event/callee comparison before naming or TU ownership is asserted. Static SDK function inventory near this candidate also includes `0x10d30`, `0x13a60`, `0x13c40`, and `0x146d0`; their semantic links to the B2 smaller helpers are unresolved.

## Four-image software model call topology

Static x86disc confirms:

* B2 `soft 0xf770` / 5,111 B calls `0x15de0`, as well as `0x1120`, `0x13d0`, `0x4b40`, `0x4bc0`, `0x8920`, `0xed60`, and `0xf39c`.
* B2 `soft 0x10c60` / 94 B calls `0xf770` and `0x10b70`, then queue/helper targets `0x4e10`, `0x4e30`, and `0x4e40`.
* B2 `soft 0x15de0` / 161 B calls `0x15d38`, `0x15f70`, `0x18130`, and `0x19830`.
* B2 `soft 0x15f70` / 7,739 B calls `0x5e50`, `0xa230`, `0xa290`, `0xa2d0`, and `0x17db0`.
* B2 `soft 0x18130` / 5,873 B calls those raster state/draw targets, `0x14700`, and `0x17db0`.
* B2 `soft 0x19830` / 374 B calls `0xa230`, `0xa290`, and `0xa2d0`.
* SDK `soft 0xf950` / 5,323 B calls dispatcher `0x162b0`.
* SDK `soft 0x162b0` / 161 B calls `0x16208`, `0x16440` / 4,836 B, `0x17730` / 4,031 B, and `0x186f0` / 401 B.

Thus `0xf770`↔SDK `0xf950`, dispatcher `0x15de0`↔`0x162b0`, large callbacks `0x15f70`↔`0x16440` and `0x18130`↔`0x17730` are topology-supported semantic candidate pairs. `0x19830`↔`0x186f0` is likely because the functions occupy the same dispatcher slot and call the corresponding texture/alpha/triangle setup operations, but remains provisional until both bodies are compared. The extra SDK dispatcher call `0x16208` and B2 `0x15d38` need independent treatment.



## Phase-11 body-to-target accounting (current, explicitly incomplete)

These are candidate-to-target hypotheses only. A same-named `OURS_*` function does not prove ownership, recovered ABI, or target semantics. `drawmodel.cpp` privately contains the following compiling best-effort code, but the bodies do not yet close the target extents: 

| Provisional target | Candidate body in private TU | State |
|---|---|---|
| D3D `0x10de0` | `OURS_D3D_TransformOneVertex` | approximate point transform only; target ownership/control flow unverified |
| D3D `0x10e7c` | `OURS_D3D_SetupModelMatrices` | matrix copy/light position transform; missing target-specific query/state sequence |
| D3D `0x11210` | none | 25-byte wrapper not represented |
| D3D `0x11230` / SDK candidate `0x11250` | `r_DrawModelObject(ModelObjectLT1*)` | operational best-effort top-level path now covers flags/alpha/range/LOD, matrix setup, lighting, face submission and state restore; still far smaller than 4,943/5,389 B; model/workspace overlays and authentic branches/calls uncertain |
| D3D `0x12580` | `OURS_D3D_AddModelLight` | plausible record accumulation; target ABI/ownership unverified |
| D3D `0x12670` | `OURS_D3D_BeginModel` | approximate state entry; dispatcher tail not represented |
| D3D `0x126d0` | `OURS_D3D_TransformModelPlane` | plane/matrix helper hypothesis only |
| D3D `0x12740` | `OURS_D3D_ShadeModelVertex` | approximate per-vertex shading, not target-verified |
| D3D `0x12840` | `OURS_D3D_DrawModelFaces` | submits the partial-mask path to device clipping; per-face material/clip-plane detail remains uncertain |
| soft `0xf770` / SDK candidate `0xf950` | `OURS_SoftOuterModelDraw` | reads observed model pointer, allocates vertex buffers, sets current globals, computes approximate transform/clip, and dispatches; missing distance/fade/LOD/cache growth, full hierarchy transforms, warble/normal branches and target ABI details |
| soft `0x10b70` | `OURS_SoftGetModelClipMask` | sphere/frustum approximation; ABI/bounds evidence incomplete |
| soft `0x10c60` | `OURS_SoftQueueModel` | clip test, texture/alpha setup, draw-state lifetime; target queue helper semantics only approximate |
| soft `0x10cc0` | `OURS_SoftSetupClipPlanes` | frustum-plane setup hypothesis; target computes projection constants from fixed geometric constants, so this remains incomplete |
| soft `0x10db0` | `OURS_SoftTermModelDraw` | frees/reinitializes private transformed vertex arrays and resets state; target clears a larger set of allocator-backed arrays |
| soft `0x10eb0` | `OURS_SoftInitModelDraw` | creates 32-entry sinusoidal table/differences and resets private state; constants/initializer tail remain OURS |
| soft `0x15d38` | `OURS_SoftSelectModelMode` | selector gates on model state and distance thresholds; threshold globals are OURS approximations, not target-verified |
| soft `0x15de0` | `OURS_SoftModelDispatcher` | mode, flag and clip-mask dispatcher with face callbacks; ABI/global state and exact mode thresholds remain provisional |
| soft `0x15f70`, `0x18130` | none | large callback bodies not represented by `OURS_SoftDrawModelObject`; 7,739/5,873-byte semantics remain missing |
| soft `0x17db0` | `OURS_SoftClipTriangle` | per-plane triangle clip helper hypothesis; target uses direct vertex/plane cases while candidate uses polygon clipping, ABI differs |
| soft `0x19830` | `OURS_SoftDrawModelFacesUnclipped` | partial face loop hypothesis; clip-face function differs and rasterizer method is an external declaration only |

Invented private helpers include `OURS_SoftClipOnePlane`, `OURS_SoftClipTriangle`, `OURS_SoftSelectModelMode`, `OURS_SoftModelDispatcher`, and the D3D/soft state helpers above. They are ordinary code for refinement, not assertions that each helper is an original target function. `CPolyRasterize::DrawTriangle` is intentionally not defined here: `0xa2d0` is a separate-owner candidate and defining it in this TU was removed. The named face callers compile against the existing class declaration only.

Current post-edit B2 candidate probe: D3D 178 strict, soft 130 strict; 0 regressions, conflicts, or missing entries in either image; the 3 strict anchors remain `EXACT_MATCH`. Additional functions are `UNPROVEN`; report is in `report.json`. Compile-only checks succeeded for all four module toolchain variants (B2 D3D/soft ICL 3.0 P98309 and SDK D3D/soft ICL 2.4 P98012). This is compile evidence only; SDK modules were not added to the canonical manifest or linked as production membership.


# Phase 11 drawmodel private exploration notes

Source: `candidates/phase11_drawmodel/drawmodel.cpp`; SHA-256 `B6F8C94156E11B5CFE44EF10621A85B513105E4AEA4BB7B6477AA11783D23AA0`; 35670 bytes.
Private test config: `probe_all4.json`; no canonical manifest or source changes.

## Four-image substitution result

| Module | Baseline strict | Candidate strict | Regressions | Conflicts | Missing |
|---|---:|---:|---:|---:|---:|
| d3d.ren | 177 | 178 | 0 | 0 | 0 |
| soft.ren | 130 | 130 | 0 | 0 | 0 |
| d3d.ren@sdk24.2a | 156 | 156 | 0 | 0 | 0 |
| soft.ren@sdk24.2a | 112 | 112 | 0 | 0 | 0 |

The candidate includes the original three D3D/soft strict anchors but does not map new functions to manifest targets. B2 strict totals are 178 D3D and 130 software; the D3D MatVMul duplicate produces the extra record. SDK 24.2a totals remain 156 and 112. All four images report zero regressions, conflicts, and missing entries. The SDK entries are compiled private substitutions only; canonical membership is unchanged.

## Closure boundary

Only D3D `0x10c50/127`, `0x10cd0/59`, `0x10d10/201` and software `0xf190/127`, `0xf210/26`, `0xf230/201` have manifest-proven current TU ownership and exact peer bodies. All other targets remain provisional. Target call topology and candidate mappings are in `inventory.md`.

### Still missing or materially incomplete target semantics

- D3D `0x11210/25` wrapper is not represented. D3D `0x11230/4943` and SDK candidate `0x11250/5389` have a compiled `r_DrawModelObject(ModelObjectLT1*)` best-effort control path, but its model overlay, range inputs, light collection, hierarchy transforms, texture stages, face processing and source extent are not recovered. Smaller D3D helpers `0x10de0`, `0x10e7c`, `0x12580`, `0x12670`, `0x126d0`, `0x12740`, `0x12840` map only to generic candidate helpers; actual ownership is unproven.
- Software outer `0xf770/5111` and SDK candidate `0xf950/5323` have `OURS_SoftOuterModelDraw`, but that is an 864-byte approximation. Remaining target paths include distance fade/LOD selection, allocator growth for vertex/normal/face arrays, hierarchy matrix transforms, warble/normal/fog branch combinations and cleanup state. `0x10cc0/237` projection constant setup is not matched by the matrix-derived clip-plane helper.
- Software `0x10b70/227`, `0x10c60/94`, `0x10db0/220`, `0x10eb0/316`, `0x15d38/157`, `0x15de0/161`, `0x17db0/895`, and `0x19830/374` each have operational candidate bodies documented in `inventory.md`, but their signatures/state constants remain uncertain. The largest raster callbacks `0x15f70/7739` and `0x18130/5873` are still absent. Rasterizer `0xa2d0` is a separate-owner target and has no definition here.

## Provenance and falsified ownership approaches

AVP2/Jupiter D3D descendants were reviewed for ordinary algorithms in drawmodel/setupmodel, especially `ModelDraw::FUN_1000d3a7`, `SetupModelLight`, `FUN_1000bafe`, and `FUN_1002476b`; these codebases split drawmodel, setupmodel, and shadow code into separate TUs. They support ancestry for alpha/fade, LOD, lighting, transform, texture-stage and face dispatch branches but do not prove B2 object boundaries or soft raster semantics. No source bodies were copied into this candidate. Shogo Linux static symbols establish names/order for model routines but not B2 bodies. Shogo source archive contains no matching soft drawmodel source.

Rejected/inadequate hypothesis: defining `CPolyRasterize::DrawTriangle` in drawmodel was removed because `0xa2d0` is a separate rasterizer ownership candidate. A direct face helper copy is also inadequate for the 5?8KB outer/callback targets. No oracle was executed or modified; no verifier rule or protected state was changed.

