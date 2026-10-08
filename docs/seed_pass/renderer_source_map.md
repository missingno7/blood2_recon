# LT1 renderer source map

2026-10-08, `renderer-converge-2`, worktree `renderer-phase9` (baseline `236f93b`).
Current source/convergence handoff; prior-pass receipts and phase documents are history.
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
reconstructed canonical CANDIDATE source, not closure, verified behavior or a strict matching claim.
The corrected world block is 26,170 B: the former 30,280 B span included 4,110 B of model pose code.
Software sharing is measured per helper, never assumed for a whole backend.

| Unit / B2.1 extents | Evidence that constrains it | Source status | Blocker / next discriminator |
|---|---|---|---|
| World/BSP traversal: 3f370/127,3f490/899,3f824/1451,3fdd4/1375,40860/1210,40d20/848 | Verified engine records; SDK six call-linked counterparts; RenderScene/page-in callers, portal/leaf bitstream | Canonical `common/world_visibility.cpp`: **5,910 B written-unproven**. Existing strict collectors/tag helpers retained on all four images. | Historical TU boundary, register continuations and queue lifetime. Flag8/list-size meanings remain unnamed. Queue lifetime is now canonical:118 native B2 strict; SDK SetSize adds112 native strict B; unique measured generated-symbol identities resolved name-only reproducibility drift. |
| World lightmapped dispatcher/states: 3da30/1456,3dfe0/192,3e0a0/226,3e190/50 | B2.0 raw identity; SDK queue/states33aa0/33b60/33c90; native texture stage and queue cache+18 | Canonical `d3d_world_dispatch.cpp`: **1,924 B written-unproven**; panning-UV helperabc0 adds **67 native B EXACT_MATCH** (80 COFF B). Normal texture binder source also present; its separate extent is excluded from these conservative counts. | SDK old monolithic dispatcher is a semantic comparator. COM type/adjustment and source boundaries remain residues. |
| World dual-texture polygon: 37b60/13483; cached binder c6c0/128 | B2.0 identity; SDK32e00 older clipping/dispatcher; verified24-B source/36-B draw vertices and page1c | Canonical `d3d_worldpoly_singlepass.cpp`: **13,611 B written-unproven**. Existing transform3b010/133 B remains strict. | Factorized six-plane loops differ from native unrolled code. Bounds50-classifications/64-local/512-arena measured; asset max-count invariant unresolved. |
| World fullbrite/panning: 3b0a0/4944,3c3f0/5686 | B2.0 identity, SDK older dispatcher branches; clipping/projection and stage/fullbrite state calls | Canonical `d3d_world_material.cpp`: **10,630 B written-unproven**. | Whole-TU helper inlining and native statement/order differences. Preserve fixed B2 UV scale table, SDK bound-prefix scale, int draw-result API. |
| World textured Gouraud: 22ae4/5617,9000/656,24160/108 | All three B2.0 bodies raw-identical; SDK EndWorld->21f20/110->21474/2574; queue producer22a20 | Canonical `d3d_world_gouraud.cpp`: **6,573 B written-unproven**, including192-B queue producer22a20. | SDK inline light/clip work differs. Gouraud cache+1c differs from LM+18; light helper loops base count despite count argument. |
| Lightmap pages: 36a64/378,36be0/67,36c30/1053,3705c/1547,37670/226 | Page timing/create strings; SDK lifecycle30ca4..31950; engine leaf/world tables; Ozymandias214e6 confirms lifecycle only | Canonical `d3d_lightmap_pages.cpp`: **3,271 B written-unproven**. Existing-RVA portal callback adds duplicate strict rows only. | Native sparse occupancy stride64, reversed page-area skip and dimensions{2,4,8,16} preserved. Do not replace with a modern packer. |
| World lightmap vertices/lights: 37760/194,37830/147,378d0/656 | SDK/B2 arithmetic and verified Surface axes24/30/3c, plane-pointer4c, LM origin20 | Same page TU: **997 B written-unproven**. | 36-B LM vertices differ from 32-B Gouraud vertices. Exact color accumulation/rounding remains strict residue. |
| Dynamic lightmap pixels/LUTs: 361f0/1908,36970/81,369d0/132 | B2.0 raw identity; SDK30420/30bc0/30c00; symbolic x87 recurrence; FastLight registration on both images | Canonical `d3d_dynamic_lightmap.cpp`: **213 native B strict /1,908 B written-unproven**; loop widths retained; native contiguous768WORD clamp bank and separate intensity curve recovered. | Same horizontal first difference resets each row, with no U/V cross-term; orthogonal-axis assumption unresolved. Native lookup index255+channel confirmed on both oracles; identity window returns channel-1. Builder arithmetic/helper topology remains candidate. |
| Model pose: 3e1d0/245,3e2d0/1078,3e710/2787 | B2.0 raw identity; SDK33cd0/33dd0/34220; model/anim layouts; released MatMul fb60/fae0 | Canonical `d3d_model_pose.cpp`: **4,110 B written-unproven**. Other model setup/draw/shadow units now have canonical source below; strict transforms retained. | Animation ownership/auxiliary transform and historical guard/lifetime context; The measured model chain is12670 ->12580/11230 ->29190 ->5250. cb80/e680 now have canonical dual-pass/cached world source below; model shadow/state caller28444 now has canonical source below. |
| World-model geometry:32d40/2655,35fa0/20,337a0/6511,35110/3713 | B2.0 identity; SDK call-linked2dbb0/301b0/2e720/2f2d0; verified engine BSP/object layouts, callback/state order | Canonical active `d3d_worldmodel_queues.cpp`, `d3d_solid_worldmodels.cpp`: **12,899 B written-unproven**. | Queue/tree EAX root boundary and B2 inline/SDK external six-plane context recovered. Matrix/light/x87/layout and fixed scratch invariants remain unproven. |
| Sky lifecycle/extents/frustum:2cd60/97,2cdd0/83,2ce30/5187,2e280/456,2e450/16 | B2.0 identity; SDK five call-linked counterparts; measured DLink bank/freehead, six strict plane tests,0.9-pixel extent threshold | Canonical `d3d_sky.cpp`: **99 B strict /5,740 B written-unproven**. The empty ViewBoxDef ctor is duplicate strict coverage. | Add97, factored/inlined extents and cropped view setup are unproven. Soft5ed0/5091 remains unwritten; existing soft clip helper differs in predicates/counters. |
| Sky object/world geometry:1b9c0/806,1a448/5366 | Native ordered SceneDesc sky list, state transitions,500-node BSP; SDK1a4f0 ->19cf8; B2.0 identity | Canonical `d3d_sky_objects.cpp`, `d3d_sky_world.cpp`: **6,172 B written-unproven**. | Corrected fixed B2 UV pair and separate SDK normal scales. Whole-TU floating-point/clip/state context remains unproven. |
| Portals:13310; soft1760; SDK14850/1830 | Eight box corners/six planes and verified portal record | `common_draw.cpp::r_IsPortalVisible` **strict all four**. | Portal ID/list semantics and sky submission remain source questions; do not reopen the test. |
| Sprites:2e7f0/7565,307b8/9378; soft1de80/5819,1f540/8961 | B2.0 ancestry, object ABI; AVP2 only191-B near helper | Existing `common/drawsprite.cpp` contains **full provisional billboard/rotatable bodies**, plus strict projection helpers. No new source-byte credit this pass. | Scaled half-texel UVs/SDK node dimensions retained; rotated sprite now uses measured Boolean stage binder and failure result. Other caller texture preconditions remain uncertain. Recheck clipping/state branches before SDL3 use; no whole-body behavioral or strict claim. |
| Particles/queues:aef0/3598; soft19a80/2433,1a5a0/1674 | B2.0 raw identity; SDK28040 ->c6f0 ->d720; measured object1c8 subset, texture/node dimensions and captured position/count | Canonical `d3d_particle_driver.cpp`: **3,598 B written-unproven**. Existing queue/batch source retained; software large draws remain unwritten. | Native mode2 calls retained although batch emits only mode1; fixed B2 UV pair vs SDK scale/node layout; logical radius API/x87 and native inline context unproven. |
| PolyGrid geometry/queues:2a36c/9444,2a2f0/98,2cc90/98; soft1b24c/8869 | B2.0 full identity; native TL32/FVF1c4, measured UV/object ratios, interior envUV, classifier8610/global projection; SDK2833c is major source delta | Canonical `d3d_polygrid_queues.cpp`: **9,716 B written-unproven**, including76-B row7 lifetime. Body and both queues share ordinary TU context. | Floating-point factorization/native inline organization; SDK compiler branch is not recovered SDK behavior. Native index leak and global clipped-projection asymmetry retained; software body remains unwritten. |
| Model per-object setup/cull/counter:11230/4943,12580/227,12670/94 | B2.0 raw identity; queues29c10/29cd0 ->12670; SDK27c00/27cc0 ->13b70 ->13a60/11250; tracker/layout and pose-call contracts | Canonical `d3d_model_core.cpp`: **5,264 B written-unproven**; duplicate strict MatMul adds no new native credit. | Unknown model-field/helper identities, logical callback/native FP/internal-entry residues; the callbacks now have canonical source below. Model-owned scratch state uses shared g_ViewParams/clip/near globals. |
| Model texture/state orchestration:29190/2481 | B2.0 identity; core11230 ->29190; SDK11250 ->27300; native three route shapes, texture eligibility/cache/failure lifetime and four5250 calls | Canonical `d3d_model_backend.cpp`: **2,481 B written-unproven** from source3. | Geometry5250 and debug269b0 now have source; optional28444 now has canonical source below. SDK layout branch is compile-only/source-delta evidence. |
| Model mesh submitter:5250/6834 mappedB (6817 reachableB) | Core ->29190 ->5250; B2.0 raw identity; measured face10B/TL32, flat UV48*LOD/24-per-face, visible indices,1500-record stream/OOM fallback/0.7 winding/state passes; SDK1040 older dispatcher only | Canonical `d3d_model_mesh.cpp`: **6,834 B written-unproven**. | Native internal entries/FP and unknown face9 semantic name; both early fallback routes have source below. SDK organization is a measured major delta. |
| Clipped model fallback:26d0/6594 mappedB (6507 reachableB) | Mesh5250 ->26d0; B2.0 raw identity; measured first-mixed plane masks, camera winding/Y inversion, live callback cursors, full32-byte fan copies and1500-record batch; SDK5df0/4650 older variants | Canonical `d3d_model_fallback.cpp`: **6,594 B written-unproven**. | Logical UV adapters retain all inputs without claiming native register-entry ABI; source specular lifetime, x87 and original inline/internal context remain unproven. |
| Biased model fallback:1000/5829 mappedB (5744 reachableB) | Mesh5250 flag40 ->1000; B2.0 raw identity; existing bias projector50f0 called with7.0; same measured classifier/winding/live callbacks/fan/state contracts; SDK1040 variant0 ->2bb0, variant1 ->1150 | Canonical `d3d_model_biased_fallback.cpp`: **5,829 B written-unproven**. | Reuses strict B2 bias helper, unproven SDK counterpart. Logical callback ABI, original context and exceptional FP remain unproven. Earlier5830 included one trailing alignment byte. |
| World queued panning sky:95a0/5443,9430/363,ab60/83 | B2.0 raw identity; SDK EndWorld->b9a0->baf0, producerc420; WorldPoly44/SPolyVertex24, light lookup tables, queue522e0 | Canonical `d3d_panning_sky.cpp`: **5,889 B written-unproven**. | Masked View11c+clip+screen21c vs unmaskedFull1dc; bank/cache/OOM ordering recovered. Native inline/internal ABI/x87 context unproven. |
| World cached base-texture batches:e680/5309,e2b0/964; wrapperfb40/19 | B2.0 identity; SDK19080->fac0->f2c0->f5e0; distinct PolyQ+c rebuild/+10 mask, TL32 cache, fullbrite/material routes | Canonical `d3d_world_cached.cpp`: **6,273 B written-unproven**. Wrapper **private/ineligible**, zero credit. | 19B wrapper has0 byte differences but typed head read exposes swapped head/count accepted zero-store bindings in protected RenderScene on both images. Original shared storage/TU context is needed; no placement retry or verifier change. |
| Dual-pass lightmap submitter:cb80/5930 | B2.0 identity; SDK lightmap callbacke340 selected18a2a; strict vertex/grow/bind/clip/projection helpers; Surface axes24/30 and dynamic-page origin20 | Canonical `d3d_world_lightmap_dualpass.cpp`: **5,930 B written-unproven**. Local helpers reused/factored without extra native credit. | TL32 immediate LM draw then base cache; original reserve/fallback/queue ordering retained. SDK lightmap scale differs from normal scale. |
| Model shadows:6d10/6159,8990/1279,8520/230 | B2.0 identity; caller28444/29031 scalar alpha; SDK27300->26464->8590; measured face10/visibility9/1500-record stream and projection/bias | Canonical `d3d_model_shadow_geometry.cpp`, `d3d_model_shadow_no_clip.cpp`: **7,668 B written-unproven**. | Geometry remains unproven; caller/helpers/preframe now have canonical source below. Independent global owners replace the earlier rejected adjacency seam. |
| Model debug bounds:269b0/6592,28370/206,26120/2191 | B2.0 identity; SDK27300->24950->26390->23fb0; object bounds15c, exact lower corners/plane boundary writes and fixed state restore | Canonical `d3d_model_debug_bounds.cpp`: **8,989 B written-unproven**. | Whole-TU factorization and x87/order; asset/scratch bounds and unused TL fields remain unproven. |
| Line systems:24930/5955,24830/243 | B2.0 identity; SDK27d70->22660->22760; object transform without model-specific handedness flip, line44B and head-first ObjectLink queue | Canonical `d3d_line_systems.cpp`: **6,198 B written-unproven**. | One structural mismatch per D3D context on the newly unproven large body; zero strict loss/ref conflict. Native inline/FP organization remains residue. |
| Projected fill area/flat queue:16a40/4921,17d8c/41,169e0/95 | B2.0 identity; SDK ShowFillInfo17ff0/flat17f90; signed fan area, numeric Surface flag80, successful queue after accumulation | Canonical `d3d_fill_info.cpp`, `d3d_world_flat_queue.cpp`: **5,057 B written-unproven**. SDK MatVMul adds one **duplicate strict row**, no new RVA/native credit. | Local30, full vs masked transforms, source position-only copy and native unchecked queue allocation; x87/inline/body context unproven. |
| Shared light-grid sampler:fde0/2064 | Engine LightTable48 atMainWorld2c; measured AVP2 clientde_impl w_GetLightVal formula/layout; B2.0 identity; SDKfe40; software1f540/SDK1d7b0 contain same kernel inline | Canonical `common/w_get_light_val.cpp`: **2,064 B written-unproven D3D**; compiled/gated all four renderer contexts; **0 extra software native credit**. | B2/SDK integer clamp/original-coordinate fractions and +1 neighbor reads retained; AVP2 endpoint backup is a later delta, not imported. Asset edge/FP context remains unresolved; shared light-grid header is now canonical. |
| Model frame light/hook/cloud:10840/1038,10630/68,10680/441 | Native RGB/cap/headroom/grid composition; released ModelHookData16/SceneDesc hooke8/userec; SDK108f0/106e0/10730; CloudMapLight liveinit1 and SkySurface8000 | Canonical `d3d_model_frame_lighting.cpp`: **18 native B strict /1,547 B written-unproven**; measured zero-vector startup12bf0/SDK140b0. Ordinary independent vectors/byte alpha/hook initializer; shared LMSceneDesc tag retained. | Scene vectors1c/28 meanings remain unnamed; native global/FP contexts and callback effects are unproven. BSP query source listed below. |
| Particle quad batch:bd00/1654; shared particle30/object-color30 | B2.0 identity; SDKd720; measured velocity/color/list/position/lifetime offsets, near/far and UV/color geometry | Existing canonical `d3d_particle_batch.cpp`: **1,654 B written-unproven from source4**; adopted `lt1_particle.h`. New driver counted above only. | Logical six-input float-radius adapter retains inputs without native ABI proof; original inline/x87 context remains residue. |
| Console gamma/fog/filter state:1bcf0/1490 | B2.0 identity; SDK17b40->1a7e0; RConVar links/defaults; native cached state order and D3D caps record | Canonical `d3d_extra_consolevars.cpp`: **1,490 B written-unproven**. Existing DeviceCaps.m_TriCaps.dwRasterCaps and Bilinear selector reused. | Console table/link owners, cache lifetime across device recreation, x87/context remain port dependencies. Device-caps1c2d0 already has source. |
| BSP segment query:c390/691 | Engine Node34 flags/plane8/children2c,32-byte deferred frames; B2.0 identity; SDK10730->dde0/809; tolerances and hit-plane/point/visitor contracts | Canonical `d3d_bsp_segment_query.cpp`: **691 B written-unproven**. Cloud-light query seam now implemented. | Native unchecked400-frame stack/no null-child guard retained; public tags/formals match model-cloud caller. Source reads original formal after hit stores; exact x87 boundary behavior remains residue. |
| Texture/surface/2D:1ded0..22a00; tile helper1df40/979,Optimize1e3a0/1091,3D blit1e990/890 | B2.0 raw identity; SDK call-linked tile helper/RenderStruct slots; DX6 API; AVP2/Jupiter conversion shape only | Canonical `d3d_optimizedsurface.cpp` whole TU adds **2,960 B written-unproven**; existing five strict methods preserved in both D3D images. Other texture/surface TUs already strict or written-unproven. | Tile32 texture18/surface1c,128-pixel grid, FVF1c4 and OptimizeSurfaces/default0 measured. Historical conversion/COM/TU/FP behavior remains unproven. |
| Device/frame/view:131a0..16970,1c6e0..1ded0,19970 | RenderStruct/SceneDesc, DX6 API; AVP2/Jupiter selectively constrain view semantics | Existing source, much strict; RenderScene strict2528 COFF B; FOV wrapper strict B2 D3D/B2 soft/SDK soft288COFF B each. SDK wrapper12-byte residue; InitFrame/InitFrustrum2/Init unproven. | View/state lifetime and internal record context. |
| Math/clipping/intersection:c390/691;soft8090/845 | Released headers; strict transform/projection; native Node/deferred segment walk, SDKdde0; AVP2 intersection is a measured major source delta | D3D query c390 now canonical above; existing strict math/clip helpers retained. Early1000/26d0/5250/6d10 are call-linked model geometry. | Soft8090 needs its own body/API comparison; D3D query source is not a blanket software behavior claim. |
| Model shadow state/ray/projection/preframe:28444/3395,126d0/112,12740/247,11210/25,12840/540 | B2.0 identity; SDK ray13bd0/plane13c40/preframe13d00/caller26464; measured compaction/state/fade/list/matrix contracts | Canonical `d3d_model_shadow_caller_28444.cpp`, `d3d_model_shadow_helpers.cpp`, `d3d_model_shadow_preframe_12840.cpp`, finalize in `d3d_model_core.cpp`: **272 native B2 strict /4,047 B written-unproven**. | Plane SDK residue9 bytes at+10 (XY load/multiply order); no compiler-byte sweep. Native compaction bug/state advance retained; logical callback/x87/store context remains unproven. |
| Model vertex/fog/blend callbacks:10e7c/915,10de0/139,12e60/818,3f200/364 | B2.0 identity; SDK call-linked fog14330/925 and blend34d30; CoolFog/EnvMap CV links; model/anim node layouts | Canonical active `d3d_model_core.cpp`: **2,236 B written-unproven**; core/backend API/CV adoptions gated atomically. | All animation nodes/own-frame strides and SDK28/2c offsets; unconditional tail remap. B2 public adapter10e70/private10e7c context recovered; finalize25B strict. SDK10d60 ignores its three arguments and is a separate unresolved behavior contract; x87/remap remain WUP. |
| BSP dynamic-light assignment:241d0/1218 | B2.0 raw identity; ObjectHandler4 SDK21f90/1202; engine Node34/root44/poly44; DynamicLight vs LightModels CV rows | Canonical `d3d_world_light_add.cpp`: **1,218 B written-unproven**. Existing four strict CalcLightAdd contexts retained. | Sphere/plane/AABB, light-list bank ownership and1020 deferred nodes recovered; unrolled/FP context and final CVar/handler data owners remain residue. |
| Model lifecycle/warble:12c10/290,12b10/214,12a60/161,8e90/43 | Handler1 B2/SDK init/term/preframe/process rows; runtime draw caller; B2.0 identity; measured CVfloat default0.92 and32-table bounds | Canonical `d3d_model_module_lifecycle.cpp`: **43 B B2 strict /665 B written-unproven**; cleanup also strict SDK45 native B. | Real three-slot normal scratch array shared with core/callbacks; Raw-base/clamped-amplitude behavior repaired in both loops. SDK cleanup external-tail test reaches0 masked differences but conflicting PoseBufferA/CapacityCC identities block strict; sine/FP remains unproven. COM pointer522d4/state522d0 identity/provider remain unresolved externs; no producer evidenced. |
| Shared renderer port headers | Verified light-grid48/BGRA, Node34/PlaneHit16, particle30/object-color30; nominal users retained across all four images | Canonical `lt1_light_grid.h`, `lt1_segment_query.h`, `lt1_particle.h`, zero-code `common/lt1_port_abi.cpp`; **0 native byte credit**. | Shared logical contracts aid the port; not a standalone renderer ABI/link proof. Remaining model/world partial views and global data ownership need measured consolidation. |
| DirectDraw device enumeration:35fc0/356,36130/46,36160/142 | B2.0 raw identity; SDK GetSupportedModes172f0 ->30380/145, callbacks301d0/360 and30340/50; canonical DeviceNodeec/DLink records | Canonical `d3d_device_enumeration.cpp`: **46 B B2 strict /498 B written-unproven**. | Head insertion, caps17c/GUID/string100 lifetime, Ex flags7/legacy fallback measured. Native internal helper/TU/call organization and standalone behavior unproven; software analogue not assumed shared. |

Unassigned bodies/runtime-library tail remain outside this map's source-byte accounting.
Atlas strict fields are stale: use current gate receipts and distinct-RVA ledger measurements.

## Source coverage and shared-cause handoff

First-party D3D source has **19 native B without canonical source**, the LM wrapper blocked by
protected RenderScene head/count identity. Runtime/third-party rows remain separate
([inventory](../../recon/experiments/renderer_source6/inventory_audit.md)). This pass adds **0 new
source bytes**; B2 converts **333 native B /336 strict COFF B** of existing candidate source.
Written-unproven source remains reconstructed **CANDIDATE**, not closure.

The single [classification/ranking record](../../recon/experiments/renderer_converge2_causes.json)
contains every emitted mismatch, first instruction island/shape, source hashes, both oracle contexts,
per-TU protected peers, tested predictions/falsifiers, and accepted gates. Baseline:396 mismatch rows
across52TUs (194B2/202SDK;104/93 with assigned RVAs). Unmapped emissions have no native-byte credit;
six measured traversal proposals have additional explicitly provisional identity comparisons.
SDK catalog extents are unavailable; emitted-prefix distance cannot rank full algorithms as near strict.

| Ranked cause / B2 bytes affected | Result at lowest shared layer | Remaining discriminator |
|---|---|---|
| Camera object ownership /288 | Explicit immutable objects in existing math owner; strict wrapper in B2D3D/B2soft/SDKsoft | SDK12-byte arithmetic/scheduling residue; no isolated permutations |
| Queue header ownership /45 (+112SDK) | Existing renderer Dynarray revision; B2 destructor and SDK SetSize strict | Common traversal header not changed: native producer/resize identity still provisional |
| Model storage/context /5,608 | SDK allocator/free/reset roles independently constrained | Native-absent zero store and ordinary inline trials privately falsify joint yield; inline removes4helper calls but broad islands remain |
| Dynamic pixel LUT /1,908 | Native index255+channel and contiguous3banks repaired; neutral gate | Native call/arithmetic topology; 2strict helper peers retained each, builder unproven |
| Entry/private-body context /3,206 plus9,444PolyGrid | Surface split improved prefix only; no caller/strict gain, rejected | Recover full private body/caller context; do not score12B/4B catalog adapters as algorithms |
| World/sky polygon pipeline /61,282 | Existing per-version clip source retained | Source/control-flow/inlining and x87; no evidence a single header/flag unlocks group |
| Projection/frustum/light math /15,102 | Verified ABI/strict peers retained | Guard/lifetime/evaluation tree; automatic prototype/type label is not an ABI diagnosis |
| Lightmap pages /4,268; banks/queues /9,323 | Mixed kernels classified; no repeated prior families | Page lifecycle/control flow, queue lifetime/helper declaration context |

Another86,296B in sprites/models/shadows/lines/particles is diffuse source-kernel debt, not one
demonstrated shared fix. Dominant bottleneck: candidate control flow and historical TU/helper context,
with native identity gaps and x87 precision/scheduling; source presence alone is not convergence.

Behavior doubts for later SDL3 checks: SDK fixed ModelHookDispatch ignores its three inputs;
SDK PolyGrid/model/world branches are compile/layout comparators. Canonical model resize clears a
pointer before allocation where both native bodies do not; corrected trials remain private.
Lightmap U/V cross-term assumptions, hard-mode return flag, intensity domain, stale Gouraud specular,
fixed scratch bounds, light-grid/fog edges and opaque fields remain unproved. The LUT one-step bias is
measured behavior, not a modern saturation formula to substitute.

Three successful unchanged publication gates, each three clean all-eight builds; zero strict
regressions. No isolated operand/frame/zero-store permutation or flag sweep. Winner sources and
resumable knowledge receipts are indexed from the classification record; main merging belongs to
the coordinator.

Current emitted mismatches: 190B2 /198SDK; assigned RVAs 102 /93.

## Per-TU accepted status

Counts are strict rows and emitted UNPROVEN rows (B2/SDK), not native body bytes or behavioral proof.
All listed active TUs have ordinary source; data-only owners have zero function rows.

| Active TU | Strict rows B2 /SDK | UNPROVEN rows B2 /SDK |
|---|---:|---:|
| `d3d_clip.cpp [d3d_clip]` | 10 /6 | 0 /3 |
| `d3d_clippoly.cpp [d3d_clippoly]` | 2 /0 | 0 /0 |
| `3d_ops.cpp [3d_ops]` | 1 /1 | 0 /0 |
| `drawmodel.cpp [drawmodel]` | 3 /0 | 0 /0 |
| `drawsprite.cpp [drawsprite]` | 6 /1 | 10 /13 |
| `drawobjects.cpp [drawobjects]` | 4 /4 | 0 /0 |
| `transform.cpp [transform]` | 2 /2 | 0 /0 |
| `d3d_optimizedsurface.cpp [d3d_optimizedsurface]` | 5 /5 | 3 /3 |
| `d3d_surface.cpp [d3d_surface]` | 12 /12 | 0 /0 |
| `common_init.cpp [common_init]` | 11 /11 | 1 /1 |
| `d3d_draw.cpp [d3d_draw]` | 11 /10 | 6 /4 |
| `d3d_drawstate.cpp [d3d_drawstate]` | 6 /6 | 0 /0 |
| `d3d_init.cpp [d3d_init]` | 18 /18 | 0 /0 |
| `d3d_lightadd.cpp [d3d_lightadd]` | 2 /0 | 0 /0 |
| `d3d_objectqueues.cpp [d3d_objectqueues]` | 9 /9 | 0 /0 |
| `d3d_drawqueues.cpp [d3d_drawqueues]` | 2 /2 | 0 /0 |
| `common_stuff.cpp [common_stuff]` | 8 /8 | 0 /0 |
| `counter.cpp [counter]` | 4 /4 | 0 /0 |
| `appheaders_inl.cpp [appheaders_inl_plain]` | 7 /7 | 0 /0 |
| `appheaders_inl.cpp [appheaders_inl_h]` | 7 /7 | 0 /0 |
| `appheaders_inl.cpp [appheaders_inl_ih]` | 7 /7 | 0 /0 |
| `appheaders_inl_o1.cpp [appheaders_inl_o1]` | 3 /2 | 0 /0 |
| `d3d_texture.cpp [d3d_texture]` | 28 /25 | 2 /3 |
| `struct_bank.cpp [struct_bank]` | 5 /0 | 0 /0 |
| `d3d_particles.cpp [d3d_particles]` | 5 /7 | 1 /1 |
| `common_draw.cpp [common_draw]` | 13 /12 | 3 /4 |
| `project_screen.cpp [project_screen]` | 3 /2 | 0 /1 |
| `world_visibility.cpp [world_visibility]` | 4 /4 | 12 /12 |
| `d3d_world_dispatch.cpp [d3d_world_dispatch]` | 1 /0 | 5 /6 |
| `d3d_lightmap_pages.cpp [d3d_lightmap_pages]` | 1 /1 | 8 /8 |
| `d3d_worldpoly_singlepass.cpp [d3d_worldpoly_singlepass]` | 0 /0 | 4 /4 |
| `d3d_world_material.cpp [d3d_world_material]` | 0 /0 | 11 /10 |
| `d3d_model_pose.cpp [d3d_model_pose]` | 0 /0 | 5 /5 |
| `d3d_dynamic_lightmap.cpp [d3d_dynamic_lightmap]` | 2 /2 | 2 /2 |
| `d3d_world_gouraud.cpp [d3d_world_gouraud]` | 0 /0 | 4 /4 |
| `d3d_worldmodel_queues.cpp [d3d_worldmodel_queues]` | 0 /0 | 3 /3 |
| `d3d_solid_worldmodels.cpp [d3d_solid_worldmodels]` | 0 /0 | 1 /1 |
| `d3d_sky_objects.cpp [d3d_sky_objects]` | 0 /0 | 1 /1 |
| `d3d_polygrid_queues.cpp [d3d_polygrid_queues]` | 0 /0 | 7 /7 |
| `d3d_sky.cpp [d3d_sky]` | 3 /3 | 3 /3 |
| `d3d_sky_world.cpp [d3d_sky_world]` | 0 /0 | 1 /1 |
| `d3d_model_core.cpp [d3d_model_core]` | 2 /1 | 9 /10 |
| `d3d_model_backend.cpp [d3d_model_backend]` | 0 /0 | 6 /7 |
| `d3d_model_mesh.cpp [d3d_model_mesh]` | 0 /0 | 10 /10 |
| `d3d_model_fallback.cpp [d3d_model_fallback]` | 0 /0 | 5 /5 |
| `d3d_model_biased_fallback.cpp [d3d_model_biased_fallback]` | 0 /0 | 5 /5 |
| `d3d_panning_sky.cpp [d3d_panning_sky]` | 0 /0 | 3 /4 |
| `d3d_world_cached.cpp [d3d_world_cached]` | 0 /0 | 6 /6 |
| `d3d_world_lightmap_dualpass.cpp [d3d_world_lightmap_dualpass]` | 0 /0 | 4 /5 |
| `d3d_fill_info.cpp [d3d_fill_info]` | 0 /1 | 1 /1 |
| `d3d_world_flat_queue.cpp [d3d_world_flat_queue]` | 0 /0 | 1 /1 |
| `d3d_model_debug_bounds.cpp [d3d_model_debug_bounds]` | 0 /0 | 3 /3 |
| `d3d_line_systems.cpp [d3d_line_systems]` | 0 /0 | 4 /4 |
| `d3d_model_shadow_geometry.cpp [d3d_model_shadow_geometry]` | 0 /0 | 2 /2 |
| `d3d_model_shadow_no_clip.cpp [d3d_model_shadow_no_clip]` | 0 /0 | 4 /4 |
| `w_get_light_val.cpp [w_get_light_val]` | 0 /0 | 1 /1 |
| `d3d_particle_batch.cpp [d3d_particle_batch]` | 0 /0 | 1 /1 |
| `d3d_extra_consolevars.cpp [d3d_extra_consolevars]` | 0 /0 | 3 /3 |
| `d3d_model_frame_lighting.cpp [d3d_model_frame_lighting]` | 1 /1 | 4 /4 |
| `d3d_bsp_segment_query.cpp [d3d_bsp_segment_query]` | 0 /0 | 2 /2 |
| `lt1_port_abi.cpp [lt1_port_abi]` | 0 /0 | 0 /0 |
| `d3d_particle_driver.cpp [d3d_particle_driver]` | 0 /0 | 2 /2 |
| `d3d_model_shadow_caller_28444.cpp [d3d_model_shadow_caller_28444]` | 0 /0 | 1 /1 |
| `d3d_model_shadow_helpers.cpp [d3d_model_shadow_helpers]` | 1 /0 | 1 /2 |
| `d3d_world_light_add.cpp [d3d_world_light_add]` | 0 /0 | 1 /1 |
| `d3d_model_shadow_preframe_12840.cpp [d3d_model_shadow_preframe_12840]` | 0 /0 | 3 /3 |
| `d3d_model_module_lifecycle.cpp [d3d_model_module_lifecycle]` | 1 /1 | 3 /3 |
| `d3d_device_enumeration.cpp [d3d_device_enumeration]` | 1 /1 | 2 /2 |
| `d3d_list_device_caps.cpp [d3d_list_device_caps]` | 0 /0 | 1 /1 |
| `d3d_renderer_tables.cpp [d3d_renderer_tables]` | 0 /0 | 0 /0 |
| `d3d_world_visibility_storage.cpp [d3d_world_visibility_storage]` | 2 /4 | 5 /1 |
| `d3d_texture_format_storage.cpp [d3d_texture_format_storage]` | 0 /0 | 1 /1 |

Retired unchanged snapshots: `d3d_model_callbacks.cpp` and `d3d_translucent_world_tree.cpp`.
Their complete algorithms/providers now belong to the active core and queue TUs; no source removed.

## Gate measurements

3 successful publication gates, each three clean all-eight builds; zero strict regressions.
Camera ownership: +1 strict function /288COFF B in B2D3D, B2soft and SDKsoft.
Renderer Dynarray context: +1 /48COFF B B2D3D, +1 /112COFF B SDKD3D.
Dynamic LUT neutral repair: no strict gains. Four non-renderer TSVs remain byte-identical.

| Image | Strict rows before /after | Distinct strict RVAs before /after | Distinct strict COFF B before /after |
|---|---:|---:|---:|
| Client.exe | 2004 /2004 | 1878 /1878 | 271242 /271242 |
| d3d.ren | 197 /199 | 187 /189 | 39168 /39504 |
| d3d.ren@sdk24.2a | 172 /173 | 161 /162 | 35296 /35408 |
| ima.dll | 90 /90 | 80 /80 | 6895 /6895 |
| Server.dll | 1509 /1509 | 1349 /1349 | 148747 /148747 |
| soft.ren | 132 /133 | 125 /126 | 15408 /15696 |
| soft.ren@sdk24.2a | 114 /115 | 108 /109 | 13264 /13552 |
| softsnd.dll | 182 /182 | 176 /176 | 21254 /21254 |
