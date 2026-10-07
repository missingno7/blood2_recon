# Renderer reconstruction, phase 6

Work starts from `45d0d77`. This phase is partial: the additions below are strict, but the common-draw
TU, scene/world path and large sprite/raster callbacks are not finished. No verifier semantics or
existing TU compiler settings were changed, and this worker made no commit.

## Strict results

The initial canonical build reproduced the supplied baseline. The saved baseline is
`build/renderer_phase6/baseline_status.json`. Counts include function extents, including alignment,
as reported by the unchanged `scripts/build_renderer.py` verifier.

| image | baseline functions / bytes | integrated functions / bytes | gain |
|---|---:|---:|---:|
| Blood II 2.1 d3d.ren | 158 / 34,032 | 167 / 35,504 | 9 / 1,472 |
| Blood II 2.1 soft.ren | 95 / 11,168 | 102 / 12,352 | 7 / 1,184 |
| SDK 24.2a d3d.ren | 141 / 31,184 | 148 / 32,448 | 7 / 1,264 |
| SDK 24.2a soft.ren | 81 / 9,968 | 86 / 11,104 | 5 / 1,136 |

These are the build script's totals over emitted function records. The new common TU emits a second
strict MatMul copy on all four images and a second Mat_Identity copy on the two soft images; their
RVAs were already strict in appheaders_inl_plain.obj. They are not newly reconstructed image functions.
Distinct strict RVAs increase 156 to 164, 91 to 96, 139 to 145 and 77 to 80, respectively. Both the raw
records and the duplicate-copy list are preserved in the comparison evidence; no counting or verifier
logic was changed to obtain these totals.

All additions in this table have `EXACT_MATCH` status. Per-function comparison against the baseline
finds zero lost strict functions. The baseline FastProjection entry improves to strict on each image;
every other baseline entry retains its status, size, RVA, expected RVA and mismatch diagnostics.
Compiler-generated initializer/destructor
hashes are normalized only for comparison identity; verification itself is unchanged. The comparison
and its full evidence are `build/renderer_phase6/compare_status.py` and `regression.json`.

| OURS function name | TU | d3d 2.1 | soft 2.1 | SDK d3d | SDK soft |
|---|---|---|---|---|---|
| r_SetupSkyStuff | renderer_avp2/common_draw.cpp | 0x13240, 208 B | 0x1690, 208 B | 0x14770, 224 B | 0x1750, 224 B |
| r_SetupPerspectiveMatrix | renderer_avp2/common_draw.cpp | 0x131a0, 160 B | 0x15f0, 160 B | 0x146d0, 160 B | 0x16b0, 160 B |
| r_SetupFastProjection | renderer_avp2/common_draw.cpp | 0x13470, 80 B | 0x18d0, 80 B | 0x149b0, 80 B | 0x19a0, 80 B |
| MatMul (released AppHeaders) | emitted in common_draw.cpp | 0xfb60, 544 B | 0x13d0, 544 B | 0xfae0, 608 B | 0x1450, 608 B |
| Mat_Identity (released AppHeaders) | emitted in common_draw.cpp | no additional record | 0x1ac30, 64 B | no additional record | 0x19c70, 64 B |
| compiler-generated ViewBoxDef constructor | emitted in common_draw.cpp | 0xc380, 16 B | 0x8080, 16 B | 0xddd0, 16 B | ambiguous, not strict |
| ProjectVertexWithBias | renderer_jupiter/d3d_clip.cpp | 0x50f0, 224 B | TU not compiled | unproven | TU not compiled |
| r_ProjectSpriteVerts | renderer_jupiter/drawsprite.cpp | 0x2e7b0, 64 B | unproven | TU not compiled | TU not compiled |
| ProjectVertexToScreen | common/project_screen.cpp | 0xaaf0, 112 B | 0x12a30, 112 B | 0x22450, 112 B | unproven |
| r_TagVisibleLeaves (Shogo GLX symbol evidence) | common/world_visibility.cpp | 0x40720, 64 B | unproven | 0x36320, 64 B | unproven |

Absence of a matching standalone SDK helper is not evidence of absence from that build. No new
`NOT_LINKED` declarations were used to hide those unproven results.
The trivial constructor receives the verifier's unique content match on three images; its original
class identity is not established. Its synthesized ViewBoxDef name is ours. The SDK-soft result is
`CONTENT_EQUIVALENT_AMBIGUOUS`; no RVA was forced to convert it to strict.

## Integrated source changes

`r_SetupSkyStuff` computes view-position fractions within the world extents for normal world drawing,
uses half fractions otherwise, and maps them into the scene's sky extents. The layout evidence is
ViewParams position at +0x3b4, sky position at +0x3c0, WorldBsp extents at +0xe0/+0xec, and scene sky
extents at +0x88/+0x94. The final vector `Init` evaluates all three sums before storing them, matching
both compiler generations; three direct component stores did not. The scene declaration keeps the
existing `LMSceneDesc` name, because renaming the global's type produces a relocation-binding
conflict with the already strict lightmap binder. It is a partial layout, not a new complete scene ABI.

The observed Frustrum2 algorithm is now present in that same TU, with an expanded ViewParams layout,
viewbox/pose copies, quaternion rotation, screen/projection matrices, viewpoints and clip planes.
This real caller restores the Qip register entry of FastProjection and the perspective helper.
Perspective uses a static helper, matrix in EAX and near Z in the x87 stack. Its angle is the binary's
float-rounded pi/4 widened to double (0.7853981852531433, not full-precision pi/4).
The matrix operations emit the already released AppHeaders MatMul, which is strict on all four images.

Frustrum2 itself is explicitly **UNPROVEN**. The original's integer conversions use x87 rounding;
the C casts and expression/storage order still need reconstruction. A reviewed intermediate mistake
used `1-COP` in the shear numerator; direct target-pool decoding and instructions require `0-COP`,
which the stored source now uses. No invented asm, volatile, optimization pragma or placement device
was introduced. This is an incomplete reconstruction with genuine caller context, not a strict
claim for the large function.
Review also restored the separately written near/far world-plane normals: the target computes each
from the corresponding camera-plane vector and the transposed inverse-view 3x3, then computes its
distance. Reading only the side-plane loop had incorrectly suggested those two normal writes were
absent. The parent checked the source/matrix pointer offsets directly before storing that correction.

`ProjectVertexWithBias` uses the device-times-projection matrix at ViewParams +0x15c. It computes a
biased inverse W for depth/rhw and an unbiased inverse W for x/y. A temporary vector and z/rhw-before-x/y
stores reproduce the target's x87 schedule. All six existing clipper functions remain strict on both
d3d images. The 224-byte extent contains 220 bytes of instructions.

`r_ProjectSpriteVerts` decrements the vertex count before calling the cached projection helper and
advancing a 32-byte TLVertex. The existing sprite transform remains strict on both Blood II images.
Its 64-byte extent contains 50 bytes of instructions.

`ProjectVertexToScreen` uses the six cached coefficients at ViewParams +0x21c..+0x230, writes reciprocal
Z to rhw, and projects x/y/z in the original order. Its 112-byte extent contains 107 bytes of instructions.
The source is ours, with an explicit unknown original TU and uncertain SDK-soft standalone location.
The manifest compiles it with the measured drawing-path `-O2 -Qip` flags, retaining the existing
toolchain selection. Its symbols bind consistently with the sprite caller and the rest of the module.

`r_TagVisibleLeaves` restores the internal call to static `r_VLTagPolies(int)`. It selects mode 0
only when the viewer-leaf pointer is non-null, BSP leaf-list data is nonzero and the console variable
is false; otherwise it selects mode 1. The names have Shogo GLX symbol/call-graph evidence, while
other unestablished names are explicitly ours. The wrapper is strict in both d3d images, including
consistent global and helper-target bindings. Its SDK call proves the helper location at 0x35f20.
The new TU inherits the existing drawing-path O2/Qip settings on all four images. A tested O1 d3d
variant changes the wrapper to a shared epilogue, leaving 17/44 unmasked bytes different, with no
strict gain; it is not integrated. Existing TU settings remain unchanged.

The real helper body follows the observed PVS-context setup, BSP prepass, leaf/object/attachment
walk and common polygon tail. Parent review corrected a pointer addition to the actual pointer
load at link-data +0x18, restored the mode-0 fallthrough and mode-1 prepass, and corrected the
poly +0x3c clip mask, plane tests, dispatch and alternate root path. The queue reads/decrements its
live count and finishes at UINT_MAX as in the target. Mask zero still dispatches; clipping rejects
outside planes and clears fully-inside bits. The decoded pool values are 0.01f and 0.0f. It calls the
separate root at 0x3fdd4 with depth disabled only under the observed alternate-state predicate.
This review does not establish the helper as strict: callback/root bodies, complete original TU
context and remaining expression/register order are unfinished. The helper stays **UNPROVEN**
on all four images, and the soft standalone wrapper locations are unestablished.

The seeded changes were regenerated through `materialize_seeded.py --recreate` from whole private
unit directories. Both seed repositories retain their pinned revisions and base-file hashes. Only
`common_draw.cpp` changed in renderer_avp2; only the two own files changed in renderer_jupiter.
An intermediate staging error left scratch-relative includes in the clipper source; this was corrected
to the normal `3d_ops.h` and `polyclip.h` includes before the successful integrated build.

## Rejected experiments and residues

The numbers below are unchanged-verifier differing **unmasked** bytes at expected locations, not
strict credit. Normalized instruction differences used in scratch are only search guidance.
`build/renderer_phase6/residue_diagnostics.json` records per-image, per-function first differing
unmasked byte, RVA and candidate extent for every canonical non-strict expected function; it is
read-only diagnostic evidence, not a new verification rule.

The integrated Frustrum2 remains UNPROVEN at 0x13e00 / 0x2340 / SDK 0x15390 / SDK-soft 0x2360,
with 3,357/3,532, 3,956/4,048, 3,477/3,660 and 4,011/4,144 differing unmasked bytes, respectively.
Those comparisons cover the compiled candidate footprint, not the entire larger original function.
Their first differences are +0x5, +0x0, +0x5 and +0x0, respectively.
The world helper differs by 711/776 unmasked bytes at d3d 0x40340 and 778/828 at SDK d3d 0x35f20;
both first differences are +0x7. Its soft locations remain unestablished, with no strict hit.

| function / TU | baseline 2.1 delta | SDK delta | experiment / diagnosis |
|---|---:|---:|---|
| d3d_RenderScene / d3d_draw | 1,422 / 1,796 | 1,285 / 1,684 | Both originals spill the cloud mip pointer pData+0x48 across dalloc. Pointer/reference/helper and by-value variants did not restore that slot; subsequent candidate frame slots remain four bytes lower. |
| r_EndDrawWorld / d3d_draw | 91 / 100 | 91 / 100 | The original calls r_DrawFlatPolies at 0x19260; our compiler inlines the same queue loop. There is only one original callsite and no discovered address reference. Caller/TU inlining remains unresolved. |
| r_DrawLightAddPoly / d3d_draw | 68 / 816 | 836 / 912 | DVector Init variants worsened scheduling. Of 120 sampled coordinate-store permutations, 3,4,0,2,1,5 reduced 2.1 to 60 / 816 but worsened SDK to 844 / 912. Rejected under the four-image rule. |
| d3d_ProcessParticleSystem / d3d_particles | 37 / 272 | 16 / 292 | Tested local order, scopes, signed loops, rejection blocks, return order and aliases. The known layout fits the accesses; register allocation and failure-cleanup placement remain, with no strict winner. |
| d3d_Init / common_init, d3d images | 451 / 764 | 462 / 796 | Requested-device success-block placement remains. If/else and static selection-helper families did not match. |
| d3d_Init / common_init, soft images | 484 / 1,080 | 513 / 1,144 | Same search families; no strict gain. |
| d3d_StrUpper / common_stuff, soft | 40 / 76 | 6 / 92 | Index/pointer order, declarations and neighboring-function context did not reproduce the operand/register order. |
| d3d_CreateContext / soft_context | 187 / 848 | 616 / 832 | Intensity loops already have the target instruction sequence. The sky WorldPoly cursor uses base +0x44, stride 0x18 and end +0x60; end-pointer/do/while/indexed variants failed. Best SDK variant 261 / 848 worsened 2.1 to 222 / 848. |
| d3d_BindTexture / soft_texture | 1,340 / 1,456 | 1,333 / 1,472 | Unchanged; no strict winner. |
| r_CalcRamps / soft_texture | 1,124 / 1,224 | 1,088 / 1,192 | Current mismatch is broader than a frame offset: scratch classification shows differing control flow/call structure. Do not describe this as merely the earlier 16-byte frame residue. |
| d3d_GetPaletteData / d3d_texture | 1,023 / 1,164 | 989 / 1,072 | Pointer aliases worsened it; local reordering was unchanged. Reversing the final condition improved one 2.1 byte only, remaining unproven. |
| d3d_TransferTexture / d3d_texture | 1,272 / 1,864 | 1,284 / 1,812 | A Surface alias improved 2.1 to 1,256 / 1,848 but worsened SDK to 1,310 / 1,812. Lock descriptor/frame/register allocation remains unresolved. |

The sprite biased-projection copy at 0x2e6d0 has the same 220-byte instruction sequence as 0x50f0.
Appending the own body to the current partial sprite TU gives raw equality, but `CODEGEN_EQUIVALENT`
because the constant-pool symbol binds incompatibly with the strict transform at 0x2cbd0
(pool bases 0x58ec0 versus 0x58f4c). It is not promoted. The original sprite TU's other pool users or
stronger original-TU evidence are needed; arbitrary splitting would conceal the problem.

GetSpecularFromPoint has a scratch candidate using the verified lighting-grid origin, strides and eight
samples. Weighted interpolation fits the target operations better than subtraction interpolation,
but its stack arrays, spills and instruction topology are not strict. The real Frustrum2 caller now
closes the earlier perspective/FastProjection register-entry residue. GetSpecularFromPoint and
InitFrame remain separate work needed to finish the actual common TU and its pool users.

The large draw callbacks at 0x1000/0x26d0 include clip-plane trees, six clipping calls, projection,
UV/color callbacks and device setup. The AVP2 descendant's ModelDraw class is useful ancestry evidence,
but its layouts cannot be copied into a meaningful LT1 body. No strict callback is claimed.

The expanded scratch InitFrame body compiles on all four configurations, with frame-code wrap reset
and MainWorld fog-grid interpolation. It remains approximate, particularly its grouped unnamed
output state, and is not integrated. At RVAs 0x135c0 / 0x1a40 / SDK 0x14b00 / SDK-soft 0x1b00,
the verifier reports respectively 1,729/1,804, 2,571/2,684, 1,672/1,772 and 2,409/2,508 differing
unmasked bytes over the candidate footprint. These are not full-target coverage measurements.
The reset clears leaf WORD +0x26, object WORD +0x6c through FastNode DLinks, point low WORD +0x0c,
poly WORD +0x3a, then repeats the leaf pass, for both the main BSP and model BSPs. This duplicate
pass is visible in the target and was preserved in the scratch source.

InitTextureTables was also revisited with the phase-4 whole-TU `sfirst.cpp` hypothesis. It gives
`CODEGEN_EQUIVALENT` on both soft images: raw code equality, but the palette-list +4/+8 relocation
pair is crossed, while the texture-list order agrees. Direct list initialization, reversed chaining,
head and field-pointer aliases compile back to the same order; a word-array form differs further.
The whole-TU hypothesis loses four previously strict functions on each soft image. It is rejected,
and the canonical table initializer remains unchanged.

## Verification and licence hygiene

Reproduction uses `PYTHONHASHSEED=0`, materializes renderer_surface, renderer_jupiter, renderer_avp2,
renderer_misc and stdlith, then runs `python scripts/build_renderer.py`. The engine's stdlith is
materialized/compiled read-only. The renderer verifier and build script were not edited.

The materialization/build reproduction passed and produced the exact integrated counts above
(`build/renderer_phase6/final_reproduction.log`); the subsequent per-function comparison exited 0.
There are no binding conflicts or missing symbols on any image.

`seedtext_audit.py recon/renderer` exits 0: no file has ten substantive verbatim seed lines, the maximum
is seven in unchanged common_stuff.cpp, and the four tiny-file ratio flags remain unchanged.
The new project_screen.cpp has zero matches; world_visibility.cpp has five matching substantive
lines out of 126, below the ten-line limit. The renderer_jupiter own files have two matches each
(clipper 2/68, sprite 2/6 substantive lines); the sprite ratio flag reflects its small size, below the
ten-line policy limit. renderer_avp2 stores no plain source files. `seedtext_audit.py --edits` exits 0:
104 entries, maximum contiguous matching run eight, zero entries with a run of ten, and zero malformed
entries. The changed common_draw inserted text has one matching substantive line and longest run one.
Evidence is in `build/renderer_phase6/audit_summary.json`, `final_source_audit.log` and
`final_edits_audit.log`.

Scratch source, disassembly, failed variants and experiment history stay under git-ignored
`build/renderer_phase6/`; none is a public-source deliverable. No seed source is quoted in this report.

## Remaining work

Finish the actual common_draw callers and constant-pool users in original order; then the sprite TU
pool closure and full draw/clipper bodies. RenderScene's spill and EndDrawWorld's inlining need new
whole-TU hypotheses. Continue the world/BSP path using the verified engine wave-4 layouts, and the
software drawing path with a measured LT1 mapping before source adaptation. InitTextureTables has
no accepted change. The SDK-only SetPolyFunctions/CreateAndLoadTexture residues and the
common static initializer remain unchanged as well.

Owned canonical files changed: `recon/renderer/manifest.json`, new
`recon/renderer/common/project_screen.cpp` and `common/world_visibility.cpp`, renderer_avp2 `edits.json`/`seed.json`, renderer_jupiter
`seed.json`/`own/d3d_clip.cpp`/`own/drawsprite.cpp`, and this report. The build-generated
`analysis/renderer_recon_status.json` records the result. Concurrent engine-worker changes are
outside this renderer phase and are not attributed to it.
