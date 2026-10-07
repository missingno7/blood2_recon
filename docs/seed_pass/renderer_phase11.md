# Renderer reconstruction, phase 11 / 11b: completed source contexts

Worktree `D:/Prog/blood2_recon_wt_renderer`, base `f35b006`; the main checkout and
shipping images are read-only static oracles. No oracle executed or patched,
compiler/verifier weakened, history changed, or shared library edited.
The parent integrated; Luna workers used private source copies.
Only `EXACT_MATCH` / `FUNCTION_MATCH_STRICT` count.

## Results and acceptance

Coordinator committed the first phase-11 checkpoint as `ded2bfd`. Phase 11b resumed
at 183 / 39,264 B (B2 D3D), 130 / 15,888 B (B2 software), 158 / 35,760 B
(SDK D3D), and 112 / 13,712 B (SDK software), with D3D first and a 100-minute
time box. Completed pass callers were integrated as a small verified increment.

Both selected contexts compile under B2 ICL 3.0 and SDK ICL 2.4. All original
strict functions, accepted intermediate gains, NOT_LINKED/IGNORED facts, bindings
and vtables were checked. Full build and per-function comparison report zero
strict regressions on all four renderer images. The original eight-image ledger
rows are preserved; other suites were not rebuilt or modified.

| Image | Baseline records / bytes | Final records / bytes | New distinct bytes |
|---|---:|---:|---:|
| B2 D3D | 177 / 38,704 | 183 / 39,264 | 304 |
| B2 software | 130 / 15,888 | 132 / 16,176 | 288 |
| SDK D3D | 155 / 35,408 | 158 / 35,760 | 288 |
| SDK software | 112 / 13,712 | 114 / 14,000 | 288 |

Record totals include multiple reconstructed COMDATs matching the same location.
New distinct bytes are counted separately and do not imply any large body is
proven. Full measured rows, source hashes, target extents, first differences and
helper gains are in [renderer-phase11-closure.json](../../recon/experiments/renderer-phase11-closure.json).
Build/check artifacts remain ignored in `build/renderer_phase11/`.

## Selection and closure status

The byte inventory ranks sprite (55,097 bytes across four callback clusters),
model (49,537), then common drawing (36,842). These are sums of static target
extents for prioritization, not ownership proof. Sprite and common drawing were
integrated; model ownership/body gaps prevented treating it as a closed third TU.
The nearby lightmap body at B2 D3D `0x37b60` was excluded because phase 10's
private placement in `d3d_draw.cpp` did not establish its historical owner.

* `common_draw.cpp`: all eleven identified semantic functions plus generated
  initialization are implemented in the measured common-draw bounds. Frame setup
  and the fourteen-argument frustum wrapper are newly represented. Exact header
  context and several layout/field interpretations remain unproven.
* `drawsprite.cpp`: transform/projection helpers, callback, rotatable/world-clip,
  frustum clip, light/color, state and software raster bodies, and list-pass
  callers now have compiling ordinary bodies. The newly identified B2 bias
  projection helper at 0x2e6d0 is also implemented and remains UNPROVEN. SDK variants are included in the
  manifest. This closes the identified draw family, not a proven historical TU:
  pre-frame/process functions remain in their protected strict object-queue TUs,
  and historical software clip-TU boundaries remain provisional.
* `drawmodel.cpp`: private exploration only. Large software callbacks and a D3D
  neighbor remain missing; outer draw paths are materially incomplete. No model
  source, manifest mapping or strict claim was integrated.

Inventories are baseline selection snapshots; the closure JSON is final state.
Original names, local overlay labels and SDK counterpart identities remain
provisional unless independently strict. Compiling these COFF objects does not
prove an executable renderer or the runtime correctness of best-effort raster code.

## Common drawing convergence

The phase 10 basis attempt retained the 0x24-byte unknown area at +0x390 and
added three vectors, shifting later fields. Replacing the area preserves position
+0x3b4 and sky position +0x3c0. Released basis/transpose operations and rounded
viewport screen fields are now represented. Basis output ordering is still a
hypothesis. The LT2 normalized far-projection addition was falsified by LT1 stores
and removed before integration.

Frame setup uses the observed WORD frame codes and rollover clears, contiguous
16-byte point records, scene/context and clip-mask stores, BGRA packed colors,
per-frame counter resets, static-volume interpolation with CRT floor, and local
BSP-bounds accumulation followed by one global store. Fog/light semantics and
some global labels are provisional. The Jupiter `d3d_SetFPState` inline body was
copied verbatim with source hash/provenance; it is existing source assembly,
not invented instructions. `_controlfp` emitted a CRT call instead and was rejected.

Four scalar RoundFloatToInt calls and staging scalar results crashed ICL 3.0;
SDK ICL 2.4 compiled them. A four-coordinate array loop using the existing helper
preserves rounding and compiles all four images without changing flags or compiler.
Importing the released quaternion header emitted duplicate out-of-line helpers
and caused strict binding losses; rejected. Float reciprocal wrapper evaluation
matched masked wrapper bytes in three images but conflicted with existing
constant-pool bindings; rejected. The accepted double intermediate retains
correct sin/cos calls but leaves wrapper opcode differences. No constants were
added merely to move pools.

## Sprite convergence and audits

Static SDK calls establish callback-to-rotatable topology and 0x20-byte TLVertex
stepping. D3D SDK keeps six clipper calls where B2 expands plane clipping; the
software implementation remains a best-effort palette/triangle raster path.
Target sphere radius uses twice the larger scale, planes at view +0x2d0, near Z 7,
and the observed glow scale interval. Rotated results use the existing flat-clip
view transform before frustum clipping. Canonical opaque MainWorld, LMSceneDesc,
LTObject and texture tags replace incompatible overlay extern declarations.

The list-pass audit established two D3D list walks with Z-disabled second pass,
and two separate software walks; those software passes now match exactly in both images. Those callers supply the source context from
which -Qip can derive callback register entries: software passes one object,
D3D passes view plus object. D3D ZENABLE is restored from canonical g_bZBufferEnable after the second list;
its two remaining byte differences are Counter stack offsets, not omitted state.
The shared clip mask is the canonical uint32
`g_ClipMask`. Timing stores and original pass names remain documented hypotheses.
The audit also checked software clip workspace separation and projected screen
coordinates; these corrections preserve ordinary source contracts, without a
strict claim for the rasterizer.

SDK software's six plane helpers are identified by predicates, intersections,
reference ABI and 32-byte color/UV layout. The existing d3d_clip.cpp bodies are
now built for that image and called by the SDK sprite variant. All six remain
UNPROVEN with eight float spill/reload stack displacement differences each;
other instructions match under the relocation mask. No unused declarations or
stack/temp placement tricks were added to force those slots. The existing D3D
strict clippers remain unchanged.

A focused callback worker's first probe configuration still referenced the
initial author snapshot. Those claimed edit measurements were invalidated; the
correct source path was rerun before integration. Other workers and parent probes
were hash/path checked. No failed or neutral experiment was described as a strict gain.

## Phase 11b verified increments and conclusions

1. Completed list-pass callers and SDK software clip reuse: B2 D3D stays
   183 / 39,264 B and SDK D3D stays 158 / 35,760 B; each software image
   gains two exact 144-byte pass bodies. No strict loss in any of four images.
2. Frame sampling and packed color stores now live in the frame body. Three
   floor calls remain; final interpolation truncates instead of rounding.
   Primary BSP reset is separate from the world-model loop. The attempted
   null-root guard was removed: B2 has JB after TEST at 0x13647, whose CF
   is clear, so the putative null-root return is not supported. No invented
   dead branch was added to force that residue. Frame emitted size is now
   1840/2176/1872/1984 B; all four remain UNPROVEN.
3. Released basis extraction/3x3 transpose and translation construction are
   explicit ordinary operations in the frustum body. D3D target calls total
   15 versus accepted source 16, down from 19. Full expansion of the remaining
   functional identity initialization loses a protected helper row and was
   rejected. Five-point unrolling lacked source evidence and stayed private.
   The neutral Trial 1 verify-only gate passed all eight images; the parent
   merged it with the frame and verified all four renderer images again.
4. HPOLY high word 0xffff selects the main BSP; otherwise it selects a world
   model. Its low word indexes 0x34-byte BSP nodes at +0x10/+0x14, whose
   polygon pointer is +4. It is not an index into the polygon-reference array.
   Static slot 0x52a60 and the LT1 header support the MainWorld layout. The
   depth-bias branch and separate helper are represented from B2 call/field
   evidence plus ordinary ProjectVertexWithBias source; SDK identity stays
   unasserted. Large sprite bodies are still UNPROVEN.

Each increment has a fresh full four-image build and per-function regression
check; all eight existing ledger images retain their strict tuples. Detailed
resumed-baseline results are in
[renderer-phase11b-closure.json](../../recon/experiments/renderer-phase11b-closure.json).
The cumulative table above includes the already committed first phase-11 gains.

The final repeat full renderer build passed with zero exact per-function changes,
zero strict regressions and zero protected-state failures. All eight ledger images
retain their baseline strict tuples. The all-suite ledgercheck CLI could not finish
because the ignored engine/drivers status datasets are absent in this worktree;
renderer checks use its unchanged compare function against the saved baseline.
No status data was fabricated and the other suites were not rebuilt here.

Failed whole-context probes remain evidence: float reciprocal wrapper code
matched masked bytes in three images but still lost three strict pool-bound
functions in each; rejected. Expanding sprite world clipping lost a B2 transform
helper and SDK ClipExtra row; rejected. Merely matching helper semantics or
masked bytes does not override those losses. Flat/world investigation confirmed
EndDrawWorld is still enlarged by Qip expansion of the flat-list loop, while
its target calls the queue function; no speculative flag/call removal was made.

The callback worker initially overwrote an older ignored scratch snapshot before
switching to its assigned private directory. That older snapshot is excluded
from evidence; the new candidate paths/hashes were checked before integration.
Tracked journals and canonical source were unaffected by that scratch error.

## Remaining per-function deltas

Cells show emitted COFF size / measured target extent, followed by first masked
byte difference. Alignment makes strict COFF sizes differ from discovered return
extents; masked-byte diagnostics omit renderer target tails and are guidance only.
Strict status remains authoritative. Callback role RVAs identify register entries;
the COFF comparison can include a public stack-entry prefix, so a +0 callback
difference is not a body-aligned diagnosis.

| Function | B2 D3D | B2 software | SDK D3D | SDK software |
|---|---|---|---|---|
| r_InitFrame | 1840/2106; +5; UNPROVEN | 2176/2295; +5; UNPROVEN | 1872/2187; +5; UNPROVEN | 1984/2129; +5; UNPROVEN |
| r_InitFrustrum2 | 3840/6826; +5; UNPROVEN | 4176/6783; +5; UNPROVEN | 3888/6711; +5; UNPROVEN | 4080/6653; +5; UNPROVEN |
| r_InitFrustrum | 288/288; +138; UNPROVEN | 288/284; +139; UNPROVEN | 304/292; +78; UNPROVEN | 288/288; +143; UNPROVEN |
| r_DrawSprite | 5648/9378; +0; UNPROVEN | 1456/8961; +0; UNPROVEN | 2592/5424; +0; UNPROVEN | 1360/5343; +0; UNPROVEN |
| r_DrawRotatableSprite | 5248/7565; +0; UNPROVEN | 1488/5819; +0; UNPROVEN | 3056/6535; +0; UNPROVEN | 1376/5640; +0; UNPROVEN |
| d3d_DrawSprites | 384/376; +44; UNPROVEN | not mapped | 368/363; +44; UNPROVEN | not mapped |
| d3d_DrawSolidSprites | not mapped | 144/141; no byte diff; EXACT_MATCH | not mapped | 144/141; no byte diff; EXACT_MATCH |
| d3d_DrawTranslucentSprites | not mapped | 144/139; no byte diff; EXACT_MATCH | not mapped | 144/139; no byte diff; EXACT_MATCH |
| OURS_D3D_BiasProjectSpriteVertex | 240/220; +3; UNPROVEN | not mapped | 256/?; no target mapping; UNPROVEN | not mapped |

The large bodies still differ in algorithms, helper organization, stack frames,
math expansion and constant/header context. They are not merely short byte
residues. Small wrapper differences do involve TU pools/register context, but
failed pool-binding candidates cannot be accepted as strict.

Next work prioritizes D3D: finish source-faithful frame/frustum math/helper organization in the
bounded common context; recover the D3D sprite texture/geometry paths and exact helper/header context;
software raster and its allocator residue remain low priority. Establish model cluster ownership and implement
its missing callbacks before any whole-TU convergence claim.

## Changed files

`recon/renderer/common/common_draw.cpp`, `recon/renderer/common/drawsprite.cpp`,
`recon/renderer/manifest.json`, `recon/provenance.json`, generated
`recon/strict_ledger.json`, this report, and phase-11 inventories/journal/closure
under `recon/experiments/`. No build script, verifier, protected oracle or history
changed. Changes are left uncommitted for coordinator review.
