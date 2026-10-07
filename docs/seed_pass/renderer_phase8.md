# Renderer reconstruction, phase 8

Worker: `renderer-phase7`, continuing at phase-7 commit `a89f678`. Work was
parallelized by software span, scanline/world, model, texture/ramp, sky, D3D
scene, common draw, BSP, sprite and clipper units. Every experiment stayed in
private, ignored scratch; only this worker integrated renderer sources and
wrote renderer status. The engine worker's concurrent changes were left alone.
Shipping images were read, never executed or changed. No commit was made.

## Strict results and acceptance

Before reproduction, the previous status was saved to
`build/renderer_phase8/baseline_status.json`; the initial build reproduced it.
The only acceptance verifier is the unchanged `scripts/build_renderer.py` and
its unchanged `engverify` checks. Compiler flags remain ICL 3.0 P98309 for
Blood II and ICL 2.4 P98012 for SDK, with the existing per-module optimization
choices; the new polygon rasterizer TU additionally enables observed C++ EH.

| image | baseline records / bytes | accepted records / bytes | gain |
|---|---:|---:|---:|
| Blood II d3d.ren | 167 / 35,504 | 172 / 38,112 | 5 / 2,608 |
| Blood II soft.ren | 109 / 14,352 | 126 / 15,392 | 17 / 1,040 |
| SDK d3d.ren | 148 / 32,448 | 150 / 34,880 | 2 / 2,432 |
| SDK soft.ren | 93 / 12,416 | 110 / 13,472 | 17 / 1,056 |

These are emitted-function records, with alignment, using the previous phases'
counting convention. Distinct strict RVAs are respectively 164 -> 169,
103 -> 120, 145 -> 147 and 87 -> 104. Thus accepted gains are new image
locations, not duplicate bodies added to inflate the totals.

`build/renderer_phase8/verify_phase.py` compares **every baseline record** on
all four images by owning object and function, normalizing generated hash names
only for identification. It rejects missing records, changes to baseline
non-strict diagnostics, strict losses, RVA changes and binding conflicts.
The sole changed baseline body is RenderScene, now exact in both D3D images;
every other baseline status, extent, location and diagnostic is unchanged.
There are zero lost strict records, conflicts or missing manifest functions.
The scratch report is `regression.json`; final reproduction and audits are
recorded below when the phase is finalized.

Renderer ownership in the task authorizes direct integration in this tree.
The single-function promotion tool is the engine gate and was not run or
changed. No build or verification script was changed.

## Accepted source

All rows below report `EXACT_MATCH` at both stated locations. The World
Visibility callback also matches at D3D 0x40850 / SDK 0x364f0, 16 bytes each.
Names of fields introduced by this phase are ours; original Windows source
filenames are unknown unless already established by earlier evidence.

| function | canonical TU | Blood II RVA / extent | SDK RVA / extent |
|---|---|---:|---:|
| d3d_RenderScene (Shogo r_RenderScene) | renderer_avp2/d3d_draw.cpp | 0x19970 / 2,528 | 0x19290 / 2,416 |
| CSLEdgeTable scalar deleting destructor | soft/soft_scanline.cpp | 0x11310 / 64 | 0x128b0 / 64 |
| CSLEdgeTable::CSLEdgeTable | same | 0x11350 / 112 | 0x128f0 / 112 |
| CSLEdgeTable::Clear | same | 0x11450 / 80 | 0x129f0 / 96 |
| CSLEdgeTable::Init | same | 0x13590 / 112 | 0x13b10 / 128 |
| CSLRenderer scalar deleting destructor | same | 0x13620 / 48 | 0x13bb0 / 48 |
| CSLRenderer::CSLRenderer | same | 0x13650 / 16 | 0x13be0 / 16 |
| CSLRenderer::~CSLRenderer | same | 0x13660 / 32 | 0x13bf0 / 32 |
| CSLRenderer::Init | same | 0x141c0 / 16 | 0x146f0 / 16 |
| SLPolygonInit | same | 0x13600 / 32 | 0x13b90 / 32 |
| CSLActiveEdgeTable::CSLActiveEdgeTable | same | 0x11030 / 16 | 0x125f0 / 16 |
| CPolyRasterize::CPolyRasterize | soft/soft_polyraster.cpp | 0xa0f0 / 128 | 0xa2c0 / 112 |
| CPolyRasterize::~CPolyRasterize | same | 0xa170 / 144 | 0xa330 / 128 |
| CPolyRasterize::SetDestBuffer | same | 0xa200 / 48 | 0xa3b0 / 48 |
| CPolyRasterize::SetTexture | same | 0xa230 / 96 | 0xa3e0 / 96 |
| CPolyRasterize::SetAlpha | same | 0xa290 / 64 | 0xa440 / 80 |
| r_InitSkyClipperPolies | soft/soft_sky.cpp | 0x7490 / 16 | 0x7680 / 16 |
| r_AlwaysTrue (our callback label) | common/world_visibility.cpp | 0x27c10 / 16 | 0x21f80 / 16 |

Three B2-only clipper callbacks are exact: `TLVertex::OURS_CopyUVFromPair`
at 0x51d0 / 32, `TLVertex::OURS_CopyUVFromVertex` at 0x51f0 / 16 and
`d3d_CopyNoExtra` at 0x5200 / 16. SDK counterparts are unresolved
(UNPROVEN / CONTENT_EQUIVALENT_AMBIGUOUS), with no strict credit. No expected
SDK locations or false NOT_LINKED annotations were added.

### D3D RenderScene

The winning source keeps the shared `g_pSceneDesc` identity as
`LMSceneDesc*`, with an explicitly partial layout: mode 0, tick pointer 4,
frame time 0x68, object list 0xe0 and object count 0xe4. The earlier
`SceneDesc*` declaration had a different decorated identity from already
bound common-draw/lightmap users and caused a binding conflict.

The cloud mip local is a pointer to the four-mip array. Access through
`(*pMip)[0]` preserves the pointer across allocation, reproducing the observed
frame slot instead of recomputing or spilling the wrong value. Three descending
ramp loops use `i=256; while(i--)`, which reproduces SDK lowering while retaining
the B2 match. The frozen winner is
`build/renderer_phase8/d3d_scene/d3d_draw_win_both.cpp`; it is stored canonically
as copy-range edits, recreated through `materialize_seeded.py`.

An intermediate freeze accidentally replaced loop bodies with a control
character through a regex replacement. The canonical rebuild caught a compile
failure. It was corrected using literal header-only replacements from the
valid B2 winner, rematerialized, and rebuilt successfully. No failed candidate
is accepted. The valid frozen file SHA256 is
`3fc9f25af8953bccda49a7ae43443802d5f0bbcd8c49f7af05067f015e47e808`.

Rejected families include constant mip pointers, cached dimensions, disabling
Qip, color-store interleaving, and forcing flat-poly linkage. Disabling Qip
regressed four B2 and three SDK strict peers. EndDrawWorld and LightAdd remain
unchanged; matching RenderScene does not prove its unproven callees.

### Software scanline and polygon state

The scanline source is our binary-derived text, supported by Shogo Linux class
and method names. An edge link is 0x44 bytes. CSLEdgeTable has height at 8,
edge buckets at 0xc, minimum Z at 0x10, polygon count at 0x320b4 and nine
mip scales at 0x320b8; total size is 0x320dc. Its fixed storage is left opaque
in the accepted partial declaration. Scratch analysis resolves temporary
vertices at 0x14 (30 * 32 bytes) and 3,000 edges at 0x3d4 (68 bytes each), but
no unproven storage users were integrated.

The constructor initializes the initted flag after the first four mip scales.
Clear resets each bucket's next then previous link, frees the polygon bank,
resets minimum Z and count. The inline virtual destructor prevents an
incorrect out-of-line duplicate from cross-binding the wrong lifecycle body.
Term helpers remain unproven; their normal/hidden entry distinction is not
masked or padded away. SLPolygonInit clears fields 0x38, 0x10, 4 and 8; its
second unused parameter is supported by the sibling symbol signature.

The minimal active-edge constructor initializes only its vptr. Its class is
declared partially, with no complete size claim and no guessed Term/destructor
implementation. The constructor byte pattern is not unique; explicit expected
RVA and its checked vtable relocation establish the matches. The compiler's
deleting-destructor record remains ambiguous, which is reported separately.
Wider lifecycle/Init/RenderTable candidates were not integrated.

For CPolyRasterize, default flags emitted 32-byte constructor/destructor
wrappers without the oracle's exception lifetimes. `-GX` reproduces those
lifetimes, and explicit `: stipple()` closes the remaining B2 constructor
difference while SDK remains exact. Inline definition of the stipple destructor
worsens both lifetimes and emits an ambiguous extra destructor, so it was
rejected. SetTexture retains texture and mip pointers, avoiding incorrect
metadata reloads; its exact relocations prove the existing `g_WidthShifts`
and `g_TileOffsets[15][256]` identities. SetAlpha indexes the stipple map by
alpha * 100 / 256 and sets the stippled flag for alpha below 255.

Sky integration contains only the circular two-link sentinel initializer.
The much larger DrawSky and CalcSkyExtents approximations remain scratch.
The constant-true World Visibility predicate is an actual observed callback;
its spelling here is the reconstruction's label, not a recovered original name.

### Clipper copy callbacks

The original caller at B2 0x6c21..0x6c40 supplies 0x51f0 and 0x5200 to the
draw callback at 0x26d0; the 0x1000 branch has the same helpers. The consumers
pass destination in ECX and source in EDX. The UV pair helper reads a pointer
from the stack and copies floats to destination offsets 0x18/0x1c, then ret 4.
The UV vertex helper uses the source in EDX but still consumes an unused UV
pointer stack slot supplied by the actual callers (0x6515 and 0x2d52), then
ret 4. The no-extra helper is a ret with no stack argument. The ABI follows
these calls, not an arbitrary signature chosen to match an empty byte pattern.

The two UV-copy helpers are expressed as TLVertex members to model the ECX
destination; method spelling and this source representation are ours, not a
claim about the original API. Both cache the two floats before storing them,
as observed. Only declarations were added to the seeded vertex header; class
size and layout are unchanged. Definitions and the no-op callback were added
to the existing clipper TU. Header edits are stored as copy ranges and inserted
own text, and the own TU is republished by materialize_seeded --recreate.
All existing clippers and projection diagnostics are unchanged on both images.

## Large-unit experiments and residues

All numbers below are **unmasked-byte diagnostics**, never strict credit.
Private probes use unchanged full-module verification with peer objects.
Except for explicitly rejected regression experiments, they preserve all
baseline strict records. No approximate body below was integrated.

| unit / target | result and diagnosis |
|---|---|
| Span callback B2 0x25f20 / SDK 0x22710 | Corrected initial r_DrawTRW hypothesis to r_DrawTRWC. Seven arguments; EdgeCoord is paired `{x, shade}`, not depth. Stipple shift/map use and sampled-zero chromakey distinguish the sibling function. Approximation remains 2,282/2,368 B2 and 2,383/2,496 SDK: major semantic gap. B1 counterpart 0x229d0 supports the callback identification. |
| Stipple initializer 0x26eb0 / SDK 0x234a0 | Baseline 24/2,816 B2 and 84/2,624 SDK remains unchanged. Nearby source/tags are low-confidence TU evidence. Qmem retains constructors but does not close the initializer; do not manufacture symbol-count context. |
| CSLEdgeTable::AddPolygon 0x114a0 | 5,520-byte target. Count guards, transformed 32-byte staging vertices and material preprocessing are recovered; clipping/helper ABI remains incomplete. Shogo AddPolygon 0x27598 / 2,498 is semantic evidence, not interchangeable source. SDK starts 0x12a50. |
| AddEdge 0x12b34 / SDK 0x130a0 | Approximate body remains non-strict; first family 605/648 B2 and 621/632 SDK, branch-aware rewrite 686/724 and 695/708. The target is about 1,067 bytes; missing flags/formulas are substantive. |
| Affine point helper 0x12aa0 | Best own expression-order variant remains 60/144 B2. Z products are point-left, X/Y products matrix-left; x87 interleaves rows and stores Z, X, Y. SDK inlines the corresponding AddPolygon transform around 0x12da0..0x12e73 with view matrix +0x1dc, so no standalone SDK RVA is claimed. |
| CSLActiveEdgeTable / RenderTable | Constructor-only source is accepted; wider lifecycle remains unproven. RenderTable best 186/224 B2 and 157/208 SDK. Its loop, pointer updates and cleanup agree, but the candidate inlines the active-table constructor and lacks the target's internal ProcessScanline body. Narrow and wider trials are separated to avoid counting aliases. |
| SoftwareDraw 0x15ac0 / SDK 0x16000 | Separate-TU source preserves out-of-line scanline/poly setup. Surviving DWordClear's F2 STOSD matches the observed Z clear primitive, but the main function remains 353/404 and 207/256. Ordinary new emits an extra EH state flag; pointer-range/branch order also differs. Inline destructor, qualified/value-init new, signed ranges, switch and do-loop families did not close it. No helper seed was added canonically. |
| Software model dispatch/simple path | Simple path 0x19830 / SDK 0x186f0 remains about 234/272 and 267/304 in the latest variant. Dispatcher calls a hidden x87/EAX entry at 0x15d38; ordinary float/struct-return declarations do not reproduce it. Large 0x15f70 and 0x18130 paths need biased/clipped submission recovery. 0xc684 likely corresponds to perspective triangle drawing, but this provisional name is not a curated atlas fact. |
| InitTextureTables 0x25e50 | Corrected lookup loop bound and actual AppHeaders DList/DLink orientation reduce residue to 6/164 B2 (offsets 0xa7, 0xac..0xb0) / 8/120 SDK (0x7c, 0x81..0x87). Compiler schedules texture-next before palette-next, moving the latter after stack cleanup. Shared-link, aggregate and helper variants do not close it. Reversing prevailing global identity regresses four software peers and is rejected. |
| CalcRamps / BindTexture | CalcRamps best earlier pointer walk remains 876/984 B2 and 1,063/1,144 SDK. Pair unroll, bright pairing and RGB aggregate do not match. BindTexture signed alpha/mip variants do not improve both images. This is source/CFG work, not only frame layout. |
| DrawSky 0x72c0 / CalcSkyExtents 0x5ed0 | DrawSky best valid measurement 161/204 B2, 180/220 SDK; CalcSkyExtents 1,451/1,492 and 1,442/1,524. Scene-object iteration inlines more code and worsens DrawSky. A later trial lacked valid expected-RVA mapping and was discarded. |
| D3D EndDrawWorld | 91/100 both images. Target flat-poly helper calls its actual same-TU large callee through an internal EAX entry. Making the tiny helper externally visible is insufficient. A high-level complete approximation of the 4,871-byte ReallyDrawFlatPoly path only changes 91 to 90; bespoke clipping is missing. |
| Frustrum2 / common-draw pool | Eight known matrix temporaries do not explain frame gaps. Soft target copies seven words with F3 MOVSD; D3D calls memcpy(0x1c). Surviving DWordCopy uses F2 MOVSD and is therefore ruled out. C word-copy loops generate scalar/unrolled stores and worsen deltas. Specular source placement after perspective also loses three pool peers. |
| BSP collector / root | Collector best 106/120 B2 and 82/92 SDK. Root's 0x94-byte frame includes five runtime-initialized XYZ triples and a 0.01 plane threshold; a simple recursion body has only a 0x10 frame. Prepass needs offset-0 list traversal, object duplicate/type/handler/flag filters and subsequent frustum tests. Fixing one filter alone worsens the incomplete body. |
| Sprite pool closure | A private polygrid/sprite split gives 224 bytes but original TU ownership is unproven. Callers and conflicting pool bases are evidence, not permission to split arbitrarily. The experiment was not integrated. |
| Clipper draw callbacks 0x1000 / 0x26d0 | 1,500-vertex stack buffer, ten-byte faces, 24-byte UV records, LOD skipping, six-plane clipping and draw states recovered. Calling current strict clippers from the same TU makes Qip recompile all six and regress them. Separate callback experiments avoid that loss but do not prove original TU ownership. No indirect-call or arbitrary split workaround is accepted. |

The main span's ScanInfo is 64 bytes copied into the callback. It feeds
perspective/depth and shade interpolation; exact field ordering is still under
analysis. Software rasterizer 0x14780 produces shade from diffuse bytes
0x10..0x12 and supplies the callback as its final argument. AVP2 has no software
renderer; its D3D source is not a license to fill these bodies with guesses.

The final D3D diagnostic does include six specialized clipping planes, compiling
to 4,208 B2 / 4,224 SDK bytes, but differs in 3,712 unmasked bytes within its first
4,208 B2 bytes. EndDrawWorld still inlines the flat-queue helper. The oracle's
initial 0x52b8c-controlled polygon/color/texture choice, exact attribute setup
and scratch arrangement remain unresolved. Generic runtime planes, non-type
template parameters (rejected by the older compiler), type-tag specialization
and external helper linkage therefore did not produce a strict winner.
Frozen diagnostic: `build/renderer_phase8/d3d_scene/d3d_draw_sixplane_diagnostic.cpp`.

## Provenance, audits and next work

New software sources are own text with explicit provenance headers. The AVP2
edit is stored only as seed metadata and copy-range edits; own insertions are
not copied seed functions. Scratch, disassemblies and materialized seed text
remain under ignored build directories. No assembly or volatility was invented.
The authentic DWordClear experiment is private and was not delivered as source.

Initial source audit reports no stored renderer file with ten substantive seed
lines; maximum is the unchanged common_stuff.cpp at seven. Small ratio flags
are recorded, not hidden. The inserted-text audit has zero runs of ten lines,
maximum contiguous run eight and zero malformed entries. Final audit results
will be appended with reproduction evidence.

Continue whole-unit work from verified layouts: complete the span interpolation
and strip loops; finish AddPolygon preprocessing and clipping; close active-edge
update/ProcessScanline and model rasterization; then revisit lighting and sky.
For D3D, recover ReallyDrawFlatPoly's actual inline-per-plane body before another
EndDrawWorld attempt. Preserve pool closure while recovering Frustrum2's true
temporary/copy structure. Sprite and callback TU changes require evidence of
the original boundaries, beyond a favorable compiler outcome.

## Final reproduction and changed files

The clean final build is `build/renderer_phase8/final_reproduction.log`, with
zero compile failures. The final status copy and `regression.json` reproduce the
table above. Every baseline record was compared on all four images, including
non-strict rows; there are no normalized-key collisions, lost records, changed
non-strict diagnoses, binding conflicts or missing manifest functions. New
ambiguous records are reported openly: the active-edge deleting destructor on
both software images and the SDK no-extra callback. No verifier or build-script
change was needed. `git diff --check` passes on the owned changed paths.

One earlier integration build crashed ICL in unchanged `d3d_drawstate.cpp`
(`Illegal READ` at address 0x24). Its missing six records failed the regression
check. A rebuild without any source change succeeded, and the subsequent
UV-copy and final complete builds both passed. That failed build is retained
as `integration/build_aet_ctor.log`; it is not used for final counts.

Final audit commands all exit zero:

- `python scripts/seedtext_audit.py recon/renderer`: maximum seven stored
  substantive seed lines; no file reaches ten. Three unchanged small-file ratio
  flags remain; they are not ten-line storage violations.
- `python scripts/seedtext_audit.py --edits`: 108 entries, maximum contiguous
  inserted run eight, zero runs >=10 and zero malformed entries. This global
  count also includes the concurrent engine worker's units.
- Additional `python scripts/seedtext_audit.py recon/seeded/renderer_jupiter/own`:
  maximum two stored seed lines; one unchanged two-line ratio flag.

Logs are `source_audit_final.log`, `edits_audit_final.log` and
`jupiter_own_audit_final.log` under the phase scratch directory. Existing base
repository commit pins were preserved through recreation using process-local
Git safe-directory settings; source/base SHA pins remain explicit. No shared
Git configuration or history was changed.

Atlas facts were added after fresh reads, preserving existing entries. They
cover the verified software class/method identities, D3D scene slot, and corrected
span callback name; unknown Windows TU filenames remain unknown. The provisional
perspective/model and callback labels are documented rather than asserted as
recovered original names. `python scripts/atlas.py` and `python scripts/leverage.py`
were regenerated after final status, with logs under the phase directory.

Owned tracked deliverables:

- `recon/renderer/manifest.json`
- `recon/renderer/common/world_visibility.cpp`
- `recon/renderer/soft/soft_scanline.cpp`
- `recon/renderer/soft/soft_polyraster.cpp`
- `recon/renderer/soft/soft_sky.cpp`
- `recon/seeded/renderer_avp2/seed.json` and `edits.json`
- `recon/seeded/renderer_jupiter/seed.json`, `edits.json` and `own/d3d_clip.cpp`
- `analysis/atlas_corrections.json`
- `docs/seed_pass/renderer_phase8.md`

Generated renderer status, atlas/leverage outputs, scratch sources and test logs
remain uncommitted. The coordinator owns verification and committing.
