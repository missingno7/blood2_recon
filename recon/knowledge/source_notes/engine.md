# Engine and driver reconstruction notes

Comments moved out of the sources on 2026-12-21, one section per file. Line numbers refer to revision `1ef5e2cfc`. The renames
with their evidence are in engine_renames.tsv, named constants in engine_constants.tsv, proposals for function names (not
applied, because a function's name is its identity) in engine_function_name_proposals.tsv.

## src/engine/client/clientmgr_lt1.h


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   [STRICT fn] offset used by a strictly matched function compiled from this header (Client.exe /O2)

// slot 0 [STRICT cm_ProcessError, EndShell]

// +0xac [STRICT CSoundMgr::Update; shellnet ReadPlaySound: listener position] (A,J) name

// 0x1f00 [STRICT] (S) name

// 0xe480 [STRICT] (S)

// 0xe4a0 [STRICT] (S)

// 0xea60 [STRICT] (S)

// 0xec00 [STRICT] (S)

// 0xec10 [STRICT] (S)

// 0xec30 [STRICT] (S)

// 0xec40 [STRICT] (S)

// 0xec90 [STRICT] (S)

// 0xed10 [STRICT] (S)

// 0xed20 [STRICT] (ours; Mac order: ClientMgrEntry)

// +0x004 ClientDE* [STRICT dsi_InitClientShellDE: CreateClientShell arg] (A)

// +0x124 [STRICT dsi_InitClientShellDE: cres.dll; ci_FormatString] (A,J)

// +0x128 [STRICT dsi_InitClientShellDE: cshell.dll] (A,J)

// +0x12c [STRICT cm_ProcessError, ForwardCommandChanges] (A)

// +0x130 [STRICT cm_SetupError] (A)

// +0x284 [STRICT GetSoundMgr] CSoundMgr (S type name)

// +0x8c8 [STRICT GetMusicMgr] (A) m_MusicMgr: SMusicMgr (musicmgr.h, 0x6c bytes)

// +0xa50 [STRICT BindSharedTextures] (A)

// +0xd2c [STRICT cm_AddToObjectMap .. cm_FindRecord] (A)

// +0xd30 [STRICT] (A)

// +0xda0 [STRICT ForwardCommandChanges] (A)

// +0xfa0 [STRICT ForwardCommandChanges] (A)

// +0x1000 [STRICT cm_ProcessError] (A)

// +0x1044 [STRICT _GetOrCopyClientFile; ci_GetFileList] (A,J); type name (S)

// +0x109c [STRICT EndShell] (A)

// Client.exe 0x8f918 [STRICT SetupGlobals] (J,A) name

// Client.exe 0x90044 [STRICT SetupGlobals] (ours)

// 0xdfb0 [STRICT] (S)

// 0xdfc0 [STRICT] (S)

// Client.exe 0x8f8f8 [STRICT ClientMgr.cpp $E] (J)

```




### history paragraphs



```text

                                    //   declarations move the declaration-count windows of the other TUs




```




### final comment history



```text

// clientmgr_lt1.h -- CClientMgr layout draft (LithTech 1.0, Blood II 2.1 Client.exe).

// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original

```




### header review



```text

// Monolith source. Staging only (build/seedpass/managers). Provenance tags as in servermgr_lt1.h:

    struct MainWorld_t* GetWorld()  {return m_pWorld;}             // (A) inline [shellnet: inline budget]

```




### provenance/history separation



```text

                                                                               // inline SetupError (the declaration below is


                                                                               // kept: shellnet OnPacketGroupPacket's operand


                                                                               // order follows the declaration count)




// RECONSTRUCTED HEADER -- Blood II reconstruction project, seed pass "managers"; NOT original

DRESULT     cm_SetupError(CClientMgr *pClientMgr, DRESULT theError, ...);      // 0x1d90 (S); declared here for the

```





## src/engine/client/demo/clientmgr_lt1.h


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   [STRICT fn] offset used by a strictly matched function compiled from this header (Client.exe /O2)

// slot 0 [STRICT cm_ProcessError, EndShell]

// +0xac [STRICT CSoundMgr::Update; shellnet ReadPlaySound: listener position] (A,J) name

// 0x1f00 [STRICT] (S) name

// 0xe480 [STRICT] (S)

// 0xe4a0 [STRICT] (S)

// 0xea60 [STRICT] (S)

// 0xec00 [STRICT] (S)

// 0xec10 [STRICT] (S)

// 0xec30 [STRICT] (S)

// 0xec40 [STRICT] (S)

// 0xec90 [STRICT] (S)

// 0xed10 [STRICT] (S)

// 0xed20 [STRICT] (ours; Mac order: ClientMgrEntry)

// +0x004 ClientDE* [STRICT dsi_InitClientShellDE: CreateClientShell arg] (A)

// +0x124 [STRICT dsi_InitClientShellDE: cres.dll; ci_FormatString] (A,J)

// +0x128 [STRICT dsi_InitClientShellDE: cshell.dll] (A,J)

// +0x12c [STRICT cm_ProcessError, ForwardCommandChanges] (A)

// +0x130 [STRICT cm_SetupError] (A)

// +0x284 [STRICT GetSoundMgr] CSoundMgr (S type name)

// +0x8c8 [STRICT GetMusicMgr] (A) m_MusicMgr: SMusicMgr (musicmgr.h, 0x6c bytes)

// +0xa50 [STRICT BindSharedTextures] (A)

// +0xd2c [STRICT cm_AddToObjectMap .. cm_FindRecord] (A)

// +0xd30 [STRICT] (A)

// +0xda0 [STRICT ForwardCommandChanges] (A)

// +0xfa0 [STRICT ForwardCommandChanges] (A)

// +0x1000 [STRICT cm_ProcessError] (A)

// +0x1044 [STRICT _GetOrCopyClientFile; ci_GetFileList] (A,J); type name (S)

// +0x109c [STRICT EndShell] (A)

// Client.exe 0x8f918 [STRICT SetupGlobals] (J,A) name

// Client.exe 0x90044 [STRICT SetupGlobals] (ours)

// 0xdfb0 [STRICT] (S)

// 0xdfc0 [STRICT] (S)

// Client.exe 0x8f8f8 [STRICT ClientMgr.cpp $E] (J)

```




### final comment history



```text

// clientmgr_lt1.h -- CClientMgr layout draft (LithTech 1.0, Blood II 2.1 Client.exe).

// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original

```




### header review



```text

// Monolith source. Staging only (build/seedpass/managers). Provenance tags as in servermgr_lt1.h:

    struct MainWorld_t* GetWorld()  {return m_pWorld;}             // (A) inline [shellnet: inline budget]

```




### provenance/history separation



```text

                                                                               // inline SetupError (the declaration below is


                                                                               // kept: shellnet OnPacketGroupPacket's operand


                                                                               // order follows the declaration count)




// RECONSTRUCTED HEADER -- Blood II reconstruction project, seed pass "managers"; NOT original

DRESULT     cm_SetupError(CClientMgr *pClientMgr, DRESULT theError, ...);      // 0x1d90 (S); declared here for the

```





## src/engine/client/ClientMgr.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### provenance/history separation



```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.

```





## src/engine/client/C_Util.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### header review



```text

            // OURS form: if/else texture store (measured: the ?: spelling is not strict).

```




### provenance/history separation



```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.

```





## src/engine/console/consolecommands.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### history paragraphs



```text

// OUR candidate body for the existing Scale callback registration.

```




### header review



```text

// attribution remains uncertain; strict proof is recorded per image in the ledger.

```





## src/engine/rendering/render.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### final comment history



```text

// Candidate Render.cpp fragment from the LT1 sys-cache initialization in AVP2/Jupiter.

```




### header review



```text

// Blood II target layout and owner are hypotheses; the routine is independently strict-matched.

```





## src/engine/networking/netmgr_lt1.h


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### comment audit



Moved history and original evidence annotations (verbatim):



```text

// +0x2f4 [STRICT GetNumClients etc.] -- the worker's draft pads CNetMgr to 0xe4, which would overlap

// inline, defined in LocalDriver.cpp (A body) [STRICT CLocalDriver::CLocalDriver]

// +0x00 [STRICT RemoveDriver; inline: ~CLocalDriver]

// +0x04 [STRICT AddDriver]; pure: B2.1 vtable slot = _purecall

// void [STRICT default 0x8ec1 `ret 4`]

// +0x14 [STRICT]

// +0x18 [STRICT]

// +0x38 [STRICT]

// +0x3c [STRICT]

// +0x5c [STRICT CNetMgr::Disconnect; void: CLocalDriver::Disconnect]

// BOOL [STRICT CLocalDriver::GetPacket `push 1; pop eax`]

// +0x04 [STRICT CLocalDriver::Init strcpy "local"] (A)

// +0x44 [STRICT engine strand MyServerInterface::SendTo] NETDRIVER_ (ours)

// +0x48 [STRICT AddDriver] (A,J)

// +0x4c [STRICT CLocalDriver::CLocalDriver] (A)

// +0x04 [STRICT SelectService] (A)

// ratetracker.cpp (Server.dll 0x1b411) [STRICT CBaseConn::CBaseConn]

// (A) [STRICT IsClientInTrouble]

// +0x00 [STRICT IncRecvCounter, IncSendCounter] (A)

// +0x04 [STRICT IsClientInTrouble] (A)

// Server.dll 0x1858d (NetMgr.cpp; out of line [STRICT LocalDriver.cpp calls])

// +0x00 [STRICT IncSendCounter] (A)

// +0x0c [STRICT IncSendCounter] (A)

// +0x18 [STRICT IncRecvCounter] (A)

// +0x24 [STRICT IncRecvCounter] (A)

// +0x30 [STRICT CNetMgr::Disconnect] (A)

// +0x34 [STRICT IsClientInTrouble] (A m_SendQueue)

// +0x3c [STRICT OnRecvGuaranteedPacket] (ours)

// +0x44 [STRICT ~CBaseConn: GDeleteAndRemoveElementsOB] (A)

// +0x4c [STRICT ~CBaseConn: DeletePacketList] (name ours)

// +0x54 [STRICT CBaseConn::CBaseConn = 0] (A m_Unknown64)

// +0x58 [STRICT CBaseConn::CBaseConn = 0] (A m_Unknown68)

// +0x5c [STRICT CNetMgr::NewConnectionNotify = 0] (A m_Unknown6C)

// +0x60 [STRICT NetDebugOut2] CONNFLAG_ (A,J)

// +0x64 [STRICT ~CBaseConn "total sent"] (A)

// +0x68 [STRICT ~CBaseConn "resent"] (A)

// +0x6c [STRICT OnRecvGuaranteedPacket] (ours)

// +0x70 [STRICT CNetMgr::NewConnectionNotify] (A)

// +0x74 [STRICT CNetMgr::NewConnectionNotify] (A)

// +0x78 [STRICT CNetMgr::NewConnectionNotify] (A)

// +0x7c [STRICT CNetMgr::HandleReceivedPacket] (A)

// +0x84 [STRICT CNetMgr::NewConnectionNotify] (A)

// +0x88 [STRICT CBaseConn::IsInTrouble] (A)

// +0x8c [STRICT CServerMgr::GetPlayerInfo] (ours; Jupiter GetPing())

// +0x90 [STRICT CBaseConn::CBaseConn: Counter(0); BuildAckPacket] (A)

// +0x98 [STRICT CNetMgr::NewConnectionNotify] (A)

// +0x9c [STRICT BuildAckPacket] (A)

// sizeof 0xa0 [STRICT CLocalDriver::DoConnection new]

// [STRICT NetDebugOut2] (A,J)

// [STRICT CNetMgr::GetPacket: 6-byte header] (A)

// [STRICT CNetMgr::Update] (A)

// [STRICT CNetMgr::Update] (A)

// [STRICT CNetMgr::Update] (A)

// +0x08 [STRICT DeletePacketList] (ours)

// +0x0c [STRICT DeletePacketList, AddPacketToFreeList] (ours)

// +0x10 [STRICT AddPacketToFreeList = 0] (data length: ResendConnQueues)

// +0x18 [STRICT SortPacketIntoList, FindFrameInList] (ours)

// +0x1c; sizeof 0x20 [STRICT GetFreeQueuedPacket: new 0x20, = 0]

// 0x68, 0x20)]; the CPacket at +0xc [STRICT ObjectBank<LatentPacket>::Allocate / ~LatentPacket].

// (A) [STRICT CBaseConn::m_Latent list node at +0]

// +0x08 [STRICT LagOrSend = 0.0f] (A)

// [STRICT StartGettingPackets] (A,J)

// 0x186d2 (S) [STRICT CServerMgr ctor calls it]

// 0x1872a [STRICT]

// 0x18769 [STRICT] (S)

// 0x187c1 [STRICT] (S)

// 0x187ea [STRICT] (S)

// 0x1880e [STRICT] (S)

// 0x18831 [STRICT] (S)

// 0x1885d [STRICT] (S)

// 0x1887f [STRICT] (S)

// 0x188d8 [STRICT] (S)

// 0x188fd [STRICT] (S)

// 0x18918 [STRICT] (S)

// 0x18db8 [STRICT] (S)

// 0x18e50 [STRICT] (S)

// 0x18ea6 [STRICT] (S)

// 0x1921e (S) [STRICT CLocalDriver::Update test eax]

// 0x18f2f [STRICT] (S)

// 0x18f33 [STRICT] (S)

// 0x191a6 [STRICT] (S)

// 0x191d5 [STRICT] (S)

// 0x19202 [STRICT] (S)

// 0x19d74 [STRICT] (S)

// 0x19d79 [STRICT] (S)

// 0x19fe8 [STRICT] (S)

// 0x1a017 [STRICT] (S)

// +0x00 [STRICT StartGettingPackets] NETMGR_ (A,J)

// +0x04 [STRICT Init: SetCacheSize(256); ~CNetMgr] (A) (0x20 with NullCS)

// +0x24 [STRICT ~CNetMgr] (A,J)

// +0x30 [STRICT] (A,J,W)

// +0x3c [STRICT Init] (A)

// +0xa0 [STRICT Term; CServerMgr::Init stores 'this'] (J)

// +0xa4 [STRICT ~CNetMgr, Term] (ours; CQueuedPacket (S))

// +0xac [STRICT Init, NetDebugOut] (A)

// +0xb0 [STRICT CNetMgr::CNetMgr = 0.0f] (A)

// +0xb4 [STRICT Init, Term] (A) (LT1 meaning: queued bytes?)

// +0xb8 [STRICT Init] (A)

// +0xbc [STRICT Init] (A)

// +0xc0 [STRICT SetAppGuid] (A) (W: m_AppGuid)

// +0xd0 [STRICT] (A,J,W)

```




### history paragraphs



```text

                                                    // CGLinkedList<LatentPacket*> here costs Server.dll serverde_impl


                                                    // si_AnyPointsOn* and Client.exe S_Net CMoArray<BYTE>::Insert


                                                    // (declaration-count windows; LOG.md wave 4); only NetMgr.cpp uses it




                                // (LocalDriver.cpp): two more member declarations here cost Server.dll


                                // serverde_impl si_AnyPointsOn* or Client.exe S_Net CMoArray<BYTE>::Insert


                                // (declaration-count windows; recon/engine/LOG.md wave 4)




// +0x50 [STRICT: returns DRESULT, not DBOOL as in (W)]

// (S) name: a packet held back by the latency simulation; 0x68 bytes [STRICT CNetMgr::CNetMgr sb_Init(bank,

```




### final comment history



```text

// netmgr_lt1.h -- CNetMgr / CBaseDriver / CBaseConn layout draft (LithTech 1.0 "NewNet",

// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original

// Monolith source. Staging only. Tags as in servermgr_lt1.h; (W) = the Server.dll worker's

// +0x2f4 (GetNumClients etc.) -- the worker's draft pads CNetMgr to 0xe4, which would overlap

```




### header review



```text

    DGUID*      GetAppGuid()        {return &m_guidApp;}            // (S) inline [ClientShell.cpp CreateServerMgr: inline budget]

// Monolith source. Staging only. Tags as in servermgr_lt1.h; (W) = the Server.dll reconstructed

```




### provenance/history separation



```text

// CNetMgr is 0xd4 bytes: it is embedded in CServerMgr at +0x220 and CServerMgr::m_Clients follows at


// +0x2f4 (GetNumClients etc.) -- the reconstructed draft pads CNetMgr to 0xe4, which would overlap


// m_Clients; +0xd0 m_pMainDriver is its last member.




// RECONSTRUCTED HEADER -- Blood II reconstruction project, seed pass "managers"; NOT original

#include "counter.h"             // worker's recon/engine/DE/win/counter.h (Counter::CountMS)

```





## src/engine/networking/NetMgr.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Server.dll 0x48c44 (name ours) [STRICT HandleReceivedPacket: forces an ack]

// Server.dll 0x48c48 (name ours) [STRICT ReallySendPacket]

// Server.dll 0x48c4c (name ours) [STRICT CheckUnguaranteedInternal]

// CPacket::m_ErrorFlags (A) names; values [STRICT ReallySendPacket]

// return, scheduled into the preceding code [STRICT].

```




### provenance/history separation



```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.

```





## src/engine/server/ServerMgr.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



No history removed.




### history paragraphs



```text




	// Remove the objects that were waiting to go away.


    // Codegen form (ours): only a pointer to m_pNext held across the loop reproduces 2.1's register


    // assignment (edi = &head.m_pNext, ebx = &head); five plainer spellings differ (seed_mgr_try.py).




```




### header review



```text

// ServerMgr.cpp -- the server manager (C:\proj\DE\MiniServ\ServerMgr.cpp), staging reconstruction.

```




### provenance/history separation



```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.

```





## src/engine/input/input.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// Verification: Client.exe input_Init EXACT_MATCH at 0x2c940 and input_IsInitted EXACT_MATCH at 0x2ca70. Server.dll does not compile this TU.

// The accepted OURS InputMgr tag at 0x2c8e0 is the console-variable node in the

// AVP2 ancestry, not the public interface table. Preserve its ledger identity.

```




### history paragraphs



```text

// PRIVATE WORKER FRAGMENT -- bounded Blood II input.cpp recovery.

```





## src/engine/networking/DPlayDriver2.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// changing it shifts the count context of every consumer (search 20261031T184014815066Z).

// Seed: none; licence n/a. Verification: strict whole-module builds for emitted defaults.

// This private experiment uses own text derived from the Blood II Server.dll CLocalDriver vtable

```




### history paragraphs



```text




// Native NetSession-derived record. NetSession::NetSession calls its released


// Clear() implementation; the extension fields have no additional state here.


// OURS: the constructors, destructors, Reset and InitializeFields below are inline members, as the


// native code shows: Client /O2 expands them in dp2_CreateDriver (0x1ea80, where the per-caller inline


// budget leaves Reset a call), AddSession, Init and two scalar deleting destructors, while Server /O1


// keeps out-of-line copies (compiler_kb VC5-INL-05).




```




### header review



```text

// to existing released declarations. Static-only reconstruction; no exact-codegen claim.

```




### ours_playerIDa0 evidence



```cpp

DPID ours_playerIDa0;

if(ours_connections1168[i]->ours_playerIDa0 == playerID)

ours_directPlay3_117c->DestroyPlayer(pDPlayConn->ours_playerIDa0);

pDPlayConn->ours_playerIDa0,

pConnection->ours_playerIDa0 = pCreated->dpId;

pConnection->ours_playerIDa0 = ours_serverPlayer11b8;

```




### ours_name08 evidence



```cpp

OursDPlayService() { ours_name08[0]=0; }

virtual ~OursDPlayService() { ours_name08[0] = 0; }

char ours_name08[128];

strcpy(ours_name08, name);

strcpy(out->m_sName, ours_name08);

```




### ours_guid88 evidence



```cpp

GUID ours_guid88;

memcpy(&ours_guid88, guid, sizeof(GUID));

memcpy(&out->m_guidService, &ours_guid88, sizeof(GUID));

return memcmp(&ours_guid88, &DPSPGUID_TCPIP, sizeof(GUID)) == 0;

driver->SaveProviderGuid(&service->ours_guid88);

GUID *guid = &service->ours_guid88;

```




### ours_owner109c evidence



```cpp

CDPlayDriver2 *ours_owner109c;

ours_owner109c = owner;

```




### ours_desc10a0 evidence



```cpp

DPSESSIONDESC2 ours_desc10a0;

memset(&ours_desc10a0, 0, 0x50);

memcpy(&ours_desc10a0, pSource, 0x50);

ours_desc10a0.dwSize = 0x50;

ours_desc10a0.lpszSessionNameA = 0;

ours_desc10a0.lpszPasswordA = 0;

ours_desc10a0.lpszSessionNameA = new char[strlen(pSource->lpszSessionNameA) + 8];

strcpy(ours_desc10a0.lpszSessionNameA, pSource->lpszSessionNameA);

ours_desc10a0.lpszPasswordA = new char[strlen(pSource->lpszPasswordA) + 8];

strcpy(ours_desc10a0.lpszPasswordA, pSource->lpszPasswordA);

const char *sourceName = pSource->ours_desc10a0.lpszSessionNameA;

ours_desc10a0.lpszSessionNameA = new char[bytes];

strcpy(ours_desc10a0.lpszSessionNameA, sourceName);

const char *sourcePassword = pSource->ours_desc10a0.lpszPasswordA;

ours_desc10a0.lpszPasswordA = new char[bytes];

strcpy(ours_desc10a0.lpszPasswordA, sourcePassword);

if (ours_desc10a0.lpszSessionNameA) {

delete [] ours_desc10a0.lpszSessionNameA;

ours_desc10a0.lpszSessionNameA = 0;

if (ours_desc10a0.lpszPasswordA) {

delete [] ours_desc10a0.lpszPasswordA;

ours_desc10a0.lpszPasswordA = 0;

ours_desc10a0.dwSize = 0;

if (ours_desc10a0.lpszSessionNameA) {

delete [] ours_desc10a0.lpszSessionNameA;

ours_desc10a0.lpszSessionNameA = 0;

ours_desc10a0.lpszSessionNameA = new char[bytes];

strcpy(ours_desc10a0.lpszSessionNameA, pName);

pOutput->m_dwMaxPlayers = ours_desc10a0.dwMaxPlayers;

pOutput->m_dwCurPlayers = ours_desc10a0.dwCurrentPlayers;

memcpy(&pOutput->m_guidApp, &ours_desc10a0.guidApplication, sizeof(GUID));

memcpy(&pOutput->m_guidInst, &ours_desc10a0.guidInstance, sizeof(GUID));

if (ours_desc10a0.lpszSessionNameA) {

strncpy(pOutput->m_sName, ours_desc10a0.lpszSessionNameA, 0xfff);

if (ours_desc10a0.lpszPasswordA) {

strncpy(pOutput->m_sPassword, ours_desc10a0.lpszPasswordA, 0x3f);

result = ours_directPlay3_117c->Open(&session->ours_desc10a0, DPOPEN_JOIN);

&ours_currentSession5c.ours_desc10a0, 0);

if ((unsigned long)strlen(ours_currentSession5c.ours_desc10a0.lpszSessionNameA) >= maxLen)

strcpy(out, ours_currentSession5c.ours_desc10a0.lpszSessionNameA);

```




### ours_sessions50 evidence



```cpp

CMoArray<OursDPlaySession *> ours_sessions50;

ours_sessions50(),

DeleteAndClearArray(ours_sessions50);

DeleteAndClearArray(ours_sessions50);   // Dynarray.h template; native Server out-of-line copy 0xa78e

return ours_sessions50.GetSize();

ours_sessions50.Add(session);

for (DWORD i = 0; i < ours_sessions50.GetSize(); ++i)

OursDPlaySession *session = ours_sessions50[i];

ours_sessions50.SetSize(0);

DeleteAndClearArray(ours_sessions50);   // Dynarray.h template; native Server out-of-line copy 0xa78e

OursDPlaySession *pSession = ours_sessions50[0];

```




### ours_currentSession5c evidence



```cpp

OursBufferedDPlaySession ours_currentSession5c;

ours_currentSession5c(),

ours_currentSession5c.Reset();

ours_currentSession5c.Reset();

ours_state1158 = ours_currentSession5c.SetDesc((DPSESSIONDESC2 *)descriptorBytes);

ours_currentSession5c.RefreshNames(session);

if (!ours_currentSession5c.RefreshName((char *)name))

&ours_currentSession5c.m_Description, 0);

if ((unsigned long)strlen(ours_currentSession5c.m_Description.lpszSessionNameA) >= maxLen)

strcpy(out, ours_currentSession5c.m_Description.lpszSessionNameA);

ours_state1158 = ours_currentSession5c.SetDesc(ours_lobbySettings1188->lpSessionDesc);

```




### ours_services115c evidence



```cpp

CMoArray<OursDPlayService *> ours_services115c;

for (i = 0; i < ours_services115c.GetSize(); ++i)

delete ours_services115c[i];

ours_services115c.Term();

ours_services115c(),

ours_services115c.Add(service);

return ours_services115c.GetSize();

DWORD count = ours_services115c.GetSize();

OursDPlayService *service = ours_services115c[i];

DWORD count = ours_services115c.GetSize();

if (ours_services115c[i] != 0 && ours_services115c[i] == service)

for (DWORD i = 0; i < ours_services115c.GetSize(); ++i)

OursDPlayService *element = ours_services115c[i];

ours_services115c.Term();

```




### ours_connections1168 evidence



```cpp

CMoArray<OursDPlayConn *> ours_connections1168;

ours_connections1168()

for(i = 0; i < ours_connections1168.GetSize(); ++i)

OursDPlayConn *pConnection = ours_connections1168[i];

ours_connections1168.Term();

// OURS: the match path returns ours_connections1168[i] reloaded, as the native image does.

for(i = 0; i < ours_connections1168.GetSize(); ++i)

if(ours_connections1168[i]->m_PlayerID == playerID)

return ours_connections1168[i];

for(i = 0; i < ours_connections1168.GetSize(); ++i)

OursDPlayConn *pConnection = ours_connections1168[i];

ours_connections1168.Remove(i);

ours_connections1168.Add(pConnection);

ours_connections1168.Remove(connectionIndex);

ours_connections1168.Remove(connectionIndex);

ours_connections1168.Add(pConnection);

```




### ours_directPlay1174 evidence



```cpp

LPDIRECTPLAY ours_directPlay1174;

ours_directPlay1174=0;

if (ours_directPlay1174) {

ours_directPlay1174->Release();

ours_directPlay1174 = 0;

HRESULT result = DirectPlayCreate(guid, &ours_directPlay1174, 0);

if (ours_directPlay1174 == 0)

result = ours_directPlay1174->QueryInterface(

HRESULT result = DirectPlayCreate(&provider, &ours_directPlay1174, 0);

if (result != DP_OK || !ours_directPlay1174)

result = ours_directPlay1174->QueryInterface(IID_IDirectPlay3A, (void **)&ours_directPlay3_117c);

```




### ours_directPlay2_1178 evidence



```cpp

LPDIRECTPLAY2 ours_directPlay2_1178;

ours_directPlay2_1178=0;

if (ours_directPlay2_1178) {

ours_directPlay2_1178->Release();

ours_directPlay2_1178 = 0;

ours_directPlay2_1178 = 0;

result = ours_lobby3_1184->Connect(0, &ours_directPlay2_1178, 0);

if (!ours_directPlay2_1178)

result = ours_directPlay2_1178->QueryInterface(IID_IDirectPlay3A,

ours_directPlay2_1178 = 0;

result = ours_lobby3_1184->Connect(0, &ours_directPlay2_1178, 0);

if (result != DP_OK || !ours_directPlay2_1178)

result = ours_directPlay2_1178->QueryInterface(IID_IDirectPlay3A,

```




### ours_directPlay3_117c evidence



```cpp

LPDIRECTPLAY3A ours_directPlay3_117c;

ours_directPlay3_117c=0;

if (ours_directPlay3_117c) {

ours_directPlay3_117c->Close();

ours_directPlay3_117c->Release();

ours_directPlay3_117c = 0;

IID_IDirectPlay3A, (void **)&ours_directPlay3_117c);

if (ours_directPlay3_117c != 0)

if (ours_directPlay3_117c == 0)

HRESULT result = ours_directPlay3_117c->EnumSessions(

if (ours_directPlay3_117c == 0 || m_pNetMgr == 0)

HRESULT openResult = ours_directPlay3_117c->Open(&description, DPOPEN_CREATE);

ours_directPlay3_117c->GetSessionDesc(0, &descriptorSize);

HRESULT sessionResult = ours_directPlay3_117c->GetSessionDesc(descriptorBytes, &descriptorSize);

HRESULT createResult = ours_directPlay3_117c->CreatePlayer(

if (ours_directPlay3_117c == 0)

result = ours_directPlay3_117c->Open(&session->m_Description, DPOPEN_JOIN);

result = ours_directPlay3_117c->CreatePlayer(

if (ours_directPlay3_117c == 0)

HRESULT result = ours_directPlay3_117c->SetSessionDesc(

if (ours_directPlay3_117c == 0)

if(ours_directPlay3_117c && pConn)

ours_directPlay3_117c->DestroyPlayer(pDPlayConn->m_PlayerID);

if(!ours_directPlay3_117c)

HRESULT sendResult = ours_directPlay3_117c->Send(ours_localPlayer11b4,

HRESULT result = ours_directPlay3_117c->Receive(&fromPlayer, &toPlayer, DPRECEIVE_TOPLAYER,

HRESULT result = ours_directPlay3_117c->Receive(&fromPlayer, &toPlayer,

if(!ours_directPlay3_117c || !m_pNetMgr)

if(!ours_directPlay3_117c)

// (Server debug 0xa255 [ebp-4]; native zero-reg compares); ours_directPlay3_117c is zeroed before QI.

ours_directPlay3_117c = 0;

(void **)&ours_directPlay3_117c);

if (!ours_directPlay3_117c)

ours_directPlay3_117c = 0;

(void **)&ours_directPlay3_117c);

if (result != DP_OK || !ours_directPlay3_117c)

result = ours_directPlay3_117c->CreatePlayer(&ours_localPlayer11b4, &name, 0, 0, 0, 0);

result = m_pDirectPlay->QueryInterface(IID_IDirectPlay3A, (void **)&ours_directPlay3_117c);

if (!ours_directPlay3_117c)

result = ours_directPlay3_117c->InitializeConnection(address, 0);

```




### ours_lobby_1180 evidence



```cpp

LPDIRECTPLAYLOBBYA ours_lobby_1180;

ours_lobby_1180=0;

if (ours_lobby_1180) {

ours_lobby_1180->Release();

ours_lobby_1180 = 0;

ours_lobby_1180 = 0;

HRESULT created = DirectPlayLobbyCreateA(0, &ours_lobby_1180, 0, 0, 0);

if (created != DP_OK || !ours_lobby_1180)

HRESULT qiResult = ours_lobby_1180->QueryInterface(IID_IDirectPlayLobby3A,

```




### ours_lobby3_1184 evidence



```cpp

LPDIRECTPLAYLOBBY3A ours_lobby3_1184;

ours_lobby3_1184=0;

if (ours_lobby3_1184) {

ours_lobby3_1184->Release();

ours_lobby3_1184 = 0;

ours_lobby3_1184 = 0;

(void **)&ours_lobby3_1184);

if (qiResult != DP_OK || !ours_lobby3_1184)

HRESULT result = ours_lobby3_1184->GetConnectionSettings(0, 0, &size);

ours_lobby3_1184->Release();

ours_lobby3_1184 = 0;

ours_lobby3_1184->Release();

ours_lobby3_1184 = 0;

HRESULT settingsResult = ours_lobby3_1184->GetConnectionSettings(0, ours_lobbySettings1188, &size);

ours_lobby3_1184->Release();

ours_lobby3_1184 = 0;

if (!ours_lobby3_1184) {

if (!ours_lobby3_1184)

result = ours_lobby3_1184->Connect(0, &m_pDirectPlay2, 0);

if (!m_pNetMgr || !ours_lobby3_1184 || !ours_lobbySettings1188 ||

result = ours_lobby3_1184->Connect(0, &m_pDirectPlay2, 0);

```




### ours_lobbySettings1188 evidence



```cpp

LPDPLCONNECTION ours_lobbySettings1188;

ours_lobbySettings1188=0;

if (ours_lobbySettings1188) {

delete [] (BYTE*)ours_lobbySettings1188;

ours_lobbySettings1188 = 0;

if (ours_selectedService11ac == 0 && ours_lobbySettings1188 == 0)

if (ours_lobbySettings1188 == 0)

if (ours_lobbySettings1188) {

delete [] (BYTE*)ours_lobbySettings1188;

ours_lobbySettings1188 = 0;

ours_lobbySettings1188 = (LPDPLCONNECTION)new BYTE[size];

if (!ours_lobbySettings1188) {

HRESULT settingsResult = m_pLobby3->GetConnectionSettings(0, ours_lobbySettings1188, &size);

*out = ours_lobbySettings1188;

if (!(ours_lobbySettings1188->dwFlags & DPLCONNECTION_CREATESESSION))

if (!m_pNetMgr || !m_pLobby3 || !ours_lobbySettings1188 ||

!(ours_lobbySettings1188->dwFlags & DPLCONNECTION_JOINSESSION)) return FALSE;

ours_state1158 = m_CurrentSession.SetDesc(ours_lobbySettings1188->lpSessionDesc);

```




### ours_selectedService11ac evidence



```cpp

OursDPlayService *ours_selectedService11ac;

ours_selectedService11ac=0;

if (ours_selectedService11ac) {

delete ours_selectedService11ac;

ours_selectedService11ac = 0;

ours_selectedService11ac = service;

if (ours_selectedService11ac == 0 && m_pLobbySettings == 0)

```




### ours_hostMode11b0 evidence



```cpp

BOOL ours_hostMode11b0;

ours_hostMode11b0=FALSE;

ours_hostMode11b0 = TRUE;

ours_hostMode11b0 = FALSE;

if (ours_hostMode11b0 == 0)

if(ours_hostMode11b0)

ours_hostMode11b0 = FALSE;

```




### ours_localPlayer11b4 evidence



```cpp

DPID ours_localPlayer11b4, ours_serverPlayer11b8;

ours_localPlayer11b4 = ours_serverPlayer11b8;

&ours_localPlayer11b4, &playerName, 0, 0, 0, 0);

HRESULT sendResult = m_pDirectPlay3->Send(ours_localPlayer11b4,

DPID toPlayer = ours_localPlayer11b4;

if (pCreated->dwPlayerType == DPPLAYERTYPE_PLAYER && pCreated->dpId != ours_localPlayer11b4)

if (pDestroyed->dpId != ours_localPlayer11b4)

DPID toPlayer = ours_localPlayer11b4;

if (pDestroyed->dpId != ours_localPlayer11b4)

result = m_pDirectPlay3->CreatePlayer(&ours_localPlayer11b4, &name, 0, 0, 0, 0);

```




### ours_serverPlayer11b8 evidence



```cpp

DPID m_LocalPlayerID, ours_serverPlayer11b8;

&ours_serverPlayer11b8, &playerName, 0, 0, 0, 0x100);

m_LocalPlayerID = ours_serverPlayer11b8;

DPID fromPlayer = ours_serverPlayer11b8;

ours_serverPlayer11b8 = DPID_SERVERPLAYER;

pConnection->m_PlayerID = ours_serverPlayer11b8;

```




### remaining compiler history



```text

// Lead-owned LT1 DPlay driver layout. Internal class/field names are OURS.

// Private ordinary-source lifecycle fragment for DPlayDriver2.cpp.

// Private ordinary-source method fragment for the lead-owned DPlayDriver2 class.

// Client 0x1ef30 / Server 0x9130. Required declaration in the lead-owned class header:

```




### size/history annotations



```text

// Client.exe 0x20280 (109 bytes). Deletes each non-null connection, then terminates the

// Client.exe 0x202f0 (84 bytes), Server.dll 0x9dad (51 bytes). Native code compares

// Client.exe 0x20350 (427 bytes), Server.dll 0x9df3 (128 bytes), vtable slot 23.

// Client.exe 0x201f0 (78 bytes), Server.dll 0x9d00 (64 bytes), vtable slot 24.

// Client.exe 0x20500 (686 bytes), Server.dll 0x9e73 (397 bytes). Host mode receives

// Client.exe 0x207b0 (502 bytes), Server.dll 0xa000 (219 bytes). In joined-client mode

// Client.exe 0x209b0 (399 bytes), Server.dll 0xa0db (147 bytes). These are the only

// Client.exe 0x20240 (51 bytes), Server.dll 0x9d40 (41 bytes), vtable slot 25.

```




### Function identity left unchanged

Proposal only: `ours_DPlay_EnumerateProvider_1f4c0` → `EnumerateProviderCallback`. DirectPlayEnumerateA callback.

### Function identity left unchanged

Proposal only: `ours_DPlay_EnumerateSession_1f9e0` → `EnumerateSessionCallback`. EnumSessions callback.


### Function identity left unchanged

Proposal only: `ours_DPlay_EnumerateProvider_1f4c0` → `EnumerateProviderCallback`. DirectPlayEnumerateA callback.

### Function identity left unchanged

Proposal only: `ours_DPlay_EnumerateSession_1f9e0` → `EnumerateSessionCallback`. EnumSessions callback.


### final workflow labels


### Initial evidence

```text
// OURS: the per-iteration element local reproduces the Server 0x9df3 register order.
```


## src/engine/networking/tcpdriver.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// changing it shifts the count context of every consumer (search 20261031T184014815066Z).

// Verification: pinned VC5 SP3 WinSock2 import declaration; full dual-module scratch build.

```




### remaining compiler history



```text

// Private ordinary-source fragment for the two Client TCPDriver wrappers.

// Scratch only: based on the AVP2 UDP driver ancestry and constrained by both

// Required class ABI members are listed in ABI_NOTES.md; this is not a canonical TU.

```






### final workflow labels


### Initial evidence

```text
// 0x64bd0 and Server 0x29d1c. Retained here only as a dependency fragment if
// the integrator has not yet supplied this manifest-listed member.
```

## src/engine/models/model_construct.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// BINARY_GUIDED from read-only Blood II 2.1 binaries; Server.dll RVA 0x145a5 strict,

// Client.exe RVA 0x37190 is also strict; both images verified by engverify in wave 6.

// Verified: Server.dll 0x14a3e /73 B and Client.exe 0x37700 /96 B, whole-module strict.

```




### comment audit



Moved history and original evidence annotations (verbatim):



```text

// from Model+0x48. This is distinct from the strict 0x34-byte helper views.

```




### ours_flags2e evidence



```cpp

pStream->Read(&pNode->ours_flags2e, 1);

if (flagsOnly && !(node->ours_flags2e & 4))

if (node->ours_flags2e & 4) {

if (((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->ours_flags2e & 4) {

```




### ours_name00 evidence



```cpp

pNode->ours_name00 = model_AddToStringList(pModel, name);

animation->ours_name00 = model_AddToStringList(pModel, name);

```




### ours_keyCount38 evidence



```cpp

pNode->ours_keyData28 = dalloc(pAnimation->ours_keyCount38 * 0x1c);

for (i = 0; i < pAnimation->ours_keyCount38; ++i)

size = pNode->ours_modelNode00->ours_word24 * pNode->ours_animation04->ours_keyCount38 * 3;

modelView->ours_animationMemory14 += pAnimation->ours_keyCount38 * 0x1c + size;

pStream->Read(&animation->ours_keyCount38, 4);

keyBytes = animation->ours_keyCount38 * 0x2c;

for (i = 0; i < animation->ours_keyCount38; ++i) {

if (animation->ours_keyCount38) {

```




### ours_keyFrames34 evidence



```cpp

(OursGeometryKeyBounds2c *)animation->ours_keyFrames34 + frameIndex;

animation->ours_keyFrames34 = (ModelAnimKeyFrameView *)dalloc(keyBytes);

keys = &((ModelLoadAnimationView *)pRecord)->ours_keyFrames34[i];

keys = animation->ours_keyFrames34;

```




### ours_dimensions08 evidence



```cpp

animation->ours_dimensions08.x = DMAX(-keys->ours_min04.x, keys->ours_max10.x);

animation->ours_dimensions08.y = DMAX(-keys->ours_min04.y, keys->ours_max10.y);

animation->ours_dimensions08.z = DMAX(-keys->ours_min04.z, keys->ours_max10.z);

pStream->Read(&((ModelLoadView *)pModel)->ours_animationsf4[i].ours_dimensions08, 12);

```




### ours_min18 evidence



```cpp

pStream->Read(&animation->ours_min18, 12);

if (VEC_MAGSQR(animation->ours_min18) > VEC_MAGSQR(animation->ours_max24))

animation->ours_radius30 = VEC_MAG(animation->ours_min18);

pStream->Read(&((ModelLoadView *)pModel)->ours_min18, 12);

VEC_SET(((ModelLoadView *)pModel)->ours_min18, 200.0f, 200.0f, 200.0f);

VEC_NEGATE(((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->ours_min18);

VEC_MIN(((ModelLoadView *)pModel)->ours_min18, ((ModelLoadView *)pModel)->ours_min18, ((ModelLoadView *)pModel)->ours_animationsf4[i].ours_min18);

if (VEC_MAGSQR(((ModelLoadView *)pModel)->ours_min18) > VEC_MAGSQR(((ModelLoadView *)pModel)->ours_max24))

((ModelLoadView *)pModel)->ours_radius30 = VEC_MAG(((ModelLoadView *)pModel)->ours_min18);

```




### ours_max24 evidence



```cpp

pStream->Read(&animation->ours_max24, 12);

if (VEC_MAGSQR(animation->m_MinBounds) > VEC_MAGSQR(animation->ours_max24))

animation->ours_radius30 = VEC_MAG(animation->ours_max24);

pStream->Read(&((ModelLoadView *)pModel)->ours_max24, 12);

VEC_NEGATE(((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->m_MinBounds);

VEC_MAX(((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->ours_max24, ((ModelLoadView *)pModel)->ours_animationsf4[i].ours_max24);

if (VEC_MAGSQR(((ModelLoadView *)pModel)->m_MinBounds) > VEC_MAGSQR(((ModelLoadView *)pModel)->ours_max24))

((ModelLoadView *)pModel)->ours_radius30 = VEC_MAG(((ModelLoadView *)pModel)->ours_max24);

```




### ours_radius30 evidence



```cpp

animation->ours_radius30 = VEC_MAG(animation->m_MinBounds);

animation->ours_radius30 = VEC_MAG(animation->m_MaxBounds);

((ModelLoadView *)pModel)->ours_radius30 = VEC_MAG(((ModelLoadView *)pModel)->m_MinBounds);

((ModelLoadView *)pModel)->ours_radius30 = VEC_MAG(((ModelLoadView *)pModel)->m_MaxBounds);

```




### ours_min04 evidence



```cpp

float u = (points[corner].x - key->ours_min04.x) /

(key->ours_max10.x - key->ours_min04.x);

float v = (points[corner].y - key->ours_min04.y) /

(key->ours_max10.y - key->ours_min04.y);

pStream->Read(&keys->ours_min04, 12);

animation->m_Dimensions.x = DMAX(-keys->ours_min04.x, keys->ours_max10.x);

animation->m_Dimensions.y = DMAX(-keys->ours_min04.y, keys->ours_max10.y);

animation->m_Dimensions.z = DMAX(-keys->ours_min04.z, keys->ours_max10.z);

```




### ours_max10 evidence



```cpp

(key->ours_max10.x - key->m_MinBounds.x);

(key->ours_max10.y - key->m_MinBounds.y);

pStream->Read(&keys->ours_max10, 12);

animation->m_Dimensions.x = DMAX(-keys->m_MinBounds.x, keys->ours_max10.x);

animation->m_Dimensions.y = DMAX(-keys->m_MinBounds.y, keys->ours_max10.y);

animation->m_Dimensions.z = DMAX(-keys->m_MinBounds.z, keys->ours_max10.z);

```




### ours_childCount34 evidence



```cpp

pStream->Read(&pNode->ours_childCount34, 4);

childBytes = pNode->ours_childCount34 * 0x38;

for (i = 0; i < pNode->ours_childCount34; ++i)

if (pModelNode->ours_childCount34) {

pNode->ours_children30 = (AnimNodeAnimationView *)dalloc(pModelNode->ours_childCount34 * 0x34);

memset(pNode->ours_children30, 0, pModelNode->ours_childCount34 * 0x34);

for (i = 0; i < pModelNode->ours_childCount34; ++i) {

```




### ours_child_count34 evidence



```cpp

unsigned long ours_child_count34;

for (i = 0; i < p->ours_child_count34; ++i) {

if (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->ours_child_count34) {

} while (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->ours_child_count34);

if (i < node->ours_child_count34) {

} while (i < node->ours_child_count34);

if (i < node->ours_child_count34) {

} while (i < node->ours_child_count34);

if (i < node->ours_child_count34) {

} while (i < node->ours_child_count34);

if (((ModelNodeStorageOwnerView *)node->ours_owner00)->ours_child_count34 <= 0) return;

} while (i < ((ModelNodeStorageOwnerView *)node->ours_owner00)->ours_child_count34);

if (i < ((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->ours_child_count34) {

} while (i < ((ModelAnimModelNodeFlagsView *)node->ours_model_node00)->ours_child_count34);

```




### ours_children30 evidence



```cpp

pNode->ours_children30 = (OursModelNode38 *)dalloc(childBytes);

memset(pNode->ours_children30, 0, childBytes);

model_LoadNode(pModel, &pNode->ours_children30[i], pStream);

pNode->ours_children30 = (AnimNodeAnimationView *)dalloc(pModelNode->m_ChildCount * 0x34);

memset(pNode->ours_children30, 0, pModelNode->m_ChildCount * 0x34);

(AnimNodeAnimationView *)((char *)pNode->ours_children30 + i * 0x34),

(ModelNodeAnimationView *)((char *)pModelNode->ours_children30 + i * 0x38),

ModelCleanupView *ours_children30;

if (p->ours_children30) {

model_ReleaseNestedStorage(&p->ours_children30[i]);

dfree(p->ours_children30);

if (p->ours_children30) {

model_ReleaseNodeTreeStorage(&p->ours_children30[i]);

dfree(p->ours_children30);

p->ours_children30 = 0;

(ModelFlaggedNodeView *)((char *)node->ours_children30 + i * 0x38), flagsOnly);

((unsigned char *)node->ours_children30 + i * 0x38);

(ModelFlaggedNodeView *)((char *)node->ours_children30 + i * 0x38), index);

model_FillNodePointerArray(owner, (ModelNodeStorageView *)((char *)node->ours_children30 + i * 0x34), index);

(ModelAnimNodeView *)((char *)node->ours_children30 + i * 0x34), index);

```




### ours_vertexIndex evidence



```cpp

(OursModelVertex28 *)((ModelGeometryTablesViewOURS *)pModel)->ours_vertexRecords98 + face->ours_vertexIndex[corner];

pStream->Read(&pFace->ours_vertexIndex[0], 2);

pStream->Read(&pFace->ours_vertexIndex[1], 2);

pStream->Read(&pFace->ours_vertexIndex[2], 2);

pView->ours_vertices98[pFace->ours_vertexIndex[0]].ours_payload14[3];

WORD *indices = ((OursModelGeometryView *)pModel)->ours_facesa4[i].ours_vertexIndex;

```




### ours_vertexCount94 evidence



```cpp

pStream->Read(&pView->ours_vertexCount94, 4);

pView->ours_vertices98 = (OursModelVertex28 *)dalloc(pView->ours_vertexCount94 * 0x1c);

pView->ours_allocatedBytes10 += pView->ours_vertexCount94 * 0x1c;

for (i = 0; i < pView->ours_vertexCount94; ++i) {

for (i = pView->ours_relatedCount9c; i < pView->ours_vertexCount94; ++i) {

```




### ours_vertices98 evidence



```cpp

pView->ours_vertices98 = (OursModelVertex28 *)dalloc(pView->m_VertexCount * 0x1c);

pVertex = pView->ours_vertices98;

pView->ours_vertices98[pFace->m_VertexIndices[0]].ours_payload14[3];

pView->ours_vertices98[*indices].ours_u0c = coords[0];

pView->ours_vertices98[*indices].ours_v10 = coords[1];

pView->ours_vertices98[i].ours_u0c =

pView->ours_vertices98[pView->ours_vertices98[i].ours_payload18].ours_u0c;

pView->ours_vertices98[i].ours_v10 =

pView->ours_vertices98[pView->ours_vertices98[i].ours_payload18].ours_v10;

pStream->Read(((ModelLoadView *)pModel)->ours_vertices98 + i*28 + 12, 4);

pStream->Read(((ModelLoadView *)pModel)->ours_vertices98 + i*28 + 16, 4);

if (p->ours_vertices98) dfree(p->ours_vertices98);

```




### ours_triangleCounta0 evidence



```cpp

OursModelFace10 *endFace = face + ((ModelGeometryTablesViewOURS *)pModel)->ours_triangleCounta0;

pStream->Read(&pView->ours_triangleCounta0, 4);

pView->ours_facesa4 = (OursModelFace10 *)dalloc(pView->ours_triangleCounta0 * 10);

pView->ours_allocatedBytes10 += pView->ours_triangleCounta0 * 10;

pView->ours_faceUVsa8 = (float *)dalloc(pView->ours_triangleCounta0 * 24);

for (i = 0; i < pView->ours_triangleCounta0; ++i) {

unsigned long triangleCount = pView->ours_triangleCounta0;

for (i = 0; i < pView->ours_triangleCounta0; ++i) {

((ModelLoadView *)pModel)->ours_workac = dalloc(((ModelLoadView *)pModel)->ours_triangleCounta0 * 24);

((ModelLoadView *)pModel)->ours_geometryMemory10 += ((ModelLoadView *)pModel)->ours_triangleCounta0 * 24;

```




### ours_facesa4 evidence



```cpp

pView->ours_facesa4 = (OursModelFace10 *)dalloc(pView->m_TriangleCount * 10);

pFace = pView->ours_facesa4;

pFace = pView->ours_facesa4;

WORD *indices = ((OursModelGeometryView *)pModel)->ours_facesa4[i].m_VertexIndices;

```




### ours_faceUVsa8 evidence



```cpp

pView->ours_faceUVsa8 = (float *)dalloc(pView->m_TriangleCount * 24);

coords = pView->ours_faceUVsa8;

float *coords = pView->ours_faceUVsa8;

```




### ours_geometryMemory10 evidence



```cpp

((ModelLoadView *)pModel)->ours_geometryMemory10 += ((ModelLoadView *)pModel)->m_TriangleCount * 24;

g_ModelGeometryMemory += p->ours_geometryMemory10;

g_ModelGeometryMemory -= p->ours_geometryMemory10;

```




### ours_animationMemory14 evidence



```cpp

modelView->ours_animationMemory14 += 0x34;

modelView->ours_animationMemory14 += pAnimation->m_KeyCount * 0x1c + size;

modelView->ours_animationMemory14 += keyBytes;

((ModelLoadView *)pModel)->ours_animationMemory14 +=

g_ModelAnimationMemory += p->ours_animationMemory14;

g_ModelAnimationMemory -= p->ours_animationMemory14;

```




### ours_allocatedBytes10 evidence



```cpp

pView->ours_allocatedBytes10 += bytes;

pView->ours_allocatedBytes10 += pView->m_TriangleCount * 10;

pView->ours_allocatedBytes10 += pView->m_VertexCount * 0x1c;

pOwner->ours_allocatedBytes10 += childBytes;

```




### ours_animation04 evidence



```cpp

pNode->ours_animation04 = pAnimation;

size = pNode->ours_modelNode00->ours_word24 * pNode->ours_animation04->m_KeyCount * 3;

```




### ours_modelNode00 evidence



```cpp

pNode->ours_modelNode00 = pModelNode;

size = pNode->ours_modelNode00->ours_word24 * pNode->m_pAnimation->m_KeyCount * 3;

```




### ours_parent2c evidence



```cpp

pNode->ours_parent2c = pParent;

```




### remaining compiler history



```text

    // DEBUG ORACLE: Shogo 2.2 beta debug body (0x2e8a4, frame 0x280) has no pointer

    // alias slot; every field is addressed through the pModel parameter. Measured:

    // Server.dll 0x13906 and Client.exe 0x361e0 become EXACT only when the alias is

    // removed from the whole body (the three loop-call sites alone stay inert).

    // OURS label for the cast spelling; no seed text.



```




### ours_animationsf4 evidence



```cpp

(ModelLoadAnimationView *)((ModelGeometryTablesViewOURS *)pModel)->ours_animationsf4 + animationIndex;

((ModelLoadView *)pModel)->ours_animationsf4 = (ModelLoadAnimationView *)dalloc(

memset(((ModelLoadView *)pModel)->ours_animationsf4, 0,

model_LoadAnimation(pModel, &((ModelLoadView *)pModel)->ours_animationsf4[i], pStream);

(ModelNodeArrayOwnerView *)&((ModelLoadView *)pModel)->ours_animationsf4[i]);

(ModelAnimNodeTableView *)&((ModelLoadView *)pModel)->ours_animationsf4[i]);

VEC_MIN(((ModelLoadView *)pModel)->m_MinBounds, ((ModelLoadView *)pModel)->m_MinBounds, ((ModelLoadView *)pModel)->ours_animationsf4[i].m_MinBounds);

VEC_MAX(((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->m_MaxBounds, ((ModelLoadView *)pModel)->ours_animationsf4[i].m_MaxBounds);

pStream->Read(&((ModelLoadView *)pModel)->ours_animationsf4[i].m_Dimensions, 12);

model_TermAnimationRecord((ModelAnim_t *)&((ModelLoadView *)pModel)->ours_animationsf4[i]);

if (p->ours_animationsf4) dfree(p->ours_animationsf4);

```




### ours_animationCountf8 evidence



```cpp

*pStream >> ((ModelLoadView *)pModel)->ours_animationCountf8;

((ModelLoadView *)pModel)->ours_animationCountf8 * sizeof(ModelLoadAnimationView));

((ModelLoadView *)pModel)->ours_animationCountf8 * sizeof(ModelLoadAnimationView));

((ModelLoadView *)pModel)->ours_animationCountf8 * sizeof(ModelLoadAnimationView);

for (i=0; i < ((ModelLoadView *)pModel)->ours_animationCountf8; ++i) {

for (i=0; i < ((ModelLoadView *)pModel)->ours_animationCountf8; ++i) {

for (i=0; i < ((ModelLoadView *)pModel)->ours_animationCountf8; ++i)

for (i = 0; i < p->ours_animationCountf8; ++i)

```




### ours_all_nodes80 evidence



```cpp

((ModelFlaggedNodeView **)owner->ours_all_nodes80)[*index] = node;

if (owner->ours_all_nodes80) {

dfree(owner->ours_all_nodes80);

owner->ours_all_nodes80 = 0;

owner->ours_all_nodes80 = dalloc(size);

```




### ours_all_node_count84 evidence



```cpp

owner->ours_all_node_count84 =

size = owner->ours_all_node_count84 * 4;

owner->ours_all_node_count84 >> 2;

if (owner->ours_all_node_count84 & 3)

size = owner->ours_all_node_count84 << 2;

```




### ours_flagged_nodes88 evidence



```cpp

((void **)owner->ours_flagged_nodes88)[*index] = node;

if (owner->ours_flagged_nodes88) {

dfree(owner->ours_flagged_nodes88);

owner->ours_flagged_nodes88 = 0;

owner->ours_flagged_nodes88 = dalloc(size);

```




### ours_flagged_count8c evidence



```cpp

owner->ours_flagged_count8c = model_CountFlaggedNodes(&owner->ours_root48, 1);

```




### ours_node_array3c evidence



```cpp

owner->ours_node_array3c[*index] = node;

if (pOwner->ours_node_array3c) {

dfree(pOwner->ours_node_array3c);

pOwner->ours_node_array3c = 0;

pOwner->ours_node_array3c = (ModelNodeStorageView **)dalloc(size);

```




### ours_root48 evidence



```cpp

model_LoadNode(pModel, (OursModelNode38 *)((ModelLoadView *)pModel)->ours_root48, pStream);

model_CountFlaggedNodes(&owner->ours_root48, 0);

model_FillAllNodes(owner, &owner->ours_root48, &index);

owner->m_FlaggedNodeCount = model_CountFlaggedNodes(&owner->ours_root48, 1);

model_FillFlaggedNodeArray(owner, &owner->ours_root48, &index);

```




### ours_matricesc8 evidence



```cpp

frameIndex, frameIndex, 0.0f, (DMatrix *)((ModelGeometryTablesViewOURS *)pModel)->ours_matricesc8);

(DMatrix *)((ModelGeometryTablesViewOURS *)pModel)->ours_matricesc8 + vertex->ours_payload14[3],

if (p->ours_matricesc8) dfree(p->ours_matricesc8);

```




### ours_commandsd0 evidence



```cpp

((ModelLoadView *)pModel)->ours_commandsd0 = model_AddToStringList(pModel, command);

```




### size/history annotations



```text

// Client.exe 0x36d60 (498 bytes), called as (Model*, ModelAnim*, DStream*).

// Client.exe 0x37220 (382 bytes). This preserves native cleanup order and

```






### final workflow labels


### Initial evidence

```text
        // Native stream geometry owns advancing face/UV cursors. Recreating
        // array indices each read was an invented rendition of this loop.
```


## src/engine/core/lasm.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// Verified: eleven reconstructed LASM functions are strict in both shipping images; immediate-float helper at Server 0x11880 /25 B and Client 0x31b00 /32 B. The stack-top pointer is recovered; backing storage extent remains unresolved.

```




### history paragraphs



```text

// CANDIDATE: bodies below are reconstructed from static B2.1 Client.exe/Server.dll evidence.

// was copied. Manager/function offsets remain local to this candidate pending parent review.

```




### header review



```text

// OURS: the remaining library/allocator declarations sit with the other file-scope externs, ahead of the VM

// state (the original declared them through headers; internal_Printf codegen depends on their position).



```




### remaining compiler history



```text

// OURS: char command[112] is the largest size that fits the release frame (0xe4) beside token[100].



```





## src/engine/models/model_views_lt1.h


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// OURS: second private wave-3 model-node closure hypothesis, measured from Blood II target code.

// OURS: private wave-6 offset view of the storage resize helper at Server

// OURS: private wave-6 view of the recursive model-node storage cleanup at

```




### comment audit



Moved history and original evidence annotations (verbatim):



```text

// +0x2e; flag byte used by strict node helpers.

```




### final comment history



```text

// Candidate Server cross-image mappings from inventory are low confidence:

```




### ours_flags2e evidence



```cpp

BYTE ours_flags2e;                   // +0x2e; flag byte used by node helpers.

unsigned char ours_flags2e;

unsigned char ours_flags2e;

```




### ours_name00 evidence



```cpp

char *ours_name00;

char *ours_name00;                   // +0x00; interned by model_AddToStringList.

char *ours_name00;

```




### ours_keyCount38 evidence



```cpp

unsigned long ours_keyCount38;

```




### ours_keyFrames34 evidence



```cpp

ModelAnimKeyFrameView *ours_keyFrames34;

```




### ours_dimensions08 evidence



```cpp

DVector ours_dimensions08;

```




### ours_min18 evidence



```cpp

DVector ours_min18, ours_max24;

DVector ours_min18, ours_max24;

```




### ours_max24 evidence



```cpp

DVector m_MinBounds, ours_max24;

DVector m_MinBounds, ours_max24;

```




### ours_radius30 evidence



```cpp

float ours_radius30;

float ours_radius30;

```




### ours_min04 evidence



```cpp

DVector ours_min04, ours_max10;

DVector ours_min04, ours_max10; // OURS bound names; authentic twelve-byte vector API.

```




### ours_max10 evidence



```cpp

DVector m_MinBounds, ours_max10;

DVector m_MinBounds, ours_max10; // OURS bound names; authentic twelve-byte vector API.

```




### ours_childCount34 evidence



```cpp

unsigned long ours_childCount34;     // +0x34; read as a 32-bit count.

unsigned long ours_childCount34;

```




### ours_child_count34 evidence



```cpp

unsigned long ours_child_count34;

unsigned long ours_child_count34;

unsigned long ours_child_count34;

unsigned long ours_child_count34;

```




### ours_children30 evidence



```cpp

OursModelNode38 *ours_children30;    // +0x30; array stride 0x38.

ModelNodeAnimationView *ours_children30;

AnimNodeAnimationView *ours_children30;

ModelFlaggedNodeView *ours_children30;

ModelNodeStorageView *ours_children30;

ModelAnimNodeView *ours_children30;

```




### ours_vertexIndex evidence



```cpp

WORD ours_vertexIndex[3];

```




### ours_vertexCount94 evidence



```cpp

unsigned long ours_vertexCount94;

unsigned long ours_vertexCount94;    // +0x94; drives ModelVertex allocation and reads.

```




### ours_vertices98 evidence



```cpp

char *ours_vertices98;

OursModelVertex28 *ours_vertices98;  // +0x98; 0x1c-byte records.

```




### ours_triangleCounta0 evidence



```cpp

unsigned long ours_baseVertexCount9c, ours_triangleCounta0;

unsigned long ours_triangleCounta0;  // +0xa0; count read before face/UV arrays.

unsigned long ours_triangleCounta0;

```




### ours_facesa4 evidence



```cpp

OursModelFace10 *ours_facesa4;       // +0xa4; 10 bytes per count entry.

```




### ours_faceUVsa8 evidence



```cpp

float *ours_faceUVsa8;               // +0xa8; 6 floats (24 bytes) per count entry.

```




### ours_geometryMemory10 evidence



```cpp

unsigned long ours_geometryMemory10, ours_animationMemory14;

```




### ours_animationMemory14 evidence



```cpp

unsigned long m_GeometryMemory, ours_animationMemory14;

```




### ours_allocatedBytes10 evidence



```cpp

unsigned long ours_allocatedBytes10; // +0x10; native helper adds selected allocations.

unsigned long ours_allocatedBytes10;

```




### ours_animation04 evidence



```cpp

struct ModelLoadAnimationView *ours_animation04;

```




### ours_modelNode00 evidence



```cpp

ModelNodeAnimationView *ours_modelNode00;

```




### ours_parent2c evidence



```cpp

AnimNodeAnimationView *ours_parent2c;

```




### ours_animationsf4 evidence



```cpp

ModelLoadAnimationView *ours_animationsf4;

unsigned char *ours_animationsf4;

```




### ours_animRecordsf4 evidence



```cpp

ModelAnimRecordView *ours_animRecordsf4;

```




### ours_animationCountf8 evidence



```cpp

unsigned long ours_animationCountf8;

```




### ours_animCountf8 evidence



```cpp

unsigned long ours_animCountf8;

```




### ours_all_nodes80 evidence



```cpp

void *ours_all_nodes80;

```




### ours_all_node_count84 evidence



```cpp

unsigned long ours_all_node_count84;

```




### ours_flagged_nodes88 evidence



```cpp

void *ours_flagged_nodes88;

```




### ours_flagged_count8c evidence



```cpp

unsigned long ours_flagged_count8c;

```




### ours_node_array3c evidence



```cpp

ModelNodeStorageView **ours_node_array3c;

```




### ours_root48 evidence



```cpp

char ours_root48[0x38];

ModelFlaggedNodeView ours_root48;

```




### ours_matricesc8 evidence



```cpp

void *ours_lodsc4, *ours_matricesc8;

float *ours_matricesc8;

```




### ours_commandStringd0 evidence



```cpp

char *ours_commandStringd0;

```




### ours_commandsd0 evidence



```cpp

char *ours_commandsd0;

```




### ours_lodStartDistb4 evidence



```cpp

float ours_lodStartDistb4;

```




### ours_lodStartb4 evidence



```cpp

float ours_lodStartb4, ours_lodIncrementb8, ours_lodMaxbc, ours_mipmapAddc0;

```




### ours_lodIncrementb8 evidence



```cpp

float m_LODStartDistance, ours_lodIncrementb8, ours_lodMaxbc, ours_mipmapAddc0;

float ours_lodIncrementb8;

```




### ours_lodMaxDistbc evidence



```cpp

float ours_lodMaxDistbc;

```




### ours_lodMaxbc evidence



```cpp

float m_LODStartDistance, m_LODIncrement, ours_lodMaxbc, ours_mipmapAddc0;

```




### ours_mipmapDistAddc0 evidence



```cpp

float ours_mipmapDistAddc0;

```




### ours_mipmapAddc0 evidence



```cpp

float m_LODStartDistance, m_LODIncrement, m_LODMaxDistance, ours_mipmapAddc0;

```




### ours_drawIndexedDistd8 evidence



```cpp

float ours_drawIndexedDistd8;

```




### provenance/history separation



```text

// Shared display/accounting names introduced in region-lead-3. Native ownership

// is not established by the recovered names; both images bind through manifest.



```





## src/engine/audio/SoundBuffer.cpp


### Initial evidence

### Initial evidence



Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.



Moved reconstruction history (verbatim):



```text

// Seed: AVP2 src/sound/soundbuffer.cpp and existing strict LT1 SoundData wave parser.

// channels, samples, block_size, data_ptr, initial_ptr); reproduces the native codegen.

```




### comment audit



Moved history and original evidence annotations (verbatim):



```text

// 0x04 [STRICT CSoundMgr::Term]

// 0x08 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]

// 0x2c [STRICT CSoundMgr::CompareSoundInstances]

// 0x58 [STRICT CSoundMgr::RemoveAllUntaggedSoundBuffers]

// 0x68 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]

// Function names below are worker hypotheses. The RIFF parser follows the client

// OURS: member spelling is a worker hypothesis, not an original symbol. Signature and

```




### final comment history



```text

            // OURS: statement order chosen by measured native match (permutation search);


            // the seed has no equivalent sequence.




    // OURS: parenthesized (1000 * size) / avg measured to match native fsub order.




            // OURS: statement order chosen by measured native match (permutation search);


            // the seed has no equivalent sequence.




    // OURS: parenthesized (1000 * size) / avg measured to match native fsub order.




```




### header review



```text

// OURS: recovered native wave parser; the statement structure follows the strict

```




### remaining compiler history



```text

// OURS: stand-in for the header-inline CSoundMgr::GetStreamingBufferSize(CStreamingSoundBuffer &) (Shogo Mac name:


// a 256-byte member that calls CSoundBuffer::GetWaveFormat; CStreamingSoundBuffer::Init/Reload and CStreamingData::Init


// call GetSoundMgr()->GetStreamingBufferSize). Client.exe expands it in Init 0x5e170 and Reload 0x5e4c0 (the same block


// as CSoundStream::Init) with a separate return temporary (return 0 / return size), the manager fetched before the null


// test. It is a static function here because CSoundMgr declares no member for it (a header declaration costs front-end


// ids in every includer of soundmgr.h); the body is binary-guided.




```




### provenance/history separation



```text

// Assumes the lead's complete ABI view of CSoundBuffer/CStreamingSoundBuffer and

```




### size/history annotations



```text

// Native bodies: Init 0x5d930 (640 bytes), Reload 0x5dcb0 (612 bytes).

```





## src/engine/server/serverde_impl.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Views (OURS) of engine structures; offsets [STRICT] from this TU's code.

```




### header review



```text

// Layout views: the parts of engine structures this TU reads that servermgr_lt1.h does not spell out are

//   declared here as views (SI* types, OURS) instead of growing the shared header (TU-context: the shared

//   header's declaration count shifts S_Net.cpp's code, recon/engine/LOG.md).



```




### ours_commandsd0 evidence



```cpp

if(!pModel->ours_commandsd0)

strncpy(pStr, pModel->ours_commandsd0, maxLen);

```





## src/engine/server/s_client.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// LT1 server-to-client packet IDs (values [STRICT]; names (A) unless marked).

// [STRICT sm_OnNewConnection] (A name)

// Client states, putting-into-world stages, flags (values [STRICT]; names (J) unless marked).

// [STRICT sm_OnNewConnection] (A)

// [STRICT sm_OnNewConnection] (A)

// 0x284c9 (ServerMgr.cpp; DRESULT [STRICT])

```





## src/drivers/audio/softsound/softsound.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   class     : DEBUG_BUILD_GUIDED (layouts proven by the strictly verified functions using them)

```





## src/engine/audio/SoundData.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/audio/SoundInstance.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// 0x00 [STRICT CSoundMgr::CreateBuffer]

// 0x18 [STRICT CSoundMgr::CreateBuffer]

// 0x1c [STRICT CSoundMgr::Term]

// 0x04 [STRICT CSoundMgr::Term]

// 0x08 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]

// 0x2c [STRICT CSoundMgr::CompareSoundInstances]

// 0x58 [STRICT CSoundMgr::RemoveAllUntaggedSoundBuffers]

// 0x68 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]

// 0x04 [STRICT CSoundMgr::RemoveInstance]

// 0x08 [STRICT CSoundMgr::Term]

// 0x14 [STRICT CSoundMgr::FindSoundInstance]

// 0x18 [STRICT CSoundMgr::FindSoundInstance]

// 0x20 [STRICT CSoundMgr::CompareSoundInstances]

// 0x28 [STRICT CSoundMgr::CompareSoundInstances]

// 0x3c [STRICT CSoundMgr::Update]

// 0x40 [STRICT CSoundMgr::Update]

// 0x44 [STRICT CSoundMgr::Update]

// 0x4c [STRICT CSoundMgr::RemoveInstance]

// case returns from the else branch [STRICT Client.exe 0x5ebb0].

// [STRICT Client.exe 0x5ec20].

// member-wise copy [STRICT Client.exe 0x5ecd0]

// timer difference), back-evolved to the LT1 member of CSoundInstance [STRICT Client.exe 0x5f660].

```




### final comment history



```text

// back-evolved against candidates/region-lead-3/sound-instance-named.asm.

```




### provenance/history separation



```text

// back-evolved against reconstructions/region-lead-3/sound-instance-named.asm.




// Generated stream-bank initialization and all bodies remain subject to the unchanged gate.

// Client soundbuffer.h field names supplied by the owning lead: m_pFileData

```





## src/engine/audio/SoundMgr.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, engine wave 4; NOT original Monolith source.

```





## src/engine/audio/musicdriver.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// OURS candidate spelling, inferred from the paired AVP2 seed and native callers.

```





## src/engine/audio/soundbuffer.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// 0x00 [STRICT CSoundMgr::CreateBuffer]

// 0x18 [STRICT CSoundMgr::CreateBuffer]

// 0x1c [STRICT CSoundMgr::Term]

// 0x04 [STRICT CSoundMgr::Term]

// 0x08 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]

// 0x2c [STRICT CSoundMgr::CompareSoundInstances]

// 0x58 [STRICT CSoundMgr::RemoveAllUntaggedSoundBuffers]

// 0x68 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]

```





## src/engine/audio/soundinstance.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// 0x04 [STRICT CSoundMgr::RemoveInstance]

// 0x08 [STRICT CSoundMgr::Term]

// 0x14 [STRICT CSoundMgr::FindSoundInstance]

// 0x18 [STRICT CSoundMgr::FindSoundInstance]

// 0x20 [STRICT CSoundMgr::CompareSoundInstances]

// 0x28 [STRICT CSoundMgr::CompareSoundInstances]

// 0x3c [STRICT CSoundMgr::Update]

// 0x40 [STRICT CSoundMgr::Update]

// 0x44 [STRICT CSoundMgr::Update]

// 0x4c [STRICT CSoundMgr::RemoveInstance]

```





## src/engine/client/clientde_impl.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project (lineage-mining pass + wave 4); NOT original source.

// Client.exe 0x15b40 [STRICT conparse.cpp]

// OURS: views of the world structures (layouts [STRICT] from this TU's code; serverde_impl.cpp has the

// The image multiplies by 255.0f here too (constant Client.exe 0x7f528) [STRICT].

```





## src/engine/client/clientde_impl_sys.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// OURS resource-only view; +0x124 is independently corroborated by strictly matched

// returns the bitmap, which is destroyed after the copy [STRICT Client.exe 0xbf90].

```




### remaining compiler history



```text

// Private reconstruction fragment for the Blood II 2.1 LT1 ClientDE blit routines.

// Bounded source fragment for clientde_impl_sys.cpp.

```





## src/engine/client/clientmgr_client_deps_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// [STRICT sm_FindObject] (J)

// [STRICT sm_SetupError] (A) name

// +0x0 [STRICT sm_CreateNewID, sm_FindObject, cm_FindObject] (J,A)

// +0x4 [STRICT sm_FindObject, cm_FindObject] (J,A)

// +0x00 [STRICT GetPhysicsVector] (A)

// +0x14 [STRICT serverde_impl.cpp GetGlobalForce] (ours: names of the force fields)

// +0x20 [STRICT SetForce]

// +0x2c [STRICT SetForce]

// out-of-line COMDAT (0x20fef, emitted with server_interface.cpp's neighbours) [STRICT both].

```




### history paragraphs



```text

// +0x178 [STRICT sm_CacheEasyStuff (OT_MODEL, OT_SPRITE),

```





## src/engine/console/concommand.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/console/conparse.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/console/console.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: scratch build against Blood II 2.1 Client.exe; strict status recorded separately.

// OURS: cursorRect.left is re-read from the local copy after con_GetTextWidth (native stack reload) (strict).

// OURS: native branchless line=(line==lineHead)?0:line in the removal loop (strict).

// OURS: local visibleLines and native store order (console, visibleLines, top, bottom, left, right) (strict).

// OURS: tail insertion before lineHead (native store order), unsigned lineCount test (native jbe), windows.h OutputDebugStringA import declaration (native IAT hoist) (strict).

```




### history paragraphs



```text

// con_PrintString: list order follows native store order (tail insertion) and is strict in this candidate.

```





## src/engine/core/CSBase.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/core/de_memory.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```




### header review



```text

// The two functions not linked into Server.dll are linked into Client.exe and verified strict there

```





## src/engine/core/dhashtable.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/core/impl_common.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Views (OURS) of the engine structures this TU reads; offsets [STRICT] from its code.

```




### final comment history



```text

// Verified: Server.dll / Client.exe strict (scripts/build_engine.py -> engverify); residues in the report.

```





## src/engine/core/impl_common.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

// int return [STRICT serverde_impl.cpp: test eax]

// DRESULT: slot type [STRICT impl_common.cpp]

// DBOOL: slot type [STRICT impl_common.cpp]

```




### history paragraphs



```text

// Evidence: Shogo Linux symbols, released AppHeaders slots and retail callers.

// Original header: impl_common.h (descendant filename); attribution details remain below.

// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.

// OURS: header text, comments and uncertain names are reconstruction work, not original source.

//

// impl_common.h -- helper routines shared by the client and server implementations (impl_common.cpp).

//

// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.

// Original: impl_common.cpp is a Blood II 2.1 translation unit (C:\proj\DE\Shared\impl_common.cpp in the

//   Shogo 2.2 debug build; link order Huffman < impl_common < lasm). The header name is a hypothesis

//   (AVP2-Reconstructed and Jupiter include "impl_common.h" from s_net.cpp).

// Declarations: every name and parameter list is a Shogo Linux server.dll symbol (GCC 2.95 mangling,

//   analysis/sibling_symbols.json), in that build's address order; return types are ours where the

//   mangling does not carry them (from the Blood II callers: void unless a result is used), except that

//   functions stored in the ClientDE / ServerDE tables take the slot types of the released client_de.h /

//   server_de.h (GetModelNodeTransform and UpperStrcmp DBOOL, InterpolateRotation DRESULT [STRICT

//   impl_common.cpp; ci_Init assigns them without casts]; serverde_impl.cpp keeps its identity casts:

//   without them its TU context shifts and si_AnyPointsOnBackside/Frontside stop matching). Only the

//   functions the atlas finds in Blood II 2.1 (Server.dll or Client.exe) are declared; the Linux build

//   also has ic_GetPerpendicularVector, ic_BuildFrameOfReference, ci_GetSphereBSPStatus,

//   ic_FindNodeByPoint, ic_EndCounter, ic_ReadCompressVector, ic_ReadCompressWorldPosition,

//   ic_FreeString and ic_Random (not located in 2.1; left out). ci_IsPointInsideBSP (Linux: same module;

//   2.1: Client.exe only, a client-interface function) is left out too: TU-context evidence -- with it

//   S_Net.cpp's context shifts and OnSoundUpdatePacket stops matching (recon/engine/LOG.md).

// CompWorldPos / CompRot: AVP2 layouts (7 / 6 bytes); Blood II FillPacketFromInfo has them on its stack

//   at the same sizes. Parameter names: ours.



```





## src/engine/core/lttimer.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// LT1 vs the seed: the elapsed time is CountMS() * 0.001f [STRICT fmul 0.001f, Server.dll 0x42574].

```





## src/engine/core/stringmgr.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): str_Init 0x29670 .. str_GetStringBytes 0x2991b.

```





## src/engine/effects/sprite_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Original header: unknown; OURS shared sprite layout view. Verification: strict consuming Client.exe TUs.

```





## src/engine/filesystem/client_filemgr_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Names: Shogo Mac symbols; types/layouts follow strict Blood II engine headers and measured field offsets.

```




### final comment history



```text

// Verified: private Client.exe VC5 scratch build with strict engverify; final per-function status in the report.

```





## src/engine/filesystem/de_file.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/filesystem/streamsim.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Evidence: Shogo Linux symbols and the strictly verified streamsim.cpp unit.

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/input/input_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: Client.exe input.cpp compile context; DirectInput 5 selected from the official DX6 SDK.

```





## src/engine/modules/bindmgr.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/modules/classbind.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/modules/shellbind.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   dsys_interface.cpp's SB_* values (0, 1, 2) and -1 on success [STRICT].

//   compared with BIND_CANTFINDMODULE [STRICT test eax].

// 12 bytes [STRICT malloc(0xc)].

```





## src/engine/networking/Huffman.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```




### final comment history



```text

// Removes and returns the node with the smallest count.

// OURS: definition position (hypothesis, measured with compiler_kb try --peers). The ancestors (Shogo

// Linux, Mac) define PopSmallest between HBNode::Count and HuffmanBuilder::Begin; at that position the

// Server stays strict but the Client does not (the other local orders give the reverse): the residue is an

// id-ordered key comparison of the two element loads, and the Client-only Huffman::Decode puts the Client's

// front-end ids at a different phase than the Server's. Defined directly before its user Save, both images

// are strict.



```




### header review



```text

//   pc_UncompressPacket): it is written below under DE_CLIENT_COMPILE, binary-guided (2026-10-22, Codex

//   lane codex-huffbody); the other three have no Blood II copy and stay out (LT1 bodies unknown).

```




### provenance/history separation



```text

// TU context: VC5's operand order of commutative operations depends on what precedes a function in

//   its TU (docs/seed_pass/util.md section 2).

// PopSmallest is a static, non-inline function: Client.exe (/O2, which expands only inline functions)

//   calls it, and both images place it right after Save. VC5 emits a static after its first user wherever

//   the source defines it (VC5-CTX-13), so the image order does not show the definition position; the

//   position below (directly before its user Save) is OURS, measured (see the definition).



```





## src/engine/networking/Huffman.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/networking/LocalDriver.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Packet buffer (0x1c bytes [STRICT new 0x1c]). Holders are kept on a size-sorted free list and

// 0xa0 bytes [STRICT new 0xa0]; vtable Server.dll 0x424f8 (CBaseDriver's 26 slots + 4).

```




### history paragraphs



```text

// Code generation [STRICT, both modules]: every function of the file is compiled without optimization

```





## src/engine/networking/PacketCompress.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// [STRICT pc_CompressPacket] (OURS: name)

```




### provenance/history separation



```text

// Seed: none. Provenance: BINARY_DECOMPILED from Server.dll (verified strict), names from the Shogo Linux

```





## src/engine/networking/PacketCompress.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/networking/lmessagehelper.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

//   Vtable order [STRICT]: Blood II 2.1 Server.dll 0x42bf0 = {0x28aa8, 0x28b38, 0x28b6d, 0x28bd2}.

```





## src/engine/networking/netmgr.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/networking/ratetracker.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Layout (total, seconds, cycle time) as managers netmgr_lt1.h [STRICT IncSendCounter / IsClientInTrouble].

```





## src/engine/objects/dobject_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// (A) inline: Blood II 2.1 inlines it as a DBOOL (byte) test in sm_AddObjectToWorld [STRICT].

// +0x18 [STRICT sm_UpdateInBspStatus: NULL = not in the BSP] (ours)

// +0x28 [STRICT con_DisableWMPhysics: FLAG_BOXPHYSICS] (A) (engine strand)

// +0x2c [STRICT FillPacketFromInfo] (A)

// +0x30 [STRICT FillPacketFromInfo] (A)

// +0x34 [STRICT sm_RemoveObjectFromWorld] (A)

// +0x38 [STRICT sm_ClearAutoDeactivate] (A)

// +0x44 [STRICT FillPacketFromInfo] (A)

// +0x54 [STRICT FillPacketFromInfo] (A)

// +0x60 [STRICT sm_ClearAutoDeactivate; sm_CreateServerData = 1.0] (A)

// +0x64 [STRICT sm_CreateServerData = 1.0] (ours)

// +0x68 [STRICT sm_MergeClientChangeLists] (A)

// +0x6a [STRICT game_serialize.cpp] (A)

// +0x6c [STRICT ShouldSendToClients: != the current PVS visit's code] (A)

// +0x6e [STRICT sm_AddObjectToWorld] OT_ (A); signed char: movsx index loads [STRICT sm_InitExtraData/sm_TermExtraData]

// +0x6f [STRICT se_InitWorldModel] (A)

// +0x74 [STRICT GetPhysicsVector] (A)

// +0x80 [STRICT GetPhysicsVector, UpdateObject] (A)

// +0x8c [STRICT game_serialize.cpp] (A name; float: Shogo Linux operator<<<float>)

// +0x90 [STRICT game_serialize.cpp] (A name)

// +0x94 [STRICT game_serialize.cpp] (A name)

// +0x98 [STRICT MoveObject.cpp DetachObjectStanding] (A)

// +0x9c [STRICT MoveObject.cpp SetObjectStanding] (A)

// +0xa0 [STRICT MoveObject.cpp SetObjectBoundingBox] (A)

// +0xac [STRICT MoveObject.cpp SetObjectBoundingBox] (A)

// +0xb8 [STRICT game_serialize.cpp, MoveObject.cpp SetupWorldModelDims] (A)

// +0xc4 [STRICT MoveObject.cpp DetachObjectsStandingOn] (A)

// +0xd0 [STRICT MoveObject.cpp SetObjectStanding] (A)

// +0xdc [STRICT sm_ClearAutoDeactivate, sm_ActivateObject] IFLAG_ (A)

// +0x124 [STRICT] (A) (AVP2: +0x124 too)

```




### history paragraphs



```text

// +0x00 [STRICT sm_ClearAutoDeactivate: m_pNext == &m_WTLink means

```





## src/engine/objects/game_serialize.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// slmessagehelper.cpp) [STRICT]. Name ours.

// The size the object messages may grow to (ours: name; 0x2000 [STRICT]).

```





## src/engine/objects/objectmgr.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: full strict Server.dll and Client.exe builds; om_Term is strict in both images (wave 6).

```




### size/history annotations



```text

// Native Server.dll 0x1af2d (43 bytes); Shogo Linux om_ClearSerializeIDs__FP11ObjectMgr_t follows om_IncFrameCode.

```





## src/engine/physics/MoveObject.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   movsd [STRICT per function]. The inline functions are the ones the Shogo Linux build defers as inline

// Views (OURS) of the world structures this file reads; offsets [STRICT] from this file's code.

```





## src/engine/physics/motion.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// +0x00 [STRICT GetPhysicsVector] (A)

// +0x14 [STRICT serverde_impl.cpp GetGlobalForce] (ours: names of the force fields)

// +0x20 [STRICT SetForce]

// +0x2c [STRICT SetForce]

```




### provenance/history separation



```text

                    // OURS: scalar name; staging proven by Shogo debug 0x34769..0x3478e.

```





## src/engine/physics/moveobject.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

// Used internally by MoveObject.cpp (A names; offsets [STRICT MoveObject.cpp]).

// MoveObject flags (A names; values [STRICT SMoveAbstract::MoveAttachments: 0xd]).

```




### history paragraphs



```text

							// the declaration count they were matched with (serverde_impl.cpp si_AnyPointsOn*: LOG.md)

	// Inline (A, Shogo Linux MoveState::SetupCall / Inherit); Server.dll keeps out-of-line copies after

	// MoveObject (0x1641c, 0x1642c).



```





## src/engine/platform/win32/counter.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/platform/win32/dsys_interface.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/platform/win32/dsys_interface.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Client.exe /O2): every ClientGlob offset below is used by a strictly matched

```





## src/engine/rendering/interface_helpers.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// AVP2 source ancestry; seven Client helper bodies strictly verified in private builds.

```




### final comment history



```text

// Candidate-local interface_helpers.h contains ordinary measured LT1 views; it does not import Jupiter SDK inline assembler.

```




### header review



```text

// Blood II correspondence is supported by seven Client.exe strict bodies and Shogo Mac warp anchors; the native TU boundary remains an inference.

```




### remaining compiler history



```text

	// OURS (sonnet-missing): statement form measured against Client.exe 0x2fda0 (VC5 SP3 /O2, 100 B byte-identical in a


	// scratch compile); the AVP2 ternary form compiles to 112 B and does not match.




```






### final workflow labels


### Initial evidence

```text
// AVP2 source ancestry; seven Client helper bodies reconstructed in private builds.
// RECONSTRUCTION CANDIDATE -- sibling-source-guided interface helper TU.
```


## src/engine/rendering/load_pcx.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Client.exe /O2, pcx_Create 0x353c0): REZ_PCXHDR = 0x80 bytes (bitsPerPixel +3,

```





## src/engine/rendering/text_mgr.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   5-6-5 or 5-5-5 after the renderer's GetBufferFormat (RenderStruct +0xa4) [STRICT masks].

```





## src/engine/server/ClassMgr.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```





## src/engine/server/ClassMgr.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// +0x2c [STRICT CServerMgr::PreUpdateObjects] ticks this update (OURS: names;

```





## src/engine/server/S_Net.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Object change flags (LT1 s_object.h; values [STRICT FillPacketFromInfo], names AVP2).

```





## src/engine/server/S_Object.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// name: Shogo 2.2 debug ASSERT text; value [STRICT sm_SetObjectStateFlags]

// (A) names; value 5 [STRICT UpdateObject]

// GetProp* functions of serverde_impl (AVP2 layout; dalloc(propLen + 0x5b) [STRICT]).

```





## src/engine/server/ServerMgr.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/server/s_Object.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

// The flags that keep an object in the world tree (LT1 value [STRICT CanOptimizeObject]; later released

// first user, sm_UpdateInBspStatus in S_Object.cpp [STRICT]. AVP2 has it in s_object.h.

```




### final comment history



```text

// Verified: Blood II 2.1 Server.dll 0x19ea is this inline, emitted out of line (VC5 /Ob1 declined

```





## src/engine/server/server_extradata.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```





## src/engine/server/server_interface.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json. CServerMgr's constructor/destructor

```





## src/engine/server/servermgr_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// worker's decision. Compiled into every staging TU, so every [STRICT] offset below is re-proven by

//   [STRICT fn]  offset/size used by the strictly matched (EXACT_MATCH) function fn, compiled from this

// [STRICT sm_AllocateID] (J) name

// [STRICT sm_AllocateID, sm_FindInFreeList] (J)

// [STRICT sm_CreateNewID] (ours; AVP2: MAX_OBJECTIDS)

// [STRICT ResizeUpdateInfos] (J)

// [STRICT sm_FindObject] (J)

// [STRICT sm_SetupError] (A) name

// [STRICT sm_RemoveAllObjectsFromWorld] (A)

// [STRICT sm_StartCachingFiles] (A) (in m_InternalFlags)

// [STRICT sm_MergeClientChangeLists, SendToClientsInWorld] (A)

// [STRICT BootPlayer] (J) name

// [STRICT CMoArray<DRecord>::Insert, sm_CreateNewID, sm_FindObject] 8 bytes. (J) DRecord;

// +0x0 [STRICT sm_CreateNewID, sm_FindObject, cm_FindObject] (J,A)

// +0x4 [STRICT sm_FindObject, cm_FindObject] (J,A)

// 'and [x+0x14], ~1', sm_RemoveAllUnusedSoundData 'test byte [x+0x14], 1' [STRICT]. Jupiter has

// +0x00 [STRICT sm_RemoveAllUnusedSoundData dl_RemoveAt] (J)

// +0x0c [STRICT FindSoundData] (J)

// +0x10 [STRICT worker CSoundData::Init 0x28e5f] (J)

// +0x14 [STRICT UntouchAllSoundData, sm_RemoveAllUnusedSoundData] (J)

// +0x00 [STRICT interlink.cpp] LINKTYPE_ (A)

// +0x04 [STRICT CSoundTrack::GetObject (0x1e573), interlink.cpp] (A)

// +0x08 [STRICT interlink.cpp] (A)

// +0x0c [STRICT interlink.cpp] (A)

// +0x10 [STRICT interlink.cpp] (A)

// Server.dll 0x29038 (SoundTrack.cpp) [STRICT]

// Server.dll 0x2922d (SoundTrack.cpp) [STRICT]

// out-of-line copy is 0x1c2a7 (s_client.cpp's COMDAT) [STRICT].

// +0x0c [STRICT] (A)

// +0x10 [STRICT UpdateSounds] (A)

// +0x14 [STRICT sm_RemoveAllUnusedSoundTracks] (A)

// +0x18 [STRICT] (A)

// +0x28 [STRICT UpdateSounds] (A)

// +0x2c [STRICT] (A)

// +0x30 [STRICT] (A)

// +0x34 [STRICT] PLAYSOUND_ (A)

// +0x38 [STRICT GetObject] (A)

// SmartPointer<CPacket> (Shogo Linux symbols), whose operator=(CPacket*) is Server.dll 0xe1c2 [STRICT].

// +0x00 [STRICT sm_CreateServerData] (A)

// +0x0c [STRICT sm_CreateServerData, sm_DestroyServerData] (A)

// +0x10 [STRICT sm_CreateServerData] (A)

// +0x14 [STRICT sm_CreateServerData, sm_ClearAutoDeactivate] (A)

// +0x18 [STRICT] (A)

// +0x1c [STRICT] (A)

// +0x20 [STRICT sm_RemoveAllObjectsFromWorld] (A)

// +0x24 [STRICT sm_RemoveAllObjectsFromWorld] (A)

// +0x28 [STRICT sm_CreateServerData] (A)

// +0x2c [STRICT sm_CreateServerData; ObjectBank ctor/dtor] (A m_pSFXMsg)

// +0x30 [STRICT sm_CreateServerData] (A)

// +0x34 [STRICT sm_CreateServerData] (J m_pSkin; AVP2 has 4 skins)

// +0x38 [STRICT sm_CreateServerData, sm_DestroyServerData] (A)

// +0x44 [STRICT sm_ClearChangedObjectList] (A) (AVP2 +0x50)

// +0x48 [STRICT sm_MergeClientChangeLists] (A) (AVP2 +0x58)

// (A) inline: Blood II 2.1 inlines it as a DBOOL (byte) test in sm_AddObjectToWorld [STRICT].

// +0x18 [STRICT sm_UpdateInBspStatus: NULL = not in the BSP] (ours)

// +0x28 [STRICT con_DisableWMPhysics: FLAG_BOXPHYSICS] (A) (engine strand)

// +0x2c [STRICT FillPacketFromInfo] (A)

// +0x30 [STRICT FillPacketFromInfo] (A)

// +0x34 [STRICT sm_RemoveObjectFromWorld] (A)

// +0x38 [STRICT sm_ClearAutoDeactivate] (A)

// +0x44 [STRICT FillPacketFromInfo] (A)

// +0x54 [STRICT FillPacketFromInfo] (A)

// +0x60 [STRICT sm_ClearAutoDeactivate; sm_CreateServerData = 1.0] (A)

// +0x64 [STRICT sm_CreateServerData = 1.0] (ours)

// +0x68 [STRICT sm_MergeClientChangeLists] (A)

// +0x6a [STRICT game_serialize.cpp] (A)

// +0x6c [STRICT ShouldSendToClients: != the current PVS visit's code] (A)

// +0x6e [STRICT sm_AddObjectToWorld] OT_ (A); signed char: movsx index loads [STRICT sm_InitExtraData/sm_TermExtraData]

// +0x6f [STRICT se_InitWorldModel] (A)

// +0x74 [STRICT GetPhysicsVector] (A)

// +0x80 [STRICT GetPhysicsVector, UpdateObject] (A)

// +0x8c [STRICT game_serialize.cpp] (A name; float: Shogo Linux operator<<<float>)

// +0x90 [STRICT game_serialize.cpp] (A name)

// +0x94 [STRICT game_serialize.cpp] (A name)

// +0x98 [STRICT MoveObject.cpp DetachObjectStanding] (A)

// +0x9c [STRICT MoveObject.cpp SetObjectStanding] (A)

// +0xa0 [STRICT MoveObject.cpp SetObjectBoundingBox] (A)

// +0xac [STRICT MoveObject.cpp SetObjectBoundingBox] (A)

// +0xb8 [STRICT game_serialize.cpp, MoveObject.cpp SetupWorldModelDims] (A)

// +0xc4 [STRICT MoveObject.cpp DetachObjectsStandingOn] (A)

// +0xd0 [STRICT MoveObject.cpp SetObjectStanding] (A)

// +0xdc [STRICT sm_ClearAutoDeactivate, sm_ActivateObject] IFLAG_ (A)

// +0x124 [STRICT] (A) (AVP2: +0x124 too)

// [STRICT sm_RemoveObjectFromWorld] (A) name

// [STRICT sm_AddObjectToWorld: = 0x44] (A) name

// [STRICT sm_AddObjectToWorld] (A) name

// [STRICT sm_RemoveObjectFromWorld] (A) name

// [STRICT] (A) name

// [STRICT sm_DestroyServerData] (A) name

// [STRICT] (A) name

// +0x0c [STRICT sm_EndCachingFiles] (ours; Jupiter GetFilename())

// +0x40 [STRICT se_LoadModel] (A)

// +0x44 [STRICT sm_StartCachingFiles, sm_EndCachingFiles] MODELFLAG_ (A)

// +0xf4 [STRICT FillPacketFromInfo] (ours; AVP2 m_Anims)

// [STRICT] (A)

// +0x04 [STRICT FillPacketFromInfo] ms

// +0x1c [STRICT ServerStringKeyCallback] (A)

// +0x0c [STRICT UpdateServerObjectStuff] (A)

// +0x10 [STRICT ServerStringKeyCallback] the instance

// +0x14 [STRICT sm_EndCachingFiles, FillPacketFromInfo] (Linux GetCurAnim)

// +0x1c [STRICT FillPacketFromInfo, se_InitModel: or byte; game_serialize.cpp: 2 bytes; shellnet SwitchModelAnim: and word] AT_ (A)

// +0x30 [STRICT FillPacketFromInfo]

// +0x38 [STRICT FillPacketFromInfo] ms into the animation

// sizeof 0x44 [STRICT BackupExtraData: 0x11 dwords]

// [STRICT se_InitModel] (A)

// +0x12c [STRICT UpdateServerObjectStuff: trk_Update(&+0x12c)] (ours: name)

// +0x17c [STRICT FillPacketFromInfo] om_GetNumHiddenNodes entries (ours)

// [STRICT FillPacketFromInfo] (A)

// +0x40 [STRICT PreUpdateObjects: auto-deactivation needs vis data] (de_mainworld: leaf-list data size; name ours)

// +0x44 [STRICT sm_UpdateClientInWorld: FindPointInTree] (A)

// +0x5c [STRICT sm_UpdatePuttingInWorld] (A; type in s_client.cpp)

// +0x60 [STRICT sm_UpdatePuttingInWorld] (A)

// +0x68 [STRICT CServerMgr::LoadWorld] (name ours)

// +0x6c [STRICT CServerMgr::LoadWorld] (name ours)

// +0xdc [STRICT CreateTheWorldObject, se_InitWorldModel] (ours)

// +0xe0 [STRICT se_InitWorldModel] (A)

// +0xec [STRICT se_InitWorldModel] (A)

// +0xf8 [STRICT UpdateObject: remove-if-outside extents] (ours)

// +0x104 [STRICT UpdateObject] (ours)

// +0x11c [STRICT se_InitWorldModel] (A)

// +0x00 [STRICT FillPacketFromInfo] (A; AVP2 +0x04)

// +0x128 [STRICT FillPacketFromInfo] (ours)

// +0x12c [STRICT MoveObject.cpp RetransformWorldModel] (A)

// +0x128 [STRICT FillPacketFromInfo] (ours)

// +0x1ac [STRICT FillPacketFromInfo] (A)

// +0x13c [STRICT FillPacketFromInfo] (A HPOLY)

// +0x128 [STRICT FillPacketFromInfo] (A)

// [STRICT ResizeUpdateInfos, sm_AllocateID] 4 bytes

// [STRICT s_client.cpp].

// 0xc bytes [STRICT DoEndWorld]

// +0x04 [STRICT sm_OnNewConnection: 5.0 / 15.0] (ours: name; A m_Unknown4)

// +0x08 [STRICT sm_AddOrQueueClientMessage] (A m_Unknown8) (engine strand)

// +0x00 (A) [STRICT LTTimer::LTTimer calls Counter::Counter(0)]

// +0x0 [STRICT s_client.cpp]

// +0x004 [STRICT FillInPlaysoundMessage] (A)

// +0x008 [STRICT FillInPlaysoundMessage] (A; released AppHeaders struct, 0x130)

// Server-side client; 0x2d8 bytes [STRICT sm_OnNewConnection: new + memset(0x2d8)]. No user-declared

// +0x00 in CServerMgr::m_Clients [STRICT sm_OnNewConnection] (A)

// +0x0c [STRICT OnHelloPacket] (A)

// +0x10 [STRICT OnHelloPacket] (A)

// +0x14 [STRICT OnClientUpdatePacket] (A)

// +0x24 [STRICT sm_OnNewConnection = 35.0] (A m_Unknown12C)

// +0x2c [STRICT DoEndWorld] (A) (AVP2 +0x134)

// +0x5c in the parent's m_Attachments [STRICT sm_AttachClient] (A)

// +0x68 [STRICT sm_AttachClient] (A)

// +0x6c [STRICT con_SpawnObject] (A)

// +0x78 [STRICT SendToClient] (A)

// +0x84 [STRICT sf_AddUsedFile] (A)

// +0x88 [STRICT ResizeUpdateInfos, sm_AllocateID] (J)

// +0x8c [STRICT sm_FreeClient] (J)

// +0x9c [STRICT sm_UpdateClientInWorld] (J)

// +0xa0 [STRICT HandleCommandChanges] (A)

// +0x2a0 [STRICT HandleCommandChanges] (A)

// +0x2a4 [STRICT s_DisassociateClientsFromObjects] (J)

// +0x2ac [STRICT BootPlayer, GetPlayerInfo] (J)

// +0x2ae [STRICT s_record.cpp] demo playback client's recorded ID (ours)

// +0x2b0 [STRICT sm_MergeClientChangeLists] CLIENT_ (A)

// +0x2b4 [STRICT OnConnectStagePacket] (A)

// +0x2b8 [STRICT sm_AddOrQueueClientMessage] CFLAG_ (A)

// +0x2bc [STRICT InternalGetPlayerName] (ours; Jupiter m_Name)

// +0x2c0 [STRICT BootPlayer, GetPlayerInfo] (J)

// +0x2c4 [STRICT CreateServerEvent] (A)

// +0x2d4 FileIDInfo by file ID [STRICT sm_GetClientFileIDInfo] (A)

// [STRICT] (A)

// [STRICT OnHelloPacket] (A)

// UsedFile_t, members (A)); every offset [STRICT server_filemgr.cpp].

// +0x10 [STRICT con_ShowUsedFiles] filename -> UsedFile

// fts_AddFile arguments, as an inline call does) [STRICT].

// +0x00 [STRICT sf_AddUsedFile] (A)

// +0x04 [STRICT GetSoundData] (A)

// +0x08 [STRICT sf_AddUsedFile] (A)

// +0x0c [STRICT sf_AddUsedFile] (A)

// +0x10 [STRICT sf_OpenFile2] (A)

// engine strand: TreeType enum (4 bytes) [STRICT AddResources: 50*4]

// +0x00 [STRICT GetPhysicsVector] (A)

// +0x14 [STRICT serverde_impl.cpp GetGlobalForce] (ours: names of the force fields)

// +0x20 [STRICT SetForce]

// +0x2c [STRICT SetForce]

// out-of-line COMDAT (0x20fef, emitted with server_interface.cpp's neighbours) [STRICT both].

// 0x2663d [STRICT]

// 0x266b5 [STRICT]

// 0x266f7 [STRICT]

// 0x266fe [STRICT]

// 0x26743 [STRICT]

// 0x267b0 [STRICT]

// 0x26b66 [STRICT]

// 0x26ba0 [STRICT]

// 0x26f9e [STRICT]

// 0x26fb1 [STRICT]

// 0x26fb5 [STRICT]

// 0x270b8 [STRICT]

// 0x27ae7 [STRICT] (R) name

// 0x27b67 [STRICT] (A) name

// 0x27ce2 [STRICT]

// 0x2813d [STRICT]

// 0x27c90 [STRICT]

// 0x27eb9 [STRICT]

// 0x27edb [STRICT]

// 0x2881a (S) [STRICT serverde_impl.cpp]

// 0x27cff (S) [STRICT si_PlaySound: DBOOL]

// +0x004 [STRICT sm_RemoveAllSounds] (A)

// +0x020 [STRICT RemoveSounds] (A)

// +0x03c [STRICT] (A)

// +0x04c [STRICT] (A)

// +0x05c [STRICT sm_SetupError, GetErrorCode] (A)

// +0x060 [STRICT sm_SetupError] (A)

// +0x198 [STRICT sm_RemoveAllObjectsFromWorld] SIFLAG_ (A)

// +0x1a0 [STRICT DoEndWorld; LoadWorld sets 1] (A) (AVP2 0x664: "changed objects go on m_pChangeListHead")

// +0x1a4 [STRICT Init; sm_ConnectClientToWorld: m_FileID] (A) (engine strand)

// +0x1a8 [STRICT GetPhysicsVector] (S MotionInfo; AVP2 GetMotionState())

// +0x1e8 [STRICT Init: new(8){vtable 0x42bc0, this}; Term: delete] (A)

// +0x1f4 [STRICT DoRunWorld] (A)

// +0x1f8 [STRICT Init] (A) (engine strand: the timing block in the

// +0x21c [STRICT sm_PlayDemo = 0]

// +0x2f4 [STRICT] (A)

// +0x304 [STRICT Init: SetCacheSize(5000) = word +0x31e] (ours: name)

// +0x324 [STRICT Init = 0]

// +0x328 [STRICT Init = 0]

// +0x32c [STRICT Init/Term] new(8) + ctor 0x28a96 (ours: name;

// +0x330 [STRICT Init/Term] (ours: name)

// +0x338 [STRICT Init/Term] (ours: name)

// +0x340 [STRICT Init/Term] (A)

// +0x344 [STRICT AddResources, SetupGlobals] (A)

// +0x37c [STRICT sm_FinishUpdateFrame] (A)

// +0x3f8 [STRICT ResizeUpdateInfos] (J,A)

// +0x3fc [STRICT sm_CreateNewID] (J,A)

// +0x400 [STRICT sm_CreateServerData; INIT hs_CreateHashTable(500, 2)] (J,A)

// +0x404 [STRICT] (J,A)

// +0x410 [STRICT] (J,A)

// +0x41c [STRICT sm_RemoveAllObjectsFromWorld] (J,A)

// +0x440 [STRICT] (J,A) (cache words +0x448/+0x44a; Init SetCacheSize(100))

// +0x44c [STRICT sm_ClearChangedObjectList] (A)

// +0x450 [STRICT] (J,A)

// +0x770 [STRICT AddResources] (A)

// +0x7ac [STRICT SetGameInfo] (J,A)

// +0x7b0 [STRICT SetGameInfo] (J,A)

// +0x808 [STRICT Init = 0; s_record.cpp] FILE* of the demo recording (ours)

// +0x80c [STRICT Init = 0; sm_PlayDemo] the demo file being played (ours)

// +0x810 [STRICT Init = 0; sm_ReadDemoData] (ours)

// +0x814 [STRICT Init = 0; sm_ReadDemoData] (ours)

// +0x818 [STRICT sm_PlayDemo, sm_StopDemoPlayback] (ours)

// check = 3 units); the set is chosen so S_Net.cpp keeps the context its strictly verified functions need

// Server.dll 0x4f5c0 [STRICT SetupGlobals] (J)

// Server.dll 0x4f5c4 [STRICT SetupGlobals] (A)

// Server.dll 0x4f5a0 [STRICT] (J)

// +0x04 [STRICT sm_ClearAutoDeactivate] (ours)

// +0x98 [STRICT DoStartWorld: =TRUE] (ours: name)

// +0x9c [STRICT DoStartWorld, DoEndWorld: Release] (A m_World.m_pWorldStream)

// +0xac [STRICT se_InitWorldModel: w_FindWorldModel(&+0xac)] (ours)

// +0x00 [STRICT FillPacketFromInfo] (A m_Offset.m_Pos)

// +0x0c [STRICT FillPacketFromInfo] (A m_Offset.m_Rot)

// +0x1e [STRICT sm_RemoveObjectFromWorld] (A)

// +0x20 [STRICT FillPacketFromInfo] (A)

// +0x24 [STRICT sm_RemoveObjectFromWorld] (A)

// MID_PARENTATTACHMENTREMOVED (10): (R) released AppHeaders serverobj_de.h [STRICT].

// Server.dll 0x4f588 [STRICT] (J,A)

// +0x00 [STRICT sm_DestroyServerData] (A)

// +0x0c [STRICT sm_CreateNextObject: dword store] (A)

// +0x12 [STRICT sm_CreateNextObject: dalloc(0x14 + strlen)] (A)

// [STRICT] (A)

// [STRICT] (A)

// [STRICT] (A)

// [STRICT DoEndWorld] (A) name

// [STRICT DoRunWorld] (A)

// [STRICT DoEndWorld] (A)

// out-of-line COMDAT in Server.dll, inlined into Client.exe's sm_AddObjectToWorld [STRICT both].

// CSoundTrack::Term (inline, SoundTrack.h): Server.dll 0x26c19 [STRICT], inlined in Client.exe.

// COMDAT with SoundTrack.cpp at Server.dll 0x291b1 [STRICT]. The Linux build splits the change-list add

```




### history paragraphs



```text




// SLMessageHelper (Shogo Linux name): 8 bytes, out-of-line constructor 0x28a96 {vtable 0x42bf0,


// CServerMgr*}; no virtual destructor (Term: plain delete). The full declaration (LMessageHelper base,


// the 4 virtuals) is lmessagehelper.h, included by slmessagehelper.cpp only: this TU-context-neutral


// stand-in keeps the declaration count S_Net.cpp was matched with (recon/engine/LOG.md).




                          // serverde_impl si_AnyPointsOn* / S_Net / s_client declaration-count windows




// worker's reconstruction (recon/engine/DE/Shared), hs_* API

// NOTE for the worker: +0x14 is a flags DWORD (bit 0 = touched): UntouchAllSoundData does

// worker: 0x28e5f

// worker: 0x28ed0

// +0x10 (worker CSoundData::Init 0x28e5f) (J)

// Some sounds the client has to tell us when it's done (A; mask 0x228 [STRICT Server.dll 0x1e591,

// +0x00 [STRICT sm_ClearAutoDeactivate: m_pNext == &m_WTLink means

// +0x178 [STRICT sm_CacheEasyStuff (OT_MODEL, OT_SPRITE),

// 0x26c3b (engine strand: server_interface) BOOL [STRICT: 32-bit returns]

// +0x1ec [INIT =0 last; STRICT SMoveAbstract::GetCollisionInfo, DoTouchNotify] (A)

// +0x220 [INIT m_NetMgr.Init("SERVER_PLAYER"); STRICT BootPlayer] (A)

// +0x378 [INIT =0; STRICT CreateTheWorldObject] (ours)

// +0x3dc [INIT (.., 0xa, 32, 32); STRICT sm_GetClientFileIDInfo: 0xa-byte FileIDInfo] (A m_BankCAC)

// +0x43c [INIT =0; STRICT sm_Fn1F935] (ours)

// +0x464 [INIT; STRICT con_SpawnObject: ServerDE::GetClass, CreateObjectProps] (A)

// +0x7a8 [INIT =0; STRICT LoadObjects] (A) PropEntry list

```




### final comment history



```text

// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original

// worker's decision. Compiled into every staging TU, so every  offset below is re-proven by

//   every TU, shift strict functions in C_Util, MoveObject, NetMgr, S_Net, s_client, shellnet

```




### header review



```text

// RECONSTRUCTED HEADER -- Blood II reconstruction project, seed pass "managers"; NOT original


// Monolith source. Staging only (build/seedpass/managers); adoption into recon/engine is the Server.dll


// reconstructed decision. Compiled into every staging TU, so every  offset below is re-proven by


// each build (scripts/seed_mgr_build.py) -- a wrong offset breaks an EXACT match.




//   (fn)  offset/size used by the reconstructed (EXACT_MATCH) function fn, compiled from this


//                header with the Blood II toolchain (Server.dll /O1 and Client.exe /O2)




// TU-context note: every typedef here shifts the symbol context of all TUs including this header (one


// check = 3 units); the set is chosen so S_Net.cpp keeps the context its reconstructed functions need


// (Server OnSoundUpdatePacket: a window of 8 mod 16; Client CMoArray<BYTE>::Insert: a ~256-wide window) after


// the s_client.cpp and serverde_impl.cpp additions (recon/engine/LOG.md 2026-10).




// OURS: TU-context guard. Two member-function declarations that the earlier draft carried here (as a


// stand-in for the world stream at MainWorld+0x9c); serverde_impl.cpp (si_AnyPointsOn*) and


// game_serialize.cpp (sm_RestoreNextObject) only match with them in the declaration count, NetMgr.cpp


// (CheckUnguaranteedInternal, Server) and s_client.cpp (sm_ProcessNagledPackets, sm_UpdateClientInWorld,


// Client) only without them.




```




### provenance/history separation



```text

// CSoundData (C:\proj\DE\win\SoundData.cpp; worker's recon/engine/DE/win/SoundData.h has the class).

```




### Additional member evidence

m_DemoFramesRemaining receives DEMOREC_FRAME counts through sm_UpdateDemoPlayback and is decremented once per simulation frame. m_TestRadiusSqr is the squared-distance comparison bound; ordinary objects intentionally omit the padding added to m_Radius. The unrelated WorldBsp DDWORD m_Unk_64 remains opaque.


### Additional member evidence

m_DemoFramesRemaining receives DEMOREC_FRAME counts through sm_UpdateDemoPlayback and is decremented once per simulation frame. m_TestRadiusSqr is the squared-distance comparison bound; ordinary objects intentionally omit the padding added to m_Radius. The unrelated WorldBsp DDWORD m_Unk_64 remains opaque.

## src/engine/server/slmessagehelper.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// The object's serialize ID (save games): DObject +0x6a [STRICT ReadObjectFL / WriteObject] (ours: name).

// CPacket::m_ErrorFlags bit 0 [STRICT]: the message is being saved / loaded (object references go by

```





## src/engine/world/de_world_lt1.h


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

// Layouts: [STRICT] from the Blood II 2.1 Server.dll code of de_mainworld.cpp (w_LoadWorldBsp's reads

```





## src/engine/world/parse_world_info.cpp


### Initial evidence

### comment audit



Moved history and original evidence annotations (verbatim):



```text

//   VEC_CLAMP); BOOL (int) result [STRICT push 1 / pop eax]; no ParseLightTableRes in this TU (the

```





## src/engine/client/setupobject.cpp


### Initial evidence

### history paragraphs



```text

// Private ordinary-source candidate. Include into the private setupobject TU after its

```




### final comment history



```text

// The existing ClientShell.cpp local views, repeated here only for this candidate.

// model_Load at 0x36170 is the parent-supplied strict v6 body. The synchronous

```




### remaining compiler history



```text

// model_Load at 0x36170 is the parent-supplied reconstructed body. The synchronous

```





## src/engine/client/shellnet.cpp


### Initial evidence

### history paragraphs



```text

// shellnet.cpp -- CClientShell's network side: the server-to-client packet handlers, the update

// unpacking and the handler table. Blood II 2.1 Client.exe 0x590a0..0x5ce4f (client only; link order

// shellbind.cpp < shellnet.cpp < slmessagehelper.cpp).

//

// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.

// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/client/shellnet.cpp (LT2.2 Talon,

//   byte-matched VC6 decompilation; structure, handler set, most names) back-evolved to LT1 from the

//   Client.exe code. Jupiter runtime/client/src/shellnet.cpp (secondary evidence: ReadEndPacket,

//   m_ServerPeriod, g_CV_UpdateRate) was read, not copied.

// Original file name: shellnet.cpp (Jupiter/AVP2 name; the LT1 evidence -- the Mac Shogo client's

//   traceback symbols, build/sibling_symbols/pef_retail10_2000-11_Shogo.json -- lists these functions as one

//   block in this order: SwitchModelAnim .. CClientShell::GetClientObject).

// Names: the Mac Shogo client symbols (SwitchModelAnim, PrintPacketDebugInfo, UnpackObjectChange,

//   ReadNewObjectInfo, OnYourIDPacket, OnLoadWorldPacket, OnUnloadWorldPacket, ReadPlaySound,

//   ReadNewSoundInfo, ReadObjectRemoves, ReadEndPacket, OnPacketGroupPacket, OnUpdatePacket,

//   ReadSoundSubPacket, ReadObjectSubPacket, OnUpdatePacket_C, OnUnguaranteedUpdatePacket(_C),

//   OnMessagePacket, OnChangeObjectFilenamesPacket, OnConsoleVar, OnSkyDef, OnInstantSpecialEffect,

//   OnClientObjectID, OnPortalFlagsPacket, RelightWorldPoints, w_DoFogLookup, OnFogLightPacket,

//   OnPreloadListPacket, OnNetProtocolVersionPacket, OnCTablePacket, the CClientShell methods, and the

//   callees' names / parameter types); the RETURN_ERROR strings ("OnMessageGroupPacket",

//   "ReadObjectSubPacket", "OnUpdatePacket_C", ...). Handler IDs: InitHandlers' stores into the

//   256-entry table (Client.exe 0x491730).

// LT1 vs the seed: one tracker per model (the animation byte: index | 0x80 looping, a 0..255 percent);

//   SwitchModelAnim checks the index; colors arrive as two bytes of nibbles expanded through

//   CClientShell::m_ColorTable; full-resolution positions / rotations as floats, others through

//   ic_ReadCompressWorldPosition / ic_ReadCompressRotation; attachments are followed by the model's

//   hidden-node list; sounds have no pitch, user data or fading; unguaranteed updates carry the flags in

//   the object ID word and a single animation byte; compression tables (OnCTablePacket) and the _C

//   handlers decompress with Huffman tables sent by the server; the fog light packet relights the

//   world's fog table (no global light, light animations, peer auth, thread loading in LT1).

// Inline budget (VC5 /O2; the decisive evidence for the packet reads): the handlers read through the

//   one-line CPacket accessors ReadByte() / ReadWord() / ReadDWord() / ReadFloat() / WriteByte() (Shogo

//   Linux symbols; packet.h, under this TU's guard), not ReadType directly: each accessor is a free inline

//   site and its ReadType child gets the share (budget - charges) / (1 + pending sites after it), which

//   is why the image calls the FIRST reads of a function out of line and inlines the later ones. With

//   packet.h's ASSERT(( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen) kept as an expression (the

//   StdLith release ASSERT, see GoodLinkList.h below) the ReadType cost equals the original's: the call

//   patterns of all 11 reading functions match the image. CClientMgr::SetupError (inline over

//   cm_SetupError) and CClientShell::GetWorld() (inline) are such sites too (OnUpdatePacket,

//   ReadPlaySound). Function order follows the Mac Shogo symbol order (ReadSoundSubPacket and the inline

//   ReadObjectSubPacket after OnUpdatePacket: OnUpdatePacket's operand order depends on it).

// Ours: the edits, the comments, names marked OURS.



```




### provenance/history separation



```text

                                    //   (x) in inline bodies -- it counts in VC's inline budget (packet.h ReadType)

```





## src/engine/core/quat_lt1.h


### Initial evidence

### history paragraphs



```text

// SEED-PASS CANDIDATE HEADER (Blood II reconstruction, math strand) -- NOT original Monolith source.

```




### final comment history



```text

//  - parameters without const (codegen-neutral; LT1 has no const-correct math API).

```





## src/engine/effects/linesystem.cpp


### Initial evidence

### history paragraphs



```text

// Private candidate for the unmapped Client.exe line-system unit (RVA 0x33210..0x33919).

```




### size/history annotations



```text

// Target ClientDE callback, RVA 0x33210 (53 bytes), public identity from AppHeaders slot +0x2ec.

// Target ClientDE callback, RVA 0x33250 (84 bytes), public identity from AppHeaders slot +0x2f0.

// Target ClientDE callback, RVA 0x332b0 (728 bytes), public identity from AppHeaders slot +0x2f4.

// Target ClientDE callback, RVA 0x33590 (653 bytes), public identity from AppHeaders slot +0x2f8.

// Target RVA 0x33820 (189 bytes), semantically proven as the extents helper by its callers/body.

// Target ClientDE callback, RVA 0x338e0 (57 bytes), public identity from AppHeaders slot +0x2fc.

```





## src/engine/effects/polygrid.cpp


### Initial evidence

### history paragraphs



```text

// and pg_Init's strict-oracle field accesses.

```





## src/engine/models/model_ops.cpp


### Initial evidence

### history paragraphs



```text

// BINARY_GUIDED ordinary-source candidate for Client.exe 0x382f0 / Server.dll

```




### header review



```text

// Exact original declaration placement is unknown; this source context passes local strict verification.

```




### ours_node_scale evidence



```cpp

unsigned long ours_unknown0c; DVector ours_node_scale, ours_node_translation;

scale.x = ours_node_a->ours_node_scale.x +

(ours_node_b->ours_node_scale.x - ours_node_a->ours_node_scale.x) * g_CreateTransformPercent;

scale.y = ours_node_a->ours_node_scale.y +

(ours_node_b->ours_node_scale.y - ours_node_a->ours_node_scale.y) * g_CreateTransformPercent;

scale.z = ours_node_a->ours_node_scale.z +

(ours_node_b->ours_node_scale.z - ours_node_a->ours_node_scale.z) * g_CreateTransformPercent;

DVector ours_node_scale, ours_node_translation;  // OURS: as in AnimNode_t.

nodeB->ours_node_scale.x, 0.0f, 0.0f, nodeB->ours_node_translation.x,

0.0f, nodeB->ours_node_scale.y, 0.0f, nodeB->ours_node_translation.y,

0.0f, 0.0f, nodeB->ours_node_scale.z, nodeB->ours_node_translation.z,

```




### ours_node_translation evidence



```cpp

unsigned long ours_unknown0c; DVector m_Scale, ours_node_translation;

shift.x = ours_node_a->ours_node_translation.x +

(ours_node_b->ours_node_translation.x - ours_node_a->ours_node_translation.x) * g_CreateTransformPercent;

shift.y = ours_node_a->ours_node_translation.y +

(ours_node_b->ours_node_translation.y - ours_node_a->ours_node_translation.y) * g_CreateTransformPercent;

shift.z = ours_node_a->ours_node_translation.z +

(ours_node_b->ours_node_translation.z - ours_node_a->ours_node_translation.z) * g_CreateTransformPercent;

DVector m_Scale, ours_node_translation;  // OURS: as in AnimNode_t.

nodeB->m_Scale.x, 0.0f, 0.0f, nodeB->ours_node_translation.x,

0.0f, nodeB->m_Scale.y, 0.0f, nodeB->ours_node_translation.y,

0.0f, 0.0f, nodeB->m_Scale.z, nodeB->ours_node_translation.z,

```




### ours_translation evidence



```cpp

struct ours_AnimKeyFrame1c { float ours_translation[3]; float ours_quaternion[4]; };

ours_local_matrix.m[0][3] = pKey1->ours_translation[0] +

(pKey2->ours_translation[0] - pKey1->ours_translation[0]) * g_CreateTransformPercent;

ours_local_matrix.m[1][3] = pKey1->ours_translation[1] +

(pKey2->ours_translation[1] - pKey1->ours_translation[1]) * g_CreateTransformPercent;

ours_local_matrix.m[2][3] = pKey1->ours_translation[2] +

(pKey2->ours_translation[2] - pKey1->ours_translation[2]) * g_CreateTransformPercent;

```




### ours_quaternion evidence



```cpp

struct ours_AnimKeyFrame1c { float m_Translation[3]; float ours_quaternion[4]; };

pKey1->ours_quaternion,

pKey2->ours_quaternion,

```




### ours_rotation evidence



```cpp

float ours_rotation[4];

quat_Slerp(quat, pKey1->ours_rotation, pKey2->ours_rotation, g_CreateTransformPercent);

```




### ours_position evidence



```cpp

float ours_position[3];

local.m[0][3] = pKey1->ours_position[0] +

(pKey2->ours_position[0] - pKey1->ours_position[0]) * g_CreateTransformPercent;

local.m[1][3] = pKey1->ours_position[1] +

(pKey2->ours_position[1] - pKey1->ours_position[1]) * g_CreateTransformPercent;

local.m[2][3] = pKey1->ours_position[2] +

(pKey2->ours_position[2] - pKey1->ours_position[2]) * g_CreateTransformPercent;

```




### ours_children evidence



```cpp

ours_ModelNode38 *ours_children; unsigned long ours_child_count_34;

ours_AnimKeyFrame1c *ours_keyframes; AnimNode_t *ours_parent2c, *ours_children;

&ours_node_a->ours_children[ours_child_index],

&ours_node_b->ours_children[ours_child_index],

```




### ours_model_node evidence



```cpp

ours_ModelNode38 *ours_model_node; void *ours_animation04, *ours_vertexData08;

ours_child_index < ours_node_a->ours_model_node->ours_child_count_34;

if (ours_node_a->ours_model_node->ours_HasFlag(4))

```




### ours_keyframes evidence



```cpp

ours_AnimKeyFrame1c *ours_keyframes; AnimNode_t *ours_parent2c, *m_pChildren;

pKey1 = ours_node_a->ours_keyframes + g_iCreateTransformKeys[0];

pKey2 = ours_node_b->ours_keyframes + g_iCreateTransformKeys[1];

```




### ours_frames28 evidence



```cpp

OursNodeTransformFrame1c *ours_frames28;

pKey2 = nodeA->ours_frames28 + g_iCreateTransformKeys[0];

pKey1 = nodeA->ours_frames28 + g_iCreateTransformKeys[0];

pKey2 = nodeB->ours_frames28 + g_iCreateTransformKeys[1];

```




### ours_flags_2e evidence



```cpp

char ours_unknown00[0x2e]; unsigned char ours_flags_2e, ours_unknown2f;

unsigned char ours_HasFlag(unsigned char flag) const { return ours_flags_2e & flag; }

```




### ours_flags2e evidence



```cpp

unsigned char ours_flags2e;

if (ours_modelNode->ours_flags2e & 4)

if ((((OursNodeTransformModelNodeView *)nodeA->ours_modelNode00)->ours_flags2e & 4) && nodeA != nodeB)

```




### ours_child_count_34 evidence



```cpp

ours_ModelNode38 *m_pChildren; unsigned long ours_child_count_34;

ours_child_index < ours_node_a->m_pModelNode->ours_child_count_34;

```




### ours_name00 evidence



```cpp

if (stricmp(pModelView->ours_animRecordsf4[i].ours_name00, pName) == 0)

```




### ours_animation04 evidence



```cpp

ours_ModelNode38 *m_pModelNode; void *ours_animation04, *ours_vertexData08;

```




### ours_modelNode00 evidence



```cpp

void *ours_modelNode00;

ours_modelNode = (OursNodeTransformModelNodeView *)nodeA->ours_modelNode00;

if ((((OursNodeTransformModelNodeView *)nodeA->ours_modelNode00)->m_Flags & 4) && nodeA != nodeB)

```




### ours_parent2c evidence



```cpp

ours_AnimKeyFrame1c *m_pKeyFrames; AnimNode_t *ours_parent2c, *m_pChildren;

OursNodeTransformAnimNode34 *ours_parent2c;

nodeA = nodeA->ours_parent2c;

nodeB = nodeB->ours_parent2c;

```




### remaining compiler history



```text

// OURS: parse state as separate function-scope locals, in this declaration order.

// Measured: this order reproduces the Client.exe (/O2) frame (commandPos at +0, nArgs +4,

// args +8, argBuffer +0x80) and the Server.dll (/O1) frame (argBuffer lowest, nArgs at

// -4), where commandPos lives in the dead pModel parameter slot.



// Private ordinary-source fragment for Client.exe 0x37940 / Server.dll 0x14baf.

// Include the lead-owned common model-layout header before this fragment. Its

```




### ours_animRecordsf4 evidence



```cpp

if (stricmp(pModelView->ours_animRecordsf4[i].m_pName, pName) == 0)

return (ModelAnim_t *)&pModelView->ours_animRecordsf4[i];

```




### ours_animCountf8 evidence



```cpp

for (i = 0; i < pModelView->ours_animCountf8; ++i) {

```




### ours_commandStringd0 evidence



```cpp

if (!pView->ours_commandStringd0)

commandPos = pView->ours_commandStringd0;

```




### ours_lodStartDistb4 evidence



```cpp

pView->ours_lodStartDistb4 = (float)atof(args[1]);

```




### ours_lodIncrementb8 evidence



```cpp

pView->ours_lodIncrementb8 = (float)atof(args[1]);

```




### ours_lodMaxDistbc evidence



```cpp

pView->ours_lodMaxDistbc = (float)atof(args[1]);

```




### ours_mipmapDistAddc0 evidence



```cpp

pView->ours_mipmapDistAddc0 = (float)atof(args[1]);

```




### ours_drawIndexedDistd8 evidence



```cpp

pView->ours_drawIndexedDistd8 = (float)atof(args[1]);

```




### Function identity left unchanged

Proposal only: `model_RecurseAndCreateTransforms` → `model_RecurseAndCreateTransforms`. Shogo Linux name already cited above the recursive transform body.

### Function identity left unchanged

Proposal only: `ours_HasFlag` → `HasFlag`. Returns flags & supplied flag.

### Function identity left unchanged

Proposal only: `ours_GetNode` → `GetNode`. Indexes node pointer table.


### Function identity left unchanged

Proposal only: `model_RecurseAndCreateTransforms` → `model_RecurseAndCreateTransforms`. Shogo Linux name already cited above the recursive transform body.

### Function identity left unchanged

Proposal only: `ours_HasFlag` → `HasFlag`. Returns flags & supplied flag.

### Function identity left unchanged

Proposal only: `ours_GetNode` → `GetNode`. Indexes node pointer table.

## src/engine/networking/Packet.cpp


### Initial evidence

### history paragraphs



```text

// SEED-PASS CANDIDATE (Blood II reconstruction, packet strand) -- NOT original Monolith source.

```




### final comment history



```text

// Ours: comments, local names, the placement of the debug ASSERTs (codegen-neutral in release).

```





## src/engine/objects/de_objects.cpp


### Initial evidence

### history paragraphs



```text

// +0x11c (de_world_lt1.h, strict world layout)

// OUR candidate for Blood II's DebugOut boundary, back-evolved from

```




### header review



```text

// and the eight corners copy its components; the AVP2 seed's halfX/halfZ floats were not strict.

```




### size/history annotations



```text

// 0x1dba0 (57 bytes) and Server.dll 0x890b (50 bytes).

```





## src/engine/objects/de_objects_lt1.h


### Initial evidence

### history paragraphs



```text

// Wave 4 (clientde_impl.cpp 0x4c40..0x6e00, 0xa1b0..0xaf30): PSParticle_t / ParticleSystem_t / PolyGrid_t (Shogo

```




### final comment history



```text

// de_objects_lt1.h -- LT1 client-object subclasses used by clientde_impl.cpp (layout draft).

// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, lineage-mining pass; NOT original source.

```





## src/engine/objects/leech.cpp


### Initial evidence

### history paragraphs



```text

// BINARY_DECOMPILED ordinary-source candidate for the Client Leech bank family.

```





## src/engine/objects/nexus.h


### Initial evidence

### history paragraphs



```text

// nexus.h -- the LT1 nexus: leeches attached to an engine object are told about its events.


//


// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.


// Location: the Shogo 2.2 beta debug server.dll asserts in "\Proj\De\Shared\nexus.h" (nexus_Term, line 0x78); the engine


//   source directory DE\Shared is where nexus.cpp / leech.cpp live.


// Evidence for the inline set (the -Od debug build keeps inlines out of line, so they show as functions):


//   nexus_Init  debug 0x30c20, called by model_Construct with (p+0x34, p): dl_TieOff((DLink*)&pNexus->m_LeechHead);


//               pNexus->m_pData = pData; return 0.


//   nexus_Term  debug 0x30c50, called by model_Destroy with (p+0x34): nexus_SendMessage(pNexus, 0, 0); assert that the


//               list is empty again (string "pNexus->m_LeechHead.m_pNext == (DLink*)&pNexus->m_LeechHead"); return 0.


//   Release: both expand inline in model_Construct / model_Destroy (Client.exe 0x37190 / 0x37220, Server.dll 0x145a5 /


//   0x1462f); nexus_SendMessage is the only out-of-line function (nexus.cpp: Client 0x41850, Server 0x1a318).


//   The Nexus structure is the released basetypes_de.h one (CheapDLink head + user data, "set in nexus_Init").


//   Jupiter / Shogo Linux / Shogo Mac nexus.h are the later class form (singly linked leeches) and are not copied.


// Ours: the Leech / LeechDef types, the leech bank, the g_BaseLeechDef extern and the Client leech inlines


//   nexus_CreateLeech / nexus_AddLeech live in leech_lt1.h, not here. Measured (candidates/sonnet-nexus/REPORT.txt), in


//   model_construct.cpp: the struct_bank.h part (+80 front-end ids) loses Server quat_ConvertToMatrixTransposed, the


//   g_BaseLeechDef extern loses Client model_GenerateGeometry, and the Leech types (+20) move Client


//   model_GetNodeTransform's front-end key comparisons out of the native window; this part alone (Init, Term) is


//   strict-neutral in both images.




```





## src/engine/platform/win32/timemgr.cpp


### Initial evidence

### history paragraphs



```text

// Private ordinary-source candidate for the missing Win32 time manager.

```





## src/engine/rendering/palette_mgr.cpp


### Initial evidence

### history paragraphs



```text

// BINARY_DECOMPILED reconstruction candidate; this is not recovered Monolith source.

```




### final comment history



```text

// and dtxmgr.cpp consumers both spell the palette tag DEPalette, so this candidate follows

```





## src/engine/rendering/render.h


### Initial evidence

### history paragraphs



```text

// OURS: candidate render.h API split; the exact Blood II header ownership is not recovered.

```





## src/engine/server/s_record.cpp


### Initial evidence

### final comment history



```text

//   BINARY_DECOMPILED from Server.dll (verified strict in Server.dll and Client.exe); every function name

```





## src/drivers/music/ima/JukeBox.h


### Initial evidence

### remaining compiler history



```text

		// Residue: instruction scheduling inside the inlined CMoArray ctor (LOG_ima.md).



```





## src/engine/world/FullIntersectLine.cpp


### Initial evidence

### remaining compiler history



```text

//   'worldHPoly' are ours -- VC5 (/Od) orders a function's locals in the frame by a hash of their

//   names, and these give i_IntersectSegment's frame (pBsp -4, counter -0xc, InvVV, VP, worldHPoly,

//   testMag -0x1c).



```




### provenance/history separation



```text

// Definition order: VC5 emits a static / inline function after the first function that references it,

//   in definition order, depth first -- the order below gives both images' function order

//   (i_IntersectSegment, Server, HandlePossible, BoundingBox, QuickSphere, Client, HPoly, Find,

//   TestWorldModels, MatVMul_H, FreeLinks); the Shogo Linux build lists the statics before

//   i_IntersectSegment too.



```





## src/engine/client/cobject_wave.cpp


### Initial evidence

### provenance/history separation



```text

// Names are hypotheses except where independently shared with the private sprite candidate.


// Verified: Client.exe strict exact at RVA 0x1bf0 in a private full-module build.




```





## src/engine/client/demo/DemoMgr.cpp


### Initial evidence

### provenance/history separation



```text

// Eleven methods strict in private probe; All eleven emitted methods require strict verification.

// OURS candidate: DemoMgr::StartPlayback, guided by AVP2-Reconstructed CDemoMgr::PlayDemo.




```





## src/engine/core/geomroutines_includes.cpp


### Initial evidence

### provenance/history separation



```text

// Candidate include-context hypothesis for the source-absent LT1 geometry TU.




```





## src/engine/effects/effects.cpp


### Initial evidence

### provenance/history separation



```text

// Native se_CreateData Client0x22af0 is reconstructed below; strict status requires the gate.




```





## src/engine/filesystem/client_filemgr.cpp


### Initial evidence

### provenance/history separation



```text

// OURS: the LT1 bodies are our reconstructions; offsets and control flow are recorded in the wave-5 report.


// Verified: private Client.exe strict build; only exact entries listed in the ten-function manifest count.




// Seeds: AVP2-Reconstructed/Jupiter used as structural evidence; source licence is unclear, so any


// integrated seed-backed material must remain in copy-range seed.json/edits.json form.




```





## src/engine/networking/ftclient.cpp


### Initial evidence

### provenance/history separation



```text

// 2026-10-14 (evidence, docs/vc5_phase_model.md section 4): ftc_ProcessPacket reads and writes through the LT1


//   typed wrappers; native calls ReadType<WORD>, ReadType<DWORD> and WriteType<WORD> out of line at every site


//   (the VC5 per-caller inline budget signature of wrapper calls). Its packet-ID test guards a block instead of


//   returning: native sends that path to the shared CPacketRef destructor test (0x23489, keeping the entry


//   xor edi,edi alive), which a return statement would fold past.




```





## src/drivers/audio/softsound/softsound.cpp


### Initial evidence

### provenance/history separation



```text

//                   original text, assert line numbers original, kept with #line); the release

//                   softsnd.dll proves the code strictly (scripts/build_drivers.py,

//                   recon/drivers/manifest.json). The four globals and their constructor arguments



```





## src/drivers/audio/softsound/sound.cpp


### Initial evidence

### provenance/history separation



```text

//                   lines original, kept with #line); the release softsnd.dll proves the code

//                   strictly (scripts/build_drivers.py, recon/drivers/manifest.json). The VEC_ and



//   matching notes (VC5 /O2, recon/drivers/LOG_softsound.md):

//     - explicit parentheses and (float) casts are kept where the release build proves them: VC5

//       folds / reassociates float constants and operands differently with and without them

//       ('(((float)n / size) * fDuration)', '((1.0 - t / time) * (float)GetBufSize())').

//     - 343.0f, 99900.0f and 57.29578f are const variables, not literals: the release build

//       divides by 99900.0f instead of multiplying with a folded reciprocal and places the three

//       ahead of all literal constants of the object (debug build: the same three, same order).

//     - FRAGILE: the x87 operand order of the dot products in si_Update3D depends on the compiler's

//       symbol heap (the order of the local declarations of si_Update3D, which was chosen by

//       search, and the TU context -- even the redundant '#define ASSERT assert' below). Re-run

//       scripts/build_drivers.py after any non-comment edit of this file.



```





## src/drivers/audio/softsound/soundbuffer.cpp


### Initial evidence

### provenance/history separation



```text

//                   line) from the unoptimised debug SoftSnd.dll of 1998-10-16; the release

//                   softsnd.dll proves the code strictly (scripts/build_drivers.py).



//   matching note : softsound.h is part of the TU context on purpose: without it VC5 loads the two

//                   operands of 'm_nDataSize + m_nDataStart' in the other order (operand order of

//                   commutative operations depends on the compiler's symbol heap).



```





## src/drivers/audio/softsound/voicemgr.cpp


### Initial evidence

### provenance/history separation



```text

//                   original, kept with #line); the release softsnd.dll proves the code strictly

//                   (scripts/build_drivers.py, recon/drivers/manifest.json).



```





## src/drivers/audio/dsndmgr/dsndmgr.h


### Initial evidence

### provenance/history separation



```text

//   class     : DEBUG_BUILD_GUIDED (layouts and inline functions proven by strict verification of

//               the functions that use them, scripts/build_drivers.py).



```





## src/engine/world/de_mainworld.cpp


### Initial evidence

### provenance/history separation



```text

// TU context (OURS, labelled): VC5's commutative operand order / CSE canonical order and some

//   register choices depend on the number of symbols declared before a function (recon/engine/LOG.md).

//   The static prototype block, the compile-time layout checks (LT1_CHECKOFFSET, typedefs only, no

//   code) and the position of w_ReadClientData (right before its only user) are the context that

//   makes both images' code; the real header set of the original TU is unknown.

// Verified (scripts/build_engine.py): Server.dll 27 of 28 EXACT (MatVMul COMDAT open);

//   Client.exe 29 of 30 EXACT (w_TransformWorldModel open).



```





## src/engine/filesystem/dstream.cpp


### Initial evidence

### provenance/history separation



```text

// TU context: with only bdefs.h + dstream.h one SIB byte of ReadString differs ([pStr+len] vs the

//   original [len+pStr]); VC5's operand order depends on the amount of preceding declarations

//   (docs/seed_pass/util.md section 2). Including the released server_de.h (the engine's own

//   interface header) reproduces it in both modules. That this file included server_de.h is OUR

//   hypothesis -- the original include list is unknown; it stands for "the real, larger context".



```





## src/engine/world/intersect_line.cpp


### Initial evidence

### provenance/history separation



```text

// Original translation-unit attribution remains unresolved; proof is per image in the ledger.




// Private source evidence/falsifiers: converge-engine-line-1011 and continue-line-1011.




```





## src/engine/core/bdefs.h


### Initial evidence

### provenance/history separation



```text




// OURS: sized integer names as used by the Jupiter seeds. Whether the LT1 engine spelled them this way


// (or DBYTE/D_WORD/DDWORD from basetypes_de.h) is unknown; codegen-neutral (they only appear in




```






### final workflow labels


### Initial evidence

```text
// build it expands to nothing. Expansion of the release form is ours (codegen-neutral).
```


## src/engine/server/s_net.h


### Initial evidence

### provenance/history separation



```text

void SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // S_Net.cpp 0x1e0a8 (void: strict definition)

```





## src/engine/resources/de_msg/Lang/EN/ltmsg.rc


### Initial evidence

### size/history annotations



```text

// OURS candidate; SIBLING_SOURCE_GUIDED strings/header; BINARY_GUIDED native wording and dialogs.

```





## src/drivers/audio/dsndmgr/DSNDMGR.CPP


### Initial evidence

### size/history annotations



```text

//                   line numbers, kept with #line); the release build (softsnd.dll) proves the code

//                   strictly (scripts/build_drivers.py, recon/drivers/manifest.json).



```



## src/engine/audio/client_music_mgr.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/audio/sound_buffer_stats.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/client/clientmgr_utils.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/client/client_interface.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/client/setupobject.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/console/client_console.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/console/consolecommands.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/console/engine_vars.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/core/client_time_data.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/core/debug_output.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/effects/effects.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/effects/particle_system.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/effects/surface_effect_lt1.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/filesystem/client_filemgr.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/filesystem/client_resource_load.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/filesystem/file_codes.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/filesystem/file_identifier.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/filesystem/file_ref.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/filesystem/server_filemgr.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/input/input_bindings.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/input/input_mgr.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/models/animtracker.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/models/model_ops.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/modules/shellbind.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/networking/ftserv.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/objects/leech_lt1.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/objects/objectmgr.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/objects/object_type_fns.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/physics/motion.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/physics/motion_inl.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/rendering/palette_lt1.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/rendering/render_hooks.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/rendering/render_host_lt1.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/rendering/shared_texture.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/rendering/surface_color_data.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/server/servermgr_inl.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/server/s_concommand.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/de_world.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/full_intersect_line.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/server_world.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/visit_pvs.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/world_fast_node.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/world_node.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/world/world_portal.h


### Initial evidence

Rename and constant evidence: renames.tsv and constants.tsv.


## src/engine/client/client.cpp


### Initial evidence

### Unresolved function names

ours_StartupCheck and ours_StartupInit remain unchanged: one returns TRUE and the other is empty; their native purpose and names remain unknown.


### Unresolved function names

ours_StartupCheck and ours_StartupInit remain unchanged: one returns TRUE and the other is empty; their native purpose and names remain unknown.


### final workflow labels


### Initial evidence

```text
// Lead-owned startup ABI. CmdLineArgs is the seed's pointer/count record,
// Private ordinary-source fragment for the Client startup body at RVA 0x3200.
// OURS private boundary declarations/prefix view, all measured in native3700.
```


## Historical round metadata

# Engine semantic cleanup



Hypothesis: proven member renames and comment cleanup preserve compiled output. Prediction: all accepted strict facts survive; falsifier: any strict loss or changed code/data/relocation output. Types, declarations and functions remain unchanged.






### General audit


### General audit

### Deferred audit



Opaque padding and initialization-only fields in the priority headers retain their placeholders. No function renames, directive changes, context-switch changes, casts or dead code removal proposed in this batch. Broader comment cleanup remains pending.




No unreachable #if 0 blocks were found in the eligible source files. No cast or declaration was removed without independent evidence that every image permits it.


No unreachable #if 0 blocks were found in the eligible source files. No cast or declaration was removed without independent evidence that every image permits it.

## The two open Server functions (2026-12-22)

`DoPointCollision` (Server 0x279a, 437 bytes, 14 differ) and `ClipBoxIntoTree2` (Server 0x2ee8, 1161 bytes, ours 1159).
Both are exact in Client.exe. What is left is the order of dot-product terms and one node address, which VC5 derives
from its symbol numbers.

- With synthetic numbering gaps between definitions (diagnostic only, never in `src/`), all 66 collision bodies of the
  two programs match at once. Four values of the Client-minus-Server numbering difference allow it (7, 9, 23, 25 modulo
  32), so the gaps do not identify the original declarations. The bodies themselves show no remaining discrepancy.
- No uniform shift of the numbering solves both. The distance from `g_pRequest` to the `pBN` local of `ClipBoxIntoTree2`
  is 232 symbols in the best-supported declaration order; the native code requires at most 205.
- A header chain modelled on Jupiter plus the BSP headers matches both functions but loses 14 other strict rows.
- Asymmetric parentheses, or repeating the indexed block lookup, also reach the Server bytes of `ClipBoxIntoTree2`.
  No reference source supports either, and the lookup form loses the Client match. Both were rejected.

The open question is which declarations stood between the collision globals and the box walker.

## Original names, 2026-12-22

Names taken over from the Shogo Linux and Mac symbols and from the Jupiter sources are listed in `engine_renames.tsv`.
Originals that are known but not used, because the declaration changes the compiler's symbol count and matches are lost:

- `MoveAbstract` is an abstract base class; `SMoveAbstract` and `CMoveAbstract` derive from it (Shogo Linux `__12MoveAbstract`,
  `__vt_12MoveAbstract`). Declaring the base costs about 50 functions, forward declaring the server class in
  `servermgr_lt1.h` as well costs 43. The parameters keep the type `SMoveAbstract`.
- `Model`, `ModelAnim`, `ModelNode`, `AnimTracker`, `AnimKeyFrame` and `MotionInfo` are the original tags. The sources use these
  names through typedefs; the tags keep `_t`.
- `FastNode_t` is the node type of `RecurseAndCallback`. Client.exe matches only with one more structure declared in
  `visit_pvs.cpp`, so `VisitFastNodeView` stays.
- `DRect_t` and `DWarpPt_t` are the types of `interface_helpers.cpp`; the local `LTRect` and `LTWarpPt` stay for the same reason.
- `TextureData_t` is the texture type in the Shogo Mac symbols. `render.cpp` declares its own `TextureData`: with one type and
  without the casts `r_ProcessAttachment` no longer matches.
- `CreateLocalDriver` and `g_bForceRemote` are the originals of `ld_CreateDriver` and `g_CV_ForceRemote`. `LocalDriver.cpp` is
  compiled inside `#pragma optimize("", off)`, which has no record in `syntax_evidence.json`.
