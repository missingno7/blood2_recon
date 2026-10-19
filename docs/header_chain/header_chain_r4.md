# Recovery lane hc-r4: engine interfaces

OURS: analysis and source-placement interpretations. Experimental results only; accepted state was not published. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count.

Partial recovery: two of the ten canonical strict rows lost by these TUs are restored. Every starting strict row and every listed gain is retained, and ci_FitPolyGrid is newly strict. Eight canonical losses remain. The retained source changes are two genuine includes; impl_common.cpp is unchanged.

The starting revision is 3518dacd (the owner-supplied combined state merged with canonical da58e338). The requested canonical comparison uses the supplied hc-comb/canonical statuses in D:/Prog/blood2_recon_wt_comb, originally measured at f08ac162. The copied reference status and its SHA-256 are pinned in header_chain_r4_data.json. No other worktree was written.

## Retained source and protection

* clientde_impl.cpp includes impl_common.h, as the AVP2 descendant does. This makes ci_FitPolyGrid strict; the StartHMessageWrite and array-destruction gains remain strict.
* serverde_impl.cpp includes stringmgr.h, as the AVP2 descendant does and its string calls require. The include follows the existing math declarations. Its measured +34 FE cost restores both point-side sentinels while preserving the standalone math copies. The earlier include-order control recovered the sentinels but changed ignored math-copy extents/locators; it is rejected in favor of this order.
* Whole-image verification reports zero starting strict failures, zero verified-vtable changes, zero conflict-set changes, and zero NOT_LINKED/IGNORED status, locator or extent changes. Every retained strict row keeps its RVA and extent. The other six full image statuses equal the starting statuses under only the verifier's existing unique generated-symbol identity.
* Full builds use explicit --root, run one at a time, and leave accepted ledgers/state untouched. No promotion, commit, push, reset, checkout, verifier change, oracle patch or compiler-file change was performed.

## All eight images

Cells are strict rows / distinct strict RVAs / distinct strict bytes.

| Image | supplied canonical | start | retained final |
|---|---:|---:|---:|
| Server.dll | 1650 / 1485 / 176554 | 1632 / 1467 / 171735 | 1634 / 1469 / 171881 |
| Client.exe | 2239 / 2089 / 333034 | 2215 / 2069 / 317898 | 2216 / 2070 / 318266 |
| d3d.ren | 350 / 281 / 169712 | 352 / 282 / 179168 | 352 / 282 / 179168 |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 |

The starting d3d.ren already has 352 strict rows versus 350 in the supplied canonical snapshot. That preexisting difference is not a lane gain; renderer and driver statuses are unchanged from start.

Full raw hdrimpact and protection comparisons are in candidates/hc-r4/final/impact-{canonical,start}.{json,txt} and protection-{canonical,start}.json. The source, engine objects, distances and all-eight statuses are snapshotted there.

## Assigned TU facts

| Image / TU | canonical rows / RVAs | start | final |
|---|---:|---:|---:|
| Client.exe / clientde_impl.obj | 210 / 209 | 211 / 210 | 212 / 211 |
| Client.exe / impl_common.obj | 52 / 52 | 54 / 54 | 54 / 54 |
| Server.dll / impl_common.obj | 72 / 72 | 71 / 71 | 71 / 71 |
| Client.exe / serverde_impl.obj | 202 / 201 | 203 / 202 | 203 / 202 |
| Server.dll / serverde_impl.obj | 219 / 218 | 219 / 218 | 221 / 220 |

## Per-row canonical changes and retained result

Extents are emitted bytes. The final column is first unmasked native difference / differing bytes, start to final; it is diagnostic, not weaker proof. Exact decorated symbols and all original facts are retained in the data supplement.

| Image / TU / function | native RVA | canonical status / extent | start | final | first difference / bytes: start → final |
|---|---:|---|---|---|---|
| Client.exe / clientde_impl.obj / `LTClientDE::SendToServer` | 0x60e0 | EXACT_MATCH / 464 | UNPROVEN / 464 | UNPROVEN / 464 | 0x79 / 3 → 0x79 / 3 |
| Client.exe / clientde_impl.obj / `LTClientDE::StartHMessageWrite` | 0x6570 | UNPROVEN / 208 | EXACT_MATCH / 144 | EXACT_MATCH / 144 | none / 0 → none / 0 |
| Client.exe / clientde_impl.obj / `CMoArray<DBYTE>::_DeleteAndDestroyArray` | 0xb000 | absent | EXACT_MATCH / 32 | EXACT_MATCH / 32 | none / 0 → none / 0 |
| Client.exe / clientde_impl.obj / `ci_FitPolyGrid` | 0xa8e0 | UNPROVEN / 368 | UNPROVEN / 368 | EXACT_MATCH / 368 | 0x6 / 237 → none / 0 |
| Client.exe / impl_common.obj / `PhysicsLT::GetStandingOn` | 0x28390 | EXACT_MATCH / 320 | UNPROVEN / 320 | UNPROVEN / 320 | 0xd3 / 8 → 0xd3 / 8 |
| Client.exe / impl_common.obj / `ic_EncodeCompressRotation` | 0x2a8c0 | UNPROVEN / 848 | EXACT_MATCH / 848 | EXACT_MATCH / 848 | none / 0 → none / 0 |
| Client.exe / impl_common.obj / `ic_EulerRotateX` | 0x29ad0 | UNPROVEN / 208 | EXACT_MATCH / 208 | EXACT_MATCH / 208 | none / 0 → none / 0 |
| Client.exe / impl_common.obj / `ic_EulerRotateY` | 0x29ba0 | UNPROVEN / 240 | EXACT_MATCH / 224 | EXACT_MATCH / 224 | none / 0 → none / 0 |
| Client.exe / impl_common.obj / `ic_EulerRotateZ` | 0x29c80 | UNPROVEN / 224 | EXACT_MATCH / 224 | EXACT_MATCH / 224 | none / 0 → none / 0 |
| Client.exe / impl_common.obj / `ic_GetPerpendicularVector` | 0x28540 | UNPROVEN / 608 | EXACT_MATCH / 624 | EXACT_MATCH / 624 | none / 0 → none / 0 |
| Client.exe / impl_common.obj / `ic_InterpolateRotation` | 0x29150 | EXACT_MATCH / 320 | UNPROVEN / 320 | UNPROVEN / 320 | 0xe / 265 → 0xe / 265 |
| Client.exe / impl_common.obj / `ic_UncompressRotation` | 0x2b1e0 | EXACT_MATCH / 1648 | UNPROVEN / 1632 | UNPROVEN / 1632 | 0x36 / 335 → 0x36 / 335 |
| Client.exe / serverde_impl.obj / `LTServerDE::SendToClient` | 0x4f4f0 | EXACT_MATCH / 464 | UNPROVEN / 464 | UNPROVEN / 464 | 0x72 / 3 → 0x72 / 3 |
| Client.exe / serverde_impl.obj / `LTServerDE::StartHMessageWrite` | 0x4f2e0 | UNPROVEN / 208 | EXACT_MATCH / 144 | EXACT_MATCH / 144 | none / 0 → none / 0 |
| Client.exe / serverde_impl.obj / `CMoArray<DBYTE>::_DeleteAndDestroyArray` | 0xb000 | absent | EXACT_MATCH / 32 | EXACT_MATCH / 32 | none / 0 → none / 0 |
| Server.dll / impl_common.obj / `PhysicsLT::GetStandingOn` | 0xee88 | EXACT_MATCH / 271 | UNPROVEN / 271 | UNPROVEN / 271 | 0xbd / 8 → 0xbd / 8 |
| Server.dll / impl_common.obj / `ic_GetFileList` | 0x108d9 | UNPROVEN / 312 | EXACT_MATCH / 312 | EXACT_MATCH / 312 | none / 0 → none / 0 |
| Server.dll / impl_common.obj / `ic_GetPerpendicularVector` | 0xefec | EXACT_MATCH / 475 | UNPROVEN / 475 | UNPROVEN / 475 | 0x3e / 4 → 0x3e / 4 |
| Server.dll / impl_common.obj / `ic_UncompressSuperRotation` | 0x10095 | UNPROVEN / 194 | EXACT_MATCH / 194 | EXACT_MATCH / 194 | none / 0 → none / 0 |
| Server.dll / impl_common.obj / `quat_Slerp` | 0xf939 | EXACT_MATCH / 254 | UNPROVEN / 250 | UNPROVEN / 250 | 0xcf / 40 → 0xcf / 40 |
| Server.dll / serverde_impl.obj / `si_AnyPointsOnBackside` | 0x2379f | EXACT_MATCH / 73 | UNPROVEN / 73 | EXACT_MATCH / 73 | 0x16 / 6 → none / 0 |
| Server.dll / serverde_impl.obj / `si_AnyPointsOnFrontside` | 0x23756 | EXACT_MATCH / 73 | UNPROVEN / 73 | EXACT_MATCH / 73 | 0x16 / 6 → none / 0 |
| Server.dll / serverde_impl.obj / `si_GetAttachedModelNodeTransform` | 0x249e6 | UNPROVEN / 645 | EXACT_MATCH / 645 | EXACT_MATCH / 645 | none / 0 → none / 0 |
| Server.dll / serverde_impl.obj / `si_TiltToPlane` | 0x25322 | UNPROVEN / 387 | EXACT_MATCH / 387 | EXACT_MATCH / 387 | none / 0 → none / 0 |

## Remaining exact relations

F(id) = (id XOR (id >> 16)) & 0xffff; the expression sort is unsigned descending. Relations below are the coherent native requirements proved in the combined ledger. They are requirements, not source-count prescriptions. impl_common is unchanged, so its captured IDs and relations remain current.

* Client.exe / clientde_impl.obj / `LTClientDE::SendToServer`: event3643 A<B; A=0x0 XOR 41356/BE/<anonymous>; B=0x122 XOR 41297/BE/<anonymous>; both K=175,176,177,178,179,180,181,182,183,184,185,186,...; front_end K=none; back_end K=175,176,177,178,179,180,181,182,183,184,185,186,...; event3659 A<B; A=0x0 XOR 41266/BE/<anonymous>; B=0x122 XOR 41297/BE/<anonymous>; both K=175,176,177,178,179,180,181,182,183,184,185,186,...; front_end K=none; back_end K=175,176,177,178,179,180,181,182,183,184,185,186,....
* Client.exe / impl_common.obj / `PhysicsLT::GetStandingOn`: event929 A<B; A=0x17d XOR 32704/FE/_pStandingOn; B=0x1fd XOR 32704/FE/_pStandingOn; both K=64,65,66,67,68,69,70,71,72,73,74,75,...; front_end K=64,65,66,67,68,69,70,71,72,73,74,75,...; back_end K=none.
* Client.exe / impl_common.obj / `ic_InterpolateRotation`: event4411 A<B; A=0x149 XOR 32871/FE/_pRot1; B=0x149 XOR 32872/FE/_pRot2; both K=2,4,6,8,10,12,14,18,20,22,24,26,...; front_end K=2,4,6,8,10,12,14,18,20,22,24,26,...; back_end K=none; event4414 A<B; A=0x14d XOR 32871/FE/_pRot1; B=0x14d XOR 32872/FE/_pRot2; both K=2,6,8,10,14,18,22,24,26,30,34,38,...; front_end K=2,6,8,10,14,18,22,24,26,30,34,38,...; back_end K=none; event4417 A<B; A=0x122 XOR 32872/FE/_pRot2; B=0x122 XOR 32871/FE/_pRot1; both K=2,6,10,14,18,22,26,30,34,38,42,46,...; front_end K=2,6,10,14,18,22,26,30,34,38,42,46,...; back_end K=none.
* Client.exe / impl_common.obj / `ic_UncompressRotation`: event13205 A<B; A=0x3e5 XOR 33086/FE/_mat, 34772/BE/<anonymous>; B=0x3e1 XOR 33086/FE/_mat, 34771/BE/<anonymous>; both K=2,3,6,7,10,11,12,14,15,18,19,22,...; front_end K=2,3,6,7,10,11,14,15,18,19,22,23,...; back_end K=4,5,6,7,13,14,15,20,21,22,23,28,...; event13258 A<B; A=0x3fa XOR 33086/FE/_mat, 34771/BE/<anonymous>; B=0x3e5 XOR 33086/FE/_mat, 34773/BE/<anonymous>; both K=2,3,4,5,6,7,8,9,10,18,19,20,...; front_end K=2,3,4,5,6,7,8,9,10,11,12,13,...; back_end K=11,12,13,14,15,16,17,18,19,20,21,22,....
* Client.exe / serverde_impl.obj / `LTServerDE::SendToClient`: event3687 A<B; A=0x122 XOR 39612/BE/<anonymous>; B=0x0 XOR 39672/BE/<anonymous>; both K=68,69,70,71,72,73,74,75,76,77,78,79,...; front_end K=none; back_end K=68,69,70,71,72,73,74,75,76,77,78,79,...; event3703 A<B; A=0x122 XOR 39612/BE/<anonymous>; B=0x0 XOR 39581/BE/<anonymous>; both K=68,69,70,71,72,73,74,75,76,77,78,79,...; front_end K=none; back_end K=68,69,70,71,72,73,74,75,76,77,78,79,....
* Server.dll / impl_common.obj / `PhysicsLT::GetStandingOn`: event1020 A<B; A=0x17d XOR 32695/FE/_pStandingOn; B=0x1fd XOR 32695/FE/_pStandingOn; both K=73,74,75,76,77,78,79,80,81,82,83,84,...; front_end K=73,74,75,76,77,78,79,80,81,82,83,84,...; back_end K=none.
* Server.dll / impl_common.obj / `ic_GetPerpendicularVector`: event1659 A<B; A=0x122 XOR 32716/FE/_pPerp; B=0x122 XOR 32714/FE/_pVec; both K=2,3,6,7,10,11,14,15,18,19,20,21,...; front_end K=2,3,6,7,10,11,14,15,18,19,20,21,...; back_end K=none.
* Server.dll / impl_common.obj / `quat_Slerp`: event3971 A<B; A=0x145 XOR 32419/FE/_rot1q, 32424/FE/_scalerot1, 32425/FE/<anonymous>; B=0x145 XOR 32414/FE/_pQ1, 32423/FE/_scalerot0, 32425/FE/<anonymous>; both K=2,7,8,10,18,23,26,29,30,31,32,33,...; front_end K=2,7,8,10,18,23,26,29,30,31,32,33,...; back_end K=none.

The client include changes the SendToServer backend leaves from (41356, 41297, 41266) to (41501, 41441, 41410). Its current native conjunction is F(41501) < (0x122 XOR F(41441)) and F(41410) < (0x122 XOR F(41441)). A further uniform BE cost of 31 is the first sampled joint solution, conditional on fixed topology/internal LR IDs. The coherent header proposal realizes it with genuine API/helper declarations, and its caller is independently EXACT_MATCH, but the all-eight proposal is regressive.
For SendToClient, the final backend leaves are (39646, 39706, 39615). Its current exact conjunction is (0x122 XOR F(39646)) < F(39706) and (0x122 XOR F(39646)) < F(39615); the first joint sampled BE cost is 34. Fresh keys are candidates/hc-r4/keys-server-final-send.json. Its three-byte residue and 464-byte extent remain unresolved.
Both packet captures reproduce the final complete-build function bytes exactly; body hashes are in candidates/hc-r4/capture-final-correspondence.json. These diagnostics never supplied build objects or accepted proof.
The combined impl_common requirements have no uniform sampled FE/BE/both solution for the Client. The Server's listed conjunction permits FE costs 90 or 154 in the 0..512 sample, but unchanged strict peers must also be protected. No declaration padding or ID-window selector was selected.

## Tested families and falsifiers

| Genuine family / discriminator | Prediction and falsifier | Result |
|---|---|---|
| Sentinel direct comparisons, debug 0x522fa/0x5235c | Remove the debug-absent dot local; reject if either whole residue remains or a peer is lost. | Front remains six differing bytes; backside reduces to four. No strict recovery; not retained. |
| Ancestral string-manager include; early vs after math | The real +34 declaration cost must satisfy both sentinels and preserve all protected facts. | After-math order: +2 Server rows, no strict or protected-fact loss in either image; retained. Early order changes ignored-copy extents/locators and is rejected. |
| Client shared-interface include | A real missing dependency may restore the packet order; strict peer loss rejects the candidate. | +ci_FitPolyGrid, no loss; retained. SendToServer remains three bytes different. |
| Debug GetStandingOn alias and vector-store forms; isolated ablations | Match the debug statement forms; any protected peer loss rejects a winner claim. | Local pObj alone and VEC_SET alone move different peers. The combined body recovers Client UncompressRotation but loses Euler X/Y; rejected. |
| Debug perpendicular-reference VEC_SET | Use debug stores instead of an Init call; require full peer preservation. | Client model-node transform becomes strict but Euler X is lost; Server loses file-list/super-rotation gains. Rejected. |
| Ancestor include order and math declarations at the include block | Natural whole-header placement should preserve both images. | Some orders recover Server Slerp or Client quaternion conversion but lose protected peers. Rejected. |
| Whole LT1 matrix template bodies beside their declarations | Move genuine code as a whole, without added declarations; require a safe TU conjunction. | FE cost +7 before perpendicular-vector parameters. Client model-node transform becomes strict; Server loses GetFileList and UncompressSuperRotation. Moving the whole class/body cluster also loses Server quaternion conversion. Rejected. |
| Mac AnimTracker GetCurAnim/GetPrevAnim call family | Restore the two real accessors across both transform callers; reject changed native topology or strict peer losses. | FE cost +6 before perpendicular-vector parameters. Recovers several individual rows but loses protected peers; rejected. Pointer bodies are Blood-II-derived; the later Mac uses anim indices. |
| Shared-interface debug aliases and full HObjToDObj call family | Use all five evidenced converter callers and actual debug alias locals; reject any peer loss. | FE cost +12 before perpendicular-vector parameters. Does not close the conjunction; rejected. Helper name/body/header are independently observed in both siblings. |
| Eng_SPhysicsLT debug aliases and constructor order | Use four real aliases and the observed vector-before-MoveState constructor order; require packet recovery and peer preservation. | Packet residue remains three bytes; sentinels and attached-node gain are lost in the string-manager context. Rejected. |
| Mac ResetRead family | Replace both direct position resets with the observed accessor; require packet recovery. | Neutral strict facts, packet residue unchanged; not selected as a repair. |
| Existing inline factory definition placement | Move the real body outside the class while retaining static signature and inline status; reject unchanged target order or peer losses. | No packet recovery. Server loses frontside/attached-node rows; client is neutral. Exact LT1 placement remains uncertain. |
| Shared API/HObjToDObj/class ownership proposals | Compile every image; any protected regression rejects integration. | See measured all-eight proposal table below; none is retained. |
| Primary header ancestry search | An intact LT1 matrix/orientation header would justify a new family. | 11,828 source/header files in eight relevant primary/sibling roots produced no _COrientationA / class _CMatrix / HObjToDObj hit. No filler substitute was introduced. |

Small algebraic combinations of the independently measured FE costs are not presumed valid: template placement, alias calls and accessors also change clone history and other previously strict recipes. A falsified family was not retried as a count/filler sweep. Raw candidate sources, per-image try results, complete-module controls and captured keys remain in candidates/hc-r4/.

## Shared-header proposals: rejected for integration

No shared header is changed in the retained worktree. header.patch is the **regressive, unretained** coherent impl_common.h proposal for coordinator reconciliation; it must not be applied as an accepted repair. It restores the client SendToServer row through actual API declarations plus HObjToDObj, not a numeric filler. Its original-header identity is proved by the Jan-1999 ASSERT at debug 0x28680 naming C:\proj\DE\Shared\impl_common.h:23; the Mac symbol/body independently agrees.
The first minimal HObjToDObj header build failed because client_filemgr lacks the ASSERT dependency. Adding bdefs.h as a real header dependency makes the fixed proposal compile in all eight images. The coherent proposal also removes the stale seed-subset comment. SharedCommonLT ownership was tested separately by replacing all three private class copies with one header declaration; it remains regressive.
Rows below are full all-eight builds. Counts of protection failures are versus the starting state, except where the canonical comparison is explicitly named. The early proposal roots retain their own source snapshots; the final coherent proposal uses the retained TU-local include order.

| Proposal | Server rows / RVAs / bytes | Client rows / RVAs / bytes | starting strict-row failures | starting verified-vtable changes |
|---|---:|---:|---:|---:|
| header-common-all8 | 1630 / 1465 / 169924 | 2218 / 2071 / 321946 | 8 | 0 |
| header-coherent-all8 | 1630 / 1465 / 170392 | 2217 / 2070 / 320394 | 10 | 0 |
| header-coherent-final | 1630 / 1465 / 170392 | 2217 / 2070 / 320394 | 10 | 0 |
| header-shared-all8 | 1631 / 1466 / 170547 | 2212 / 2066 / 317402 | 12 | 1 |
| header-minimal-shared-all8 | 1629 / 1464 / 169773 | 2217 / 2070 / 321914 | 11 | 1 |
| header-hobj-fixed-all8 | 1629 / 1464 / 170747 | 2217 / 2071 / 320650 | 6 | 0 |

The six non-engine strict row/RVA/byte totals are unchanged. Full non-engine status equality under the existing generated-name identity is recorded per proposal in the data supplement, including any non-strict path-sensitive compiler diagnostics. Each raw all-eight status, impact, protection report and source hash set is retained under its proposal label. The complete lost-row lists are in those protection reports; no loss is waived by a same-RVA duplicate or ignored-copy classification.

## Handoff and gate result

Winner: the two include edits in rec.patch, against 3518dacd. Engine totals are Server 1634 strict rows / 1469 RVAs / 171881 bytes and Client 2216 / 2070 / 318266. The retained patch adds three strict rows and 514 distinct strict bytes versus start, with zero starting protection failures. It recovers both shared-count sentinels and retains all 13 listed canonical-relative gains across the assigned objects.
Canonical protection still refuses acceptance: 71 strict-row failures and 14 previously verified-vtable failures remain across the combined tree, including eight row losses in this lane. This is a partial recovery handoff, not a promotable reconstruction. promote.py was prohibited and was never run; the ordinary strict/protection comparator supplied these facts.
TU diagnosis: clientde_impl has its genuine shared include and a new strict polygrid caller, but SendToServer still needs the backend-clone conjunction. serverde_impl has both sentinels restored and all gains protected, while Client SendToClient still needs its two backend relations. impl_common retains its starting facts; its x87/key-sort conjunction and newly affected unchanged peers prevent a safe source candidate from the tested genuine families.
context.py next initially failed on missing local analysis/leverage.json. Assigned TU HOT packets and all three claims succeeded. No receipt, accepted-state or verifier rule was repaired/bypassed. Full experiment summaries and every anchored own-TU first-difference observation, including unchanged residues, are in header_chain_r4_data.json.
