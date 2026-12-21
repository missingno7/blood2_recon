# VC5 symbol counter, cross-function coupling and the per-caller inline budget

Evidence-backed model of how MSVC 5.0 SP3 (`cl` = `c1xx` front end + `c2` back end, engine suite) turns
*the rest of the translation unit* into register, operand-order and inlining decisions of one function.
Established 2026-10-14 on `recon/engine/DE/NewNet/NetMgr.cpp` (Client.exe /O2, Server.dll /O1) and micro TUs.
It extends the "TU symbol count" lever of docs/vc5_codegen_map.md and docs/object_residue.md.
Tool: `python scripts/vc5phase.py` (diagnostic only; filler declarations are probes, never source).

## 1. One counter, two numbering domains (CONFIRMED)

* Every front-end symbol gets the next number of one TU-wide counter: declarations (including ones from headers),
  prototype parameters, locals, enumerators, implicit class members, and the labels of source control flow.
* The back end continues the same counter for its own objects: inline-expansion copies of the callee's
  parameters and locals, the labels those expansions create, and float constants (`$T` symbols in the object).
  It starts after the last front-end number of the whole TU.
* Template members are instantiated after all source, so their front-end numbers follow everything else.
* Both domains are visible: `$L<n>`/`$T<n>` in `/FAs` listings, `$T<n>` constant symbols in the `.obj`.
  `vc5phase.py listing` + `countermap` show each function's range and, for two sources, the shift per function.
* Costs (`vc5phase.py calib`): extern/typedef/global 1; prototype 1 + named parameters; struct 7 (independent of
  member count); enum 1 + enumerators; function shell about 4-5; local 1; if-label 1; float constant 2;
  each inline expansion = callee parameters + locals (2 for a one-parameter, one-local callee).

Consequences:
* **Back-end-numbered decisions depend on everything in the TU**, including declarations *after* the function
  (they push the back-end start) and the inline expansions of every function compiled *before* it.
* **Front-end-numbered decisions depend only on what precedes the function's own symbols.**
* So the placement of a probe separates the domains. `--at end` shifts only back-end numbers and template
  instances. `--at before:FUNC` shifts FUNC's own front-end numbers. `--at top|late` shifts both.
  Since 2026-12-21 `--at top` K counts the forced include file itself; before, a positive K meant K+1 ids, so
  older `top` windows in notes and receipts are one too small.

## 2. Decisions are windows of absolute numbers (CONFIRMED)

| function | decision | domain | window (probe shift) |
|---|---|---|---|
| micro `Target` (t0) | which parameter gets edi/esi | back end | period 64 of the constant's `$T` |
| CreateGroupPacket (Client) | SIB base/index in inlined `CMoArray::Insert` (3 sites) | back end | good while bit 8 of one temp is 1 (0x95xx, 0x97xx, ..), a second temp adds its own window |
| ReallySendPacket (Client) | register / scheduling | front end | 8 of every 16 (`before:` 2..9, `top` 1..6) |
| CMoArray::Insert / WriteType copies | operand order | template instance | 256-wide windows |

* Top-of-TU and end-of-TU probes give the same CreateGroupPacket pattern, so only back-end numbers matter there.
* End-of-TU probes never move ReallySendPacket, so its decision is front-end numbered.
* Exact mechanism inside `c2` is unknown (bucketed sets keyed by number are the likely cause); the windows are
  measured, not derived.

## 3. Cross-function coupling (CONFIRMED)

* Adding an unused `CPacketRef` local to HandleReceivedPacket (evidenced by the Shogo debug body) costs
  15 front-end and 40 back-end numbers. The 40 come from 13 inlined destructor copies.
* That moved CreateGroupPacket's back-end numbers by +55, past the end of its window (+0..29), and flipped three
  SIB orders. Declaration names, CRC-local names, filler counts at the TU top and the debug forms of
  CheckUnguaranteedInternal's own locals could not undo it. All of these are recorded failures.
* Rule of thumb: a source change in function A moves later functions by (front-end delta + back-end delta of
  A), and every function by the front-end delta. A change that is right for A can break a strict B; that is
  evidence that something else between A and B is still wrong, not that A's change is wrong.

## 4. The per-caller inline budget (CONFIRMED in micro TUs, explains native)

`vc5phase.py inline-budget` reproduces it:

* /O2 inlines inline functions *and* out-of-class template members (`CMoArray::Insert`) until a per-caller budget
  is spent. About six `WriteType`-sized expansions fit, nested expansions included.
* The budget is per caller. Ten earlier expansion-heavy functions change nothing. It is independent of the
  counter phase (75 phase shifts, identical choice), of loop nesting and of where the callee is defined.
* **Order:** direct call sites are decided in source order, so the early sites are inlined and the late ones
  called. Sites that appear *inside an inlined wrapper* (`WriteByte(v) { WriteType(v); }`) are decided later and
  latest first, so the early wrapper sites end up calling `WriteType` out of line while late ones inline.
* Diagnostic signature: native calls `?WriteType@CPacket@@QAEXE@Z` (or another inline) at its *early* sites
  and inlines its *late* ones. The original code went through wrappers; ours calls the inline directly.

Applied (debug-oracle evidence, Shogo 2.2 server.dll):
* BuildAckPacket: writes through `WriteByte`/`WriteWord`/`WriteDWord`, plus `GetHeadPosition`/`GetNext`/
  `GetAt` with a `pNext` local. Client went from 28 ops off to exact. The second step was *predicted*: the
  debug loop's three accessor expansions spend the last bit of budget that kept site 6 inline.
* CheckUnguaranteedInternal: `ReadByte`/`ReadWord`/`ReadDWord`, `WriteByte`/`WriteWord`, `GetPacketID`,
  `GetData`. Client went from 2,960 B (ours) toward native's 1,414 B; ours is now 1,424 B with one `NumBytesToRead`
  load-order residue.
* Because CheckUnguaranteedInternal now inlines far less, CreateGroupPacket's back-end numbers came back into
  its window. HandleReceivedPacket's debug form then became compatible with it.
  The earlier canonical match of CreateGroupPacket rested on two errors cancelling: over-inlining in
  CheckUnguaranteedInternal and the missing HandleReceivedPacket locals.

## 5. Deriving constraints about the original

* For a TU, `vc5phase.py scan` at several positions gives each function's windows. Intersections are
  constraints on how many symbols the original had relative to ours, and *where*.
* NetMgr (Client, after the source-form fixes): a top-of-TU offset of 52..59 (also 68..75 and 84..91) adds
  ReallySendPacket without any loss. The original most likely had about 4..11 (mod 16) more front-end symbols
  before ReallySendPacket than ours; their location is not yet identified.
  CheckUnguaranteedInternal, AddToGroup2 and the `CPacket` constructor are not reachable by any offset in
  0..600, so they are source-form residues, not count residues.
* Earlier, with the HandleReceivedPacket form alone, a top offset of 465..470 fixed ReallySendPacket and
  CreateGroupPacket together. That was a correct signal that something was missing (several hundred numbers'
  worth), but the true cause was in-TU over-inlining, not header size.
* Lesson: when a scan shows a joint window, look for a *source* explanation (debug-oracle forms, wrapper usage,
  unused locals), not for padding. Counting with `countermap` tells you how many numbers a candidate explanation
  must account for.

## 6. Artifact duplicate COMDAT copies

* A non-linked COMDAT copy (for example NetMgr.obj's `WriteType<BYTE>` at Client 0x1820, whose linked copy sits
  in an earlier object) is compiled in its own TU's counter phase. Its bytes in the original object are
  unknowable, so it may change when its TU moves toward the original.
* Retire it through `recon/ledger_identity_migrations.tsv` onto a strict copy at the same RVA (owner approval
  2026-10-12). Done for Client WriteType<BYTE>, Client SmartPointer<CPacket> dtor and Server NumBytesToWrite.

## 7. How to use this on a stubborn near-match

1. Run `vc5phase.py countermap` on before/after listings of any change to see which functions moved and by how
   much in which domain.
2. Run `vc5phase.py scan MODULE TU --at end` and `--at before:FUNC` for the target.
   * If only `end` reaches it, look for back-end causes: inline patterns of earlier functions, or constructs
     after it.
   * If only `before:` reaches it, look for front-end causes: locals/declarations preceding its symbols.
   * If neither reaches it, it is source form.
   * If a window exists, localise it: `vc5phase.py bisect TU FUNC [--src CAND] --range 0:8 --step 2` scans
     before every N-th top-level line in every image (`--at line:N` for a single position) and shows where
     the target's window holds while every other function stays strict; then look for genuine declarations
     there (internal_Printf: library prototypes before line 149; GrowDim: 5..7 symbols before line 1346).
3. Compare native call lists with ours. An inline helper called out of line at early sites and inlined at late
   ones is the wrapper signature (section 4). Check the Shogo debug body (`scripts/debug_sibling.py`) for the
   wrapper; `vc5phase.py wrapmap TU` lists each site with the wrapper the debug body or Server object implies.
4. Never add filler declarations, dummy locals or reordered declarations to canonical source to reach a window.

## 8. Applying it elsewhere (status 2026-10-14)

`vc5phase.py callcmp Client.exe` lists 16 non-strict Client rows (18,352 B in our objects) with the wrapper
signature. Server.dll has none, because /O1 does not inline `WriteType` either way. That is why the same
server-side functions are strict in Server and not in Client:

FillPacketFromInfo, sm_TellClientToPreloadStuff, FillSoundTrackPacketFromInfo, sm_SendCompressionTables,
sm_UpdatePuttingInWorld, si_SetObjectFilenames, CClientMgr::SendUpdateUnGuaranteed, sm_TellClientAboutFogLights,
WriteObjectRemoves, TCPDriver::StartQuery, WriteUnguaranteedInfo, ic_ReadCompressRotation, ftc_ProcessPacket,
CServerMgr::TransferNetDriver, fts_AddFile, LMessageImpl::ReadMessageFL.

First probe on s_client.cpp (not promoted): add the LT1 member set and convert only the 28 explicit-cast sites to
WriteByte/WriteWord/WriteDWord. The Shogo debug sm_SendCompressionTables (debug 0x4412a) calls WriteByte six
times.
* Client gains: sm_SendCompressionTables (1,376 B) and WriteObjectRemoves (816 B).
* Client loses: WriteEndUpdateInfo (38 B native; it writes through the OURS helper `sclient_WriteType`).
* Duplicate COMDAT copies in s_client.obj change, including the copies that NetMgr's duplicates were just
  migrated to (Client WriteType<BYTE> 0x1820, Server NumBytesToWrite 0xb204).

Full s_client conversion (`candidates/claude-1018/vc5/scl/s_client2.cpp`, not promoted): every site converted per
`vc5phase.py wrapmap` (debug order where the debug body has the same site count, else the Server object order) and
`sclient_WriteType` removed.
* Client gains: sm_TellClientAboutFogLights, WriteObjectRemoves, sm_SendCompressionTables.
* Client losses: WriteEndUpdateInfo (SIB order), sm_ProcessNagledPackets (scheduling), `_$E2`/`_$E3`, duplicate
  COMDAT copies.
* `scan --at top`: a joint window at K = 53..57 makes every real function strict, adds sm_TellClientToPreloadStuff,
  and loses only a `CMoArray::Insert` duplicate. So the conversion is right, and the TU still lacks about 53..57
  (mod the window) numbers ahead of the affected functions (a top probe moves both domains). Reaching that window with filler is
  forbidden. The missing source has not been identified.

S_Net.cpp (`snet/S_Net*.cpp`, not promoted): the Shogo debug bodies call WriteByte/WriteWord/WriteDWord/WriteFloat.
* Even before any site changes, adding the LT1 member set breaks Server FillPacketFromInfo (strict only at top
  K = 63) and OnSoundUpdatePacket (K = 2..9 mod 16). Packet.h already notes OnSoundUpdatePacket as context-sensitive.
* With FillSoundTrackPacketFromInfo, FillInPlaysoundMessage and FillPacketFromInfo converted, Client gains the
  first two and loses sm_AddOrQueueClientMessage (K = 9..10 mod 16).
* No offset in 0..63 satisfies all three windows. The blocker is the declaration context of the member set, not
  the call sites.

Layout checks as count context (measured with a private `build_engine.py --root` tree, never promoted):
* Emptying `LT1_CHECKOFFSET`/`LT1_CHECKSIZE` everywhere leaves servermgr_lt1.h's 17 checks count-neutral.
* de_mainworld.cpp's 20 checks are load-bearing. Without them it loses Client w_LoadWorldBsp (4,400 B),
  w_ReadClientData and w_GenerateTextureCoordinates, and Server w_GenerateTextureCoordinates and
  w_TransformWorldModel.
* Its header comment already labels the checks as OURS TU context. The measurement says they stand in for about
  20 (mod the windows) front-end numbers of unknown original declarations. They do not explain the s_client
  window.

Status: in this family, a conversion supported by debug evidence is necessary but not sufficient. Each TU then
lands outside a counter window that only missing declarations can fill (s_client, S_Net), so the family is
blocked on header reconstruction, not on call sites. Remaining TUs: ClientMgr SendUpdateUnGuaranteed, tcpdriver
StartQuery, impl_common ic_ReadCompressRotation, ftclient/ftserv, ServerMgr TransferNetDriver, lmessage
ReadMessageFL. `vc5phase.py wrapmap TU` gives the per-site wrapper; scan before converting to see whether the
LT1 member set alone already costs strict rows.

## 9. Client-side statement evidence and header completeness (2026-10-14, later)

**Shogo Mac call lists** (`vc5phase.py maccalls NAME`, CodeWarrior PPC retail 1.0 PEF + traceback names). The Mac
build calls header inline members out of line, and an emitted copy follows its first user. So a Mac body's `bl`
list shows which accessors and wrappers the source called. This covers client-side code that the Shogo debug
server.dll lacks.

* ftc_ProcessPacket (Mac): ReadWord, ReadDWord, WriteWord, NumBytesAvailableToWrite, SetPacketID. A destructor call
  appears only on the `!pClient` early return.
* TransferNetDriver (Mac): FindElement, Remove, Append, SetMainDriver.
* MyServerInterface::HostGame (Mac): GetMainDriver.

**Return vs block (CONFIRMED, ftclient.cpp, promoted).**
* Native ftc_ProcessPacket keeps an apparently dead `xor edi,edi` (the CPacketRef constructor) at entry.
* Its `!pClient` early-out jumps to the epilogue. Its packet-ID early-out jumps to the shared destructor test
  (0x23489).
* With `return`, VC5 folds the destructor test and drops the xor, wherever the declaration sits (three placements
  tested).
* With an if-block that falls through to the end of the scope, the two paths join, so the test and the xor stay.
  That form is exact, and the Mac destructor calls agree.
* Rule: an early-out that targets a destructor test instead of the epilogue is a block, not a `return`.

**One tiny inline expansion moves the budget (CONFIRMED).**
* Native TransferNetDriver inlines FindElement, Remove and Append, but calls Append's nested Insert out of line.
  Ours inlined Insert.
* A one-line inline setter call (a diagnostic probe) makes it exact (0 real diff ops). The Mac evidence says the
  original called the genuine inline member `CNetMgr::SetMainDriver`.

**Header completeness (measured, not promoted).** Declaring `SetMainDriver`/`GetMainDriver` in `netmgr_lt1.h` for
every TU (private `build_engine.py --root`):
* Client gains:
  * TransferNetDriver and its Insert<CBaseDriver*> copy;
  * ci_FitPolyGrid and WriteHStringArgList;
  * ReallySendPacket (1,152 B), whose front-end window (section 5) said the original has about 4..11 (mod 16) more
    symbols before it.
* Losses:
  * Client s_client (sm_UpdateClientInWorld, sm_ProcessNagledPackets), shellnet (OnUpdatePacket,
    OnPacketGroupPacket), S_Net (sm_AddOrQueueClientMessage), SoundBuffer Reload, ftc_ProcessPacket and two
    Insert duplicates;
  * Server OnSoundUpdatePacket, sm_RestoreNextObject and si_AnyPointsOnBackside.
* Using GetMainDriver in HostGame changes nothing more.
* Reading: the genuine class is larger than ours. `netmgr_lt1.h` and `packet.h` declare many genuine members only
  under per-TU OURS guards, so each TU's windows are met by a partial class. The current strict rows of the losers
  rest on compensating differences that the guards hide. Converging needs the complete headers (all evidenced
  members for every TU) plus finding what each loser then lacks. Adding guards would hide the problem further.
