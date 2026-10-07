# LT1 renderer source map

2026-10-07, `renderer-source`, worktree `renderer-phase9`, synced with `main`.
Current renderer-source-2 handoff; older phase documents and the prior-pass receipt are history.
RVA means image-relative address. Native body bytes exclude alignment and are distinct from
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

Native counts are distinct B2.1 body bytes, excluding alignment. Written-unproven means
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
| Model pose: 3e1d0/245,3e2d0/1078,3e710/2787 | B2.0 raw identity; SDK33cd0/33dd0/34220; model/anim layouts; released MatMul fb60/fae0 | Canonical `d3d_model_pose.cpp`: **4,110 B written-unproven**. Other setup/draw/shadow source remains partial, with strict transforms. | Animation ownership/auxiliary transform and historical guard/lifetime context; draw bodies cb80/e680/11230 and24930..29b50 remain the next model region. |
| Sky:2ce30/5187; soft5ed0/5091; wrappers2e280/72c0 | Shogo GLX extents name/constants/call graph; Jupiter only view setup | Main extents **unwritten**; `soft_sky.cpp` partial written-unproven. | Recover clipping/extents jointly across backends; AVP2 later world-model sky is a different algorithm. |
| Portals:13310; soft1760; SDK14850/1830 | Eight box corners/six planes and verified portal record | `common_draw.cpp::r_IsPortalVisible` **strict all four**. | Portal ID/list semantics and sky submission remain source questions; do not reopen the test. |
| Sprites:2e7f0/7565,307b8/9378; soft1de80/5819,1f540/8961 | B2.0 ancestry, object ABI; AVP2 only191-B near helper | `drawsprite.cpp` partial written-unproven plus strict projection helpers. | Large billboard/rotatable clipping, payload/color/state ownership remains unproven or unwritten. |
| Particles/queues:aef0/3598; soft19a80/2433,1a5a0/1674 | Object dispatch/queue calls; B2.0; AVP2 only344-B near helpers | Queues substantially strict; `d3d_particles.cpp` system processing written-unproven, large draws **unwritten**. | Geometry, lighting, segment intersection and batch ownership. |
| PolyGrid/lines/world models:2a36c/9444; soft1b24c/8869; world337a0/6511,35110/3713 | Type dispatch, strict queues, B2.0; descendant geometry only weak analogues | Large geometry **unwritten**, adjacent queue/state source strict or partial. | Verify vertex variants and caller types before names; world-model range subdivisions remain provisional. |
| Texture/surface/2D:1ded0..22a00 | RenderStruct slots, SharedTexture/TextureData, DX6 interfaces | Existing texture/surface/optimized-surface TUs strict and written-unproven; conversions/uploads partial. | Conversion/lifetime source delta; AVP2 DX7 cannot replace LT1 DX6. |
| Device/frame/view:131a0..16970,1c6e0..1ded0,19970 | RenderStruct/SceneDesc, DX6 API; AVP2/Jupiter selectively constrain view semantics | Existing source, much strict; RenderScene strict2528 COFF B; InitFrame/InitFrustrum2/Init unproven. | View/state lifetime and internal record context. |
| Math/clipping/intersection:1000..ac10;c390/691;soft8090/845 | Released headers; strict transform/projection; AVP2 intersection is measured major source delta | Existing strict/partial TUs; early1000/26d0/5250/6d10/95a0 **unassigned/unwritten**. | Inventory vertex variants and caller prototypes; intersection is a source opportunity, not a near-byte seed. |

Unassigned bodies/runtime-library tail remain outside this map's source-byte accounting.
Atlas strict fields are stale: use current gate receipts and distinct-RVA ledger measurements.

## Publication measurements and resumable handoff

Canonical source newly covers **49,022 distinct B2 native bytes: 67 strict / 48,955 written-unproven**.
This includes the coordinator-authorized 5,910-B traversal integration, not a new proposal credit.
First successful whole-TU results: dispatcher +1 new D3D strict RVA; pages +1 strict row per
D3D image at an already-covered callback RVA; every other recovered unit +0 strict.
The first pages and large-poly attempts failed compilation and were corrected before the
successful searches; a model search failed InputsChanged and was repeated with stable inputs.
One redundant neutral pages gate is included in the **15 successful publication gates**;
One final neutral gate verified restored original JSON formatting. Each gate ran the unchanged three-clean-all-eight funnel. No gate refusals or strict/protected losses
occurred this pass. No software algorithm equivalence is claimed from compile/peer checks.

| Image | Strict rows before -> after | Distinct strict RVAs before -> after | Distinct-RVA COFF B before -> after |
|---|---:|---:|---:|
| B2 D3D | 183 -> 185 | 176 -> 177 | 38,240 -> 38,320 |
| B2 software | 132 -> 132 | 125 -> 125 | 15,408 -> 15,408 |
| SDK D3D | 158 -> 159 | 152 -> 152 | 34,736 -> 34,736 |
| SDK software | 114 -> 114 | 108 -> 108 | 13,264 -> 13,264 |

Server1410, Client1726, softsnd182 and ima90 strict rows and their accepted TSV files are
unchanged. Duplicate callback rows add no distinct native source credit. New strict panning UV
is EXACT_MATCH67 native/80 COFF B; these byte measures must not be interchanged.

[Per-unit measurements, all gate receipts and first non-strict differences](../../recon/experiments/renderer_source2_measurements.json)
record source identities, receipt timing windows, failures and residual groups (heuristic only).
[Durable binary/layout evidence](../../recon/experiments/renderer_source2_evidence.md) retains
B2.0 identity hashes, SDK control-flow/call pairs and FastLight registration evidence.
Partial record views still need shared port-header ownership; the gate does not demonstrate a
fully linked standalone renderer. DMatrix maintenance changes four old unproven symbol identities
per D3D image, with zero protected losses.

Measured wall time at handoff: 66.9 minutes; parallel receipt windows are not exclusive work time.


Prior renderer-source pass: [returned handoff](../../recon/results/20261007T202538756851Z-renderer-source-93c8991d9899.json).
Its queue-lifetime exploratory gains were refused for reproducibility; no such source is published here.
Next whole units: world-model geometry, then sky extents jointly with software, then sprite clipping.
Before SDL3 use, validate recovered unproven branches against the measured layouts/call contracts;
strict gates protect matched peers but do not prove behavior of the new algorithms.
The dominant renderer bottleneck is missing first-party LT1 source and internal/TU context.
