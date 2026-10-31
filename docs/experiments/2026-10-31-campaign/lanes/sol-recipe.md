# sol-recipe handoff

STATUS: partial. One zero-loss winner: **de_objects.cpp**, Client `obj_AddPolyGridToLeaves` gains strict status; Server retains every strict row. Other TUs remain open after the evidence-backed recipe families below. No canonical source, manifest, provenance, accepted state, or oracle was hand-edited. No promotion was run.

## Winner and verification boundary

- Winner: `candidates/sol-recipe/de_objects.cpp` (SHA-256 `616224b38b05604b9d7a2d9e9d6e92560baf541312eb256263fd6b65bd55204a`). Review diff: `de_objects.patch`.
- Search receipt: `recon/results/20261031T181849724943Z-sol-recipe-ce03b1ab1992.json`.
- Returned four-TU handoff: `recon/results/20261031T182937925886Z-sol-recipe-7d90428f85c9.json`.
- Search stage: `whole-module/regression-checked`, **safe: true**. Client local strict **14→15**, Server **18→18**. Whole Client and Server strict losses: zero. Reference failures, structural mismatches, binding conflicts and protected failures: zero.
- Client gain: `obj_AddPolyGridToLeaves`, RVA `0x1c9d0`, resulting compiler/verified extent **672 bytes**, `EXACT_MATCH`; baseline diagnostic 49 differing bytes, first `+0x172`, now zero. Server copy RVA `0x811b`, 282 bytes, remains `EXACT_MATCH`.
- Gate: **pending designated integrator**. Search is exploratory; three clean all-eight promotion builds were not run. The four renderer and two driver images were not built by this lane. Their protections remain required at promotion.
- Integrator command: `python scripts/agent/promote.py --tu de_objects.cpp candidates/sol-recipe/de_objects.cpp`. Do not precede it with verify-only.

## de_objects diagnosis: missing external visibility, then ancestor static order

The canonical source defined `obj_RecurseAndAddObjectToLeaves` static. Its compiled object therefore emitted it after its first user `obj_AddPolyGridToLeaves`, although both Blood II images place the recursive helper before that caller. This is an own-function emission inversion, not COMDAT noise.

Shogo Linux independently marks the recursive helper **global T** at `0x5496c` (`build/candidates/shogo_linux/symbols/server.dll.nm.txt:236`). The same file marks `obj_FindMinimumNode` local **t** at `0x5488c`. Linux and Mac both define FindMinimumNode between obj_Term and the recursive helper: Mac retail10 `0x52ea4` obj_Term, `0x52f04` FindMinimumNode, `0x52fe0` Recurse (`build/candidates/shogo_mac/symbols/retail10_Shogo.tbnames.txt:1503-1505`).

Removing `static` from the recursive prototype/definition alone retains Client 14/Server 18 but leaves the target 54 bytes different. Combining that evidenced storage correction with moving the existing, still-static FindMinimumNode definition after obj_Term closes the target. This supplies real source content in the feasible interval from the brief; no include, new declaration, numeric probe, body edit, or per-image conditional is needed. The prior order-only negative did not include this missing external visibility, so it did not falsify the combined recipe.

The winner's own function sequence is native-consistent in both images. Client raw inversions go 1→0. Server's recursive-helper inversion disappears; two raw inversions remain solely among matrix/quaternion header COMDAT copies whose placement is linker-owned. `emission-baseline.json` retains every emitted name/RVA; `emit.py` reproduces the screen. The 10 named free-function bodies, all includes, globals, assertions and existing names are unchanged; `winner-audit.json` records body hashes, the complete nonblank-line multiset, CRLF preservation and unchanged canonical identities. One existing two-line provenance comment is now above the inserted FindMinimumNode block; its explicit `0x7fc3`/`0x1c840` addresses still refer to the following recursive helper. The integrator may move that prose next to its function during the clean publication gate.

The direct used StdLith umbrella was also tested for StructBank/sb_* ownership. Before bdefs, after bdefs, and after matrix_ops all failed a two-image zero-loss condition; see the complete table. Moving genuine logging CRT/Win32 headers from the reconstructed tail to the ancestor file top loses matrix peers. Keeping those imports after matrix_ops is neutral. None of these header forms is part of the winner.

## impl_common diagnosis

Baseline local strict: Client **52**, Server **72**. Its own extern function order is already consistent with native and the pinned debug screen. StdLith is a genuine supplier for this TU's live CHelpers calls, so the umbrella was tested (1) Windows→StdLith→bdefs, (2) after bdefs, and (3) replacing Helpers.h at the existing location. Every form loses strict peers in **both images**. The Windows-first form gains SetupEuler locally, and the other forms gain AlignRotation, but none is a winner.

All three umbrella forms lose Client GetStandingOn, CMoArray<byte>::Insert, BuildFrameOfReference, InterpolateRotation and UncompressRotation. Windows-first also loses Server GetStandingOn, BuildFrameOfReference, GetPerpendicularVector and quat_Slerp (while gaining Apply); after-bdefs loses those four without that gain. Replacing Helpers.h at its existing position avoids the Server quat_Slerp loss but still loses the other three. Positive totals never excuse those losses.

Putting bdefs first is neutral. Restoring Linux-private `static inline` visibility on UncompressSuperRotation, UncompressRotation, or both is neutral in both images. Linux marks these helpers local t while CVector::Norm is weak W, supporting the storage distinction. FindFileInList's full static restoration requires changing its existing shared-header external declaration; no shared header was edited in this lane. The pinned ancestry search found no intact LT1 _CMatrix/_COrientationA header. Restoring that genuine header/type ownership, or evidence for a missing Client-only dependency plus compensation, is the re-entry condition. A late unused prototype/include block is not an acceptable substitute.

Current target diagnostic bytes / first difference (masked scratch comparison, **not a strict status**):

| Target | Client RVA / baseline compiler bytes | Client baseline | Windows-first StdLith | StdLith after bdefs / existing position | Server baseline |
|---|---|---|---|---|---|
| ic_AlignRotation | 0x2ba60 / 624 | 308 / +0x2 | 372 / +0x2 | 0 / none | 0x10511 / 137; strict |
| ic_SetupModelNodeTransform | 0x28a40 / 1024 | 190 / +0x28f | 190 / +0x28f | 221 / +0x2 | 0xf3df / 484; strict |
| ic_SetupEuler | 0x29290 / 736 | 219 / +0x175 | 0 / none | 276 / +0x166 | 0xfa37 / 36; strict |
| quat_ConvertFromMatrix | 0x29970 / 368 | 276 / +0x6 | 276 / +0x6 | 276 / +0x6 | 0xf670 / 312; strict |
| ic_GetPerpendicularVector | 0x28540 / 608 | 454 / +0x35 | 157 / +0x1ca | 444 / +0x35 | 0xefec / 475; strict |

Server keeps Align/SetupModel/SetupEuler/quat_ConvertFromMatrix in these umbrella candidates, but loses GetPerpendicularVector (Windows-first: 81 / +0x3e; other two: 77 / +0xb3). The Client-only pair was checked last in the detailed residual pass; no genuine Client-only content was invented. `residual-details.json` contains raw inventory body lengths as well as compiler extents; they are different measurements and were not changed to fit one another.

## MoveObject diagnosis

Baseline local strict: Client **31**, Server **32**. RotateWorldModel Client RVA `0x3d570`, 2304 compiler bytes, has 583 differing bytes starting `+0x1ac`; Server RVA `0x17dfd`, 803 bytes, is strict. Restoring bdefs-first include order is neutral. GrowDim static alone and all seven Linux-private non-inline helpers made static in current definition order are neutral.

The order lane's Maybe-first M1 candidate was remeasured with the remaining GrowDim static correction and with all seven private helpers static. Both still gain RotateWorldModel and lose MaybeCollideWorldModel in Client (RVA `0x3de60`, baseline 1696 bytes; **1289 differences, first +0x1b**). Server stays 32. This falsifies storage classes as the missing compensation for M1. These are not winners; no search was spent on them.

Removing the two explicitly reconstructed PhysicsLT/memory context imports gives a used-header preamble: Client 31→27, Server 32→28, with Rotate still 18 bytes off (first +0x758). The M1/all-private equivalent remains 16 bytes off (+0x763) with the same peer losses. All lose DoSolidBBoxCollision, FindObjectsInMovement and Norm in both images; Client also loses Maybe, Server also ChangeObjectDimensions. This is rejected, despite the smaller target residue.

The ancestor de_world/collision include ownership remains a real recovery question. The available de_world_lt1 header cannot be imported alongside servermgr_lt1 as-is: both own conflicting WorldBsp_t/WorldData_t/WorldModelInstance_t definitions. Recovering one coherent genuine type/header ownership would require a broader shared-header brief. No dummy include or private duplicate type set was added to hit the measured +15..17 window. Re-entry: that header recovery, or new ancestor evidence of real content that restores Maybe while retaining Rotate and all peers.

## Geometry diagnosis

Baseline: Client `gr_SetupTransformation`, RVA `0x272a0`, 576 compiler bytes, **2 differences at +0x1cd** (x87 operand order); Server RVA `0xe2c6`, 141 bytes, strict. Local strict counts **0/2** (Client/Server; Server includes its retained helper copy).

An explicit matrix_ops import is neutral because the definitions were already supplied transitively. The minimal genuine used closure (math, bdefs types, quaternion; removing the reconstructed CommonLT/PhysicsLT/ic interface context) gives Client 435 differences at +0x6 and loses Server gr_SetupTransformation (4 differences at +0x27), 2→1 strict. Adding explicit matrix_ops to that minimal closure is identical. There is only one non-inline geometry body here, so no private-definition order to restore. A used Client-only dependency is still missing from evidence; the complementary count windows are not a source justification. No ClientGlob/dsys include was added for a type this body never uses.

## Complete measurement inventory

Every candidate below was compiled and checked with `compiler_kb.py try ... --src ... --peers` in **both images**, sequentially. Counts are object-local comparisons; only the winner advanced to the whole-image search above. `catalog.json`, `order-catalog.json`, `final-catalog.json` and `movement-catalog.json` state the exact source hypothesis, prediction, falsifier and evidence. The umbrella-at-existing-position check has its own `ic-stdlith-existing-position-summary.json`. All rows and complete gained/lost decorated names are in `all-trials.json`; raw CLI outputs are `<candidate>-<image>.out`.

| Candidate stem (.cpp) | Client strict; gains/losses | Server strict; gains/losses | Target diagnostic bytes C/S |
|---|---|---|---|
| geo-base | 0→0; +0/-0 | 2→2; +0/-0 | 2/0 |
| geo-explicit-matrix | 0→0; +0/-0 | 2→2; +0/-0 | 2/0 |
| geo-minimal | 0→0; +0/-0 | 2→1; +0/-1 | 435/4 |
| geo-minimal-matrix | 0→0; +0/-0 | 2→1; +0/-1 | 435/4 |
| ic-base | 52→52; +0/-0 | 72→72; +0/-0 | 308/0 |
| ic-base-first | 52→52; +0/-0 | 72→72; +0/-0 | 308/0 |
| ic-stdlith-after-bdefs | 52→51; +4/-5 | 72→68; +0/-4 | 0/0 |
| ic-stdlith-existing-position | 52→52; +5/-5 | 72→69; +0/-3 | 0/0 |
| ic-stdlith-win-first | 52→53; +6/-5 | 72→69; +1/-4 | 372/0 |
| ic-super-static | 52→52; +0/-0 | 72→72; +0/-0 | 308/0 |
| ic-uncompress-both-static | 52→52; +0/-0 | 72→72; +0/-0 | 308/0 |
| ic-uncompress-static | 52→52; +0/-0 | 72→72; +0/-0 | 308/0 |
| mo-all-private-current-order | 31→31; +0/-0 | 32→32; +0/-0 | 583/0 |
| mo-ancestor-base-first | 31→31; +0/-0 | 32→32; +0/-0 | 583/0 |
| mo-base | 31→31; +0/-0 | 32→32; +0/-0 | 583/0 |
| mo-base-used-preamble | 31→27; +0/-4 | 32→28; +0/-4 | 18/0 |
| mo-grow-static | 31→31; +0/-0 | 32→32; +0/-0 | 583/0 |
| mo-M1-all-private | 31→31; +1/-1 | 32→32; +0/-0 | 0/0 |
| mo-M1-all-private-used-preamble | 31→27; +0/-4 | 32→28; +0/-4 | 16/0 |
| mo-M1-grow-static | 31→31; +1/-1 | 32→32; +0/-0 | 0/0 |
| obj-base | 14→14; +0/-0 | 18→18; +0/-0 | 49/0 |
| obj-logging-after-matrix | 14→14; +0/-0 | 18→18; +0/-0 | 49/0 |
| obj-logging-after-matrix-extern | 14→14; +0/-0 | 18→18; +0/-0 | 54/0 |
| obj-logging-ancestor-top | 14→13; +0/-1 | 18→17; +0/-1 | 49/0 |
| obj-recurse-extern | 14→14; +0/-0 | 18→18; +0/-0 | 54/0 |
| obj-recurse-extern-find-first | 14→15; +1/-0 | 18→18; +0/-0 | 0/0 |
| obj-stdlith-after-bdefs | 14→14; +0/-0 | 18→17; +0/-1 | 228/0 |
| obj-stdlith-after-matrix | 14→14; +0/-0 | 18→17; +0/-1 | 228/0 |
| obj-stdlith-after-matrix-extern | 14→14; +0/-0 | 18→17; +0/-1 | 228/0 |
| obj-stdlith-win-first | 14→13; +0/-1 | 18→16; +0/-2 | 228/0 |

The winning combination has no new source-body family to search. Do not repeat the falsified preamble/storage families without a new ancestor dependency or a discriminator that addresses the named lost peer. No count scans, padding declarations, dead code, invented assembly, volatile, pragmas or declspec were introduced. Shipping images remained read-only. Sources in excluded lanes were read only when explicitly pinned as evidence; none were edited.

Tooling: `run.py` orchestrates serial official measurements; `make.py`, `order.py`, `final_discriminators.py`, `movement_preamble.py` construct ordinary-source candidates; `emit.py` is the pinned emission tool copied into this lane so its relative ROOT resolves correctly. `details.py` and `complete_details.py` collect required residual diagnostics from private objects; masked zero differences never replace the strict verifier. `source-identity.json` records the starting four canonical source hashes. `winner-audit.json` confirms those four sources still match at handoff.
