# Engine reconstruction log

Running log of reconstructed engine translation units (Server.dll primary; Client.exe = the same
engine source compiled with /O2 into the client's local server, used as a second, independent strict
check). Status per function from `python scripts/build_engine.py` (scripts/engverify.py).
Byte counts are object COMDAT sizes (Client.exe sizes include /O2 alignment padding).

## Toolchain / build facts
- Server.dll: VC5 SP3-class `/O1` (pilot). Client.exe: `/O2` (coordinator, bindmgr). Both `/D _MBCS`
  (stringmgr.cpp uses the <tchar.h> MBCS mappings; the Shogo 2.2 debug server.dll calls the out-of-line
  `_tcsinc/_tcscmp/_tcsicmp` inline wrappers). Assumed project-wide.
- `/O1` implies `/Gy`: unreferenced functions are removed by the linker (`not_linked` in the manifest,
  status NOT_LINKED = confirmed absent from the image).
- **Link order is alphabetical by source file name (case-insensitive) across directories**
  (bindmgr < classbind? < ClassMgr < ... < DPlayDriver2 < dstream? < dsys_interface < ftserv <
  FullIntersectLine < Huffman < impl_common < lasm < LocalDriver < model_load < model_ops < MoveObject <
  NetMgr < objectmgr < PacketCompress < s_client < S_Net < S_Object < server_interface <
  serverde_impl < ServerMgr < SoundData < SoundTrack < stringmgr < tcpdriver < visit_pvs). This bounds
  every TU and names files that the debug build does not reveal. Header-instantiated COMDATs (templates,
  inline virtuals) are placed with the first object that references them.
- Released original headers usable directly: `assets/blood2src/AppHeaders` (DStream, DLink, interfaces)
  and the StdLith headers of Misc (glink.h, Dynarray.h, ...; the original include dir was
  `c:\proj\incs` -> `..\StdLith`). The engine and StdLith were compiled against the **shipping**
  Misc headers (recon/patches/b2_21 0001+0002 applied: CMoArray::Insert, _DeleteAndDestroyArray), so the
  manifest includes `build/src/b2_21/Misc` (`python scripts/mktree.py make --series b2_21`), not the
  unpatched assets/blood2src/Misc. With it, CMemoryIO::Write went from 278 to 3 differing bytes and
  Client.exe CStringHolder::AddString(3)/FindString/_DeleteAndDestroyArray became EXACT.
- **VC5 operand order depends on TU context** (seed pass, docs/seed_pass/util.md section 2): commutative
  [base+index] operand order changes with the amount of preceding declarations. Residues of this kind
  are "needs the real TU context", not compiler-limited. Closed here: DStream::ReadString (with the
  released server_de.h included) and CMemoryIO::Write (with <windows.h> first) -- both includes are
  labelled OURS (context hypotheses) in the files.

## Translation units

Status as of the last `build_engine.py` run. Bytes = Server.dll object COMDAT sizes.

| TU (recon/engine/... or seeded unit) | original | Server.dll | Client.exe |
|---|---|---|---|
| seeded engine_avp2: bindmgr.cpp (+ DE/win/bindmgr.h, winbind.h) | C:\proj\DE\win\bindmgr.cpp | 4 EXACT | 4 EXACT |
| seeded engine_jupiter: classbind.cpp (+ DE/Shared/classbind.h) | classbind.cpp (ours) | 8 EXACT (incl. folded empty hook) | 8 EXACT |
| seeded engine_avp2: ClassMgr.cpp | C:\proj\DE\MiniServ\ClassMgr.cpp | 11 EXACT (incl. COMDATs sm_AllocateObjectOfClass, sb_Allocate) | 9 EXACT |
| seeded engine_avp2: counter.cpp (+ DE/win/counter.h) | counter.cpp (ours) | 8 EXACT (StartMicro folded into StartMS) | 8 EXACT |
| seeded engine_avp2: CSBase.cpp | CSBase.cpp (ours) | 30 EXACT | 30 EXACT |
| seeded engine_avp2: de_memory.cpp (+ DE/win/de_memory.h) | de_memory.cpp (Jupiter name) | 7 EXACT, 2 NOT_LINKED | 11 EXACT |
| seeded dhashtable: dhashtable.cpp (+ dhashtable.h in the unit) | dhashtable.cpp (Jupiter name) | 27 EXACT incl. static-init thunks | 25 EXACT |
| DE/Shared/dstream.cpp | ours | 2 EXACT (ReadString needs TU context: server_de.h) | 2 EXACT |
| DE/win/SoundData.cpp | C:\proj\DE\win\SoundData.cpp | 3 EXACT | 3 EXACT |
| seeded engine_jupiter: stringmgr.cpp (+ stringmgr.h in the unit) | C:\proj\DE\win\stringmgr.cpp | 13 EXACT, 2 NOT_LINKED | 14 EXACT |
| seeded stdlith: struct_bank.cpp | C:\proj\StdLith\struct_bank.cpp | 5 EXACT (/O2 /GX library) | 5 EXACT |
| seeded stdlith: StringHolder.cpp | C:\proj\StdLith\StringHolder.cpp | 6 EXACT (incl. EH funclet) | 10 EXACT |
| seeded stdlith: Helpers.cpp | StdLith | 4 EXACT | 4 EXACT |
| StdLith/AbstractIO.cpp | StdLith | 5 EXACT | 5 EXACT |
| StdLith/MemoryIO.cpp | StdLith | 9 EXACT (Write needs TU context: <windows.h>) | 10 EXACT |
| seeded engine_avp2: conparse.cpp | conparse.cpp (Jupiter name) | 4 EXACT | 4 EXACT |
| seeded engine_jupiter: concommand.cpp (+ concommand.h in the unit) | concommand.cpp (Jupiter name) | 18 EXACT, 1 NOT_LINKED | 18 EXACT |
| DE/win/server_interface.cpp | C:\proj\DE\win\server_interface.cpp | 33 EXACT (MyServerInterface, CreateServer/DeleteServer, static init) | not in Client.exe |
| seeded engine_jupiter: dsys_interface.cpp (+ appresource.h in the unit) | C:\proj\DE\win\dsys_interface.cpp | 10 EXACT + g_StringMap; dsi_OnReturnError folded (0x25cdb) | not in Client.exe (client has its own) |
| seeded defile: de_file.cpp (+ DE/win/de_file.h) | de_file.cpp (LT1; dir hypothesis) | 38 EXACT | 34 EXACT |
| DE/Shared/Huffman.cpp (+ Huffman.h) | C:\proj\DE\Shared\Huffman.cpp | 22 EXACT; HNode::Load 30 bytes differ | 15 EXACT; HNode::Load, Encode, PopSmallest differ (context) |
| seeded managers: ServerMgr.cpp, NetMgr.cpp, C_Util.cpp, ClientMgr.cpp | C:\proj\DE\MiniServ / NewNet | ServerMgr 65 + NetMgr 35 EXACT | ServerMgr 43 (sm_EndCachingFiles differs), NetMgr 28, C_Util 7, ClientMgr 16 EXACT |
| seeded managers: SoundTrack.cpp | C:\proj\DE\MiniServ\SoundTrack.cpp | 4 EXACT | Update EXACT; Init differs (x87 order) |
| seeded managers: s_concommand.cpp | s_concommand.cpp (seed name) | 20 EXACT | 19 EXACT |
| seeded managers: interlink.cpp | interlink.cpp (seed name) | 5 EXACT | 4 EXACT |
| seeded managers: server_filemgr.cpp | server_filemgr.cpp (seed name) | 13 EXACT | 11 EXACT; sf_AddResources 11 bytes differ |
| seeded streamsim: streamsim.cpp (+ DE/win/streamsim.h) | streamsim.cpp (seed name) | 25 EXACT | 21 EXACT; SSMemStream::Write 1 byte |
| seeded managers: **S_Net.cpp (complete)** | C:\proj\DE\MiniServ\S_Net.cpp | 32 EXACT (all of 0x1dfd5..0x1ec60 incl. FillPacketFromInfo 0x1e01a, FillSoundTrackPacketFromInfo, FillInPlaysoundMessage, OnMessagePacket, CPacket::PopType<DDWORD> 0x1ec44, CSoundTrack::AddRef 0x1e591), 2 IGNORED (NumBytesToWrite: out-of-line copy kept from ftserv.cpp 0xb204); sm_AddOrQueueClientMessage 5 bytes, OnClientUpdatePacket 89 bytes (TU context) | 20 EXACT; Fill* (WriteType inline decisions at /O2), OnClientUpdatePacket, sm_AddOrQueueClientMessage, 3 WriteType COMDATs unproven |
| seeded managers: **S_Object.cpp** (was S_Object_ids.cpp) | C:\proj\DE\MiniServ\S_Object.cpp | 29 EXACT (the whole TU 0x1ec60..0x1f995), 1 IGNORED (CMoArray<BYTE>::Init copy) | 22 EXACT |
| **DE/MiniServ/s_record.cpp** (demo record/playback; name ours) | unknown (TU between S_Object and server_extradata) | 12 EXACT (0x1f995..0x1feeb); sm_UpdateDemoPlayback 185 bytes (register allocation) | 10 EXACT; sm_DemoRecordPacket, sm_UpdateDemoPlayback differ |
| seeded managers: **server_extradata.cpp** | server_extradata.cpp (seed name) | 10 EXACT (0x1feec..0x20485, whole TU) | 9 EXACT; se_InitModel (/O2 keeps `or byte ptr` RMW in the image, ours splits it) |
| seeded managers: **SMoveAbstract.cpp** | SMoveAbstract.cpp (class name; hypothesis) | 13 EXACT (0x28be6..0x28e5e, the 12 vtable methods + FullMoveObject; vtable 0x42bc0 verified) | 10 EXACT; MoveAttachments (x-add operand order, context), IsServer folded at 0x6bdc0 (ambiguous) |
| seeded packet: Packet.cpp | C:\proj\DE\NewNet\Packet.cpp | 24 EXACT + Append NOT_LINKED, 2 IGNORED | 19 EXACT; packet_Get, WriteRaw unproven |
| seeded rezmgr: rezmgr/rezhash/basehash/dprintf/rezfile/baselist/virtlist | C:\proj\Rezmgr, Lith | 136 EXACT + EH funclets | 137 EXACT + funclets |

Totals (EXACT bytes, build_engine): Server.dll 51430 -> 61333, Client.exe 53166 -> 63294 (this pass).
Atlas (`python scripts/atlas.py`, docs/atlas.md, regenerated from the session-start status vs now):
strict reconstructed Server.dll 48244 -> 57306, Client.exe 48162 -> 57621; currently unresolved
Server.dll 52420 -> 49964, Client.exe 117748 -> 114207, runtime total 495459 -> 489462.

## Findings (back-evolution, structure)
- **Original names for almost every engine function**: the symbolised Shogo Linux server.dll
  (build/candidates/shogo_linux, GCC 2.95 ELF with symtab; analysis/sibling_symbols.json) carries
  LithTech names *and parameter types* (mangled) and gcc vtables (slot order). Used for: MyServerInterface,
  g_ServerInterface, ConsoleState_t, DECommandVar_t, DEExtraCommandStruct_t, LAsmMgr_t, lasm_Create,
  cc_PrintStringColor, dm_AddCleanupHandler, CBaseDriver's virtual interface (MSVC slot = gcc slot - 2),
  CServerMgr method signatures, CSoundData::GetWaveInfo(DStream*, void*, unsigned long*), cnt_*(Counter*).
  scratch tool: vt.py prints a class's vtable from build/sibling_symbols/elf_server.dll.json.
- Client.exe (/O2) is a strong second oracle for shared TUs: it fixed statement order where /O1 is
  indifferent (InitExtraClassData, cp_Parse), and it showed that inline functions /O1 refuses to inline
  (cc_UpperStrcmp: inline, out of line only in Server.dll). Client.exe compiles shared sources with a
  client define (DE_CLIENT_COMPILE, name from Jupiter): cc_PrintStringColor prints on the client console
  (Client 0x16bb0) and is empty in Server.dll.
- CServerMgr (size 0x820): CNetHandler base (vtable +0), CNetMgr m_NetMgr +0x220 (drivers +0x250/+0x254,
  app GUID +0x2e0, main driver +0x2f0), CMemoryIO +0x304, CClassMgr +0x344, object-ID CMoArray +0x440,
  ServerDE* +0x464, StructBank +0x528 (0x4c objs), CStringHolder +0x760, ServerFileMgr m_FileMgr +0x770,
  StructBank +0x788 (0x14), ConsoleState +0x7b4, ServerAppHandler* +0x81c. Its ctor/dtor are inline
  (COMDATs at 0x20f30 / 0x2106e, emitted with server_interface.cpp) -- left for ServerMgr.h.
- ObjectMgr (objectmgr.cpp om_Init, 0x1a8c9): per-object-type StructBanks give the LT1 object sizes:
  0x128 (DObject), 0x180, 0x1ac, 0x148, 0x12c, 0x150, 0x1c8, 0x1178, 0x19c, 0x1b0 (10 types), lists at
  +0x178 + 0x10*type; ObjectMgrs are linked into a global list (0x490a0).
- StdLith (C:\proj\StdLith, library) is built with **/O2 /GX** (struct_bank needs /O2: 16-byte aligned
  functions; ~CStringHolder/CMemoryIO ctor carry EH frames). The VC6 objects in the released
  Misc/StdLith.lib are the same source, so they serve as decompilation seeds. The engine's StdLith
  uses the *unpatched* released DynArray.h (`if(m_pArray)` in _DeleteAndDestroyArray), unlike the
  game modules (recon/patches/b2_21/0001). Header COMDATs instantiated by both the /O1 engine and
  the /O2 library resolve to the engine copy (e.g. CMoArray<BYTE>::SetSize at 0xe213).
- The engine compiles the AppHeaders in C form (DIRECTENGINE_COMPILE -> COMPILE_WITH_C):
  BaseClass_t = {vtable slot, m_pFirstAggregate +4, m_hObject +8}.
- ClassDef (AppHeaders) is used as is; m_pInternal[m_ClassIndex] points at the server's CClassData.
- CClassMgr is embedded in CServerMgr at +0x344 (debug ASSERT "m_ClassMgr.m_pServerShell");
  CServerMgr+0x464 is the ServerDE* passed to the game's CreateServerShell.
- Identical-COMDAT folding is real: empty functions (classbind hook -> 0x1a356; CAbstractIO/CMemoryIO
  Close -> 0x3e2d0; Open -> 0x2c220) and identical bodies (Counter::StartMicro -> StartMS).
- CSBase::ReadFromMessageString prints "CSBase::ReadFromMessageWord" (original copy-paste) and calls a
  non-virtual string reader of the engine's LMessage implementation (0x12a5b -> packet code).
- Globals: g_EmptyString 0x4e924 (initialized "" array), g_DebugLevel 0x4e920,
  g_ReturnErrString 0x470d0; memory counters 0x4ece8..0x4ed00; hash element bank 0x4eda8;
  StdLith g_Helpers 0x4f610.
- stringmgr: LT1 str_FormatString = LoadString + FormatMessage(ALLOCATE_BUFFER|FROM_STRING), 5000-byte
  buffer, size = n*3+1; freed with LocalFree. 2.1 already has the Jupiter NULL checks (not in the
  Shogo 2.2 debug build). StringWrapper = GLink + refcount + 2 words + bytes (0x18).
  Globals: g_StringHead 0x4f5c8, g_StringMgrInitCount 0x4f5d4, g_ZeroLengthStringWrapper 0x4f5d8,
  g_bDebugStrings 0x4eea0 (Jupiter name). Compare functions return BOOL (int), not DBOOL (char).
- SoundData: CSoundData { DLink m_Link; m_pFile +0xC; float m_fDuration +0x10; BOOL m_bTouched +0x14 }.
  The wave parser is a CSoundData member in LT1 (free function in Jupiter). `m_fDuration += 0.5f`
  compiles to `fsub -0.5`.
- DStream (released dstream.h): vtable 0 dtor, 4 Release, 8 Read, 0xC ReadString, 0x10 ErrorStatus,
  0x14 SeekTo, 0x18 GetPos, 0x1C GetLen, 0x20 Write, 0x24 WriteString. The engine code uses the
  header's `operator<<`/`operator>>` templates and inline GetPos()/GetLen() helpers.
- Huffman (no seed, Shogo Linux names): HNode 0x10 {value, parent, children[2]}, HRep 8 bytes {bits[6],
  nBits, pad}, Huffman 0x814 {2 statistics counters, HRep[256], CMoArray<HNode>}; codes are stored LSB
  first, the first 3 output bits hold the pad count; Server.dll has no Decode (Client.exe 0x27920 has).
- CServerMgr::Init/Term (Shogo 2.2 debug Init gives the statement order): new SLMessageHelper(this)
  (+0x32c) right after om_Init; the inline SMoveAbstract (+0x1e8, vtable 0x42bc0, no virtual dtor);
  CMemoryIO m_MemoryIO at +0x304 (SetCacheSize(5000) = word +0x31e); the packet compression tables
  Net_G.tbl / Net_UG.tbl (0x49ef8) are loaded with streamsim_MemStreamFromFile into Huffman coders
  (+0x330 streams[2], +0x338 Huffman*[2]); m_pWorldFile +0x1a4, m_pTracePacketFile +0x340; timing
  block 0x1f0..0x218 (TimeOffset +0x1f8 last); name table HASH_RAW, model table HASH_STRING_NOCASE;
  InitServerNetHandlers (0x1e932) last. Term mirrors AVP2's order, deleting ServerDE (virtual dtor,
  CSBase slot 32).
- S_Net (LT1): client-to-server message IDs 35..41 (Talon + 30: HELLO 35, GOODBYE 36, UPDATE 37,
  SOUNDUPDATE 38, CONNECTSTAGE 39, COMMANDSTRING 40, MESSAGE 41), handler table g_ServerHandlers[256] at
  0x4f0f8 indexed by ID & 0x3f; CNetMgr::GetPacket(CPacket*) has one argument; Client_t gains
  m_pClientData +0xc, m_ClientDataLen +0x10, a rate timer +0x14, m_Attachments +0x78,
  m_PuttingIntoWorldStage +0x2b4, m_ClientFlags +0x2b8 (CFLAG_LOCAL 2, CFLAG_GOT_HELLO 0x100), m_Events
  +0x2c4; CServerEvent 0x158 {type, ..., node list +0x138, client count +0x148}; ClientStructNode 0x18.
  CPacket::GetSpaceLeft (Server.dll 0xb204) is out of line (declared in packet.h, not inlined by the
  original), CPacket::ResetWrite is an inline defined in servermgr_lt1.h: any additional inline
  definition or a NumBytesToRead declaration inside packet.h changes Client.exe CPacket::Append (TU context).
- streamsim: SSMemStream {DStream, CMoArray<BYTE> +4, m_Pos +0x10, m_bError +0x14}, parameterless
  ctor (cache 256), grows by Append(0); SSFile {DStream, FILE* +4, m_bError +8}.
- interlink (LT1): InterLink 0x14 {type, owner, other, ownerLink, otherLink}; two link types besides
  sound (no object references); DisconnectLinks walks all links; MID_LINKBROKEN through the C ClassDef's
  m_EngineMessageFn. server_filemgr: ServerFileMgr_t 0x38 {m_ResTrees, m_CurrentFileID +0xc, m_hFileTable
  +0x10, m_pServerMgr +0x14, ObjectBank<UsedFile> +0x18}, UsedFile_t 0x14 {hElement, size, id, flags,
  pTree}, ServerFileTree_t 0x10 {link, hFileTree}; Client_t::m_hFTServ +0x84.
- s_concommand: the server console table (0x49288) adds PlayDemo/timedemo ("%s.rec", sm_PlayDemo
  0x1fb7e, name ours); console memory goes through sc_Alloc/sc_Free; sm_NewVar sends the variable with a
  SmartPointer<CPacket> (operator=(SmartPointer&) 0xb523); m_FileMgr's file hash +0x10.
- dsys_interface: g_StringMap (27 DRESULT -> string id pairs, 0x47a18) + de_msg.dll; dsi_LoadServerObjects
  loads object.lto twice (cb_LoadModule, then sb_LoadModule for the server shell) and binds sres.dll;
  dsi_Init calls an extra init/term pair (0x1a2f4/0x1a30a, names ours) not present in the Linux build.
- de_file: FileTree {TreeType +0, CRezMgr* +4, CRITICAL_SECTION +8, base name +0x20}; DFindInfo_t
  (Linux name) 0x110 bytes; the stream classes (BaseFileStream 0x24 bytes, Dos/RezFileStream) derive
  from DStream and come from ObjectBank<T> with the released object_bank.h and NullCS (Talon:
  LCriticalSection); DOS names are always "%s\%s". df_BuildName / df_GetDirInfo / df_FindClose of the
  Linux build do not exist in 2.1. df_FindNext's dot-skipping loop is
  `while(1){ if(curRet==-1){cleanup} if(name[0]=='.'){findnext; continue;} break; }` (the seed's
  for(;;)/break form hoists an lea). Globals: banks 0x4ec68/0x4ec88, g_nDeFileLastRezPos 0x4ec60,
  g_pDeFileLastRezItm 0x4eca8, g_CV_ShowFileAccess 0x4ee50.
- Server globals: g_pServerMgr = 0x4f5c0 (CServerMgr*); CServerMgr+0x440 = object-ID table (8-byte
  entries: type byte, pointer) -- from CSoundTrack::Init (0x29038).
- LT1 packet.h has inline members (Shogo 2.2 debug server.dll calls them out of line): SetPacketID,
  GetPacketID, ResetWrite, NumBytesWritten, NumBytesToRead, NumBytesAvailableToWrite, GetData and the
  template PopType<T> (pops from the END of the data: Server.dll 0x1ec44, PopType<DDWORD>, used by
  OnMessagePacket). NumBytesToWrite is a multi-statement inline (max - pos - 7, clamped) that /O1 does
  not inline: its out-of-line copy is kept from ftserv.cpp (0xb204), the S_Net/Packet copies are IGNORED.
  CSoundTrack::AddRef/Release/GetStartTime are inline (AddRef COMDAT 0x1e591 placed with S_Net).
- S_Net: FillPacketFromInfo packs colors into two DBYTEs, skips attachments when fewer than 30 bytes
  remain (`continue`), reads the model's AnimTracker (m_pCurAnim +0x30, m_CurTime +0x38, AT_LOOPING
  flag); FillInPlaysoundMessage uses VEC_DISTSQR and a BOOL local override. S_Net is very TU-context
  sensitive (needs ~105..149 extra symbols): impl_common.h (ours; ic_* and CompWorldPos/CompRot
  declarations restricted to functions present in 2.1) provides it; adding ci_IsPointInsideBSP broke
  OnSoundUpdate, so it is excluded.
- S_Object.cpp (whole TU 0x1ec60..0x1f995): CreateTheWorldObject returns DRESULT (INIT_OBJECTCREATESTRUCT,
  then type/flags/VEC_INIT/ROT_INIT); sm_UpdateInBspStatus = `if(m_pWorld && !CanOptimizeObject(pObj))
  {...} else RemoveFromBsp`; FLAG_OPTIMIZEMASK = 0x1612001; IFLAG_INACTIVE_MASK 0x38 (debug ASSERT
  name); UpdateServerObjectStuff / UpdateObject are inlines defined before FullObjectUpdate;
  GetPhysicsVector and CalcMotion return BOOL. DObject: m_pBspLinks +0x18, m_UserFlags +0x2c, colors
  +0x30..+0x33, m_Rotation +0x44, m_Scale +0x54, m_BPriority +0x6f, m_Velocity +0x74, m_Acceleration
  +0x80; **m_ObjectType (+0x6e) is a signed char** (movsx index loads in sm_InitExtraData/TermExtraData).
- Demo TU (0x1f995..0x1feeb, name unknown -- alphabetically between S_Object and server_extradata;
  recon/engine/DE/MiniServ/s_record.cpp, name ours): sm_ReadDemoData, sm_WriteDemoRecord,
  sm_StopDemoRecord, the recorders sm_DemoRecordClientEnter/Exit/Packet/Frame (all no-ops in 2.1 --
  nothing records), sm_PlayDemo, sm_FreeDemoBuffer, sm_StopDemoPlayback, sm_ReadDemoRecord,
  sm_UpdateDemoPlayback. CServerMgr demo fields m_pDemoFile +0x808, m_pDemoBuffer +0x80c, m_pDemoPos
  +0x810, m_pDemoEnd +0x814, m_DemoStartTime +0x818; server flags SIFLAG_PLAYINGDEMO 4, SIFLAG_TIMEDEMO
  8; virtual clients CFLAG_VIRTUAL 0x40, Client::m_VirtualID +0x2ae.
- server_extradata.cpp (0x1feec..0x20485): LT1 loads models synchronously (model_Load on the stream,
  model_AddToStringList for the name); 0x20010 is find-or-load (the atlas name se_UnloadModel is wrong;
  named se_GetModel after AVP2). The AnimTracker (0x44 bytes) is embedded at ModelInstance+0x12c
  (m_Flags BYTE +0x1c, AT_DOCALLBACKS 4); ExtraDataBackup = {AnimTracker, m_pFile +0x44, m_pSkin
  +0x48}; g_ExtraDataStructs at 0x49598 (all Term NULL); LT1 MoveState (0x64) with inline SetupBP;
  WorldBsp m_pWorldObject +0xdc, m_MinBox/m_MaxBox +0xe0/+0xec, m_WorldTranslation +0x11c. Client.exe's
  build calls clienthack_InheritModel(pModel) (Client 0x116e0, Mac Shogo symbol) after loading.
- SMoveAbstract.cpp (0x28be6..0x28e5e): LT1 SMoveAbstract keeps m_pServerMgr (+4) like Talon; 12 virtuals in
  AVP2 order; SetObjectChangeFlags is void (Client.exe inlines the s_Object.h function and drops its
  result); ShouldPushObject / IsServer / CanOptimizeObject return int; DoTouchNotify sets only the stop
  velocity and the object of CServerMgr::m_pCollisionInfo (+0x1ec, released CollisionInfo layout);
  attachments move to parent position + offset, always teleported (flags 0xd), no rotation;
  FullMoveObject has no counters. MoveState has inline Setup(bsp, abstract, obj, priority) and SetupBP
  calling it (Shogo Linux bodies) -- the two-level inline is what gives MoveAttachments its register
  allocation. CanOptimizeObject (with FLAG_OPTIMIZEMASK) moved to s_Object.h: Client.exe inlines it into
  SMoveAbstract::CanOptimizeObject (0x5d810), so the original TU saw its body. The 4-slot vtable right
  after (0x42bf0) is SLMessageHelper's: ctor 0x28a96, ReadObject 0x28aa8, WriteObject 0x28b38,
  WriteHStringArgList 0x28b6d, GetWorld 0x28bd2 (Shogo Linux names) -- a separate TU between the
  sb_* shell-binding functions (0x28997..0x28a95) and SMoveAbstract.cpp; not reconstructed (needs the
  engine's LMessageImpl, CPacket* at +8, packet flag +0x40 bit 0 selects object lookup by list scan).
- CServerMgr: m_MotionInfo +0x1a8, m_pWorldObject +0x378, m_pUnk43C +0x43c (object with Release at
  slot 1), m_pCurProps +0x7a8.

## Seed text policy (coordinator)
- Seed-derived source text is stored as seeded units (recon/seeded/<unit>: copy-range ops against the
  pinned seed + our text), materialized into build/seeded/<unit>; recon/engine keeps our own text.
  Converted: dhashtable.cpp (near-verbatim Jupiter) -> unit "dhashtable"; de_file.cpp re-derived from
  the AVP2 seed text with minimal line edits -> unit "defile" (identical object code). concommand.cpp,
  conparse.cpp, CSBase.cpp, dsys_interface.cpp, server_interface.cpp, bindmgr.cpp were rewritten from
  seeds (few verbatim lines) and stay in recon/engine -- flagged for the coordinator.
- Engine-strand edits to adopted units (scratch tool reseed.py = materialize_seeded.create on a
  candidate dir): packet/refobj.h SmartPointer::operator= returns T* and has a copy assignment
  (Server.dll 0xe1c2 / 0xb523); managers/servermgr_lt1.h now includes packet.h (CPacketRef =
  SmartPointer<CPacket>, the stub CPacket is gone), concommand.h (real ConsoleState_t 0x4c + 8 pad
  bytes), ServerDE* m_pServerInterface, ServerFileMgr::m_hFileTable +0x10, Client_t::m_ViewPos +0x6c,
  DObject::m_Flags +0x28, CServerMgr::DoStartWorld, CSoundTrack::Init/SetRemove/GetTimeLeft,
  SetSoundTrackChangeFlags (inline), CreateInterLink; new TUs SoundTrack.cpp and s_concommand.cpp
  (AVP2 bases). All managers TUs stay EXACT after the header unification.

- One CServerMgr: recon/engine/DE/MiniServ/ServerMgr.h and DE/NewNet/netmgr.h are now shims that include
  the managers unit's servermgr_lt1.h; the engine draft's facts were merged into it (CNetHandler vtable
  {dtor, NewConnectionNotify, DisconnectNotify, HandleUnknownPacket} = Server.dll vtable 0x42868;
  CBaseDriver::m_DriverFlags +0x44, SendPacket/GetPacket slots; CServerMgr Init/Term/Update/ctor/dtor);
  servermgr_lt1.h includes the engine's ClassMgr.h instead of its stub. server_interface.cpp,
  dsys_interface.cpp and ClassMgr.cpp now use it (seeded_includes managers, packet) -- all still EXACT.
- Client.exe's de_memory.cpp defines operator new/delete as dalloc/dfree wrappers (0x1c720; delete
  folded at 0x17bf0), unlike Server.dll (CRT): `#ifdef DE_CLIENT_COMPILE` in de_memory.cpp (switch ours).

## Licence hygiene conversion (all seed-derived engine text -> seeded units)
- Rule (coordinator): every recon/engine file with >= 25% AND >= 10 verbatim seed lines becomes (part
  of) a seeded unit; one base repo per unit, base file = dominant seed file. Units created:
  `engine_jupiter` (base assets/external/gh_jupiter: classbind.cpp/.h, concommand.cpp/.h,
  dsys_interface.cpp + appresource.h, stringmgr.cpp/.h), `engine_avp2` (base gh_avp2_recon: ClassMgr.cpp,
  CSBase.cpp, conparse.cpp, bindmgr.cpp/.h, winbind.h, bdefs.h, de_memory.cpp/.h, counter.cpp/.h),
  `stdlith` (base gh_jupiter: Helpers.cpp, StringHolder.cpp, struct_bank.cpp). Recreated with the new
  copy-op matcher (more text expressed as copy ranges): dhashtable (+ dhashtable.h), defile, lt1quat,
  managers, packet, rezmgr, streamsim. The 18 converted files were removed from recon/engine; 13 TUs now
  compile from build/seeded/<unit> (`"seeded"` in the manifest), headers through `include_dirs` entries
  build/seeded/engine_jupiter, build/seeded/dhashtable (placed LAST: a seeded dir before AppHeaders
  reorders symbol tables in some objects).
- Audit (`python scripts/seedtext_audit.py recon/engine`). Before: 27 files flagged; the 18 meeting the
  rule (>= 10 verbatim lines):
  ```
   26.5%   22/83   DE/MiniServ/ClassMgr.cpp         29.8%   28/94   DE/Shared/CSBase.cpp
   55.0%   11/20   DE/Shared/bdefs.h                80.0%   36/45   DE/Shared/classbind.cpp
   61.0%   97/159  DE/Shared/concommand.cpp         35.1%   13/37   DE/Shared/concommand.h
   61.5%   16/26   DE/Shared/conparse.cpp           70.0%   14/20   DE/Shared/dhashtable.h
   96.8%   30/31   DE/win/appresource.h             73.7%   14/19   DE/win/bindmgr.cpp
   96.0%   24/25   DE/win/counter.cpp               76.5%   26/34   DE/win/de_memory.cpp
   46.2%   54/117  DE/win/dsys_interface.cpp        75.0%   60/80   DE/win/stringmgr.cpp
   80.0%   12/15   DE/win/stringmgr.h               97.4%   37/38   StdLith/Helpers.cpp
  100.0%   37/37   StdLith/StringHolder.cpp         98.0%   48/49   StdLith/struct_bank.cpp
  ```
  After (final run of this pass; flagged files are all below 10 verbatim lines):
  ```
   22.2%    4/18   recon\engine\DE\MiniServ\ClassMgr.h                          
   50.0%    1/2    recon\engine\DE\MiniServ\ServerMgr.h                         SEEDED-UNIT
   70.0%    7/10   recon\engine\DE\MiniServ\s_Object.h                          SEEDED-UNIT
    3.1%    3/97   recon\engine\DE\MiniServ\s_record.cpp                        
   30.0%    3/10   recon\engine\DE\MiniServ\server_extradata.h                  SEEDED-UNIT
    0.0%    0/1    recon\engine\DE\NewNet\netmgr.h                              
    0.0%    0/67   recon\engine\DE\Shared\Huffman.cpp                           
    0.0%    0/20   recon\engine\DE\Shared\Huffman.h                             
   75.0%    9/12   recon\engine\DE\Shared\classbind.h                           SEEDED-UNIT
    0.0%    0/6    recon\engine\DE\Shared\dstream.cpp                           
    9.3%    4/43   recon\engine\DE\Shared\impl_common.h                         
   26.3%    5/19   recon\engine\DE\Shared\moveobject.h                          SEEDED-UNIT
    0.0%    0/27   recon\engine\DE\win\SoundData.cpp                            
   20.0%    1/5    recon\engine\DE\win\SoundData.h                              
   40.0%    2/5    recon\engine\DE\win\bindmgr.h                                SEEDED-UNIT
  100.0%    6/6    recon\engine\DE\win\counter.h                                SEEDED-UNIT
    5.9%    1/17   recon\engine\DE\win\de_file.h                                
   50.0%    3/6    recon\engine\DE\win\de_memory.h                              SEEDED-UNIT
    8.8%   11/125  recon\engine\DE\win\server_interface.cpp                     
   25.0%    1/4    recon\engine\DE\win\streamsim.h                              SEEDED-UNIT
   50.0%    1/2    recon\engine\DE\win\winbind.h                                SEEDED-UNIT
   27.8%    5/18   recon\engine\StdLith\AbstractIO.cpp                          SEEDED-UNIT
   16.7%    3/18   recon\engine\StdLith\MemoryIO.cpp                            
  files above threshold: 11
  ```
  Verbatim seed lines kept as "our" text inside the units' edits: 702 -> 124 (the matcher now copies
  reordered runs and runs from extra base files; remaining largest: managers ServerMgr.cpp, rezmgr.cpp).
- Identity proof: all 75 objects compiled before the conversion (obj0) and after (obj1) are identical in
  canonical COFF form (only the .file record differs: build_engine now compiles by base name from the
  source directory); obj1 vs. the converted build are byte-identical (raw). build_engine output and
  analysis/engine_recon_status.json identical before/after.

## Unresolved (not strict, documented)
- Client.exe CClientMgr::BindSharedTextures is now EXACT: engverify accepts a folded empty body
  (`ret`) bound to several symbols when some of them are located there (cm_OnTextureBound with df_Term /
  con_ExhaustMemory at 0x20b40) and reports it explicitly ("folded empty body accepted in ...").
- Server.dll residues: sm_AddOrQueueClientMessage (5 bytes, [base+index] operand order, TU context;
  present since the managers pass), OnClientUpdatePacket (89 bytes; register/operand order follows TU
  symbol count -- sweeps of 0..160 extra declarations never reproduce it together with the other S_Net
  functions), sm_UpdateDemoPlayback (s_record.cpp, register allocation; not count-sensitive), HNode::Load.
- Client.exe S_Net Fill* functions: /O2 inlines CPacket::WriteType differently (the WriteType COMDATs
  stay out of line in the image); Client sm_DemoRecordPacket / sm_UpdateDemoPlayback; Client
  se_InitModel: the image keeps `or byte ptr [esi+0x148],4`, our /O2 build splits it into
  load/or/store around the m_pUserData store (BYTE/char/DDWORD types, statement order, tracker pointer
  tried; Server.dll is EXACT). Client SMoveAbstract::MoveAttachments: the image adds this.x + v.x, ours
  v.x + this.x -- the same TU-context window (~50..160 extra declarations) that Server.dll needs flips
  Client.exe the other way, so the original server and client builds saw different header contexts.
- Client.exe Packet.cpp packet_Get (0x42700) and CPacket::WriteRaw (0x42ab0): seed-pass residues
  (inline budget / TU context), owned by the packet seeded unit. Adding any member to CPacket changes
  Client.exe CPacket::Append (context), so the LT1 ResetWrite inline is spelled as a helper in
  s_concommand.cpp instead.
- HNode::Load (Server.dll 0xe3b5, 30 bytes): VC5 keeps 0 in eax across `if(bHasChildren)` (i=0 and the
  else-branch NULL stores share it); the original stores immediates. Not a context effect (extern /
  function-count sweeps, real headers); source form unknown.
- Huffman.cpp: Save / PopSmallest commutative operand orders are TU-context dependent and are
  reproduced together only with PopSmallest defined after Save (static, non-inline: Client.exe calls it).

## Tooling changes
- build_engine: TUs from seeded units (`"seeded": "<unit>"`, source materialized by
  scripts/materialize_seeded.py into build/seeded/<unit>, unit dir first on the include path); per-TU
  `cflags` and library-level flags (`"lib": key` -> manifest `libraries[key].cflags`); EH funclets of a
  library assigned by layout (`libraries[key].funclet_window`, `link_order`); vtables verified after the
  function pass; expected RVAs / not_linked keyed per object (file-local names such as `_$E1` repeat).
- engverify: `funclet_layout`, `check_vtables` (from scripts/seed_rezmgr_verify.py), empty-string
  literals in .bss COMDATs (proven by zero image bytes), direct expected-RVA check (tiny functions),
  identical-COMDAT folding accepted only when every folded symbol is itself located there,
  NOT_LINKED_UNCONFIRMED for absent functions whose masked pattern is generic.
- build_engine: per-TU `defines` (extra /D per module, e.g. DE_SERVER_COMPILE for managers TUs in
  Server.dll); include dir build/src/b2_21/Misc (shipping StdLith headers).
- build_engine: per-TU `ignore` (header COMDAT copies whose kept copy is proven from another TU; status
  IGNORED) and `seeded_includes` (headers of a seeded unit, e.g. rezmgr.h for de_file.cpp).
- engverify: library references accept any of the names the inventory records for a byte-identical
  CRT entry (memcpy|memmove, strcpy|_mbscpy) plus CRT label aliases (chkstk.obj -> __chkstk /
  __alloca_probe); `not_linked` functions -> NOT_LINKED; non-matching functions with an expected RVA
  report the number of differing unmasked bytes there.
- build_engine compiles each TU from its source directory by base name (`cwd` = source dir): the COFF
  .file record holds only the file name, so objects no longer depend on where the text lives (recon/engine
  or build/seeded/<unit>). `include_dirs` entries build/seeded/<unit> are materialized before compiling;
  `--keep-seeded` compiles an existing build/seeded/<unit> as is (work in progress; store it afterwards
  with `materialize_seeded.py --recreate`).
- engverify: folded empty bodies -- an address bound to several symbols whose image bytes are `ret` /
  `ret n` is accepted when some of the bound symbols are located there; reported per binding
  (`folded_empty`) and in the bind table (`_folded_empty_unreconstructed`).
- materialize_seeded: `--recreate UNIT --candidate DIR` re-derives a unit's edits from an edited
  candidate (keeps the file mapping, own files and extra bases; `--map FILE=BASEPATH` adds files);
  `--extra FILE=BASEPATH` lets a file copy runs from further base files of the same repo (recorded with
  their sha256 in seed.json `extra_bases`); the copy-op matcher aligns on whitespace-normalized lines,
  copies reordered runs in a second pass and reports the verbatim lines left in our text; `git_head`
  tolerates a base repo that is not a git toplevel (warns only when a commit is pinned).
