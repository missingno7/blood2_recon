# Renderer unlocated UNPROVEN rows — codex-renunloc

## Scope and method

Filtered `analysis/renderer_recon_status.json` to `UNPROVEN`, `expected == null`, `hits == []`:

| Image | Rows | Candidate bytes |
|---|---:|---:|
| `d3d.ren` | 90 | 40,912 |
| `soft.ren` | 15 | 9,984 |
| **Total** | **105** | **50,896** |

Disposition coverage: 45 D3D rows and one software row have a plausible same-image native routine and fail direct byte equality. The remaining 45 D3D rows and 14 software rows are helper/source splits, inline candidates, or explicitly open mappings; their evidence is grouped by object and parent below.

The rows below retain their existing status; this report proposes coordinator dispositions and does not edit the manifest or canonical sources. Direct object/PE comparisons use the existing object function bytes with relocation bytes masked. A byte difference is diagnostic and does not create strict credit. `deltaclass` event comparisons are only used as a locator lead, never as proof.

Compiler context checked: `recon/knowledge/compiler/icl.json` (`ICL-INL-01/02`, `ICL-CTX-01/02`) and `recon/experiments/opus-structural-1/renderer_clipper_inlining.md`. `-Qip` creates inlined bodies and context-dependent deferred copies; an object helper with no native function entry must not be assigned an arbitrary parent RVA as if it were standalone. The renderer-clipping experiment identifies full clipping expansions inside native world/sprite parent bodies. The SDK ICL 2.4 homes are recorded separately from B2.1 retail ICL 3.0.

## Identified same-image native counterparts: code differs

None of these target object copies is an equal body with only a missing locator. Each listed row has a same-image native routine candidate and the direct comparison below falsifies byte equality. For repeated rows, the same measurement was reproduced for every listed target object.

| Target symbol | Target object row(s) | B2.1 native locator | Direct comparison (candidate vs native) |
|---|---|---|---|
| `?MatVMul_InPlace_3x3@@...` | `d3d.ren/drawsprite.obj` | `0x105f0`, 64 B (`appheaders_inl_o1.obj`) | 8/60 unmasked bytes differ; same extent |
| `?r_SetCurrentTexture@@...` | `d3d.ren/drawsprite.obj`, `d3d_polygrid_queues.obj` | `0x8f60`, 160 B | each 176-B candidate differs at 101/132 unmasked bytes; +16 B |
| `?d3d_ClipPolygon@@...` | `d3d.ren/drawsprite.obj`, `d3d_draw.obj`, `d3d_worldmodel_queues.obj`, `d3d_fill_info.obj` | `0x9290`, 416 B | each 432-B candidate differs at 213/404 unmasked bytes; +16 B |
| `?w_GetLightVal@@...` | `d3d.ren/drawsprite.obj` | `0xfde0`, 2,064 B (`w_get_light_val.obj`) | 2,367/2,424 unmasked bytes differ; +384 B |
| `?d3d_LightmapChannelDelta@@...` | `d3d.ren/d3d_dynamic_lightmap.obj` | `0x36970`, 81 B | 96-B candidate differs at 80/88 unmasked bytes; +15 B |

The six TLVertex clipper symbols occur in **each** of these six target objects: `d3d_worldpoly_singlepass.obj`, `d3d_world_gouraud.obj`, `d3d_sky_objects.obj`, `d3d_panning_sky.obj`, `d3d_world_cached.obj`, and `d3d_world_lightmap_dualpass.obj` (36 rows total). Each native home is the strict shared clipper body; the corresponding object copy differs heavily:

| Symbol | Native B2.1 RVA / size | Per-target-object comparison |
|---|---:|---:|
| `?ClipNear@@YAHPAVTLVertex...` | `0x40a0` / 688 B | 653/672 bytes differ; same extent |
| `?ClipLeft@@YAHPAVTLVertex...` | `0x4350` / 704 B | 640/688 bytes differ; same extent |
| `?ClipTop@@YAHPAVTLVertex...` | `0x4610` / 688 B | 650/680 bytes differ; same extent |
| `?ClipRight@@YAHPAVTLVertex...` | `0x48c0` / 688 B | 652/680 bytes differ; same extent |
| `?ClipBottom@@YAHPAVTLVertex...` | `0x4b70` / 704 B | 647/688 bytes differ; same extent |
| `?ClipFar@@YAHPAVTLVertex...` | `0x4e30` / 688 B | 653/672 bytes differ; same extent |

Disposition for these 36 same-name rows: **code differs**, with the listed canonical native locator. The target object copies are not native byte copies. The same helpers are also expanded inside B2.1 world-pass parents, so do not infer that each target object emits an independent retail body.

`soft.ren/soft_polyraster.obj`, `?DrawTriangle@CPolyRasterize@@...` (1,248 B): source evidence in `recon/renderer/soft/soft_polyraster.cpp` identifies `0xa2d0` as the near candidate. Retail native extent is 881 B. Direct comparison: **901/1,076 unmasked bytes differ**, candidate is +367 B. `deltaclass` classifies the pair `NEAR_LOCAL_DELTA` (0.909 event ratio; 14 event edit blocks), consistent with the source note “near”; this is a **code differs** candidate at `0xa2d0`, not strict proof.

## No independent native home: helper split or inlined body

These rows are still `UNPROVEN` in the manifest. `NOT_LINKED` below is a proposed disposition for the target object-level helper copy; it has not been written to state. Parent RVAs are enclosing native-body locators, not standalone helper RVAs.

| Target row(s) | Parent / evidence | Proposed disposition |
|---|---|---|
| `d3d_worldpoly_singlepass.obj`: `?ClipNear/Left/Top/Right/Bottom/Far@@YAHPAUWorldLMVertex...` (6 rows) | B2.1 `r_ReallyDrawSinglePassLMPoly` parent `0x37b60`; the native body contains the lightmapped clip expansions. No separate retail function entry was found. SDK 24.2a has separate homes: Near `0x31a40`, Left `0x31d80`, Top `0x320d0`, Right `0x32420`, Bottom `0x32770`, Far `0x32ac0`. | **NOT_LINKED in B2.1** as standalone helpers; SDK addresses are cross-version only. |
| `d3d_worldpoly_singlepass.obj`: `?TransformClipProjectLM...` (1 row, 512 B) | Source says its lightmapped expansion belongs to parent `0x37b60`; `.data1` packet `0x591d0` is noted as evidence of a deferred copy. The closest standalone routine is generic transform/clip/project at `0x0c840`/499 B. Its loops advance `0x20`-byte TLVertex records; this target advances `0x24`-byte WorldLMVertex records. Relocation-masked direct comparison is 5/479 differing byte positions within the native extent, so `0x0c840` is a near-code sibling, not the LM helper's locator. Retail function inventory has no separate LM function entry/call edge, and the `0x37b60` parent call graph has no edge to either helper. | **NOT_LINKED** as a standalone LM helper; parent `0x37b60`. Keep `0x0c840` recorded only as a falsified generic-routine locator. |
| `d3d_model_pose.obj`: `ours_SlerpFrameRotation`, `ours_FrameAt`, `ours_RootFrameAt`, `ours_InterpolateAux6`, `ours_BuildAuxiliaryMatrix`, `ours_ApplyAuxiliaryMatrix` (6 rows) | The TU documents reconstructed native roots at `0x3e1d0` (245 B), `0x3e2d0` (1,078 B), and `0x3e710` (2,787 B). These `OURS` routines are the source decomposition of those bodies; no separate native entries/hits for the helper names. | **NOT_LINKED** as separate helper bodies; keep the three root RVAs as parent context only. |
| `d3d_model_backend.obj`: `ours_BindModelTexture`, `ours_ModelPassHint`, `ours_ClearCurrentModelStage`, `ours_BindEligibleModelTexture` (4 rows) | The source maps the orchestration to native root `0x29190` (2,481 B) and maps the helper operations to call sites inside it. No separate native helper entry was identified. | **NOT_LINKED** as helper bodies; parent `0x29190`. |
| `d3d_model_mesh.obj`: `ours_MeshCompletion`, `ours_MeshDrawPrimitive`, `ours_MeshDrawIndexed`, `ours_MeshSecondPassStates`, `ours_MeshDrawStreamBatch`, `ours_MeshDrawIndexedPasses`, `ours_MeshSubmitStreamedFaces` (7 rows) | Source maps the geometry body to native root `0x05250` (6,834 B). These are `OURS` splits inside that root, without standalone function entries. | **NOT_LINKED** as helper bodies; parent `0x05250`. |
| `d3d_model_mesh.obj`: `ours_MeshCopyUVPair` (32 B), `ours_MeshCopyUVVertex` (32 B) (2 rows) | Closest logical native operations are `TLVertex::OURS_CopyUVFromPair` at `0x51d0` (32 B) and `TLVertex::OURS_CopyUVFromVertex` at `0x51f0` (16 B). Direct comparisons are 19/28 and 23/28 unmasked bytes different, respectively; the second candidate is +16 B. These wrappers have different decorated names and are not demonstrated as standalone native methods. | **No standalone wrapper home found**; likely source splits within `0x05250`. The nearby native operations do not establish byte identity. |
| `d3d_model_fallback.obj`: `ours_ProjectFallbackVertex`, `ours_FallbackColorShift`, `ours_DrawFallbackPrimitive`, `ours_DrawFallbackPasses` (4 rows) | Native fallback root `0x1000`; source decomposes the root into these helper calls. | **NOT_LINKED** as helper bodies; parent `0x1000`. |
| `d3d_model_biased_fallback.obj`: same four `ours_*Fallback*` helper names (4 rows) | Native biased-fallback root `0x26d0`; source decomposes this root into the same helper family. | **NOT_LINKED** as helper bodies; parent `0x26d0`. |
| `d3d_model_shadow_geometry.obj`: `ours_SubmitShadowBatch` (1 row) | Native geometry root `0x6d10`, documented extent 6,159 B. | **NOT_LINKED** as a separate helper; parent `0x6d10`. |
| `d3d_model_shadow_no_clip.obj`: `ours_ModelShadowProjectWide_OURS`, `ours_SubmitNoClipShadowBatch` (2 rows) | Native no-clip root `0x8990`, documented extent 1,279 B. The independent float projection helper at `0x8520` is a different routine. | **NOT_LINKED** as helper bodies; parent `0x8990`. |
| `world_visibility.obj`: `?_DeleteAndDestroyArray@?$CMoArray...` (1 row); `d3d_world_visibility_storage.obj`: `Clear`, `_DeleteAndDestroyArray`, `_InitArray`, `SetSize`, `Init` (5 rows) | Source documents a 12-byte `CMoArray<WorldPoly*>` with cache 500. Native B2 startup/destructor at `0x40760/0x407b0` operate its lifetime; released `Dynarray.h` supplies the template operations and compiler-generated startup/atexit machinery. No B2 standalone homes/hits. SDK-only homes include `_InitArray` `0x28170`/32 B and `SetSize` `0x36370`/112 B; SDK `Init` remains ambiguous (`0x28190`, `0x36450`). | **NOT_LINKED in B2.1** as standalone template helpers; startup/destructor are parent evidence, not per-method RVAs. |
| `drawsprite.obj`: `?Init@?$_CVector@M@@...` (32 B) | Inline `CVector` initialization from `DVector.h`; no native hit in any renderer image. No independent caller/parent RVA was established in this pass. | **Likely NOT_LINKED** as a standalone inline helper; caller RVA remains unpinned. |

### Software sprite/world helpers

`soft.ren/drawsprite.obj` has seven selected rows: `?Mag@?$_CVector@M@@...` (32 B), `?r_ProjectSpriteVerts...` (64 B), `?r_SoftClipPlane...` (1,312 B), `?r_SoftBindSprite...` (80 B), `?r_SoftDrawTriangle...` (2,064 B), `?r_SoftClipWorld...` (1,584 B), and `?r_SoftSpriteColor...` (512 B). No same-signature native hits exist. The software `r_DrawSprite` candidate at `0x1f540` is one large body (8,961 B in the image inventory); its call graph has two callers (`0x21900`, `0x21990`) and callees `0x1000`, `0x14780`, `0x1ac70`, `0x1de80`, `0x25720`, `0x28630`. None is established as one of these helpers. Relocation-masked byte-sequence searches found no exact object-helper body within the `0x1f540` parent; broad standalone ranking also produced no convincing helper identity. The best current explanation is that these are source-level splits of the large sprite path, but the parent is itself UNPROVEN and exact helper subranges are not mapped. **Leave this seven-row family open** instead of marking all seven `NOT_LINKED`. The D3D `r_ProjectSpriteVerts` strict body at `0x2e7b0` has a different decorated signature (three parameters), so it is not a software locator. `?Mag`'s heuristic top hit `0x2ea80` is a 15-byte `NEAR_CODEGEN_ONLY` fragment and is not a locator.

Other software rows:

| Target row | Evidence | Proposed disposition |
|---|---|---|
| `world_visibility.obj`: `?r_VLTagPolies@@...` (272 B) | D3D has a different strict implementation at `0x40340`/992 B. Software `r_TagVisibleLeaves` is strict at `0x24c00`/800 B; the current software source calls `r_VLTagPolies` twice from that body, and the target has no independent software hit. | **NOT_LINKED** as a standalone software helper; parent `0x24c00`. D3D body is not the software counterpart. |
| `soft_stipple.obj`: `SetupStippleMap@CSWStipple` (48 B) | Strict `CSWStipple` constructor at `0x26850`/784 B has no native callees; its setup loop is in the constructor. | **NOT_LINKED** as a separate method. |
| `soft_stipple.obj`: `SetupStippleMap@CSWStippleSkip` (48 B) | Strict constructor at `0x26ba0`/768 B calls only `InitStipplePatterns` at `0x26eb0`; there is no call to this setup method. | **NOT_LINKED** as a separate method; inlined into constructor `0x26ba0`. |
| `soft_stipple.obj`: `SetupStipplePattern` (176 B), `SetupStipplePixel` (80 B) | `InitStipplePatterns` at `0x26eb0` is the only native callee of constructor `0x26ba0`; the initializer has no native callees. The candidate initializer is currently UNPROVEN at that expected RVA, with 24/2,816 unmasked bytes differing (3,296-B candidate vs 3,284-B native). | **NOT_LINKED** as separate methods; inlined into the `0x26eb0` initializer. The parent initializer itself still needs its own repair. |
| `soft_scanline.obj`: `?Term@CSLRenderer@@...` (16 B) | Strict destructor `CSLRenderer::~CSLRenderer` at `0x13660`/32 B has no native callees; source destructor calls `Term()`. | **NOT_LINKED** as a separate method; inline in destructor `0x13660`. |
| `w_get_light_val.obj`: `?w_GetLightVal@@...` (2,448 B) | Software source evidence records the 4-byte light-grid kernel inline in the software sprite body at `0x1f540`; SDK software counterpart is in `r_DrawSprite` at `0x1d7b0`. No standalone software `w_GetLightVal` locator/hit exists. | **NOT_LINKED** in software; inline sprite kernel, no standalone RVA. |

## Open mapping

One D3D decomposition remains short of a defensible standalone classification: `ours_DrawSolidWorldModelTree` (528-B candidate) is only tentatively associated with native tree root `0x337a0` (6,511 B). The comparison is a major source delta (`deltaclass` event ratio 0.087; 6,511-B target vs 528-B candidate), which rejects direct body identity but does not isolate the candidate’s native subrange. Do **not** assign it a fabricated standalone RVA. The seven-row `soft.ren/drawsprite.obj` helper family also remains unresolved because `r_DrawSprite@0x1f540` is itself UNPROVEN and no native helper subranges were identified.

## Search families, strict snapshot, and gate

Locator hypotheses checked: same-symbol peer is the native body; repeated `-Qip` copies are emitted as independent retail functions; static/header helper rows are inlined into their known parent; and the soft rasterizer `DrawTriangle` candidate is the native `0xa2d0` routine. Direct comparisons falsified equality for all identified native bodies. The `TransformClipProjectLM` hypothesis at generic `0x0c840` was falsified by its `0x20` vs `0x24` vertex stride. The soft sprite helper parent hypothesis remains unproven; no exact helper body bytes occur within `0x1f540`. No source hypothesis/candidate was built, so there is no winner, `search.py` result, whole-image no-loss verdict, first non-strict candidate delta, promotion attempt, or promotion refusal.

Existing renderer status snapshot (not regenerated in this locator-only pass): `d3d.ren` 352 `EXACT_MATCH`; `soft.ren` 154; `d3d.ren@sdk24.2a` 247; `soft.ren@sdk24.2a` 139. No canonical source, object, manifest, status row, or strict claim was changed; these counts therefore remain the pre-existing snapshot, not a post-build verification. No tests or full builds were run. The coordinator should apply any `NOT_LINKED` or expected-RVA updates only after reviewing this evidence.
