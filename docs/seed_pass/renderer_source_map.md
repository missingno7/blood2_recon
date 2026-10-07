# LT1 renderer source map

2026-10-07, `renderer-source`, worktree `renderer-phase9`, synced with `main`.
This is the starting map for future renderer recovery; older phase documents are history.
RVA means image-relative address. Native body bytes exclude alignment and are distinct from
COFF/accepted-ledger bytes. Names and source boundaries marked provisional are OURS, not
recovered Monolith symbols. Only EXACT_MATCH/FUNCTION_MATCH_STRICT are proof.

## Evidence that actually helps

The [verified renderer ABI](renderer.md), released AppHeaders, and engine wave-4
[`de_world_lt1.h`](../../recon/engine/include/engine_avp2/de_world_lt1.h) constrain interfaces
and offsets: MainWorld 0xcc, WorldBsp 0x168, Node 0x34, FastNode 0x18, Leaf 0x30,
Surface 0x5c, WorldPoly 0x50, Portal 0x24. Surface +0x48 is SharedTexture*, whereas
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

Ranges below are call/link-order regions or bounded body anchors, not a claimed historical TU
partition. Canonical source status refers to the current ordinary-source tree; private recovery
is explicitly named. Software sharing is established per helper, not assumed for whole backends.

| Unit | D3D 2.1 extent / software anchor | Evidence and current source | Blocker / next discriminator |
|---|---|---|---|
| World/BSP visibility | 0x3f370..0x41070, 13 bodies / 7,332 B; shared soft collectors 0x27b90..0x27c16 / 103 B | Engine layouts, 2.1/SDK instructions, leaf/portal bitstream and RenderScene/lightmap callers. Existing strict collectors/tag wrapper: 352 D3D COFF B; 128 soft B. Private candidate adds six complete algorithm bodies representing 5,910 native B, all written-unproven. | Original TU boundary/register continuations; source-file separation prevents unwanted walker inlining. Object/leaf frame stamps, callback argument +0x18 and exact-fit buffer rejection are observed. Flag 8 meaning and visibility-list size semantics remain unnamed. |
| World polygon rendering | 0x37b60..0x3f200, 11 bodies / 30,280 B; textured body 0x22ae4 / 5,617 B | RenderScene -> EndDrawWorld -> dispatcher 0x3da30 -> 0x37b60/0x3b0a0/0x3c3f0; projection/clipping calls and X/Y/SX/SY diagnostic. Strict transform 0x3b010: 133 native / 144 COFF B. `d3d_draw.cpp` has adjacent state/frame source; main large bodies unwritten. | Largest coherent missing source unit. Recover lightmap vs Gouraud/flat dispatch and vertex formats before porting large loops. AVP2 `unk/10034000.cpp` is a later combined-unit hypothesis only. |
| Lightmap pages | 0x36a64..0x37b60, 8 bodies / 4,268 B; texture-side init 0x21410 | Page-create failure and page-in timing strings; CreateContext calls 0x36c30, which calls 0x3705c and visibility walker 0x40860. Page-in 1,053 B; packing helper 1,547 B. Ozymandias page-in 0x214e6 confirms world leaf/poly tables and per-page lifecycle at a different body shape. Main page region unwritten; texture-side lifecycle already has source. | TNN/Sanity page-in near-unique scores .672/.667 constrain a comparison, not the packing algorithm. Ozymandias lower helper 0x20ce4 (1,712 B) is a useful next static discriminator. AVP2 lightmap/page sources differ in generation and ownership; establish page cache/staging records first. |
| Models / shadows | transform 0x10c50/0x10cd0/0x10d10; setup/draw bodies 0xcb80, 0xe680, 0x11230; provisional later draw group 0x24930..0x29b50 | Verified model records Face 10, Vertex 28, Node 56, Anim 116; transform helpers strict. `setupmodel.cpp`/`drawmodel.cpp` contain partial source. AVP2 setup/shadows near helpers: 612/613 D3D B, 924/153 soft B. | Main draw ownership and shadow/lighting branches remain unproven or unwritten. Measure per callback; the 94-B entry 0x12670 does not cover the model renderer. |
| Sky | extent 0x2ce30 / 5,187 B; soft 0x5ed0 / 5,091 B; wrappers 0x2e280 / soft 0x72c0, each 456 B; soft box 0x1d770 / 793 B | High-confidence Shogo GLX `r_CalcSkyExtents` name, unique constants and neighboring calls. `soft_sky.cpp` has partial unproven box source. Main extents bodies unwritten. | Recover polygon clipping/extents together across both backends. Jupiter `drawsky.cpp` constrains sky-view setup, not this whole extents algorithm. AVP2 world-model sky drawing is a separate later algorithm. |
| Portals | test 0x13310; soft 0x1760; SDK 0x14850/0x1830 | `common_draw.cpp::r_IsPortalVisible` is strict on all four images: eight box corners against six view planes. Portal records/flags feed recovered visibility lists. | Do not reopen the strict test. Portal-ID/list0 semantics and sky portal submission remain source questions. A separate unlocated portal test is not a residue. |
| Sprites | rotated 0x2e7f0 / 7,565 B, ordinary 0x307b8 / 9,378 B; soft 0x1de80 / 5,819 B and 0x1f540 / 8,961 B | B2.0 binary ancestry; ABI object header; `drawsprite.cpp` partial written-unproven large bodies and strict bounded projection helpers. AVP2 near helper contribution only 191 B. | Recover billboard/rotatable clipping, payload layout and colour/state rules together; later helper hits do not supply these large callbacks. |
| Particles / object queues | object draw 0xaef0 / 3,598 B; queue 0x29b50..0x2a240; soft batch 0x19a80 / 2,433 B, system 0x1a5a0 / 1,674 B | Queues/module dispatch have extensive strict source. `d3d_particles.cpp` ProcessParticleSystem is written-unproven; main per-object/batch bodies unwritten. B2.0 corroboration; AVP2 near helpers only 344 B. | Separate queue bookkeeping from particle geometry/lighting/segment intersection; recover the large bodies, not queue permutations. |
| PolyGrid / lines / world models | PolyGrid 0x2a36c / 9,444 B, soft 0x1b24c / 8,869 B; lines near 0x241d0/0x247b0; world-model queue/draw 0x32c60..0x36a64 | Strict ordinary queue source; verified type dispatch. Large PolyGrid B2.0 ancestry, AVP2 near helpers only 53/151 B. World-model cluster has large 0x337a0 / 6,511 B and 0x35110 / 3,713 B bodies. | Main geometry is unwritten; line/world-model internal subdivisions provisional. Verify caller/type and vertex layout before assigning names. |
| Texture / surface / optimized 2D | 0x1ded0..0x22a00; software texture/surface backend separate | Verified RenderStruct slots, SharedTexture/TextureData ABI and many strict functions in `d3d_surface.cpp`, `d3d_optimizedsurface.cpp`, `d3d_texture.cpp`. Palette/TransferTexture/CreateAndLoadTexture have written-unproven source. | Residue is conversion/upload/lifetime source delta; LT1 DX6 versus AVP2 DX7 interfaces matter. Lightmap ownership crosses this boundary. |
| Device / frame / view | common 0x131a0..0x16970; device 0x1c6e0..0x1ded0; RenderScene 0x19970 | RenderStruct/SceneDesc ABI and DX6 API calls; common/device source exists, much strict. RenderScene already strict (2,528 COFF B). InitFrame/InitFrustrum2 and Init retain unproven source. | View construction/state lifetime need source structure; RenderScene is not missing. AVP2/Jupiter constrain semantics selectively, not DX interface substitutions. |
| Math / clipping / intersection | early 0x1000..0xac10; intersection 0xc390 / 691 B, soft 0x8090 / 845 B | `d3d_clip.cpp`, `d3d_clippoly.cpp`, transform/projection TUs give strict and partial source. Large early bodies 0x1000/0x26d0/0x5250/0x6d10/0x95a0 remain unassigned. AVP2 intersection source measured MAJOR_SOURCE_DELTA (~.23 event ratio). | Inventory clip-vertex variants and caller argument types before assigning the early bodies. Intersection is a bounded algorithm opportunity, not a near-byte seed. |

Unassigned bodies and runtime-library tail must remain visible; this table does not turn
contiguous spans into source coverage. Atlas strict fields are stale and are not used as proof.
Fog/light tables recovered by the engine constrain layouts; no renderer lighting algorithm is
claimed from their existence alone.

## This pass: source, measurements, and handoff

New D3D native bodies: attachments 0x3f370 (127 B); leaf tagging 0x3f490 (899 B);
BSP prepass continuation 0x3f824 (1,451 B); ordered draw continuation 0x3fdd4 (1,375 B);
fast visibility entry 0x40860 (1,210 B); continuation 0x40d20 (848 B): **5,910 B written,
0 B newly accepted strict**. Two four-byte entry thunks are excluded. SDK counterparts are
0x34ec0, 0x34fd0, 0x35354, 0x35924, 0x36500, 0x369c0. Software algorithm equivalence is not
claimed, but all four images compile and retain their strict functions.

The first whole-TU search gave 0/0/0/0 new strict functions across the four renderer images;
two further algorithm rounds also gave zero. The fourth round's released
`CMoArray<WorldPoly*>(500)` lifetime candidate gave exploratory +1 D3D / +2 SDK D3D:
80-B initializer in each and a 32-B SDK template helper. Native queue initializer/destructor
represent another 118 B (73 + 45); these are **unaccepted**, not strict source coverage.
The SDK helper is another object-symbol row at already covered RVA 0x28170, not 32 new native
bytes. Exploratory row gains must not be added to distinct-RVA coverage totals.

Gate 1 (v4, neutral): three clean all-eight builds passed, zero strict/ledger/protected-state
regressions; [receipt](../../recon/results/20261007T195330062320Z-worker-18275e4eb97d.json).
Gate 2 (queue lifetime v5): refused at clean stored-form reproducibility. Two retained diagnostic
builds reproduced the refusal: generated destructor identities differ and the unproven queue
helper varies 416/432 B. Do not normalize away real code changes or weaken the verifier.
The two D3D queue-helper bodies first differ at byte 31, with 160 overlapping masked-byte
differences; this is not only trailing alignment. No compiler-option or byte-order sweep followed.
Search gain [receipt](../../recon/results/20261007T195424812210Z-renderer-source-c822251e0b92.json)
is exploratory. Reviewed generated-symbol manifest evidence is necessary but insufficient.

Accepted distinct-RVA ledger totals remain unchanged: D3D 176 / 38,240 B; soft 125 / 15,408 B; SDK D3D
152 / 34,736 B; SDK soft 108 / 13,264 B. Fresh baseline builds already have more strict rows
than that ledger (183/132/158/114 respectively); object-symbol rows can include duplicate RVAs,
so these counts are not interchangeable with distinct-RVA totals. These are baseline rows,
not this pass's gains. Fresh strict COFF row-byte sums are 39,264 / 16,176 / 35,760 / 14,000 B.
The other images' fresh strict row counts are Client 1,725, Server 1,410, softsnd 182, ima 90,
also unchanged by the successful neutral gate.

First non-strict differences for the six new bodies, diagnostic masked comparisons (not proof):
attachments D3D/SDK offset 0/0; leaf 18/17; prepass 10/10; ordered draw 6/6;
visibility entry 0/0; recursive continuation 5/5. Prepass/draw comparisons start at the
four-byte entry thunk. The existing tagger first differs at offset 4 on both D3D images:
1,169/1,138 differing bytes in the combined candidate. Software has no mapped expected RVA
for these added algorithms; it supplies compile and strict-peer checks, not semantic equivalence.

Gate 3 (v6, accurate Surface texture naming, queue lifetime still external): three clean
all-eight builds passed with no gains/losses; [receipt](../../recon/results/20261007T200940598893Z-worker-341f52ec4114.json).
This is the neutral source-maintenance winner. Private winner and reproducible patch are
returned to the designated integrator; no worker
canonical source/manifest/provenance/state publication. `world_visibility_split.cpp` plus proposed
`fast_visibility.cpp` privately compiles all four renderer images without strict loss and keeps
the 5000-pointer walker frame out of the tagger (tagger 992/1040 B versus combined 1440/1488 B).
This is evidence for a boundary, not confirmed historical file ownership or an accepted cluster.
Original names/file boundaries remain unresolved. A new TU needs reviewed ownership, manifest,
provenance and a fresh all-eight promotion gate.

Durable source: [winner patch](../../recon/experiments/patches/13b03717bf2c68b4bfa4112c89181cde33988585650e0d1cac1cbac965e88f91.json),
[proposed split world patch](../../recon/experiments/patches/628db060a624b017e6f3de435cba54dc80f48cf9f84756aad6625ca9553924da.json),
[proposed fast walker source](../../recon/experiments/source-proposals/04dd8bbf25860cc66bec39e8600266bed99f868ae4bdae6dd8cbac4d165ce5ad.cpp).
The latter is BINARY_DECOMPILED with no source-text seed; its new canonical path and provenance
entry are proposals for integrator review. Approximately 50 minutes elapsed in this pass,
including evidence follow-ups, four searches, three gate attempts and private boundary/reproduction
diagnostics. No compiler permutation sweep was run.
[Returned region handoff](../../recon/results/20261007T202538756851Z-renderer-source-93c8991d9899.json)
contains all eight baseline facts, source identities, gate receipts, tested families and durable
Ozymandias/byte-difference evidence. The integrator can apply the winner with the unchanged
`promote.py --suite renderer --tu world_visibility.cpp --patch WINNER --allow-neutral` funnel.

Next units: resolve the world visibility source boundary/lifetime handoff, then recover the
lightmap page unit and the large world-polygon draw unit using both D3D snapshots and software
geometry constraints. Sky extents is a useful cross-backend unit if those layouts remain blocked.
The dominant bottleneck is missing first-party LT1 renderer source and internal vertex/page/model
records; frame-slot and operand-order sweeps cannot supply them.
