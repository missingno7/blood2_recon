# sol-headers: header-completion assessment on today's VC5 engine

STATUS: done (assessment); integration blocked. **No measured substantive step is zero-loss.**
Winner: none. Search result: none; `safe`: **not established**. No promotion command is valid.
The conditional ONE search was not run: every screened change loses strict rows before that gate.

The branch contributes a useful reconstruction ledger, complete member sets, real header boundaries,
and evidenced accessor/wrapper recipes. It does **not** contain a completed bdefs/dsys chain or the
missing per-image declaration explanation for all 49 Client rows. Importing its old tree would also
discard later canonical corrections. There is no honest ordered list of currently green integration
steps; the ordered queue below records the exact failed gates and the evidence required to reopen them.

## Scope and evidence

Read GOALS, README, WORKFLOW, CODEX_COMMON, vc5_phase_model, STRATEGY's blocked/failed families,
and VC5-CTX-07/08/13/14 plus VC5-INL-03. `context.py next` and the impl_common HOT packet were read.
This is a cross-header assessment, not a claim to publish any TU. No branch checkout, merge, branch
modification, commit, promotion, oracle modification, or canonical source/state edit was made.
Authored files are confined to this lane; existing diagnostic tools produced their normal scratch/cache output.

Branch material was obtained only with `git show origin/header-completion:<path>` and
`git diff compiler-knowledge-base origin/header-completion -- <paths>`.
Saved source snapshots are under [branch/](branch/), the relevant header diff is
[headers.diff](headers.diff), and exact byte identities are in
[inventory-identities.json](inventory-identities.json). Text/order/layout claims remain reconstructed,
with OURS names and uncertain placement distinguished from binary evidence.

The branch ledger actually continues past P2 through L4/L5 and S2/S3/S4; its last documented state is
Client 2063 / Server 1461 **distinct strict RVAs**, not today's ledger-row metric. Its historical P2
20-new-linked-row result and old losses are not a current integration budget. Several named gains
already exist in canonical (ReadInternalPacket, fts_AddFile, LMessageImpl WriteWord/WriteFloat,
Rotate_Init); others remain non-strict there (VisitPVS, TransferNetDriver, packet writer family,
quat_ConvertFromMatrix). No historic row is counted as a new result here.

Evidence tags below follow the branch ledger: B = Blood II; D = Jan-1999 Shogo debug;
L = Shogo Linux symbols/weak copies; M = Shogo Mac traceback names/calls;
J = genuine Jupiter source; A = AVP2 community reconstruction, reference evidence only.
Later-generation names/order are hypotheses unless corroborated by B/period observations.

## What the branch has, and what canonical already has

Paths in this table are relative to recon/engine unless explicitly stated otherwise.

| Header / structure | Contribution missing or guarded in canonical | Evidence and limits |
|---|---|---|
| include/engine_jupiter/bdefs.h | **None: unchanged in Git.** Still the reduced base header; the branch never adds the full memory/platform/StdLith chain. | J ancestry discussed in the separate canonical header-chain ledger. No branch implementation to cherry-pick. |
| include/engine_jupiter/dsys.h | **Branch lacks this file; canonical has the platform redirector.** | Canonical J-derived `_WIN32` redirector is newer reconstruction. Do not delete it to match the branch. |
| include/engine_jupiter/dsys_interface.h | Branch has the older client-only dsi API block; canonical has fuller platform includes, DSYS_INCLUDED, basedefs dependency, shared J-order API declarations and dsi_GetResourceModule. ClientGlob and its client guard already exist in both. | B proves used layouts/call signatures; J Tools supports ClientGlob's condition. The branch's API-level guard is not established as genuine LT1 visibility; J Tools and L server getters argue against blindly restoring it. |
| DE/Shared/impl_common.h | **None: identical Git content.** No newly recovered per-image block. | L signatures/order, released interface slot types, B callers; comments explicitly acknowledge omissions/context hypotheses. |
| include/managers/netmgr_lt1.h | Full shared CNetMgr API/inlines, RateTracker::Update, real LatentPacket and m_Latent instead of per-TU stand-ins; no per-TU member guards. | L weak signatures and definition order; M GetAppGuid/SetMainDriver/SetNetHandler/GetMainDriver/IsConnected; J section structure. B TransferNetDriver budget and ClientShell::Term establish SetMainDriver and **BOOL** IsConnected. Exact declaration order remains a hypothesis. |
| recon/libs/packet/packet.h | Full unguarded CPacket member/wrapper set in L emission order; unguarded LMessageImpl::ReadStringPointer. | L packet inline block; D out-of-line accessors/wrappers; B call/inline-budget signatures. M/D per-TU call forms are needed as well as declarations. **Preserve newer canonical DVector m_Unknown20, CPacket constructor store order, and pointer-returning GetReadPos; branch versions are stale.** |
| include/managers/servermgr_lt1.h | Unguarded LoadWorld/PreUpdateObjects/local-driver API, ctor/dtor and MotionInfo constructor; removes CTUContextPad; delegates type groups to real header files. | B used APIs/layouts; L server symbols refute the branch S1b attempt to make local-driver API client-only; M constructor/accessor forms; J/A organization. Removing artificial context does not itself prove the missing original context. |
| include/managers/SoundTrack.h (new) | CSoundData, InterLink, CSoundTrack moved from servermgr; IsTrackTime/IsDone available to all. | D exact MiniServ/SoundTrack.h assert path; L weak members; M/J/A/B layouts/forms. CSoundData and InterLink still await their own homes. The header's old “count-neutral” comment is false as a compiler-counter claim. |
| include/managers/de_objects.h (new) | SObjData, DObject, model/animation and object-instance views separated from servermgr. | J filename, A/J field names, B offsets and M C-style ModelInstance evidence. Still partial views, with __CLIENTSHELL_WORLD__/__SHELLNET_WORLD__ guards; this is not completed object/world unification. |
| include/managers/objectmgr.h (new) | ObjectMgr_t separated from servermgr. | D Shared/objectmgr.h assert path; L type identity, B/A measured bank/list offsets. Header dependencies still supplied by includer. |
| include/managers/motion.h (new) | Shared MotionInfo type and inline constructor, removing ClientMgr's duplicate implementation. | J servermgr / A clientmgr include motion.h; B motion TU and SetForce copy/layout. Exact LT1 file placement and remaining declaration order uncertain. |
| include/client_filemgr/client_filemgr.h (new) | Shared FileRef_t/FileIdentifier_t and cf_* interface replacing 14 local type/API copies; paired typedef names. | M names/parameter types, J/A home-header shape, B used layouts. Typedef aliases/parameter names/precise include list remain hypotheses. cf_OpenFileIdent -> cf_OpenFileIdentifier needs reviewed identity handling, not a silent replacement. |
| include/client_filemgr/client_filemgr_lt1.h | Consumes that common file interface instead of defining another copy. | Same evidence; retain current private implementation details until every consumer is measured. |
| include/engine_avp2/soundbuffer.h, soundinstance.h | Full measured data members and methods in headers; owning TUs include them instead of pasted views. | M names and accessors, A/J class structure, B sizes/offsets and vtables. Canonical has since recovered additional inline accessors in the TU views: do not overwrite them with the older branch class. |
| include/engine_avp2/soundmgr.h | Adds its real object_bank/packet dependencies. | J/A header ownership plus B members. Branch also lacks canonical's newer listener accessors: preserve those. |
| include/managers/clientmgr_lt1.h; private copies | Full CClientShell/CClientMgr/DemoMgr method sets, CSoundMgr embedded by value, proper DLink m_Models and ObjectBank<SharedTexture>; consolidates DemoMgr/C_Util header variants. | B layouts/constructors/calls, M method set and bank accessors, J/A soundmgr inclusion. Current static graph already routes C_Util to the shared header; a dormant old file is not evidence it still needs conversion. DemoMgr retains a private live header. |
| DE/Shared/moveobject.h | Complete shared MoveState::SetupCall/Inherit/data rather than __MOVEOBJECT_CPP__ plus byte stand-in. | A + L methods; B out-of-line copies/layouts. Current all-consumer measurement is regressive. |
| DE/Shared/Huffman.h | Decode available under DE_CLIENT_COMPILE alone, removing the extra OURS TU guard. | B decoder exists in Client; branch L4e records Server losses when declared unconditionally. This does not authorize exposing it in Server. |
| DE/Shared/impl_common.cpp | Removes eight artificial IC_CHECKOFFSET typedefs. No newly recovered replacement declarations. | They are documented OURS context, not original source. Removal currently loses three strict rows; not a ready cleanup. |
| DE/Shared/nexus.h, leech_lt1.h, render.h | **Canonical ahead:** branch lacks nexus.h/render.h and the later leech inlines. | Newer D/B nexus and M/B leech recovery, J render accessors. Preserve these; branch deletions are not integration contributions. |

The branch also carries 81 packet call-site conversions and CNetMgr accessor forms (ledger P2/N2),
removes inert defines, and normalizes manifest include lists. They are recipes to rebase on current
sources, not replacement TUs/manifests. Current source order, emitted-owner facts, reviewed locators,
NOT_LINKED/IGNORED, and newer accessors must survive. The last 30-commit tree is not a coherent
drop-in baseline for the much newer canonical branch.

## Genuine per-image content audit

There is no newly recovered client-specific member block in the branch's completed packet/netmgr,
object, motion, or SoundTrack headers. Most completions add **shared** declarations. The branch even
removes canonical's TU-plus-client session-API guard in netmgr; it supplies no new supported client
condition for that API. S1b's client-only CServerMgr local-driver declaration experiment was explicitly
falsified by both Server codegen and L server definitions.

The relevant branch conditions are:

* **ClientGlob:** same client-only aggregate already in canonical dsys_interface.h. B proves used
  offsets, J supports the client condition. Its declaration does not reach the 49-row TUs until a
  genuine platform include chain is restored. The already-falsified ClientGlob-only experiment was
  not repeated here.
* **23 dsi prototypes:** rendering, input/key buffers, ClientSleep, client-shell init/shutdown,
  console/activity, instance handle/error/message APIs. The branch places them under DE_CLIENT_COMPILE.
  Used signatures are evidenced; the API-level condition itself remains a hypothesis. The visibility-only
  discriminator below changes Server, not Client, and worsens Server retention.
* **Huffman::Decode:** removal of the extra TU guard changes Client consumers only. It is evidenced
  client content, but gains none of the 49 target rows and loses six existing Client rows today.

The source-dependent call budget and front-end/back-end domains remain distinct (CTX-08 / INL-03).
No include-spelling sweep, arbitrary declaration reordering, A1 forced-key candidate, filler declaration,
or per-image body fork was introduced. All scans are diagnostic only.

## Today's measurements

The saved [census](census.md) reproduces the requested **49 Client rows / 45,424 B in 16 objects**,
strict in Server. It has zero cache replay/ledger drift. Its command exits 1 because one of 15
hard-coded validation controls refers to the now-absent SDK d3d_CopyNoExtra row (14/15 pass);
that stale diagnostic assertion is recorded, not repaired or suppressed.

Every proposal was compiled sequentially at its canonical paths. Explicit `compiler_kb.py try --peers`
screens cover impl_common in both images. [measure_headers.py](measure_headers.py) then uses the same
unchanged faithful `_compile_tu` and `engverify.verify` APIs for every static consumer (or all 16 target
objects for platform-chain discriminators). It applies **build_engine.py's existing IGNORED-copy
classification**; raw verifier statuses are retained as `verifier_status`. Some initial console totals
included incidental strict discarded copies; the corrected tables here supersede those totals.

These are local oracle observations, not full-image accepted proof. The root-chain tests deliberately
stop at the 16 target TUs after finding losses; they do not claim complete bdefs-consumer coverage.
All other header experiments cover every current static consumer. No compile failed.

| Candidate | Scope C/S objects | Client local strict before -> after; +gain/-loss | Server local strict before -> after; +gain/-loss | Target 49 gained | Ready |
|---|---:|---|---|---:|---|
| full CPacket member set/order, retaining newer B/M fixes | 52 / 32 | 1524 -> 1501; +7/-30 | 1104 -> 1091; +1/-14 | 2 | no |
| full CNetMgr/LatentPacket | 48 / 28 | 1410 -> 1388; +5/-27 | 956 -> 947; +1/-10 | 0 | no |
| MoveState complete | 8 / 5 | 521 -> 520; +0/-1 | 293 -> 290; +0/-3 | 0 | no |
| Huffman Decode client-only, no extra TU guard | 50 / 30 | 1438 -> 1433; +1/-6 | 987 -> 987; +0/-0 | 0 | no |
| branch dsys_interface.h alone | 11 / 1 | 524 -> 508; +0/-16 | 10 -> 10; +0/-0 | 0 | no |
| de_objects.h file split only, all current declarations verbatim | 48 / 28 | 1410 -> 1407; +1/-4 | 956 -> 955; +0/-1 | 0 | no |
| bdefs -> existing dsys, **current** dsys API/includes | 16 / 16 | 517 -> 505; +6/-18 | 620 -> 609; +0/-11 | 6 | no |
| same edge + **branch** dsys_interface.h | 16 / 16 | 517 -> 500; +6/-23 | 620 -> 608; +0/-12 | 3 | no |
| current-chain control + branch API conditions only | 16 / 16 | 517 -> 505; +6/-18 | 620 -> 606; +1/-15 | 6 | no |
| remove impl_common's eight IC checks only | 1 / 1 | 52 -> 51; +0/-1 | 72 -> 70; +0/-2 | 0 | no |

Full retained/gained/lost identities, RVAs, extents, before/after statuses, binding checks,
first non-relocation differences, and per-TU diagnoses are in [MEASUREMENTS.md](MEASUREMENTS.md)
and the linked `*.measure.json`. The complete 49-row matrix is [TARGET49.md](TARGET49.md).
The last TU-only cleanup has its CLI receipt in [impl-no-checks.json](impl-no-checks.json).
An initial packet package retained the branch's older constructor store order because a whitespace
replacement missed it. The final package, all-consumer measurement and both packet scans were corrected
and rerun; the superseded source/results are preserved in [superseded-packet/](superseded-packet/).

The platform-edge experiment is narrower than the old header-chain restoration: it uses the existing
canonical dsys redirector, places one J-evidenced include after base types, and does not add de_memory
or a global StdLith umbrella. Its LT1 placement is explicitly a hypothesis. New discriminator is the
branch's API visibility, not a rerun of include-spelling/A1-order search.

Specific positive observations (all still regressive packages):

* Full packet declarations make Client quat_ConvertFromMatrix and SMoveAbstract::MoveAttachments
  strict, but **both Server counterparts lose strictness**. This is not a 49-row solution.
* Current dsys behind the real edge closes Client ic_EncodeCompressRotation, EulerRotateY/Z,
  quat_ConvertFromMatrix, RotateWorldModel and SSMemStream::Write. Their Server copies remain locally
  strict. However Server ic_GetPerpendicularVector and gr_SetupTransformation, Client GetStandingOn /
  ic_InterpolateRotation / ic_UncompressRotation and many other protected rows are lost.
* Branch dsys behind that edge closes Client ic_GetPerpendicularVector,
  ic_SetupModelNodeTransform and gr_SetupTransformation while their Server copies stay locally strict.
  Its losses prevent integration. The comparison with current dsys changes includes/order **and**
  visibility, so it cannot by itself attribute the effect to the API guard.
* The visibility-only control retains current includes/API order and dsi_GetResourceModule, wrapping
  exactly those 23 branch client APIs. Client statuses/sizes/raw-equality facts/binding checks match the
  current-chain control; Server loses 15 instead of 11 strict rows, including quat_ConvertFromMatrix.
  It gains only ic_GetFileList there. This rejects that condition as an independently useful restoration.

`vc5phase.py scan`, jobs=1, top K=0..31 was run for packet-complete and branch-chain impl_common,
in both images. Scan JSON/stdout/commands are retained in `scan-*.json` / `scan-*.stdout` /
`scan-*.command.json`. [scan-parent-intersections.json](scan-parent-intersections.json) compares against
the **canonical parent strict set**, not merely the altered candidate's K=0 set: no tested K restores
all parent rows in either image. GetStandingOn never recovers in these scans; branch-chain Server
quat_ConvertFromMatrix never recovers either. This is a bounded negative, not a claim about all offsets
or all source forms. No diagnostic filler is a candidate.

## Ordered zero-loss integration queue and first step

The acceptance condition for each row is unchanged: every consumer compiled, then one whole-image
search only after local loss-free improvement, then integrator's normal three-clean all-eight promotion.
Protected RVAs/extents, NOT_LINKED/IGNORED, vtables, relocations/IAT/data bindings and conflicts stay
protected. No discarded copy is silently retired to pay for another change.

| Order | Concrete change / candidate | Measured blocker and next evidence required | Gate now |
|---:|---|---|---|
| 1 (owner priority) | Restore bdefs -> dsys with current shared J/L-supported API visibility: `chain-canonical/recon/engine/include/engine_jupiter/bdefs.h`. Retain canonical dsys.h; do not import the branch's older dsys header. | Selected 16 TUs: Client +6/-18, Server +0/-11. First recover original header reach/order and the genuine object/world/model declaration homes behind impl_common/GetStandingOn, plus the de_mainworld/geometry/packet consumers listed in the appendix. The branch supplies no proven additional client-only block to make this green. Reopen with period include/declaration evidence or a fully evidenced TU form, not another count/spelling permutation. | **STOP**; no search/patch publication |
| 2 | Shared CPacket completion and whole-TU D/M wrapper/accessor forms, rebased on current DVector, ctor and GetReadPos corrections: `packet-complete/recon/libs/packet/packet.h`. | +7/-30 Client, +1/-14 Server. Coordinate with the packet-writer inline topology lane; recover each TU's evidenced calls, preserving native GetArray at CLocalDriver::GetPacket. The s_client Insert byte and opposite-image losses are explicit blockers. Do not cherry-pick a member subset or add TU guards. | blocked |
| 3 | Complete CNetMgr, real LatentPacket and M-evidenced Get/SetMainDriver/SetNetHandler/IsConnected call forms: branch netmgr header, rebased TU changes. | +5/-27 Client, +1/-10 Server; **zero** of the 49-row pot gained by the header alone. Branch N2/P2 recipes are evidence for the next whole-TU call comparison, not permission to restore old TU bodies. Recheck genuine definition/emission order under CTX-13 when a body changes. | blocked |
| 4 | Split the object home, then SoundTrack/objectmgr/motion boundaries; reconcile world/model types at their genuine homes. The isolated object split is prepared under `de-objects-split/`. | Closest measured boundary step still +1/-4 Client, +0/-1 Server. Exact losses: Ambient UpdateOutput, sm_AddOrQueueClientMessage, OnUpdatePacket, obj_AddPolyGridToLeaves; Server si_AnyPointsOnFrontside. Branch ledger settles Node+0x10 as Leaf rather than FastNode, but that cross-TU unification is not implemented/measured here. Need B layout + period home/include evidence before expanding it. | blocked |
| 5 | Remove remaining artificial guards/checks only together with their recovered genuine replacement context. | MoveState currently loses 1 Client / 3 Server rows; Decode loses 6 Client rows; IC checks lose 1 Client / 2 Server rows. None is safe housekeeping alone. | blocked |

This is an ordered **gated queue, not a claim that the red steps are zero-loss**. No presently measured
substantive step passes the required first gate, so there is no executable zero-loss integration sequence
to approve today. Larger client_filemgr/sound/clientmgr consolidation is deliberately deferred: its old
neutral checkpoints have not been measured on today's newer sound accessors/type views. Do not list
those historical results as current green steps.

**First-step disposition:** the concrete root-chain candidate above is retained for coordination,
but refused by the local loss screen. Winner = none; `safe` = unestablished; `mkpatch.py` = not run;
ONE search = not applicable because no candidate is ready; result path = none; promotion = not run.
No `promote.py` command is supplied for a known-regressive candidate. The next lane should resume
from its precise lost rows and source evidence, not rerun these same falsified families.

## All-eight facts and handoff limits

These are the saved census/accepted-ledger facts and the final observed checkout. This lane wrote no
state file. Seven state files remain byte-identical; the SDK d3d ledger advanced concurrently outside
this lane. “After” is the observed checkout, **not** this candidate's all-eight rebuild or acceptance.

| Image | Accepted strict rows before -> after | Accepted strict bytes |
|---|---:|---:|
| Client.exe | 2286 -> 2286 | 358314 |
| Server.dll | 1678 -> 1678 | 189199 |
| d3d.ren | 383 -> 383 | 250688 |
| soft.ren | 154 -> 154 | 29680 |
| d3d.ren@sdk24.2a | 260 -> 263 (concurrent external update) | 87568 -> 92032 |
| soft.ren@sdk24.2a | 139 -> 139 | 26016 |
| softsnd.dll | 182 -> 182 | 21462 |
| ima.dll | 90 -> 90 | 7055 |

[identity-audit.json](identity-audit.json) checks the saved canonical header/TU, ledger and relevant tool
identities against the final checkout: 94 checked, 93 unchanged; only the SDK d3d ledger changed.
All checked engine source/header/manifest identities and both engine ledgers are unchanged.
[final-ledger-snapshot.json](final-ledger-snapshot.json) records the exact eight-image hashes/counts.
Historical compilers/flags/oracles and
strict verification were not modified. Vtable/full-module conflict preservation requires the normal
gate and was not claimed by standalone object probes. Nothing is accepted or promotable from this lane.

Useful resume artifacts: branch ledger/snapshots; exact canonical-path experiment packages;
`hypotheses.json`; command/stdout/stderr files for explicit try/scan calls; full per-object measurement
JSON; complete 49-row matrix; first-difference/TU appendix. All assessment names/comments/scripts are OURS.
