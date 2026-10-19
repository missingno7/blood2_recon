# hc-col: engine context under C04

Returned lane report, 2026-10-18. All interpretation, reconstructed local names and
source-order hypotheses here are OURS. Only `EXACT_MATCH` and
`FUNCTION_MATCH_STRICT` count. This lane never promotes or publishes accepted
state. Shipping binaries, installed compiler files and other worktrees remain
read-only.

The starting commit is `38d16773` (C04), with canonical parent `f08ac162`.
The complete initial engine status reproduced the supplied
`hc-base/04-dsys/status.json` **exactly**, including all non-strict details,
bindings, vtables and conflicts. Evidence is in
`candidates/hc-col/00-c04/`; commands use explicit
`--root D:/Prog/blood2_recon_wt_col`, preventing ledger publication.

`candidates/CODEX_COMMON.md` and `candidates/PREDICT_METHOD.md` were absent.
The user was notified while baseline work continued. `context.py next` failed
on the already documented missing immutable receipt fact
`83158c283ef2300552b15a597bd38038a6d4cb46fad374a12fe549dafd553e60`.
An overlapping context query also encountered its SQLite lock. No receipt,
knowledge rule or verifier was repaired or bypassed; the explicit assignment
and fresh whole-image measurements supplied scope and current facts.

## Measured checkpoints

| engine image | canonical rows / RVAs / bytes | C04 rows / RVAs / bytes | checkpoint 27 rows / RVAs / bytes |
|---|---:|---:|---:|
| Client.exe | 2239 / 2089 / 333034 | 2213 / 2070 / 316938 | 2216 / 2073 / 318010 |
| Server.dll | 1650 / 1485 / 176554 | 1634 / 1470 / 172578 | 1635 / 1471 / 173483 |

Checkpoints 14, 27 and independently rebuilt final checkpoint 29 have identical complete
engine status JSON. Relative to C04, 27 gains three net Client RVAs / 1,072
bytes and one net Server RVA / 905 bytes. Both conflict sets remain empty.
This is an experimental increment, **not a strict-safe winner**: it loses
Client PopSmallest and Server CalculateCollisionResponse relative to C04.
`29-protect-vs-c04.json` records both failures without exemptions. There are
no C04 NOT_LINKED/IGNORED changes or previously fully verified vtable losses.
The canonical comparison still has 53 protected strict-row failures and 12
formerly fully verified vtables affected by the cumulative base-chain change.
These failures are retained, not excused as context or duplicate artifacts.

## Retained source changes and evidence

* `HNode::Load`: Shogo debug RVA `0x2338d` stores the recursive result at
  `[ebp-4]`, tests it, and links the child in the success arm. Restoring the
  real result local and branch form makes Load strict in both images:
  Client `0x274f0`, 192-byte emitted extent; Server `0xe3b5`, 135 bytes.
  At C04 these had 139 / 30 masked differing bytes and 176 / 133-byte extents.
  Load's source change also recovers Client Save, but shifts Client Pop out
  of its native operand-order window.
* Save's node count is a 16-bit local in both siblings. Linux Save
  `0x65e10` places nodes at `-0xc`, i at `-0x10`, pNode at `-0x14`, the
  second Pop result at `-0x18`, the first at `-0x1c`, and the word count at
  `-0x1e`. The retained declaration sequence is an inference from the
  unoptimized GCC allocation, not a proven Blood II source spelling.
  Windows debug stack-slot order alone did not establish declaration order;
  the early experiment based on it is explicitly superseded.
* collision's `<float.h>` include is a TU-local ancestry hypothesis, supported
  by the Talon collision include list. It adds 36 measured FE IDs in both
  images. It recovers Client SimpleBoxBSPIntersect and FitIntoPushawayPlanes
  and Server CollideWithWorld, while regressing Server CalculateCollisionResponse.
  It reduces Server ReallyClassifyPointsGeneric from 17 to 4 differing bytes
  and Client DoInterObjectCollisionResponse from 503 to 77, without proving
  either row.
* clientde_impl no longer repeats five dsys render API prototypes now supplied
  by C04's genuine platform chain. Its full-image rows, including the C04
  ci_FitPolyGrid gain, are retained.

## Compiler evidence and limits

Fresh captures for all six assigned TUs are under `build/c2trace/cap/col00-*`,
in both images where the TU is compiled. All experiment captures stay in this
worktree. `keys.json` retains the complete TU trace, not only the selected
function printed in the short log. `*-choices.json`, `*-predict.json` and
`*-causal.json` under `candidates/hc-col/` preserve recipes, sampled windows,
actual symbol IDs, comparator callers and independent reversal results.
Forced objects and count probes are diagnostics only; none enters a build.

A comparator can be visited repeatedly in different passes. For example,
Huffman Save events 1131/1132 did not change code when independently reversed;
event 1133 did. Likewise Reload's causal comparison is event 976, not its
earlier equal-recipe visits. Numeric event identities are capture-local.
Recipes and operand shapes must be re-established after any context change.
All predictions remain conditional on expression topology and fixed internal
LR numbers, as stated by the unchanged predictor.

Natural `$S` suffixes were recorded in every full snapshot. C04 examples:
Client/Server collision g_Pos `31120/31074`, Huffman g_ClearMasks
`31117/31071`, impl_common g_QNext `32323/32277`, serverde s_ConeCenter
`35944/35898`, and Client clientde g_QNext `36922`. SoundBuffer has no natural
`$S` symbol; no measurement declaration was added to its source. Huffman's
g_ClearMasks precedes the edited bodies, so its unchanged suffix does not mean
the later Pop IDs stayed unchanged. `keys` independently measures that shift.

| TU / measured static | Client C04 -> final | Server C04 -> final |
|---|---:|---:|
| collision / g_Pos | 31120 -> 31156 | 31074 -> 31110 |
| collision / g_pRequest | 31103 -> 31139 | 31057 -> 31093 |
| Huffman / g_ClearMasks | 31117 -> 31117 | 31071 -> 31071 |
| impl_common / g_QNext | 32323 -> 32323 | 32277 -> 32277 |
| serverde_impl / s_ConeCenter | 35944 -> 35944 | 35898 -> 35898 |
| clientde_impl / g_QNext | 36922 -> 36922 | not compiled |
| SoundBuffer | no natural $S in either snapshot | not compiled |

Full suffix lists (including all collision statics) are in each snapshot's
`suffixes.json`; no suffix was obtained by adding a measurement declaration.

## Genuine re-entry evidence retained privately

`experiments.json` records hypotheses, predictions and falsifiers;
`prepare.py` reconstructs the bounded private source candidates. Candidate
source, capture IL, objects and whole-TU byte diagnostics are preserved.

Families include Linux helper definition order; debug result/byte locals;
the complete evidenced Huffman interface; stdio required by sibling ShowBytes;
removal of complete synthetic check sets; normal include boundaries; genuine
collision movement/common headers; dsys prototype cleanup; identity-cast
cleanup; and Mac quaternion reference overloads. Regressive families are not
selected piecemeal by declaration cost.

Particularly useful new evidence is `HObjToDObj`: Mac names the helper and
Shogo debug `0x28680` shows its identity conversion and non-null assertion at
`C:\proj\DE\Shared\impl_common.h:23`. PhysicsLT debug bodies distinguish
real cached object locals from direct helper calls. Candidate 26 restores the
live helper and those exact distinctions, without unused locals. The initial
full checkpoint 28 is INCOMPLETE: client_filemgr lacked ASSERT's declaration.
Its partial-image counts are not proof. Checkpoint 28a supplies the genuine
bdefs dependency at impl_common.h's boundary and completes both images.
The protected bdefs header itself is unchanged. The separate verified
`candidates/hc-col/28a-physics.patch` preserves this structural alternative.

28a has Client 2,213 strict rows / 2,070 RVAs / 318,426 bytes and Server
1,635 / 1,471 / 173,314. Against retained checkpoint 27, it gains Client
AlignRotation (608 bytes) and sm_UpdateClientInWorld (1,840); Server Apply
(530) and both 73-byte sentinels. It loses Client GetPerpendicularVector,
quat_ConvertFromMatrix, EulerRotateX, LMessage::WriteDWord and
sm_ProcessNagledPackets; Server GetPerpendicularVector, quat_Slerp and
OnSoundUpdatePacket. Thus it has three fewer strict RVAs overall than 27,
despite 247 more strict bytes, and ten protected C04 row failures. Its
sentinel capture measures the genuine helper's +4 ID effect: pPoints becomes
37221 / 37236 versus C04's 37217 / 37232. Both satisfy the bit requirement
below. The Client inlined cone caller remains non-strict.

The new evidence does not authorize changes to the manager or base-chain
headers owned by the other lane. No such header was edited here.

## Native requirements and row diagnoses

Let F(id) denote the unchanged predictor's folded symbol contribution. These
requirements apply to the recorded expression shapes and fixed backend
numbers, not arbitrary edits or a global period. A one-comparison diagnostic
reversal proves a causal byte discriminator only; full builds decide strict
status. Unless stated otherwise, IDs and events refer to col00 captures.

| diagnosis | measured native requirement / source conclusion |
|---|---|
| H-LOAD | Real recursive-result local and success-arm linking from debug 0x2338d recover both complete bodies. |
| H-SAVE | C causal event 1133 requires F(pSmallest1) XOR 0x122 > F(pSmallest2) XOR 0x122. C04 IDs 31307/31308 fail; S IDs 31261/31262 already pass. Real Load local plus Linux-inferred declarations restore both Save bodies. |
| H-POP | Same-high 0x1020000, constant 0x15, a = F(nodes) XOR F(anonymous), b = F(nodes) XOR F(iSmallest). Native C needs b-first; S needs a-first. Final C nodes/anonymous/iSmallest = 31327/31329/31330, +2 over C04. The resulting C one-byte SIB mismatch at +0x21 is unresolved; S remains strict. Definition-order/interface/real-byte-local families all lose peers. |
| C-FIT | C event 6162 requires (F(pts31337) XOR F(anonymous31341) XOR F(plane31346)) & 8 = 8. S corresponding IDs 31291/31295/31300 require bit 8 = 0. Genuine float.h's +36 satisfies both; full bodies are strict. Earlier equal-recipe event 6139 was not causal. |
| C-CALC | S after float.h: event 7680 requires F(pObjectVel31068) & 4 = 0 (constants 0x1e0/0x1e5); event 7524 is another isolated full 4->0 discriminator. C04 pObjectVel31032 passed. C has only the inline copy inside DoObject; no standalone Client row or ID is invented. Movement-interface family recovers S but loses peers. Debug-evidenced plane-first dot spelling alone (30) leaves both image bodies identical, falsifying that repair. |
| C-CLASS | S after float.h: event 331 requires F(pCur31179) & 0x10 = 0x10 (0x195/0x182); reversal removes the remaining four bytes. Original C04 had multiple residues, 17 bytes. Debug xyz/countdown form can recover S in some genuine interface contexts but loses C/peers. Retained C is strict. |
| C-OBJECT | C event 7462: (F(objectVel31595) XOR F(backend plane32269)) & 8 = 8; reversal 6->0. Event 7730 alternatively requires F(pObj31591) & 0x20 = 0 and also closes this body. Complete movement/common interface family closes C but loses peers. S remains strict. |
| C-INTER | C after float.h improves 503->77; none of 18 independent moving-comparator reversals closes it (best 18 bytes). S worsens 11->26. A single offset is not a sufficient diagnosis; preserve full recipes and debug/Mac body evidence for a multi-group discriminator. |
| C-BOX / C-WORLD | float.h restores C SimpleBoxBSPIntersect and S CollideWithWorld in full builds. Corresponding peer copies remain strict. No stronger semantic conclusion follows from the ID shift. |
| C-CLIP | C remains non-strict and worsens 4->424, first mismatch +0x487->+0x19f; this substantial regression is retained explicitly. S remains 608 bytes different. Further header movement is not justified by the gains alone. |
| C-OTHER | AddAndMoveBack, DoPointCollision and StairStepCollide2 remain non-strict; exact first differences and conditional moving-key recipes are preserved below/in row-profiles.json. No unique full-body native comparator profile established. |
| S-POINTS | S causal events 6938/7070 require F(pPoints) & 4 = 4, comparing constants 0x1a6 and 0x1a1. Both C04 IDs fail. Genuine HObjToDObj helper's +4 closes both under 28a, with measured IDs above; it is not retained because peers regress. C sentinels are inlined in si_RecurseAndFindObjectsInCone, whose real caller profile is preserved. |
| I-STAND | C event 927 requires F(pStandingOn32648) & 0x80 = 0; isolated reversal 8->0. Removing the complete existing eight synthetic checks shifts IDs by -24 and closes it, but loses quaternion/Euler peers. Real cached-object forms plus helper are evidenced, but do not close it in 28a. |
| I-MAT | S event 2978 requires F(mat32296) & 0x20 = 0; isolated reversal 2->0. Genuine math include-boundary family closes S but loses Slerp/ConvertToMatrix and Client quaternion peers. |
| I-SLERP | C InterpolateRotation remains two bytes different. Eleven independent reversals fail to close it; no unique native operand requirement established. Preserve full conditional recipes rather than choosing an arbitrary shift. |
| I-SUPER | S UncompressSuperRotation has two independent two-byte residues: reversing event 5371 leaves +0xa5; 5395 leaves +0x7c. The sampled profile constrains only one group, not all four bytes. |
| I-FILE | S GetFileList remains four bytes different; reversing its sole moving comparator worsens 4->126. No isolated native sort requirement established. |
| I-APPLY | Genuine live helper/call forms in 28a close S Apply and C AlignRotation; C Apply remains broad. Different result extents are reported by the whole-image verifier, not hidden by a byte-only comparison. |
| I-OTHER | Remaining position/rotation/frame rows have conditional profiles but no isolated whole-body native requirement. Real helper/API, complete check-set removal and include-boundary families were measured as clusters and rejected when peers lost strict status. |
| D-RELOAD | C causal event 976 requires F(this36889) & 0x100 = 0x100, constants 0x12e/0x52. Isolated reversal closes all six bytes. Sampled positive shifts 231..486 (or negative -281..-26) satisfy this recipe conditionally; no genuine local include/declaration evidence justifies that count change. Sound clientmgr include-order test does not close it. Complete private buffer header plus ancestry platform include group (31) changes this to 36890 and still leaves six bytes; no gain. CSoundBuffer vtable 0x800b0 remains unverified solely at Reload, as in C04. |
| D-STREAM | Streaming Init/Reload remain broad mismatches (522/520 bytes). Profiles are retained; no single native comparator or source-order repair established. |
| CI-FIT | C04's ci_FitPolyGrid gain retained; removing duplicate platform prototypes is strict-neutral. |
| CI-OTHER | ci_SetListener: seven independent reversals fail to close 396 bytes; Mac's six GetSoundMgr/GetLastListenerPosition calls agree with current source, while FP preload structure differs. Genuine quaternion-reference APIs/calls do not close it. Camera/container/message/light rows remain broad; IDs/recipes/first differences preserved without a claimed exact requirement. |
| S-OTHER | Cone/sphere, filename/tilt/model-transform/message/container/light rows remain non-strict. Direct sentinel expressions, identity-cast cleanup and helper/interface contexts were measured; no whole-TU safe recovery. Conditional profiles are evidence for the next discriminator, not native proof. |

No candidate adds declaration padding, measurement statics, unused locals,
forced-object code, pragmas or assembly. The final capture inventory pins
compiler/source/IL/object SHA256 and every natural $S suffix. No natural
SoundBuffer $S exists, so only its real symbol IDs are reported.

## Tested families and falsifiers

`experiments.json` records every hypothesis, prediction, falsifier and measured
outcome; `prepare.py` and `prepare30.py` preserve private candidate generation.
The useful families are not retried after falsification without new sibling
evidence. Linux local allocation supersedes the early Windows-stack-order
assumption; the real HObjToDObj source boundary supersedes count-only shifts.

| families | outcome / falsifier |
|---|---|
| 01/09 Linux Pop-before-Begin | C Pop recovers in one form, but S Save/Pop regress; not safe. |
| 02 debug Save local order | C Save closes but S Save loses; debug stack order alone is insufficient declaration evidence. Superseded by 23's independent Linux evidence. |
| 03/06/07/16 complete Huffman interface | Genuine omitted API hypotheses fail peer preservation. 06's incorrect TracePath return type was corrected to HNode* in 07; no incorrect signature retained. |
| 04/12/24 debug Classify | S can close in interface contexts while C/other peers lose; no selected source change. |
| 05/15 HNode result local and branch spelling | Real local closes both Load bodies and C Save; C Pop loses. Equivalent branch spellings do not resolve that tradeoff. Retained 05 structure. |
| 08/18 complete synthetic-check removal / math boundary | C Standing or S matrix conversion closes, but quaternion/Euler/Slerp peers regress. No subset selected by declaration cost. |
| 10 Sound include order | No Reload closure. |
| 11/11b float.h / common header | Float-only gives measured net strict gains with S Calculate loss; common-header variant adds losses. Retained float-only. |
| 13 duplicate dsys prototypes | Neutral strict facts; retained cleanup under genuine C04 chain. |
| 17 stdio for evidenced ShowBytes | Does not preserve all Huffman peers. |
| 19 direct sentinel expressions / identity casts | No new fully zero target; existing strict peers constrain the forms. |
| 20 real quaternion reference overloads | Does not repair listener/camera; API-only loses SendToServer, calls recover it, overall no gain. |
| 21 complete client common interface | First preparation removed a name occurring only in a comment; corrected 21b compiles with real prototypes retained, but loses SendToServer and target residues remain. |
| 22 genuine movement/common collision interface | S Calculate or C DoObject closes in different variants; other strict peers regress. |
| 23 Linux Save locals/type | Both Save copies strict; no further status change. Retained. |
| 25 debug Encode byte locals | Two byte temporaries are evidenced in debug, but their source-local spelling remains an inference; S stays strict but C Encode loses (174 bytes). Excluded. |
| 26/28/28a real Physics locals/helper | 28 incomplete, 28a full-build gains and losses above; separate patch only. |
| 30 debug plane-first dot | Bodies unchanged in both image diagnostics; hypothesis falsified, no full build warranted. |
| 31 complete private sound header / ancestry platform group | Both compile; this shifts +1, Reload stays6, zero-byte peers retain. Neither variant justifies another full build or shared header change. |

## Return and gate status

The per-row final diagnoses and final all-eight check results are appended
below. The retained checkpoint is 29, not a strict-safe winner. Relative to
canonical it remains -16 Client RVAs / -15,024 bytes and -14 Server RVAs /
-3,071 bytes, including inherited C04 losses. No promotion gate is run: the user
explicitly prohibits `promote.py`, and the measured strict failures already
preclude a strict-safe publication. This is a recorded protection refusal,
not an executed promotion-gate result. No accepted-state row was regenerated.
`candidates/hc-col/col.patch` is the cumulative diff against f08ac162;
`col-after-c04.patch` isolates this lane's changes. The separate 28a patch
applies after either selected cumulative/incremental patch, not instead of it.
The next source discriminator should reconcile the genuinely evidenced
Huffman helper/API placement with both Pop order constraints, and the shared
HObj helper's demonstrated sentinel gain with the eight newly regressed
peers. Reload still needs genuine local dependency evidence for its bit 8
requirement. No numeric filler is proposed as a solution.

Immutable return receipt:
`recon/results/20261018T163203689962Z-hc-col-00e61efea14f.json`.
Its source identities pin the three changed lane sources. `return-result.json`
records the normal context.py writer result; the receipt was never hand-edited.

## Reproduction and artifact map

Full checks ran sequentially, each with an explicit private root:

```text
python scripts/build_engine.py --root D:/Prog/blood2_recon_wt_col
python scripts/build_renderer.py --root D:/Prog/blood2_recon_wt_col
python scripts/build_drivers.py --root D:/Prog/blood2_recon_wt_col
python scripts/header_chain_col.py snapshot UNIQUE_STEP
python scripts/hdrimpact.py candidates/hc-col/00-c04/status.json candidates/hc-col/29-final/status.json
python scripts/hdrimpact.py D:/Prog/blood2_recon_wt_chain/candidates/hc-base/00-baseline/status.json candidates/hc-col/29-final/status.json
python scripts/header_chain_protect.py candidates/hc-col/00-c04/status.json candidates/hc-col/29-final/status.json --out candidates/hc-col/UNIQUE-protection.json
```

Do not rerun a snapshot into an existing directory. Full logs are
`29-final-engine.log`, `27-final-renderer.log` and `27-final-drivers.log`.
`29-vs-c04.json` / `29-vs-canonical.json` are hdrimpact results;
`29-protect-vs-c04.json` / `29-protect-vs-canonical.json` retain normal
ledgercheck failures, status protections and vtable diagnostics.
`final-evidence-checks.json` proves current source hashes equal the final
snapshot, the independent engine repeats equal, the dot variant emits
identical function bytes, and the 28a sentinel captures reproduce its full
build's complete object function bodies in both images.

All ignored lane evidence remains under `candidates/hc-col/`: 97 captures
are indexed in `capture-index.json`, 61 non-strict/changed/requested rows and
two inline caller contexts in `row-profiles.json`. Causal trial JSON retains
both the exact recipe and choice-target prediction, even where no isolated
closure exists. `report.py` regenerates tables and inventories offline;
`finish.py` checks evidence consistency and records family outcomes.
The private source snapshots preserve the whole engine context for resumption.
The cumulative patch includes inherited C04 header changes; this lane's
incremental patch changes no manager/base-chain header, manifest or state TSV.

<!-- hc-col generated measurements -->

## Final full-build comparisons

The final engine rebuild (29) is completely identical as status JSON to 27 and 14.
The retained source therefore has independent full-build reproduction, without
promotion or accepted-state publication.

| image | strict row gains / losses vs f08ac162 | distinct RVA gains / losses vs f08ac162 | strict row gains / losses vs C04 | distinct RVA gains / losses vs C04 |
|---|---:|---:|---:|---:|
| Server.dll | +4 / -19 | +3 / -17 | +2 / -1 | +2 / -1 |
| Client.exe | +11 / -34 | +11 / -27 | +4 / -1 | +4 / -1 |

## TU strict-row diagnoses

| image / object | canonical | C04 | final |
|---|---:|---:|---:|
| Server.dll / collision.obj | 29 | 28 | 28 |
| Server.dll / Huffman.obj | 22 | 22 | 23 |
| Server.dll / impl_common.obj | 72 | 71 | 71 |
| Server.dll / serverde_impl.obj | 219 | 217 | 217 |
| Client.exe / collision.obj | 28 | 24 | 26 |
| Client.exe / Huffman.obj | 16 | 16 | 17 |
| Client.exe / impl_common.obj | 52 | 55 | 55 |
| Client.exe / serverde_impl.obj | 202 | 202 | 202 |
| Client.exe / SoundBuffer.obj | 14 | 13 | 13 |
| Client.exe / clientde_impl.obj | 210 | 211 | 211 |

## Per-row facts

C = Client.exe; S = Server.dll. E = EXACT_MATCH, F = FUNCTION_MATCH_STRICT,
U = UNPROVEN. Only E/F count. Sizes are emitted extents, including the
verifier’s normal alignment extent. Byte differences are relocation-masked
diagnostics; the status column is the full unmodified verifier result.
Exact decorated identities and complete conditional key profiles are in
`row-profiles.json`; full statuses, bindings and vtables are in the snapshots.

| image / TU / function | native RVA | extent canonical / C04 / final | status canonical / C04 / final | differing bytes C04 -> final | first difference C04 -> final | diagnosis |
|---|---|---:|---|---:|---|---|
| C / Huffman / `HNode::Load` | 0x274f0 | 176 / 176 / 192 | U / U / E | 139 -> 0 | 0x6 -> - | H-LOAD |
| C / Huffman / `PopSmallest` | 0x27bf0 | 272 / 272 / 272 | U / E / U | 0 -> 1 | - -> 0x21 | H-POP |
| C / Huffman / `HuffmanBuilder::Save` | 0x27ab0 | 320 / 320 / 320 | E / U / E | 2 -> 0 | 0xc9 -> - | H-SAVE |
| C / SoundBuffer / `CStreamingSoundBuffer::Init` | 0x5e170 | 672 / 672 / 672 | U / U / U | 522 -> 522 | 0xf -> 0xf | D-STREAM |
| C / SoundBuffer / `CSoundBuffer::Reload` | 0x5dcb0 | 624 / 624 / 624 | E / U / U | 6 -> 6 | 0x166 -> 0x166 | D-RELOAD |
| C / SoundBuffer / `CStreamingSoundBuffer::Reload` | 0x5e4c0 | 688 / 688 / 688 | U / U / U | 520 -> 520 | 0x2 -> 0x2 | D-STREAM |
| C / clientde_impl / `LTClientDE::StartHMessageWrite` | 0x6570 | 208 / 208 / 208 | U / U / U | 174 -> 174 | 0x8 -> 0x8 | CI-OTHER |
| C / clientde_impl / `_RecurseAndFindContainers` | 0xab90 | 576 / 576 / 576 | U / U / U | 385 -> 385 | 0x19 -> 0x19 | CI-OTHER |
| C / clientde_impl / `ci_FitPolyGrid` | 0xa8e0 | 368 / 368 / 368 | U / E / E | 0 -> 0 | - -> - | CI-FIT |
| C / clientde_impl / `ci_Get3DCameraPt` | 0x9ba0 | 1008 / 1008 / 1008 | U / U / U | 373 -> 465 | 0x6 -> 0x6 | CI-OTHER |
| C / clientde_impl / `ci_SetListener` | 0x86f0 | 560 / 560 / 560 | U / U / U | 396 -> 396 | 0x17 -> 0x17 | CI-OTHER |
| C / clientde_impl / `w_DoLightLookup` | 0x5650 | 1120 / 1120 / 1120 | U / U / U | 1018 -> 1011 | 0x0 -> 0x0 | CI-OTHER |
| C / collision / `ClipBoxIntoTree2` | 0x13c00 | 2304 / 2304 / 2304 | U / U / U | 4 -> 424 | 0x487 -> 0x19f | C-CLIP |
| C / collision / `DoInterObjectCollisionResponse` | 0x14cb0 | 640 / 640 / 640 | E / U / U | 503 -> 77 | 0x23 -> 0x20 | C-INTER |
| C / collision / `DoObjectCollisionResponse` | 0x14af0 | 448 / 448 / 448 | E / U / U | 6 -> 6 | 0x6f -> 0x6f | C-OBJECT |
| C / collision / `DoPointCollision` | 0x130c0 | 512 / 512 / 512 | U / U / U | 212 -> 217 | 0x4d -> 0x4d | C-OTHER |
| C / collision / `FitIntoPushawayPlanes` | 0x14500 | 640 / 640 / 640 | E / U / E | 5 -> 0 | 0x19c -> - | C-FIT |
| C / collision / `ReallyClassifyPointsGeneric` | 0x12440 | 176 / 176 / 176 | E / E / E | 0 -> 0 | - -> - | C-CLASS |
| C / collision / `SimpleBoxBSPIntersect` | 0x13000 | 192 / 192 / 192 | E / U / E | 4 -> 0 | 0x35 -> - | C-BOX |
| C / collision / `StairStepCollide2` | 0x14780 | 880 / 880 / 880 | U / U / U | 13 -> 9 | 0x90 -> 0x83 | C-OTHER |
| C / impl_common / `_CMatrix<float>::Apply` | 0x2c380 | 720 / 720 / 720 | U / U / U | 716 -> 716 | 0x0 -> 0x0 | I-APPLY |
| C / impl_common / `PhysicsLT::GetStandingOn` | 0x28390 | 320 / 320 / 320 | E / U / U | 8 -> 8 | 0xd3 -> 0xd3 | I-STAND |
| C / impl_common / `ic_AlignRotation` | 0x2ba60 | 624 / 624 / 624 | U / U / U | 308 -> 308 | 0x2 -> 0x2 | I-OTHER |
| C / impl_common / `ic_EncodeCompressWorldPosition` | 0x2a400 | 128 / 128 / 128 | U / U / U | 84 -> 84 | 0x1 -> 0x1 | I-OTHER |
| C / impl_common / `ic_InterpolateRotation` | 0x29150 | 320 / 320 / 320 | E / U / U | 2 -> 2 | 0x1e -> 0x1e | I-SLERP |
| C / impl_common / `ic_ReadCompressRotation` | 0x2af60 | 736 / 736 / 736 | U / U / U | 553 -> 553 | 0xb -> 0xb | I-OTHER |
| C / impl_common / `ic_ReadCompressWorldPosition` | 0x2a6c0 | 512 / 512 / 512 | U / U / U | 102 -> 102 | 0x17e -> 0x17e | I-OTHER |
| C / impl_common / `ic_SetupEuler` | 0x29290 | 736 / 720 / 720 | U / U / U | 271 -> 271 | 0x166 -> 0x166 | I-OTHER |
| C / impl_common / `ic_SetupModelNodeTransform` | 0x28a40 | 1024 / 1024 / 1024 | U / U / U | 190 -> 190 | 0x28f -> 0x28f | I-OTHER |
| C / impl_common / `ic_SetupRotationFromMatrix` | 0x28fe0 | 368 / 368 / 368 | U / U / U | 279 -> 279 | 0x6 -> 0x6 | I-OTHER |
| C / impl_common / `ic_UncompressRotation` | 0x2b1e0 | 1648 / 1648 / 1648 | E / U / U | 332 -> 332 | 0x36 -> 0x36 | I-OTHER |
| C / serverde_impl / `LTServerDE::StartHMessageWrite` | 0x4f2e0 | 208 / 208 / 208 | U / U / U | 175 -> 175 | 0x8 -> 0x8 | S-OTHER |
| C / serverde_impl / `_RecurseAndFindContainers` | 0x54eb0 | 576 / 576 / 576 | U / U / U | 385 -> 385 | 0x19 -> 0x19 | S-OTHER |
| C / serverde_impl / `si_GetAttachedModelNodeTransform` | 0x52950 | 2656 / 2640 / 2640 | U / U / U | 1392 -> 1392 | 0x1e6 -> 0x1e6 | S-OTHER |
| C / serverde_impl / `si_RecurseAndFindObjectsInCone` | 0x50db0 | 752 / 752 / 752 | U / U / U | 269 -> 269 | 0x13 -> 0x13 | S-OTHER |
| C / serverde_impl / `si_RecurseAndFindObjectsInSphere` | 0x507c0 | 416 / 416 / 416 | U / U / U | 288 -> 288 | 0x26 -> 0x26 | S-OTHER |
| C / serverde_impl / `si_SetObjectFilenames` | 0x54a60 | 1104 / 1104 / 1104 | U / U / U | 657 -> 657 | 0x2 -> 0x2 | S-OTHER |
| C / serverde_impl / `si_TiltToPlane` | 0x54080 | 480 / 480 / 480 | U / U / U | 296 -> 296 | 0x2 -> 0x2 | S-OTHER |
| S / Huffman / `HNode::Load` | 0xe3b5 | 133 / 133 / 135 | U / U / E | 30 -> 0 | 0x25 -> - | H-LOAD |
| S / Huffman / `HuffmanBuilder::Save` | 0xe715 | 228 / 228 / 228 | E / E / E | 0 -> 0 | - -> - | H-SAVE |
| S / collision / `AddAndMoveBack` | 0x36bb | 245 / 245 / 245 | U / U / U | 2 -> 2 | 0x4c -> 0x4c | C-OTHER |
| S / collision / `CalculateCollisionResponse` | 0x3b55 | 196 / 196 / 196 | E / E / U | 0 -> 4 | - -> 0xe | C-CALC |
| S / collision / `ClipBoxIntoTree2` | 0x2ee8 | 1159 / 1159 / 1159 | U / U / U | 608 -> 608 | 0x132 -> 0x132 | C-CLIP |
| S / collision / `CollideWithWorld` | 0x294f | 966 / 966 / 966 | E / U / E | 4 -> 0 | 0x1c3 -> - | C-WORLD |
| S / collision / `DoInterObjectCollisionResponse` | 0x3c19 | 463 / 463 / 463 | U / U / U | 11 -> 26 | 0x24 -> 0x24 | C-INTER |
| S / collision / `DoObjectCollisionResponse` | 0x3a7c | 217 / 217 / 217 | E / E / E | 0 -> 0 | - -> - | C-OBJECT |
| S / collision / `DoPointCollision` | 0x279a | 433 / 433 / 433 | U / U / U | 79 -> 95 | 0x49 -> 0x49 | C-OTHER |
| S / collision / `FitIntoPushawayPlanes` | 0x3503 | 440 / 440 / 440 | U / E / E | 0 -> 0 | - -> - | C-FIT |
| S / collision / `ReallyClassifyPointsGeneric` | 0x1d5c | 129 / 129 / 129 | E / U / U | 17 -> 4 | 0x1d -> 0x1e | C-CLASS |
| S / collision / `StairStepCollide2` | 0x37b0 | 716 / 716 / 716 | U / U / U | 35 -> 36 | 0x78 -> 0x70 | C-OTHER |
| S / impl_common / `_CMatrix<float>::Apply` | 0x10edb | 530 / 530 / 530 | U / U / U | 35 -> 35 | 0x9 -> 0x9 | I-APPLY |
| S / impl_common / `ic_GetFileList` | 0x108d9 | 312 / 312 / 312 | U / U / U | 4 -> 4 | 0x8a -> 0x8a | I-FILE |
| S / impl_common / `ic_ReadCompressWorldPosition` | 0xfea7 | 148 / 148 / 148 | U / U / U | 76 -> 76 | 0x46 -> 0x46 | I-OTHER |
| S / impl_common / `ic_UncompressSuperRotation` | 0x10095 | 194 / 194 / 194 | U / U / U | 4 -> 4 | 0x7c -> 0x7c | I-SUPER |
| S / impl_common / `quat_ConvertFromMatrix` | 0xf670 | 312 / 312 / 312 | E / U / U | 2 -> 2 | 0xb -> 0xb | I-MAT |
| S / serverde_impl / `si_AnyPointsOnBackside` | 0x2379f | 73 / 73 / 73 | E / U / U | 4 -> 4 | 0x16 -> 0x16 | S-POINTS |
| S / serverde_impl / `si_AnyPointsOnFrontside` | 0x23756 | 73 / 73 / 73 | E / U / U | 4 -> 4 | 0x16 -> 0x16 | S-POINTS |
| S / serverde_impl / `si_GetAttachedModelNodeTransform` | 0x249e6 | 645 / 645 / 645 | U / U / U | 12 -> 12 | 0xe3 -> 0xe3 | S-OTHER |
| S / serverde_impl / `si_RecurseAndFindObjectsInCone` | 0x23581 | 469 / 469 / 469 | U / U / U | 37 -> 37 | 0xc2 -> 0xc2 | S-OTHER |
| S / serverde_impl / `si_TiltToPlane` | 0x25322 | 387 / 387 / 387 | U / U / U | 22 -> 22 | 0xf -> 0xf | S-OTHER |
| S / serverde_impl / `w_DoLightLookup` | 0x2121d | 775 / 775 / 775 | U / U / U | 708 -> 708 | 0x3 -> 0x3 | S-OTHER |

## Other six images

All six were freshly built with explicit --root. Every prior strict class,
RVA and extent, NOT_LINKED/IGNORED row and fully verified vtable is retained.
The complete per-function result dictionaries, bindings, vtables and conflict
sets equal the pinned hc-base baseline controls after only the existing
manifest-declared Intel generated-name mapping and result-list serialization
order. Four modules newly include derived `coverage` summaries; those are
reported metadata differences and are not used for strict counts here.

| image | strict rows | distinct strict RVAs | strict bytes | existing conflicts |
|---|---:|---:|---:|---:|
| d3d.ren | 350 | 281 | 169712 | 0 |
| soft.ren | 154 | 148 | 29504 | 4 |
| d3d.ren@sdk24.2a | 247 | 229 | 74192 | 0 |
| soft.ren@sdk24.2a | 139 | 135 | 25952 | 2 |
| softsnd.dll | 182 | 176 | 21254 | 0 |
| ima.dll | 90 | 80 | 6895 | 0 |

The software-renderer conflict sets (4 retail / 2 SDK) are exactly unchanged.
The driver build required 44 byte-identical historical dependency headers
materialized under this worktree’s build directory; paths and hashes are in
`driver-dependencies.json`. No installed toolchain or oracle file changed.
The per-image full protection and metadata comparisons are preserved in
`27-other-images-full-protections.json` and `27-other-images-full-differences.json`.
