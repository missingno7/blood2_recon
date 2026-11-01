# sol-a1keys — Client A1 pairwise key order

STATUS: partial. Pairwise diagnosis is complete for the seven currently non-strict Client rows.
All seven have complete native-byte closures under narrowly specified compiler-child key interventions.
No ordinary-source candidate produced a strict gain without a strict loss; no search or promotion was run.
The other two requested rows, interpolation and PolyGrid, were already strict in both images.

All diagnostic field names, interpretations, new comments and hypothesized source structures are OURS.
An intervention/probe object is never a reconstruction candidate or accepted strict proof.
Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. Shipping binaries and installed compiler files were read-only.

## Scope, identity and current baseline

The four TUs are impl_common.cpp, geomroutines_includes.cpp, MoveObject.cpp and de_objects.cpp
(the last owns obj_AddPolyGridToLeaves; objectmgr.cpp is not its owner). The coherent region has 149 functions.
Claim: `recon/results/20261101T043107819311Z-sol-a1keys-fd3078acd865.json`, scope `tuset-acda7bedcb22`.
Read the goals, README, workflow, CODEX_COMMON, phase model, all requested VC5 rules/toolkit instructions,
the six pinned campaign reports and Huffman's repaired PopSmallest definition-position provenance.
The relevant sonnet-order section 4b was followed for the MoveObject static-helper lead.

Compiler: pinned VC5 SP3; Client.exe `/O2 /MT`, Server.dll `/O1 /MT`. Each source experiment used
the stock `compiler_kb.py try --src/--overlay --peers` compiler, scratch layout and strict verifier in both images.
Private headers were placed at canonical paths by overlays. No absolute-path source includes were added.

Filtered local strict counts exclude IGNORED/NOT_LINKED claims. Earlier raw diagnostic counts that included
an ignored COMDAT are superseded by this table and `baseline.json`; the discrepancy was counting, not codegen.

| TU | Client strict before = canonical after | Server strict before = canonical after |
|---|---:|---:|
| impl_common | 52 | 72 |
| geomroutines_includes | 0 | 2 |
| MoveObject | 31 | 32 |
| de_objects | 15 | 18 |

`baseline.json` retains every local verifier row, native RVA/size and complete byte comparison.
Canonical source/header hashes are unchanged (`final-audit.json`). The final current gate compiles also reproduce
all eight retained TU/image objects' code, data, symbol and relocation content (`current-source-freshness.json`).
Capture absolute-source versus gate basename `.file` auxiliary metadata and its displaced symbol indices are
accounted for explicitly; no instruction/data byte or binding target is ignored or transformed.
Each original capture independently replays to the entire original COFF except timestamp, before any intervention.

| Requested row | Client bytes before → final canonical | First Client byte difference | Server bytes before → after |
|---|---:|---:|---:|
| quat_ConvertFromMatrix | 276 → 276 | +0x6 | 0 → 0 |
| ic_GetPerpendicularVector | 454 → 454 | +0x35 | 0 → 0 |
| ic_SetupEuler | 219 → 219 | +0x175 | 0 → 0 |
| ic_SetupModelNodeTransform | 190 → 190 | +0x28f | 0 → 0 |
| ic_AlignRotation | 308 → 308 | +0x2 | 0 → 0 |
| ic_InterpolateRotation | 0 → 0 | — | 0 → 0 |
| gr_SetupTransformation | 2 → 2 | +0x1cd | 0 → 0 |
| RotateWorldModel | 583 → 583 | +0x1ac | 0 → 0 |
| obj_AddPolyGridToLeaves | 0 → 0 | — | 0 → 0 |

## Deciding recipes, native orders and shared-cause groups

Let `F(x)=(x xor (x>>16)) & 0xffff`, and `E(C; ids)=C xor XOR(F(id))`.
Each table row has equal high/cost halves H; the full key is `(H<<16) | E(...)`.
VC5 sorts descending. Every listed native Client constraint is **A < B**, so B must sort first.
These are hashed-expression-key orders, not numeric symbol-ID ordering.

FE means a source/front-end ID; BE means an inline/backend clone ID. Unnamed compiler symbols retain their
actual IDs; assigning them specific i/j/k roles is an inference from the quaternion source and expression shape.
Event numbers below belong to this lane's immutable input capture epoch, not another lane's capture.

| Row / profile | H | A low key | B low key | Representative baseline event(s) |
|---|---:|---|---|---|
| quat_ConvertFromMatrix / Q | 0103 | E(1b1; FE31808, FE31813) | E(1b5; FE31808, FE31814) | 6528 |
| ic_GetPerpendicularVector / P | 0001 | E(122; FE32133) | E(122; FE32135) | 1417, 1562 |
| ic_SetupEuler / E | 0103 | E(035; FE32310, BE33236) | E(0ca; FE32310, BE33234) | 5283 |
| ic_SetupModelNodeTransform / N1 | 0102 | E(016; FE32220, BE33161) | E(016; FE32220, BE33160) | 3119 |
| same / N2 | 0103 | E(346; FE32220, BE33159) | E(0ba; FE32220, BE33160) | 3231 |
| same / N3 | 0103 | E(35f; FE32220, BE33159) | E(0ba; FE32220, BE33161) | 3284 |
| ic_AlignRotation / A1 | 0102 | E(016; FE32552, BE34249) | E(016; FE32552, BE34248) | 14297 |
| same / A2 | 0103 | E(002; FE32552, BE34247) | E(06d; FE32552, BE34249) | 14462 |
| gr_SetupTransformation / G | 0001 | E(122; FE30525) | E(122; FE30526) | 583 |
| RotateWorldModel / R1 | 0102 | E(597; FE35582) | E(5d1; FE35582) | 13902, 13938, 13975, 14012 |
| same / R2 | 0102 | E(59f; FE35582) | E(5d1; FE35582) | 13903, 13939, 13976, 14013 |

The exact pair sets and actual native-closing-probe matches are in `pairs-impl_common.json` and
`pairs-MoveObject.json`. The stock geometry sweep and event report are in `geom-sweep.json` and
`trace/cap/geomroutines_includes-Client/forced-event583-1.json`.

* **Quaternion conversion family:** Q, E, N1..N3 and A1..A2 are the standalone and three inline copies of
  quat_ConvertFromMatrix. FE31808 is its `_mat`; FE32310/FE32552 are caller `_mat`, FE32220 is `_mNode`.
  Their unnamed index sources are distinct clone instances, not one shared numeric ID.
* **Raw pointer-address sorting:** P uses `_pVec` FE32133 versus `_pPerp` FE32135. G uses `_pScale` FE30525
  versus `_pMat` FE30526. They share the 0x0122 address-key recipe but have distinct source pairs and TUs;
  this does not establish one missing common header.
* **Matrix-product family:** both R recipes depend on the single FE `_fullTransform` ID 35582, with different
  fixed IR contributions. Both native inequalities reduce to `F(fullTransform) & 0x40 == 0` for these recipes.
  All four columns must use the native order. Other already-correct comparisons constrain any whole-source shift.
* **Protected controls:** ic_InterpolateRotation and obj_AddPolyGridToLeaves need no repair. Their full sweeps
  are retained so a future shared edit can be checked against them. No new gain is claimed for either row.

`strict-control-guards.json` records ten equal-cost native guards for interpolation and eight for PolyGrid.
Representative constraints (already correct; preserve **A > B**) are:

| Strict control / event | H | A low key | B low key | Bytes if individually reversed |
|---|---:|---|---|---:|
| InterpolateRotation 4398 | 0101 | E(14d; FE32282 `_pRot2`) | E(14d; FE32281 `_pRot1`) | 2 |
| InterpolateRotation 4399 | 0001 | E(122; FE32281 `_pRot1`) | E(122; FE32282 `_pRot2`) | 2 |
| InterpolateRotation 4439 | 0001 | E(000; BE33192 `_omega`) | E(000; FE32283 unnamed) | 40 |
| AddPolyGridToLeaves 908 | 0102 | E(20c; FE35667 `_mat`) | E(209; FE35667 `_mat`) | 4 |
| AddPolyGridToLeaves 661 | 0102 | E(00a; FE35667, BE35969 unnamed) | E(061; FE35667, BE35969) | 10 |

For example, the Client +2 that closes Q/P flips interpolation's 4399 guard; the early-region gain is not safe.
Server interpolation has no key events; all 102 Server PolyGrid single-event forces leave its code unchanged.
That is a bounded sensitivity result, not a claim that arbitrary multi-event or source changes are inert.

### Both-image constraints

The Server captures contain exactly the same FE recipes for Q, P and G, but require **A > B**.
For example, Q Server event 3557 is the identical FE31808/31813/31814, constants 1b1/1b5 recipe as Client 6528.
P Server event 1075 is the identical FE32133/32135, constant 122 recipe. G has the same 30525/30526 recipe.
`server-corresponding-pairs.json` retains every corresponding Server comparison, including other cost classes.
Forcing the Client recipe profile in the unshifted Server captures independently breaks each strict copy:
Q becomes 259 bytes different (first +0x3), P 4 bytes (first +0x3e), G 2 bytes (first +0x27).
Only that selected Server function changes. See `server-client-profile-conflicts.json` and
`DIAGNOSTIC-joint-Server-*.json`.

This is a stronger fixed-topology discriminator than a failed small uniform scan: **any identical assignment of
FE IDs in both images gives the same key order**, while these native copies need opposite orders. Moving a common
header or reordering declarations alone cannot satisfy both while the recipes stay identical. Genuine per-image
declaration content or a real source form/topology change is required; a static/layout change can matter if it
changes that topology differently at /O1 and /O2. This does not justify filler or a source fork per image.

Server SetupEuler, AlignRotation and InterpolateRotation have no key-comparison events: their /O1 bodies call
the helpers out of line. The standalone quaternion/Slerp copies are separately protected. Server model-node has
270 events, RotateWorldModel 516, geometry 204; all full sweeps were completed.

## Causal interventions and complete sweeps

All 18 row/image sweeps are complete, including both directions of an equal-key comparison: **10,197 forced trials**.
All cost classes were included, as required by DIA-03; no row is called closed based only on equal-cost screening.
`final-audit.json` independently verifies every expected (event, forced result) trial is present.

`fastforce.py` only scopes the stock debugger intervention to its target function. It keeps the stock force
implementation, reports, comparator and object comparison. Three initial controls plus five code-changing causal
controls agree with stock force on the entire COFF except timestamp (`fastforce-validation.json`,
`fastforce-causal-validation.json`). Unperturbed replays of all eight captures also agree on the entire COFF.

For multi-event rows, the native-closing count probe was used only to identify consistent unchanged-recipe
orders. `joint.py` then forces those exact recipes in the **unshifted** capture; it does not insert any declarations,
change IDs, transplant code or feed a forced object into a reconstructed build. Every joint run changes only its
selected function. The retained per-group hit counts include repeated merge-sort invocations.

| Client row | Events / trials | Baseline bytes | Best single force | Joint profile bytes | Changed comparisons by profile |
|---|---:|---:|---:|---:|---|
| quat_ConvertFromMatrix | 722 / 731 | 276 | 0 | 0 | 4 |
| ic_GetPerpendicularVector | 672 / 831 | 454 | 2 | 0 | 25 |
| ic_SetupEuler | 844 / 887 | 219 | 0 | 0 | 4 |
| ic_SetupModelNodeTransform | 938 / 1099 | 190 | 182 | 0 | 8, 4, 4 |
| ic_AlignRotation | 668 / 694 | 308 | 9 | 0 | 8, 4 |
| ic_InterpolateRotation | 299 / 324 | 0 | 0 | already strict | — |
| gr_SetupTransformation | 627 / 688 | 2 | 0 | 0 | one causal event |
| RotateWorldModel | 1615 / 1741 | 583 | 127 | 0 | 20, 16 |
| obj_AddPolyGridToLeaves | 426 / 426 | 0 | 0 | already strict | — |

Q also closes at unequal-cost events 6526 and 6527, and Euler at unequal-cost 5281 and 5282. Those are real
source-shape alternatives, not count-window witnesses. The equal-cost Q/E recipes above independently close
the entire functions, so the source explanation is not uniquely determined by these interventions.

The probe scan before the actual quat_lt1.h include found first complete Client closures at Q +2, P +1,
Euler +48, model-node +37 and Align +25 (searched 0..256). Euler's individual recipe begins flipping at +44,
but a whole-function closure first occurs at +48: the other native orders still matter. Rotate closes first at
+15 before its definition (searched 0..32). Interpolation is already strict at +0. The compiled probe evidence
is in `DIAGNOSTIC-*-windows.json`, `DIAGNOSTIC-*-selected.json` and `trace/cap/DIAG-*`.
These declarations/probe objects are diagnostics only and must never be searched or promoted.

## Source structures tested, predictions and falsifiers

The metadata files retain predictions/falsifiers written before compiling. Every gain below still failed strict
protection. Header experiments were stopped on the first consumer's strict loss; no all-consumer safety is claimed.

1. **Used math-header preamble / layout-proxy location** (`structures.json`): move quat, matrix, or the whole used
   math block before reconstructed views; move or diagnostically remove the explicitly OURS IC_CHECKOFFSET proxies;
   co-locate real Matrix template definitions before their users. Prediction: different header/extern identity movement,
   with a Client gain and both-image peers retained. Falsifiers: no gain or any strict loss. None qualified; the proxy
   removals can reduce Client quaternion to two bytes but lose Server quaternion/Slerp and a Client control.
2. **Mac/source-evidenced accessors** (`accessors.json`): actual GetCurAnim/GetPrevAnim calls; the Mac Yaw/Pitch/Roll
   orientation-local form; ancestor vector assignment/Dot/scalar-multiply/+= forms while retaining LT1 normalization.
   Prediction: real inline topology differs at /O2, scalar /O1 code stays strict. All failed. Animation accessors gain
   Client quaternion/perpendicular but lose Client UncompressRotation and three Server rows. Orientation-local changes
   the Server homes/code (36 bytes) and fails; vector forms lose both-image peers.
3. **Quaternion static-table storage and real definition order** (`statics.json`): the existing used g_QNext table
   becomes function-local static, at entry or after locals; optionally FromMatrix precedes ToMatrix, before GetVectors.
   Storage is explicitly unresolved in the canonical provenance. No filler/table-value/runtime algorithm change was used.
   Prediction: move the real table relative to parameters/indices. Every variant loses strict peers; none is eligible.
4. **Existing inline compression helper definitions before users** (`helperorder.json`): move Super, normal, or both
   unchanged bodies to the helper block, relying on first-user emission deferral. Prediction: FE/BE relative identities
   change without added declarations. Every variant loses strict peers; no safe gain.
5. **Ancestor MoveObject static order and actual ToWorldModel calls** (`movestructures.json`): the Linux/Mac-evidenced
   MaybeCollideWorldModel definition before Rotate, with both world-model helpers static, reproduces the known coupled
   lead: Client Rotate becomes strict, Maybe becomes non-strict; Server retains 32/32. Replacing the actual casts by the
   already-defined ToWorldModel helper at Rotate and/or Maybe sites does not repair that loss. The Rotate-only wrapper
   on canonical order is strict-neutral. This reproduces sonnet-order section 4b rather than inventing a new placement.
6. **Genuine quaternion reference-overload API** (`quatwrapper.json`, `quatdirect.json`): both Mac Rotate calls name
   DRotation&/DMatrix& overloads. Test a labelled forwarding-body hypothesis, then a direct body of the same existing
   Monolith quaternion algorithm (one fewer inline layer). Mac pointer/reference copies both have size 392 and no calls,
   which does not uniquely recover their C++ statement form. Both hypotheses fail: Rotate worsens; direct body also
   loses FindObjectsInMovement in both images. This body form remains unresolved, not a proven original wrapper.

The exact all-peer outcomes follow. `source-results.json` retains full mangled gained/lost names and commands' logs.
Each cell shows strict before→after, then newly strict/lost function names; these are local exploratory facts only.

| Experiment / evidence | Client local strict | Server local strict |
|---|---|---|
| [im-quat-preamble.cpp](im-quat-preamble.cpp.try-stock.json) | 52→52 | 72→70 −quat_ConvertFromMatrix,quat_Slerp |
| [im-matrix-preamble.cpp](im-matrix-preamble.cpp.try-stock.json) | 52→52 | 72→72 |
| [im-math-preamble.cpp](im-math-preamble.cpp.try-stock.json) | 52→52 | 72→71 −quat_Slerp |
| [im-no-layout-proxies.cpp](im-no-layout-proxies.cpp.try-stock.json) | 52→51 −ic_UncompressRotation | 72→70 −quat_ConvertFromMatrix,quat_Slerp |
| [im-checks-after-math.cpp](im-checks-after-math.cpp.try-stock.json) | 52→52 | 72→70 −quat_ConvertFromMatrix,quat_Slerp |
| [im-template-defs-before-users.cpp](im-template-defs-before-users.cpp.try.json) | 52→50 −ic_InterpolateRotation,ic_UncompressRotation | 72→72 |
| [im-anim-accessors.cpp](im-anim-accessors.cpp.try.json) | 52→53 +ic_GetPerpendicularVector,quat_ConvertFromMatrix −ic_UncompressRotation | 72→69 −ic_GetPerpendicularVector,quat_ConvertFromMatrix,quat_Slerp |
| [im-orientation-accessors.cpp](im-orientation-accessors.cpp.try.json) | 52→51 −ic_UncompressRotation | 72→71 −ic_SetupEuler |
| [im-perp-vector-forms.cpp](im-perp-vector-forms.cpp.try.json) | 52→50 −ic_InterpolateRotation,ic_UncompressRotation | 72→71 −ic_GetPerpendicularVector |
| [quat-next-entry-existing.h](quat-next-entry-existing.h.try.json) | 52→51 +ic_GetPerpendicularVector −ic_InterpolateRotation,ic_UncompressRotation | 72→69 −ic_GetPerpendicularVector,quat_ConvertFromMatrix,quat_Slerp |
| [quat-next-entry-from-first.h](quat-next-entry-from-first.h.try.json) | 52→51 +ic_GetPerpendicularVector −ic_InterpolateRotation,ic_UncompressRotation | 72→69 −ic_GetPerpendicularVector,quat_ConvertFromMatrix,quat_Slerp |
| [quat-next-after-locals-existing.h](quat-next-after-locals-existing.h.try.json) | 52→51 +ic_GetPerpendicularVector −ic_InterpolateRotation,ic_UncompressRotation | 72→69 −ic_GetPerpendicularVector,quat_ConvertFromMatrix,quat_Slerp |
| [quat-next-after-locals-from-first.h](quat-next-after-locals-from-first.h.try.json) | 52→51 +ic_GetPerpendicularVector −ic_InterpolateRotation,ic_UncompressRotation | 72→69 −ic_GetPerpendicularVector,quat_ConvertFromMatrix,quat_Slerp |
| [im-helper-super.cpp](im-helper-super.cpp.try.json) | 52→51 −ic_InterpolateRotation | 72→71 −ic_GetPerpendicularVector |
| [im-helper-normal.cpp](im-helper-normal.cpp.try.json) | 52→49 −GetStandingOn,ic_InterpolateRotation,ic_UncompressRotation | 72→70 −GetStandingOn,ic_GetPerpendicularVector |
| [im-helper-both.cpp](im-helper-both.cpp.try.json) | 52→50 +ic_GetPerpendicularVector −GetStandingOn,ic_InterpolateRotation,ic_UncompressRotation | 72→70 −GetStandingOn,ic_GetPerpendicularVector |
| [mo-ancestor-static.cpp](mo-ancestor-static.cpp.try.json) | 31→31 +RotateWorldModel −MaybeCollideWorldModel | 32→32 |
| [mo-rotate-wrapper.cpp](mo-rotate-wrapper.cpp.try.json) | 31→31 | 32→32 |
| [mo-ancestor-wrapper-rotate.cpp](mo-ancestor-wrapper-rotate.cpp.try.json) | 31→31 +RotateWorldModel −MaybeCollideWorldModel | 32→32 |
| [mo-ancestor-wrapper-maybe.cpp](mo-ancestor-wrapper-maybe.cpp.try.json) | 31→31 +RotateWorldModel −MaybeCollideWorldModel | 32→32 |
| [mo-ancestor-wrapper-both.cpp](mo-ancestor-wrapper-both.cpp.try.json) | 31→31 +RotateWorldModel −MaybeCollideWorldModel | 32→32 |
| [mo-rotate-wrapper-quatref.cpp](mo-rotate-wrapper-quatref.cpp.try.json) | 31→31 | 32→32 |
| [mo-ancestor-wrapper-both-quatref.cpp](mo-ancestor-wrapper-both-quatref.cpp.try.json) | 31→30 −MaybeCollideWorldModel | 32→32 |
| [mo-rotate-wrapper-quatref.cpp + direct header](mo-rotate-wrapper-quatref.cpp.direct.try.json) | 31→29 −FindObjectsInMovement,MaybeCollideWorldModel | 32→31 −FindObjectsInMovement |
| [mo-ancestor-wrapper-both-quatref.cpp + direct header](mo-ancestor-wrapper-both-quatref.cpp.direct.try.json) | 31→29 −FindObjectsInMovement,MaybeCollideWorldModel | 32→31 −FindObjectsInMovement |

Measured 25 ordinary source/structure variants, each in both images. Repeated stock-layout control runs are not counted again.

## Images, census and gate result

**Winner: none. Search receipt: none. `safe`: N/A. Exact promote command: N/A.**
No candidate passed the required local zero-loss-gain precondition, so search.py and the all-eight promotion gate
were not invoked. No verify-only, promotion, commit, push, reset, stash or history rewrite was performed.

The census was rerun after the lane work. Its final snapshot is input-stable and coherent, with zero object replay
or ledger drift. It exits 1 because 14/15 diagnostic validation controls pass: the unrelated SDK renderer
`d3d_clip.obj ?d3d_CopyNoExtra@@` control expects an AMBIGUOUS_DUPLICATE row that is absent. No cause or proof is
invented for that absent row and no check was weakened. See `census-final.log` and `census-final-summary.json`.
The final `other_image_strict` summary is 49 Client rows / 45,424 B (plus its Server counterpart summary).

Other campaign publications changed the retained whole-image snapshot during the session. Those gains are not this
lane's work. The four target sources/header and current object content stayed identical, independently checked.
The table reports the final read-only accepted snapshot and this lane's accepted delta, not a new all-eight build.

| Image | Final accepted rows / bytes | Lane accepted gained / lost | Fresh lane evidence |
|---|---:|---:|---|
| Server.dll | 1678 / 189199 | 0 / 0 | Four TU objects compiled/diagnosed; no whole-image gate |
| Client.exe | 2278 / 355882 | 0 / 0 | Four TU objects compiled/diagnosed; no whole-image gate |
| d3d.ren | 373 / 229232 | 0 / 0 | Cached census replay only |
| soft.ren | 154 / 29680 | 0 / 0 | Cached census replay only |
| d3d.ren@sdk24.2a | 256 / 84816 | 0 / 0 | Cached census replay only |
| soft.ren@sdk24.2a | 139 / 26016 | 0 / 0 | Cached census replay only |
| softsnd.dll | 182 / 21462 | 0 / 0 | Cached census replay only |
| ima.dll | 90 / 7055 | 0 / 0 | Cached census replay only |

RVAs/sizes, NOT_LINKED/IGNORED rows, vtables, relocation/IAT/data bindings, linker checks and conflicts were never
hand-edited or weakened. Exploratory gain/loss facts do not amend accepted claims. Shared-header variants failed on
the measured consumer and were never submitted as globally safe. No original game or shipping code was modified,
copied into a candidate or used to replace matching verification.

## Resumable handoff / next discriminators

* Use the Q/P/G both-image contradiction as a hard screen. A new shared count/order proposal needs evidence that it
  changes per-image declarations or expression topology; repeating uniform include spellings or scalar probes cannot
  satisfy the identical fixed recipes with opposite required signs.
* The quaternion inline family has one shared source helper but different clone IDs and constraints. Recover the
  genuine LT1 Matrix/quaternion/provider form; measure Q, Euler, node, Align and both strict controls together.
  A final FE seed alone is insufficient when real inline/CSE timing changes the recipes (CTX-12 caution).
* MoveObject's ancestor static layout remains a genuine coupled lead. It must restore MaybeCollideWorldModel without
  losing Rotate or FindObjectsInMovement. ToWorldModel and both reconstructed quaternion overload bodies above are
  falsified under the tested context; reopen them only with new source evidence or a distinct discriminator.

Evidence entry points: `baseline.json`, `final-audit.json`, `current-source-freshness.json`,
`fastforce-causal-validation.json`, `pairs-impl_common.json`, `pairs-MoveObject.json`,
`server-corresponding-pairs.json`, `source-results.json` and all `DIAGNOSTIC-joint-*.json` reports.
The exact native-order recipes are retained separately from numeric count probes and source hypotheses.

Reproduction/resume: `lab.py captures` and `lab.py keys` create a new baseline (retain the current directory first);
`lab.py sweeps` resumes missing sweep JSONs; `audit.py` checks completeness; `joint.py` repeats the six recipe-only
closures. `structures.py`, `accessors.py`, `statics.py`, `helperorder.py`, `movestructures.py`, `quatwrapper.py`
and `quatdirect.py` retain the source experiments. Stock scripts/tools remain untouched.

Stock `predict --choice --target` results for every repair/control profile and the three conflicting Server profiles are retained in `predictions/` and `predictions-summary.json`, with separate both/front_end/back_end shifts over 0..512. They are conditional recipe predictions, not source candidates or a global-period claim.

Returned immutable handoff: `recon/results/20261101T051950195636Z-sol-a1keys-9e9487fa2fb0.json`.
