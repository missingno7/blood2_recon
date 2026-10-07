# Renderer reconstruction, phase 9

Worker: `renderer-phase9`, dedicated worktree `D:\Prog\blood2_recon_wt_renderer`,
branch `renderer-phase9`, base `c278559`. The main checkout was read only for
oracle images, surviving sources, and prior ignored experiment artifacts.
`BLOOD2_ORACLE_ROOT=D:\Prog\blood2_recon` and `PYTHONHASHSEED=0` were retained.
Six requested GPT-6-Luna workers used separate private scratch directories;
this worker alone integrated canonical renderer changes. No commit was made.

## Accepted strict results

The initial full renderer build reproduced the supplied phase-8 baseline.
The acceptance build is `build/renderer_phase9/final_build.log`; the
baseline and per-function comparison are `baseline_status.json`,
`baseline_ledger.json`, `regression.py`, and `regression.json` in that directory.
Only unchanged `engverify` EXACT_MATCH / FUNCTION_MATCH_STRICT count.

| image | baseline records / bytes | accepted records / bytes | gain |
|---|---:|---:|---:|
| Blood II d3d.ren | 172 / 38,112 | 174 / 38,384 | 2 / 272 |
| Blood II soft.ren | 126 / 15,392 | 128 / 15,648 | 2 / 256 |
| SDK d3d.ren | 150 / 34,880 | 152 / 35,104 | 2 / 224 |
| SDK soft.ren | 110 / 13,472 | 112 / 13,712 | 2 / 240 |

These are emitted records including alignment, following the earlier phases.
Distinct strict RVAs increase 169 to 171, 120 to 122, 147 to 149, and 104 to 106.
All eight gains are distinct image locations, not duplicate-copy gains.
The complete comparison protects each baseline strict status, RVA and size,
NOT_LINKED/IGNORED rows, bindings and existing verified vtables. It finds zero
strict regressions and zero protected failures. The only two changed baseline
rows are CSLEdgeTable::Term becoming exact in the software images; all other
baseline rows, including non-strict diagnoses, are unchanged. Six new callback
rows plus these two upgrades give eight image-specific gains (992 B total).
The final build exited successfully; its frozen status and ledger are
`build/renderer_phase9/final_status.json` and `final_ledger.json`.

Task ownership permits direct integration. No single-function promotion gate
was invoked; acceptance is the complete four-image build and regression check.
No verifier, compiler flag, build script, shared library, engine source or
constitution rule was changed. The new SDK preprocessor selection applies only
to the existing world_visibility TU and records an observed version difference.

## World visibility callbacks

`recon/renderer/common/world_visibility.cpp` gains two binary-guided callbacks.
Function, field and global labels are ours; the original Windows filename and
callback spellings remain unknown. The existing provenance entry already marks
this source as binary-guided own text; no new ordinary source file was added.

| callback | B2 D3D | B2 soft | SDK D3D | SDK soft |
|---|---:|---:|---:|---:|
| r_CollectLeafObjects | 0x3f3f0 / 160 B | UNPROVEN | 0x34f50 / 128 B | UNPROVEN |
| r_CollectVisibleObjects | 0x407e0 / 112 B | 0x27b90 / 112 B | 0x36490 / 96 B | 0x240c0 / 96 B |

Every populated cell is EXACT_MATCH with whole-module relocation verification.
The leaf collector walks links at offset zero, stops at object +0x124, filters
visibility, object frame, handler availability, world-model type and the 0x1000
flag, then appends through a third-level output pointer. The object frame counter
is distinct from the already bound world/leaf counter: B2 D3D +0x52a58 versus
+0x52a5c, SDK +0x48a48 versus +0x48a4c. Earlier approximations omitted filters
and used the wrong output indirection/counter, explaining the phase-8 gap.

The visible collector also stops at +0x124 and compares the object frame with
the current traversal context. B2 additionally compares the output pointer
with a bound; SDK omits that test. Both SDK modules now define D3D_SDK242 for
this TU. The pointer-bound representation and +0x124 field meaning remain
provisional despite strict code. The actual traversal publishes the bound as
a stack address near its 5,000-pointer temporary array; this is useful caller
context, not proof of an original member or global name.

Winner: `candidates/phase9_world/winner.cpp`; its hash and per-image experiment
records are tracked in `recon/experiments/renderer-phase9.jsonl`. Source and
manifest integration preserve all baseline rows. Software leaf-collector
counterparts remain unresolved; no false NOT_LINKED annotations were added.

The neighboring attachment callback is not integrated. Its observed operation
sequence is reproduced, but the oracle preloads EAX/EDX before the prologue
while the candidate uses an ordinary stack entry. External/static linkage and
a genuine duplicated inline caller did not restore the entry. B2 has 106
unmasked differing bytes over 128 candidate bytes, SDK 122 over 144; both first
differ at +0. Missing caller/TU ABI context remains. Named context fields also
fail to close VLTagPolies: 713/776 B2 and 783/844 SDK unmasked bytes differ,
worse than the unchanged 711/776 and 778/828 baseline. These are diagnostics,
not strict credit. No entry shim, invented assembly or layout padding was used.

## Authentic math dependency correction

Fresh library evidence corrects docs/toolchain.md's earlier assertion that no
Intel libm member is linked. Authentic ICL 3.0 `libm.lib` floor.obu/modf.obu
and ICL 2.4 counterparts were extracted into ignored scratch, never copied
into source. Unchanged engverify proves every code, data and call relocation:

| image | floor | ceil | modf |
|---|---:|---:|---:|
| B2 D3D, ICL 3.0 | 0x41260 / 160 B | unresolved | 0x41390 / 192 B |
| B2 soft, ICL 3.0 | 0x28630 / 160 B | 0x286d0 / 32 B | 0x28750 / 192 B |
| SDK D3D, ICL 2.4 | 0x36f10 / 192 B | unresolved | 0x37060 / 176 B |
| SDK soft, ICL 2.4 | 0x24b20 / 192 B | 0x24be0 / 32 B | 0x24c60 / 176 B |

Populated cells are EXACT_MATCH, but these are third-party dependency facts,
excluded from the renderer source totals above. The same floor bodies occur
in libmmt; archive selection remains unresolved. Genuine VC5 LIBCMT ceil/floor
objects (256 B) are negative controls: neither matches B2 soft. ICL 2.4 floor
also fails against B2. The previously unnamed AddEdge rounding call is therefore
a proven ordinary double ceil dependency, not a first-party routine to invent.
Archive hashes and full relocation reports are retained in the tracked experiment
record; objects, library bytes and bulky reports stay in ignored scratch.

## Software edge lifecycle winner

`recon/renderer/soft/soft_scanline.cpp` changes only CSLEdgeTable::Term:
return immediately when the edge array is null, otherwise Clear, conditionally
delete and null the edge array, then clear the initialized flag. Unchanged
engverify accepts the complete 144-byte function in both software modules:
B2 +0x113c0 and SDK +0x12960. The worker candidate hash is
`11e3adaac8cdf1be957d1011f860b7f85f539458168650e8ab5d695b87b769ec`.
Both addresses are now manifest facts. All TU peers and vtables are preserved.
No new ordinary source file was added, so existing provenance entries remain
sufficient; captured experiment bodies retain their source comments and hashes.

The AddEdge double-ceil cast trial worsens 686/724 unmasked differing bytes to
723/764 in B2 and 695/708 to 729/748 in SDK. Correct dependency identification
therefore does not identify the correct conversion/source sequence. AddPolygon
still has repeated attribute/size branches and two unresolved helper calls.
CSLActiveEdgeTable::Term matches through its return at +0x11064 / +0x12624,
but both oracle comparisons retain 6/32 bytes of function-boundary residue:
the image starts the next Update prologue where the candidate has alignment.
It is not counted or mapped. Update retains phase-8 495/544 and 487/516 gaps.
No placement alteration was attempted.

## BSP leaf callback: nine-byte dual-oracle residue

The fresh r_TagLeafObjects source follows the observed sphere test, world/leaf
frame update, linked world-model objects and attachments, and polygon queue.
The six-plane sphere test uses the same known source algorithm as the verified
setupmodel helper; keeping the output mask as a pointer reproduces observed
aliasing and closes the initial sphere/object code. Moving the polygon-pointer
advance to loop end, preserving the existing-frame mask branch, and putting
queue reuse on the fallthrough path close most remaining control flow.

A private copy of the released renderer Dynarray.h tests a real revision
hypothesis: Insert stores the new item after the common count increment, instead
of storing it in each cache/allocation branch. An ordinary inline qualifier on
Insert also reproduces SDK's inlining, consistent with the already back-evolved
Allocate/Delete qualifiers. No shared header was edited. The closest candidate
is `candidates/phase9_world/tagleaf_inline.cpp`, with `Dynarray_inline.h`.

| D3D image | candidate extent | unmasked differing bytes | first difference |
|---|---:|---:|---:|
| B2 | 912 B | 9 | +0x1c0 |
| SDK | 896 B | 9 | +0x1e4 |

Both remain UNPROVEN. At those offsets, the oracle reads the cache word before
the saved append index; the candidate reads the index first. All later code
matches under the diagnostic relocation mask. Without inline, SDK outlines
Insert and differs by 183 bytes over a 640-byte candidate. Append versus
Insert/GetSize versus Add does not remove the B2 residue. Cached-cache reuse
worsens B2 to 233 differences; allocating-branch-only newSize initialization
worsens it to 336. A direct Append body remains at 9/9; its valid cache-first
variant worsens to 317/896 B2 and 290/880 SDK. An intermediate generated variant
had an uninitialized index and was discarded as invalid before drawing any
conclusion; its corrected version is the latter result.

Every valid full-module leaf probe preserves all baseline strict records and
the accepted collectors across all four images, with no binding conflicts.
Software leaf callback addresses remain unidentified. The tracked experiment
contains hash-pinned source/header patches and metrics; no candidate body,
header revision, or unresolved RVA was integrated. The next useful experiment
is recovering the original queue/Append header revision or genuine surrounding
TU source context, rather than inventing an instruction-order fix.

## Larger-unit experiments and falsified predictions

The flat/world worker tested a 40-vertex, 32-byte-stride TL buffer and the actual
ShowSplits-style color selector: surface +0x10 in ordinary mode, polygon pointer
in split mode. The observed seed writes only xyz and diffuse color before
clipping/projection. Fresh selector recovery brings EndDrawWorld from 91/100
to 90/100 differing bytes in each D3D image, first +4, with no strict loss.
The large ReallyFlat body still differs by 3,874 bytes in the 4,256-byte B2
candidate (first +9) and 3,973 in the 4,240-byte SDK candidate (first +0).
Its actual caller uses a hidden EAX entry and the 4,871-byte B2 target remains
unrecovered. Extra MatVMul_InPlace object records alias an existing strict RVA
(+0x2e460 / +0x2a960), so they are explicitly excluded from gains. The complete
search records, environment snapshots, and source snapshots remain tracked;
no flat/world code was accepted.

The span worker's barycentric DrawTriangle is a behavior-level hypothesis,
not recovered rasterizer source. Its latest B2 probe differs by 1,165/1,196
unmasked bytes (extent 1,248), SDK by 1,230/1,276 (extent 1,328), both first +5.
Five existing CPoly peers remain exact (480 B / 464 B). B2 received a whole-module
probe; SDK only a TU probe, so no SDK whole-module claim is made. Shogo Linux's
644-byte affine kernel has eight-pixel unrolling and palette +0x24 versus B2
+0x2c; it is useful structural evidence but not a matching source seed.

Sky reciprocal-span, viewbox-lerp, centered and half-centered formulations all
worsen the phase-8 best 161/204 B2 and 180/220 SDK mismatches. Their respective
pairs are 208/268 and 225/284; 199/252 and 208/252; 222/276 and 226/292; 233/292
and 251/308. CalcExt still omits most of the 5,091-byte B2 algorithm. Model
residue is a provisional layout problem: target code dereferences a pointer
and uses different indexing where the candidate uses an inline-array LEA.
Neither r_InitFrustrum2 nor duplicated initializer records are strict gains.

A fresh common_draw TU containing only a new GetSpecularFromPoint body tests
the observed cool-fog alpha-255 early-out, 0.0025 scale and trilinear sample
strides. It remains UNPROVEN in all images: B2 D3D 506 differences / 560-byte
extent, B2 soft 570/640, SDK D3D 527/576, SDK soft 621/688, all first +0.
The private harness also loses peers/conflicts on unedited canonical
common_draw, so those results cannot provide regression proof. An earlier
stale phase-8 whole-TU InitFrame probe was rejected for strict losses; it was
not integrated or treated as evidence about only InitFrame.

The sprite worker retained canonical helpers while adding a direct-quad
r_DrawSprite hypothesis. B2 preserves both strict helpers, but the new function
has 924/952 differing unmasked bytes in a 1,088-byte extent, first +0: candidate
starts a save-register prologue while oracle +0x307b8 starts a frame/stack
allocation prologue. SDK has no expected sprite target mapping in that probe;
it supplies no strict or regression proof. Released AVP2 evidence instead
shows validation/state setup followed by separate camera-facing/rotatable
helpers. The direct-quad body and guessed flag values are falsified. Earlier
arbitrary sprite splitting also fails TU/pool binding proof; clipper merged-call
trials regress verified planes. No sprite/clipper integration was made.

## Final review state

Changed canonical files are world_visibility.cpp, soft_scanline.cpp and the
renderer manifest; the full builder regenerated only renderer additions in the
strict ledger. New tracked files are this report and experiment records/bodies.
No engine, driver, shared library or build/verifier file changed. All non-renderer
ledger image entries remain byte-for-byte equal as JSON data to the saved
baseline. No journal was created, no promotion recovery was required, and all
six scratch workers have finished. Changes remain uncommitted for coordinator
review. Large bodies remain diagnostic failures, not partial strict claims.
