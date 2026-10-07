# LT1 renderer source map

2026-10-07, `renderer-source`, worktree `renderer-phase9`, synced with `main`.
Current renderer-source-3 handoff (baseline761a74d); prior-pass receipts and phase documents are history.
RVA means image-relative address. Native mapped body bytes exclude trailing alignment and are distinct from
COFF/accepted-ledger bytes. Names and source boundaries marked provisional are OURS, not
recovered Monolith symbols. Only EXACT_MATCH/FUNCTION_MATCH_STRICT are proof.

## Evidence that actually helps

The [verified renderer ABI](renderer.md), released AppHeaders, and engine wave-4
[`de_world_lt1.h`](../../recon/engine/include/engine_avp2/de_world_lt1.h) constrain interfaces
and offsets: MainWorld 0xcc, WorldBsp 0x168, Node 0x34, FastNode 0x18, Leaf 0x30,
Surface 0x5c, WorldPoly variable header 0x44 plus 0x18 per vertex, Portal 0x24.
(The earlier 0x50 WorldPoly description was an accessed prefix, not its allocation size.) Surface +0x48 is SharedTexture*, whereas
WorldPoly +0x34 is lightmap data. These pointers must not be conflated. World/leaf frame
counter +0x52a5c and object counter +0x52a58 are also distinct.

Static ancestry measurements in the existing main-checkout atlas show B2.0 normalized-identical
ancestors for 240/465 D3D bodies of at least eight bytes (254,583/263,624 B), and
184/425 software bodies (155,015/161,418 B). This supplies excellent binary control-flow
corroboration, not source or strict reconstruction proof. SDK 24.2a is the second compiler oracle;
B1.0, Blood II demo and Shogo demo snapshots supply older control-flow discriminators.

AVP2-Reconstructed (`assets/external/gh_avp2_recon/src/d3dren`) contributes measured near-source
pairs for only 10,754 B D3D / 5,579 B software in the current name+feature sweep. Feature-only
truth precision was 5/9 D3D and 6/7 software; a feature match alone does not identify a unit.
TNN near unique/ambiguous rows cover 30,217 B D3D / 21,419 B software; Sanity D3D 24,116 B.
Ambiguous rows remain unassigned. Ozymandias has no pairing in the existing atlas; a bounded
static follow-up found page-in candidate 0x214e6..0x216ce (489 B), anchored by the same unique
timing string and engine-confirmed world-table offsets. Its control flow differs, so this
constrains lifecycle/layout rather than bytes. No normalized body match was found for the
examined visibility ranges. KISS Dreamcast PowerVR file/message strings give subsystem vocabulary only.
`gh_lt1_renderer` D code supplies layout hypotheses checked against the engine/oracles, never
implementation text. No surviving first-party LT1 D3D implementation was found in this pass.

## Units and source status

Native counts are distinct B2.1 mapped body extents, excluding trailing alignment. Written-unproven means
ordinary canonical recovery source, not verified behavior or a strict matching claim.
The corrected world block is 26,170 B: the former 30,280 B span included 4,110 B of model pose code.
Software sharing is measured per helper, never assumed for a whole backend.

| Unit / B2.1 extents | Evidence that constrains it | Source status | Blocker / next discriminator |
|---|---|---|---|
| World/BSP traversal: 3f370/127,3f490/899,3f824/1451,3fdd4/1375,40860/1210,40d20/848 | Verified engine records; SDK six call-linked counterparts; RenderScene/page-in callers, portal/leaf bitstream | Canonical `common/world_visibility.cpp`: **5,910 B newly written-unproven**. Existing strict collectors/tag helpers retained on all four images. | Historical TU boundary, register continuations and queue lifetime. Flag8/list-size meanings remain unnamed. Earlier lifetime experiment failed reproducibility; keep it external. |
| World lightmapped dispatcher/states: 3da30/1456,3dfe0/192,3e0a0/226,3e190/50 | B2.0 raw identity; SDK queue/states33aa0/33b60/33c90; native texture stage and queue cache+18 | Canonical `d3d_world_dispatch.cpp`: **1,924 B written-unproven**; panning-UV helperabc0 adds **67 native B EXACT_MATCH** (80 COFF B). Normal texture binder source also present; its separate extent is excluded from these conservative counts. | SDK old monolithic dispatcher is a semantic comparator. COM type/adjustment and source boundaries remain residues. |
| World dual-texture polygon: 37b60/13483; cached binder c6c0/128 | B2.0 identity; SDK32e00 older clipping/dispatcher; verified24-B source/36-B draw vertices and page1c | Canonical `d3d_worldpoly_singlepass.cpp`: **13,611 B written-unproven**. Existing transform3b010/133 B remains strict. | Factorized six-plane loops differ from native unrolled code. Bounds50-classifications/64-local/512-arena measured; asset max-count invariant unresolved. |
| World fullbrite/panning: 3b0a0/4944,3c3f0/5686 | B2.0 identity, SDK older dispatcher branches; clipping/projection and stage/fullbrite state calls | Canonical `d3d_world_material.cpp`: **10,630 B written-unproven**. | Whole-TU helper inlining and native statement/order differences. Preserve fixed B2 UV scale table, SDK bound-prefix scale, int draw-result API. |
| World textured Gouraud: 22ae4/5617,9000/656,24160/108 | All three B2.0 bodies raw-identical; SDK EndWorld->21f20/110->21474/2574; queue producer22a20 | Canonical `d3d_world_gouraud.cpp`: **6,381 B written-unproven**. | SDK inline light/clip work differs. Gouraud cache+1c differs from LM+18; light helper loops base count despite count argument. |
| Lightmap pages: 36a64/378,36be0/67,36c30/1053,3705c/1547,37670/226 | Page timing/create strings; SDK lifecycle30ca4..31950; engine leaf/world tables; Ozymandias214e6 confirms lifecycle only | Canonical `d3d_lightmap_pages.cpp`: **3,271 B written-unproven**. Existing-RVA portal callback adds duplicate strict rows only. | Native sparse occupancy stride64, reversed page-area skip and dimensions{2,4,8,16} preserved. Do not replace with a modern packer. |
| World lightmap vertices/lights: 37760/194,37830/147,378d0/656 | SDK/B2 arithmetic and verified Surface axes24/30/3c, plane-pointer4c, LM origin20 | Same page TU: **997 B written-unproven**. | 36-B LM vertices differ from 32-B Gouraud vertices. Exact color accumulation/rounding remains strict residue. |
| Dynamic lightmap pixels/LUTs: 361f0/1908,36970/81,369d0/132 | B2.0 raw identity; SDK30420/30bc0/30c00; symbolic x87 recurrence; FastLight registration on both images | Canonical `d3d_dynamic_lightmap.cpp`: **2,121 B written-unproven**. | Same horizontal first difference resets each row, with no U/V cross-term; orthogonal-axis assumption unresolved. Signed Q16/channel arithmetic retains native behavior. |
| Model pose: 3e1d0/245,3e2d0/1078,3e710/2787 | B2.0 raw identity; SDK33cd0/33dd0/34220; model/anim layouts; released MatMul fb60/fae0 | Canonical `d3d_model_pose.cpp`: **4,110 B written-unproven**. Other setup/draw/shadow source remains partial, with strict transforms. | Animation ownership/auxiliary transform and historical guard/lifetime context; The verified model chain is12670 ->12580/11230 ->29190 ->5250. cb80/5930 is world lightmap rendering; e680 is queued cached world-polygon drawing; its exact material route still needs classification. |
| World-model geometry:32d40/2655,35fa0/20,337a0/6511,35110/3713 | B2.0 identity; SDK call-linked2dbb0/301b0/2e720/2f2d0; verified engine BSP/object layouts, callback/state order | Canonical `d3d_worldmodel_queues.cpp`, `d3d_translucent_world_tree.cpp`, `d3d_solid_worldmodels.cpp`: **12,899 B newly written-unproven**. | Native matrix/x87 order, original TU/register entries, fixed clipping/scratch bounds and asset invariants remain unproven. |
| Sky lifecycle/extents/frustum:2cd60/97,2cdd0/83,2ce30/5187,2e280/456,2e450/16 | B2.0 identity; SDK five call-linked counterparts; measured DLink bank/freehead, six strict plane tests,0.9-pixel extent threshold | Canonical `d3d_sky.cpp`: **99 B new strict /5,740 B written-unproven**. The empty ViewBoxDef ctor is duplicate strict coverage. | Add97, factored/inlined extents and cropped view setup are unproven. Soft5ed0/5091 remains unwritten; existing soft clip helper differs in predicates/counters. |
| Sky object/world geometry:1b9c0/806,1a448/5366 | Native ordered SceneDesc sky list, state transitions,500-node BSP; SDK1a4f0 ->19cf8; B2.0 identity | Canonical `d3d_sky_objects.cpp`, `d3d_sky_world.cpp`: **6,172 B newly written-unproven**. | Corrected fixed B2 UV pair and separate SDK normal scales. Whole-TU floating-point/clip/state context remains unproven. |
| Portals:13310; soft1760; SDK14850/1830 | Eight box corners/six planes and verified portal record | `common_draw.cpp::r_IsPortalVisible` **strict all four**. | Portal ID/list semantics and sky submission remain source questions; do not reopen the test. |
| Sprites:2e7f0/7565,307b8/9378; soft1de80/5819,1f540/8961 | B2.0 ancestry, object ABI; AVP2 only191-B near helper | Existing `common/drawsprite.cpp` contains **full provisional billboard/rotatable bodies**, plus strict projection helpers. No new source-byte credit this pass. | This pass corrects scaled half-texel UVs and SDK node dimensions. Rotatable binder scale-cache population remains unresolved. Recheck clipping/state branches before SDL3 use; no whole-body behavioral or strict claim. |
| Particles/queues:aef0/3598; soft19a80/2433,1a5a0/1674 | Object dispatch/queue calls; B2.0; AVP2 only344-B near helpers | Queues substantially strict; `d3d_particles.cpp` system processing written-unproven, large draws **unwritten**. | Geometry, lighting, segment intersection and batch ownership. |
| PolyGrid geometry/queues:2a36c/9444,2a2f0/98,2cc90/98; soft1b24c/8869 | B2.0 full identity; native TL32/FVF1c4, measured UV/object ratios, interior envUV, classifier8610/global projection; SDK2833c is major source delta | Canonical `d3d_polygrid_queues.cpp`: **9,640 B newly written-unproven**. Body and both queues share ordinary TU context. | Floating-point factorization/native inline organization; SDK compiler branch is not recovered SDK behavior. Native index leak and global clipped-projection asymmetry retained; software body remains unwritten. |
| Model per-object setup/cull/counter:11230/4943,12580/227,12670/94 | B2.0 raw identity; queues29c10/29cd0 ->12670; SDK27c00/27cc0 ->13b70 ->13a60/11250; tracker/layout and pose-call contracts | Canonical `d3d_model_core.cpp`: **5,264 B newly written-unproven**; duplicate strict MatMul adds no new native credit. | Unknown model-field/helper identities, two callback seams, native FP/internal entries. Model-owned scratch state uses shared g_ViewParams/clip/near globals. |
| Model texture/state orchestration:29190/2481 | B2.0 identity; core11230 ->29190; SDK11250 ->27300; native three route shapes, texture eligibility/cache/failure lifetime and four5250 calls | Canonical `d3d_model_backend.cpp`: **2,481 B newly written-unproven**. | Geometry is delegated to5250; optional28444 and debug269b0 remain explicit ordinary external seams. SDK layout branch is compile-only/source-delta evidence. |
| Model mesh submitter:5250/6834 mappedB (6817 reachableB) | Core ->29190 ->5250; B2.0 raw identity; measured face10B/TL32, flat UV48*LOD/24-per-face, visible indices,1500-record stream/OOM fallback/0.7 winding/state passes; SDK1040 older dispatcher only | Canonical `d3d_model_mesh.cpp`: **6,834 B newly written-unproven**. | Native internal entries/FP and unknown face9 semantic name; both early fallback routes have source below. SDK organization is a measured major delta. |
| Clipped model fallback:26d0/6594 mappedB (6507 reachableB) | Mesh5250 ->26d0; B2.0 raw identity; measured first-mixed plane masks, camera winding/Y inversion, live callback cursors, full32-byte fan copies and1500-record batch; SDK5df0/4650 older variants | Canonical `d3d_model_fallback.cpp`: **6,594 B newly written-unproven**. | Logical UV adapters retain all inputs without claiming native register-entry ABI; source specular lifetime, x87 and original inline/internal context remain unproven. |
| Biased model fallback:1000/5829 mappedB (5744 reachableB) | Mesh5250 flag40 ->1000; B2.0 raw identity; existing bias projector50f0 called with7.0; same measured classifier/winding/live callbacks/fan/state contracts; SDK1040 variant0 ->2bb0, variant1 ->1150 | Canonical `d3d_model_biased_fallback.cpp`: **5,829 B newly written-unproven**. | Reuses strict B2 bias helper, unproven SDK counterpart. Logical callback ABI, original context and exceptional FP remain unproven. Earlier5830 included one trailing alignment byte. |
| World queued polygon:95a0/5444 | Caller9572 iterates queue522e0; vertex RGB14/15/16 and WorldPoly vertex helper8f20/world lighting9000 | Unwritten; earlier model-piece label was falsified by layouts and callers. | Classify queue producer/material route, then recover six-plane/state/texture path. |
| World cached polygon batch:e680/5309 | Calls e497/e627; world vertex helper8f20; queue poly/first-vertex/count/clip/next fields0/4/8/c/14; shared TL buffer53058 and triangle-fan6 | Unwritten; world role is constrained, exact material route unnamed. | Recover queued untransformed/cached and clipped fan paths; classify the two caller routes. |
| Texture/surface/2D:1ded0..22a00 | RenderStruct slots, SharedTexture/TextureData, DX6 interfaces | Existing texture/surface/optimized-surface TUs strict and written-unproven; conversions/uploads partial. | Conversion/lifetime source delta; AVP2 DX7 cannot replace LT1 DX6. |
| Device/frame/view:131a0..16970,1c6e0..1ded0,19970 | RenderStruct/SceneDesc, DX6 API; AVP2/Jupiter selectively constrain view semantics | Existing source, much strict; RenderScene strict2528 COFF B; InitFrame/InitFrustrum2/Init unproven. | View/state lifetime and internal record context. |
| Math/clipping/intersection:c390/691;soft8090/845 | Released headers; strict transform/projection; AVP2 intersection is measured major source delta | Existing strict/partial TUs. Early1000/26d0/5250/6d10 are call-linked **model geometry**.95a0 is world queued polygon drawing, not model geometry. | Keep model geometry/vertex variants in their own recovery cluster; intersection remains a separate source opportunity. |

Unassigned bodies/runtime-library tail remain outside this map's source-byte accounting.
Atlas strict fields are stale: use current gate receipts and distinct-RVA ledger measurements.

## Publication measurements and resumable handoff

Source3 publishes **61,552 native B2 bytes: 99 strict /61,453 written-unproven**, across12 new D3D TUs.
**17 successful neutral/strict publication gates**, each three clean all-eight builds; zero strict regressions or gate refusals. Recorded wall time 90.5 minutes.
Only two distinct strict functions are new: sky initialization/termination. Duplicate constructor/MatMul rows earn no native credit. No new software body bytes.

| Image | Strict rows before ->after | Distinct strict RVAs before ->after | Distinct strict COFF B before ->after |
|---|---:|---:|---:|
| Client.exe | 1759 ->1759 | 1647 ->1647 | 247962 ->247962 |
| d3d.ren | 185 ->189 | 177 ->179 | 38320 ->38432 |
| d3d.ren@sdk24.2a | 159 ->163 | 152 ->154 | 34736 ->34816 |
| ima.dll | 90 ->90 | 80 ->80 | 6895 ->6895 |
| Server.dll | 1421 ->1421 | 1280 ->1280 | 144840 ->144840 |
| soft.ren | 132 ->132 | 125 ->125 | 15408 ->15408 |
| soft.ren@sdk24.2a | 114 ->114 | 108 ->108 | 13264 ->13264 |
| softsnd.dll | 182 ->182 | 176 ->176 | 21254 ->21254 |

Both software state TSVs and all four non-renderer TSVs are byte-identical to HEAD761a74d. First-pass searches preserved strict peers; sky lifecycle helpers matched naturally. All remaining large source bodies are unproven.
Residual groups often first differ in the prologue or early argument access (heuristic prototype/type class). Factored loops/matrices, native internal entries and SDK split organization remain source-context questions; no frame-slot sweep was attempted.
Changed source:12 new D3D TUs listed above; world_visibility DrawSky binding, SDK world_dispatch UV globals, and drawsprite UV/layout maintenance. Manifest/provenance, two generated D3D state TSVs, immutable receipts and this map accompany them.

[Per-unit source identities, first-pass strict facts, gates, timing and first non-strict differences](../../recon/experiments/renderer_source3_measurements.json).
[Measured contracts and rejected hypotheses](../../recon/experiments/renderer_source3_evidence.md).
Native extent bytes and accepted COFF bytes are different measures. The gate protects strict
peers; it does not establish behavior of unproven source or link a standalone SDL3 renderer.
All new names and TU boundaries remain OURS. No compiler-byte permutation family was tried.

Prior source2:49,022 B (67 strict/48,955 written-unproven),15 gates; its source and immutable
[measurements](../../recon/experiments/renderer_source2_measurements.json) remain history.
Next largest no-source units: model geometry6d10/6160,
world lightmapcb80/5930, queued polygon95a0/5444 and cached world-polygon batche680/5309, then remaining
particle/line geometry and texture upload/conversion paths. Native mesh5250 callers establish
the model cluster; unknown semantic names alone should not block numerical algorithm recovery.
The dominant bottleneck is missing first-party LT1 source plus native internal/TU/FP context;
written source also needs shared port headers and explicit resolution of external dependencies.
