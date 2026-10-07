# Renderer-source-2 binary and layout evidence

2026-10-07. All shipping/SDK/sibling PE files were read as data, never executed or modified.
Worker notes below describe private observations before publication. Current canonical status,
strict byte counts, first-pass results, gate receipts and diagnoses live in
`renderer_source2_measurements.json` and `docs/seed_pass/renderer_source_map.md`.
New names/file boundaries are OURS. Binary-guided source has no first-party text seed.
Released headers are included normally; descendant implementation bodies were not copied.

Root integration conclusions: Surface texture+48 and plane pointer+4c; WorldPoly header44
and24-B vertices; LM vertex36B versus Gouraud32B; LM texture queue cache+18 versus
Gouraud+1c. Per clip pass classifications50 and post-output cursor2N are native observations.
Pages preserve dimensions{2,4,8,16}, sparse occupancy stride64 and the observed page-area
skip branch. Model source uses released DMatrix/MatMul, with observed calls fb60/fae0.
FastLight is the measured console name; g_CV_FastLight is an OURS C++ label.

Limits: gates protect strict peers, layouts and reproducibility, not algorithmic equivalence
of new UNPROVEN functions. SDK older monolithic world32e00 is not an exact counterpart
for B2's37b60/3b0a0/3c3f0 bodies; those are compiled without speculative SDK body bindings.
No compiler placement, frame-slot or operand-order sweeps were attempted.


## Dispatcher ancestry

[
  {
    "function": "dispatcher",
    "rva": "0x3da30",
    "native_bytes": 1456,
    "b20_b21_raw_identical": true,
    "b21_sha256": "04041ec548c8b409def128af6dc1169b619f1d078b4fa7c53dc4ccbced533950"
  },
  {
    "function": "queue",
    "rva": "0x3dfe0",
    "native_bytes": 192,
    "b20_b21_raw_identical": true,
    "b21_sha256": "813283d4b5da3438325b9791b4d1330c797b61802a942f6c69830e59839e62c5"
  },
  {
    "function": "setstates",
    "rva": "0x3e0a0",
    "native_bytes": 226,
    "b20_b21_raw_identical": true,
    "b21_sha256": "2a7b96e32c2aab4912f8ef53cfc592f57757ef6f6a2af261837a732921e169d0"
  },
  {
    "function": "unsetstates",
    "rva": "0x3e190",
    "native_bytes": 50,
    "b20_b21_raw_identical": true,
    "b21_sha256": "9b86e08a57b69fd0e9cba07082d48c515f787896d77a3538fdf9ed2a334080cb"
  },
  {
    "function": "panningUV",
    "rva": "0xabc0",
    "native_bytes": 67,
    "b20_b21_raw_identical": true,
    "b21_sha256": "1c1003548b2be1c0589d64b59d126f464d5feb577f41d21353275b4a60f8fd2f"
  }
]


## Lightmap lifecycle

# SDK 24.2a lightmap lifecycle evidence

Static-only comparison of the local SDK 24.2a `d3d.ren` and Blood II 2.1. The SDK file was opened as PE data and decoded with `pefile`/Capstone; it was never executed. The selected SDK RVAs are bound by `recon/renderer/manifest.json` (`d3d_PageInLightmaps` 0x30e80, `d3d_FreeLightmapPages` 0x31950). The raw disassembly is reproducible with `inspect_sdk_lifecycle.py` against `sdk242_d3d.ren`.

| SDK unit | Extent | Measured behavior and algorithm constraints | B2.1 comparison |
|---|---:|---|---|
| Page creator | 0x30ca4..0x30e27, 387 B | Allocates a 0x1c page record and 0x80-byte occupancy bitmap; stores 0x2000 page memory at +8; creates a 64x64 surface from format `global+0xc`; QIs texture into +0x14; links new page at context head, increments context +4 and memory counters. Failures release acquired interfaces and allocated objects. | 0x36a64, 378 B. Same layout and lifecycle; target uses corresponding B2.1 globals/interfaces. |
| Leaf callback | 0x30e30..0x30e7d, 77 B | Iterates Leaf polygon pointers at +0x20 using WORD count +0x24, calls assignment helper 0x312dc for each, and stops on first failure. | 0x36be0, 67 B. Same callback role and offsets. |
| Page-in dispatcher | 0x30e80..0x312ca, 1098 B | Resets timing/metrics; clears Leaf +0x26 tags at 0x30 stride and polygon +0x3c processed flags; branches on BSP +0x2c. The nonzero path builds a per-leaf callback context and calls the visibility walker; zero path directly iterates BSP polygon array +0x4c/count +0x50. It then walks the circular model list at MainWorld +0xac/+0xb0 and assigns each model BSP's polygons. Success frees occupancy bitmaps and reports elapsed time; failure releases pages and clears page pointers at poly +0x2c in main/model BSPs. | 0x36c30, 1053 B. Same branch structure, callback route, world-model traversal, failure cleanup, and field offsets. B2.1 uses `r_RenderWorldBlocks` at 0x40860 and callback 0x36be0; SDK counterparts are 0x36500 and 0x30e30. |
| Polygon/page assignment helper | 0x312dc..0x318f6, 1562 B | First-fit 64x64 packing, 4x4-cell occupancy bitmap, page +4 occupied-texel counter, surface lock/unlock, 16-bit conversion using format shifts/masks, mark occupancy, compute UV1 from Surface vectors +0x24/+0x30, store page +0x2c and X/Y/W/H +0x30..+0x33. Calls page creator 0x30ca4 when no page fits. | 0x3705c, 1547 B. Same broad algorithm and interface/layout evidence; SDK codegen differs. |
| Free pages | 0x31950..0x31a36, 230 B | Frees any remaining occupancy arrays, releases texture +0x14 and surface +0x10, subtracts page memory +8 from RenderStruct +0x48, frees each page, clears context head, and clears page pointers in main/model BSP polygon arrays. | 0x37670, 226 B. Same release order and cleanup graph, with B2.1-specific global/call encodings. |

These are call-linked/shared-algorithm constraints rather than body identity. The current measured normalized full-body match count for these SDK functions is zero. B2.1 page-cluster bodies are raw-identical at their RVAs to B2.0. SDK differences include ICL 2.4 code generation, distinct globals/callee RVAs, timer/debug string references, and a different visibility-walker address; they do not erase the structural call graph or field-offset evidence above.

The dimension-bucket thresholds are independently identical in both binaries: B2.1 RVA 0x4ea90 and SDK RVA 0x44a80 contain `{2, 4, 8, 16}` in the four entries used by the helpers; the adjacent DWORD at +0x10 is `1` and is not read by these fallback branches. Both assignment helpers compare width and height against the four thresholds and, for a dimension above 16, load the fourth threshold at table base +0x0c (16) as fallback. B2.1 loads from absolute 0x1004ea9c at 0x375c3/0x375e5; SDK loads from 0x10044a8c at 0x318a8/0x318cb. Each leaf body reads Leaf* from the first stack argument and observes Leaf offsets +0x20 (polygon array) and +0x24 (WORD count). The shared visibility caller typedef is `TagProcessLeafFn(Leaf*, uint32)` and passes the opaque callback-data second argument from context +0x18, though this lightmap callback body does not read it. Both callbacks pass context/poly/draw-context in EAX/ECX/EDX to their assignment helper. Their 67 B vs 77 B size difference is register allocation/code generation, not a measured layout difference.

Primary evidence paths: `candidates/renderer-source-2/lightmaps/inspect_sdk_lifecycle.py`, `candidates/renderer-source-2/lightmaps/sdk242_d3d.ren`, `candidates/renderer-source-2/lightmaps/b21_lightmap_disassembly.txt`, and `candidates/renderer-source-2/lightmaps/b21_lightmap_static_summary.json`. The source proposal is `lightmap_pages_proposal.cpp`; it is ordinary reconstructed C++ and remains uncompiled/unproven pending integrator review and dual-oracle gates.


## World single-pass polygon

# 0x37b60 world-poly single-pass lightmap draw: scratch evidence and draft status

Status: written-unproven. Candidate: `d3d_worldpoly_singlepass.cpp` (ordinary C++ semantic draft, 14,730 bytes after clipping-capacity audit). It is not in canonical source and was not compiled or gated. No binary was executed; assets were read only. No strict bytes are claimed.

## Extent and ancestry

- B2.1 d3d.ren function extent: RVA `0x37b60` through `0x3b00a` inclusive, `13,483` bytes. B2.0 has the same bytes (parent-measured SHA-256 `dee74986006f17b1b6bca7d6d46e901c42c055044a56187f7f011d6893c895b2`). This constrains the complete target body and makes it the primary algorithm oracle.
- SDK 24.2a does not have a matching prologue/body at a corresponding guessed RVA. Its older outer dispatcher is `0x32e00` and calls six external clip routines; it is organization/algorithm evidence only, not a source copy for this body.
- AVP2-Reconstructed `sys/d3d/d3d_draw.cpp` `FUN_10013f40` supplies only a weak semantic analogue for transform/clip/project/queue. It does not constrain the world-lightmap page or final two-stage path.
- Existing `recon/renderer/common/project_screen.cpp` defines the shared projection operation used in this draft. Existing `d3d_texture.cpp` supplies the `d3d_BindLightmap(LMPoly*)` view at +0x2c..33 and authoritative B2.1 texture layouts. Parent owns the `d3d_BindWorldTexture` source interface.

## Binary-supported algorithm clusters

1. **Input staging and first projection (0x37b90..0x37c49):** reads vertex count at WorldPoly +0x40 and records from +0x44, dereferences each vertex's point pointer, copies XYZ, packed frame diffuse at `0x10052a18`, base UV (+4/+8), and initial lightmap UV (+0xc/+0x10) into 0x24-byte records. With clip mask zero, it projects using the composite matrix at ViewParams +0x1dc. With mask nonzero, it calls `r_TransformFlatClipVertex` at `0x3b010` then clips in camera space.
2. **Frustum clipping (0x37c7d..0x393e1):** six unrolled Sutherland-Hodgman passes selected by mask bits in order near `1`, left `4`, top `8`, right `0x10`, bottom `0x20`, far `2`; increments `g_nClipTests` at `0x100529f8` once for each selected pass. Each pass first stores one DWORD inside/outside result per input vertex, then re-reads that table while emitting edges; it does not reclassify each edge. The target's separated stack table bases are consistent with 50 DWORDs, matching the `int bInside[50]` in the existing LT1 `polyclip.h`. This 50-entry clipping table is distinct from the 64-record vertex staging array. After outputting N records, the target computes N as `(out - oldOut) / 0x24`, then advances `out` by another `N * 0x24`; the next clipping pass therefore begins after an unused N-record gap. Near/far boundaries use `g_NearZ`/`g_FarZ`; side planes are x/y versus +/-z. Crossings interpolate XYZ, both UV pairs, and all four diffuse bytes; RHW is filled after clipping. A fully rejected polygon returns zero before binding.
3. **Post-lightmap reclip and projection (0x394cf..0x3ae57):** if the first pass actually changes the vertex stream, rebuilds source records through helper `0x37760` and repeats camera transform, selected clipping, and projection. If no geometric clipping occurred, helper `0x37830` updates only lightmap UVs in the already projected records. Both helpers consume 0x18-byte source vertices and produce/update 0x24-byte records. Parent/ancestry worker names are `d3d_BuildWorldLightmapVertex` and `d3d_UpdateWorldLightmapUVs`; ordinary cross-TU prototypes remain unproven.
4. **Lightmap binding (0x394cf..0x3951b):** tests WorldPoly +0x18 (dynamic-light link). If non-null, calls `d3d_BindLightmap` at `0x220d0`; on failure it attempts cached binding at `0xc6c0`. With no dynamic links it attempts only cached binding. Both failure paths queue the polygon through `r_QueueFlatPoly` at `0x169e0` and return zero. Cached page is WorldPoly +0x2c; its measured local page fields are memory bytes +8, frame +0xc, D3D texture +0x14. Frame changes add page bytes into RenderStruct +0x44 before stage binding.
5. **Normal texture and draw (0x3ae5a..0x3afe0):** obtains `SharedTexture*` from Surface +0x48, uses normal texture stage, checks/loads/binds its stage-specific texture chain, records stage UV scale, scales base UVs, and leaves lightmap UVs in the active page scale. A missing texture queues the flat fallback. Final call is `DrawPrimitive(TRIANGLEFAN, 0x244, ..., count, 0x1c)` and increments drawn-world-poly counter `0x10052a10`. Texture-change counter is `0x10052934` when the bind changes.

## Layout constraints used

- `WorldPoly`: `Surface* +0x10`, dynamic-light links `+0x18`, lightmap origin `+0x20`, runtime page `+0x2c`, page rectangle bytes `+0x30..33`, packed engine lightmap source `+0x34`, vertex count `+0x40`, source vertices `+0x44`.
- Existing `SPolyVertex`: point pointer +0, base UV +4/+8, lightmap UV +0xc/+0x10, color bytes +0x14..17; stride 0x18.
- `WorldLMVertex` (parent-owned identical declaration): DVector XYZ +0, RHW +0xc, diffuse +0x10, base UV +0x14/+0x18, lightmap UV +0x1c/+0x20; stride 0x24, FVF `0x244`.
- `Surface` texture at +0x48; LM vectors +0x24..+0x38. The candidate delegates LM UV construction to helper source instead of duplicating these calculations.

## Limits / next discrimination

No build, byte-coverage run, or regression check was done under this bounded scratch assignment. The source is therefore `0` strict bytes / `13,483` target bytes written as unproven algorithm guidance. The revision uses a 64-record local vertex staging array, a 50-entry classification table per clip pass, and the dispatcher 512-record clip arena. The target reuses each classification table only after its corresponding pass; polygons larger than 50 entering a pass would overrun the target-shaped table, and the maximum post-clip count is not yet constrained by a confirmed asset invariant. The target-shaped shared cursor also skips N records after each N-record clip output; the 512-record arena must cover both written records and these skipped gaps. It does not establish exact whole-TU statement order, ICL register-entry conventions, or exact stage-state side effects. The color-byte conversion is supported by the target's repeated x87 RC=truncate (`0xc00`) / FISTP / restore sequence. B2.1 base UV scales use the per-stage scale table; SDK scales are read from the bound RTexture leading U/V fields. Next: integrate into the owner's complete d3d draw TU, reconcile shared declarations and binding effects, then run region search against B2.1 and SDK 24.2a while preserving all four renderer-image strict ledgers.


## Gouraud world path

# World Gouraud textured draw evidence (private worker lane)

Scope: candidate `world_textured_proposal.cpp`, B2.1 d3d.ren `0x22ae4..0x240d5` (5,617 bytes), helper `0x9000..0x9290` (656 bytes), queue wrapper `0x24160..0x241cc` (108 bytes). New-source-covered native extents: 6,381 B2 bytes, all written-unproven pending a registered region search/gate; strict gain so far: 0. No renderer oracle search or regression gate was run by this private worker.

## Evidence

- B2.1 `0x24160` is the texture-group Gouraud queue flush and calls `0x22ae4` once per queued poly. It loads clip mask from poly queue item `+0x10`, poly pointer at `+0`, item next at `+0x14`; groups carry SharedTexture at `+0`, item head `+4`, next group `+8`. Queue helper `0x22a20` corroborates the group layout and sets the SharedTexture queue cache at `+0x1c`. Flush clears that field and recycles item/group nodes to their respective StructBank lists. Canonical `g_GouraudQHead` declaration remains `PolyQ*`; candidate preserves it and casts its runtime value to the group view.
- B2.1 `0x22ae4` builds a 32-byte TL stream from 24-byte SPolyVertex records, uses the three RGB light-scale maps with output BGR byte order, applies dynamic lights, transforms/clips with planes in mask order near/left/top/right/bottom/far, projects, binds the Surface texture, scales UVs, and draws a triangle fan (FVF `0x1c4`, flags `0x1c`). Missing texture calls existing `r_ReallyDrawFlatPoly`. Fullbrite uses the texture-data field (`RTexture +0x30` in B2), draws a white diffuse second pass with alpha blending, and temporarily disables fog when enabled.
- B2 helper `0x9000` is a distinct TLVertex-stride dynamic-light body, not the 36-byte lightmap-record helper at `0x378d0`. It walks poly links at `+0x18`, plane at `Surface+0x4c`, light XYZ at `+0x38`, RGB at `+0x30..+0x32`, radius at `+0x128`; it checks absolute plane distance and radial squared distance, attenuates by `1-sqrt(distanceSquared)/radius`, truncates contributions, saturates bytes, and loops the base `WorldPoly+0x40` vertex count. The call passes a third count argument which this body does not read.
- B2.0 and B2.1 bytes are identical for all three extents. SHA-256 B2.1: `0x22ae4/5617 = 7609d8fd0985119a2b66a3d54a4410103e9480d7a3f1f91ddd731585fcfb5521`; `0x9000/656 = 1b0c84a497060b2e462174c85050e2f7292b23a7e1a5933d83b34e461c2688a8`; `0x24160/108 = 212fbaf1c40f897802f94aaf451899ae43dded84b882c2302c0be16ce1ef645c`.
- SDK 24.2a has a call-linked wrapper at `0x21f20..0x21f8e` (110 bytes) called from EndDrawWorld `0x19080`; it calls per-poly body `0x21474..0x21e82` (2,574 bytes). SDK body corroborates conversion, dynamic-light math, UV scaling, and fullbrite pass, but performs older inline projection/clipping with helper calls; it is a semantic/ancestry comparator rather than a direct strict identity. No standalone SDK target for B2 helper `0x9000` was assigned; its work is inline in `0x21474`.

## Build evidence and limits

Manual candidate compilation passed once per front end with `-nologo -Qvc5 -O2 -Qip`, includes `renderer_jupiter`, `renderer/include`, `libs/appheaders`, `libs/misc/common`; SDK compilation also used `/DD3D_SDK242`. Reproducible command is in `compile_candidate.py`. Candidate uses the existing bind/project/transform/flat fallback helpers and released `struct_bank.h`. The bind helper integration and full-image behavior remain untested until the integrator registers and searches this source region. Names and partial view labels are OURS.


## Dynamic lightmap recurrence

# Dynamic lightmap builder evidence

This is a private recovery proposal, not accepted source. The covered B2.1 spans are
`d3d_BuildLightmap` 0x361f0..0x36964 (1908 bytes), `d3d_InitLightmapStuff`
0x36970..0x369c1 (81 bytes), and the adjacent 64-entry intensity-curve setter
0x369d0..0x36a54 (`r_InitSaturateTable`, 132 bytes): 2121 native bytes total. There is a gap/alignment
between the functions. The source proposal currently accounts for all three as
written-unproven (2121 B strict 0 B); it has not been promoted or run through a
gate.

The B2.1 and B2.0 raw spans match byte-for-byte for all three functions. SHA-256
hashes, in order, are `845d8fbd9f984ce8a6d8ffc3f947b9d6fc7e5725e4fe3df939fb1e1e9a5d49c6`,
`4153ed24b832567a6841254cf3238eee25589154e7ef1221d6aa29dfe22d45d8`, and
`61d6f4fe0673d63b002095eb849fe17b3cef41facb68b76acd6113b0f59ae1d0`.

SDK 24.2a provides call-linked same-role anchors: its Build body is 0x30420..0x30ba0
(1920 B), called by SDK `d3d_BindLightmap` at 0x20c97; its table initializer is
0x30bc0..0x30bf6 (54 B), called from SDK `d3d_InitTextures` at 0x2117e; its curve
setter is 0x30c00..0x30c94 (148 B), called at 0x19396. The B2.1 counterparts are
called from `d3d_BindLightmap` at 0x222b3, `d3d_InitTextures` at 0x227e8, and the
lightmap-scale update at 0x19a67. `scripts/deltaclass.py` compares Build as
NEAR_LOCAL_DELTA: 110/117 events, 0.793 event ratio, 0.818 aligned fraction of the
shorter sequence, 16 conditional branches on each side, no direct calls. The init
and setter classify NEAR_LOCAL_DELTA too: 12/8 events (0.700, 0.875 aligned) and
9/12 events (0.762, 0.889 aligned), respectively. This is algorithm/role ancestry,
not exact code identity.

Observed Build ABI is `(LMPoly*, void*, long sourcePitch, uint32 width, uint32 height,
void*, long destPitch)`. `LMPoly+0x10` is a `Surface*`; its U and V vectors are at
`Surface+0x24` and `+0x30`. `LMPoly+0x18` is a `LightLink*` chain; each link has its
light pointer at +4. `LMPoly+0x20` is the lightmap world-space origin. Dynamic-light
records expose flags at +0x28, RGB bytes at +0x30..32, position at +0x38, and radius
at +0x128. This agrees with the current page-in/world-light partial views.

The builder copies the source rectangle when the light chain is empty, returning 0.
With lights, the target uses the first surface axes normalized and scaled by 20 world
units per texel. Symbolic x87 replay of 0x363e5..0x365c4 shows the initial squared
distance is exactly `|lightmapOrigin - lightPosition|^2`; the first sample is at the
origin (no half-texel offset). The native pixel recurrence is `d2 += dU; dU += ddU`,
with initial `dU=2*dot(delta,U)+|U|^2` and `ddU=2*|U|^2`. Per row it advances
`rowD2 += dV; dV += ddV`, with `dV=2*dot(delta,V)+|V|^2` and `ddV=2*|V|^2`.
It resets dU to the same initial value each row: no `2*dot(U,V)` row correction is
present. This likely relies on orthogonal Surface axes; verify their construction
before treating oblique axes as supported. Each sample tests `d2 < radius2`.
The smooth path maps trunc(`(1 - d2/radius2)*63`) through the 64-word Q16 curve and
adds `((2*lightRGB-255)*curve)>>16` to expanded RGB565 channels, clamping each channel
to 0..255 before repacking. The hard path writes the light's packed RGB565 in-radius
and copies the source outside; the target chooses it when the DWORD at B2.1 +0x52b84
is nonzero or light flags +0x28 contain bit 0x10. Root follow-up identified the registered console name FastLight in both images;
the canonical C++ label is the OURS name `g_CV_FastLight`. Smooth mode returns true after at least one in-radius sample;
hard mode returns true after processing pixels, even when none is inside.

`d3d_InitLightmapStuff` fills three 256-word tables at target RVAs 0x548f0, 0x54af0,
and 0x54cf0 with 0, identity, and 255 values. The curve setter builds 64 Q16 values
as `min(intensity * (i/63), 1) * 65536`, truncating to integer. Build references
curve data at 0x547f0 and the clamp-table family beginning at 0x54aee; it also reads
float constants at 0x59130..0x59148 and the FastLight DWORD +0x52b84.

The proposal in `d3d_dynamic_lightmap_proposal.cpp` compiles as a standalone ordinary
source unit under both manifest toolchains. `d3d_texture_candidate.cpp` is a private
integration-context compile only; root prefers the separate TU to preserve strict
texture peers. Both compile under ICL 3.0 and ICL 2.4. No linking, strict
verification, or promotion was performed. Parent-owned decisions still needed: check the three table
declarations against the existing TU/global order before integration.


## Model/FastLight

# Model-pose and FastLight evidence

Read-only measurements from B2.0/B2.1 `d3d.ren` and LithTech SDK 24.2a `d3d.ren`. These are binary/code-layout observations; OURS names remain provisional.

## Model pose bodies

The B2.0 and B2.1 raw function bytes are identical at each measured span:

| B2 RVA | Size | Raw SHA-1 | SDK 24.2a call-linked analog |
| --- | ---: | --- | --- |
| `0x3e1d0` | 245 | `734671c7b06c268070f96311344583516e866187` | `0x33cd0`, 241 bytes; called by SDK helper `0x33dd0` |
| `0x3e2d0` | 1078 | `85bf8685d713e8d25532e6c9383f918b4c14bf62` | `0x33dd0`, 1098 bytes; recursive node helper |
| `0x3e710` | 2787 | `8d28b3673df6bd8a92ca90c74cf1ad0d65008a48` | `0x34220`, 2821 bytes; calls helper `0x33dd0` |

SDK call evidence: `0x33dd0` calls quaternion-to-matrix `0x33cd0` at `0x33fba`, recurses at `0x34069`, and calls SDK MatMul `0xfae0` at `0x34023` and `0x34201`. Wrapper `0x34220` calls `0x33dd0` at `0x34859`. SDK `0x0c480` is a second 241-byte quaternion-to-matrix copy; `0x33cd0` is the call-linked pairing.

In B2 helper `0x3e2d0`, calls at `0x3e523` and `0x3e6ed` target native MatMul `0xfb60`: respectively parent-times-local and destination-times-auxiliary. The latter occurs after descendant matrices are generated. The SDK analog calls `0xfae0` as above. The root wrapper `0x3e710` recurses through helper `0x3e2d0` at `0x3ed7b`.

## FastLight console variable

B2.1 `.data1` entry at RVA `0x4e7ac` contains name pointer `0x100579a0` (`"FastLight"`) followed by value pointer `0x10052b84`. Builder `0x361f0` reads that DWORD at `0x3638e`; it is the only discovered code xref to the value. Nearby entries corroborate the name/value layout: `ShadowLight` (`0x4e784` -> `0x10052b88`), `ShowSplits` (`0x4e770` -> `0x10052b8c`), and `ShowTextureCounts` (`0x4e7e8` -> `0x10052b80`).

SDK 24.2a confirms the same registered name: `.data1` entry `0x44798` contains name pointer `0x1004d990` (`"FastLight"`) and value pointer `0x10048b74`; SDK builder `0x30420` reads it at `0x305fc`. It is the only discovered code xref to that value. `g_CV_FastLight` is a defensible OURS symbol label; the target shows a branch in lightmap color accumulation, but does not establish the stronger semantic label "hard RGB565 mode."
