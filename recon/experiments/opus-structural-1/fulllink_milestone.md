# Full-link milestone (Client.exe, Server.dll) -- 2026-10-08

Diagnostic link of the full-build objects (`build/engine/<module>/*.obj`) with the VC5 SP3 linker, LIBCMT and the
system/DX6.1 import libraries the images import. Scratch tooling only (`build/fulllink.py`, `build/linkerr.py`,
`build/mismatch.py`, `build/calltarget.py`, `build/dataowner.py`); no layout goal, no stubs. Client links with
`--exclude client_args.obj` (duplicate owner, see A3) and an mss32 import library generated from the native
import table (59 `_AIL_*@N` names; third-party SDK dependency, not reconstructed code).

| image | first link | now | strict before -> after |
|---|---|---|---|
| Server.dll | 30 unresolved, 0 duplicates | 9 unresolved, 0 duplicates | 161,618 -> 161,786 B (+6 rows) |
| Client.exe | 162 unresolved, 2 duplicates | 53 unresolved (+ CRT `_WinMain@16`), 0 duplicates | 281,834 -> 282,218 B (+7 rows) |

## Fixed at source (all full builds zero-regression)
- Caller declarations disagreeing with strict definitions (return type / parameter spelling, codegen-neutral):
  SendServerMessage (void), sf_AddResources (int count; Shogo Linux `PPciP8TreeTypePi`), cf_AddResourceTrees,
  vid_Init (BOOL), input_GetManager (int), cm_MoveAndRotateObject/ScaleObject/RelocateObject (void),
  pd_InitialServerUpdate/OnObjectMove/OnObjectRotate (void), con_LoadBackground (int), bm_GetInstanceHandle
  (DRESULT), CSoundInstance::UpdateStreamingOutput (DRESULT, header vs TU class), cm_Render camera tag,
  cis_ClipRectsNonScaled rectangle tag, earlier: trk_SetCurAnim, lasm_Create, quat_ConvertToMatrix.
- RenderStruct ABI: render_host_lt1.h now carries the full LT1 `RenderStruct_t` (34 renderer slots from
  docs/seed_pass/renderer.md, data fields, `GlobalPanInfo m_GlobalPans[2]`, `MakeScreenShot` +0xd0 replacing an
  unused `BlitFromScreen`). 21 OURS alias globals (`g_RenderWidth`, `g_RenderClear`, `g_SceneTextureMemory`, ...)
  were addresses inside `g_Render` (0x491158+off) and are now member accesses. Three private views were
  replaced; interface_helpers.h had the LT2 layout (LockSurface +0xdc) while native cis_DrawWarp calls +0xb4/+0xc4.
  VC5 count-context: `clientmgr_lt1.h` keeps only `struct RenderStruct_t; extern RenderStruct_t g_Render;`
  (shellnet OnPacketGroupPacket flips registers if the full struct is visible); member users include the header.
  Side gain: C_Util `CMoArray<BYTE>::Insert` exact.
- Data owners from image layout + sibling evidence: engine_vars g_ConsoleModelAdd/DirAdd (constructed (0,0,0):
  the four native `$E` initializers now exact in both images), g_bUpdateServer = 1, g_SSFile[100] = "Screenshot"
  (both images); consolecommands g_pClientMgr2; ClientMgr g_pClientMgr; client.cpp g_ClientGlob, g_EngineStartMS;
  earlier: g_ReturnErrString, g_EmptyString, g_CV_IPQueryTimeout, g_ServerFPS, g_pServerMgr, g_pClassMgr, g_ObjectMemory.
- Recovered bodies: con_RebindTextures (C 0x17960), om_ClearSerializeIDs (S 0x1af2d, C 0x42610),
  du_UpperStrcmp registered for Server (0xae5d; Server does link dutil.cpp), con_BlastServer (release-empty,
  folded 0x4480; table entry 0), TCPDriver::Update (empty), CBaseDriver pure virtuals.

## Follow-up (same day)
- CSBase::WriteToLoadSaveMessageObject: copy of WriteToMessageObject folded by the linker (no own error string;
  Linux both 116 B) -- strict in both images; ClientDE/ServerDE vtables verify.
- CServerMgr ctor/dtor + MotionInfo_t ctor: ServerMgr.h inlines behind a TU-context guard (server_interface.cpp,
  ClientShell.cpp) -- strict 0x20f30/0x2106e plus 4 COMDAT helpers.
- nexus.cpp: nexus_SendMessage (was model_NotifyModelRemoval_OURS, misattributed to model_construct) -- strict
  Server 0x1a318 / Client 0x41850. Name: basetypes_de.h `nexus_` API + Shogo Linux Nexus::SendMessage.
- Correction: CreateServer/DeleteServer ARE defined (server_interface.cpp); only their DLL export (a .def at link
  time, the original mechanism being unknown) is missing.
- obj_AddPolyGridToLeaves: cause found (A6 below). Strict after follow-ups: Client 282,378 B, Server 162,507 B.
  Server.dll full link: 6 unresolved (GetWordCRC, CSoundData::Init, model_FindAnim, obj_AddPolyGridToLeaves,
  clienthack_NewFile, g_LithExceptionType).

## Prioritized genuine blockers
A. **Identity migrations (one owner decision unlocks 7 externals + the duplicate).** Strict definitions whose
   spelling is not historical; correcting them renames ledger rows (no alias support in ledgercheck):
   1. GetWordCRC(DBYTE*) -> Linux `GetWordCRC__FPcUs` (char*) [S,C].
   2. CSoundData::Init(UsedFile*) -> Linux `P10UsedFile_t` (SoundData.h has a stray `struct UsedFile`) [S,C].
   3. model_FindAnimationRecord (OURS) = model_FindAnim (Linux name; S 0x151d0, C 0x38a00) [S,C].
   4. client_args.obj (OURS partial TU) duplicates client.obj's cl_FindArg/cl_FindCommandLineArg rows [C].
   5. cf_GetFilename returns `const char*` in the definition, `char*` at callers (spelling undetermined) [C].
   6. quat_ConvertToMatrix Server 0x8532 is the inline copy emitted by de_objects.cpp (inside its span, sharing
      the 1.0f constant 0x42334 with the MatVMul helper 0x8884) but credited to geomroutines_includes.obj; this
      blocks obj_AddPolyGridToLeaves (candidate: Server 34/250 B, Client 166/620 B differing) [S].
B. **Client entry point.** `_WinMain@16` (0x3f30, 228 B) recovered byte-IDENTICAL (winmain_candidate.cpp) but
   CODEGEN_EQUIVALENT: its hook 0x6bdc0 (`mov eax,1; ret`) is a folded body shared with DummyPortalTest and
   engverify accepts shared folded bodies only for the empty `ret`; sm_UpdateClientInWorld would drop too.
   Needs a verifier-policy decision (folded constant-return bodies) plus the two hook names/owners (unknown).
C. **Missing first-party bodies with native code.** Server: CServerMgr::CServerMgr (0x20f30, 162 B),
   CSBase::WriteToLoadSaveMessageObject (S 0x4c26 / C 0x18220, ServerDE/ClientDE vtable slot 15),
   obj_AddPolyGridToLeaves (S 0x811b, 282 B), model_NotifyModelRemoval_OURS (S 0x1a318, 62 B, name unknown),
   clienthack_NewFile Server definition (native call -> folded empty 0x25cdb; owner unknown).
   Client: CMoveAbstract client implementation (12 virtuals), CNetMgr::GetDriver/GetSessionList/FreeSessionList,
   CServerMgr::TransferNetDriver, CLMessageHelper ctor, ee_Init/TermSurfaceEffects, vid_UpdateVideo,
   cnt_NumTicksPerSecond (0x17cb0), cm_OnTextureBound (folded empty 0x20b40, owner unknown), Huffman::Decode (parked).
D. **Client interface-surface (cis_*) unit remainder.** cis_DeleteColor (folded empty 0x4480), cis_DeleteSurfaces,
   cis_GetSurfaceMemory, cis_RendererIsHere/GoingAway, g_Cis{Red,Green,Blue}{Left,Right}Shift, g_ScreenFormat,
   g_nScreenPixelBytes, Pixel16/Pixel32 GetGenericColor/operator=.
E. **Renderer host glue (kept by the SDL3 port as the host interface):** r_DeletePalettes, pal_DeletePalette,
   r_GetInternalTextureMemory, r_GetRendererTextureMemory.
F. **Library / data:** g_LithExceptionType (Lith AbstractIO library unit not reconstructed); g_pServerWorld
   (Client .bss 0x8f91c, owner unknown); CreateServer/DeleteServer exports (no source declares them; the
   diagnostic link does not require them, a runnable DLL does).

## Second follow-up (same day): current link state
Strict: Client 283,162 B, Server 162,507 B (from 281,834 / 161,618 at the start of the milestone; 0 regressions).
Recovered since: CServerMgr ctor/dtor (ServerMgr.h inlines), nexus.cpp, cmoveabstract.cpp (12 slots),
clmessagehelper.cpp (5 functions), cis renderer-change tail (8 functions + palette shift globals), counter
cnt_NumTicksPerSecond, render r_GetInternal/RendererTextureMemory, palette pal_DeletePalette.

Server.dll -- 6 unresolved: GetWordCRC, CSoundData::Init, model_FindAnim (A), obj_AddPolyGridToLeaves (A6),
clienthack_NewFile (folded empty body, owner unknown), g_LithExceptionType (Lith library).
Client.exe -- 27 unresolved + `_WinMain@16` (B):
- A, identity decisions (definition strict under a non-historical name): GetWordCRC, CSoundData::Init,
  model_FindAnim, cf_GetFilename, ee_Init/TermSurfaceEffects (= strict se_Add/RemoveSurfaceEffects 0x23120/0x23150),
  r_DeletePalettes (= strict r_EvictPalettes_OURS 0x45840), obj_AddPolyGridToLeaves (A6).
- Count context: CNetMgr::GetDriver/GetSessionList/FreeSessionList (netmgr_session_candidate.cpp).
- Folded trivial bodies, owner unknown: cm_OnTextureBound (0x20b40), cis_DeleteColor (0x4480).
- Seed artifacts, not B2 dependencies: g_ScreenFormat, g_nScreenPixelBytes, Pixel16/Pixel32 x4 come only from the
  AVP2-shaped (unproven) cis_DrawWarp_T templates in interface_helpers.cpp; native B2 cis_DrawWarp uses none.
- Missing bodies: CServerMgr::TransferNetDriver (0x55ba0, 321 B), vid_UpdateVideo (Smacker, 0x1d970),
  Huffman::Decode (parked).
- Data: g_pServerWorld (0x8f91c, owner unknown), g_LithExceptionType.
Open discriminators: CLMessageHelper WriteObject/WriteHStringArgList and NetMgr CreateGroupPacket flip base/index
in the inlined CMoArray<BYTE>::Insert; no declaration padding (extern/struct/typedef/function, front or after the
includes, N=0..64) reaches the native order. cis list loops (DeleteSurfaces/Restore/BackupSurfaces) reuse the
initial head load natively; cis_BackupSurface multiply order (2 bytes).
