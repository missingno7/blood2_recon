# Matching strategy (living record)

Coordinator-owned; updated when a discovery changes priorities, not after every promotion. Strict state is only
`recon/state/*.tsv` (`python scripts/agent/context.py status --apply` -> docs/STRICT_STATUS.md); this file records
why work is ordered as it is. Evidence lives in `docs/experiments/` and the knowledge base (`recon/knowledge/`).

## Frontier (2026-11-01 early)

- Strict ledger rows (include emitted COMDAT copies; 2026-11-01 ~05:30): Client.exe 2,273, Server.dll 1,670,
  d3d.ren 371, SDK 256. Distinct native functions / bytes since the campaign start (2026-10-31): Client 2,094 ->
  2,123 (+10,576 B), Server 1,486 -> 1,500 (+704 B), d3d.ren 282 -> 294 (+32,368 B), SDK 229 -> 235 (+7,552 B).
  Campaign report: docs/experiments/2026-10-31-campaign/REPORT.md.
- Strict share of first-party code bytes (lane sonnet-missing): Client ~76 %, Server ~93 %, d3d.ren ~68 %, softsnd
  100 %, ima ~92 %. Code with no source row at all is negligible (758 B of static-init stubs); the work is the
  non-strict rows plus the incomplete d3d.ren model block (24 KB of native code beyond its written rows).
- `python -B scripts/agent/census.py` (~15 s, no build) classifies every non-strict row, its residual family and
  whether the same symbol is strict in the other engine image.
- 2026-11-01: the census's top blockers are duplicate COMDAT copies with no locator (class AMBIGUOUS_DUPLICATE).
  d3d.ren has 43 rows: ClipLeft/Top/Right/Bottom<TLVertex> are emitted by seven objects, and native keeps one copy
  of each (ClipLeft at 0x4350). The engine has 55 rows: scalar deleting destructors and CMoArray members that are
  byte-identical across classes. The bodies already compile byte-equal. Each symbol needs one evidenced locator in
  the TU whose copy the linker kept (verifier rule: never guessed). Evidence comes from the code range, the
  file-local data references, and call or vtable targets. Lanes: luna-locmap (mapping) and sonnet-locate (a
  `locate_functions` delta op, so one gate run declares them all).

## Shared causes found (2026-10-31) and how to use them

| Cause | Evidence | Lever |
|---|---|---|
| Files rebuilt in address order: VC5 emits a static helper after its first user, so address order shows only extern definition order (VC5-CTX-13) | micro; clientde_impl_sys +10 rows with 57 unchanged bodies; 8 TUs fail the emission screen | restore ancestor definition order and storage classes; screen with docs/experiments/2026-10-31-campaign/tools/emit.py |
| TU-owned genuine includes: a TU that uses StdLith types saw the umbrella; engine-wide via bdefs.h is false (Client -83 / Server -54) | sol-cis follow-ups | add the includes the TU's code needs, measured on every consumer |
| Source-shape key-class locks (shared address temporary, operand class) that the equal-cost screen cannot see | LMessage readers; PopSmallest, FitIntoPushawayPlanes reclassified | `c2trace.py sweep` before calling a row "closed for context" (VC5-DIA-03) |
| /O2 exposes exit spelling and per-image context that Server /O1 hides; 52 Client rows strict in Server.dll | lanes opus-o2ctx, opus-cliplan | VC5-CTL-03 (exit tails), VC5-CTX-08 (per-image context) |
| Native out-of-line copies of inline functions (WriteType<float> 0x491d0, pose QuatToMatrix/MatMul) | packet, d3d lanes | inline definitions in the owning unit, not separate units |
## Blocked, with re-entry conditions

- Packet writers (s_client): one CMoArray<BYTE>::Insert SIB byte blocks +6 rows / 4,960 B; needs a non-uniform
  back-end id profile (different inline topology on the update path). Model: candidates/opus-packet tools/walkmodel.py.
- impl_common / MoveObject / de_objects / geomroutines A1 rows: feasible Client-only insertion plans exist
  (lanes/opus-cliplan.txt) but no genuine Client-only content was found in ancestry; next: TU-owned includes and
  ancestor order (rows above) before more positional search.
- ima.dll 3 rows: count context closed (K=0..200 everywhere); c2 allocation state; needs c2trace for the drivers suite.
- d3d.ren pose: the published quat/MatMul split is not the native shape (inline definitions + out-of-line copies
  are); revert with the MatMul identity rename once the gate supports reviewed renames (lane opus-unitgate).

- d3d.ren near-strict, resume first: r_DrawModelShadows (OURS ours_ModelAuxiliary_28444, now in the backend unit)
  1 B of 3,408. Lane sol-aux-2 closed the code byte with genuine statement order: the min goes after the live array
  constructors, so ICL's P2CONST threads the constant arm. Its zero-byte candidate also swaps two LOD operand bindings
  unless the convar is read through a `long &` view. Not accepted: type views that only steer codegen are excluded,
  and the canonical `int &` view on ours_ModelFrame must go too. Lane sol-aux-3 is looking for the genuine form: the
  LOD global's signed declared type (the core casts it to int everywhere), or the sibling local-copy statement form. r_DrawSprite 554 B (frame-slot order; per-corner form from the Shogo Mac published). Model-draw
  clipped template 0x26d0 5 B and biased 0x1000 43 B (shared pVerts/rhw frame-slot swap; lane sol-slots refined the
  mechanism, ICL-LOC-04 LIFO-recycled ids, but found no source structure); ShadowGeometry 2 B (x87 operand order by CSE
  identity; every reversing form breaks the prefix); DrawModelBody 90 % (glx-static globals need the core TU merged
  with the shadow-helper and lifecycle TUs, which first needs the SDK body); d3d_Init 18 B (closer forms change a
  soft SDK row). Engine: model_construct GetNodeTransform 22 B needs +2 back-end ids outside the nexus domain
  (genuine nexus.h published; lanes/sonnet-nexus.txt).
- BuildLightmap (d3d.ren) - PENDING OWNER DECISION: native does the fixed-point multiply-high in inline asm. Evidence
  (lanes/sonnet-asmev.txt) meets the 2026-10-13 rule's byte branch: 100 ICL C compiles (10 spellings x 10 flag sets)
  never emit `imul` on a memory operand with the EBP frame, only __asm does; the same three-site triple is in B1.0,
  B2.0, B2.1, Shogo 1.0-2.2.14, SDK 24.2a and TNN d3d.ren, and Ozymandias has it as a standalone helper. No released
  source has the block. Proposed: one helper `d3d_LightmapFixedMul` (mov eax,a / imul b / mov nResult,edx) and one
  recon/approved_directives.tsv row; not strict by itself (163 / 543 instructions matched with it).

## Tooling added (2026-10-31)

census residual families; c2trace `sweep`; reviewed manifest deltas (TU split/merge/flags) in search/promote;
region patches may edit a dormant header they make reachable; promote refuses plain keys for decorated targets;
with_rvas keeps one manifest key; drivers try/scan include dirs; sqlite catalog waits for writers.

## Failed or exhausted (do not repeat without new evidence)

- One uniform declaration count for the cis colour rows; dsys ClientGlob block Client-only (+5/-4); StdLith through
  bdefs.h for all TUs; exit-spelling sweep for ClipPolyIntoBox; MoveState constructor for RotateWorldModel; alternate
  c2 builds (VC5-FLG-07); Terra on open-ended investigations (returns after minutes).
- Include-path spellings as the per-image context (lane opus-spell, 2026-11-01; VC5-CTX-14 extended). Our build opens
  every header through one spelling, the same in both images. The original C:\proj\DE layout with drive-relative /I
  entries opens no header twice. A second spelling in shared source shifts both images. Client-only probes at three
  include positions (K = 1..6, 17 TUs) always lost more rows than they gained. The four single-row Client
  requirements no longer fit one value: ClipBoxIntoTree2 +2..4, PopSmallest strict now, gr_SetupTransformation +1.
  Next for the A1 rows: pairwise key order in both images (c2trace capture/keys/predict for quat_ConvertFromMatrix,
  ic_GetPerpendicularVector, ic_InterpolateRotation, gr_SetupTransformation; then try quat_lt1.h include position,
  static-helper positions, IC_CHECKOFFSET placeholders with `try --peers`).

## Workstreams (next)

0. Running 2026-11-01:
   - Duplicate-copy locators (luna-locmap, sonnet-locate).
   - r_DrawModelShadows' last byte (sol-aux-2).
   - ICL operation-id model as the shared cause of the d3d.ren slot/store-order near-misses (opus-iclids):
     0x26d0 5 B, model_InterpolateDVertices 6 B, 0x1000 43 B, r_DrawSprite 554 B, PageInLightmaps packet homes.
   - r_DrawTheModelTris 0x5250 body completion (sonnet-meshsubmit).
   - Next when Sol is free: pairwise key order for the A1 rows in both images (see Failed or exhausted, spellings).
1. Apply the clientde_impl_sys recipe (ancestor order + storage classes + TU-owned includes) to the other
   context-limited TUs, starting with those that fail the emission screen (model_construct, lasm, DPlayDriver2,
   render, cmoveabstract) and the A1 TUs.
2. Source-shape closures from sweeps (PopSmallest, FitIntoPushawayPlanes; sweep the remaining rows).
3. d3d.ren model block on the manifest-delta gate (pose revert + MatMul rename, unit A, clipper instances).
4. Sound headers (streaming-buffer rows, CSoundMgr::Update), retail d3d.ren near-size rows.
5. Integration hygiene: engine/renderer NOT_LINKED declarations; try/scan real-path fidelity (lane sonnet-tryfix).
