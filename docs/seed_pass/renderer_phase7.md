# Renderer reconstruction, phase 7

Worker: `renderer-phase7`, starting at `86ab83c`. This phase adds the software
RenderScene path and reconstructs the software stipple unit. The large span,
polygon, model, sprite, BSP and common-draw bodies remain unfinished. Shipping
images were only read. No verifier, build script, engine source, non-renderer
seeded unit, driver, or compiler executable was edited; no commit was made.

## Strict results and regression gate

The initial build reproduced the supplied baseline, saved before work as
`build/renderer_phase7/baseline_status.json`. Verification is exclusively the
unchanged `scripts/build_renderer.py` / `engverify` semantics.

| image | baseline functions / bytes | final functions / bytes | gain |
|---|---:|---:|---:|
| Blood II 2.1 d3d.ren | 167 / 35,504 | 167 / 35,504 | 0 |
| Blood II 2.1 soft.ren | 102 / 12,352 | 109 / 14,352 | 7 / 2,000 |
| SDK 24.2a d3d.ren | 148 / 32,448 | 148 / 32,448 | 0 |
| SDK 24.2a soft.ren | 86 / 11,104 | 93 / 12,416 | 7 / 1,312 |

These are emitted-function records, including alignment, as in prior phases.
Distinct strict RVAs are respectively 164 -> 164, 96 -> 103, 145 -> 145,
and 80 -> 87: every addition is a new image location, with no duplicate-copy gain.
All seven additions have `EXACT_MATCH` on both software images. Neither new
software implementation is compiled into a D3D image.

| function | canonical TU | Blood II RVA / extent | SDK RVA / extent |
|---|---|---:|---:|
| d3d_RenderScene (Shogo name r_RenderScene) | soft/soft_draw.cpp | 0x23ec0 / 320 | 0x20730 / 304 |
| CSWStipple scalar deleting destructor | soft/soft_stipple.cpp | 0x26820 / 48 | 0x230b0 / 48 |
| CSWStipple::CSWStipple | soft/soft_stipple.cpp | 0x26850 / 784 | 0x230e0 / 448 |
| CSWStipple::~CSWStipple | soft/soft_stipple.cpp | 0x26b60 / 16 | 0x232a0 / 16 |
| CSWStippleSkip scalar deleting destructor | soft/soft_stipple.cpp | 0x26b70 / 48 | 0x232b0 / 48 |
| CSWStippleSkip::CSWStippleSkip | soft/soft_stipple.cpp | 0x26ba0 / 768 | 0x232e0 / 432 |
| CSWStippleSkip::~CSWStippleSkip | soft/soft_stipple.cpp | 0x26ea0 / 16 | 0x23490 / 16 |

These bodies were absent from the baseline's emitted records. Per-function
comparison across **all four images** finds zero lost strict functions and zero
changes to any baseline result's status, size, RVA, expected RVA or diagnostics.
There are no binding conflicts or missing manifest functions. Initializer hash
names are normalized only to identify records across builds; verification itself
is unchanged. Evidence: `build/renderer_phase7/verify_phase.py`, `regression.json`,
`final_status.json`, and `final_reproduction.log`.

The task's renderer ownership brief authorizes direct integration into the owned
renderer tree; `scripts/agent/promote.py` is the engine-only gate and was not run
or changed. Acceptance here is the complete renderer build plus four-image
per-function regression check, not a one-object or masked comparison.

## Software scene path

The RenderStruct slot 0x90 identifies RenderScene. Its software implementation
validates the scene/back-buffer/DirectDraw pointers, calls `r_InitFrame` with a
300-element TLVertex buffer, locks the offscreen surface, publishes the screen
and Z-buffer addresses, pitches and dimensions, calls `r_SoftwareDraw`, then
unlocks. Every path returns zero, including successful drawing, as in the oracle.
TLVertex is the observed 32-byte layout. The implementation is our own binary-derived
text; its d3d_ prefix is the reconstruction's existing slot naming convention.
Shogo Linux symbols support r_RenderScene, r_InitFrame and r_SoftwareDraw and the
framework global names. The original Windows TU filename is unestablished.

The strict call relocations establish `r_InitFrame` at Blood II 0x1a40 / SDK 0x1b00
and `r_SoftwareDraw` at 0x15ac0 / 0x16000. Neither callee is claimed strict by this
phase. Atlas corrections add the latter name and the new scene/stipple identities;
existing entries were preserved after a fresh read of the shared corrections file.

The two live address locals, `pSurface` followed by `pVertices`, are material to
dual-compiler frame allocation. ICL 3.0 places vertices at ESP+0x14 and the surface
descriptor at +0x2594; ICL 2.4 places the descriptor at +0x14 and vertices at +0x90.
Both reserve a 0x2610-byte frame. Merely changing declaration order or adding a
surface alias alone did not change the SDK frame. Introducing both address locals
reproduces both binaries with one body and the existing flags.

An early draft included an extra Z-buffer half-pitch store inferred from a later
Shogo global list. That store is absent in Blood II and was removed after direct
instruction review; it is not part of the delivered ABI. The SDK entry was also
corrected from an initial 0x20720 probe (the preceding function's return/padding)
to its actual 0x20730 prologue before establishing strict status.

## Software stipple unit and compiler finding

The 3,284-byte initializer at Blood II 0x26eb0 belongs to the CSWStippleSkip family:
Shogo Linux retains its class/method names, twelve opacity patterns and its
SetupStipplePattern/SetupStipplePixel helper relationships. Direct binary reads
show eight packed rows per pattern and 8x8 draw-run/skip-run byte tables. No AVP2
software-renderer source exists; this new file is our own text, not a seed copy.
The precise original Windows filename and every original member declaration
remain unknown. Reconstructed representations and data/member names are labelled
OURS in the provenance header.

The normal selector chooses the nearest of eleven opacity masks; its half-open
bands are 0,4,9,19,31,44,56,68,81,90,96,100. The skip selector uses the lower of
twelve opacity patterns, with bands 0,3,6,12,25,37,50,62,75,87,93,100. Constructor
loops, the virtual-destructor references, and their consistent module-wide data
bindings are strict on both software images. Scalar destructor locations are
proved through those constructor/vtable relationships, not guessed from an
ambiguous tiny body.

**New measured setting:** this SDK stipple TU needs Intel 2.4's documented `-Qmem`
memory optimizations in addition to `-O2 -Qip`. The compiler's own `-help` lists
the option. Without it, the SDK constructor loops remain rolled (normal 163/180
and skip 175/192 unmasked bytes differ). With it, the three-wide unrolling and
cleanup stores match and both constructors become `EXACT_MATCH`. ICL 3.0 already
fully unrolls these constant-trip loops with the existing `-O2 -Qip` settings.
Only the **new SDK stipple TU** receives a manifest override. No existing TU,
global module setting, or verifier rule changes.

The initializer itself remains **UNPROVEN**. Its source reconstructs all 96 row
strings and the two successive run scans, but Blood II differs in 24/2,816
unmasked bytes (first +0xe3, candidate extent 3,296), and SDK differs in 84/2,624
(first +0xd7, extent 3,104). Those counts cover the candidate footprint, not a new
match metric. Blood II's repeated `[row+index]` address operand is reversed in
our output; SDK additionally orders count-reset/store instructions differently.
These look like compiler/TU context residues after the tested body forms, not
missing clipping or raster semantics. The four emitted helper functions also
remain UNPROVEN, with no expected standalone RVAs; they were not labelled
NOT_LINKED to hide them.

The target's temporary region is 72 bytes. Our packed row representation includes
a spare row to accommodate strcpy's final terminator; the exact original array
declaration is uncertain. A 64-byte array changes the frame by eight bytes; a
65-byte structured representation changes scheduling further. Neither was used
to claim a match. Future work should establish the original declaration and
surrounding rasterizer/TU context instead of adding unused code or forcing layout.

## Characterization and rejected hypotheses

Twelve stipple scratch batches preserved 83 candidate reports; scene work used
four batches. Every experiment compiled a whole TU in ignored scratch output and
verified with all existing objects of its image, preserving the module-wide
relocation proof. Scratch sources, disassembly and variant logs remain under
`build/renderer_phase7/` and are not public-source deliverables.

| family | measured result / falsified prediction |
|---|---|
| Initial stipple reconstruction, 64-byte rows | 216/2,816 Blood II and 264/2,624 SDK; frame alone did not explain all deltas. |
| Packed-row extent and increment order | Restored frame and narrowed Blood II to 24 and SDK to 84; the remaining address/count order did not disappear. |
| Byte versus int counts; separate counts; break/for/while forms | Byte counts widened the Blood II mismatch substantially; two independent count locals changed register/control structure. No strict initializer. |
| Static/member helpers, inline/in-class definitions, parameter order, aliases, pointer/index expressions and scopes | Near-best initializer residue persisted; adding genuine constructor and normal-class context did not resolve it. |
| Inclusive/reverse/byte-index selector loops | Inclusive and while forms unchanged; reverse/byte forms lost the candidate's strict constructor. Rejected. |
| G5/G6/GB/G4/O1/Ox and Qmem combinations | Qmem alone closes SDK constructors; other settings fail the initializer or constructors. Explicit G6 is not identical to the SDK default blend setting. |
| Scene early-return Lock failure | Generated a separate failure epilogue. Positive success block matches the target branch placement. |
| Scene store permutations | Baseline order is strict on Blood II; moving Z-pitch or screen stores changes register scheduling. |
| Scene declaration/scope/single-alias forms | Blood II stays strict, SDK frame still differs. Two address locals close both images. |
| Scene Lock helper / Qmem override | No dual-image winner; default flags and the direct Lock call are retained. |
| D3D draw TU with Qmem | RenderScene stays 1,422/1,796 and SDK 1,285/1,684; EndDrawWorld stays 91/100 on both. No gain; not integrated. |

The apparent one-function loss in the scratch D3D Qmem log is only the per-path
compiler destructor hash changing: its generated body remains strict. The final
comparison normalizes that identity. No D3D source or setting was integrated.
Phase 6's RenderScene spill, EndDrawWorld out-of-line call, common-draw rounding
and sprite constant-pool hypotheses were not retried as body rewrites.

Read-only extra-oracle checks: Shogo 2.214 soft.ren and Blood II 2.1 soft.ren have
identical complete `.text` SHA-256
`440e08e46ee23a86a1e2f26b5652a2f6c2c253a3024a308101aff6fc5934c196`.
The Blood II 1.0 initializer at 0x23780 has the same 96 decoded pattern rows and
1,252 normalized instructions as SDK 0x234a0 over the measured 3,104-byte extent.
This confirms the earlier-generation family for search; normalized agreement
earns no strict credit. Evidence: `extra_oracles.json` and
`b10_stipple_characterization.json` under the phase scratch directory.

Largest unresolved software blocks remain the sprite body 0x1f540 (8,961 inventory
bytes), poly-grid body 0x1b24c (8,869), model raster body 0x15f70 (7,739), Frustrum2
0x2340 (6,783), model-related 0xc684 (6,598), the biased model raster path 0x18130
(5,873), rotated sprite 0x1de80 (5,819), world polygon draw 0x22a1c (5,195), and sky
extents 0x5ed0 (5,091). These sizes are exploratory inventory boundaries, not
proven compiler function extents. Several identities have Shogo symbol evidence;
the model-related labels and exact TU splits remain provisional. No rewritten
large rasterizer is presented as strict.

## Reproduction, audit and next work

Reproduce with `PYTHONHASHSEED=0`:

```
python scripts/materialize_seeded.py renderer_surface renderer_jupiter renderer_avp2 renderer_misc stdlith
python scripts/build_renderer.py
python scripts/seedtext_audit.py recon/renderer
python scripts/seedtext_audit.py --edits
```

Final build and per-function evidence are in `build/renderer_phase7/`. The
renderer source audit exits 0: no stored file reaches ten substantive verbatim
seed lines; the maximum is seven in unchanged common_stuff.cpp. The new
soft_stipple.cpp has one match in 202 substantive lines. There are three tiny-file
ratio flags; extending soft_draw.cpp clears its previous ratio flag. The inserted
text audit exits 0: 105 entries, maximum contiguous run eight, zero runs of ten,
zero malformed entries. These global counts include the engine worker's concurrent
storage, which this renderer phase did not edit. Evidence: `source_audit.log`,
`edits_audit.log`, and `audit_summary.json`. No renderer seeded storage changed.
StdLith and the engine counter are reused
read-only; the engine worker's concurrent changes are outside this phase.

Owned deliverables: `recon/renderer/soft/soft_draw.cpp`, new
`recon/renderer/soft/soft_stipple.cpp`, `recon/renderer/manifest.json`, nine additive
entries in `analysis/atlas_corrections.json`, this report, and regenerated
`analysis/renderer_recon_status.json` (ignored). `scripts/build_renderer.py` is
unchanged.

Next: establish the stipple initializer's original buffer and real rasterizer TU
context, then reconstruct the adjacent span drawers with measured Qmem settings
and the verified screen/Z-buffer ABI. Finish r_SoftwareDraw and its world/sky
callees, and r_InitFrame/common-draw pool users. D3D scene/world, sprite-pool,
clipper callbacks, lightmaps and model drawing retain the phase-6 diagnoses;
Qmem did not close the D3D frame or inlining residues.
