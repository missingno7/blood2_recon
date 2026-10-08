# LT1 renderer source map

2026-10-08, `renderer-source-4`, worktree `renderer-phase9` (sync baseline469b2714).
Current renderer-source-4 handoff; prior-pass receipts and phase documents are history.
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
| Model pose: 3e1d0/245,3e2d0/1078,3e710/2787 | B2.0 raw identity; SDK33cd0/33dd0/34220; model/anim layouts; released MatMul fb60/fae0 | Canonical `d3d_model_pose.cpp`: **4,110 B written-unproven**. Other setup/draw/shadow source remains partial, with strict transforms. | Animation ownership/auxiliary transform and historical guard/lifetime context; The verified model chain is12670 ->12580/11230 ->29190 ->5250. cb80/e680 now have canonical dual-pass/cached world source below; model shadow/state caller28444 remains incomplete. |
| World-model geometry:32d40/2655,35fa0/20,337a0/6511,35110/3713 | B2.0 identity; SDK call-linked2dbb0/301b0/2e720/2f2d0; verified engine BSP/object layouts, callback/state order | Canonical `d3d_worldmodel_queues.cpp`, `d3d_translucent_world_tree.cpp`, `d3d_solid_worldmodels.cpp`: **12,899 B newly written-unproven**. | Native matrix/x87 order, original TU/register entries, fixed clipping/scratch bounds and asset invariants remain unproven. |
| Sky lifecycle/extents/frustum:2cd60/97,2cdd0/83,2ce30/5187,2e280/456,2e450/16 | B2.0 identity; SDK five call-linked counterparts; measured DLink bank/freehead, six strict plane tests,0.9-pixel extent threshold | Canonical `d3d_sky.cpp`: **99 B new strict /5,740 B written-unproven**. The empty ViewBoxDef ctor is duplicate strict coverage. | Add97, factored/inlined extents and cropped view setup are unproven. Soft5ed0/5091 remains unwritten; existing soft clip helper differs in predicates/counters. |
| Sky object/world geometry:1b9c0/806,1a448/5366 | Native ordered SceneDesc sky list, state transitions,500-node BSP; SDK1a4f0 ->19cf8; B2.0 identity | Canonical `d3d_sky_objects.cpp`, `d3d_sky_world.cpp`: **6,172 B newly written-unproven**. | Corrected fixed B2 UV pair and separate SDK normal scales. Whole-TU floating-point/clip/state context remains unproven. |
| Portals:13310; soft1760; SDK14850/1830 | Eight box corners/six planes and verified portal record | `common_draw.cpp::r_IsPortalVisible` **strict all four**. | Portal ID/list semantics and sky submission remain source questions; do not reopen the test. |
| Sprites:2e7f0/7565,307b8/9378; soft1de80/5819,1f540/8961 | B2.0 ancestry, object ABI; AVP2 only191-B near helper | Existing `common/drawsprite.cpp` contains **full provisional billboard/rotatable bodies**, plus strict projection helpers. No new source-byte credit this pass. | This pass corrects scaled half-texel UVs and SDK node dimensions. Rotatable binder scale-cache population remains unresolved. Recheck clipping/state branches before SDL3 use; no whole-body behavioral or strict claim. |
| Particles/queues:aef0/3598; soft19a80/2433,1a5a0/1674 | Object dispatch/queue calls; B2.0; AVP2 only344-B near helpers | Queues substantially strict; `d3d_particles.cpp` system processing written-unproven, large draws **unwritten**. | Geometry, lighting, segment intersection and batch ownership. |
| PolyGrid geometry/queues:2a36c/9444,2a2f0/98,2cc90/98; soft1b24c/8869 | B2.0 full identity; native TL32/FVF1c4, measured UV/object ratios, interior envUV, classifier8610/global projection; SDK2833c is major source delta | Canonical `d3d_polygrid_queues.cpp`: **9,640 B newly written-unproven**. Body and both queues share ordinary TU context. | Floating-point factorization/native inline organization; SDK compiler branch is not recovered SDK behavior. Native index leak and global clipped-projection asymmetry retained; software body remains unwritten. |
| Model per-object setup/cull/counter:11230/4943,12580/227,12670/94 | B2.0 raw identity; queues29c10/29cd0 ->12670; SDK27c00/27cc0 ->13b70 ->13a60/11250; tracker/layout and pose-call contracts | Canonical `d3d_model_core.cpp`: **5,264 B newly written-unproven**; duplicate strict MatMul adds no new native credit. | Unknown model-field/helper identities, two callback seams, native FP/internal entries. Model-owned scratch state uses shared g_ViewParams/clip/near globals. |
| Model texture/state orchestration:29190/2481 | B2.0 identity; core11230 ->29190; SDK11250 ->27300; native three route shapes, texture eligibility/cache/failure lifetime and four5250 calls | Canonical `d3d_model_backend.cpp`: **2,481 B written-unproven** from source3. | Geometry5250 and debug269b0 now have source; optional28444 remains incomplete/private. SDK layout branch is compile-only/source-delta evidence. |
| Model mesh submitter:5250/6834 mappedB (6817 reachableB) | Core ->29190 ->5250; B2.0 raw identity; measured face10B/TL32, flat UV48*LOD/24-per-face, visible indices,1500-record stream/OOM fallback/0.7 winding/state passes; SDK1040 older dispatcher only | Canonical `d3d_model_mesh.cpp`: **6,834 B newly written-unproven**. | Native internal entries/FP and unknown face9 semantic name; both early fallback routes have source below. SDK organization is a measured major delta. |
| Clipped model fallback:26d0/6594 mappedB (6507 reachableB) | Mesh5250 ->26d0; B2.0 raw identity; measured first-mixed plane masks, camera winding/Y inversion, live callback cursors, full32-byte fan copies and1500-record batch; SDK5df0/4650 older variants | Canonical `d3d_model_fallback.cpp`: **6,594 B newly written-unproven**. | Logical UV adapters retain all inputs without claiming native register-entry ABI; source specular lifetime, x87 and original inline/internal context remain unproven. |
| Biased model fallback:1000/5829 mappedB (5744 reachableB) | Mesh5250 flag40 ->1000; B2.0 raw identity; existing bias projector50f0 called with7.0; same measured classifier/winding/live callbacks/fan/state contracts; SDK1040 variant0 ->2bb0, variant1 ->1150 | Canonical `d3d_model_biased_fallback.cpp`: **5,829 B newly written-unproven**. | Reuses strict B2 bias helper, unproven SDK counterpart. Logical callback ABI, original context and exceptional FP remain unproven. Earlier5830 included one trailing alignment byte. |
| World queued panning sky:95a0/5443,9430/363,ab60/83 | B2.0 raw identity; SDK EndWorld->b9a0->baf0, producerc420; WorldPoly44/SPolyVertex24, light lookup tables, queue522e0 | Canonical `d3d_panning_sky.cpp`: **5,889 B newly written-unproven**. | Masked View11c+clip+screen21c vs unmaskedFull1dc; bank/cache/OOM ordering recovered. Native inline/internal ABI/x87 context unproven. |
| World cached base-texture batches:e680/5309,e2b0/964; wrapperfb40/19 | B2.0 identity; SDK19080->fac0->f2c0->f5e0; distinct PolyQ+c rebuild/+10 mask, TL32 cache, fullbrite/material routes | Canonical `d3d_world_cached.cpp`: **6,273 B newly written-unproven**. Wrapper **private/ineligible**, zero credit. | 19B wrapper has0 byte differences but reference conflicts on LM head/count and protected RenderScene losses in both D3D images; three ordinary TU placements did not clear them. No verifier weakening. |
| Dual-pass lightmap submitter:cb80/5930 | B2.0 identity; SDK lightmap callbacke340 selected18a2a; strict vertex/grow/bind/clip/projection helpers; Surface axes24/30 and dynamic-page origin20 | Canonical `d3d_world_lightmap_dualpass.cpp`: **5,930 B newly written-unproven**. Local helpers reused/factored without extra native credit. | TL32 immediate LM draw then base cache; original reserve/fallback/queue ordering retained. SDK lightmap scale differs from normal scale. |
| Model shadows:6d10/6159,8990/1279,8520/230 | B2.0 identity; caller28444/29031 scalar alpha; SDK27300->26464->8590; measured face10/visibility9/1500-record stream and projection/bias | Canonical `d3d_model_shadow_geometry.cpp`, `d3d_model_shadow_no_clip.cpp`: **7,668 B newly written-unproven**. | Caller28444 **incomplete/private**: point-index2854f..285f6, matrix2889e..28e28, alpha28f83..29031. No adjacency-based global seam allowed. |
| Model debug bounds:269b0/6592,28370/206,26120/2191 | B2.0 identity; SDK27300->24950->26390->23fb0; object bounds15c, exact lower corners/plane boundary writes and fixed state restore | Canonical `d3d_model_debug_bounds.cpp`: **8,989 B newly written-unproven**. | Whole-TU factorization and x87/order; asset/scratch bounds and unused TL fields remain unproven. |
| Line systems:24930/5955,24830/243 | B2.0 identity; SDK27d70->22660->22760; object transform without model-specific handedness flip, line44B and head-first ObjectLink queue | Canonical `d3d_line_systems.cpp`: **6,198 B newly written-unproven**. | One structural mismatch per D3D context on the newly unproven large body; zero strict loss/ref conflict. Native inline/FP organization remains residue. |
| Projected fill area/flat queue:16a40/4921,17d8c/41,169e0/95 | B2.0 identity; SDK ShowFillInfo17ff0/flat17f90; signed fan area, numeric Surface flag80, successful queue after accumulation | Canonical `d3d_fill_info.cpp`, `d3d_world_flat_queue.cpp`: **5,057 B newly written-unproven**. SDK MatVMul adds one **duplicate strict row**, no new RVA/native credit. | Local30, full vs masked transforms, source position-only copy and native unchecked queue allocation; x87/inline/body context unproven. |
| Shared light-grid sampler:fde0/2064 | Engine LightTable48 atMainWorld2c; measured AVP2 clientde_impl w_GetLightVal formula/layout; B2.0 identity; SDKfe40; software1f540/SDK1d7b0 contain same kernel inline | Canonical `common/w_get_light_val.cpp`: **2,064 B newly written-unproven D3D**; compiled/gated all four renderer contexts; **0 extra software native credit**. | B2/SDK integer clamp/original-coordinate fractions and +1 neighbor reads retained; AVP2 endpoint backup is a later delta, not imported. Header/asset edge/FP context unresolved. |
| Model frame light/hook/cloud:10840/1038,10630/68,10680/441 | Native RGB/cap/headroom/grid composition; released ModelHookData16/SceneDesc hooke8/userec; SDK108f0/106e0/10730; CloudMapLight liveinit1 and SkySurface8000 | Canonical `d3d_model_frame_lighting.cpp`: **1,547 B newly written-unproven**. Ordinary independent vectors/byte alpha/hook initializer; shared LMSceneDesc tag retained. | Scene vectors1c/28 meanings remain unnamed; native global/FP contexts and callback effects are unproven. BSP query source listed below. |
| Particle quad batch:bd00/1654; object driveraef0/3598 | B2.0 identity; SDK28040->c6f0->d720; two matrices, view near88/far8c, exact billboard/UV/raw color/four-edge formulas | Canonical `d3d_particle_batch.cpp`: **1,654 B newly written-unproven**. **aef0 remains unwritten**. | Logical float radius adapter documents native x87 argument without ABI claim. Producer/state/shadow3,598B, exceptional FP behavior and original inline scope remain next work. |
| Console gamma/fog/filter state:1bcf0/1490 | B2.0 identity; SDK17b40->1a7e0; RConVar links/defaults; native cached state order and D3D caps record | Canonical `d3d_extra_consolevars.cpp`: **1,490 B newly written-unproven**. Existing DeviceCaps.m_TriCaps.dwRasterCaps and Bilinear selector reused. | Console table/link owners, cache lifetime across device recreation, x87/context remain port dependencies. Device-caps1c2d0 already has source. |
| BSP segment query:c390/691 | Engine Node34 flags/plane8/children2c,32-byte deferred frames; B2.0 identity; SDK10730->dde0/809; tolerances and hit-plane/point/visitor contracts | Canonical `d3d_bsp_segment_query.cpp`: **691 B newly written-unproven**. Cloud-light query seam now implemented. | Native unchecked400-frame stack/no null-child guard retained; public tags/formals match model-cloud caller. Source reads original formal after hit stores; exact x87 boundary behavior remains residue. |
| Texture/surface/2D:1ded0..22a00 | RenderStruct slots, SharedTexture/TextureData, DX6 interfaces | Existing texture/surface/optimized-surface TUs strict and written-unproven; conversions/uploads partial. | Conversion/lifetime source delta; AVP2 DX7 cannot replace LT1 DX6. |
| Device/frame/view:131a0..16970,1c6e0..1ded0,19970 | RenderStruct/SceneDesc, DX6 API; AVP2/Jupiter selectively constrain view semantics | Existing source, much strict; RenderScene strict2528 COFF B; InitFrame/InitFrustrum2/Init unproven. | View/state lifetime and internal record context. |
| Math/clipping/intersection:c390/691;soft8090/845 | Released headers; strict transform/projection; native Node/deferred segment walk, SDKdde0; AVP2 intersection is a measured major source delta | D3D query c390 now canonical above; existing strict math/clip helpers retained. Early1000/26d0/5250/6d10 are call-linked model geometry. | Soft8090 needs its own body/API comparison; D3D query source is not a blanket software behavior claim. |

Unassigned bodies/runtime-library tail remain outside this map's source-byte accounting.
Atlas strict fields are stale: use current gate receipts and distinct-RVA ledger measurements.

## Publication measurements and resumable handoff

Source4 publishes **53,450 native B2 bytes: 0 strict /53,450 written-unproven**, across 14 new ordinary-source TUs.
**14 successful publication gates** (`--allow-neutral`), each three clean all-eight builds; zero strict regressions or gate refusals. Wall time 93.4 minutes at recording.
No newly strict native RVA; the SDK fill-info TU adds one duplicate MatVMul row, without increasing distinct strict bytes. Both software TSVs and all four non-renderer TSVs are byte-identical to the baseline; no new software body byte credit.

| Image | Strict rows before ->after | Distinct strict RVAs before ->after | Distinct strict COFF B before ->after |
|---|---:|---:|---:|
| Client.exe | 1759 ->1759 | 1647 ->1647 | 247962 ->247962 |
| d3d.ren | 189 ->189 | 179 ->179 | 38432 ->38432 |
| d3d.ren@sdk24.2a | 163 ->164 | 154 ->154 | 34816 ->34816 |
| ima.dll | 90 ->90 | 80 ->80 | 6895 ->6895 |
| Server.dll | 1421 ->1421 | 1280 ->1280 | 144840 ->144840 |
| soft.ren | 132 ->132 | 125 ->125 | 15408 ->15408 |
| soft.ren@sdk24.2a | 114 ->114 | 108 ->108 | 13264 ->13264 |
| softsnd.dll | 182 ->182 | 176 ->176 | 21254 ->21254 |

First-pass requested large-body searches found no strict gains. All canonical large bodies remain written-unproven. Cached wrapper placements were rejected before publication; its nineteen-byte public glue is private because reference consistency would downgrade strict RenderScene. Particle exploration first failed on missing StdLith/offsetof include context (one quoting failure repeated the same diagnostic); corrected source passed before its gate. No compiler frame-slot/operand-order sweep or verifier change was attempted.

Changed source is the new TUs listed above; existing canonical draw.cpp remains unchanged. Manifest/provenance, generated SDK D3D duplicate strict row and immutable receipts/knowledge/patch facts accompany the source.
[Per-unit source hashes, first-pass/gate facts, timing and first non-strict differences](../../recon/experiments/renderer_source4_measurements.json).
[Measured contracts, ancestry deltas and rejected hypotheses](../../recon/experiments/renderer_source4_evidence.md).

Prior source3:61,552 B (99 strict/61,453 written-unproven),17 gates; prior source2:49,022 B (67 strict/48,955 written-unproven),15 gates. Their immutable experiments remain history.

Next largest confirmed source gaps: particle object driveraef0/3,598B, model shadow/state caller28444/3,395B, optimized-surface tile/blit/conversion paths (first re-audit declarations vs actual bodies), then remaining model lighting/vertex callbacks. Cached wrapperfb40/fac0 needs a data/reference discriminator, not compiler-byte permutations. Device-caps1c2d0, PolyGrid2a36c, flat17dc4 and palette1ff48 are already sourced public-entry continuations and must not be routed as new source gaps.
The dominant bottleneck is missing first-party source plus unresolved native internal/TU/FP and callback/global/header contracts. Recovery source broadens the SDL3 reference; it does not yet prove its behavior or link a standalone renderer.
