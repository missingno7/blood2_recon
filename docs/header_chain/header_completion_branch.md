> Archive. This is the ledger of the branch `header-completion` (14 and 15 October 2026), which tried to rebuild the original shared headers
> in one go. The branch was never merged: it lost more accepted functions than it gained, and later work went past it. The ledger is kept
> for its evidence, and because three functions that were still open in December matched in it for a while. Paths are those of
> October 2026. The commits and scripts it names are not part of the published history.

# Header reconstruction: method, evidence ledger, checkpoints

Branch `header-completion` (worktree `D:/Prog/blood2_recon_wt_headers`). Experimental: strict regressions are allowed
here; nothing is promoted to `main` until every canonical strict row the change touches is recovered (or the loss
is shown to be a duplicate COMDAT artifact whose linked copy stays proven). Started 2026-10-14.

## 1. Why

VC5 numbers every declaration of a translation unit with one counter (docs/vc5_phase_model.md). Register, operand
order and SIB choices of many functions fall in windows of those numbers, and /O2 inlining follows a per-caller
budget. A header that declares too little, too much or the wrong thing moves every function after it. The seed
pass and later waves met per-TU windows with **TU-context guards**: a macro a `.cpp` defines so a header shows a
declaration to that TU only. The macros declare genuine members, but no TU of the original saw a partial class.
They also hide errors: a TU whose strict rows depend on a partial class is matched by compensating differences.
NetMgr showed the pattern twice:
* CreateGroupPacket's old match rested on over-inlining in CheckUnguaranteedInternal plus missing
  HandleReceivedPacket locals.
* Declaring the Mac-evidenced CNetMgr::SetMainDriver everywhere fixed TransferNetDriver and ReallySendPacket but
  moved twelve other rows.

Goal: reconstruct the shared headers as the original had them (member sets, inline bodies, templates, declaration
order, file structure, include order), then let the strict matches follow. Counter windows are measurements that
say *how much* and *in which domain* context is missing. They are never targets for padding.

## 2. Rules

1. Canonical stays gated (zero strict regressions); experiments live on this branch with numbered checkpoints.
2. Every declaration carries evidence tags. Shogo-era constructs are not assumed for Blood II without a Blood II
   observation or period evidence (D is Jan 1999, closest in time).
3. No filler, invented locals, artificial layout checks or arbitrary reordering to reach a window.
4. Each checkpoint is measured with hdrimpact (linked vs duplicate rows) and hdrwindows (domain and size of what is
   missing per TU). Losses are information about the remaining missing context.
5. Prefer changes that explain several unrelated functions (shared cause).

## 2a. Layers (reconstruct in this order; each moves the counter differently)

| layer | what | counter effect | evidence | tool |
|---|---|---|---|---|
| 1 class completeness | every member of a shared class, inline bodies, no guards | front-end count of every TU that includes the header (one shift per include group) | L/M/D/J/B | hdrinv, hdrgraph |
| 2 header file structure | which declarations live in which header, include order, inline free helpers | as layer 1, but only for the TUs that see that header | L weak symbols, J, file names in D/M | hdrgraph |
| 3 call forms | accessor / wrapper / macro calls instead of direct member access | inline expansions: /O2 budget and back-end numbers of later functions in the TU | M (`formdiff`, `maccalls`), D (`wrapmap`), B budget signature | formdiff, vc5phase callcmp |
| 4 TU structure | include list, definition order, file-local declarations | front-end count of that TU only | D/M link order, J | hdrwindows --at before: |
| 5 statement forms | locals, returns, blocks, names | the function itself and later ones | D, B | debug_sibling, erd |

A strict row that changes when a lower layer is corrected and comes back only through an OURS construct is a
compensated row. Fixing the lower layers first lets later layers be measured against true context.

## 3. Evidence tags

| tag | source | era | strength |
|---|---|---|---|
| B | Blood II 2.1 Server.dll / Client.exe bytes (out-of-line copies, call patterns, inline-budget signatures) | 1998-12 | proof for B2 |
| D | Shogo 2.2 beta DEBUG server.dll (-Od: every inline member is a call; source order, locals) | 1999-01 | server code, closest in time |
| L | Shogo Linux server.dll `nm` (GCC 2.95, mangled signatures; weak `W` = emitted inline copies) | ~2000 | names, signatures, member sets |
| M | Shogo Mac retail PEF traceback names + bodies (CodeWarrior keeps inline members as calls; copies follow first user) | 2000 | client+server member use, `vc5phase.py maccalls` |
| J | Jupiter (LithTech 5) genuine headers | 2002+ | text and order of members that survived |
| A | AVP2-Reconstructed (community reconstruction of LT 2.2) | n/a | reference only, not original |

Construct status: **CONFIRMED** (B, or D/L/M plus a B observation), **STRONG** (two independent non-B sources
agree, consistent with B), **HYPOTHESIS** (one source or inference), **ARTIFICIAL** (ours, to be eliminated).

## 4. Tools (all diagnostic)

* `scripts/hdrinv.py` lists TU-context guards: macros tested in headers and defined only by `.cpp` files, with
  their regions, declaration counts and defining TUs. `--checks` lists layout checks.
* `scripts/hdrgraph.py` builds the exact include graph from VC5 `/E` with build_engine's command line.
  `--who HEADER` lists the TUs that see a header; `--class NAME` lists which header defines a class in each TU.
* `scripts/hdrimpact.py BASE NEW` gives strict deltas per module and object, linked or duplicate, and whether a lost
  RVA stays proven through another object.
* `scripts/hdrwindows.py IMPACT BASE NEW` gives counter windows per changed TU (top = both domains, end = back end):
  the probe offsets at which every wanted function is strict.
* `scripts/vc5phase.py` has `scan`/`countermap` (counter), `callcmp`/`wrapmap` (inline budget, wrappers) and
  `maccalls` (Mac call lists).

## 5. Inventory of artificial constructs (baseline = main 77f088e6)

* **TU-context guards:** 20 macros, 62 guarded regions, about 273 declarations shown to a subset of TUs. They live
  in servermgr_lt1.h, packet.h, netmgr_lt1.h, clientmgr_lt1.h (three diverging copies:
  include/managers, units/demomgr, units/managers/cutil_) and moveobject.h.
* **Layout checks (`LT1_CHECKOFFSET`/`LT1_CHECKSIZE`, typedefs):** 57. de_mainworld.cpp's 20 are load-bearing:
  5 strict rows depend on them.
* **Stand-ins:** for example `CBaseConn::m_Latent_` / an opaque `LatentPacket` for non-NetMgr TUs (removed in N1).
* **Pure padding:** servermgr_lt1.h `class CTUContextPad { virtual void Slot0(); virtual void Slot1(); }`, hidden
  from NetMgr.cpp and s_client.cpp. Its comment records the window conflict it balances:
  * serverde_impl si_AnyPointsOn* and game_serialize sm_RestoreNextObject match only with it;
  * NetMgr CheckUnguaranteedInternal (Server) and s_client sm_ProcessNagledPackets / sm_UpdateClientInWorld
    (Client) match only without it.

  The same functions move in N1. They are the sentinels of the shared group's count.
* **Include-list hypotheses** chosen for windows:
  * dstream.cpp includes server_de.h;
  * MoveObject.cpp includes physics_lt.h;
  * SMoveAbstract.cpp includes impl_common.h;
  * MemoryIO.cpp includes `<windows.h>`;
  * serverde_impl.cpp declares private "view" types instead of growing the shared header.
* **Direct member access where the original called an inline accessor** (Mac bodies): see section 6
  "call forms". Each accessor call is an inline expansion. It spends /O2 budget and adds back-end numbers, so
  it moves later functions of the TU.

**Identifiability (hdrgraph).** Headers that reach exactly the same TUs cannot be told apart by counter
evidence, only their sum:
* netmgr_lt1.h, servermgr_lt1.h, ClassMgr.h and server_interface.h each reach the same 48 Client / 28 Server TUs.
* packet.h, refobj.h and MultiLinkList.h reach 52 / 32.
* Dynarray.h reaches 54 / 34.

Windows can check a group's total. Which header a declaration belongs to must come from L/M/D/J evidence.
* **Header reach (hdrgraph):**
  * CNetMgr is defined only by netmgr_lt1.h (48 Client TUs, 28 Server TUs);
  * CPacket only by packet.h (52 / 32);
  * netmgr.h (2 / 2) and ServerMgr.h (6 / 7) are further variants to classify.

## 6. Class ledgers

### CNetMgr (netmgr_lt1.h)

Out-of-line members: all CONFIRMED (B RVAs; L definition order in NetMgr.cpp; M). Inline members:

| member | body | evidence | status |
|---|---|---|---|
| GetAppGuid | `return &m_guidApp;` | M (`addi r3,r3,0xc0`), J; B ClientShell CreateServerMgr inline budget | CONFIRMED |
| SetMainDriver | `m_pMainDriver = pDriver;` | L weak, M (copy after TransferNetDriver, `stw r4,0xd0`), J; B TransferNetDriver budget | CONFIRMED |
| GetMainDriver | `return m_pMainDriver;` | L weak, M (HostGame), J | STRONG |
| SetNetHandler | `m_pHandler = pHandler;` | L weak, M (`stw r4,0xa0`); J has it out of line | STRONG |
| IsConnected | `return m_Connections > 0;` (bool) | M (calls CMoArray `operator unsigned long`, 8-bit result), J text | STRONG |

Declaration order: J's sections (public API / Misc helpers / Functions for drivers to call / Internal stuff) with
the LT1 members. Within the internal block the order is L's definition order. HYPOTHESIS for the exact order.

**Call forms (M, source of the B2-equivalent functions):**

| function | Mac call | ours (baseline) | file |
|---|---|---|---|
| CServerMgr::Init | `SetNetHandler(this)` after `Init` | `m_NetMgr.m_pHandler = this` | ServerMgr.cpp |
| CServerMgr::TransferNetDriver | `SetMainDriver(pDriver)` | direct store | ServerMgr.cpp |
| CClientShell::Init | `SetNetHandler(this)` | direct store | ClientShell.cpp |
| CClientShell::Term | `IsConnected()`, `SetNetHandler(NULL)` | `m_Connections.GetSize() > 0`, direct store | ClientShell.cpp |
| LTClientDE::StartQuery / UpdateQuery / GetQueryResults / EndQuery | `GetMainDriver()` | `m_NetMgr.m_pMainDriver` | clientde_impl.cpp |
| CClientMgr::StartShell | `GetMainDriver()` x2 | `m_NetMgr.m_pMainDriver` x2 | ClientMgr.cpp |
| MyServerInterface::HostGame | `GetMainDriver()` (Mac adds CSAccess locking) | direct | server_interface.cpp (form open) |

### CPacket (packet.h)

Inline member set and order: L (packet.cpp emits them in one block). D has out-of-line copies of SetPacketID,
GetPacketID, ResetWrite, NumBytesWritten, NumBytesAvailableToWrite, NumBytesToRead, GetData and the typed wrappers.
B: the Client wrapper-signature family (docs/vc5_phase_model.md section 8).

## 7. Checkpoints

### N1: CNetMgr complete, unguarded (commit 0e088b0c)

The complete evidenced member set, J order, genuine LatentPacket / m_Latent / RateTracker::Update for every TU.
* Client 2067 -> 2057 RVAs (-6,768 B).
* Server 1470 -> 1463 (-3,341 B).
* Gains: ReallySendPacket, S_Net WriteType<DWORD>/<float> (linked), ci_FitPolyGrid, WriteHStringArgList,
  Server si_GetAttachedModelNodeTransform.
* Every changed object includes netmgr_lt1.h.

Windows of the N1 losers (`hdrwindows`, top = both domains, end = back end only, mod 16):

| function | module | window | domain |
|---|---|---|---|
| ftc_ProcessPacket | Client | +5..12 | front end |
| CheckUnguaranteedInternal | Server | +7..14 | front end |
| fts_ProcessPacket | Server | +9..14 | front end |
| sm_RestoreNextObject | Server | +5..12 | front end |
| OnSoundUpdatePacket | Server | +4..11 | front end |
| OnUpdatePacket / OnPacketGroupPacket (joint) | Client | +6..7 | front end |
| sm_AddOrQueueClientMessage | Client | +2..3 (end +3..4) | back end |
| MaybeCollideWorldModel | Client | +4 / +12 | both |

* A common shift of about +9..11 (mod 16) for the servermgr/netmgr group satisfies five of them at once.
* Unreachable in 0..63 at both positions: SoundBuffer Init/Reload, SoundInstance UpdateTimer, de_objects
  obj_SetupWorldModelTransform, s_client x3, LTClientDE::SendToServer, LTServerDE::SendToClient,
  SLMessageHelper::WriteHStringArgList, udp_BuildSockaddrFromString, Server ChangeObjectDimensions. These have
  wider windows (template-instance windows are 256 wide) or a non-count cause.

### P1: CPacket complete, unguarded (commit 3d3f6508, on N1)

The full L member set in L order for every TU; LMessageImpl::ReadStringPointer for every TU.
* vs N1: Client 2057 -> 2055 (+288 B); Server 1463 -> 1459.
* Recovered N1 losers: WriteEndUpdateInfo, OnUpdatePacket, SendToServer, MaybeCollideWorldModel,
  Server FillPacketFromInfo, OnSoundUpdatePacket, sm_RestoreNextObject, ChangeObjectDimensions.
* New gains: sm_FlushUpdate, VisitPVS, MoveAttachments, quat_ConvertFromMatrix.
* New losses: MoveObject (DoSolidBBoxCollision, Norm), impl_common (GetStandingOn, ic_InterpolateRotation,
  ic_UncompressRotation, quat_*), lmessage WriteHString, and the linked NumBytesToWrite / Insert copies.
* vs baseline: Client -12 RVAs (-6,480 B), Server -11 (-3,663 B).

### N2: CNetMgr accessor call forms (commit 78fbb53c, on P1)

The M call forms of section 6 (all but HostGame).
* `IsConnected` must return `BOOL`:
  * the Mac's BOOL is 8-bit (IsGroupPacket also truncates with `clrlwi r3,..,0x18`);
  * Blood II CClientShell::Term matches with an int BOOL and not with bool/char (`sbb/neg/test al`).

  CONFIRMED: `BOOL IsConnected() {return m_Connections > 0;}`, called by Term.
* vs P1: Client +1 (TransferNetDriver plus its Insert<CBaseDriver*> copy), no loss.

## 8. Further evidence notes

* Mac traceback coverage has gaps. Calls to targets without a traceback name show as `__sinit...+0x...`.
  Functions the port rewrote (protocol, endianness: `ReadFloat` x12 instead of `ReadRaw`, CSAccess locks,
  FillPacketFromInfo's vector writes) are not evidence for Blood II.
* Blood II images keep only the larger CPacket inline members out of line:
  * ReadType/WriteType/PopType templates;
  * NumBytesToWrite (Server 0xb204, Client 0x46210);
  * Init;
  * SmartPointer::operator=.

  One-line accessors are always inlined. Their B2 evidence is indirect: inline budget, counter windows, D.
* formdiff (Client, CPacket/CNetMgr only): 107 functions differ from M; Server: 75. Families: typed wrappers,
  accessors (GetLMessage, GetData, SetPacketID, ResetRead, GetPacketSender), structural differences (call
  counts), Mac-port artifacts.

### Group solver at N2 (hdrsolve over every TU that includes servermgr_lt1.h, top scans 0..63)

* Client.exe (47 TUs): shift 0 is best. The residual losers want different local offsets (ftclient, MoveObject
  and s_client +4; shellnet +1; slmessagehelper +43; SoundBuffer +49), so there is no common Client cause.
* Server.dll (28 TUs): shift **+11** is best (+806 B). At that shift every Server TU except five is fully
  satisfied (NetMgr, game_serialize, the drivers among them).
* Reading: the server compile of the shared group lacks about 11 (mod 16) numbers relative to the client
  compile. In a single header set, only content the two modules compile differently can do that. The S1
  variants test where it is.

### S1a: CServerMgr, CSoundTrack and MotionInfo complete and unguarded; CTUContextPad removed (on N2)

* Unguarded for every TU: LoadWorld, PreUpdateObjects, Listen, TransferNetDriver, GetLocalDriver, CSoundTrack
  IsTrackTime/IsDone (L weak), MotionInfo_t ctor, inline CServerMgr ctor/dtor.
* Removed: CTUContextPad, and ClientMgr.cpp's local copy of the header's MotionInfo_t inline.
* vs N2: Server +4 (+1,634 B: CheckUnguaranteedInternal, si_TiltToPlane, MoveAttachments, ftserv's linked
  NumBytesToWrite). Client -3 (-3,568 B: ReallySendPacket, CreateGroupPacket, MaybeCollideWorldModel,
  sm_FlushUpdate, ...). This is the direction the solver predicted: Server wanted more numbers, Client wanted none.

### S1b: local-driver API declarations under `#ifdef DE_CLIENT_COMPILE` (on S1a). FALSIFIED

* Client unchanged; Server -6 (CheckUnguaranteedInternal, si_AnyPointsOn*, sm_RestoreNextObject,
  OnSoundUpdatePacket, si_GetAttachedModelNodeTransform).
* The server compile wants these declarations, which agrees with L (the Linux server.dll defines them). The
  declarations are unconditional. Reverted.
* Open: the client compile is now about one shift away from its window. J's servermgr.h has
  `#ifdef DE_SERVER_COMPILE` members, a precedent for module-conditional class content.

## 9. Original header files (layer 2 evidence)

The Shogo 2.2 debug server.dll's ASSERT strings carry `__FILE__` of inline code. That gives genuine header
paths and spellings (D, Jan 1999):

| path (as spelled) | ours |
|---|---|
| `\Proj\De\NewNet\packet.h`, `C:\proj\DE\NewNet\Packet.h` | recon/libs/packet/packet.h |
| `C:\proj\DE\NewNet\netmgr.h`, `C:\proj\DE\NewNet\NetMgr.h` | include/managers/netmgr_lt1.h (plus an older draft DE/NewNet/netmgr.h) |
| `C:\proj\DE\MiniServ\SoundTrack.h` | CSoundTrack lives inside servermgr_lt1.h |
| `C:\proj\DE\MiniServ\s_object.h` / `s_Object.h` | DE/MiniServ/s_Object.h |
| `\Proj\De\Shared\refobj.h`, `objectmgr.h` / `ObjectMgr.h`, `nexus.h`, `impl_common.h`, `MoveObject.h` | various |
| `\Proj\De\Common\Matrix.h` | |
| `c:\proj\incs\../StdLith/DynArray.h`, `MultiLinkList.h`, `GoodLinkList.h`, `struct_bank.h`; `C:\proj\StdLith\DynArray.h` | recon/libs |

* Each spelling is the text of an `#include` line (VC5 builds `__FILE__` from it). Different TUs spelled the
  same header differently (`netmgr.h` / `NetMgr.h`, `packet.h` / `Packet.h`).
* StdLith headers were reached through a `c:\proj\incs` directory that includes `../StdLith/...`.
* servermgr.h has no ASSERT string (no asserting inline code), so its existence comes from J/A, not from D.

Consequences for the layer-2 work:
* CSoundTrack belongs in its own SoundTrack.h.
* CNetMgr belongs in NewNet/netmgr.h.
* Which TUs include which header is decided by evidence per TU (D/M link order, L weak-copy placement), not by
  the monolithic servermgr_lt1.h draft.

### P2: CPacket call forms (commit 9d4068cd, on S1a)

* `formapply` (typed wrappers) and `formaccess` (GetLMessage / GetData / SetPacketID / GetPacketSender)
  converted 81 sites in 18 TUs. A function was converted only when our calls plus the converted sites equal the
  Mac body's counts. Every converted function was re-checked by an /Ob0 compile.
* B falsified one Mac form. CLocalDriver::GetPacket keeps `m_Data.GetArray()`: Blood II calls the out-of-line
  CMoArray<BYTE>::GetArray there in both images. GetData() inlines it away and loses the function and the copy.
* vs S1a: Client +9 (+4,496 B), Server -3 (-262 B).

Running totals vs baseline (distinct strict RVAs):

| checkpoint | Client | Server |
|---|---|---|
| baseline (main 77f088e6) | 2067 | 1470 |
| N1 CNetMgr complete | 2057 | 1463 |
| P1 CPacket complete | 2055 | 1459 |
| N2 CNetMgr call forms | 2056 | 1459 |
| S1a CServerMgr complete, pad removed | 2053 | 1463 |
| P2 CPacket call forms | 2062 | 1460 |

At P2, 20 linked rows are strict that the baseline never had:
* Client: VisitPVS, TCPDriver::ReadInternalPacket, TransferNetDriver, sm_FlushUpdate, WriteObjectRemoves,
  sm_TellClientAboutFogLights, fts_AddFile, sm_SetPortalFlags, both StartHMessageWrite, LMessageImpl
  WriteWord/WriteFloat, quat_ConvertFromMatrix, Rotate_Init, the linked WriteType<DWORD> copy.
* Server: si_GetAttachedModelNodeTransform, si_TiltToPlane, _CVector::Cross.

About 34 linked rows of the baseline are lost. They cluster by TU:
* TUs with TU-local OURS context constructs (layer 4): impl_common (math-header include hypothesis),
  MoveObject (physics_lt.h include hypothesis), shellnet, s_client (OURS `sclient_WriteType` helper; M says
  WriteEndUpdateInfo calls WriteFloat/WriteWord), serverde_impl (SI* view types), lmessage (definition-order
  hypothesis), tcpdriver.
* TUs without such markers: de_objects, ftclient/ftserv, S_Net, NetMgr CreateGroupPacket, SoundBuffer,
  SoundInstance, visit_pvs. Candidates are the header artifacts not yet replaced (servermgr world views, the
  three clientmgr_lt1.h copies, CMoArray/_CVector/CGLinkedList call forms) or windows wider than 64
  (template instances, float constants: obj_SetupWorldModelTransform differs only in x87 constant stores).

Group solver at S1a:
* Server is best at shift 0. S1a's genuine CServerMgr members supplied the +11 the server compile lacked.
* Client's best uniform shift gains only about 1 KB and the residual offsets scatter.
* So the remaining misses are TU-local (layers 3-5), not one missing block of the shared group.

## 10. Construct status (after P2)

* **CONFIRMED (B plus period evidence):**
  * CNetMgr SetMainDriver (TransferNetDriver budget) and IsConnected returning `BOOL` (CClientShell::Term).
  * CPacket typed wrappers in ftc_ProcessPacket and the NetMgr functions.
  * The CPacketRef block form in ftc_ProcessPacket.
  * CLocalDriver::GetPacket's direct `m_Data.GetArray()`.
  * Header file names (D).
* **STRONG (L+M+J agree, consistent with B checkpoints):**
  * the complete CNetMgr and CPacket member sets with inline bodies;
  * GetMainDriver / SetNetHandler / GetAppGuid inlines;
  * CSoundTrack IsTrackTime/IsDone;
  * the CServerMgr local-driver declarations being unconditional (L server has them; S1b falsified the
    client-only variant);
  * the 81 P2 call forms.
* **HYPOTHESIS:**
  * declaration order inside the classes (J sections, L order);
  * CSoundTrack in its own SoundTrack.h;
  * the client-only content the Client windows still hint at.
* **ARTIFICIAL, removed on this branch:**
  * netmgr_lt1.h guards (__CLIENTDE_IMPL_CPP__, __NETMGR_DRIVER_CALLS__ blocks, __TCP_DRIVER_DECLS__,
    __NETMGR_SESSION_API__), the m_Latent_/LatentPacket stand-ins;
  * all packet.h member guards (7 macros);
  * CTUContextPad and the __SOUNDTRACK_ISDONE__, __SERVERMGR_IMPL__, __SERVERMGR_INLINES__,
    __SERVERMGR_LOCAL_DRIVER_API__ guards;
  * ClientMgr.cpp's local MotionInfo inline copy.
* **ARTIFICIAL, still present:**
  * servermgr_lt1.h world views (__CLIENTSHELL_WORLD__, __SHELLNET_WORLD__) and __CLIENTSHELL_METHODS__
    (MotionInfo etc.);
  * the clientmgr_lt1.h copies and their guards;
  * moveobject.h __MOVEOBJECT_CPP__ and Huffman.h;
  * 57 layout checks;
  * TU include-list hypotheses (dstream, MoveObject, SMoveAbstract, MemoryIO, impl_common);
  * serverde_impl view types, the s_client OURS helper, lmessage definition order;
  * now-inert `#define` lines in the TUs that defined removed guards.

### L4a/L4b: TU-local forms from the debug oracle

* `scripts/ddiff.py` is the D counterpart of formdiff. It compares our /Ob0 call lists with the Shogo 2.2 DEBUG
  bodies of the 553 Server functions that have a mapped debug sibling.
  * Unmapped debug callees (inline members have no release copy) are named by consensus alignment across all
    functions, which recovers WriteByte/WriteWord/WriteFloat, the SmartPointer operators, packet_Get, the CRT
    and others without a manual table.
  * Seed names verified from the debug bodies, using the Jan 1999 packet layout (m_DataLen +8, max +0xa,
    pos +0xc, m_Data +0x24): GetData 0x1a770, SetPacketID 0x1d5d0, ResetWrite 0x1d6b0, ResetRead 0x28dd0,
    NumBytesWritten 0x1d6e0, NumBytesAvailableToWrite 0x1d700, NumBytesToWrite 0x1d720, NumBytesToRead 0x1d7e0,
    WriteDWord 0x1d620.
  * Seeds override the release<->debug mapping: a low-confidence sibling had named ResetWrite as WriteType.
  * 250 of 553 mapped functions differ (CPacket 63, CMoArray 41, CNetMgr 24, ...). Many debug callees stay
    unnamed: statics that release inlines, template instances with one vote each.
* **L4a (s_client, commit 5c75b7f1).** WriteEndUpdateInfo, sm_FlushUpdate, sm_ProcessNagledPackets,
  sm_SendCompressionTables and sm_TellClientAboutSky take their D/M call forms. The OURS `sclient_WriteType`
  helper is gone.
  * WriteEndUpdateInfo and sm_ProcessNagledPackets now differ from native only in SIB order.
  * s_client's back-end window over 0..511 (step 2) is 512-periodic, consistent with the bit-8 model.
  * sm_FlushUpdate and sm_UpdateClientInWorld are lost and no uniform probe (top or end, 0..511) brings them
    back. Their decisions depend on the relative numbering of earlier functions' inline expansions. Expect them
    back only when the earlier s_client functions have their true forms.
* **L4b (DPlayDriver2).** ReceiveHost/ReceiveClient follow D 0x17d28 / 0x17f72:
  * `GetData()` at each use;
  * the system-message branch first;
  * the log before each re-fetch.

  This is the parked "native reloads m_Data.GetArray() after DebugOut" diagnosis, which the reload now matches.
  Diff ops went 26->22 (Server ReceiveHost), 20->21 and 13->14 (ReceiveClient). The remaining difference is
  frame layout: native reuses the incoming pPacket slot [ebp+8] for fromPlayer with a 0xc frame plus ebx;
  ours has a 0x10 frame. Still a statement/slot question.
* B checks for D's GetData: only CLocalDriver::GetPacket calls the out-of-line CMoArray<BYTE>::GetArray in
  Blood II, so that site keeps `m_Data.GetArray()`. Elsewhere GetArray is inlined and B cannot discriminate.
* **L4c (impl_common, commit after L4b).** The eight OURS `IC_CHECKOFFSET` layout checks are removed (the
  inventory now has to count any `*_CHECKOFFSET` macro, not only `LT1_`). Client -1 (quat_ConvertFromMatrix),
  Server +1 (quat_Slerp); both are copies of quat_lt1.h inlines.
  * Windows (0..255):
    * impl_common is the most count-sensitive TU seen so far: many x87 functions have windows only 4-16 wide.
    * GetStandingOn is strict at a top shift of 86..213 in BOTH modules, so it is a front-end deficit common to
      both compiles. impl_common declares OURS view structs (DObject, ModelInstance, AnimTracker, MainWorld,
      WorldPoly) where the original included the object, world and model headers, which are much larger.
  * Next for this TU (layer 2): include the genuine headers instead of views and measure whether the deficit
    closes.

### L4d..L4i: guards, copies and include path

| step | change | Client | Server |
|---|---|---|---|
| L4d | moveobject.h: MoveState complete for every includer (`__MOVEOBJECT_CPP__` and its byte stand-in removed) | 0 | +1 (si_AnyPointsOn* back) |
| L4e | Huffman::Decode under `#ifdef DE_CLIENT_COMPILE` (TU guard removed). Unconditional costs Server 3: the decoder exists only in Client.exe | +1 (+1,504 B) | 0 |
| L4f | the DemoMgr and C_Util private copies of clientmgr_lt1.h merged into the shared header and deleted. DemoMgr members per Blood II's DemoMgr.cpp and the M symbols; the copy's CClientShell::HandleDone was spurious; CClientMgr::UpdateFrameRate (M) | +1 (+704 B) | 0 |
| L4g | clientmgr_lt1.h member functions for every TU (`__CLIENTSHELL_METHODS__`, `__CLIENTDE_IMPL_CPP__` removed) | 0 (-608 B; CSoundBuffer::Init, CSoundInstance::UpdateTimer back) | 0 |
| L4i | one project-wide engine include path (44 per-TU lists removed) | 0 | 0 |

TU-context guards left: `__CLIENTMGR_IMPL__` (CClientMgr data-member views) and the servermgr_lt1.h world views
(`__CLIENTSHELL_WORLD__`, `__SHELLNET_WORLD__`).

**L4h attempt (kept as docs/header_patches/l4h_clientmgr_soundmgr_attempt.patch, not applied).** The genuine
clientmgr.h embeds CSoundMgr by value and includes soundmgr.h (J and A agree). Doing that exposes the next
category:

**Per-TU views of shared types.** 57 types are defined in more than one file (163 definitions,
build/multidef.py). Examples:
* Node_t x9 (the views disagree about +0x10: FastNode_t* vs Leaf*), FastNode_t x7, FileRef_t x7 (C_Util uses
  other member names), FileIdentifier_t x6, DObject x4;
* the CClientMgr views ×4;
* shellnet.cpp's `CSoundInstance` is a `Slot0()..SlotN()` vtable stand-in;
* SoundBuffer.cpp / SoundInstance.cpp repeat the classes of their own headers.

The genuine homes include heavy headers (our client_filemgr_lt1.h pulls `<windows.h>`, impl_common.h and more,
plus another layout check). So each unification moves many TUs' counts, and the include lists of the genuine
headers become the main unknown.

Plan for this phase (layer 2):
1. Fix each type's genuine home header from evidence: J/A file names, D assert paths, L/M emission placement.
2. Reconcile member layouts against B offsets. Each disagreement (Node_t +0x10) is a finding to settle.
3. Settle the genuine include list of each home header, separately from its content.
4. Replace views in TU clusters that share headers, measuring each cluster.

### L5a: client_filemgr.h, the first per-TU view cluster

* New `client_filemgr.h`:
  * typedef pairs FileRef_t/FileRef and FileIdentifier_t/FileIdentifier;
  * the public cf_* API with the client_filemgr.cpp parameter names;
  * includes dlink.h, de_file.h, basedefs_de.h.
* Fourteen consumers now include it instead of their private definitions (14 FileRef_t / FileIdentifier_t copies
  and 21 cf_ prototypes removed): render, clientde_impl, clientde_impl_sys, ClientShell, consolecommands,
  setupobject, shellnet, SoundBuffer, SoundInstance, ClientMgr, C_Util, particlesystem, sprite, dsys_interface.
* soundbuffer.h and the client_filemgr TU header include it. cf_OpenFileIdent takes the Mac name
  cf_OpenFileIdentifier; promotion will need an identity migration row.
* Conversion script: docs/header_patches/l5a_client_filemgr.py.
* vs L4i: Client -2 (-1,232 B: LTClientDE::SendToServer, cis_BackupSurface lost; shellnet's
  OnUpdatePacket/OnPacketGroupPacket swap again), Server unchanged.
* Cross-TU constraint: shellnet (joint window +13..14 mod 16) and clientde_impl_sys (cis_BackupSurface
  +3..6 mod 8) both fit the includers carrying 2..3 numbers too many.
  * Candidate genuine variants: no FileIdentifier alias; forward declarations the TUs already have; unnamed
    parameters in some prototypes.
  * Not chosen by window. To be decided by evidence or by the all-includer solver once more clusters are
    unified. SendToServer is not count-reachable in 0..63 (open).

### L5b..L5e: sound and client-manager cluster

| step | change | Client | Server |
|---|---|---|---|
| L5b | soundbuffer.h / soundinstance.h carry the measured members and methods; SoundBuffer.cpp and SoundInstance.cpp include them instead of pasted private copies | 0 | 0 |
| L5c | shellnet / ClientMgr use soundmgr.h instead of a CSoundMgr view and the `Slot0..11` CSoundInstance stand-in. soundmgr.h is made self-sufficient (object_bank.h, packet.h) | 0 (ClientMgr's linked Insert copy 0x102c0 back) | 0 |
| L5d | CClientMgr embeds CSoundMgr (clientmgr_lt1.h includes soundmgr.h, as J/A clientmgr.h do). `__CLIENTMGR_IMPL__` views gone: m_Models is a DLink, m_SharedTextureBank.Allocate()/Free() (M) | +1 (+1,984 B) | 0 |
| L5e | 33 inert TU `#define` lines removed | 0 | 0 |

State: Client 2061 / Server 1462 (baseline 2067 / 1470). TU-context guards: 2 macros
(`__CLIENTSHELL_WORLD__`, `__SHELLNET_WORLD__`), about 38 declarations, both in the world views of
servermgr_lt1.h. Next cluster: the world types (Node_t x9, FastNode_t x7, WorldBsp/MainWorld/WorldPoly x3) and
those views.

### File structure is visible to the counter (CONFIRMED 2026-10-15)

* Probe in s_client.cpp: one extra empty `#include` shifts every function's counter numbers by +1. A guarded
  header included twice also gives +1 in total, so the cost is per distinct file opened.
* Consequence: the number of genuine header files a TU opens is a measurable property, like its declarations.
  Our `_lt1` headers merge several original files, so every includer is a few numbers short, one per missing
  file.
* File-structure hypotheses (which files existed, which include which) can be tested by counts across all
  includers. Evidence for the file names: D assert paths (SoundTrack.h, objectmgr.h, netmgr.h, packet.h,
  refobj.h, nexus.h, impl_common.h, MoveObject.h, s_object.h, Matrix.h; StdLith via c:\proj\incs) and J/A
  include lists.
* Note `scripts/vc5phase.py calib` costs: add "distinct file +1".

### S2: servermgr_lt1.h split (commit after L5e)

* SoundTrack.h (CSoundData, InterLink, CSoundTrack; D path) and de_objects.h (SObjData, DObject, models, object
  instances; J name) are carved out verbatim.
* Effect = two more files for every includer: Client +3 (MaybeCollideWorldModel, OnFogLightPacket,
  OnPacketGroupPacket), Server -2 (si_AnyPointsOn*, si_GetAttachedModelNodeTransform, pv_ClipFront lost;
  sm_RestoreNextObject, OnSoundUpdatePacket gained).
* State: Client 2064 / Server 1460.

### S3, S4: more genuine files carved out of servermgr_lt1.h

| step | file (evidence) | Client | Server |
|---|---|---|---|
| S3 | objectmgr.h (D path) | +1 (+1,840 B: sm_UpdateClientInWorld) | -1 (obj_FindMinimumNode) |
| S4 | motion.h with MotionInfo's inline ctor (J servermgr.h / A clientmgr.h include it; B2 motion.cpp) | -2 (MaybeCollideWorldModel, OnUpdatePacket) | +2 (si_GetAttachedModelNodeTransform, obj_FindMinimumNode) |

Each split moves every includer by one file. With 16-wide windows, single steps oscillate. Steps are kept on
evidence and the windows are assessed on the cumulative structure (hdrsolve), not step by step.

**Node layout settled from B2.**
* Native FindPointInTree (Server 0x1d0b5) returns Node+0x10, tests flags at +0, reads the plane at +8 and the
  sides at +0x2c.
* de_mainworld stores the leaf at +0x10 and the fast node at +0x28.
* visit_pvs reads the request's view pointer as a leaf (m_nLists, m_pLists).
* So de_world_lt1.h's layout is genuine. The ServerMgr / s_client / MoveObject views (`FastNode_t *m_pFastNode`
  at +0x10) and VisitPVSRequest's `FastNode_t *m_pViewNode` are misreadings that happened to compile to the same
  code. FindPointInTree returns the leaf.

State: Client 2063 / Server 1461 (baseline 2067 / 1470). The L6a world-view unification attempt is shelved
(docs/header_patches/l6a_world_views_attempt.patch). It needs the object types visible to the world TUs, which
the de_objects.h split now allows.
