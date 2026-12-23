# Engine and driver reconstruction notes

Comments moved out of the sources on 2026-12-21, one section per file. Line numbers refer to revision `1ef5e2cfc`. The renames
with their evidence are in engine_renames.tsv, named constants in engine_constants.tsv, proposals for function names (not
applied, because a function's name is its identity) in engine_function_name_proposals.tsv. A second pass on
2026-12-23 shortened the comments again; what it took out is under that date in each section.

## src/engine/client/clientmgr_lt1.h

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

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

### Notes from the comment pass of 2026-12-23

- In the older field annotations TRACK denotes an offset seen via g_pClientMgr. C_Util.cpp is named in Shogo Mac tracebacks and sorts between bindmgr.cpp and classbind.cpp, consistent with the unit that uses much of this layout.

## src/engine/client/demo/clientmgr_lt1.h

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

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

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

### provenance/history separation

```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.

```

### Notes from the comment pass of 2026-12-23

- Client.exe 0xdf60-0x1037f. The g_DLinkBank(64, 1024) initializer at the start agrees with Jupiter clientmgr.cpp. Client console variable names follow its engine variable table at 0x878xx. Shogo Mac corroborates function order and names.
- Static functions occur before their first users in the Shogo order; VC5 emits them after the first user. cm_OnTextureBound is declared but not defined by the AVP2 equivalent. Its folded body does not establish a file location; cm_ supports the client manager placement.

## src/engine/client/C_Util.cpp

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

### header review

```text

            // OURS form: if/else texture store (measured: the ?: spelling is not strict).

```

### provenance/history separation

```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.

```

### Notes from the comment pass of 2026-12-23

- Client.exe 0x1600-0x2970 lies between bindmgr.cpp and classbind.cpp. Jupiter clientmgr.cpp and cutil.cpp have related structure; AVP2 cnet.cpp supports the command send path.
- Blood II cm_SetupError takes the manager explicitly and does not store the code. The C ClientShellDE call passes the shell first; the object map uses DRecord. The sound update field is at CClientMgr +0x840 and is not reset here.

## src/engine/console/consolecommands.cpp

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

### history paragraphs

```text

// OUR candidate body for the existing Scale callback registration.

```

### header review

```text

// attribution remains uncertain; strict proof is recorded per image in the ledger.

```

### Notes from the comment pass of 2026-12-23

- Client.exe command table is at 0x86600. Entry zero, BlastServer, shares the empty body at 0x4480 with renderer callback slot 12. The AVP2, Jupiter and NOLF2 files put con_BlastServer first and guard its body with _DEBUG.
- g_pClientMgr2 is at Client.exe RVA 0x90044, after g_ClientConsoleState at 0x8fff8 (size 0x4c) and before de_file data. The renderer callback used by the command at 0x179b0 is at VA 0x4911b0.
- AVP2-Reconstructed con_Scale is at LITHTECH 0x4229d0. Its later world-not-found branch has no counterpart in Blood II c_DoWorldCommand.

## src/engine/rendering/render.cpp

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

### final comment history

```text

// Candidate Render.cpp fragment from the LT1 sys-cache initialization in AVP2/Jupiter.

```

### header review

```text

// Blood II target layout and owner are hypotheses; the routine is independently strict-matched.

```

### Notes from the comment pass of 2026-12-23

- The callback aliases follow RenderDLLSetup and the Client binding names r_ProcessAttachment and ci_*. Shogo routine order and the matching later source support the render.cpp name, but the original path is uncertain.

## src/engine/networking/netmgr_lt1.h

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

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

### Notes from the comment pass of 2026-12-23

- The shared CNetMgr occupies CServerMgr +0x220 to +0x2f4, where m_Clients starts. The last member m_pMainDriver is at +0xd0. In older annotations W refers to the previous reconstructed Server.dll header.
- LatentPacket's allocation stride comes from CNetMgr::CNetMgr calling sb_Init with size 0x68 and cache 0x20. The packet view is supported by ObjectBank<LatentPacket>::Allocate and the destructor.

## src/engine/networking/NetMgr.cpp

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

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

### Notes from the comment pass of 2026-12-23

- Server.dll covers the unit at 0x1872a-0x1a0d0; Client.exe compiles its copy with /O2. AVP2 supplies the packet ID names and the m_ReadyQueue and m_bResend names.

## src/engine/server/ServerMgr.cpp

### Initial evidence

Member spelling, where changed, is reconstructed from the uses recorded in renames.tsv.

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

### Notes from the comment pass of 2026-12-23

- The server bank constructor and destructor occupy Server.dll 0x25d3a–0x25d70 (12-byte links, 32 per page). ClientMgr's bank at Client.exe 0xdf60–0xdfaf uses 12-byte links, a cache size of 64, and 1,024 preallocations.
- Shogo Mac TransferNetDriver at 0x2140c calls CNetMgr::SetMainDriver at 0x2147c. AVP2-Reconstructed has the same call.

## src/engine/input/input.cpp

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

### Notes from the comment pass of 2026-12-23

- Shogo Mac names input_Init and input_IsInitted (Client.exe 0x2c940 and 0x2ca70). The original input_Init return type is uncertain; the reconstruction uses int because the binary returns the full register. The DirectInput EnumDevices pointer supports the callback identification.
- Client.exe VAs 0x47fa3c and 0x47fa08 hold 0.5f and 0.0001f. Blood II converts its fixed-point samples with a float constant and accumulates elapsed time. AVP2 uses a three-sample floating-point average.
- Client.exe 0x2eeb0 uses the register assignment produced by the inert post-loop check in the AVP2 source. The compiler drops the branch but retains its effect on register allocation.

## src/engine/networking/DPlayDriver2.cpp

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

### Initial evidence

```text
// OURS: the per-iteration element local reproduces the Server 0x9df3 register order.
```

### Notes from the comment pass of 2026-12-23

- Blood II Server.dll CLocalDriver vtable 0x424f8 and Shogo Linux vtables establish the CBaseDriver default slots and signatures.
- The constructor vtable phases correspond to NetSession, the description extension and the buffered extension. The two base vtables share the released empty destructor. Client.exe 0x211f0 and Server.dll 0xe9cd show a four-byte allocation stride for the opaque array elements.
- The embedded default snapshot has a separate default constructor. Client.exe inlines the server-connection append at VA 0x420b18, where the insertion failure joins the success return.

## src/engine/networking/tcpdriver.cpp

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

### Initial evidence

```text
// 0x64bd0 and Server 0x29d1c. Retained here only as a dependency fragment if
// the integrator has not yet supplied this manifest-listed member.
```

### Notes from the comment pass of 2026-12-23

- SendTo has the Shogo Linux signature. Blood II Client.exe 0x64b60 and Server.dll 0x29cba pass a full sockaddr_in and require the send to return the full length.
- In Client.exe, CBaseDriver and BaseService have deleting destructors at 0x1ecb0 and 0x1f730, as in DPlayDriver2. The TCPNetSession deleting destructor at 0x1ecd0 is also the first slot of the replacement NetSession table.
- The override in slot 6 (Server.dll table 0x42c78, Client.exe 0x802a8) returns zero. The base LT_ERROR implementation would stop the server. TCPDriver::Update shares its empty body with CDPlayDriver2::Update.

## src/engine/models/model_construct.cpp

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

### Initial evidence

```text
        // Native stream geometry owns advancing face/UV cursors. Recreating
        // array indices each read was an invented rendition of this loop.
```

## src/engine/core/lasm.cpp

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

### Notes from the comment pass of 2026-12-23

- The previous unit attribution was DE/Shared/lasm.cpp. Shogo identifies lasm.cpp, but the original Blood II directory remains uncertain.
- Shogo Windows debug arithmetic handlers at 0x2b7ae, 0x2b88b, 0x2b8b4 and 0x2b8dd put the right operand at stack offset -4 and the left at -8. The original source array spelling is unknown.

## src/engine/models/model_views_lt1.h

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

### Notes from the comment pass of 2026-12-23

- The PVS request is 0x20 bytes. The inline constructor fills offsets 0x00–0x18 and VisitPVS uses offset 0x1c.
- Client.exe 0x4718b assigns the local client's world in the load-world transition. The Server.dll copy omits the assignment.
- The retail Server.dll console table begins at 0x47d24. ForceRemote, STracePackets, DelimitPackets, SCompressPackets, MeasurePackets, ConnTroubleCount and SendBandwidth use RVAs 0x4ee6c, 0x4ee1c, 0x47c24, 0x47c2c, 0x4ee20, 0x47c38 and 0x4ee30, respectively.

## src/drivers/audio/softsound/softsound.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

//   class     : DEBUG_BUILD_GUIDED (layouts proven by the strictly verified functions using them)

```

### Notes from the comment pass of 2026-12-23

- The October 1998 debug driver used a DLink with prev before next. Retail uses the older May 1998 header with next before prev. The copied InitSoundInfo settings begin at offset +0x50.

## src/engine/audio/SoundData.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Shogo debug Server.dll locates CSoundData::Init, Term, and the wave parser at 0x610a0, 0x61136, and 0x6114b. The byte counts and form IDs reuse the RIFF chunk header locals.

## src/engine/audio/SoundInstance.cpp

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project, engine wave 4; NOT original Monolith source.

```

## src/engine/audio/musicdriver.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// OURS candidate spelling, inferred from the paired AVP2 seed and native callers.

```

## src/engine/audio/soundbuffer.h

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

### Notes from the comment pass of 2026-12-23

- CSoundBuffer is 0x74 bytes with a five-slot vtable at Client.exe VA 0x4800b0. The 0x80-byte CStreamingSoundBuffer uses the vtable at 0x4800d0.

## src/engine/audio/soundinstance.h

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

### Notes from the comment pass of 2026-12-23

- Client.exe vtables are at VAs 0x480128 (base, 15 slots with pure virtuals at 4 and 6) and 0x480210 (local instance). The local inline constructor is emitted in SoundMgr.cpp at RVA 0x63690.

## src/engine/client/clientde_impl.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// RECONSTRUCTED SOURCE -- Blood II reconstruction project (lineage-mining pass + wave 4); NOT original source.

// Client.exe 0x15b40 [STRICT conparse.cpp]

// OURS: views of the world structures (layouts [STRICT] from this TU's code; serverde_impl.cpp has the

// The image multiplies by 255.0f here too (constant Client.exe 0x7f528) [STRICT].

```

### Notes from the comment pass of 2026-12-23

- Client.exe 0x49c0-0xaf94 follows client_filemgr.cpp (cf_CopyFile ends at 0x49b7) and precedes clientde_impl_sys.cpp. ci_IntersectSegment and the ctik_ functions occur first, as in the AVP2 object.
- The released headers supply the ClientDE, CommonLT and PhysicsLT member names. Shogo supplies LTClientDE, ClientCommonLT : SharedCommonLT, Eng_CPhysicsLT and names of engine callees. Error strings preserve original copy errors, including SPhysicsLT::SetObjectDims and ClientDE::OpenFile in ClientCommonLT::GetPointShade.
- Shogo Mac 0x9247c-0x92490 constructs forward, up and right for listener orientation. At 0x92590 and 0x925b0 it passes the second column as the fourth argument.
- Blood II diagnostic names also preserve CPhysicsLT::MovePushObjects in RotatePushObjects and ClientDE::GetServiceList in FreeServiceList.

## src/engine/client/clientde_impl_sys.cpp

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

### Notes from the comment pass of 2026-12-23

- Client.exe places the surface unit after clientde_impl.cpp and before ClientMgr.cpp, consistent with the Shogo initializer name. The original Blood II path remains inferred.
- CisSurface is 0x28 bytes in Blood II. The fixed 16-bit surface interface lacks the later alpha field and callbacks. cis_Init first builds a 32-entry table for expanding 5-bit channels to 8 bits, then sets up the surface bank, mask lookup and text manager.
- Palette-shift Client.exe RVAs by channel, right then left: red 0x8f8e4/0x8f6f8, green 0x8f788/0x8f8e0, blue 0x8f78c/0x8f780. RenderStruct slot offsets for GetBufferFormat, LockSurface and UnlockSurface are +0xa4, +0xb4 and +0xb8.
- Jupiter winclientde_impl.cpp supports the helper order and file-local visibility. For the bitmap conversion pointer calculation, the line pointer declarations precede width and height, but the code initializes the dimensions first.

## src/engine/client/clientmgr_client_deps_lt1.h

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0x3e13-0x4607 lies before conparse.cpp. The client macro DE_CLIENT_COMPILE comes from Jupiter. Client.exe inlines cc_UpperStrcmp; Server.dll leaves a body out of line.
- A leading # forces a console command. A leading $ toggles LASM and creates the LASM manager on demand (lasm_Create, Server.dll 0x12005). cc_SetConsoleVariable clears LASM mode, and only new variables reach the callbacks on that path. cc_FindCommand links only in Client.exe.

## src/engine/console/conparse.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0x4608-0x47ba is between the console command unit and counter.cpp. Unlike later source, Blood II supports only ordinary quotes, with no percent escapes or parenthesized tokens.

## src/engine/console/console.cpp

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

### Notes from the comment pass of 2026-12-23

- Console.cpp is an inferred unit name. Later Jupiter and AVP2 console layouts differ from Blood II.
- Shogo Mac glyph and border routines at 0x76e74, 0x76c64 and 0x76c74 share the channel masks inferred from Client.exe 0x15f10 and 0x16870.

## src/engine/core/CSBase.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0x485f-0x5104 is between counter.cpp and the file manager. ReadFromMessageString calls the nonvirtual LMessageImpl::OLD_ReadString (Shogo Linux name, Server.dll 0x12a5b) instead of the virtual interface.

## src/engine/core/de_memory.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### header review

```text

// The two functions not linked into Server.dll are linked into Client.exe and verified strict there

```

### Notes from the comment pass of 2026-12-23

- In Server.dll 2.1 the allocator lies between de_mainworld.cpp and dhashtable.cpp. The globals are g_MemoryUsage 0x4ece8, g_OldNewHandler 0x4ecec, g_nTotalFrees 0x4ecf0, g_pCleanupHandlers 0x4ecf4, g_nTotalAllocations 0x4ecf8, g_nAllocations 0x4ecfc and g_MemRefCount 0x4ed00. The global names follow later source.
- dm_HeapCompact at Client.exe 0x1c520 and dm_AddCleanupHandler at 0x1c610 are absent from Server.dll 2.1. Later source calls the latter dm_AddMemoryFailureCallback.

## src/engine/core/dhashtable.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- The unit lies between de_mainworld.cpp and DPlayDriver2.cpp. Blood II uses DLink, DDWORD and the released StdLith ObjectBank<HashElement> with block and cache sizes 32 and 64.

## src/engine/core/impl_common.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Views (OURS) of the engine structures this TU reads; offsets [STRICT] from its code.

```

### final comment history

```text

// Verified: Server.dll / Client.exe strict (scripts/build_engine.py -> engverify); residues in the report.

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0xea5c-0x110ec lies between Huffman.cpp and interlink.cpp; Client.exe 0x27d80-0x2c65f contains the same unit.
- Jupiter donor files under runtime/shared/src are mathlt_impl.cpp for transforms, impl_common.cpp for file lists, animation index, string free and random, compress.cpp for packet formats, geomroutines.cpp for perpendicular vectors, and shared_iltcommon.cpp and shared_iltphysics.cpp for interface methods.
- Shogo Linux -O0 stack layout supports declaration order in ic_SetupModelNodeTransform, ic_AlignRotation and ic_WriteYRotation. Client.exe ic_ReallyWriteCompressRotation leaves its first WriteType<DBYTE> out of line. The typed wrappers affect that cutoff.
- Separate Shogo debug object locals appear at 0x24cdc, 0x24d3e, 0x24e70, 0x2504e and 0x251e3. SetupRot at 0x29430 uses El(row, col), GetRotation at 0x29780 uses operator[], and Apply at 0x29a20 uses the flat El overload.

## src/engine/core/impl_common.h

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// LT1 vs the seed: the elapsed time is CountMS() * 0.001f [STRICT fmul 0.001f, Server.dll 0x42574].

```

### Notes from the comment pass of 2026-12-23

- Server.dll places LTTimer between LocalDriver.cpp and model_load.cpp. Its milliseconds-to-seconds scale is the float at Server.dll 0x42574.

## src/engine/core/stringmgr.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): str_Init 0x29670 .. str_GetStringBytes 0x2991b.

```

### Notes from the comment pass of 2026-12-23

- Shogo 2.2 server debug routines at 0x626e0-0x62c00 follow the same order. They show str_FormatString using LoadString and FormatMessage, a 5000-byte buffer and a 3*n+1 estimate, as well as _tcsinc/_tcscmp/_tcsicmp wrappers that call the MBCS routines.
- Blood II checks for null in CreateString, CreateStringAnsi, CopyString, Compare and GetStringBytes where Shogo debug asserts. str_GetString and str_GetNumStringCharacters are not linked in 2.1. g_bDebugStrings at Server.dll 0x4eea0 is named in Jupiter.

## src/engine/effects/sprite_lt1.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Original header: unknown; OURS shared sprite layout view. Verification: strict consuming Client.exe TUs.

```

### Notes from the comment pass of 2026-12-23

- The Blood II sprite layout is used by Client.exe 0x63c00-0x63ca0.

## src/engine/filesystem/client_filemgr_lt1.h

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

### Notes from the comment pass of 2026-12-23

- The directory C:\proj\DE\win\ comes from Shogo 2.2 debug paths. It is an inferred location for this Blood II header. Server.dll df_GetFileInfo at 0x5304 and df_FindNext at 0x5538 establish the 0x110-byte DFindInfo_t layout.

## src/engine/filesystem/streamsim.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Evidence: Shogo Linux symbols and the strictly verified streamsim.cpp unit.

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

## src/engine/input/input_lt1.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: Client.exe input.cpp compile context; DirectInput 5 selected from the official DX6 SDK.

```

### Notes from the comment pass of 2026-12-23

- The former header also credited Jupiter runtime/server/src/server_consolestate.h. This is a private DirectInput include view; the SDK declarations are included by reference.

## src/engine/modules/bindmgr.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

### Notes from the comment pass of 2026-12-23

- Jupiter's legacy copy at runtime/kernel/toport/src/bindmgr.h supports the BIND_* names and values. Server.dll 0x13ab returns 0 when LoadLibrary fails and -1 on success. Its output is a pointer and its signature lacks the later temporary-file flag.

## src/engine/modules/classbind.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Shogo 2.2 debug Server.dll functions at 0x5d80-0x5f17 sit between bindmgr.cpp and ClassMgr.cpp, as the Jupiter classbind.cpp name predicts. The 0x14-byte module record has two leading words that these functions do not use. Shogo calls an empty load hook at 0x5ede, comparable to Blood II Server.dll 0x1a356.

## src/engine/modules/shellbind.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

//   dsys_interface.cpp's SB_* values (0, 1, 2) and -1 on success [STRICT].

//   compared with BIND_CANTFINDMODULE [STRICT test eax].

// 12 bytes [STRICT malloc(0xc)].

```

### Notes from the comment pass of 2026-12-23

- The unit sits between ServerMgr.cpp and slmessagehelper.cpp in the linked image, supporting the shellbind.cpp name. AVP2-Reconstructed uses sb_LoadShellModule and sb_GetModule where Blood II has sb_LoadModule and sb_GetBindModule.
- The Server.dll caller recognizes SB_* results 0, 1 and 2, with -1 meaning success.

## src/engine/networking/Huffman.cpp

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

### Notes from the comment pass of 2026-12-23

- Server.dll 0xe3a7-0xea5c lies between FullIntersectLine.cpp and impl_common.cpp. Client.exe includes Huffman::Decode at 0x27920. Shogo Linux also names HNode::GetIndex, HNode::TracePath and ShowBytes, which have no Blood II 2.1 copies.

## src/engine/networking/Huffman.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0xe3a7-0xea5c establishes the layouts. HNode and HBNode are 0x10 bytes, HRep is eight bytes with bit count at +6 and Huffman is 0x814 bytes including 256 code entries and its node array. Shogo debug assertions also name pMain and cur. Blood II Begin and FeedData return zero; their declarations use DRESULT.

## src/engine/networking/LocalDriver.cpp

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

### Notes from the comment pass of 2026-12-23

- Server.dll 0x13048-0x1375f and Client.exe 0x35570-0x35dcb. Shogo's debug assertions name m_PacketHead, m_nBytesAlloced, m_AllocedLen, m_Data, pDelete and len at lines 87, 93, 286 and 287. The remaining fields follow AVP2-Reconstructed.
- Both retail images have a frame pointer throughout the unit but optimize the CMoArray::GetArray header template. The optimization pragma spelling is reconstructed.

## src/engine/networking/PacketCompress.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// [STRICT pc_CompressPacket] (OURS: name)

```

### provenance/history separation

```text

// Seed: none. Provenance: BINARY_DECOMPILED from Server.dll (verified strict), names from the Shogo Linux

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0x1b201-0x1b321 lies between Packet.cpp and the world-info parser.

## src/engine/networking/PacketCompress.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

### Notes from the comment pass of 2026-12-23

- Shogo 2.2 debug records C:\proj\DE\Shared\PacketCompress.cpp. Its Linux sibling emits IsMeasuring as a weak inline. The eight-byte PacketMeasure layout and the return types come from Server.dll 0x1b201-0x1b2ac.

## src/engine/networking/lmessagehelper.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

//   Vtable order [STRICT]: Blood II 2.1 Server.dll 0x42bf0 = {0x28aa8, 0x28b38, 0x28b6d, 0x28bd2}.

```

### Notes from the comment pass of 2026-12-23

- Server.dll SLMessageHelper vtable 0x42bf0 contains 0x28aa8, 0x28b38, 0x28b6d and 0x28bd2 in order. Shogo Linux names ReadObjectFL, WriteObject, WriteHStringArgList and GetWorld and gives their parameter types.

## src/engine/networking/netmgr.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

## src/engine/networking/ratetracker.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Layout (total, seconds, cycle time) as managers netmgr_lt1.h [STRICT IncSendCounter / IsClientInTrouble].

```

### Notes from the comment pass of 2026-12-23

- Server.dll places this unit between parse_world_info.cpp and s_client.cpp. RateTracker::Init(float) is absent from the linked server. The AVP2-Reconstructed bodies agree with Jupiter.

## src/engine/objects/dobject_lt1.h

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// slmessagehelper.cpp) [STRICT]. Name ours.

// The size the object messages may grow to (ours: name; 0x2000 [STRICT]).

```

## src/engine/objects/objectmgr.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: full strict Server.dll and Client.exe builds; om_Term is strict in both images (wave 6).

```

### size/history annotations

```text

// Native Server.dll 0x1af2d (43 bytes); Shogo Linux om_ClearSerializeIDs__FP11ObjectMgr_t follows om_IncFrameCode.

```

### Notes from the comment pass of 2026-12-23

- The retail Client.exe float at VA 0x47fc80 is the default radius, 1.0.
- Shogo ELF corroborates the nested DMAX in ModelGetRadius and the particle lifecycle: PSInit initializes bounds, resources, colors and the particle sentinel. PSTerm frees the bank entries before tying off the sentinel.
- The visit-code globals are at Client.exe VA 0x4890d8 and Server.dll VA 0x10049098.

## src/engine/physics/MoveObject.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

//   movsd [STRICT per function]. The inline functions are the ones the Shogo Linux build defers as inline

// Views (OURS) of the world structures this file reads; offsets [STRICT] from this file's code.

```

### Notes from the comment pass of 2026-12-23

- Shogo debug line 423 and Mac 0x6b20c witness the assertion in DoSolidWMCollision. Shogo Mac 0x6b464 and 0x6b46c witness the separate successful returns, also present in Jupiter.

## src/engine/physics/motion.cpp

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0x47bb-0x485e appears between the console code and CSBase. Its first function is the constructor. The client unit starts with cnt_NumTicksPerSecond at 0x17cb0. Blood II lacks the later g_CountDiv, CountDivSetter and CountPercent.

## src/engine/platform/win32/dsys_interface.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

### Notes from the comment pass of 2026-12-23

- Server startup obtains the object module and server shell from object.lto; sres.dll is the resource module. The leech-bank pair at Server.dll 0x1a2f4/0x1a30a is absent in Shogo Linux. Server.dll folds dsi_OnReturnError with df_Term at 0x25cdb.
- Client.exe 0x21490-0x22519 sits between dstream.cpp and dtxmgr.cpp. The client calls r_TermRender(mgr, 1) and r_InitRender(mgr, mode); dsi_ClientSleep passes through zero milliseconds, and dsi_DoErrorMessage checks the renderer's initialized state.

## src/engine/platform/win32/dsys_interface.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Client.exe /O2): every ClientGlob offset below is used by a strictly matched

```

### Notes from the comment pass of 2026-12-23

- The original header may have sat beside C:\proj\DE\win\dsys_interface.cpp. Client.exe ClientGlob is at VA 0x48eda0. The accessed offsets include main HWND +0x44, instance +0x48, caption +0x50, break-on-error +0x5c, active +0x60, renderer shutdown +0x70, key arrays +0x274/+0x404/+0x594, key count +0x724, console +0x728, input enabled +0x72c and exit text +0x730. Intervening fields follow Jupiter.

## src/engine/rendering/interface_helpers.cpp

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

### Initial evidence

```text
// AVP2 source ancestry; seven Client helper bodies reconstructed in private builds.
// RECONSTRUCTION CANDIDATE -- sibling-source-guided interface helper TU.
```

### Notes from the comment pass of 2026-12-23

- The AVP2 source hash is b52d3be8a1a0612fcb86d09bde617c775f9e0785367467b50a74400ee9f3b2d9. AVP2 source locations run 0x442130-0x443c60. The out-of-line Pixel32 cis_DrawWarp_T instances and bottom WarpPolyClip follow cis_DrawWarpSolidColor there at 0x443080-0x443c60.
- The donor's clip helpers are at AVP2 LITHTECH 0x442a00 (RCRightWarpClip), 0x442a60 (RCTopWarpClip) and 0x443300 (bottom WarpPolyClip). The LT1 helper header uses C++ layout views in place of Jupiter assembly.

## src/engine/rendering/load_pcx.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Client.exe /O2, pcx_Create 0x353c0): REZ_PCXHDR = 0x80 bytes (bitsPerPixel +3,

```

### Notes from the comment pass of 2026-12-23

- The PCX rectangle fields span +0x04?+0x0b, plane count is at +0x41 and bytes per line at +0x42. The loaded bitmap allocates 0x30f plus width times height bytes, including the 768-byte palette.

## src/engine/rendering/text_mgr.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

//   5-6-5 or 5-5-5 after the renderer's GetBufferFormat (RenderStruct +0xa4) [STRICT masks].

```

### Notes from the comment pass of 2026-12-23

- Client.exe 0x67090-0x67b72. Its position between the vis/PVS code and timemgr.cpp supports assigning it to text_mgr.cpp. cis_Init calls tmgr_Init at 0x670d0.
- The surface format comes from RenderStruct::GetBufferFormat (+0xa4). Blood II uses 16-bit 5-6-5 or 5-5-5 colours and lacks the later font spacing methods.

## src/engine/server/ClassMgr.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.

```

## src/engine/server/ClassMgr.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// +0x2c [STRICT CServerMgr::PreUpdateObjects] ticks this update (OURS: names;

```

### Notes from the comment pass of 2026-12-23

- The Shogo debug assertions `!pInfo->m_hServerResourceModule` and `m_ClassMgr.m_pServerShell` give the two member spellings. Blood II Server.dll ClassMgr.cpp 0x15c1–0x19e9 zeros 0x34 bytes for CClassMgr and allocates 0x3c bytes per CClassData.
- Jupiter uses a CGLLNode base in the first eight bytes of CClassData. Those bytes still have an unknown role in Blood II.

## src/engine/server/S_Net.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Object change flags (LT1 s_object.h; values [STRICT FillPacketFromInfo], names AVP2).

```

### Notes from the comment pass of 2026-12-23

- Shogo debug ToModel at 0x225d0 is called at 0x48b66, 0x49068, and 0x490d2. The related type checks follow debug 0x1fac0, 0x41aa0, 0x41920, and 0x41960.
- Shogo debug 0x49276 and 0x49285 use DWORD indices in packet grouping. Debug 0x4a535 compares the current and previous command buffers with separate loop indices.

## src/engine/server/S_Object.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// name: Shogo 2.2 debug ASSERT text; value [STRICT sm_SetObjectStateFlags]

// (A) names; value 5 [STRICT UpdateObject]

// GetProp* functions of serverde_impl (AVP2 layout; dalloc(propLen + 0x5b) [STRICT]).

```

## src/engine/server/ServerMgr.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

## src/engine/server/s_Object.h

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.

```

## src/engine/server/server_interface.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Verified (Blood II 2.1 Server.dll, strict): see manifest.json. CServerMgr's constructor/destructor

```

## src/engine/server/servermgr_lt1.h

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

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// The object's serialize ID (save games): DObject +0x6a [STRICT ReadObjectFL / WriteObject] (ours: name).

// CPacket::m_ErrorFlags bit 0 [STRICT]: the message is being saved / loaded (object references go by

```

## src/engine/world/de_world_lt1.h

### comment audit

Moved history and original evidence annotations (verbatim):

```text

// Layouts: [STRICT] from the Blood II 2.1 Server.dll code of de_mainworld.cpp (w_LoadWorldBsp's reads

```

## src/engine/world/parse_world_info.cpp

### comment audit

Moved history and original evidence annotations (verbatim):

```text

//   VEC_CLAMP); BOOL (int) result [STRICT push 1 / pop eax]; no ParseLightTableRes in this TU (the

```

## src/engine/client/setupobject.cpp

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

### Notes from the comment pass of 2026-12-23

- Shogo Mac symbol and translation-unit evidence, AVP2-Reconstructed setupobject.cpp, and retail code adjacency support the unit attribution. The original directory is unknown. The native table and call graph establish the callbacks' roles; the labels follow AVP2.
- Blood II's world-model setup omits the dimensions work in the AVP2 equivalent. AVP2 loads models through a loader thread. Blood II 2.1 loads them synchronously.
- The model-list sentinel is at CClientMgr +0xa34. The Model Nexus head is at +0x34. Shogo Mac cm_LoadModelData has separate Nexus create and add boundaries. Blood II guards the definition, user data and link separately.

## src/engine/client/shellnet.cpp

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

### Notes from the comment pass of 2026-12-23

- The fog table header split is inferred. Shogo Mac emits the sampler at 0xab358 immediately after RelightWorldPoints at 0xab28c.

## src/engine/core/quat_lt1.h

### history paragraphs

```text

// SEED-PASS CANDIDATE HEADER (Blood II reconstruction, math strand) -- NOT original Monolith source.

```

### final comment history

```text

//  - parameters without const (codegen-neutral; LT1 has no const-correct math API).

```

### Notes from the comment pass of 2026-12-23

- Client.exe inlines quat_Slerp, quat_ConvertFromMatrix and quat_GetVectors and keeps quat_ConvertToMatrix at 0x44ca0. Server.dll emits the bodies after the first caller: quat_GetVectors at 0xeb82 after 0xeb65 and quat_Slerp at 0xf939 after 0xf91a. This supports an inline header.
- Shogo Linux also has DRotation/DMatrix overloads, quat_Identity and quat_ConvertToMatrixTransposed. Identical bodies do not distinguish overloads in Blood II. Shogo debug C:\proj\DE\Common\Matrix.h line 330 may refer to this header. Original Qnxt storage is uncertain; Server.dll .data has one copy at 0x487b0.

## src/engine/effects/linesystem.cpp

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

### Notes from the comment pass of 2026-12-23

- Shogo Mac reports DemoMgr.cpp or setupobject.cpp as the owning unit with low confidence. Later source groups the routines in linesystem.cpp.
- Client.exe uses the DObject prefix through +0x128, the bank at +0x128, the change flag at +0x12c, the head at +0x130, endpoints at +0x174 and +0x180, center at +0x18c and radius at +0x198. It allocates 0x19c-byte systems and 0x44-byte lines.

## src/engine/effects/polygrid.cpp

### history paragraphs

```text

// and pg_Init's strict-oracle field accesses.

```

## src/engine/models/model_ops.cpp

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

### history paragraphs

```text

// SEED-PASS CANDIDATE (Blood II reconstruction, packet strand) -- NOT original Monolith source.

```

### final comment history

```text

// Ours: comments, local names, the placement of the debug ASSERTs (codegen-neutral in release).

```

### Notes from the comment pass of 2026-12-23

- Server.dll 0x1af58-0x1b1fe sits between objectmgr.cpp and PacketCompress.cpp. Shogo Packet.cpp assertions name the free packet list and count (line 36) and test the cursor against capacity (lines 113 and 146).
- The constructor and pool pass 0x400 as both size arguments (constructor at Server.dll 0x1a156). AVP2 uses 1100. WriteRaw follows StdLith's Push, Append and Insert path.

## src/engine/objects/de_objects.cpp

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

### history paragraphs

```text

// BINARY_DECOMPILED ordinary-source candidate for the Client Leech bank family.

```

## src/engine/objects/nexus.h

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

### history paragraphs

```text

// Private ordinary-source candidate for the missing Win32 time manager.

```

### Notes from the comment pass of 2026-12-23

- Blood II's static initializer stores timeGetTime() in a four-byte base. The g_TimeBase, TimeInit and _g_TimeInit names come from later source.

## src/engine/rendering/palette_mgr.cpp

### history paragraphs

```text

// BINARY_DECOMPILED reconstruction candidate; this is not recovered Monolith source.

```

### final comment history

```text

// and dtxmgr.cpp consumers both spell the palette tag DEPalette, so this candidate follows

```

### Notes from the comment pass of 2026-12-23

- Renderer and DTX consumers use DEPalette_t for the shared layout; its original tag is unknown. The last palette function at Client.exe 0x43010 precedes the world-info parser. Evidence came from Client.exe SHA-256 EDF7442F26DCBEF72C3B69B4560D0FA41D6C9DAFA45E603FB12BD32FE6EB2DD7.

## src/engine/rendering/render.h

### history paragraphs

```text

// OURS: candidate render.h API split; the exact Blood II header ownership is not recovered.

```

## src/engine/server/s_record.cpp

### final comment history

```text

//   BINARY_DECOMPILED from Server.dll (verified strict in Server.dll and Client.exe); every function name

```

### Notes from the comment pass of 2026-12-23

- Shogo 2.2 debug has the same server demo code after S_Object.cpp's inline functions, including an sm_StartDemoRecord absent from Blood II 2.1. The retail Server.dll unit spans 0x1f995–0x1feeb.
- Shogo debug shares an eight-byte packet record with a word at offset zero and a packet reference at +4. Blood II playback starts with an empty CPacketRef for packet records.

## src/drivers/music/ima/JukeBox.h

### remaining compiler history

```text

		// Residue: instruction scheduling inside the inlined CMoArray ctor (LOG_ima.md).

```

### Notes from the comment pass of 2026-12-23

- The debug assertion paths and line numbers for AddPlayList, RemovePlayList, and GetPlayList are at 0x2960 (117), 0x2ae0 (138), and 0x2b70 (155). Retail replaces the debug CString with a 256-byte array. Blood II 1.0 uses the older DLink field order.

## src/engine/world/FullIntersectLine.cpp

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

### provenance/history separation

```text

// Names are hypotheses except where independently shared with the private sprite candidate.

// Verified: Client.exe strict exact at RVA 0x1bf0 in a private full-module build.

```

### Notes from the comment pass of 2026-12-23

- UpdateAnimations is near client manager helpers but outside the main ClientMgr unit. AVP2 cobject.cpp and the Miles header mss.h were used as source and type references.

## src/engine/client/demo/DemoMgr.cpp

### provenance/history separation

```text

// Eleven methods strict in private probe; All eleven emitted methods require strict verification.

// OURS candidate: DemoMgr::StartPlayback, guided by AVP2-Reconstructed CDemoMgr::PlayDemo.

```

## src/engine/core/geomroutines_includes.cpp

### provenance/history separation

```text

// Candidate include-context hypothesis for the source-absent LT1 geometry TU.

```

## src/engine/effects/effects.cpp

### provenance/history separation

```text

// Native se_CreateData Client0x22af0 is reconstructed below; strict status requires the gate.

```

### Notes from the comment pass of 2026-12-23

- The callback table spans Client.exe VA 0x487710-0x487740. AVP2 calls the initialization and teardown routines se_AddSurfaceEffects and se_RemoveSurfaceEffects. InitPan has external linkage here; its original linkage is unknown. The callback pointer list is at CClientMgr +0xd28.

## src/engine/filesystem/client_filemgr.cpp

### provenance/history separation

```text

// OURS: the LT1 bodies are our reconstructions; offsets and control flow are recorded in the wave-5 report.

// Verified: private Client.exe strict build; only exact entries listed in the ten-function manifest count.

// Seeds: AVP2-Reconstructed/Jupiter used as structural evidence; source licence is unclear, so any

// integrated seed-backed material must remain in copy-range seed.json/edits.json form.

```

### Notes from the comment pass of 2026-12-23

- The 0x1c-byte file-transfer init record has callbacks at +0x00 through +0x10, the manager at +0x14 and the connection at +0x18. Callback field names after m_NewFile follow siblings.
- Client.exe 0x4060 constructs its object banks with cache size 32. Reinitializing each bank calls sb_Term2 with bCheckObjects set, then sb_Init2.

## src/engine/networking/ftclient.cpp

### provenance/history separation

```text

// 2026-10-14 (evidence, docs/vc5_phase_model.md section 4): ftc_ProcessPacket reads and writes through the LT1

//   typed wrappers; native calls ReadType<WORD>, ReadType<DWORD> and WriteType<WORD> out of line at every site

//   (the VC5 per-caller inline budget signature of wrapper calls). Its packet-ID test guards a block instead of

//   returning: native sends that path to the shared CPacketRef destructor test (0x23489, keeping the entry

//   xor edi,edi alive), which a return statement would fold past.

```

### Notes from the comment pass of 2026-12-23

- Client.exe 0x232c0-0x23730 sits after ErrorLog and before FTServ. The 0x28-byte object stores the current file at +0, the ID at +4, seven init words at +8 and user data at +0x24; the pointer is at VA 0x490308.

## src/drivers/audio/softsound/softsound.cpp

### provenance/history separation

```text

//                   original text, assert line numbers original, kept with #line); the release

//                   softsnd.dll proves the code strictly (scripts/build_drivers.py,

//                   recon/drivers/manifest.json). The four globals and their constructor arguments

```

## src/drivers/audio/softsound/sound.cpp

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

### provenance/history separation

```text

//                   line) from the unoptimised debug SoftSnd.dll of 1998-10-16; the release

//                   softsnd.dll proves the code strictly (scripts/build_drivers.py).

//   matching note : softsound.h is part of the TU context on purpose: without it VC5 loads the two

//                   operands of 'm_nDataSize + m_nDataStart' in the other order (operand order of

//                   commutative operations depends on the compiler's symbol heap).

```

## src/drivers/audio/softsound/voicemgr.cpp

### provenance/history separation

```text

//                   original, kept with #line); the release softsnd.dll proves the code strictly

//                   (scripts/build_drivers.py, recon/drivers/manifest.json).

```

### Notes from the comment pass of 2026-12-23

- Debug SoftSnd.dll allowed a sound that had never played to steal a slot of equal priority. Retail requires a lower voice-type priority for dynamic slots and a lower sound priority for static slots.

## src/drivers/audio/dsndmgr/dsndmgr.h

### provenance/history separation

```text

//   class     : DEBUG_BUILD_GUIDED (layouts and inline functions proven by strict verification of

//               the functions that use them, scripts/build_drivers.py).

```

## src/engine/world/de_mainworld.cpp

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

### provenance/history separation

```text

// TU context: with only bdefs.h + dstream.h one SIB byte of ReadString differs ([pStr+len] vs the

//   original [len+pStr]); VC5's operand order depends on the amount of preceding declarations

//   (docs/seed_pass/util.md section 2). Including the released server_de.h (the engine's own

//   interface header) reproduces it in both modules. That this file included server_de.h is OUR

//   hypothesis -- the original include list is unknown; it stands for "the real, larger context".

```

### Notes from the comment pass of 2026-12-23

- ReadString is at Server.dll 0xa7bc and Client.exe 0x21350; WriteString is at Server.dll 0xa870 and Client.exe 0x21450. The methods lie between DPlayDriver2.cpp and dsys_interface.cpp in Server.dll; Shogo Linux places them after the hash table code. dstream.cpp and its original directory are conjectural.

## src/engine/world/intersect_line.cpp

### provenance/history separation

```text

// Original translation-unit attribution remains unresolved; proof is per image in the ledger.

// Private source evidence/falsifiers: converge-engine-line-1011 and continue-line-1011.

```

## src/engine/core/bdefs.h

### provenance/history separation

```text

// OURS: sized integer names as used by the Jupiter seeds. Whether the LT1 engine spelled them this way

// (or DBYTE/D_WORD/DDWORD from basetypes_de.h) is unknown; codegen-neutral (they only appear in

```

### Initial evidence

```text
// build it expands to nothing. Expansion of the release form is ours (codegen-neutral).
```

### Notes from the comment pass of 2026-12-23

- Server.dll bm_SetInstanceHandle at 0x13f6 calls dsi_OnReturnError, reports through dsi_PrintToConsole only at the requested debug level and returns the original error code. Jupiter forwards through another macro, which would stringify the expanded numeric value.

## src/engine/server/s_net.h

### provenance/history separation

```text

void SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);  // S_Net.cpp 0x1e0a8 (void: strict definition)

```

## src/engine/resources/de_msg/Lang/EN/ltmsg.rc

### size/history annotations

```text

// OURS candidate; SIBLING_SOURCE_GUIDED strings/header; BINARY_GUIDED native wording and dialogs.

```

## src/drivers/audio/dsndmgr/DSNDMGR.CPP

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

### Notes from the comment pass of 2026-12-23

- C_Util updates and UpdateAnimations both reference the same read-only time constant.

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

### Notes from the comment pass of 2026-12-23

- Client.exe CSoundMgr::CreateBuffer reads +0x00 and +0x18, CSoundMgr::Term reads +0x1c and _GetOrCopyClientFile reads the tree at +0x10.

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

### Notes from the comment pass of 2026-12-23

- RenderDLLSetup stores the same 34 slots in Blood II 1.0-2.1 and SDK d3d/soft.ren. Slots +0x6c through +0xa0 and +0xd0 through +0xe0 correspond to Client.exe addresses in 0x4911c0-0x491238. Client call sites give the signatures.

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

### Unresolved function names

ours_StartupCheck and ours_StartupInit remain unchanged: one returns TRUE and the other is empty; their native purpose and names remain unknown.

### Unresolved function names

ours_StartupCheck and ours_StartupInit remain unchanged: one returns TRUE and the other is empty; their native purpose and names remain unknown.

### Initial evidence

```text
// Lead-owned startup ABI. CmdLineArgs is the seed's pointer/count record,
// Private ordinary-source fragment for the Client startup body at RVA 0x3200.
// OURS private boundary declarations/prefix view, all measured in native3700.
```

### Notes from the comment pass of 2026-12-23

- The startup entry at Client.exe 0x3200 uses CS_HREDRAW | CS_VREDRAW only, names de_msg.dll in the initialization message, centers the cursor using the fresh window dimensions without its origin, and leaves the HWND and manager pointer alone on cleanup.
- The AVP2 startup source is pinned at 589e337b99e89de37529e1d7cc41999ea90f3528, file SHA-256 64a22dd488792c9b97034cb9773aa95b32a177afc61a7867ba58b0b0587bf16b. The asm in StartClient is unchanged Jupiter text.
- Client.exe folds the successful hook with DummyPortalTest/SMoveAbstract::IsServer and the empty hook with cm_Ping/df_Term. The same calls occur in Blood II 1.0, 2.0 and the Blood II and Shogo demos.

## Historical round metadata

# Engine semantic cleanup

Hypothesis: proven member renames and comment cleanup preserve compiled output. Prediction: all accepted strict facts survive; falsifier: any strict loss or changed code/data/relocation output. Types, declarations and functions remain unchanged.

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
## src/engine/filesystem/de_file.cpp

### Notes from the comment pass of 2026-12-23

- The tentative Blood II path was C:\proj\DE\win\de_file.cpp. Blood II 2.1 Server.dll has the unit at 0x5105-0x5b6e and Client.exe at 0x187b0-0x1955f.
- Shogo Linux names BaseFileStream, DosFileStream, RezFileStream, both stream banks and DFindInfo_t. The file names use DOS backslashes. Shogo's df_BuildName, df_GetDirInfo and df_FindClose have no equivalent in Blood II 2.1.

## src/engine/console/concommand.h

### Notes from the comment pass of 2026-12-23

- Server.dll 0x3e13-0x4607 establishes the 0x4c-byte ConsoleState. The manager at +0x38 supplies server variable updates, the LASM manager is at +0x44 and its mode flag is at +0x48. The variable and command record sizes are DECommandVar 0x24, DEEngineVar 0x14, DECommandStruct 0xc and DEExtraCommandStruct 0x18.

## src/engine/filesystem/streamsim.cpp

### Notes from the comment pass of 2026-12-23

- Server.dll 0x292ef-0x2966f lies between SoundTrack.cpp and stringmgr.cpp. Both stream Release methods at 0x2956c share their body with RefObj::ShutdownRefObj. SSMemStream::ErrorStatus and GetLen are folded with BaseFileStream::ErrorStatus and RezFileStream::GetPos.
- The memory stream uses the released DStream interface, a cache of 256 and zero-filled growth. It keeps reading or writing when the requested length is zero, unlike the later source.

## src/engine/modules/bindmgr.cpp

### Notes from the comment pass of 2026-12-23

- The server bodies are identical back to Blood II 1.0 / SDK 24.2a. bm_SetInstanceHandle also appears in its own error message. bm_GetInstanceHandle links only in Client.exe and repeats the setter's name in its error path. Jupiter's two copies print the getter name.

## src/engine/client/ClientShell.cpp

### Notes from the comment pass of 2026-12-23

- Shogo Mac lists SetWorldBspTexturePointers through CClientShell::GetClientFileIDInfo as one traceback block for ClientShell.cpp. Blood II places it between ClientMgr.cpp and the collision unit at 0x11990.
- The g_pServerWorld slot lies between g_pClientMgr and g_pClientShell. sm_ConnectClientToWorld sets it, and neither sibling defines it.
- Shogo puts static functions before their first user. VC5 emits them after that user. The world flag expression (~flags) & 1 gives the original flag evaluation; !(flags & 1) produces a different byte test.

## src/engine/networking/packet.h

### Notes from the comment pass of 2026-12-23

- Blood II CPacket is 0x5c bytes, with embedded LMessage at +0x08, its back-pointer at packet +0x10 and data at +0x50. The Shogo assertions at Packet.h lines 148 and 166 identify m_ReadWritePos and m_wMaxPacketLen.
- Shogo Linux lists NumBytesAvailableToWrite in its older packet layout, and Blood II has NumBytesToWrite. The Shogo Mac LMessageImpl constructor calls _CVector<float>; expanding it uses the Client.exe inlining budget in packet consumers.

## src/engine/networking/refobj.h

### Notes from the comment pass of 2026-12-23

- Shogo Linux __vt_6RefObj lists the destructor, AddRef, Release and ShutdownRefObj. Blood II Server.dll uses 0x1a1a3, 0x1a194, 0x1a198 and 0x2956c, respectively. Release calls through the ShutdownRefObj slot. packet_Get establishes SmartPointer construction.

## src/engine/filesystem/server_filemgr.cpp

### Notes from the comment pass of 2026-12-23

- Server.dll 0x20486-0x2089a precedes server_interface.cpp. Blood II uses the hash key as the used-file name and lacks the later sf_OpenFile3.

## src/engine/modules/classbind.h

### Notes from the comment pass of 2026-12-23

- Blood II Server.dll cb_FindClass and cb_IsClassFlagSet are at 0x1571 and 0x15a8. It lacks copies of Jupiter cb_FindVarFull and cb_IsChildClass. cb_LoadModule returns 0, 1, 2 and -1 for the Jupiter CB_* outcomes.

## src/engine/networking/ftserv.cpp

### Notes from the comment pass of 2026-12-23

- Shogo Linux and Jupiter have fts_SetServerFlags and fts_GetServerFlags, which are absent from both Blood II executables. Shogo Linux places clienthack_FileDesc in this unit; the Blood II client implements it in ftclient.cpp.
- Blood II initializes the extra transfer state that Jupiter leaves commented out with the note PLH 10/25/99.

## src/engine/networking/lmessage.cpp

### Notes from the comment pass of 2026-12-23

- The Server.dll unit sits between LASM and LocalDriver. The method order agrees with both retail images and Shogo Linux. Shogo Linux names MaybeResetRead, OLD_ReadString, ic_ReadCompressVector and ic_ReadCompressWorldPosition.

## src/engine/core/dhashtable.h

### Notes from the comment pass of 2026-12-23

- hs_GetNumCollisions is declared here but has no Blood II 2.1 Server.dll body. The tentative location is DE\Shared, consistent with the unit's position between de_mainworld.cpp and DPlayDriver2.cpp.

## src/engine/core/dutil.cpp

### Notes from the comment pass of 2026-12-23

- The Jupiter port-template copy retains the while(1) loop and __D_UTIL_H__ guard of the older d_util name. Client.exe places du_UpperStrcmp after dtxmgr.cpp. Its du_strupr is unlinked; Server.dll 0x4125 and 0xae5d hold copies from other units.

## src/engine/core/engine_vars.cpp

### Notes from the comment pass of 2026-12-23

- Both console descriptor tables have 70 rows of 20 bytes in the same order, with the same defaults (Client.exe 0x87828, Server.dll 0x47cf0).

## src/engine/core/gamemath.cpp

### Notes from the comment pass of 2026-12-23

- Server.dll 0xe261 registers the empty destructor and calls the constructor at 0xe28b before gr_SetupTransformation. Shogo Linux symbols include __4Math, _._4Math, g_Math and the eight-byte g_OctantLookup.

## src/engine/core/memorywatch.cpp

### Notes from the comment pass of 2026-12-23

- Memory statistics precede the model loader in both related client layouts. AVP2-Reconstructed retains ResetWatches, while ShowMemoryWatches follows the Blood II Client body and format strings.

## src/engine/core/bdefs.cpp

### Notes from the comment pass of 2026-12-23

- Jupiter describes its base-definition source as created 3 November 1995. In both Blood II images this data lies between animtracker.cpp and bindmgr.cpp. The format pointer is at Client.exe 0x850d0 / Server.dll 0x470d0 and the level at 0x8ed90 / 0x4e920. Shogo Linux has the same adjacency.

## src/engine/platform/win32/de_video.cpp

### Notes from the comment pass of 2026-12-23

- The AVP2 Smacker manager supplies dependency order and two-rectangle clipping. Blood II's original unit name is unresolved; de_video.cpp follows the vid_* diagnostic prefix.

## src/engine/platform/win32/winbind.h

### Notes from the comment pass of 2026-12-23

- Server.dll bm_BindModule at 0x13ab allocates 12 bytes, stores the instance at +0 and BINDTYPE_DLL (1) at +4, and leaves the third member opaque.

## src/engine/rendering/dtxmgr.cpp

### Notes from the comment pass of 2026-12-23

- The unit contains Client.exe 0x22520, 0x22680 and 0x229b0. Each mip record is 20 bytes. Blood II makes one primary allocation and has no later PFormat, virtual TextureData or skip-image-data mode.

## src/engine/rendering/interface_helpers.h

### Notes from the comment pass of 2026-12-23

- The cis_Init surface record ends with user data at +0x24 and has no later alpha member. The older private header view's LockSurface at +0xdc was from LT2.

## src/engine/rendering/load_pcx.cpp

### Notes from the comment pass of 2026-12-23

- Blood II places these functions before LocalDriver.cpp. The Jupiter port-template copy is closer to the Blood II read and RLE loop than the Jupiter tools or runtime copies. Blood II allocates one block, copies the palette as read and lacks the later 24-bit plane and TGA paths.

## src/engine/client/clmessagehelper.cpp

### Notes from the comment pass of 2026-12-23

- The unit lies between ClientShell.cpp and cmoveabstract.cpp. Its world is the current shell's and objects are found through cm_FindObject; it omits server save-game serialization IDs.

## src/engine/client/clmessagehelper.h

### Notes from the comment pass of 2026-12-23

- Client.exe 0x47f6f8 has slots 0x11cb0, 0x11d60, 0x11f70 and 0x121c0 in the LMessageHelper order.

## src/engine/client/cmoveabstract.cpp

### Notes from the comment pass of 2026-12-23

- Client.exe vtable 0x47f678 is from the unit before collision.cpp. SetObjectChangeFlags, PutObjectInContainer, DoCrush and CheckMaxPos share the empty body at 0x121f0. BreakContainerLinks, MoveAttachments, IsServer and CanOptimizeObject fold into trivial bodies elsewhere (0x6ab40, 0x6c0b0, 0x6ab30).
- DoTouchNotify calls the C shell callback without resetting the polygon. ShouldPushObject pushes only the moving object on a custom-test move.

## src/engine/client/predict.cpp

### Notes from the comment pass of 2026-12-23

- The interpolation state spans DObject +0xe0?+0x11b. AVP2 adds velocity, extrapolation, gravity and doubled rotation smoothing that Blood II lacks.

## src/engine/physics/collision.cpp

### Notes from the comment pass of 2026-12-23

- Shogo Linux keys the static constructor to ReallyClassifyPointsGeneric. The preceding ClipPolyIntoBox region begins at Server.dll 0x1a43. The collision unit covers 0x1c7e–0x3e12 in Server.dll and 0x122b0–0x14f2f in Client.exe.
- Shogo debug 0x9e35–0x9e56 constructs four stair-step vectors. The last holds the velocity sum at 0x9fbc–0x9fe6.

## src/engine/physics/clippoly.cpp

### Notes from the comment pass of 2026-12-23

- Shogo debug 0x6cff initializes three buffer pointers before loading the vertex count. At 0x7037 it updates the previous vertex index before the previous distance and inside flag.
- The squared-radius float conversion is inferred from Shogo Mac 0x56ad8 and the analogous container traversal.

## src/drivers/audio/dsndmgr/dsnderr.cpp

### Notes from the comment pass of 2026-12-23

- The empty prefix begins at retail RVA 0x1974c and debug RVA 0x41dac. At most four bytes precede the following CRT storage. The debug assertion names line 225.

## src/drivers/audio/softsound/sound.h

### Notes from the comment pass of 2026-12-23

- SoftSnd.dll places the check and update tables at 0x15050/0x15060, 0x15070/0x15080, and 0x15090/0x150a0, corresponding to three including retail units. Debug has a single copy and uses out-of-line accessors at 0x53c0–0x5720 and 0x6d50–0x7090.

## src/drivers/audio/softsound/soundbuffer.h

### Notes from the comment pass of 2026-12-23

- Retail stream wrapper vtable 0x13150, constructor 0x1a20, and destructor 0x1a40. Debug SoftSnd.dll emits out-of-line lock wrappers and Update in its softsound and sound objects.

## src/drivers/music/imamgr/ImaMgr.cpp

### Notes from the comment pass of 2026-12-23

- IMUSIC25 0x35450066 performs the same IMRT25 export lookup sequence as the retail driver's local MusicEngineSimpleInitNT. The retail helper has no MIDI output setup or engine-sharing path.

## src/drivers/music/imamgr/ImaMgr.h

### Notes from the comment pass of 2026-12-23

- The debug assertions in CMotif's inline methods name header lines 265, 283, 289, and 295. Retail replaces MFC CString and CPtrList with character arrays and StdLith CGLinkedList.

## src/drivers/music/imamgr/Section.cpp

### Notes from the comment pass of 2026-12-23

- Debug ima.dll names Section.cpp in Load's assertions (lines 32 and 33). Debug Load, Term, Play, and Stop are at 0x27c80, 0x27d22, 0x27d63, and 0x27e04. The retail unit covers 0x2b40–0x2cab.

## src/libraries/ltguimgr/CoolFont.cpp

### Notes from the comment pass of 2026-12-23

- The bitmap scanner uses glyphs 33 through 126. A space advances by half the font height. The .file record in the released April 15, 1999 library names the original path.
- The shipping CSHELL.DLL 2.1 adds a negative-width guard in DrawFormat, DrawFormatTimed, and DrawSolidFormat. The released April library lacks the guard. OURS: the selector name LTGUIMGR_REV_B2_21.

## src/libraries/ltguimgr/LTGUIListCtrl.cpp

### Notes from the comment pass of 2026-12-23

- The April 1999 archive shows an out-of-line CMoArray<CLTGUICtrl*>::Insert. The shipping CSHELL.DLL has the insert inlined. The released LTGUICtrl.h gives the vtable layout used by the list.

## src/libraries/stdlith/LithException.cpp

### Notes from the comment pass of 2026-12-23

- The exception type is initialized to zero (LITH_EXCEPTION). Its BSS RVAs are Server.dll 0x4f718 and Client.exe 0x91cc8.
