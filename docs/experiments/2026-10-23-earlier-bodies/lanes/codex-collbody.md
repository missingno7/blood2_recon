# codex-collbody: native missing-body census

STATUS: partial. All three requested native-core inventories are complete, in the requested order.
No unwritten native core body was found, so there is no source candidate, strict gain, search receipt,
or promotion-ready winner. The requested residues remain open. The missing-native-body lead is exhausted
within these ranges; completeness of fully inlined or discarded header bodies is not claimed.

## Scope and method

Read COMMON.md, CODEX_COMMON.md, GOALS.md, README.md, WORKFLOW.md and the matching-decompilation skill.
Consulted the pinned eqcost, rtmids, fewindows collision section, moveobj and x87 negatives. No repeated
header-total, full-CPacket, filler-count or source-form sweep was performed.

`inventory.py` joins engine_functions.json and atlas.json to manifest locators **and all accepted ledger
rows**, then reads the unmodified shipping images. It checks uncovered intervals, direct calls into the
core, and relocated absolute references into the core against the resulting start set. The JSON retains
every entry's RVA, discovered size, source symbol, accepted complete extent/status and sibling evidence.
There are no nonalignment gaps, unlisted direct-call destinations, or unlisted relocated absolute targets
in any of the six ranges. Alignment gaps contain only NOP/INT3 bytes. Discovery sometimes merges static
initializers; the additional manifest/ledger starts recover those boundaries.

| TU | Image | Audited RVA interval, end exclusive | Native discovery entries | Unwritten core bodies |
|---|---|---|---:|---:|
| collision.cpp | Server.dll | 0x1c7e..0x3e13 | 30 | 0 |
| collision.cpp | Client.exe | 0x122b0..0x14f30 | 30 | 0 |
| SMoveAbstract.cpp | Server.dll | 0x28be6..0x28e5f | 13 | 0 |
| SMoveAbstract.cpp | Client.exe | 0x5d490..0x5d8d0 | 12 | 0 |
| impl_common.cpp | Server.dll | 0xea5c..0x110ed | 75 | 0 |
| impl_common.cpp | Client.exe | 0x27d80..0x2c660 | 66 | 0 |

Full per-image inventory: [inventory.json](inventory.json), reproducible with
`python -B candidates/codex-collbody/inventory.py`. Header/template bodies already written elsewhere are
identified separately; LIBCMT and out-of-range COMDAT placement are not treated as missing TU bodies.

## collision.cpp

All classifier, box/BSP, point/world collision, stair-step and response bodies are already written.
The Server-only out-of-line entries `MoveToFrontside` (0x3371), `AddAndPushAway` (0x341b),
`AddAndMoveBack` (0x36bb), and `CalculateCollisionResponse` (0x3b55) are existing **shared inline bodies**
at source lines 694, 622, 655 and 195. Their absent Client out-of-line copies are not evidence of
conditional compilation. The Mag COMDAT at Server 0x3de8 is existing vector header code. The five
initializer pairs are already represented; Server discovery merges each short pair and the final
g_MovePlanes initializer. `FindMinimumSubtree` is written and protected NOT_LINKED in both images.

No source-unrepresented body precedes the sphere globals or either Server target. No image-specific
native omission supports adding a DE_CLIENT_COMPILE path. This is a negative census result, not proof
that the original header declaration history is fully recovered.

The brief's statement that the other image's copy of every target is STRICT needs one correction:
**Server ClipBoxIntoTree2 is not currently strict.** Fresh `try` reports 613 differing bytes and its peer
verification also lists it non-strict. The generated status's 611-unmasked-byte diagnostic is a separate
measurement. Client FitIntoPushawayPlanes and DoInterObjectCollisionResponse remain accepted STRICT.

## SMoveAbstract.cpp

All twelve methods and FullMoveObject are present in ordinary source. The apparently unanchored
Client entry at **0x5d810** is `SMoveAbstract::CanOptimizeObject`, already EXACT_MATCH with a complete
48-byte accepted extent. Its Server wrapper at 0x28de9 is also written and strict. The shared
`CanOptimizeObject`, `SetObjectChangeFlags` and MagSqr header copies are existing code; /O1 versus /O2
changes their out-of-line materialization, not source preprocessing. IsServer's accepted Client folded
copy lies outside the core and is not a missing body. The preceding SLMessageHelper region belongs
to a different TU and was not imported to tune a count.

No missing body anywhere in this core provides the requested Client-only BE +166 shift. The prior
full-CPacket and VEC_ADD negatives remain applicable and were not repeated.

## impl_common.cpp

All native core functions have source. The only discovery entry without a **local** manifest/ledger
owner, Server **0x10ae1 / 106 bytes**, is `CPacket::ReadType<DDWORD>`
(`?ReadType@CPacket@@QAEKK@Z`). It is already EXACT_MATCH from **NetMgr.obj and lmessage.obj**, at this
same RVA and full size. Its body reads four bytes into EAX, increments m_ReadWritePos by four and
returns with `ret 4`. Its direct callers are LMessageImpl::ReadDWordFL at 0x12ad1 and
CNetMgr::CheckUnguaranteedInternal at 0x1995a; there is no caller inside the impl_common core.
The genuine template body is already in packet.h. It is not an unwritten helper to insert or an
excuse for an unused specialization.

Client-linked `SharedCommonLT::CreateMessage` and `ic_ReadYRotation` are already defined at source
lines 311 and 1133 **without image conditionals**. Server protects them as NOT_LINKED. Their linkage
alone does not establish a client-only preprocessing path, so they were not wrapped in a speculative
#ifdef. Server's quat_GetVectors, quat_Slerp, ic_UncompressSuperRotation and matrix/orientation
out-of-line bodies are likewise already written shared bodies. No genuine missing client body was
found before EncodeCompressRotation to supply FE +312.

## Predictions, fresh verification and unchanged facts

Hypothesis: each range contains an unwritten first-party native body with genuine image-specific
presence. Prediction: a discovery entry/gap or unlisted core call/pointer target survives the source
and accepted-owner join. Falsifier: every native entry has existing ordinary/header source, including
the apparent unanchored entries. **Falsified for all three audited cores.** No nonzero edit was compiled:
there was no evidence-backed body to add. No arbitrary cost was used as a substitute.

Before every successful compile, `ctxwindows --check TARGET:0 --radius 0` predicted no comparator
flips. The six existing captures have the same TU SHA-256 as current source; their FE next IDs are
31050 (collision), 35028 (SMoveAbstract), and 32885 (impl_common), in both images. These zero-edit checks
are baseline controls, not proposed shift solutions. Fresh unchanged-compiler `try --peers` measured:

| TU | Client strict before -> after | Server strict before -> after | Gained / lost |
|---|---:|---:|---:|
| collision.cpp | 28 -> 28 | 29 -> 29 | 0 / 0 |
| SMoveAbstract.cpp | 12 -> 12 | 16 -> 16 | 0 / 0 |
| impl_common.cpp | 52 -> 52 | 72 -> 72 | 0 / 0 |

| Requested target | Image / native RVA | Before -> after differing bytes | First differing byte; instruction evidence |
|---|---|---:|---|
| ClipBoxIntoTree2 | Client / 0x13c00 | 2 -> 2 | +0x1f7; fld at +0x1f5 uses +8 native versus +4 ours |
| FitIntoPushawayPlanes | Server / 0x3503 | 5 -> 5 | +0xf6; lea at +0xf4 uses ebp-0x74 versus ebp-0x78 |
| DoInterObjectCollisionResponse | Server / 0x3c19 | 2 -> 2 | +0xae; fld at +0xad loads edi+0x90 versus esi+0x90 |
| SMoveAbstract::MoveAttachments | Client / 0x5d660 | 23 -> 23 | +0x49; ours loads esp+0x20 before native's pointer/load sequence |
| ic_EncodeCompressRotation | Client / 0x2a8c0 | 19 -> 19 | +0xaf; fld at +0xac uses esp+0x10 versus esp+0x68 |

Server MoveAttachments and EncodeCompressRotation remeasure zero differing bytes. Complete peer names,
instruction deltas and all check results are in `try-*-baseline.json`, `check-*-baseline.json`, and
[summary.json](summary.json). Eight successful try invocations ran serially (six with peers); one
unqualified MoveAttachments lookup failed before compilation, then succeeded with the class qualifier.

## Handoff and limits

Winner: **none**. Search: **not run**, because there is no source change or strict gain. Gate: **not run**;
there was no promotion/refusal. Client.exe and Server.dll were locally compiled; the four renderers and
two drivers were not rebuilt. No accepted fact was published. This lane edited no canonical source,
oracle or accepted state; source/oracle hashes were rechecked. Generated caches and new receipts are private to this lane.
RVA/size, NOT_LINKED/IGNORED, vtable, relocation/IAT/linker and conflict protections remain untouched.

The first two shared HOT queries failed with a locked SQLite index. `lane.py` then redirected context
caches, temporary compiler output and receipts into this lane, preserving the standard tools and
verification. Required next/context/claim/resume and returned records were completed using this private
adapter. Returned receipts are indexed by [handoffs.json](handoffs.json); they are evidence for the
integrator to import/review, not shared accepted-state updates.

Re-entry requires original/sibling/header evidence for a genuine per-image declaration/body difference
(possibly a fully inlined/discarded body outside this native census), or another supported source-form
discriminator. Repeating the native-core missing-body search or inserting linker-dropped helpers behind
an invented per-image guard has no new evidence here. The census cannot prove absence of a function
which discovery missed inside an already-covered extent and which has no listed call or relocated
pointer; it establishes that no such concrete lead was found.
