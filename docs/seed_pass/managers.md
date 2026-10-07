> Historical pass report. One-off helpers cited below were retired by the private workflow migration; recover them from commit 369fe26 for historical pass reproduction. Current builds and experiments use [WORKFLOW.md](../WORKFLOW.md).

# Seed-ancestry pass: client / server / network managers

Strand of the seed-ancestry work (docs/GOALS.md section 4 and the engine addendum: a descendant
implementation is a seed/hypothesis, the Blood II 2.1 shipping binary is the authority). Data:
`analysis/seed_pass/managers.json` (assembled by `scripts/seed_mgr_report.py`) and
`analysis/seed_pass/managers_map.json` (per seed function counterparts, `scripts/seed_mgr_map.py`).
Nothing under `recon/`, `recon/patches/`, `assets/` or existing scripts was modified; all staging work
is in `build/seedpass/managers/` (git-ignored), new helpers are `scripts/seed_mgr_*.py`. Addresses are
image RVAs (Server.dll base 0x10000000, Client.exe 0x400000). Atlas snapshot: `analysis/atlas.json` of
2026-10-06 16:19 (it already contains the Shogo Linux/Mac SIBLING_SYMBOL names of another strand).

## Result in one paragraph

**The managers are real seeds, and the closest one is AVP2-Reconstructed.** Back-evolving the seed
functions to LT1 gives **98 functions EXACT_MATCH in Server.dll (8,169 B) and 94 in Client.exe
(10,000 object bytes / 9,298 image bytes)** under strict verification (`scripts/engverify.py` logic:
every relocation, call, import, literal and data operand verified, bijective bindings, no conflicts with
the Server.dll worker's bindings), plus 6 functions proven NOT_LINKED in Client.exe and 1 function
8 bytes off (Client.exe sm_EndCachingFiles, register choice). The same source compiles to both modules
(Server.dll `/O1`, Client.exe `/O2`), so most functions are proven twice by two different code
generators. Groups closed: the **object-ID table** (allocate/free/create/find, ObjInfo resize, the
`CMoArray<DRecord>` instance and the `g_DLinkBank` static), the **update-frame / change-list** group, the
**server-app API** (`AddResources`, `SetGameInfo`, player list/boot, error string/code, `SetupGlobals`),
the **sound-data/sound-track** group, **object create/destroy/add/remove-from-world** (incl. the inline
`SetObjectChangeFlags`, `sm_DeleteObjectOfClass`), **caching**, **world run/end**, **auto-deactivation**,
the NetMgr **driver/service/session** group and its **guaranteed-packet queue lists**, and the client's
**error/command/object-map** (C_Util.cpp) and **shell/texture binding** (ClientMgr.cpp) groups. In
ServerMgr.cpp this is 55 of the 72 image functions of the TU window (5,419 of 11,357 B); the rest are the
large functions (Init, Term, Update, PreUpdateObjects, DoStartWorld, AddSound, CacheFile, ...). Atlas
effect: **2,745 B of CURRENTLY_UNRESOLVED** (Server 1,179 + Client 1,566) and 14,683 B of merely guided
code become strict once adopted. The layouts of **CServerMgr (52 fields), CNetMgr (13, complete 0xd4),
CClientMgr (11), SObjData (16, complete 0x4c), DObject (8), Client (9), CBaseConn (9), CSoundTrack (17)**
and helpers are recovered with offsets proven by matched code or by direct stores in CServerMgr::Init.

Reproduce:

```
python scripts/seed_mgr_build.py --pin        # compile build/seedpass/managers/src/*.cpp, strict verify -> status.json
python scripts/seed_mgr_layouts.py            # layout tables + compiler offset check -> evidence/layouts.json
python scripts/seed_mgr_fields.py Server.dll --propagate 0x4f5c0 --json build/seedpass/managers/evidence/servermgr_fields_Server.json
python scripts/seed_mgr_fields.py Client.exe --propagate 0x91728 --json build/seedpass/managers/evidence/servermgr_fields_Client.json
python scripts/seed_mgr_fields.py Client.exe --propagate 0x8f918 --json build/seedpass/managers/evidence/clientmgr_fields_Client.json
python scripts/seed_mgr_fntable.py            # ClientDE/ServerDE function tables vs AppHeaders -> evidence/fntables.json
python scripts/seed_mgr_map.py                # seed counterparts + similarity -> analysis/seed_pass/managers_map.json
python scripts/seed_mgr_report.py             # -> analysis/seed_pass/managers.json
```

Staging tree: `build/seedpass/managers/src/{ServerMgr.cpp, S_Object_ids.cpp, NetMgr.cpp, C_Util.cpp,
ClientMgr.cpp}`, layout drafts `build/seedpass/managers/layouts/{servermgr_lt1.h, netmgr_lt1.h,
clientmgr_lt1.h}`, expected RVAs/defines `build/seedpass/managers/manifest.json`,
`patched_misc/Dynarray.h` = released Misc/Dynarray.h + recon/patches/b2_21 0001+0002 (materialised by
the build script; the engine's CMoArray instances need the shipping revision too).

## 1. Candidate files: provenance and verdict

| file | provenance | CREATED / history | seed fns with B2 counterpart | B2 bytes covered (Server / Client) | strict here | mean source similarity to the strict LT1 body | verdict |
|---|---|---|---|---|---|---|---|
| AVP2 `src/server/servermgr.cpp` | lemiur/AVP2-Reconstructed 589e337 (LT2.2 lithtech.exe, byte-matched under VC6 by that project) | no header (reconstruction) | 53 / 85 | 9,646 / 11,238 | 42 / 40 | **0.898** | **primary seed** |
| AVP2 `src/kernel/net/netmgr.cpp` | same | - | 32 / 63 | 5,780 / 8,438 | 21 / 21 | **0.966** | primary seed (driver/service/session part) |
| AVP2 `src/client/cutil.cpp` | same | - | 12 / 32 | - / 1,326 | 7 | **0.960** | primary seed (C_Util.cpp) |
| AVP2 `src/client/clientmgr.cpp` | same | - | 28 / 52 | - / 6,759 | 10 | **0.964** | primary seed |
| AVP2 `src/client/cobject.cpp`, `src/kernel/net/packet.cpp`, `src/shared/impl_common.cpp` | same | - | 0 / 8; 1-2 / 10; 3 / 32 | small | 0 | - | not seeds for these strands (structure hints only) |
| Jupiter `runtime/server/src/servermgr.cpp` | jsj2008/lithtech 0eab182 (Jupiter Ex Build 69, claimed GPL, no licence file) | CREATED November 8 1996 | 51 / 76 | 9,716 / 11,639 | 41 / 35 | 0.767 | **real seed**: names, statement order, the server-app functions AVP2 lacks |
| Jupiter `runtime/kernel/net/src/netmgr.cpp` | same | (no header; rewrite) | 30 / 40 | 4,665 / 6,859 | 21 / 21 | 0.914 | seed only for the trivial driver/service functions; the packet core is a rewrite |
| Jupiter `runtime/client/src/clientmgr.cpp` | same | CREATED November 7 1996 | 22 / 65 | - / 5,112 | 10 | 0.869 | seed (TU location via `g_DLinkBank(64, 1024)`, names) |
| Jupiter `runtime/client/src/cobject.cpp` | same | - | 0 (holders only) | - | 0 | - | **not a seed** (no function bodies) |
| Johnson `Runtime/server/src/servermgr.cpp`, `kernel/net/src/netmgr.cpp`, `client/src/clientmgr.cpp` (+ `sys/`) | robertveloso/suddenattack_legacy 05ff49c (unclear provenance) | identical CREATED lines | = Jupiter (52, 30, 22) | = Jupiter | = Jupiter | 0.763 / 0.914 / 0.833-0.893 | **corroboration only**: textually a Jupiter derivative (first 400 lines of servermgr.cpp differ in 47 lines), so "same idiom in Jupiter and Johnson" is not independent evidence |

"Similarity" = token-sequence similarity (difflib ratio) of the seed body to the strictly matching LT1
body after mapping LT2+ spellings (LTLink->DLink, LTRESULT->DRESULT, LTNULL->NULL, ...; comments
dropped). Compiling the seed files themselves with VC5 is not feasible: AVP2 servermgr.cpp stops at
`__forceinline` (VC6) and WONAPI (`WONAuth/AuthContext.h`), Jupiter needs its interface-holder/STL tree;
the strict back-evolved compile is the measurement that matters (per-function counterparts and scores:
`managers_map.json`).

**AVP2 vs Jupiter (67 functions present in both and strictly reconstructed here): AVP2 is closer in 49,
Jupiter in 6, equal in 12; mean similarity 0.946 vs 0.818.** What AVP2 adds over Jupiter:
* the LT1 calling convention survives: `sm_*`/`cm_*` take `CServerMgr*`/`CClientMgr*` explicitly
  (Jupiter switched to `g_pServerMgr`); the C `ServerShellDE`-style call shapes; `CPacketRef` with
  AddRef/Release slots; `m_pChangeListHead` threaded through `sd->m_pChangeNext` (Jupiter: an LTList);
* **member order of CServerMgr, CNetMgr, CClientMgr, ServerData, CSoundTrack is the LT1 order** (Blood II
  offsets are AVP2's minus removed members - e.g. CSoundTrack identical up to +0x48), which turned
  "unknown offsets" into named, ordered fields;
* function order within servermgr.cpp equals Blood II's link order for 40+ functions (counterparts by
  order, not only by name);
* functions Jupiter lost: `sm_CheckObjectIntegrity`, `sm_ClearAutoDeactivate`, the deactivation
  callback, `HandleCommandChanges` (AVP2 `ProcessClientCommands`), `SetupGlobals`, the whole client
  object map (`cm_AddToObjectMap`...`cm_FindRecord`), `cm_ProcessError`, `ForwardCommandChanges`.

What only Jupiter (and Johnson) has: `GetNumClients`, `GetPlayerName`, `GetPlayerInfo`, `BootPlayer`,
`InternalGetPlayerName`, the `#ifdef DE_SERVER_COMPILE` placement of `g_DLinkBank`, and in
`sm_CreateServerData` the original **statement order** (AVP2's order fails in Client.exe `/O2`; Jupiter's
matches both modules). Neither seed has: `clienthack_TouchClientModels` (Mac Shogo symbol), the
`DE_ERROR`/`LT_ERROR` mix of the LT1 RETURN_ERROR strings, `CSoundData` flags, the LT1 caching code
without the default-model test, `w_DestroyWorld` instead of `m_World.Term()`.

**Does the pass reduce CURRENTLY_UNRESOLVED?** Yes, modestly in bytes (2,745 B now; the atlas had
already moved most of these functions to CONTEXT_GUIDED through sibling-symbol names), substantially in
quality: 17.4 KB of manager code moves from "named/guided" to strict, and the recovered layouts make
the rest of ServerMgr.cpp/NetMgr.cpp/ClientMgr.cpp implementation-guided rather than structural hints.
Implementation guidance vs structural hint, per file: AVP2 servermgr/netmgr/cutil/clientmgr =
implementation guidance (bodies transfer almost verbatim); Jupiter servermgr = implementation guidance
for the server-app functions and statement order, structural hint elsewhere; Jupiter netmgr = structural
hint except the driver/service/session functions; Jupiter/AVP2 cobject.cpp, AVP2 packet.cpp,
impl_common.cpp = structural hints only.

## 2. Strict results (EXACT_MATCH unless noted; RVAs Server.dll / Client.exe)

ServerMgr.cpp (`build/seedpass/managers/src/ServerMgr.cpp`, Blood II order; DE_SERVER_COMPILE defined for Server.dll only):

| group | functions (Server.dll RVA) | Client.exe |
|---|---|---|
| static init of `g_DLinkBank` | `$E4/$E1/$E3/$E2` 0x25d3a-0x25d70 | (defined in ClientMgr.cpp, see below) |
| object IDs | sm_AllocateID 0x25d71, sm_FreeID 0x25eb6, CServerMgr::ResizeUpdateInfos 0x270b8, sm_CreateNewID 0x27ff8, `CMoArray<DRecord_t>::Insert` 0x2887c, sb_Allocate 0x1a1c (COMDAT, already the worker's) | 0x55190, 0x55300, 0x56810, 0x57c60 (Insert inlined) |
| object lookups (S_Object.cpp slice) | sm_FindObject 0x1f726, sm_FindRecord 0x1f74d, sm_FindInFreeList 0x1f76b | 0x4cdb0, 0x4cde0, 0x4ce10 |
| server app API | _ServerStringWhine 0x2662c, AddResources 0x2663d, SetGameInfo 0x266b5, GetNumClients 0x266f7, GetPlayerName 0x266fe, GetPlayerInfo 0x26743, BootPlayer 0x267b0, SetupGlobals 0x26f9e, GetErrorCode 0x26fb1, GetErrorString 0x26fb5, InternalGetPlayerName 0x27ce2, sm_SetupError 0x2809e | 0x55b30, 0x55cf0, 0x55d90, NOT_LINKED x5, 0x566b0, NOT_LINKED, 0x566d0, NOT_LINKED, 0x57e50 |
| update frame | sm_ClearChangedObjectList 0x267f6, sm_ClearChangedSoundTrackList 0x26823, sm_FinishUpdateFrame 0x26a44, sm_UpdateClientStates 0x26a7c, sm_UpdateClientsInWorld 0x26aa7, sm_MergeClientChangeLists 0x26ad2, sm_RemoveAllObjectsFromWorld 0x265d2, s_DisassociateClientsFromObjects 0x27c58, HandleCommandChanges 0x27c90 | all in Client.exe (0x55ab0, 0x55de0, ...) |
| sounds | UpdateSounds 0x26b66, RemoveSounds 0x26ba0, CSoundTrack::Term 0x26c19 (inline; inlined in Client.exe), CSoundTrack::GetObject 0x1e573 (inline COMDAT of S_Net.cpp), FindSoundData 0x27eb9, GetSoundData 0x27edb, UntouchAllSoundData 0x2813d, sm_RemoveAllSounds 0x28158, sm_RemoveAllUnusedSoundData 0x28192, sm_RemoveAllUnusedSoundTracks 0x281da, sm_RemoveAllSoundInstances 0x2824e | yes |
| objects | sm_CreateServerData 0x27158, sm_DestroyServerData 0x2726c, sm_FreeObjectScript 0x27338, sm_AddObjectToWorld 0x2736a, sm_RemoveObjectFromWorld 0x27517, sm_CheckObjectIntegrity 0x280c6, SetObjectChangeFlags 0x1f0ad (inline, s_Object.h), sm_DeleteObjectOfClass 0x23c27 (inline), `ObjectBank<SObjData_t>::Allocate` 0x28964, `SObjData_t` deleting dtor 0x28974, `CPacketRef::operator=` 0xe1c2 | yes (inlines inlined) |
| caching / world | sm_StartCachingFiles 0x27690, sm_EndCachingFiles 0x276ee, sm_CacheEasyStuff 0x2779e, DoRunWorld 0x27ae7, DoEndWorld 0x27b67, sm_ClearAutoDeactivate 0x2828c, sm_ActivateObject 0x28367 | yes, except sm_EndCachingFiles (0x570b0: 8 bytes, eax/edx choice after the client-only call; 9 variants tried) |

NetMgr.cpp (`src/NetMgr.cpp`): ~CNetMgr 0x1872a, Init 0x18769, Term 0x187c1, InitDrivers 0x187ea,
TermDrivers 0x1880e, GetServiceList 0x18831, FreeServiceList 0x1885d, SelectService 0x1887f,
GetSessionName 0x188d8, SetSessionName 0x188fd, GetLocalIpAddress 0x18918, AddDriver 0x18db8,
RemoveDriver 0x18e50, Disconnect 0x18ea6, Start/EndGettingPackets 0x18f2f/0x18f33, IncRecvCounter
0x191a6, IncSendCounter 0x191d5, OnRecvGuaranteedPacket 0x19202, CheckGuaranteedInternal 0x19d74,
AddQueueToFreeList 0x19d79, SortPacketIntoList 0x19dbf, AddPacketToFreeList 0x19e17, FindFrameInList
0x19e7c, DeletePacketList 0x19f1d, SetAppGuid 0x19fe8, NetDebugOut 0x1a017, NetDebugOut2 0x1a06b,
`CMoArray<CBaseDriver*>::Insert` 0xa6e2 / `::Remove` 0xe900 / `CMoArray<..>::SetSize` 0xe9cd (two
instances folded by /OPT:ICF, verified as folded), `CGLinkedList<CQueuedPacket*>::AddTail/AddHead/RemoveAt`
COMDATs. Every non-template function is also EXACT in Client.exe (CheckGuaranteedInternal at 0x40fe0;
the template helpers are inlined there).

Client.exe only: C_Util.cpp (`src/C_Util.cpp`) cm_SetupError 0x1d90, cm_ProcessError 0x1dc0,
CClientMgr::ForwardCommandChanges 0x1f00, cm_AddToObjectMap 0x2380, cm_ClearObjectMapEntry 0x2410,
cm_FindObject 0x2450, cm_FindRecord 0x2480; ClientMgr.cpp (`src/ClientMgr.cpp`) `g_DLinkBank(64, 1024)`
static init 0xdf60-0xdfaf, GetSoundMgr 0xdfb0, GetMusicMgr 0xdfc0, OnEnterWorld 0xe480, OnExitWorld
0xe4a0, EndShell 0xea60, AppTermMusic 0xec00, BindClientShellWorlds 0xec10, UnbindClientShellWorlds
0xec30, BindSharedTextures 0xec40, UnbindSharedTextures 0xec90, TermConsole 0xed10, SetupGlobals
(our name; Mac order says ClientMgrEntry) 0xed20.

Not reconstructed (largest): CServerMgr::Init 0x25ee3 (1,079), Term 0x2631a (696), Update 0x26c3b (867),
PreUpdateObjects 0x26845 (511), DoStartWorld 0x27859 (654), AddSound 0x27cff (442), sm_CacheFile
0x2864e (460), LoadWorld 0x26fcc (236), sm_SetPortalFlags 0x283b6 (275), the vis-query group
(sm_PingObjectsFromObject 0x2830a, sm_IterateVisList 0x284c9, sm_SendToVisibleClients 0x28536,
sm_AddObjectsWithClients 0x285db, sm_SendClientInfo 0x28628), BPrint 0x27f6e, GetPacket/SetupPacket
0x2881a/0x2886c; NetMgr Update/BuildAckPacket/SendPacket/GetPacket/ReallySendPacket/
HandleReceivedPacket/CheckUnguaranteedInternal/New/DisconnectNotify/group packets; ClientMgr Init,
StartShell, Update, AppInitMusic, InitConsole, ~CClientMgr, cm_Render.

## 3. Back-evolution record (every edit relative to the seed)

All edits are in the staging sources' header comments and inline comments; summary:

* Types/spellings: LTLink/LTList -> DLink/DList (released dlink.h), LTRESULT/LT_OK -> DRESULT/DE_OK,
  LTObject -> DObject, ServerData -> SObjData_t, ObjectMapEntry/LTRecord -> DRecord_t, Client -> Client_t,
  UsedFile -> UsedFile_t (names: Shogo Linux/Mac SIBLING_SYMBOL types); `LT_MEM_TRACK_ALLOC` removed.
* Signatures: explicit `CServerMgr*` (AVP2 form) for every sm_ function; `HandleCommandChanges`,
  `sm_ActivateObject` names (SIBLING_SYMBOL) for AVP2's ProcessClientCommands / ActivateObjectCB.
* Removed later-generation code: ObjInfo send-time stamps (sm_AllocateID); `m_nSendPackets` resets
  (sm_UpdateClientsInWorld); change-list head resets (sm_FinishUpdateFrame); `m_wChangeFlags == 0` test
  (RemoveSounds); `IFLAG_OBJECTGOINGAWAY` test (SetObjectChangeFlags); `MID_ACTIVATING` and
  `BreakInterLinks` (sm_AddObjectToWorld / sm_RemoveObjectFromWorld); 4th link type (sm_DestroyServerData);
  default-model test and per-skin loop (sm_CacheEasyStuff, one skin in LT1); child-model refcounts
  (sm_EndCachingFiles); fragment groups (NetMgr); global send rate (IncSendCounter).
* Restored LT1 code (forced by the binary): `SetupGlobals()` at the start of AddResources/GetPlayerName/
  GetPlayerInfo; AddResources loads the server binaries; ID limit `m_nAllocatedIDs + 1 >= 0xFFFF0FFF`
  with `LT_ERROR` (present in 2.0/2.1, absent in the Shogo 2.2 beta debug build); `DE_ERROR` in
  sm_AllocateID; SetObjectChangeFlags feeds the change list only while `m_bTrackChanges && m_pWorld`;
  CSoundData touched = bit 0 of `m_dwFlags`; `w_DestroyWorld(m_pWorld)` and the `m_pWorld->+0x9c`
  virtual call in DoEndWorld; `clienthack_TouchClientModels()` under `#ifndef DE_SERVER_COMPILE`
  (Client.exe only); `g_DLinkBank` defined in ServerMgr.cpp only with DE_SERVER_COMPILE (Server.dll),
  in ClientMgr.cpp as `(64, 1024)` (Client.exe) - exactly Jupiter's placement; GetPing as direct field
  copy; driver `GetLocalIpAddress` returns DRESULT; `CheckGuaranteedInternal` returns BOOL (not DBOOL).
* Inline-ness (decided by the two code generators): CSoundTrack::Term, CSoundTrack::GetObject,
  SetObjectChangeFlags, sm_DeleteObjectOfClass, HasWorldModel, CPacketRef::operator= are header inlines
  (out-of-line COMDAT under /O1, inlined under /O2).
* Codegen-form choices found with `scripts/seed_mgr_try.py` (source spelling ours where several plausible
  forms exist): sm_FinishUpdateFrame holds `&m_RemovedObjectHead.m_pNext` in a local (5 other spellings
  differ); HandleCommandChanges reads `pCommands[i]` into a local; sm_EndCachingFiles uses a pListHead
  local; sm_StartCachingFiles keeps hElement in a local; sm_CreateServerData uses Jupiter's statement
  order; CSoundTrack::Term clears outside the if; GetPlayerName/GetPlayerInfo test `index <
  m_nElements` positively; AddResources returns `dResult == DE_OK` through a local.

## 4. Layouts (build/seedpass/managers/layouts/*.h; table with per-field provenance in managers.json `layouts`)

Every field carries its proof: **STRICT** = used by an EXACT_MATCH function compiled from the header,
**INIT** = written by a this-relative store in CServerMgr::Init/Term (offset certain, not yet a match),
**TRACK** = seen through a typed pointer by `scripts/seed_mgr_fields.py --propagate` (inter-procedural
type propagation from the pointer global; Server.dll 91 offsets, Client.exe copy 89, 75 in both).
Names: (S) Shogo Mac/Linux SIBLING_SYMBOL, (A) AVP2, (J) Jupiter, (R) released original, (ours).
`scripts/seed_mgr_layouts.py` compiles offsetof() for every documented member: 0 mismatches.

CServerMgr (size >= 0x820; vtable at +0 is CNetHandler's - Init stores `this` unadjusted in
`m_NetMgr.m_pHandler`; no second ILTSoundMgr vtable as in AVP2):
+0x04 m_SoundDataBank (StructBank, CSoundData 0x18) S - +0x20 m_SoundTrackBank (CSoundTrack 0x58) S -
+0x3c m_SoundDataList S - +0x4c m_SoundTrackList S - +0x5c m_LastErrorCode S - +0x60 m_ErrorString[301] S -
+0x190 m_State I - +0x194 m_ServerFlags T - +0x198 m_InternalFlags S - +0x19c m_pWorld (MainWorld_t*, LT1:
a pointer, AVP2: embedded MainWorld) S - +0x1a0 m_bTrackChanges S - +0x1e8 move-abstract object (new(8),
vtable 0x42bc0) I - +0x1f0 m_FrameTime I/T - +0x1f4 m_LastServerFPS S - +0x220 m_NetMgr (CNetMgr, 0xd4) S -
+0x2f4 m_Clients (DList) S - +0x32c message helper (SLMessageHelper ctor) I - +0x330/+0x338 packet
compression modules/compressors [2] I - +0x344 m_ClassMgr (0x34; m_pServerShell +0x14, m_ClassIndex
+0x2c) S - +0x378 m_pCurProps? I - +0x37c m_RemovedObjectHead S - +0x388 m_InterLinkBank I - +0x3a4
m_ClientStructNodeBank I - +0x3c0 m_FileIDInfoBank I - +0x3dc m_BankCAC I - +0x3f8 m_nObjInfos S -
+0x3fc m_nAllocatedIDs S - +0x400 m_hNameTable S - +0x404 m_FreeIDs S - +0x410 m_IDs S - +0x41c m_Objects S
- +0x42c m_ClientReferences S - +0x440 m_ObjectMap (CMoArray<DRecord_t>) S - +0x44c m_pChangeListHead S -
+0x450 m_ChangedSoundTrackHead S - +0x454 m_hModelTable S - +0x458/+0x45c/+0x460 cache list I/T - +0x464
m_pServerInterface (the ServerDE*; worker: m_pServerDE) I - +0x468 m_SkyDef (released SkyDef) I - +0x498
m_SkyObjects[30] I - +0x4d4/+0x4f0/+0x50c object list/link/server-event banks I - +0x528 m_SObjBank
(ObjectBank<SObjData_t>, 0x20 with NullCS) S - +0x548 m_ObjectMgr (0x218; m_ObjectLists[10] at +0x178)
S - +0x760 m_StringHolder I - +0x770 m_FileMgr S - +0x7ac m_pGameInfo S - +0x7b0 m_GameInfoLen S -
+0x7b4 m_ConsoleState I - +0x81c m_pServerAppHandler I/T.

CNetMgr (0xd4, complete): +0x00 m_Flags, +0x04 m_LatentPacketBank (ObjectBank, 0x20), +0x24
m_Connections (CMoArray<CBaseConn*>), +0x30 m_Drivers, +0x3c m_PlayerName[100], +0xa0 m_pHandler, +0xa4
free CQueuedPacket list (CGLinkedList), +0xac m_pCurPrefix, +0xb4 m_nGPacketBytes, +0xb8
m_nDroppedPackets, +0xbc m_fLastTime, +0xc0 m_guidApp, +0xd0 m_pMainDriver - all STRICT.
CBaseConn: +0x00/+0x0c/+0x18/+0x24 send BPS/PPS, recv BPS/PPS RateTrackers (0xc, total first), +0x30
m_pDriver, +0x3c queued-packet list, +0x60 m_ConnFlags, +0x6c ack frame, +0x8c ping. CBaseDriver: vtable
slots as the worker's draft (verified +0x00, +0x04, +0x14, +0x18, +0x38, +0x3c, +0x50, +0x5c), +0x48
m_pNetMgr. CQueuedPacket: CGLLNode, +0x08 data, +0x0c byte count, +0x18 frame.
SObjData_t (0x4c, complete): m_Links, m_hName, m_NextUpdate, m_fDeactivationTime, m_fDeactivateTimer,
m_pClient, m_pObject, m_pClass, m_pIDLink, m_SFXMsg (CPacketRef), m_pFile, m_pSkin, m_ListNode,
m_pChangeNext, m_ChangeFlags, m_NetFlags - AVP2's order minus 3 skins. DObject (sizeof 0x128; sd last at
+0x124): +0x00 world-tree DLink, +0x34 m_Attachments, +0x38 m_Pos, +0x60 m_Radius, +0x64, +0x68
m_ObjectID, +0x6e m_ObjectType, +0xdc m_InternalFlags. Client_t: +0x2c m_PacketBufs[2][2], +0x88
m_ObjInfos, +0xa0 m_Commands[2][255], +0x2a0 m_iCurCommands, +0x2a4 m_pObject, +0x2ac m_ClientID,
+0x2b0 m_State, +0x2bc m_Name, +0x2c0 m_ConnectionID. CSoundTrack (0x58): identical to AVP2 up to +0x48
(m_pIDLink, m_bRemove, m_pFile, m_pSoundData, times, m_nClientRefs, m_wChangeFlags, m_pChangedNext,
m_dwFlags, m_pInterLink, priority/radii/volume) then position +0x4c.
CClientMgr (Client.exe, g_pClientMgr 0x8f918): +0x12c m_pClientShell (ClientShellDE*), +0x130
m_ErrorString, +0x284 sound mgr, +0x8c8 music mgr, +0xa50 m_SharedTextures, +0xd2c m_ObjectMap (plain
DRecord array), +0xd30 m_ObjectMapSize, +0xda0 m_Commands[2][255], +0xfa0 m_iCurInputSlot, +0x1000
m_pCurShell, +0x109c m_DemoMgr; 45 further offsets in `evidence/clientmgr_fields_Client.json`.

Notes for the Server.dll worker (conflicts with recon/engine drafts, all proven by EXACT matches here):
1. `CSoundData+0x14` is a flags DWORD (bit 0 = touched; UntouchAllSoundData `and ~1`,
   sm_RemoveAllUnusedSoundData `test 1`), Jupiter `m_dwFlags` at the same offset - not `BOOL m_bTouched`
   (codegen-neutral for SoundData.cpp itself).
2. `CNetMgr` is 0xd4 bytes, not 0xe4: CServerMgr::m_Clients is at +0x2f4 = 0x220 + 0xd4.
3. `CBaseDriver::GetLocalIpAddress` returns DRESULT (DBOOL adds a `movsx`).
4. Server.dll defines `g_DLinkBank` in ServerMgr.cpp under a server-build macro (Jupiter: DE_SERVER_COMPILE);
   Client.exe defines it in ClientMgr.cpp with `(64, 1024)`.
5. `ObjectBank<T>` with NullCS is 0x20 bytes (the CS member pads), which places m_ObjectMgr at +0x548.

## 5. ClientDE / ServerDE function tables (coordinator request)

`scripts/seed_mgr_fntable.py` compiles offsetof() of every function-pointer member of the released
AppHeaders `ClientDE` / `ServerDE` with the Blood II toolchain and aligns the fill code: Client.exe
ClientDE filler 0x6e04-0x753c: 195 slots, anchored by 22 original RETURN_ERROR names (1 conflict:
slot FreeServiceList 0x6b80 prints "ClientDE::GetServiceList" - an original copy-paste, as
ServerDE::IsSoundDone printing GetSoundDuration); 26 targets previously unnamed (StartGame ...
GetMusicVolume, GetFileList, ReadConfigFile, ...). Server.dll ServerDE filler 0x22906-0x22cd5 and the
Client.exe local-server copy 0x4fe68-0x50237: 98 slots each, 12 anchors, no gaps (0 unnamed). Rows
(module, rva, size, name, signature, evidence_class `appheaders_fnptr_member`, confidence, slot) are in
`managers.json` `named_functions` together with the strict reconstructions of this pass
(`seed_pass_strict_reconstruction`); 45 rows differ from current atlas names (mostly the atlas carrying
an inner RETURN_ERROR or a library name, e.g. ClientDE::GetLightColor at 0xaa50 is labelled `_strftime`).

## 6. Recommended adoption order (Server.dll / Client.exe reconstruction)

1. **S_Object.cpp slice + s_Object.h inlines** (sm_FindObject/FindRecord/FindInFreeList,
   SetObjectChangeFlags, sm_DeleteObjectOfClass) - tiny, used by everything.
2. **ServerMgr.cpp**: adopt the staging TU as the start of `recon/engine/DE/MiniServ/ServerMgr.cpp` and
   merge `servermgr_lt1.h` into the worker's `ServerMgr.h` (no offset conflicts; the worker's header has
   6 members, this draft 52). Then reconstruct Init/Term next: their stores already map every field
   (INIT evidence), so they are mostly mechanical.
3. **NetMgr.cpp** driver/service/session + queue-list slice (fix CNetMgr size first), then
   NewConnectionNotify/DisconnectNotify/SendPacket from AVP2.
4. **Client.exe**: C_Util.cpp and ClientMgr.cpp slices (Client-only flags /O2), then CClientMgr::Init /
   StartShell / Update with AVP2 clientmgr.cpp as the seed.
5. Large remainder by seed strength: AVP2 bodies first (DoStartWorld, Update, PreUpdateObjects,
   AddSound, CacheFile, vis-query group), Jupiter only for functions AVP2 lacks.

## 7. Tools added

`scripts/seed_mgr_dis.py` (annotated disassembly, any PE), `seed_mgr_fields.py` (displacement search;
inter-procedural pointer-type propagation with CFG dataflow), `seed_mgr_build.py` (staging build +
strict verify + `--pin`), `seed_mgr_try.py` (source-variant search per function), `seed_mgr_map.py`
(seed counterparts + similarity), `seed_mgr_layouts.py` (layout table + compiled offset check),
`seed_mgr_fntable.py` (AppHeaders function-table alignment), `seed_mgr_report.py` (managers.json).
