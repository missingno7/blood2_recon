# Matching strategy (living record)

Coordinator-owned; updated when a discovery changes priorities, not after every promotion. Strict state is only
`recon/state/*.tsv` (`python scripts/agent/context.py status --apply` -> docs/STRICT_STATUS.md); this file records
why work is ordered as it is. Evidence lives in `docs/experiments/` and the knowledge base (`recon/knowledge/`).

## Frontier (2026-11-01 early)

- Strict ledger rows (include emitted COMDAT copies; 2026-11-01 ~14:00): Client.exe 2,286, Server.dll 1,678,
  d3d.ren 383, SDK 266. Distinct native functions / bytes since the campaign start (2026-10-31): Client 2,094 ->
  2,131 (+13,008 B), Server 1,486 -> 1,504 (+824 B), d3d.ren 282 -> 303 (+53,792 B), SDK 229 -> 243 (+17,648 B).
  Retail d3d.ren has 10 CODE_DIFFERS rows left (21 at the start of 2026-11-01). Workers are Codex-only since
  2026-11-01 (routing v9).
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

- d3d.ren near-strict, resume first (2026-11-01):
  - Closed today: r_DrawModelShadows (signed LOD global, count after the array constructors) and
    r_DrawModelTrisClipped 0x26d0 (typed model reads predicted by the ICL operation-id model).
  - Unit A (sonnet-meshsubmit, commit 2e42bee6): both model templates, r_DrawTheModelTris and the six DoClip
    instances are strict. Twin retirement is pending: d3d_clip.cpp still emits the plain ClipNear..ClipFar at the same
    retail addresses. Needed: a retail-only guard plus template-form d3d_clipper.h call sites (a separate
    line-clipper header avoids the debug-bounds .data1 shift), and a per-module delta and migration for the six
    retail rows. The tooling is in place.
  - r_DoModelDrawing (OURS ours_DrawModelMeshes): genuine identity and inline texture helpers recovered. 829 B
    left, one mechanism: ICL PRE_Eliminate moves the miss-path head load and keeps the old list head across the
    traversal, while native reloads it. Re-enter with a genuine call or alias in the traversal that kills the value
    (lanes/sol-aux-meshes.md). Twin retirement: lane sol-twins.
  - r_DrawSprite: code byte-equal (554 -> 0; LithTech pAnim local, ICL-LOC-04). Native's literal pool has one more
    unread 1.0 (0x58f98) between the rotatable sprite's packet and r_DrawSprite's, so three neighbours lose their
    .data1 bindings (ICL-CTX-04). Four opus-iclids rounds ruled out reciprocals and every out-of-line helper in the
    current source. Re-enter with evidence of a non-reciprocal 1.0 whose use disappears after the rotatable's 0.01
    test, or of a discarded extern-inline helper or d3d_ProcessSprite / d3d_SpritePreFrame constant in the original
    unit (lanes/opus-iclids-3.txt, opus-iclids-4.txt). Candidate: candidates/opus-iclids/w2/drawsprite.cpp.
  - Biased template 0x1000: 20 B (vTemp ranked after the clipper locals: shared CSE region, ICL-ORD-03).
  - model_InterpolateDVertices 6 B: packed[2] store order (ICL-ORD-03); no genuine late operand found.
  - ShadowGeometry 2 B: x87 operand order by CSE identity; every reversing form breaks the prefix.
  - DrawModelBody: the retail model unit is one object now (a559469e). The body is instruction-equal to native,
    with 254 B of frame offsets left: the hoisted lightDir base takes entry-region id 8 ahead of transform
    (ICL-LOC-04), while native keeps array-style stores without a hoisted base. About 20 forms failed
    (candidates/sonnet-meshsubmit/REPORT.txt section 12). The SDK cannot join the merge yet: its four out-of-line
    hook-dispatch instances bind .data1 at two bases.
  - Closed since 06:00: r_EndDrawWorld (retail and SDK; Shogo Mac flat-poly list helper) and the model fog sampler
    (ICL-LOC-04 shift). The world-poly WorldLMVertex clippers have no standalone retail copy (discarded COMDATs).
  - d3d_Init 18 B: closer forms change a soft SDK row.
  - Engine: model_construct GetNodeTransform 22 B needs +2 back-end ids outside the nexus domain (genuine nexus.h
    published; lanes/sonnet-nexus.txt).
- BuildLightmap (d3d.ren) - PENDING OWNER DECISION: native does the fixed-point multiply-high in inline asm. Evidence
  (lanes/sonnet-asmev.txt) meets the 2026-10-13 rule's byte branch: 100 ICL C compiles (10 spellings x 10 flag sets)
  never emit `imul` on a memory operand with the EBP frame, only __asm does; the same three-site triple is in B1.0,
  B2.0, B2.1, Shogo 1.0-2.2.14, SDK 24.2a and TNN d3d.ren, and Ozymandias has it as a standalone helper. No released
  source has the block. Proposed: one helper `d3d_LightmapFixedMul` (mov eax,a / imul b / mov nResult,edx) and one
  recon/approved_directives.tsv row; not strict by itself (163 / 543 instructions matched with it).

## Tooling added (2026-10-31)

2026-11-01: locate_functions delta op (batch locators; `folded` opt-in for linker-folded identical bodies;
inert-locator refusal); per-module `modules` filter on move_functions / rename_functions; function_spans
recognizes template definitions (VC5 ??$ and class-template members); campaign tools find the repo root.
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
- A1 pairwise key order (lane sol-a1keys, 2026-11-01, 10,197 trials): every deciding pair of the seven Client rows
  is identified, and each row closes under its forced keys. The keys are hashed expression keys built from symbol
  ids, so they are count context. 25 genuine source variants (include position, static-helper positions,
  placeholder declarations, accessor forms) all lost strict rows in one image or the other. Parked until the
  per-image context cause is known (the header-completion branch is the structural route).
  Report: lanes/sol-a1keys.md.
- header-completion branch, measured 2026-11-01 (lane sol-headers): no zero-loss step for today's canonical. The
  broad platform probe closes 6 of the 49 per-image Client rows locally but loses 18 Client and 11 Server strict
  rows. Canonical is ahead of the branch in nexus.h, render.h, leech inlines and later corrections, so merging it would
  discard them. The branch's DE_CLIENT_COMPILE API blocks are evidenced signatures under a hypothesised condition.
  Ordered queue of failed gates and their reopening evidence: lanes/sol-headers.md.
- Emission-order recipe (lane luna-order, 2026-11-01). clientde_impl_sys (AVP2/Jupiter linkage, Mac order) and
  C_Util (Mac order) were fixed as maintenance; both now emit in native order. Two candidates for render.cpp:
  - static helpers: 0 moves, but conflicts with the AVP2/Jupiter external linkage; not taken.
  - extern definitions moved: 4 moves remain, because native order puts sc_Init and the system-texture cache
    functions before their callers.
  Re-enter with the genuine prototypes for those four functions (render.h in the AVP2/Jupiter ancestry).
  Candidates: candidates/luna-order/render*.cpp.

## Workstreams (next) — resumable handoff, 2026-11-01 ~13:45

Workers are Codex-only (routing v9): Luna xhigh by default, Sol 6.1 high for hard or structural work. Resume a
lane with `cx.py run --resume <session>`; its folder under candidates/ has a REPORT.

Running at handoff: none (2026-11-01 ~14:00; all lanes reported, reviewed and integrated).
- sol-x87 found no strict rows: lowering replays exactly (VC5-X87-04), and the deciding source property is
  unknown. Client si_TiltToPlane went 296 -> 118 B.
- sol-sdk-2 closed the SDK AssignWorldPolyLightmap. Still open: sky 17 B (offset-alias load priority), pose 14 B
  (packed-Z store tie), SDK hook dispatcher 33 B (end-pointer allocation).

Done 2026-11-01 (see the campaign report). The delta toolkit grew from these:
- locate_functions (with `folded`), per-module moves and renames, template definitions, renames to overloads;
- drop_modules, declare_not_linked, the line-ending churn refusal, c2trace --suite drivers.
The ICL compiler model (operation ids, CSE emission order, literal pool) closed several d3d.ren rows.

Next, in order of expected yield:
1. Retail d3d.ren, 10 CODE_DIFFERS rows. Most are parked on one precise mechanism each:
   - DrawModelBody: 27 B, a -2 CSE window.
   - r_DoModelDrawing: 829 B, PRE keeps the list head.
   - r_DrawSprite: code exact, one unread literal.
   - d3d_Init: 18 B, an extra pointer test.
   - ShadowGeometry: 2 B.
   - InterpolateDVertices: 6 B, store order.
   - r_InitFrame: multi-region.
   - CreateOptimizedTiles: 662 B.
   - BuildLightmap: an owner decision on the asm helper.
   Re-enter only with new evidence for the named mechanism.
2. SDK (reference) rows whose retail twins are strict. These are productive with SDK-only D3D_SDK242 forms; the
   remaining ones are frame- or dataflow-distant (hundreds of bytes).
3. Engine (Client/Server). The 49 Server-strict Client rows stay blocked on per-image context. Falsified: include
   spellings, uniform shifts, A1 key order, and the header-completion branch as it stands. The 5 remaining
   clientde_impl_sys rows have falsifiers in lanes/luna-cis2 (candidates/luna-cis2/REPORT.md).
   ima.dll's 3 rows: count context and key order are both ruled out.
4. Hygiene: the 11 undecided d3d.ren identity rows and 161 undecided engine identity rows lack the evidence for a
   locator or a declaration (lanes luna-identity, luna-engine-identity).

Older workstream notes (2026-10-31), partly superseded by the above:

0. Running 2026-11-01:
   - Duplicate-copy locators (luna-locmap, sonnet-locate).
   - r_DrawModelShadows' last byte (sol-aux-2).
   - ICL operation-id model (opus-iclids, four rounds; done: ICL-LOC-04, ICL-ORD-03, ICL-CTX-04):
     0x26d0 5 B, model_InterpolateDVertices 6 B, 0x1000 43 B, r_DrawSprite 554 B, PageInLightmaps packet homes.
   - r_DrawTheModelTris 0x5250 body completion (sonnet-meshsubmit).
1. Apply the clientde_impl_sys recipe (ancestor order + storage classes + TU-owned includes) to the other
   context-limited TUs, starting with those that fail the emission screen (model_construct, lasm, DPlayDriver2,
   render, cmoveabstract) and the A1 TUs.
2. Source-shape closures from sweeps (PopSmallest, FitIntoPushawayPlanes; sweep the remaining rows).
3. d3d.ren model block on the manifest-delta gate (pose revert + MatMul rename, unit A, clipper instances).
4. Sound headers (streaming-buffer rows, CSoundMgr::Update), retail d3d.ren near-size rows.
5. Integration hygiene: engine/renderer NOT_LINKED declarations; try/scan real-path fidelity (lane sonnet-tryfix).
