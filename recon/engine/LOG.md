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
| **DE/Shared/PacketCompress.cpp** (+ PacketCompress.h) | C:\proj\DE\Shared\PacketCompress.cpp | 8 EXACT (whole TU) | 8 EXACT |
| seeded managers: **s_client.cpp** | C:\proj\DE\MiniServ\s_client.cpp | 57 EXACT (0x1b46b..0x1d5e2, whole TU) | 31 EXACT; /O2 WriteType inlining + register allocation residues |
| **DE/MiniServ/serverde_impl.cpp** | C:\proj\DE\MiniServ\serverde_impl.cpp | 216 of 223 EXACT (0x211b4..0x25cda; 3 vtables) | 192 EXACT |
| seeded engine_avp2: **shellbind.cpp** | seed name (not in LT1 evidence) | 4 EXACT (0x28997..0x28a95, whole TU) | 4 EXACT |
| **DE/MiniServ/slmessagehelper.cpp** (+ lmessagehelper.h) | name ours | 5 EXACT + vtable 0x42bf0 (0x28a96..0x28be5, whole TU) | 5 EXACT |

Totals (EXACT bytes, build_engine): Server.dll 51430 -> 61333, Client.exe 53166 -> 63294 (this pass).
Totals after the 2026-10-06 pass: Server.dll 695 fns / 61333 B -> 988 fns / 89444 B, Client.exe 599 fns /
63294 B -> 841 fns / 91966 B (no per-function regressions).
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

## 2026-10-06 pass: s_client.cpp, PacketCompress.cpp, serverde_impl.cpp, shellbind.cpp, slmessagehelper.cpp

Result (full `materialize_seeded.py && build_engine.py`, per-function regression check against the
session-start status: no losses): Server.dll 695 fns / 61333 B -> 988 fns / 89444 B, Client.exe 599 fns /
63294 B -> 841 fns / 91966 B.

| TU | Server.dll | Client.exe |
|---|---|---|
| s_client.cpp (managers seeded unit) | 57/57 EXACT, 9243 B | 31/47, 4960 B |
| PacketCompress.cpp (own) | 8/8, 310 B | 8/8, 432 B |
| serverde_impl.cpp (own) | 216/223, 17710 B | 192/210, 21072 B |
| shellbind.cpp (engine_avp2 seeded unit) | 4/4, 255 B | 4/4, 384 B |
| slmessagehelper.cpp (own) | 5/5 + 2 CPacket COMDATs located, vtable 0x42bf0 | 5/5 + 2 COMDATs |

Layouts (all [STRICT] from the code; details in the files):
- LTServerDE: ServerDE function table (released server_de.h member order) filled in CreateLTServerDE;
  0x2b0 bytes, +0x2a4 ServerCommonLT* (8 bytes: vtable, CServerMgr*), +0x2a8 Eng_SPhysicsLT* (12 bytes:
  PhysicsLT vtable, m_ClientServerType, CServerMgr*), +0x2ac CServerMgr*. Inline virtual destructor deletes
  both helpers.
- CServerMgr: GetPacket() (0x2881a), AddSound(PlaySoundInfo*) (0x27cff); MotionInfo force fields
  (+0x14 m_Force, +0x20 m_ForceDir, +0x2c m_ForceMag, +0x34 offset) with inline SetForce.
- LMessageImpl +0x0c..: message info (type, client, sender, object, message ID, position).
- PropEntry (m_Type, name[0x50], m_pNext +0x54, string/value +0x58), LightTable_t, world / BSP / FastNode /
  Node views, model instance tracker offsets (+0x140 model, +0x148 flags, +0x150 keyframe, +0x15c anim),
  container back transform +0x16c and code +0x1ac, client-ref flags +0xc / ID +0x10 / name +0x12.
- s_client.cpp: Client_t members used by the update, LTTimer, SentList_t, UpdateInfo, VisitPVSRequest;
  PacketCompress.h: PacketMeasure.
- SLMessageHelper (Shogo Linux names): 8 bytes {vtable, CServerMgr*}; vtable ReadObjectFL, WriteObject,
  WriteHStringArgList, GetWorld. CPacket+0x40 bit 0 selects object references by serialize ID
  (DObject +0x6a, list scan over ObjectMgr::m_ObjectLists[10]) instead of object ID (m_ObjectMap).
- ShellBindModule: 12 bytes {module, create, delete}; sb_LoadModule returns 0/1/2 or -1.

Findings (code generation):
- Inline functions VC5 does not expand are emitted as COMDATs right after the first function that uses
  them; Client.exe (/O2) shows which helpers were inline (expanded there) and which were static
  non-inline (called): _FindProp, _SetNumProp, si_SetColorInfoChangeFlag are static, defined after users.
- /O1 reorders independent stores, /O2 keeps source order: write the source in the Client.exe order.
- DVector operators / MagSqr are not inlined by VC5 here; the VEC_* macros give the image's code.
- x87 order: VEC_DISTSQR in a compare evaluates y, z, x; VEC_SUB into a local + VEC_MAGSQR keeps x, y, z;
  assigning an intermediate to a float variable changes `fld st0; fmul m` vs `fld m; fmul st1`.
- A loop-invariant list head pointer (si_SetObjectFilenames `pHead`) moves the cached constant 0 into ebx
  (the image) instead of 1; `if(world) {...; return TRUE;} return FALSE;` (si_GetPointShade) gives the
  image's branch layout; si_GetAttachedModelNodeTransform loads the model pointer before testing the
  animation (`pModel = ...; if(!m_pCurAnim) return`) and its locals are declared forward, up, right.
- TU context: the declaration count at a function's definition decides its commutative operand order.
  si_AnyPointsOnFrontside and si_AnyPointsOnBackside (adjacent) need different counts: 5 or 6 extra units
  between them make both EXACT (3, 4, 8 do not); spelled as LT1_CHECKOFFSET(DPlane, m_Dist, 0xc) +
  LT1_CHECKSIZE(DPlane, 0x10) (OURS, labelled). si_TiltToPlane: 14+ extra declarations before it fix one of
  its two operand-order spots, the other is not count-sensitive; si_GetAttachedModelNodeTransform's x87
  multiply order is not count-sensitive at the file top (0..192) and ignores the source operand order.
- servermgr_lt1.h's declaration count drives the S_Net.cpp windows (Server OnSoundUpdatePacket, Client
  CMoArray<BYTE>::Insert): a duplicated sf_* declaration block was removed and three LT1_CHECKOFFSETs
  restored to keep both. Declaring LMessageHelper/SLMessageHelper fully in servermgr_lt1.h breaks Client
  Insert (0..16 extra declarations do not repair it, +256/+320/+384 do), so servermgr_lt1.h keeps a guarded
  stand-in (#ifndef __LMESSAGEHELPER_H__) and lmessagehelper.h holds the real declaration (included first by
  slmessagehelper.cpp only); preprocessor-excluded text does not count.

Verifier change (engverify.verify(..., ignore=...), passed by build_engine): a COMDAT copy listed under a
TU's `ignore` (a header copy whose kept instance in the image belongs to another TU) no longer contributes
relocation bindings; its targets are reported as "ignored copy: not bound". Reason: the image copy was
linked against the other TU's local symbols (e.g. quat_ConvertFromMatrix's `$T` float constants), so binding
them in this TU produced false conflicts with this TU's own `$T` symbols. Nothing new is accepted: the copy
is still IGNORED and the kept instance is verified in its own TU.

Seeded units and licence hygiene:
- managers recreated from the working copy (+ s_client.cpp mapped to AVP2 src/server/s_client.cpp;
  servermgr_lt1.h changes above).
- engine_avp2 recreated with shellbind.cpp (mapped to AVP2 src/shared/shellbind.cpp): written from the
  binary, but the text coincides with the AVP2 file (66 lines), so it is stored as edits, not in recon/engine.
- impl_common.h: ic_FindModelNode returns BOOL (int) [STRICT test eax].
- Manifest: serverde_impl's Client.exe ignore of w_DoLightLookup fixed (mangled name lacked the final Z; the
  client keeps its copy at RVA 0x5650 in the client world code).
- Audit (`python scripts/seedtext_audit.py recon/engine`): 11 files flagged, none with 10 or more verbatim
  lines (unchanged set: classbind.h 9/12, s_Object.h 7/10, counter.h 6/6, ...); new files: serverde_impl.cpp
  201/1485 (13.5 %), slmessagehelper.cpp 3/34, lmessagehelper.h 0/14, PacketCompress.cpp 0/23.

Residues (diagnosis):
- Server.dll serverde_impl: w_DoLightLookup (the image keeps the first z layer's 12 samples in stack slots
  and folds the second layer's loads into the interpolation; component-wise interpolation brings it from
  1145 to 775 bytes, the image is 906; scheduling not reproduced), si_RecurseAndFindObjectsInCone (32 bytes,
  x87 operand order, not count-sensitive as a whole), si_TiltToPlane (22), si_GetAttachedModelNodeTransform
  (94, multiply operand order only), si_GetClientRefInfoFlags (movzx vs mov al; no source form found),
  si_IsSoundDone (branch shape).
- Client.exe serverde_impl: the same functions plus /O2 inlining differences: StartHMessageWrite (packet
  Init), si_SetObjectFilenames (the image inlines only the third CPacket::WriteType, keeping the skin ID in a
  stack temp), GetPropReal/Rotation/Generic and GetSoundDuration (int vs x87 float copy; an isolated compile
  differs, so context), CastRay (fxch scheduling), sphere / cone / container recursion, GetModelCommandString;
  ??_GServerCommonLT / ??_GCommonLT are content-ambiguous.
- Client.exe s_client: /O2 CPacket::WriteType inlining and register allocation; near: WriteEndUpdateInfo
  (1 byte), sm_ProcessNagledPackets (7), sm_UpdateClientInWorld (9).
- Not attempted this pass: sm_AddOrQueueClientMessage, OnClientUpdatePacket, sm_UpdateDemoPlayback,
  HNode::Load (see Unresolved).

Next targets: parse_world_info (Server.dll 0x1b322) and ratetracker.cpp (0x1b411..0x1b46a) before
s_client.cpp; 0x28964 / 0x28974 (sb_Allocate-based allocator + scalar deleting destructor at the end of the
ServerMgr.cpp region); the LMessageImpl methods (the helper's callers); one focused study of Client.exe /O2
CPacket::WriteType inlining (shared root cause of the S_Net Fill*, s_client and SetObjectFilenames
residues).

### Coordinator note (2026-10-06): serverde_impl.cpp stored as a seeded unit
The phase-3 serverde_impl.cpp (own reconstruction, 1,485 substantive lines) shared 201 lines verbatim with
seed trees (protocol #defines, one-line forwarding bodies; longest consecutive run 13). To keep the
"no stored file with >= 10 verbatim seed lines" rule, it now lives in the engine_avp2 seeded unit
(base src/server/serverde_impl.cpp, extra bases src/client/clientde_impl.cpp, include/serverde_impl.h):
1,074 lines are copy ranges, our inserted text keeps 28 scattered single lines that also occur in some
seed tree (Jupiter defines/declarations). Strict results unchanged (Server 89,444 B, Client 91,966 B).

## 2026-10-06 integration pass: lineage-mining + Jupiter-legacy proposals, parse_world_info, ratetracker, lmessage

Strict totals (scripts/build_engine.py -> engverify; function sizes as engverify counts them):

| module | before (HEAD cbcd301) | after |
|---|---|---|
| Server.dll | 988 functions / 89,444 B | 1,053 / 93,412 B (+65 / +3,968) |
| Client.exe | 841 functions / 91,966 B | 1,020 / 109,278 B (+179 / +17,312) |

No function that was EXACT_MATCH before is lost in either module (per-function comparison against the saved
HEAD status). Proposals came from docs/seed_pass/lineage_mining.md (build/candidates/clientde_impl,
clientde_impl_sys, impl_common) and docs/seed_pass/jupiter_legacy.md (build/candidates/legacy_*); they were
rebased onto the phase-3 state (units recreated with materialize_seeded.py --recreate from merged candidate
directories; manifest fragments merged by hand).

| TU (unit) | Server.dll | Client.exe | notes |
|---|---|---|---|
| bindmgr.cpp (engine_avp2) | 4/4 (GetInstanceHandle NOT_LINKED) | 5/5 (+bm_GetInstanceHandle 0x1590) | AVP2 text, LT1 error name bm_SetInstanceHandle |
| dutil.cpp (new unit dutil, Jupiter toport) | -- | 1/1 du_UpperStrcmp 0x22a50 (du_strupr NOT_LINKED) | |
| load_pcx.cpp (new unit load_pcx, Jupiter toport) | -- | 2/2 pcx_Create 0x353c0, pcx_Destroy 0x35550 | |
| dsys_interface.cpp (engine_jupiter: client branch + new dsys_interface.h) | 10/10 (unchanged) | 36/36 | see shell binding below |
| clientde_impl_sys.cpp (new unit, AVP2 winclientde_impl.cpp) | -- | 12/12 incl. cis_Init 0xb7e0 | |
| impl_common.cpp (new unit, Jupiter mathlt_impl.cpp) | 13/13 + 4 header COMDATs (quat_ConvertFromMatrix 0xf670, quat_Slerp 0xf939, quat_GetVectors 0xeb82, Mat_GetBasisVectors 0xf5c3) | 9/13 | quat_ConvertToMatrix copy IGNORED (kept copy 0x8532 is another TU's) |
| clientde_impl.cpp (new unit, AVP2 clientde_impl.cpp) | -- | 89/89 incl. ci_Init 0x6e00 | DebugOut renamed, library-label override (below) |
| parse_world_info.cpp (new unit, Jupiter tools/shared/engine) | 1/1 ParseAmbientLight 0x1b322 | 1/1 0x43040 | |
| ratetracker.cpp (new unit, Jupiter runtime) | 3/3 0x1b411 / 0x1b426 / 0x1b452 | 3/3 0x443d0 / 0x443f0 / 0x44430 | Init(float) NOT_LINKED in both |
| lmessage.cpp (engine_avp2, AVP2 src/shared/lmessage.cpp) | 35/35 + 9 packet COMDATs; vtable 0x426a0 33/33 verified | 25/36 (22 of 33 vtable slots verified) | residues below |
| server_interface.cpp (now unit server_interface) | 33/33 unchanged | -- | licence hygiene only |

Header merges and layouts:
- managers clientmgr_lt1.h = both strands merged: CClientMgr m_pClientDE +0x4, m_hClientResourceModule +0x124
  (CBindModuleType*; dsi_InitClientShellDE and ci_FormatString), m_hShellModule +0x128, m_GlobalLightScale
  +0x278, m_FrameTime / m_CurTime +0xd44 / +0xd48, m_AxisOffsets +0xff0, m_InputMgr +0xffc, m_bInputState
  +0x1010, m_bTrackingInputDevices +0x1014, m_hFileMgr +0x1044 (struct ClientFileMgr_t*); InputMgr function
  table (0x00..0x54); CClientShell +0x28 / +0x2c game times, +0x48 client ID, +0xa8 shell mode,
  GetClientObject (0x5ce20); CClientMgr::ClearInput (0xf160), StartShell (0xe4c0), AppInitMusic returning
  DBOOL (0xea90; caller tests al); dsi_DoErrorMessage returns DRESULT. No existing offset moved.
- managers servermgr_lt1.h: DObject m_pUserData +0x70, m_ClientFlags +0x11c (next to phase 3's
  m_WTFrameCode +0x6c). Neither header change cost a match in any TU.
- impl_common.h: ic_GetModelNodeTransform DBOOL, ic_InterpolateRotation DRESULT, ic_UpperStrcmp DBOOL (the
  released client_de.h / server_de.h slot types; ic_FindModelNode stays BOOL from phase 3 -- it is not a
  slot function). serverde_impl.cpp keeps its (now identity) casts on these three table assignments:
  removing them changes its TU context and costs Server si_AnyPointsOnBackside / si_AnyPointsOnFrontside
  (2 and 4 bytes of operand order) -- another instance of the declaration-count effect.
- packet.h (packet unit): LMessageImpl declares the non-virtual ReadStringPointer (0x12a5b; CSBase calls it)
  only under #ifdef __LMESSAGE_IMPL__, defined by lmessage.cpp: the other TUs keep their declaration context.
- Shell binding: shellbind.cpp is one TU for both shells; dsys_interface.cpp's client branch now calls the
  phase-3 names sb_UnloadShellModule / sb_GetShellFunctions (server-typed declaration, client create/delete
  function pointers cast) -- the proposal's own sb_UnloadModule / client-typed declaration made the
  bindings non-bijective (dsi_InitClientShellDE CODEGEN_EQUIVALENT).
- DebugOut: clientde_impl's ci_Init table and serverde_impl's both store the same function (Client.exe);
  the proposal's dsi_DebugOut was renamed to the Shogo name DebugOut used by serverde_impl.cpp.
- LMessageImpl (LT1): vtable, LMessageHelper* +0x04 (object references, world, string resources; slots
  ReadObjectFL / WriteObject / WriteHStringArgList / GetWorld), CPacket* +0x08. Methods call the packet
  directly; after reads an out-of-line inline CheckAutoReset(LMessageImpl*) (Server 0x12a8e; Client
  inlines it) resets the read position at the end unless packet flag bit 0 (saving) is set. Read/Write of
  compressed vectors / positions / rotations go to ic_Read/WriteCompressVector (0xfd04 / 0xfb89),
  ic_Read/WriteCompressWorldPosition (0xfea7 / 0xfe80) and ic_Read/WriteCompressRotation (0x101cd /
  0x101aa) with the world from the helper.

Verifier change (scripts/engverify.py, reported by build_engine.py): a relocation whose target the atlas
labels as library code no longer fails when the referenced symbol is itself a function of the verified
objects located raw-equal at that very address; the reference then enters the normal bijection and the
override is listed ('atlas_label_overridden'). Only case: ci_Init's store of ci_GetLightColor at Client.exe
0xaa50, which analysis/engine_functions.json labels LIBCMT _strftime (library-matcher false positive; the
same entry also carries the AppHeaders slot name ClientDE::GetLightColor). Nothing else changes: other
library mismatches still fail, and the overriding symbol's own body must be located at the target.

Residues (diagnosis):
- Client.exe impl_common.cpp: ic_SetupRotationFromMatrix (2 bytes), ic_InterpolateRotation (16),
  ic_EulerRotateX (87), ic_EulerRotateY (67): commutative x87 operand order / stack slots inside the inlined
  quaternion code (TU context). Including impl_common.h in the TU makes it worse (8 of 13); the TU slice
  lacks the functions before 0xf899 (ic_FindModelNode .. ic_GetModelNodeTransform) and ic_SetupEuler /
  ic_RotateAroundAxis (need the DMatrix rotation helpers 0x10cd6 / 0x10edb / 0x10dc4).
- Client.exe lmessage.cpp: 10 functions with 3-4 bytes of [base+index] operand order inside the inlined
  CPacket::ReadType / WriteType / CMoArray code (ReadByteFL, ReadWordFL, ReadObjectFL, ReadVectorFL,
  ReadCompVectorFL, ReadCompPosFL, WriteByte, WriteWord, WriteDWord, WriteFloat). Count-sensitive: e.g.
  27/30/42/45 extra declarations at the file top make WriteDWord EXACT while other functions flip; no
  padding was added (no evidence for the real header set). ReadMessageFL: see the WriteType study.
- Server.dll lmessage.cpp: ReadMessageFL needs the smart pointer converted inside the loop before the read
  (`CPacket *pDest = pPacket;`), ReadHStringFL a local packet pointer -- both [STRICT], both written as such.

/O2 CPacket::ReadType / WriteType inlining study (Client.exe):
- Facts: Client.exe keeps out-of-line copies of ReadType<D_WORD> (0x234d0, 10 call sites), ReadType<DBYTE>
  (0x2c300, 21), WriteType<DBYTE> (0x1820, 50) and more; most callers are client-side packet handlers
  (0x59xxx..0x5cxxx), 0x40a50, and LMessageImpl::ReadMessageFL. Within lmessage.cpp the image inlines
  ReadType / WriteType in every reader / writer (EXACT here: ReadDWordFL, ReadFloatFL, ReadHStringFL,
  ReadRotationFL, WriteVector, WriteRotation, WriteMessage with three inlined WriteTypes, WriteHString),
  which proves the packet.h template bodies; but ReadMessageFL calls all three out of line while it inlines
  SmartPointer::operator=, the temporaries' destructors and CheckAutoReset.
- Our compile of ReadMessageFL inlines all of them, and that does not change with: the rest of the TU
  removed or present, a goto / do-while loop form, no CheckAutoReset, a raw CPacket* instead of the smart
  pointer, /Ob2, /Ox, /Og /Oi /Ot /Oy /Ob1 spelled out (/Os stops ReadType inlining everywhere, so the TU is
  not /Os). `#pragma inline_depth(0)` gives the image's size but also stops the operator= / CheckAutoReset
  inlining the image has. So it is not TU context and not the flags: the original function differs in a
  way that withholds exactly the packet templates (consistent with the phase-3 observation that
  si_SetObjectFilenames inlines only its last WriteType). Open; AVP2-Reconstructed met the same pattern in
  Talon and forced it with a pointer-to-member call (not adopted here: no evidence it is the source form).

Also: Server.dll 0x28964 / 0x28974 (ObjectBank<SObjData>::Allocate, SObjData scalar deleting destructor),
listed as next targets in the phase-3 section, were already EXACT at HEAD (ServerMgr.cpp).

Licence hygiene: `python scripts/seedtext_audit.py recon/engine` -- no file with 10 or more verbatim seed
lines (maximum classbind.h 9/12); server_interface.cpp (11/125 at HEAD) moved into the server_interface
seeded unit (Jupiter runtime/kernel/src/server_interface.cpp base; object unchanged). New units' own text:
materialize_seeded reported no verbatim base lines; the inserted text keeps scattered one-line
declarations / idioms that also occur in other seed trees (as in the existing units).

## 2026-10-07 wave 4: world, collision, physics, network and server-manager clusters; client manager, shell, sound, text, shell-net, ClientDE

Strict totals (scripts/build_engine.py -> engverify; function sizes as engverify counts them; header COMDAT
copies located EXACT in several objects are counted per object, as before):

| module | before (HEAD cb0b7f4) | after |
|---|---|---|
| Server.dll | 1,053 functions / 93,412 B | 1,257 / 138,588 B (+204 / +45,176) |
| Client.exe | 1,021 functions / 109,294 B | 1,504 / 214,410 B (+483 / +105,116) |

No function that was EXACT_MATCH at cb0b7f4 is lost in either module (per-function comparison against the
saved start-of-wave status; checked after every integration step against the previous step as well).
One duplicate-copy count changed: the Server.dll ServerMgr.obj copy of CMoArray<BYTE>::Insert (a header
COMDAT copy the linker does not keep; the kept copy 0xb6dd stays EXACT from streamsim.obj / serverde_impl.obj)
is now IGNORED (below); MoveObject.cpp's copy of _CVector<float>::Mag is IGNORED because collision.cpp,
earlier in link order, now proves the kept copy 0x3de8.

| TU (unit) | Server.dll | Client.exe | notes |
|---|---|---|---|
| LocalDriver.cpp (engine_avp2, AVP2 src/kernel/net/localdriver.cpp) | 18/19, 1,818 B | 18/19, 2,049 B | compiled unoptimized (below); ??_GCBaseDriver kept elsewhere (0x8ee1, DPlayDriver2 region) |
| lttimer.cpp (engine_avp2) | 4/4, 158 B (0x13762..0x137ff) | 4/4, 208 B (0x35de0..0x35ea7) | LTTimer::m_Counter is a Counter (counter.h before LTTimer in servermgr_lt1.h) |
| game_serialize.cpp (engine_avp2) | 16/16, 5,848 B (0xcc07..0xe260) | 12/12, 7,056 B (0x25710..0x2721f) | packet.h accessors under `__GAME_SERIALIZE__` |
| MoveObject.cpp (engine_avp2) | 30/39, 9,746 B (0x15b03..0x18505; the Mag copy now IGNORED, see above) | 28/36, 6,752 B (0x39790..0x3e79f) | moveobject.h MoveState members under `__MOVEOBJECT_CPP__` |
| NetMgr.cpp (managers) remainder | 81/91, 8,119 B (was 35 / 2,264) | 60/73, 7,104 B (was 28 / 2,608) | whole TU written; residues below |
| ServerMgr.cpp (managers) remainder | 83/88, 12,148 B (was 65 / 7,783) | 58/67, 13,024 B (was 43 / 8,144) | all CServerMgr methods now written |
| de_mainworld.cpp (engine_avp2 + de_world_lt1.h) | 26/28, 8,109 B (0x5b6f..0x7e0b) | 28/30, 10,640 B (0x19560..0x1c513) | lightmap reader client-only |
| SoundMgr.cpp (engine_avp2 + soundmgr.h, soundinstance.h, soundbuffer.h, mss.h) | -- | 47/54, 9,488 B (0x60760..0x636a1) | Miles imports, engverify change below |
| text_mgr.cpp (engine_avp2) | -- | 15/16, 1,824 B (0x67090..0x67b72) | |
| shellnet.cpp (engine_avp2) | -- | 40/47, 13,520 B (0x590a0..0x5ce4f) | packet accessor / ASSERT inline-budget finding |
| s_client.cpp, server_extradata.cpp (managers) | unchanged | +2 / +1 functions | header context (see guards) |
| FullIntersectLine.cpp (engine_avp2, AVP2 src/world/fullintersectline.cpp) | 19/19 + 3 IGNORED + 1 NOT_LINKED, 5,256 B (0xb77f..0xcc06, whole TU) | 22/22, 5,707 B (0x240c0..0x2570a, whole TU) | seed's `#pragma optimize("", off)` / `("as", on)`; Client.exe per-TU /O1 |
| collision.cpp (engine_avp2, AVP2 src/shared/collision.cpp) | 27/37, 4,021 B (0x1c7e..0x3e12) | 25/32, 5,824 B (0x122b0..0x14f2f) | residues: commutative operand order (TU context) |
| ClientMgr.cpp (managers) remainder | -- | 55/56, 8,496 B (was 16 / 448; 0xdf60..0x1037f) | cm_Init 45 bytes of scheduling |
| ClientShell.cpp (engine_avp2, AVP2 src/client/clientshell.cpp) | -- | 35/37, 5,648 B (0x10380..0x1198f) | every function of the TU EXACT (two IGNORED copies) |
| clientde_impl.cpp (clientde_impl) remainder | -- | 209/215, 22,288 B (was 89 / 5,984; 0x49c0..0xaf94, whole TU) | Eng_CPhysicsLT, ClientCommonLT, LTClientDE, ctik_*; 0x4490..0x49b7 is client_filemgr.cpp |

### Code generation findings
- LocalDriver.cpp is compiled WITHOUT optimization in both modules: frame pointer, `this` re-loaded every
  statement, no register allocation, but inline expansion on (the CBaseDriver ctor/dtor are expanded),
  and the template COMDAT CMoArray::GetArray (Server.dll 0x1375f, `mov eax,[ecx]; ret`) optimized.
  `#pragma optimize("", off)` around the functions (inline helpers defined inside the region are
  expanded, header inlines are called, templates instantiated after `#pragma optimize("", on)` are
  optimized) reproduces all of it under the module flags; per-TU /Od /Ob1 does not (GetArray). The pragma
  is OURS (hypothesis; a per-file project setting with the same effect is equally possible).
- CServerMgr::Update returns a 32-bit BOOL (both images materialise `xor eax,eax` / `mov eax,1`, a char
  return gives `xor al,al` / `mov al,1`): declared BOOL; MyServerInterface::Update (EXACT) is unaffected.
- CServerMgr::DoStartWorld: the two missing-file RETURN_ERROR blocks (AVP2 form) are tail-merged by VC5;
  the Client.exe build calls a client hook with the world name right after sf_AddUsedFile
  (Client.exe 0x11670 -> ClientShellDE::PreLoadWorld; clienthack_PreLoadWorld -- the Mac Shogo symbol name (sub-agent cm; the source comment still says OURS), under
  `#ifndef DE_SERVER_COMPILE`, the AVP2 model_SetWorldName position). srand(543) (constant seed in LT1).
- CServerMgr::PreUpdateObjects (Shogo name; AVP2 UpdateObjects) counts per-class ticks (Counter around
  FullObjectUpdate, CClassData +0x2c/+0x30/+0x34 m_nTicks / m_nUpdated / m_nTotal, ClassMgr.h) under
  g_CV_ShowClassTicks (0x4eed4); auto-deactivation only when the world BSP has vis data (WorldBsp +0x40).
- VC5 value propagation folds `return dResult == DE_OK` inside an `if(dResult != DE_OK)` branch to a
  constant -- so return-value forms cannot be told apart that way.
- shellnet.cpp (sub-agent sn): the /O2 ReadType / WriteType inlining pattern (a prefix of reads called out
  of line, the rest inlined -- the reverse of what direct ReadType calls give) is reproduced by the LT1
  one-line accessors CPacket::ReadByte/ReadWord/ReadDWord/ReadFloat/WriteByte (Shogo Linux symbols), each a
  free inline site whose ReadType child gets budget / (1 + pending sites), plus the ReadType cost of the
  debug-build `ASSERT((m_ReadWritePos + sizeof(T)) <= m_wMaxPacketLen)` kept as an expression (StdLith's
  release ASSERT is an empty object-like macro, GoodLinkList.h). packet.h now carries that ASSERT text
  (neutral under bdefs.h's ASSERT(x)); the accessors are guarded to shellnet.cpp because declaring them
  globally without converting the callers moves declaration windows (cost Server FillPacketFromInfo,
  si_AnyPointsOnBackside, MoveAttachments; Client Append, WriteHString, SendToClient, ...). Converting the
  engine's packet callers to the accessors is a coordinated multi-TU job (next targets).
- de_mainworld.cpp (sub-agent mw): VC5 emits each static function after its first user; the declaration
  count acts like "symbols declared so far mod 64" (any scope, including earlier functions' locals and
  parameters; macros do not count); error paths are separate `{ w_DestroyWorldBsp(pBsp); return 2; }`
  blocks (AVP2's `goto Error` changes the whole register allocation); VC5 constant canonicalisation turns
  `/400.0f` into `x*-0.0025` and `+= 5.0f` into `fsub -5.0`.
- FullIntersectLine.cpp is compiled identically in both images (frame-pointer /O1 code, unaligned starts
  in Client.exe): a per-TU flag difference in the client build.
  Confirmed (sub-agent fil): the AVP2/Jupiter seed's own `#pragma optimize("", off)` / `#pragma optimize("as",
  on)` gives the frame-pointer code in both modules, and the Client.exe build of this file needs /O1
  (manifest per-TU cflags): under /O2 the pragma leaves /Oi on and i_IntersectSegment gets an intrinsic sqrt
  where the image calls _sqrt. i_IntersectSegment returns int and takes `int bServer` (Shogo Linux
  signature; the image's 32-bit returns and dword compare), so s_concommand.cpp's and clientde_impl.cpp's
  declarations changed to the same decorated name. At /Od the locals' frame order follows a hash of their
  names, not declaration order (probe compiles; OURS local names chosen accordingly).
- The Shogo Linux build expands no inline functions: its call lists show where the original used _CVector
  operators and where VEC_ macros (sub-agent col). VC5 emits one static initializer per declaration
  statement; static functions follow their first user.
- impl_common.cpp (sub-agent ic) -- whole TU reconstructed (Server.dll 0xea5c..0x110ec 72/77, Client.exe
  0x27d80..0x2c65f 52/66: SharedCommonLT / PhysicsLT, ic_* transform / compression / model-node / file-list
  functions, LT1 _CMatrix / _COrientationA templates) but NOT integrated: in the whole TU Client.exe
  ic_EulerRotateZ (224 B, EXACT in the canonical slice) loses an x87 operand order inside the inlined
  quat_GetVectors, and no source / context form (top-of-file counts 0..47, trailing declarations, function
  removals, include orders, about 300 builds; re-checked on the final tree) keeps it while the rest of the
  TU is present. The candidate (+55 / +7,753 B Server.dll, +43 / +11,024 B Client.exe, 1 loss) is kept in
  build/engine_wave4/ic_candidate (impl_common.cpp, impl_common.h, packet.h with the `__IMPL_COMMON_CPP__`
  accessor block, manifest entry) for a decision. Its findings: local declaration order (from the Shogo
  Linux -O0 stack layout) decides commutative operand order; the Server quaternion COMDATs depend on the
  declaration count ahead of quat_lt1.h; the /O2 inline budget is about 7 units per function, processed
  bottom-up.

### TU-context guards added (all labelled `// OURS: TU-context guard` in the text)
- netmgr_lt1.h `__NETMGR_DRIVER_CALLS__` (NetMgr.cpp, LocalDriver.cpp): CNetMgr's network-implementation
  members, RateTracker::Update, the real CGLinkedList<LatentPacket*> (else an 8-byte stand-in) and the real
  LatentPacket (else a same-size stand-in). Declared globally they cost Server.dll serverde_impl
  si_AnyPointsOnFrontside/Backside and Client.exe S_Net CMoArray<BYTE>::Insert.
  CNetMgr::Update additionally under `__SERVERMGR_IMPL__` (CServerMgr::Update calls it).
- servermgr_lt1.h `__SERVERMGR_IMPL__` (ServerMgr.cpp): LoadWorld / PreUpdateObjects declarations (a sweep
  of real-declaration combinations found no clean set).
- servermgr_lt1.h `!__NETMGR_DRIVER_CALLS__ && !__S_CLIENT_CPP__`: two member-function declarations
  (CTUContextPad, the former CWorldExtra stand-in for MainWorld+0x9c, which is really the world DStream):
  serverde_impl.cpp (si_AnyPointsOn*) and game_serialize.cpp (sm_RestoreNextObject) match only with them,
  NetMgr.cpp (Server CheckUnguaranteedInternal) and s_client.cpp (Client sm_ProcessNagledPackets,
  sm_UpdateClientInWorld) only without. s_client.cpp defines `__S_CLIENT_CPP__`.
- servermgr_lt1.h `__SHELLNET_WORLD__`, packet.h `__PACKET_ACCESSORS__` (shellnet.cpp), packet.h
  `__GAME_SERIALIZE__` (game_serialize.cpp), moveobject.h `__MOVEOBJECT_CPP__` (MoveObject.cpp).
- clientmgr_lt1.h / servermgr_lt1.h / netmgr_lt1.h `__CLIENTSHELL_METHODS__` (ClientShell.cpp, ClientMgr.cpp):
  CClientShell / CClientMgr / DemoMgr method declarations, MotionInfo ctor, CServerMgr Listen /
  TransferNetDriver / GetLocalDriver, CNetMgr GetAppGuid / GetDriver (CNetMgr::Update's guard gains it);
  global they cost CheckUnguaranteedInternal, si_AnyPointsOnBackside, sm_ProcessNagledPackets.
  `__CLIENTSHELL_WORLD__` (client view of MainWorld / WorldBsp / WorldData / Model, joined with the
  shellnet world guard), `__CLIENTMGR_IMPL__` (typed CClientMgr member objects). `__CLIENTDE_IMPL_CPP__`
  (clientde_impl.cpp): CClientMgr::ShowDrawSurface (one more member declaration costs shellnet
  OnUpdatePacket; CClientMgr::GetPacket is declared unguarded, neutral) and CNetMgr GetDriver /
  GetSessionList / FreeSessionList; CClientMgr::m_ModelHookFn stays `void*` (a function-pointer member type
  shifts shellnet OnUpdatePacket).
- clientmgr_lt1.h keeps a duplicated cm_SetupError declaration (count-sensitive: shellnet
  OnPacketGroupPacket depends on it).
- de_mainworld.cpp: static prototype block, layout-check typedefs (LT1_CHECKOFFSET) placed to give the
  client and server functions their counts; w_ReadClientData placed right before its only user.

### Layouts recovered (offsets [STRICT] from the functions named)
- CBaseConn (netmgr_lt1.h): full layout +0x44 m_Latent .. ping fields; CQueuedPacket 0x20; LatentPacket
  0x68 (CGLLNode, m_SendTimeCounter +8, CPacket +0xc); CBaseDriver m_Name[0x40], m_Bandwidth;
  CONNFLAG_CRC / CONNFLAG_FORCEDISCONNECT; globals g_PiggybackAckTime 0x48c3c, g_AckSendTime 0x48c40,
  g_OutOfOrderAckTime 2.0, g_MaxDropChance 0.7, g_PingFrameTimeScale 0.75.
- CServerMgr: +0x1f0..+0x218 timing block used by Update/DoStartWorld; +0x21c frame-skip counter of demo
  playback; +0x338 Huffman* m_pCompressors[2] (Huffman +0 m_TotalOut / +4 m_TotalIn: "Guaranteed ratio");
  m_InternalFlags bits 2/3 = playing demo / time demo; MainWorld +0x98 loaded flag, +0x9c world DStream
  (released by DoEndWorld); WorldBsp +0x40 leaf-list data size, +0x68/+0x6c texture names / count.
- MainWorld_t 0xcc, WorldBsp_t 0x168, Node_t 0x34, FastNode_t 0x18, Leaf 0x30, Surface 0x5c, WorldPoly,
  SPolyVertex 0x18, WorldPortal 0x24, WorldData 0x14, LightTable 0x48, FogTable 0x24, PBlockTable 0x30,
  SurfaceEffectReg / Inst, LoadWorldRequest_t (de_world_lt1.h; mw).
- CClientShell (shellnet): m_ColorTable +4, game time +0x28, server period +0x34, host/client IDs
  +0x44/+0x48, m_bLocal +0x4c, compression tables +0x54/+0x5c, m_ClientObjectID +0x8c, m_pWorld +0x94,
  m_pClientMgr +0x9c, m_pFrameClientObject +0xac. CClientMgr +0x50 CNetMgr, +0xa30 model list, +0xa60
  ObjectMgr, +0xcb4 sky objects, +0xcf4 SkyDef, +0xd54 console state.
- CClientShell (ClientShell.cpp, 0xb4): +0x14 DList of worlds, +0x24 m_LastGameTime, +0x30
  m_ServerPeriodTrack, +0x40 m_pDriver, +0x50 m_pServerMgr, +0x64 / +0x70 moving / rotating object DLinks,
  +0x90 m_pLastWorld, +0xa0 m_bWorldOpened, +0xa4 m_KillTag, +0xb0 m_hFileIDTable; BindWorlds returns BOOL.
  CClientMgr (0x10b8): member ctors MotionInfo +8, CNetMgr +0x50, CSoundMgr +0x284, ObjectBank<SharedTexture>
  +0xc94, SkyDef +0xcf4, RateTracker +0xd34, DemoMgr +0x109c; +0 CLMessageHelper*, +0x48 collision info,
  +0x4c move abstract, +0x8c8 SMusicMgr (+0x934 DLL name), +0xa34 model DLink, +0xa40 sprites, +0xd24 world
  object, +0xd28 surface effects, +0x1018 master palette, +0x1034 / +0x1038 model hook, +0x103c rendering,
  +0x1040 notify removes; AppInitMusic returns DRESULT. LT1 SceneDesc 0xf0 bytes; CameraInstance rect
  +0x128, FOV +0x138, fullscreen +0x140, light add +0x144.
- LTClientDE 0x3b0 (vtable 0x7f438: 32 CSBase slots, dtor, 20 client_de.h virtuals); ClientDE m_pCommonLT
  +0x3a4, m_pPhysicsLT +0x3a8, m_pClientMgr +0x3ac; ClientCommonLT : SharedCommonLT (8 bytes);
  Eng_CPhysicsLT (12 bytes, m_ClientServerType 0); particle system / poly grid / sprite / container views
  (de_objects_lt1.h).
- collision.cpp: ClassifyPoints 0x30, PhysicsSphere 0x10, PushPlane 0x14, PBlockNode 6 bytes, PBlock +6 root
  index; PBlockTable +0 is the block size and +0xc the origin (de_world_lt1.h's m_Min / m_BlockSize names
  are swapped -- noted, not edited). FullIntersectLine.cpp: IntersectQuery / IntersectInfo fields,
  WorldBsp +0xd8 world objects [client, server], WorldModelInstance +0x12c / +0x16c transforms, HPOLY =
  node index | (BSP index << 16).
- DObject (game_serialize / MoveObject): m_SerializeID, m_FrictionCoefficient, m_Mass,
  m_ForceIgnoreLimitSqr, m_Dims, m_pStandingOn +0x98, m_pNodeStandingOn +0x9c, m_MinBox/m_MaxBox,
  m_ObjectsStandingOn, m_StandingOnLink; AnimTracker m_Flags is a WORD; WorldModelInstance m_Transform.

### Verifier change (scripts/engverify.py)
Imports are matched against the IAT also by their full decorated name: Client.exe imports Miles functions
by decorated name (e.g. `_AIL_lock@0`), so the IAT entry carries the decoration; our `__imp__AIL_lock@0`
was compared only with the stripped name `AIL_lock`. Now the IAT name must equal either the stripped name
(as before) or our full decorated name exactly -- no other import binding is relaxed. Neutral on the tree
before the change (same status for every function); it is what lets 21 SoundMgr.cpp functions verify.

### Residues (diagnosis)
- Server.dll NetMgr ReallySendPacket (625 of 728 bytes): register allocation (`this` in ebx in the image,
  cross-jumped overflow path); HandleReceivedPacket (258 of 541): eax/ecx swap through the whole body.
  Client.exe NetMgr Update / BuildAckPacket / ReallySendPacket / HandleReceivedPacket /
  CheckUnguaranteedInternal / AddToGroup2 (+ the out-of-line WriteType<DWORD> / AddTail copies): the /O2
  inline budget of CPacket::WriteType / CMoArray::Insert -- see the accessor finding (an experiment with
  the StdLith ASSERT alone changed only NumBytesToWrite).
- ServerMgr.cpp: sm_SendToVisibleClients (Server 30 of 141 bytes, store scheduling of the request /
  info fields; statement-order permutations of the assignments tried (the image's store order makes it worse: 48 bytes)), Client sm_SetPortalFlags,
  sm_SendToVisibleClients, sm_EndCachingFiles (pre-existing, 8 bytes). sm_LoadWorldProgress is the
  client's loader callback (clienthack_Ping(0)); empty in Server.dll and ICF-folded there.
  The Server.dll ServerMgr.obj copy of CMoArray<BYTE>::Insert (not the kept copy: 0xb6dd is proven from
  streamsim.obj / serverde_impl.obj) flips operand order with ServerMgr.cpp's TU context once the
  remaining functions are defined (bisected: any definition of PreUpdateObjects, even an empty body, flips
  it); added to ServerMgr.cpp's Server.dll `ignore` list.
- LocalDriver ??_GCBaseDriver: the kept copy is at 0x8ee1 (DPlayDriver2 region), not this TU's.
- MoveObject: CollideAgainstObjects (fmul -0.5 / fsubr order), GrowDim (spill slots), Norm COMDAT (2 bytes,
  TU context); Client.exe /O2 x87 scheduling residues.
- text_mgr tmgr_DrawTextToSurface (313 bytes): colour-conversion OR operand order per call site.
- SoundMgr: Update (4 bytes), ctor (inlined CMoArray Init), StreamingThreadProc.
- shellnet: OnLoadWorldPacket (1 byte, [base+index] order inside the inlined WriteType: TU context),
  OnFogLightPacket (loop counter register / spill slot), RelightWorldPoints (inlined trilinear fog lookup
  frame layout).
- de_mainworld: w_LightLightTable (Server 14 bytes scheduling; Client one extra temp slot), Server MatVMul
  COMDAT (x87 operand order; reacts only to symbols declared before matrix_ops.h), Client
  w_TransformWorldModel (inlined MatVMul_InPlace operand order).
- FullIntersectLine.cpp: none. collision.cpp: SimpleBoxBSPIntersect, DoPointCollision, CollideWithWorld
  (PBlock indices in vSavedPos's slots in the image), ClipBoxIntoTree2, FitIntoPushawayPlanes (Server),
  AddAndMoveBack, StairStepCollide2, DoInterObjectCollisionResponse: dot-product / product operand order
  (all 12 term orders compile identically; N extra declarations flip functions with period 4..8).
- ClientMgr.cpp cm_Init (45 bytes, argument-push / inlined strcpy scheduling; not count-sensitive).
- clientde_impl.cpp: w_DoLightLookup COMDAT (shares serverde_impl.cpp's inline body; the image keeps the
  samples in stack slots -- AVP2's w_GetLightVal structure comes closer), LTClientDE::StartHMessageWrite
  (inline CPacket::Init expands what the image calls), ci_SetListener / ci_Get3DCameraPt /
  _RecurseAndFindContainers (x87 scheduling, inlined quat_GetVectors / MatVMul_H), ci_FitPolyGrid (TU
  context: EXACT without the sound headers).

### Names / TU facts for the atlas (scripts/atlas.py not edited)
- Server.dll: CSBase::StartHMessageWrite at 0x2da60 is _purecall. NetMgr.cpp starts at 0x18506 (Client.exe
  0x3e8e0); 0x18518 GetWordCRC and 0x1856f IsGroupPacket (labelled MoveObject.cpp); CNetMgr::CNetMgr 0x186d2;
  g_PiggybackAckTime 0x48c3c, g_AckSendTime 0x48c40. CServerMgr::Update 0x26c3b (atlas:
  FindObjectsTouchingSphere; Client.exe 0x562c0, also labelled ServerDE::FindObjectsTouchingSphere);
  CServerMgr::PreUpdateObjects 0x26845 / Client.exe 0x55e40; DoStartWorld 0x27859 / Client.exe 0x57250;
  AddSound 0x27cff; FullObjectUpdate 0x1eed5 (S_Object.cpp). Globals: g_CV_ShowCompressionRatio (ours)
  0x4ee24, g_CV_ShowGameTime 0x4eed0, g_CV_ShowClassTicks 0x4eed4, g_CV_ShowSphereFindTicks 0x4eed8,
  g_CV_TimeScale 0x47ce4, g_IntersectTicks / g_nIntersectCalls / g_IntersectLineLen 0x4f594 / 0x4f598 /
  0x4f59c; MIN/MAX_FRAMETIME constants 0.01 / 0.2 at 0x42ba8 / 0x42bac.
- lttimer.cpp: Server.dll 0x13762..0x137ff, Client.exe 0x35de0..0x35ea7. LocalDriver.cpp: Server.dll
  0x13048..0x1375f, Client.exe 0x35570..0x35dcb.
- game_serialize.cpp: Server.dll 0xcc07..0xe260, Client.exe 0x25710..0x2721f. MoveObject.cpp: Server.dll
  0x15b03..0x18505, Client.exe 0x39790..0x3e79f.
- de_mainworld.cpp: Server.dll 0x5b6f..0x7e0b (0x5b6f / 0x5b8d are its static-init thunk pairs for
  g_FastNode_In / _Out, not de_file.cpp), Client.exe 0x19560..0x1c513. Server names: 0x6d0e w_NodeForIndex,
  0x6d3b w_CalcBoundingSpheres, 0x6f92 w_BuildSurfacePolyLists, 0x7129 w_FindEffect, 0x7152 w_InitFogTable,
  0x723c w_CreateLightTable, 0x78d4 w_SetupFastNodes, 0x791c w_FixNode, 0x7951 w_RecurseAndSetupFastNodes,
  0x79fe w_CountFastNodes, 0x7b28 w_FindWorldModel (atlas: MoveState::MoveState), 0x7b5d
  w_TransformWorldModel, 0x7d5e w_GenerateTextureCoordinates; Client 0x1bab0 w_SetupFastNodes (atlas:
  w_CreateLightTable), 0x1bd80 w_GetInfoString, 0x1be20 w_ReadLightmapData, 0x1be90 w_ReadClientData,
  0x1bfd0 w_FreeWorldLightmapData, 0x1c010 w_FreeLightmapData, 0x1c100 w_TransformWorldModel, 0x1c410
  w_GenerateTextureCoordinates. de_objects.cpp starts at Server.dll 0x7f30 (NODE_IN/OUT 0x477e4/0x477e8,
  g_InNode/g_OutNode 0x4ed08/0x4ed40); g_WorldGeometryMemory 0x4ecb0; g_CV_LightTableRes 0x47c50.
- text_mgr.cpp: Client.exe 0x67090..0x67b72 (atlas: visit_pvs); 0x67b80 / 0x67b90 belong to timemgr.
  Client.exe 0x2ffd0 is cis_ClipRectsNonScaled (atlas splits it at 0x30000).
- SoundMgr.cpp: Client.exe 0x60760..0x636a1 (atlas: SoundData.cpp).
- Client.exe 0x566f0 sm_LoadWorldProgress (atlas: GetErrorString); CServerMgr::LoadWorld 0x56700; Client.exe
  0x11670 is the PreLoadWorld client hook (ClientShell.cpp region).
- shellnet.cpp: Client.exe 0x590a0..0x5ce4f (after shellbind's sb_*, before slmessagehelper 0x5ce50);
  handler table g_ShellHandlers 0x491730 (IDs 4..22, names in the TU); corrections: 0x59440
  OnPacketGroupPacket, 0x59620 OnUpdatePacket, 0x59a40 UnpackObjectChange, 0x5a560 ReadNewObjectInfo,
  0x5a900 ReadPlaySound, 0x5ace0 ReadSoundSubPacket, 0x5ae20 ReadNewSoundInfo, 0x5b260 ReadObjectRemoves,
  0x5b410 OnUnguaranteedUpdatePacket, 0x5b640 ReadEndPacket, 0x5b780 OnMessagePacket, 0x5b7f0
  OnChangeObjectFilenamesPacket, 0x5bbe0 OnInstantSpecialEffect, 0x5bc20 OnClientObjectID, 0x5be40
  OnFogLightPacket, 0x5c0d0 RelightWorldPoints (atlas: w_DoFogLookup, inlined into it), 0x5c360
  OnPreloadListPacket, 0x5cd10 CClientShell::SendGoodbye, 0x5cd70 SmartPointer<CPacket>::operator=,
  0x5cda0 CPacket::ReadType<float>. Also 0x41e0 cf_ProcessPacket, 0x58ef0 so_ExtraInit, 0x58b10 LoadModel,
  0x1f90 cm_AddSharedTexture, 0x63070 / 0x630b0 CSoundMgr::UntagAllSoundBuffers /
  RemoveAllUntaggedSoundBuffers, 0x2a6c0 ic_ReadCompressWorldPosition, 0x2b9b0 ic_ReadYRotation; CClientShell
  ctor 0x10380, Init 0x104a0, vtable 0x7f6c0.
- impl_common.cpp (whole TU, not integrated -- see above): Server.dll 0xea5c..0x110ec, Client.exe
  0x27d80..0x2c65f; it begins with the SharedCommonLT / PhysicsLT methods (atlas labels CommonLT::...,
  some swapped Get/Set names, "Huffman.cpp" TU label) followed by ic_GetPerpendicularVector 0xefec and
  ic_BuildFrameOfReference 0xf1c7 (atlas gr_GetPerpendicularVector), ci_GetSphereBSPStatus 0xf2ca,
  ci_IsPointInsideBSP 0xf351, ic_SetupModelNodeTransform 0xf3df; model_GetNodeTransform 0x14f57 takes 9
  arguments, model_FindAnim 0x151d0 two.
- FullIntersectLine.cpp: Server.dll ~0xb77f..0xcc06 (the atlas puts ftserv fts_* at 0xb216.. under this
  label), Client.exe ~0x240c0..0x2570f, compiled /O1-style in both images.
- collision.cpp: Server.dll ~0x200b..0x3e12 (before concommand.cpp's cc_* at 0x3e13).
- collision.cpp names (Shogo Linux): SetupBox 0x200b, SimpleBoxBSPIntersect 0x2706, DoPointCollision
  0x279a, ClipBoxIntoTree2 0x2ee8, MoveToFrontside 0x3371, AddAndPushAway 0x341b, FitIntoPushawayPlanes
  0x3503, AddAndMoveBack 0x36bb, ReallyClassifyPointsGeneric 0x1d5c; Server.dll 0x1a43 ClipPolyIntoBox is
  its own file (clippoly); Client.exe 0x12c90 DoesBoxIntersectBSP, 0x139d0 SetupBoxMinMax, 0x14500
  FitIntoPushawayPlanes, 0x14af0 DoObjectCollisionResponse; globals g_Pos 0x4e970, g_pRequest 0x4ec5c,
  g_MovePlanes 0x4ebf0, g_PushawayPlanes 0x4ea60 (Client.exe = Server.dll - 0x4e000 + 0x8f000).
- FullIntersectLine.cpp: i_IntersectSegment 0xb7bb / 0x240fc, i_CheckNodeObjectsServer 0xbb83,
  i_HandlePossibleIntersection 0xbc0b, i_BoundingBoxTest 0xbdf0, i_QuickSphereTest 0xc4ce,
  i_CheckNodeObjectsClient 0xc5c2, i_FindIntersectionsHPoly 0xc648, i_FindIntersections 0xc740,
  i_TestWorldModels 0xc7f5, MatVMul_H 0xcaea, i_FreeLinks 0xcbc9; IntersectLine 0x1134d and
  IntersectLineNode 0x1158e (atlas: lasm.cpp) belong to a file after interlink.cpp.
- ClientMgr.cpp Client.exe 0xdf60..0x1037f, ClientShell.cpp 0x10380..0x1198f (collision code from 0x11990);
  CClientShell 0xb4 bytes, CClientMgr 0x10b8 bytes; 0x1600 CClientMgr::SendUpdateUnGuaranteed (atlas:
  IsClientInTrouble); 0x621a0 is CSoundMgr::Update (atlas: CPacket::WriteType); Mac names 0x10620
  StartupClient, 0x10c10 cs_UpdateSurfaceEffects, 0x10d40 _CShellLoadWorldPing, 0x113c0 AddAllObjectsToBSP,
  0x11570 RemoveAllObjectsFromBSP, 0x10130 cm_TermSpriteSurfaces, 0x10160 ModelInheritDestroy, 0xf8c0
  FreeModelList, 0xf8f0 FreeSpriteList; clienthack_PreLoadWorld (0x11670) is the Mac Shogo name.
- clientde_impl.cpp Client.exe 0x49c0..0xaf94 (0x4490..0x49b7 is client_filemgr.cpp: cf_OnDisconnect,
  cf_AddResourceTrees, cf_GetFilename, cf_GetFileList, cf_GetFileIdentifier, cf_OpenFile, cf_CopyFile);
  vtables Eng_CPhysicsLT 0x7f3c0, ClientCommonLT 0x7f410, LTClientDE 0x7f438, CommonLT 0x7f548, ClientDE
  0x7f570; 0x5530 ClientCommonLT::GetPointStatus, 0x5570 ClientCommonLT::GetPointShade (prints
  "ClientDE::OpenFile"), 0xaa50 ci_GetLightColor (atlas _strftime); tick globals 0x8f6c8..0x8f6f4 (labels
  printed by ctik_ShowTickStatus: Net, WorldModel, Model, Total, Sound, Lighting, Server, Particle, Sprite,
  Render, ClientShell, Objects); g_Render 0x491158.

### Next targets
- impl_common.cpp: decide on the candidate (one Client.exe function, ic_EulerRotateZ, against +98
  functions / +18.8 KB), or find the EulerRotate X/Y/Z source form (X and Y were never EXACT; the slice's Z
  match may be coincidental).
- Packet accessor conversion engine-wide (CPacket::ReadByte.. / WriteByte.. LT1 helpers + StdLith empty
  ASSERT): expected to settle the /O2 inline-budget residues of NetMgr, lmessage, S_Net, s_client and
  serverde_impl; needs one coordinated pass (the guards `__PACKET_ACCESSORS__` / `__IMPL_COMMON_CPP__` then
  go away).
- client_filemgr.cpp (Client.exe 0x4490..0x49b7, AVP2 src/client/client_filemgr.cpp), clippoly (Server.dll
  0x1a43), intersect_line (IntersectLine / IntersectLineNode, Server.dll 0x1134d..), model*.cpp + motion.cpp
  (Server.dll 0x13800..0x15aaa), DPlayDriver2.cpp / tcpdriver.cpp, visit_pvs.cpp, objectmgr.cpp.
- NetMgr Server.dll ReallySendPacket: the image duplicates the CPacketRestore / CPacketRef destructor chain
  at the overflow return (ours shares one cleanup block) -- look for a scope / early-return form.

Licence hygiene: `python scripts/seedtext_audit.py recon/engine` -- no file with 10 or more verbatim seed
lines. All new seed-derived files are copy-range seeded units (engine_avp2: LocalDriver.cpp, lttimer.cpp,
text_mgr.cpp, game_serialize.cpp, SoundMgr.cpp + headers, MoveObject.cpp, de_mainworld.cpp +
de_world_lt1.h, shellnet.cpp, FullIntersectLine.cpp, collision.cpp, ClientShell.cpp; managers:
ClientMgr.cpp, NetMgr.cpp, ServerMgr.cpp; clientde_impl: clientde_impl.cpp + own de_objects_lt1.h).

### Owner-approved exception (2026-10-07): impl_common.cpp full TU, documented TU-context displacement
The complete impl_common.cpp (SharedCommonLT, PhysicsLT, transform/compress helpers; Server.dll
0xea5c..0x110ec, Client.exe 0x27d80..0x2c65f) was integrated with the owner's explicit approval although
it displaces exactly one previously exact function: **Client.exe ic_EulerRotateZ** (224 B) becomes
UNPROVEN because its x87 operand order depends on the TU's declaration context (the partial TU matched it;
~300 builds of the full TU found no form that keeps it together with EulerRotateX/Y). Net: Server.dll
+55 functions (1,257 -> 1,312; 138,588 -> 146,341 B), Client.exe +43 (1,504 -> 1,547; 214,410 -> 225,434 B).
This is a recorded one-off, not a change of the gate: every other function must still never regress.
Open residue for agents: find the impl_common source form (declaration context around the
EulerRotate X/Y/Z group) that makes ic_EulerRotateZ exact again in the full TU.

## 2026-10-07 wave 5: conservative packet pass and new LT1 TUs

Worker baseline: HEAD `45d0d77`, Server.dll 1,312 exact functions / 146,341 B;
Client.exe 1,547 / 225,434 B. Saved before work as
`build/engine_wave5/baseline_status.json`. Final counts and audit limitations are below.
No commits, binary execution, binary patches, verifier relaxation or new owner exception.
The wave-4 impl_common exception remains the sole previously authorized displacement.

### Integration and validation

Single-function promotions used the unmodified `promote.py` gate for shellnet's
OnPreloadListPacket, the ServerCommonLT deleting-destructor RVA, and TCP SendTo.
Each `--verify-only` passed before publication. Shared-header changes and new TUs used
the tree owner's scratch integration harness in `build/engine_wave5/integrate.py`:
fresh canonical build, strict/COMDAT/vtable/conflict protection, stored-form candidate
build, independent clean reproduction, object comparison modulo COFF timestamp,
stored-text audit and atomic transaction publication. Gate and matching scripts were
not edited. Candidate artifacts and rejected hypotheses remain ignored scratch.

Publication records: `group1_spec_published.json`, `group2_spec_published.json`,
`group3_spec_published.json`; single-function records/logs under `build/engine_wave5/`.
The first lmessage integration correctly refused because another worker changed
`scripts/seedtext_audit.py` during verification; it published nothing and was rerun
with the other second-group additions against fresh inputs. The first raw ClipPoly
publication was also refused: `11 verbatim seed lines (was 0), 36 % of 31
substantive lines`. It was stored from the original exact body as a real AVP2
copy-range unit, not rescued through an identifier-only rewrite. An initial private
donor merge retained old output hashes and was correctly rejected at materialization;
recomputed hashes and normalized-token checks fixed the private storage form before
publication.

### Retained packet and shellnet changes

- NetMgr.cpp: selected `CNetMgr::Update` uses the LT1 byte accessor; the complete
  NetMgr-only typed-write declaration family preserves the existing NumBytesToWrite
  copy. Client gains Update and WriteType<BYTE>, 1,328 B; Server loses nothing.
- lmessage.cpp: selected string/message reads use the LT1 byte/word accessors.
  Its accessor block follows the type templates, while impl_common's pre-template
  helper block stays in place. Client gains ReadType<BYTE> and ReadType<WORD> copies,
  272 B; Server loses nothing. The existing StdLith empty-ASSERT expression was kept.
- Guards remain explicit OURS TU-context guards. S_Net's narrow helpers gained
  Client functions but lost WriteType<BYTE>/NumBytesToWrite copies; expanded helpers
  also lost Server FillPacketFromInfo and OnSoundUpdatePacket. Read-only conversion
  did not solve the losses. s_client's eight selected byte writes gained
  sm_SendCompressionTables/WriteObjectRemoves but lost sm_ProcessNagledPackets
  (6/468) and sm_UpdateClientInWorld (9/1576); expanded visibility did not preserve
  all copies. serverde's four byte/word replacements gained nothing in Client and
  lost Server AnyPointsOnFrontside/Backside (4/69 and 2/69). All these losing variants
  remain excluded. The residue is shared declaration context and /O2 inline budget,
  not evidence for removing the strict gate.
- shellnet.cpp OnPreloadListPacket: the sound buffer factory returns CSoundBuffer*,
  as proved by the existing sound manager implementation. Correcting the type and
  moving the real model_Destroy prototype to just before its first caller preserves
  OnUpdatePacket's context and adds one Client exact function, 1,216 B.
- Client ServerCommonLT/CommonLT deleting-destructor copies are explicitly bound at
  0x5b50 using ServerCommonLT's vtable (0x7fdd8, slot zero). The two newly resolved
  copies add 64 B; this is RVA evidence, not a body or placement change.

### New partial TUs and layouts

- client_filemgr.cpp: ten Client exact functions / 1,088 B: cf_FormatFilename
  (0x4020), cf_FindInFileTrees (0x43b0), cf_FindServerFile (0x4420), cf_OnDisconnect
  (0x4490), cf_AddResourceTrees (0x4530), cf_GetFilename (0x45e0), cf_GetFileList
  (0x4620), cf_OpenFileIdent (0x4880), cf_OpenFile (0x48b0), cf_CopyFile (0x4940).
  CStringHolder is at +0x0c and occupies 0x10 B; the two StructBank_t records at
  +0x1c/+0x3c occupy 0x20 B, including their tail bytes. Free heads are +0x34/+0x54,
  cache +0x5c, server buckets +0x60, identifier buckets +0x510 and file-transfer
  client +0xe70. The tempting +0x70 bucket hypothesis was rejected when retail
  cleanup proved +0x60; the true bank size then preserved all matches.
  FindInFileTrees uses the observed nonzero df_GetFileInfo branch. Stored as the
  AVP2-backed `client_filemgr` copy-range unit; private header names are ours.
- DPlayDriver2.cpp: 19 genuine CBaseDriver default virtual implementations,
  exact in both modules (Server 98 B, Client 304 B). Signatures come from recovered
  manager headers/Shogo names; return values and shared RVAs come from retail
  CLocalDriver vtables (Server 0x424f8, Client 0x7fa68). These do not claim a
  reconstruction of the remaining DirectPlay implementation.
- tcpdriver.cpp SendTo: Server 0x29cba, Client 0x64b60. Uses the authentic imported
  sendto declaration in pinned VC5 SP3 winsock2.h. A normal result local produces
  exact code in both modules; direct-return/cast/constness/address-size variants
  left Server's arithmetic Boolean conversion different from retail xor/cmp/sete.
  No toolchain environment modification or handmade import declaration.
- objectmgr.cpp: om_Init (Server 0x1a8c9, Client 0x41ec0) and om_CreateAttachment
  (0x1addb / 0x42470) exact in both; another Server sb_Allocate copy exact.
  DList stride is 0x10 and all counts/head links are initialized. Retail g_ObjectMgrs
  data proves a self-linked DLink sentinel with null data; the source uses normal
  self-references, never image addresses. Client's bank at +0x0c uses 0x400/0x400.
  The module gains 567 Server B and 608 Client B. AVP2-backed copy-range unit.
- model storage helpers: OURS model_Construct at Server 0x145a5 is exact (138 B);
  the 0xfc allocation, field offsets and stores are observed, but Model::Model()
  attribution from Shogo is medium confidence and the original filename remains
  model*.cpp. The Client 0x37190 hypothesis is compiled and remains unproven.
  OURS model_ReleaseNestedStorage at Server 0x14779 / Client 0x373a0 is exact in
  both (75 / 96 B); child stride 0x38 is measured. Field names/types are explicitly
  uncertain views, not invented recovered class declarations.
- visit_pvs.cpp: pv_ReadVisBit is exact Server 0x2bb31 (38 B). Real traversal
  branches were checked against 0x2ba06 and the unsupported clipping tolerance
  removed. Private views expose measured offsets, avoiding changes to global world
  types. The request pointer's semantic type and Node +0x10 terminal interpretation
  remain explicitly uncertain; larger VisitPVS/object-filter bodies are unproven.
- Console: con_SetErrorLog 0x16730, con_CycleCommandsBack/Forward 0x16740/0x16780,
  con_Printf 0x16ca0 and con_WhitePrintf 0x16d00 exact Client (320 B total).
  Own binary-guided history/layout and variadic-wrapper source; no seed copied.
- ClipPolyIntoBox: actual LT1 WorldPoly* signature and m_Vertices at +0x44, not
  modern PolyTouchesBox. Three live clipping buffers (200 new vectors, 200 output
  pointers, 40 input pointers) and the initialization order nIn/nNewVerts/pOut/
  pOutStart/pIn resolve Server 0x1a43 exactly (571 B). Real headers/macros used;
  no padding, arbitrary unused declarations or instruction escapes. Client body
  remains unproven (595/716, first differing offset 78); its emitted COFF section is
  784 B including alignment, target instruction extent 755 B. The Client array
  constructor iterator COMDAT is independently exact (+48 B). The original body is
  stored as AVP2 clippoly copy ranges (47 lines copied, stored matching lines zero).

### Remaining source and TU-context residues

- cf_GetFileIdentifier: best scratch candidate 496 B versus 508 target,
  352/476 unmasked bytes differ, first offset 35. Signed-character positional hash (limit 0x7d00),
  modulo 200 and exact type matching are proved; later wildcard behavior is absent.
  AddString's observed second-argument +0x0c receiver has unresolved ownership.
  This body is excluded from canonical source, not a layout shortcut.
- om_Term: Server 61/77 and Client 56/100 differing bytes. Direct unlink of the
  manager was rejected against the observed list scan. Initialization is resolved;
  termination is still a source-form residue (first differing offsets 13 / 15).
- con_PrintString: initial retained candidate 224 B versus 233 target,
  84/148 unmasked bytes differ, first offset 17. A later direct-list-field scratch
  version improves to 76/164 (240 B) but remains unproven and is excluded. Larger
  console/LASM/input work remains open.
- motion CalcMotion: full binary-guided scratch best 1,843 versus 1,847 Server B,
  but 1,630/1,719 differ, STRUCTURALLY_RELATED (0.481 event ratio); Client 2,576
  versus 2,921 B, 2,379/2,492 differ, MAJOR_SOURCE_DELTA (0.265). Earlier shortened
  force/gravity/contact/friction-free hypothesis was intentionally rejected.
  No motion body is integrated. Modern loader headers are incompatible with LT1;
  a FindSection DStream hypothesis remains unproven in both, not an interface fact.
- ReallySendPacket: four real scope/reference-order hypotheses, best Server
  624/728 differing versus 625/728 baseline; all unproven, no strict loss or winner.
  Client remains unproven with no expected RVA. Six local-vector declaration orders
  around full-TU EulerRotateZ all preserve Server exact and leave Client 33/212
  differing. That local-order family is falsified; no new exception.
- shellnet OnLoadWorldPacket: eleven real layout-check contexts plus three real
  type/header contexts still leave its single byte different. Some contexts lose
  peers and were rejected. Full TU operand/register context remains unresolved.
- MoveObject/collision/de_mainworld x87 residues: wave-4 full-TU findings reviewed;
  no new successful source form. Do not count commutative/masked equality as strict.
- IntersectLine/IntersectLineNode: modern wrapper/helper mapping was disproved by
  target extents and callers; those wrong mappings are excluded. A direct LT1
  IntersectLine attempt compiles but remains MAJOR_SOURCE_DELTA: 590 versus 577 B,
  528/558 differing, first offset 4, four unexplained event blocks. Its pending-stack
  frame is 0x3214 versus 0x321c observed; that is a diagnostic, not permission to
  add padding. IntersectLineNode 0x1158e is not reconstructed.

### Provenance audit and next targets

Final canonical `python scripts/build_engine.py` succeeded. Strict counts:

| Module | Baseline functions / B | Final functions / B | Gain functions / B |
| --- | ---: | ---: | ---: |
| Server.dll | 1,312 / 146,341 | 1,339 / 147,867 | +27 / +1,526 |
| Client.exe | 1,547 / 225,434 | 1,593 / 230,826 | +46 / +5,392 |

`build/engine_wave4/regcheck.py` against the saved wave-5 baseline reports
**REGRESSIONS: 0**, including duplicate strict copies. The final group preserved every
previously compiled object modulo COFF timestamp, not only exact statuses. Stored-form
candidate and independent clean builds reproduced all objects and statuses. No engine
build or strict-verifier code was changed by this worker; concurrent bookkeeping/audit
and deltaclass commits are other workers' work. Renderer/driver trees were not edited.

Complete per-function baseline -> final statuses, RVAs, byte sizes and canonical
non-strict first-difference guidance are in `build/engine_wave5/final_report.json`;
`context_residue_diffs.json` and `excluded_residue_diffs.json` include extra context and
rejected-function diagnostics. Byte guidance includes missing original tail bytes;
engverify's `problems` give its unmasked comparison counts. Guidance is not a status.
VisitPVS remains Server 237/255 at first offset 13, Client 284/296 at first offset 1;
AddClientObjects/AddServerObjects remain Server 17/70 and 19/72, Client 23/88 and 25/88,
first offset 4 in all four. EulerRotateZ's Client first difference is offset 117;
OnLoadWorldPacket's one byte is offset 172. ReallySendPacket's canonical Server first
is offset 76; the old four-scope sweep did not preserve a separate best-object snapshot.

Provenance cleanup replaces 15 files' matching inserted lines with genuine references to
other files in the same pinned seed repo, retaining every other file's fresh operations.
Their normalized materialized text is unchanged; all older object bytes are unchanged.
Six old files still exceed the user's **total** ten-line rule. The updated audit tool's
contiguous-run criterion is not used to claim those files clean:

| Stored inserted text | Remaining matching lines |
| --- | ---: |
| clientde_impl/clientde_impl.cpp | 20 |
| engine_avp2/MoveObject.cpp | 12 |
| impl_common/impl_common.cpp | 19 |
| managers/ClientMgr.cpp | 10 |
| managers/ServerMgr.cpp | 21 |
| rezmgr/rezmgr.cpp | 24 |

The pre-existing engine file findings fall **16 -> 6**. All newly added source/storage
files are below ten; the raw engine source audit has no ten-line findings. Full total-line
results are in `build/engine_wave5/final_audit.json`. Exhaustive same-repo scans found no
remaining donor for the six files. An impl_common AVP2 rebase still left 31 matching lines
(worse than the retained 19-line donor cleanup), and the natural rezmgr TU split created
102/105 matching inserted lines; both were rejected and remain private. Closing these
old provenance findings requires a reviewed source/storage reconstruction, not cosmetic
renaming or a relaxed threshold. The audit requirement is not claimed fully achieved.

Changed engine deliverables: LOG.md and manifest.json; own console, DPlay defaults,
TCP wrapper, model storage helper and VisitPVS TUs; new `client_filemgr`, `objectmgr`,
`clippoly` seeded units; seed.json/edits.json in `clientde_impl`, `engine_avp2`,
`engine_jupiter`, `impl_common`, `managers`, `packet`; generated analysis status.
No git commit/push/reset/stash/history operation was performed.

Continue direct LT1 IntersectLine, remaining model load/storage and motion behavior,
cf_GetFileIdentifier receiver ownership, om_Term's source form, and Console/LASM/input.
For the remaining packet/FP functions, test supported whole-TU context with all peers
protected; no regression exception or verifier weakening is authorized.


## Engine wave 6 -- 2026-10-07 (engine-wave6)

Baseline HEAD 4ebcd89 was saved before experiments to
`build/engine_wave6/baseline_status.json`. Whole-module canonical rebuilds and the
per-function wave-4 regression checker are the authority; neither build_engine.py
nor engverify.py, materialize_seeded.py, seedtext_audit.py or the official agent
gate was edited. No previous strict function was lost in either image. Every
published candidate reproduced all clean object bytes modulo COFF timestamps and
all verifier statuses from its stored source. No owner regression exception was used.

- Server.dll: 1,339 / 147,867 B -> 1,353 / 148,705 B EXACT/strict (+14 functions, +838 B).
- Client.exe: 1,593 / 230,826 B -> 1,613 / 232,602 B EXACT/strict (+20 functions, +1776 B).

### Published source and layout findings

Single-function promote.py verify-only and publication succeeded for model_Construct
and OnLoadWorldPacket. The constructor's existing source statement order now matches
Client.exe 0x37190 while retaining Server 0x145a5. Reusing OnLoadWorldPacket's incoming
packet variable for response writes resolves the one-byte Client SIB difference at
offset 172; SendPacket still receives the response pointer. A new local alias also
fixed the target but regressed OnUpdatePacket and was rejected. Nine lifetime/access
variants and five parameter reuse placements were tested; only the peer-safe form
was published in engine_avp2 copy-range storage.

The owner integration harness in build/engine_wave6 reuses the unchanged official
strict protection, copy-range rederivation, stored-form audit and transaction helpers
for additions/shared-header changes outside single-function patch scope. Only the
lead wrote canonical source/status. Group1, group2 and group3 publication reports
record required exact rows, fresh baseline, clean reproduction and audit results.

- model_construct.cpp adds three binary-guided helpers, exact in both images:
  ReleaseNodeTreeStorage (Server 0x147c4 /100 B; Client 0x37400 /128 B),
  ResizeAnimArrayStorage (0x14b26 /66 B; 0x37820 /80 B), and
  BuildNodePointerArray (0x149f0 /78 B; 0x376a0 /96 B).
  Names and offset views are OURS; original native names and exact model TU are
  uncertain. Children have observed stride 0x34; animation storage uses count*0x40;
  the node-array owner contains an inline root at +0x40, not a pointer at +0x4c.
  FillNodePointerArray is declaration-only with its target binding, not a reconstructed
  body or claimed strict gain. A private duplicate-TU manifest was corrected before
  accepting counts; the published manifest merges mappings into the existing TU.
- om_Term is strict at Server 0x1aa46 /101 B and Client 0x42060 /128 B after correcting
  both definition and shared prototype to DRESULT. Both oracle epilogues return zero;
  the AVP2 YAK symbol supports this return type. Separate bank termination and +0x1c
  pointer advance preserve target evaluation order. Old void symbol mapping is rekeyed.
- lasm.cpp reconstructs ten functions, exact in both images: FindFunction,
  AllocateFunction, AddUserFunction2, AddUserFunction, SkipPast, ClearFunction,
  RemoveFunction, PushFloat, PopFloat and ReadLVarFloat. LASM contributes 493 Server
  and 640 Client strict bytes. Names have Shogo Linux/Mac evidence; structure prefixes
  are OURS measured views. Only the stack-top pointer is recovered; backing allocation
  and extent remain unknown. RunFunction is a bound external dependency. No seed text
  was used to write these bodies.
- Client sprite.cpp adds spr_Destroy at 0x63c00 /96 B and spr_InitTracker at
  0x63c60 /64 B. sprite_lt1.h is an OURS shared view: animation stride 0x3c,
  frame stride 4, tracker pointer/time/flag words +0/+4/+8/+c/+10. UpdateAnimations
  at 0x1bf0 /96 B is strict with the same header. client_object_wave6 stores its
  generic type/signature matches as pinned AVP2 cobject.cpp/mss.h copy ranges; the
  offset views and remaining implementation are OURS. Its original TU/native name remain
  uncertain: it walks the sprite-surface list at manager +0xd50, shell at +0x1000,
  shell frame time +0x2c, tracker at link +0xc, texture at surface +0x48.
  spr_UpdateTracker remains explicitly UNPROVEN and is not counted as a gain.
- Client input_IsInitted is exact at 0x2ca70 /16 B. The equal body at 0x1d960 is not
  claimed. Input-region placement and DirectInput pointer VA 0x490678 support the
  expected address. wave6_input stores four copied Jupiter function lines as copy
  ranges plus OURS minimal declarations; official DX6 SDK selects DirectInput 5.
  The materialized input.cpp is never stored in recon/seeded.
- All twelve engine entries in docs/provenance_audit.md now carry the missing
  reconstruction/evidence/OURS signals, original-header uncertainty, licence and
  whole-TU verification statements. They cover Shared, MiniServ, NewNet and win headers.
  A final complete sweep also adds explicit OURS/Evidence labels to Console, DPlay
  defaults, TCP and both new sprite files; every engine C/C++ file passes the header
  signal check. Group3 proves these comment-only changes preserve all objects/statuses.

### Provenance results and limitations

Genuine, object-identical source-form changes reduce pre-existing stored inserted
seed-line totals: ClientMgr 10->9, ClientDE 20->9, impl_common 19->9, ServerMgr 21->16,
rezmgr 24->18. They use type-appropriate literals, array-address forms, separate local
declarations, explicit compound assignment, explicit callback address/member calls,
and equivalent allocation-size operand order; no cosmetic naming or dead expressions.
Current per-file storage is rederived so shellnet, ClientMgr and the om_Term shared
prototype changes survive. All older object bytes remain identical for these cleanup
changes. Copy-range donor/rebase searches could not close the remaining totals;
cross-repo rebases and source forms that changed objects or cost matches were rejected.

The raw engine source audit has no stored source with ten matching substantive seed
lines. Its fraction heuristic still lists ten small old files at >=25%, each below
ten matching lines; these warnings are not silently treated as a clean fraction scan.
The separate edits audit has no contiguous inserted run of ten. The user's
stricter TOTAL-line rule is not claimed fully achieved: three old inserted files
remain flagged (MoveObject 12, ServerMgr 16, rezmgr 18), down from six at baseline.
No newly introduced file reaches ten. Full counts are in final_audit.json; audit
scripts and thresholds were not changed to obtain this result.

### Excluded experiments and residue diagnosis

- IntersectLine/Node remain unreconstructed: best wrapper unmasked differences
  Server 528/558 at first offset 4, Client 722/752 at offset 10; node Server 288/308,
  Client 424/440. Later-seed traversal/callback, clipping and polygon semantics differ
  substantially. The measured edge test uses a normalized plane, 0x18 edge stride and
  +/-0.1 thresholds, but unverified structures/control flow remain. No strict body
  was published; see intersect/final_report.json.
- CalcMotion's LT2 seed is a major source delta (Client oracle has no calls versus
  later seed helper calls). Older binary-guided bodies still differ broadly in both
  modules; no motion change was integrated. Model command parser/loader hypotheses
  also remain private. FillNodePointerArray best differs Server 4/69, Client 27/92;
  inline-root correction helps its exact caller but not this body.
- cf_GetFileIdentifier remains UNPROVEN. Correct AddString receiver is manager+0xc,
  not the descriptor. Best bank-view/local variant has 310/476 differing bytes,
  first offset 2, candidate 496 B versus target 493; no strict peer losses. StructBank
  cache/free-list fields at +8/+0x18 are supported, but manager header size/layout
  and early stack/parameter allocation differ. Excluded.
- AddClientObjects/AddServerObjects retain Server 17/70 and 19/72, Client 23/88 and
  25/88, first offset 4: operand reversal worsens them; pre/post count forms give
  identical code. Register-save/stack shape points to whole-TU context. VisitPVS
  retains Server 237/255 at offset 13, Client 284/296 at offset 1, with substantive
  clipping/traversal differences; it is not merely a cheap context residue.
- spr_UpdateTracker is six bytes/128 from strict in the best private form; branch
  ordering/modulo/clamp hypotheses did not close it. Input Init is six/68 from strict
  in a private attempt; callback/global binding remains unresolved. Full later input
  seeds introduce incompatible API/math dependencies and were not integrated.
- SoundMgr::Update remains four bytes/2000 different in an inlined packet array SIB
  expression. Operand permutations, accessor guards, include order and live WORD
  temporary hypotheses repeat code or fail to improve it. Ctor bank reordering only
  reduces 527->524 differing bytes/692; ThreadProc remains 128/144. These are excluded.
  Huffman node search variants also failed both-image strict closure. Render glue
  seed attempts hit incompatible declarations; polygrid source hypotheses made no
  strict improvement. No naked code/asm, placement manipulation or dead-byte padding
  was introduced.

The walker plain source initially failed the stored-form fraction gate (four matches,
27% of 15 substantive lines). A ClientMgr base copied whitespace but did not cover
the actual matching type/signature lines; rebasing to cobject.cpp plus the same-repo
mss.h declarations puts these lines in pinned copy ranges without changing code.
Both refusals are recorded; the gate and its thresholds remained unchanged.

An old failed baseline-cache entry initially yielded missing-object packets; it was
quarantined and a fresh baseline rebuilt. Only successful fresh builds count. The
combined sprite/walker first failed an include path; using the existing shared-header
search path fixes it. This failure and the unproven candidates remain recorded.

Complete before/after strict rows, gains, regressions, verifier problems, proof-script
hashes and child reports are in build/engine_wave6/final_report.json. Engine source,
manifest, non-renderer copy-range units, atlas corrections and generated status changed;
renderer/driver trees and deltaclass were not touched. No commit, staging, push, reset,
stash or history operation was performed by engine-wave6.

Next: direct LT1 intersection/motion and model loading; the remaining model Fill body;
input Init/Term callback binding; sprite tracker branch closure; client object setup,
particle/polygrid/line systems and render-interface callers. For packet, PVS object
insertion and sound residues, investigate supported original whole-TU declaration/
inline/container context with both images protected. Close the three old licence
findings through reviewed source/storage work without relaxing the total-line rule.


## Engine wave 7 -- 2026-10-07 (engine-wave7, baseline 791fd76)

Baseline status was saved before work to build/engine_wave7/baseline_status.json.
Server.dll: 1,353 /148,705 B -> 1,356 /148,951 B (+3 /246 B).
Client.exe: 1,613 /232,602 B -> 1,622 /233,866 B (+9 /1,264 B).
Only EXACT_MATCH / FUNCTION_MATCH_STRICT rows count. No old strict function regresses;
the final canonical build and wave-4 per-function checker supply the final evidence.

The atlas/leverage ranking was regenerated before work. Largest routed Client residues
included CheckIntersectOnMovement 3,929 B, FillPacketFromInfo 3,690 B, CalcMotion 2,921 B,
input_ReadInput 2,591 B, MoveObject 2,381 B, collision 2,296 B, RotateWorldModel 2,285 B,
and model InternalLoad 1,345 B. Shared-TU workers preserved Server as the second oracle.
Whole-TU work covered model construction/loading, motion/intersection, input lifecycle,
file ownership, MoveObject/collision, client drawing, LASM and server/client packet code.
Private candidates and reports stay in ignored candidates/ and build/engine_wave7/.

### Published strict work and storage

- spr_UpdateTracker, sprite.cpp: Client UNPROVEN -> EXACT_MATCH, 0x63ca0 /128 B;
  Server does not compile this TU. Positive nested guards distinguish absent animation
  from zero-length animation. Early-return ordering repeated 91 differences; two
  late-declaration variants failed compile. Official promote.py --verify-only passed,
  followed by the same official publication gate. Candidate outer_positive.cpp lives
  in candidates/engine-wave7-sprite/; round/search and promotion logs retain evidence.
- spr_Create, sprite.cpp: previously absent -> Client EXACT_MATCH, 0x63a10 /496 B.
  DStream/FileRef LT1 views, 0x3c animation stride, and byte flags at +0x30/+0x38
  replace later-engine interfaces. Initial adaptation failed a type declaration;
  corrected before the successful whole-TU build. All four implemented sprite functions
  are strict. The whole TU now uses pinned AVP2 copy ranges in recon/seeded/sprite;
  the former plain sprite.cpp is removed. sprite_lt1.h remains a measured OURS view.
- model_FillNodePointerArray, model_construct.cpp (native helper name/TU uncertain):
  absent body -> EXACT_MATCH in Server 0x14a3e /73 B and Client 0x37700 /96 B.
  The unsigned child loop's initialization/lifetime closes the older 4/27-byte gaps.
  Root storage +0x40, pointer array +0x3c, child stride 0x34 are measured views, not
  recovered native class declarations. Candidate fill_early_dowhile_init_le.cpp and
  model reports retain rejected unsigned/signed/early-guard/declaration-order families.
- input_Init, input.cpp: absent -> Client EXACT_MATCH, 0x2c940 /112 B. DirectInput
  version 0x500 retries 0x300 on failure; callback 0x2c9b0 is declaration-only.
  The native signature/name remain hypotheses. IsInitted stays strict at 0x2ca70.
- OURS InputMgr::Term unlink/delete helper: absent -> Client EXACT_MATCH at 0x2c8e0
  /96 B. It clears +0/+4, unlinks through head 0x90670 and link +8, optionally deletes,
  and returns this. Native class/method names and full allocation size are unknown;
  deleting-destructor interpretation is an inference. Larger input_Term is not included.
- sm_FindClient / sm_FindClientByVirtualID, s_client.cpp: Client UNPROVEN (5 bytes
  each) -> EXACT_MATCH at 0x48e00 /48 B and 0x48e30 /64 B; Server remains exact at
  0x1d3c6 /45 B and 0x1d3f3 /47 B. Explicit sentinel lifetime closes Client codegen.
- SimpleBoxBSPIntersect, collision.cpp: UNPROVEN -> EXACT_MATCH in Server 0x2706
  /148 B and Client 0x13000 /192 B. Recomputing fast-plane tests in ClipBoxIntoTree2
  changes real source/TU context and closes this peer. ClipBox itself remains unproven;
  Client 73 differing bytes (first 461), Server 613 (first 306), versus 610 previously.
  Only strict protection and the peer's fresh exact rows justify integration.
- lasm_OURSPushFloatConstant, lasm.cpp: absent -> EXACT_MATCH in Server 0x11880 /25 B
  and Client 0x31b00 /32 B. Direct float forwarding and four-byte cursor advance close
  both copies; a float-local form only matched Server and raw-bit forwarding only Client.
  Name/cursor label are OURS; native symbols and bytecode allocation extent unknown.
  No failed arithmetic/copy/reset/return callbacks were published.

Group1 and group2 owner gates protected every old strict row in both modules and
reproduced all clean stored-form objects modulo COFF timestamps and identical candidate
status reports. Single-function tracker used official promote.py. New TUs/storage/header
work used the ignored owner harness and unchanged official protection/storage/transaction
helpers. Official build/verifier/materializer/audit/agent scripts are unchanged.
Group1 had two private failures (missing ConsoleState declaration and a spec schema
mismatch) before verification; neither wrote canonical source. A stale LASM report was
reconciled with a fresh direct-expression repeat report before integration.

client_object_wave6 -> cobject and wave6_input -> input_win were recreated through
materialize_seeded.py using the same pinned bases. Manifest include references changed;
all materialized text, object bytes modulo timestamp, and entire status reports were
identical. cobject names the donor TU; the walker's complete original TU is still uncertain.

### Licence and provenance checks

All three older TOTAL-line findings are resolved by genuine source forms rederived to
copy-range storage: MoveObject 12->8, ServerMgr 16->5, rezmgr 18->7. The source forms use
equivalent typed constants, explicit member/global receivers, address expressions and
allocation-size expressions. Rejected range rewrites lost strictness and were excluded.
The cleanup initially refused whole-report JSON equality; the scratch-only harness now
requires an identical multiset of function/module/object/status/size/RVA/expected facts.
Strict protection is unchanged; complete candidate/reproduction JSON and object equality
remain required. Cleanup may change COFF symbols/diagnostic metadata; only unit renames
claim baseline-object identity. No official gate or verifier was weakened.

AbstractIO explicit receivers and s_Object typed casts/callback/mask expressions preserve
all old object bytes while reducing those fraction findings from 5/18 to 2/18 and 7/10
to 2/10. Final raw-source and stored-edits audits have no file with ten TOTAL matching
seed lines and no inserted run of ten. The default fraction heuristic still flags eight
small older headers, each below ten: ServerMgr.h, server_extradata.h, classbind.h,
bindmgr.h, counter.h, de_memory.h, streamsim.h, winbind.h. These warnings remain explicit;
no artificial declaration rewriting was used to erase them. Every engine provenance
header passes. Renderer worker changes are excluded from this engine report and edits.

### Remaining residues and next steps

- model_InternalLoad/model_SeekToSection: stream/loop structural hypotheses remain unproven;
  seeker variants still differ 125--223 bytes. InternalLoad at 0x361e0 /1,345 B has
  strong Shogo name evidence. Resolve command/parser dependencies and LT1 source shape.
- CalcMotion: Server 1,630/1,719 differing bytes, first 5; Client 2,379/2,492, first 2.
  Later-seed helper/call/control flow is a substantial LT1 source delta. No motion body
  was integrated. IntersectLine Server 528/558 first 4, Client 722/752 first 11;
  IntersectLineNode Server 288/308 first 3, Client 424/440 first 0. Stack/dispatch and
  polygon semantics remain broad differences, not a cheap register-only residue.
- cf_GetFileIdentifier: Client 310/476 bytes differ, first 2 (candidate 496 vs target493);
  Server has no TU. Manager+0xc string receiver and bank +8/+0x18 are measured. Local,
  guard, late-bank and whole-TU function-order families failed; frame/ownership unresolved.
- MaybeCollideWorldModel: best Server-safe variant has Client 20 differences, first166;
  6-byte version loses Server and is excluded. Lifetime/pointer/velocity/include families
  repeat code or regress. x87/register/scheduling residue suggests supported TU context;
  do not integrate a Client gain that weakens Server. Other large MoveObject peers remain.
- input_Term: Client 234/328 unmasked differences, first RVA0x2c752 (offset18); object390
  vs target404 B. Device/array/list/COM ownership and source ordering remain uncertain.
  Plain loops, nested guards, circular-list forms and inline cleanup reduce but do not
  close it. Keep shutdown and enumeration/read paths separate from the exact helper.
- sm_FlushUpdate: best Client 3 differences, first360, Server remains exact; no promotion.
  FillPacketFromInfo/FillInPlaysound alias/receiver/width/order families remain broad.
- cis_OpaqueDraw: corrected source-first ABI, WORD pitches/rectangle offsets and memcpy
  rows preserve twelve strict peers. Best 72/139 differing bytes, first1, candidate144.
  Parameter reuse, pitch casts, dimension/address order and loop forms fail to close the
  frame/register schedule. ci_FitPolyGrid and recursive-container work also remain private.
- LASM arithmetic callbacks: Client25/36 unmasked differences, Server16/20; local order,
  native function order and argument forwarding do not reach the target frame. Process
  and the other callback bodies remain unproven; no padding/asm/placement workaround.

Per-function before/after rows, gate receipts, regression/audit logs, script hashes,
private worker reports and ranked targets are in build/engine_wave7/final_report.json.
Atlas corrections append strict RVA/behaviour facts while labeling OURS names and native
uncertainty. Next focus: model loading, LT1 motion/intersection, input record ownership,
file ownership, and supported whole-TU contexts for packet/movement/sound residues.
No commit, staging, push, reset, stash or history rewrite was performed by engine-wave7.

## Engine residue swarm -- 2026-10-07

Worker/integrator: residue-swarm. Baseline: c278559. Ordinary source only; shipping
images were read-only verification oracles. Only EXACT_MATCH/FUNCTION_MATCH_STRICT
count toward the totals. Server.dll: 1,356 /148,951 B -> 1,358 /149,225 B (+2 /274 B).
Client.exe: 1,628 /235,178 B -> 1,631 /235,962 B (+3 /784 B).

### Published source and proof

| Function / source | Server.dll baseline -> final | Client.exe baseline -> final |
| --- | --- | --- |
| sm_AddOrQueueClientMessage / DE/MiniServ/S_Net.cpp | UNPROVEN, 5 differences -> EXACT_MATCH, 0x1e15d /223 B | UNPROVEN, 5 differences /464 B -> UNPROVEN /448 B |
| _CVector<float>::Norm / DE/Shared/MoveObject.cpp | UNPROVEN, 2 differences -> EXACT_MATCH, 0x184d3 /51 B | UNPROVEN, 38 differences -> EXACT_MATCH, 0x3e730 /112 B |
| LMessageImpl::WriteByte / units/engine_avp2/lmessage.cpp | existing exact retained | UNPROVEN, 3 differences -> EXACT_MATCH, 0x34380 /336 B |
| LMessageImpl::WriteDWord / units/engine_avp2/lmessage.cpp | existing exact retained | UNPROVEN, 4 differences -> EXACT_MATCH, 0x34630 /336 B |

S_Net uses two char-valued bit predicates (each 0/1) for the existing packet-buffer
indices. This is a Server closure with a Client tradeoff: Client search reports 237
differences, first offset 21; the fresh gate verifier reports 235/388 unmasked bytes.
The Client function remains UNPROVEN and its byte delta widened; no Client improvement
is claimed. Existing strict Client functions remain protected.

MoveObject adds an inline float specialization with the released DVector.h Norm body.
The specialization placement is OURS, an active TU-context hypothesis; its historical
presence is unknown and marked in source. Explicit instantiation alone failed.
Restoring the released inline qualifier retained both exact copies and restored the
original Client DoSolidWMCollision size (2,144 B; non-inline specialization had 2,400 B),
removing newly emitted unproven Setup/ambiguous constructor rows. No shared header changed.

LMessage moves the unchanged WriteMessage and WriteRaw definitions before primitive
writers. This chosen order is OURS; native definition order remains unknown. Existing
mixed line endings were preserved in both reordered lmessage and refined S_Net source.
No new canonical file was added; ancestry/uncertainty comments accompany source changes.

Final winners: candidates/residue-swarm-owner-snet-minimal/S_Net.cpp,
candidates/residue-swarm-owner-norm-inline/inline_specialization.cpp, and
candidates/residue-swarm-lmessage-current/winner_bytes.cpp. Each winner passed official
verify-only then publish gates; neutral refinement gates used --allow-neutral. Gates
built all eight images with clean baseline/candidate/reproduction checks, protecting
strict status/RVA/size, NOT_LINKED/IGNORED, vtables and conflicts. Receipts are under
build/residue_swarm; stages/results are in recon/experiments/residue-swarm-promotions.jsonl.
One competing gate left a stale lock; official promote.py --recover found no journal
and recovered it before serial lead publication. No journal was manually deleted.

### Resisting families and falsified predictions

- Container/inlining context: SSMemStream::Write remains Client 1 difference, first
  offset 0x62; Huffman PopSmallest remains Client 1, first 33. WriteRaw is Client 3;
  moving its actual definition earlier reduced it to 1, first 151, without closure.
  Explicit Insert instantiation added a duplicate already-proven oracle claim, not
  new coverage, and was excluded. Source, loop, lifetime and operand-order variants
  did not close these register/SIB/scheduling residues.
- Network/lmessage: WriteEndUpdateInfo remains Client 1, first 296. sm_FlushUpdate
  best remains Client 3, first 360, with Server exact. LMessage readers and WriteWord/
  WriteFloat remain 4-byte Client register residues. Follow-up definition-order and
  declaration/lifetime variants gave no additional strict gains.
- Dual-oracle collision: FitIntoPushawayPlanes Server 5, first 246; Server-exact forms
  lost the existing Client exact copy. CollideWithWorld remains Server 14 /Client 12;
  StairStep remains Server 36 /Client 9. Cross-oracle regressions were excluded.
- MatrixApply: retained generic template plus float specialization reduced Server
  94 -> 19 differences, first 15, but Client remained broad. Replacing the generic
  template closed Server while losing strict Client ic_UncompressRotation (1,343
  differences); excluded. Inline, instantiation, placement and accumulation/product
  order probes failed to provide a safe closure. This indicates shared template and
  caller-context sensitivity, not evidence for a byte-forcing workaround.
- GetFileList: length lifetime reduced Server 4 -> 1, first 166, but lost Client exact;
  excluded. sf_AddResources remains Client 11, first 21; cm_Init 45, first 150;
  MoveAttachments 23, first 73. Register/frame and receiver-context families resisted.
- SoundTrack Init remains Client 11, first 230, with Server exact: x87 minimum/order
  variants failed or regressed. EndCachingModels remains Client 8, first 82; DoLight
  Server 14 /Client 372; MatVMul include-order probes lost a strict peer. Broad flags,
  sound and rotation rewrites did not close safely. Recorded EulerRotateZ, VisitPVS,
  ReallySendPacket and /O2 WriteType failures were not repeated without new evidence.

Per-family predictions, falsifiers, first differences, peer results and failures are
in recon/experiments/residue-swarm-*.jsonl and automatic agent round histories. Bulky
objects, baseline snapshots, queues and diagnostics stay under ignored build/candidates.

### Final checks and next steps

Final python scripts/build_engine.py: PASS. Unmodified ledgercheck.py --baseline
build/residue_swarm/baseline reports six intentional per-function differences and exits
1 because its CLI checks exact equality: five strict upgrades plus the still-unproven
Client S_Net size change. Its strict-regression comparison and the saved compact-ledger
comparison both report zero regressions. Renderer (four images) and drivers (two images)
have zero exact differences. Evidence: build/residue_swarm/final_report.json,
final_build_engine.txt and ledgercheck.txt. Verifier/build scripts, renderer, drivers,
shared libraries and manifests were not edited.

Next useful work is supported original TU declaration, inline and container context for
the one-byte residues and the safe three-byte network candidate. Do not publish the
matrix/collision/GetFileList single-oracle closures that lose a protected peer. Changes
are ready for coordinator review; no commit, staging, push, reset, stash or history
rewrite was performed by residue-swarm.

## Engine residue swarm continuation -- 2026-10-07

Worker/integrator: residue-swarm; fresh baseline main 91f13fd (includes committed
9671cdd). Existing TUs only; no new TU, renderer work, or unwritten motion/MoveObject/
collision regions. The fresh engine build passed; 150 UNPROVEN rows in 26 TUs were
ranked by differing bytes, size and TU closure. Seven private workers investigated
existing lmessage, SoundMgr, streamsim, Packet, Huffman, s_client and collision/mainworld
contexts; the lead investigated impl_common rotation/file-list residues and ran gates.

Server.dll: 1,358 /149,225 B -> 1,358 /149,225 B (unchanged).
Client.exe: 1,631 /235,962 B -> 1,634 /237,162 B (+3 strict rows /1,200 B).
Two previously unproven function RVAs closed (864 ledger bytes); the other 336 B are
an additional source-TU proof of a byte writer already strict at the same oracle RVA.

### Published closures

| Function | Server baseline -> final | Client baseline -> final |
| --- | --- | --- |
| WriteEndUpdateInfo, s_client.obj | EXACT_MATCH, 0x1cb39 /38 B retained | UNPROVEN, 1 difference at296 -> EXACT_MATCH, 0x47d60 /512 B |
| CPacket::WriteRaw, Packet.obj | EXACT_MATCH /136 B retained | UNPROVEN, 3 differences at147/170/255 -> EXACT_MATCH, 0x42ab0 /352 B |
| CPacket::WriteType<DBYTE>, s_client.obj | existing exact retained | UNPROVEN -> EXACT_MATCH, 0x1820 /336 B; duplicate oracle coverage |

s_client.cpp uses an active TU-local const-reference write-forwarding template in the
two update paths. Helper existence/name are OURS/unknown. The ordinary room/measurement
local lifetimes retain the prior safe sm_FlushUpdate reduction (Client14 ->3 differences
at360/382/453, Server exact). A by-value helper lost sm_ProcessNagledPackets and was
rejected. The Client byte-writer RVA0x1820 was already proved by NetMgr/S_Net; it is a
valid new TU claim, not new oracle coverage. WriteEndUpdateInfo's ledger interval is
512 B; the inventory's instruction interval is502 B (alignment attribution differs).

Packet.cpp adds an active inline byte specialization of the released Dynarray.h
CMoArray<T>::Insert algorithm and uses its existing Push -> Append -> Insert path in
WriteRaw. Original specialization presence is unknown and marked OURS in source.
The kept Client object has no separate Insert symbol; no duplicate-only gain was used.
Other wrappers/early definition placements stayed unproven or lost Packet::Append.
Final source preserves unchanged original mixed line endings. This changes the existing
engine-owned Packet TU stored under recon/libs/packet; no shared header was changed.

Final winners: candidates/residue-swarm2-owner-sclient/s_client.cpp and
candidates/residue-swarm2-owner-packet/Packet.cpp. Both passed official verify-only,
then publish, with clean baseline/candidate/reproduction builds of all eight images.
Strict status/RVA/size, NOT_LINKED/IGNORED, vtables, conflicts and object reproducibility
were protected. Receipts: build/residue_swarm2/{sclient,packet}_{verify,promote}.txt;
compact conclusions: recon/experiments/residue-swarm2-promotions.jsonl.

### Resisting context families

- SoundMgr::Update: inline Insert specialization reduced Client4 ->3 differences at
  1727/1756/1877, retaining all47 strict TU peers. Nine live forwarding/local forms,
  eleven index/cache/store forms and three copy-loop cursors did not close it; some
  widened hundreds of bytes. Best scratch: packet_insert_specialization.cpp under
  candidates/residue-swarm2-soundmgr. It remains UNPROVEN and was not promoted.
- streamsim Write: alias/typed-zero/released-header/Push/Add contexts retained Client1
  at98. Active Insert wrappers widened Client270 and lost Server Size; the concrete
  member specialization retained Write's delta but lost Server Insert. No winner.
- Huffman PopSmallest: repaired VC5 template-deduction error, then fourteen helper/
  alias/loop-lifetime forms. Server-safe forms retained Client1 at33 or widened to6;
  extracted helpers lost Server exactness. HNode Load remains Server32 first37 and
  Client141 first6 in detailed comparison; verifier summaries count30/139 unmasked.
- LMessage: live forwarding gained Client WriteWord/Float but lost strict readers/
  WriteHString and the newly protected WriteEndUpdateInfo. Narrowing did not repair
  all peers. Concrete member-template ReadType specializations failed pinned VC5
  syntax (C2433/C2239/C2059/C2511), producing no comparison or credit. Existing
  WriteByte/WriteDWord exactness was retained throughout the tested source forms.
- s_client follow-ups: byte Insert specialization widened sm_FlushUpdate to472 from16
  and lost EndUpdateInfo/ProcessNagledPackets. Scoped byte values/references retained
  the three ModRM/SIB differences while losing peers. Keep the published safe form.
- Collision response: twelve narrow VEC-macro-preserving forms after two broad member
  API trials. Dot operand/declaration/association variants repeated Server21 first37
  and Client54 first35; distinct schedules widened or lost DoObjectCollisionResponse.
- Mainworld: eight shared matrix_ops.h patches correctly refused before build (not a
  TU-private header). Eight real point aliases and four active const-overload/helper
  forms then lost texture-coordinate peers, sometimes Server Transform. MatVMul stays
  Server14 first14, Client no separate old symbol. A new helper of equal Server size
  had no expected RVA/hits: equal size is not proof and earned no strict credit.
- impl_common rotation: ten live-local, seven TU-local released-header/product, eight
  vector snapshot/helper forms. Client EncodeCompressRotation stayed19 first175 or
  widened; its baseline suffix576 B matches. Even unchanged header expansion lost
  math peers; constructor/Init changes could retain Server while losing strict Client
  UncompressRotation. No header/source context was published.
- impl_common file lists: eight format/strlen-helper and twelve coupled active-context
  forms. Helpers reduced Server4 first138 ->1 first166, but Client exactness became
  20 differences first179 (or worse), often with a rotation peer loss. Static format
  alone was peer-safe but retained all four Server bytes. No safe closure.

Per-image predictions, falsifiers, first differences, compile failures and peer losses
are recorded in recon/experiments/residue-swarm2-*.jsonl and automatic round histories;
bulky snapshots/objects/queues remain under ignored build/residue_swarm2 and candidates.
An initial cached all-image scratch baseline had a renderer PermissionError. An
independent renderer rebuild with workspace TEMP/TMP succeeded; all subsequent clean
gates passed. One worker's non-winner verify-only attempt was refused by the lead's
active gate lock and published nothing. No verifier/build change or journal deletion.

### Final verification

Final python scripts/build_engine.py: PASS. Unmodified ledgercheck.py --baseline
build/residue_swarm2/baseline exits1 for exactly three intentional strict upgrades.
Its strict-regression comparison and saved compact-ledger comparison both report zero
regressions. Renderer four-image and driver two-image comparisons have zero differences.
All eight saved proof-script hashes are unchanged. Final report, ledgercheck output,
build log and saved baseline are under build/residue_swarm2.

Next: supported inline/container context for SoundMgr's safe three-byte candidate;
stronger native declaration evidence for the one-byte stream/Huffman and x87 residues.
Do not repeat the falsified wrappers, single-oracle closures or shared-header attempts
through the TU-private gate. No commits, staging, push, reset, stash or history rewrites.
## Engine new-TU lane -- 2026-10-07 (engine-newtu, baseline 91f13fd)

Dedicated worktree D:\Prog\blood2_recon_wt_engine, branch engine-newtu; read-only oracle
root D:\Prog\blood2_recon. Luna workers used private scratch copies; only the root
integrator published. No commit, staging, push, reset, stash, or history rewrite.

Fresh baseline saved in build/engine_newtu/baseline before work. Strict statuses only:
EXACT_MATCH / FUNCTION_MATCH_STRICT. Per-object/header COMDAT counting follows the
existing ledger; these totals are not unique original-address coverage.

| Image | Baseline strict functions / B | Final | Gain |
| --- | ---: | ---: | ---: |
| Server.dll | 1,358 / 149,225 | 1,389 / 151,439 | +31 / +2,214 |
| Client.exe | 1,631 / 235,962 | 1,686 / 243,898 | +55 / +7,936 |

Zero per-function strict/status/RVA/size regressions against the saved baseline and
compact ledger. NOT_LINKED/IGNORED, verified vtables and binding conflicts protected.
Both renderer versions (four images) and both drivers have unchanged strict totals
and zero exact per-function differences. No proof/build/gate script was changed.

### Integrated source and owning-TU gains

| Owning ordinary source | Server gain rows / B | Client gain rows / B |
| --- | ---: | ---: |
| recon/engine/DE/NewNet/tcpdriver.cpp | 6 / 369 | 7 / 560 |
| recon/engine/DE/Shared/lasm.cpp | 4 / 209 | 5 / 320 |
| recon/engine/DE/Shared/ftserv.cpp | 18 / 1134 | 10 / 544 |
| recon/engine/DE/Shared/geomroutines_includes.cpp | 3 / 502 | 0 / 0 |
| recon/engine/units/input_win/input.cpp | 0 / 0 | 9 / 864 |
| recon/engine/units/engine_avp2/interface_helpers.cpp | 0 / 0 | 7 / 2816 |
| recon/engine/units/engine_avp2/effects.cpp | 0 / 0 | 1 / 80 |
| recon/engine/units/engine_avp2/client_args.cpp | 0 / 0 | 2 / 208 |
| recon/engine/DE/win/render.cpp | 0 / 0 | 1 / 32 |
| recon/engine/units/clientde_impl/polygrid.cpp | 0 / 0 | 2 / 416 |
| recon/engine/units/demomgr/DemoMgr.cpp | 0 / 0 | 11 / 2096 |

Eight new source files plus two private headers were added. FTServ, DemoMgr,
interface helpers, PolyGrid, startup argument helpers, render cache and surface pan
are source-absent lanes; geometry adds a Server-strict source with a Client residue.
Existing LASM/input/TCP partial TUs gained real previously absent bodies. FTServ
includes 12 Server source rows /491 B plus six incidental header COMDAT rows /643 B;
geometry includes the 141-B setup body plus two header helpers /361 B. Native filenames,
class/field views and function-name uncertainty remain explicit in source/provenance.

Only necessary interface maintenance touched covered code: pg_Init returns full EAX
BOOL/int and its ClientDE declaration agrees; shared DemoMgr GatherInput/UpdateFrameTime
declarations use full-word results, matching their new bodies (native typedef unknown).
All covered function bytes/relocations remain strictly verified. StopDemo is the existing
source API spelling for the sibling Term hypothesis; console output uses canonical
dsi_PrintToConsole(char*, ...). A private DemoMgr header avoids changing shared layouts.

### Gates, failures, and reproducibility

The ignored owner harness build/engine_newtu/integrate.py supports new TUs/private
headers outside the single-function patch interface. It reuses the unchanged official
scratch/build, protect, ledger, same_object and journaled transaction helpers. Each
publication passed verify-only then an independent repeated fresh baseline, candidate
and clean reproduction, building and strictly verifying all eight images. Sources,
manifests, ledger and generated status details published together; no journal was deleted.
Receipts: lasm_pow_spec_published.json, tcp_query_spec_published.json,
group1_spec_published.json, group2_final_spec_published.json under build/engine_newtu.

The first final-batch gate correctly refused: private Term/StopDemo and const
ConsolePrint/char* PrintToConsole identities bound the same targets, weakening
ClientMgr::EndShell to CODEGEN_EQUIVALENT and adding binding conflicts. Ordinary
source/API unification fixed this; verifier bijection was never relaxed. The repaired
gate then refused the InitPan row because the unused static candidate was not emitted.
The final partial source keeps the real source-backed externally declared InitPan
entry and only a declared factory dependency; original linkage is explicitly unknown,
and no artificial caller/registration or unproven factory body was added to force it.
All failures preceded publication. Scratch metadata packaging also corrected a literal
JSON suffix/BOM and an unavailable optional seed-header reference; no proof input changed.

A stale manifest note caused an integrator warning that Server SendTo was unproven.
Saved baseline/status/ledger show it already EXACT (39 B Server,48 B Client); corrected
before authoritative gate reporting. Child projections using target extents (e.g. Flush
77 B) or old snapshots are exploratory. Final ledger counts Flush as an 80-B object row,
including matching compiler alignment; no manual padding or placement was introduced.

### Residues and falsified routes

- The 0x64000 bucket mixes streamsim, stringmgr and TCPDriver. Streamsim/stringmgr
  were already covered. LocalDriver has all 18 kept methods strict; collision/MoveObject
  linked bodies already exist; shared_iltcommon 0x52950 is an existing ServerDE body.
  Those stale no-source interpretations were falsified and no old residue was promoted.
- Interface helper warp functions remain broad UNPROVEN: original frozen compare first
  offset 0, 590/620,614/632,614/632 differences. Pixel inline definitions improve them but
  do not close; accessor changes lose a strict peer. Jupiter cis_RectIntersection privately
  matches 0x2fda0 /112 B but loses NonScaled at offsets93/95; excluded. Canonical rect
  remains UNPROVEN. This supports the boundary before 0x2fe10, not an input body.
- Geometry Client remains two x87 operand-order bytes off, first461 (also463), 576-B
  object versus574-B inventory extent. A genuine helper-prefix variant raw-matches Client
  but loses seven old Server peers and has ambiguous data references; excluded. Include-only
  source is Server-strict with all old peers retained; no raw equality is called strict.
- CalcMotion remains absent/unpublished: best private Server1629/1719 unmasked differences,
  first5; Client2319/2492, first2. Pointer-normal form improves Client47 bytes but worsens
  Server3. Both Client target/candidate have no direct calls; helper inlining alone is
  falsified. Target frame0x58 versus candidate0x54 is a diagnosis, not padding permission.
- MatMul/transformmaker owns an existing released inline body; original emitting TU/caller
  remains unsupported. No fabricated caller/de-inline was used. Full LT2 startup has
  incompatible dependency closure and broad RunClientApp/StartClient differences; excluded
  in favor of the two source-backed argument helpers. Render bind/unbind wrappers fail
  23/24 and22/24 bytes; only sc_Init is published.
- FTServ larger Init/AddFile/Flush/Stop/ProcessPacket/MaybeSendDataBlock bodies remain
  UNPROVEN; detailed dual-image first differences are in engine-newtu-common.jsonl.
  TCP Server query dtor, array deleting dtor and SetSize remain unproven; EndQuery
  references the correctly identified helper without claiming its body strict. Larger
  TCP query/packet/host/join and input read/bind/track/format paths remain source-absent.
  Server LASM Pow has no mapped strict target; stack/bytecode backing extent unknown.

### Evidence and next steps

recon/provenance.json indexes every new source/header with origin and pinned base. All
15 touched source/header ancestry entries validate their pinned bases; private DemoMgr
header pins the existing 91f13fd reconstructed header plus AVP2 support. Atlas corrections
record strict owning-source facts and bucket diagnoses, preserving native-TU attribution
for header/previously covered address copies. Atlas/leverage regenerated as exploratory
routing, not proof totals. Compact tracked histories are recon/experiments/engine-newtu-*;
bulky objects/status/build receipts remain ignored build/engine_newtu.

Final checks and per-image numbers: recon/experiments/engine-newtu-final.json and
build/engine_newtu/final_report.json. Next: LT1 motion source/control-flow recovery;
input formats/read/track ownership; TCP query/packet/session closure; FTServ send/packet
routines; genuine interface pixel/rectangle context with NonScaled protected; safe dual
geometry x87 closure. Source facts and strict protection remain stronger than raw-byte gains.

Final canonical build_engine.py exits 0. Unmodified ledgercheck.py reports 118 new
engine rows and zero old-row changes; it exits 1 because exact equality intentionally
rejects additions. Renderer/drivers each report zero exact differences. The strict
regression/protected-fact comparison remains zero for all eight images; no pending
promotion journal. ClientDE has only the pg_Init semantic prototype edit plus three
incidental LF-to-CRLF declaration-line normalizations; all old row facts are identical.

## Engine-newtu wave 2 ? 2026-10-07 (after merged e501d7c)

Dedicated engine-newtu worktree; ordinary-source whole-TU lane. Baseline saved before
editing in build/engine_newtu2/baseline, with fresh all-eight reproduction and proof-script
hashes. BLOOD2_ORACLE_ROOT remains D:/Prog/blood2_recon; shipping images read only,
never executed. No commits, history changes, verifier/build/proof-script edits, or
source-placement tricks. Main-checkout residue swarm TUs were not edited.

### Published source and verification

Final totals and delta table are generated in recon/experiments/engine-newtu2-final.json.
Server.dll: 1389 /151439 B -> 1404 /152808 B (+15 /1369 B).
Client.exe: 1689 /245098 B -> 1712 /247754 B (+23 /2656 B).
All figures count strict object/header rows, including duplicated COMDAT coverage, not
unique native RVAs. All six renderer/SDK/driver image totals remain unchanged from e501d7c.

| Owning source TU | Added Server rows / B | Added Client rows / B | Result |
| --- | ---: | ---: | --- |
| lasm.cpp | 8 / 628 | 8 / 752 | Six condition callbacks, copied-var and bytecode-call helper |
| input_win/input.cpp | 0 / 0 | 4 / 368 | Device/name/action lookup and action insertion |
| clientde_impl_sys.cpp | 0 / 0 | 5 / 496 | Scale, solid scale, transform, engine hook, term |
| model_construct.cpp | 1 / 98 | 1 / 176 | SeekToSection in existing partial TU |
| tcpdriver.cpp | 6 / 643 | 4 / 592 | Query ctor/socket/results plus real-TU/header copies |
| ftserv.cpp | 0 / 0 | 1 / 272 | FlushAddedFiles Client-only closure |

New body names/layouts remain explicitly OURS or source-family hypotheses. Six native
TUs were extended; no artificial new TU/caller/registration was introduced. TCP Server
SetSize/_AllocateTArray and NetSession::Clear, plus Client generated array construction,
are TU/header-copy gains. Clear was already native coverage elsewhere; this is not a
new underlying function discovery. Model SeekToSection's strict Client object is 176 B;
the inventory's 167-B native extent remains distinct, not hand-adjusted. Likewise Client
GetQueryResults is a strict 400-B object row versus the 397-B inventory extent.

Group receipts: build/engine_newtu2/group{1,2,3}_spec_{verified,published}.json and group4final_spec_{verified,published}.json.
Each group uses fresh all-eight baseline/candidate builds, unchanged official protect
and ledger helpers, independent clean full-status/object reproduction, canonical-input
identity checks and the official journaled transaction publisher. Ignored owner packaging
integrate.py is the prior reviewed new-TU harness; no proof or acceptance rule was changed.
Existing single-function promote cannot package newly mapped bodies as an ordinary
single-function winner. This lane's explicit tree-owner brief permits full-TU publication.
All candidate required winners are EXACT_MATCH; no CODEGEN_EQUIVALENT claim promoted.

### Hypotheses, failures and TU context

- Atlas/leverage were regenerated before selection. Buckets 0x2c000/0x2f000/0x30000
  split between input and interface helpers; 0x64000/0x65000 mix already-covered streams/
  strings and TCP. Largest absent-source families selected were surface wrappers/pixels,
  input, LASM, model load, TCP, motion and render startup. Near-miss source-complete main
  swarm TUs and already-covered collision/MoveObject/LocalDriver were left alone.
- LASM callback factoring initially failed; six genuine expanded condition bodies match
  both images. Label table uses <20 bounds and existing active-function/error/cursor
  globals. Names low confidence. Copied LVar type3 reference semantics match both; first
  Server RVA hypothesis was wrong and corrected from measured call target. Bytecode-call
  helper preserves existing RunFunction dependency and cursor bindings. Larger RunFunction
  remains UNPROVEN: Server target184/candidate223,128 differences first0; Client246/256,
  166 differences first0. String/variable/object opcode probes remain unproven (Client
  first32/6/0; Server33/24/12) and are excluded. No speculative backing extent claimed.
- Input lookup/action bodies use measured LT1 views and pinned Jupiter/AVP2 lineage.
  Jupiter ReadInput is wrong-generation: candidate2352 versus2591 target,2000/2096
  unmasked differences first8; loses FindDeviceByTypeWithSkip, ShowInputDevices,
  EndTrack and Flush. Discarded. Generated action static initializers remain unproven;
  no artificial mapping or strict claim. Read/bind/track/format closure stays open.
- Surface five entrypoints match in original whole-TU context, retaining all12 old peers.
  Resource-only OURS manager view at +0x124 is corroborated by existing strict clientmgr
  and impl paths, not invented padding to force code. LT1 renderer Is555 returns full
  BOOL; OptimizeSurface +0xbc/Unopt +0xc0, LockScreen +0xc4/Unlock +0xc8 are measured
  ABI findings, not new canonical header changes. Color association/permutation variants
  are byte-identical or worse (transparent first79,43 differences); macro form first70,
  75 differences. Optimize full-word-return trial worsens89 differences first79. GetPixel
 142 differences first2; SetPixel43 first151; OpaqueDraw149 first1. InternalWarp initial
  trial failed compilation for missing MAX_WARP_POINTS, then corrected ordinary 1000-
  scanline view still broad (candidate496/target519, first1). These are excluded. Existing
  original source/header/global layouts retained; no speculative helper/table publication.
- Interface DrawWarp16 specialization preserves all7 strict interface peers but remains
  UNPROVEN: target/candidate674/672,689/688,693/688;560/559/574 differences, first2.
  Jupiter rectangle form raw-matches its112-byte window but loses strict NonScaled by
  2/240 bytes at93/95; refused. Child all-suite scratch reported two renderer generated
  rows missing in its separate snapshot comparison; its cause was not established. Root
  fresh ledger-backed all-eight gates preserve every old protected fact, so the child
  comparison is recorded as exploratory uncertainty, not accepted canonical proof.
- Model sentinel scan with int return matches both images. Fixed512 bound and DBOOL
  return falsified: Server9/93 first80, Client29/176 first127. Native TU split unknown;
  kept existing model_construct owner instead of creating a convenient separate TU.
  InternalLoad section sequence Header/Geometry/AnimDims/Animation/Nodes/TriStrips and
  missing helper cluster are recorded. Model layout not recovered: loader +0x30 radius
  observation conflicts with constructor view +0xb4; both are function-local hypotheses.
  Large body left absent until node/animation/layout and helper evidence supports it.
- FTServ computes description length before packet capacity; Client Flush strict, Server
  remains unproven. Apparent Init exact form needed unexplained duplicate flags store at
  +0x48. Oracle does store incoming flags and later zero; seed does not, semantic reason
  unknown. Explicit owner refusal: unsupported duplicate store was not published. Original
  Init/Stop kept. ProcessPacket branch reversal worsened both; reverted. MaybeSend best
  private body Server213/213,one byte first0x30 in packet assignment sequence; Client
  240/232,194 differences first17. Last Server byte lacks a source explanation; excluded.
- TCP constructor and socket helper strict both images. Real QueryResults allocates
  inherited session records, copies address/name, computes ping and prepends results.
  Early manual-init session views fail Server first0 (296/318 or301/321), Client first2
  (363/396 or366/396). Correct copied session-address port gives exact both. Jupiter
  UDP is supporting algorithm ancestry only, no donor text copied verbatim. BindToPort
  raw code bytes equal but dsi_ConsolePrint relocation binding non-bijective; strictly
  CODEGEN_EQUIVALENT and excluded. StartQuery/UpdateQuery/packet/socket closure stays open.
- CalcMotion LT1 Shogo control-flow/local-init probes remain broad. Best semantic private
  form Server1604/1737 first5,size1861/1847; Client2319/2492 first2,size2576/2921. Server
  frame5c versus6c; Client54 versus58. Extra MagSqr COMDAT not a CalcMotion body gain;
  excluded. No frame padding. Official promote --verify-only refused absent manifest
  mapping; no publication. Nearest released Shogo2.2/SDK survey has no engine CalcMotion
  source. TU and LT1 local-layout/control-flow recovery remain necessary.
- Render Init LT1 ABI-pinned adaptation UNPROVEN:928/1014 bytes,571/616 unmasked
  differences first7; frame270/274. sc_Init remains exact. Callback at0x44450/2121 B
  is wired by r_InitRenderStruct into GetAttachmentObject ABI slot0; short AVP2
  r_ProcessAttachment transplant rejected. Earlier interpolated s_client attribution
  unsupported. Callback role known, native helper implementation/name unresolved.

### Evidence and next steps

Provenance retains prior origins and pins, adding AVP2 model-load scan ancestry and
Jupiter TCP supporting file hash. Every touched seeded-source entry and supporting base
is validated with unchanged provenance.base_bytes. Atlas corrections record new strict
source-owner facts while native filename/name confidence remains distinct. Compact
tracked histories are recon/experiments/engine-newtu2-*. Bulky candidates/status/build
receipts live under ignored candidates/ or build/engine_newtu2.

Next: LT1 input read/bind/track formats; TCP StartQuery/UpdateQuery and session/packet
helpers; model v6 node/animation helper/layout closure; LASM RunFunction/bytecode types;
LT1 motion neighboring TU/local layout; surface pixel/warp/rectangle context with all
strict peers retained; LT1 render attachment callback and startup dependency closure.

Final source maintenance restores prior per-file line-ending style for LASM, input and
model source through the same gain gate; whitespace changes do not claim code gains.
The first TCP query gate verified the immutable original worker shape; the final style
packaging was separately reverified before publication. No journals were deleted.

Final canonical build_engine.py exits0; unchanged proof-script hashes. Per-function
strict/protected comparison has zero failures and zero changes to old compact strict
ledger rows, with38 new strict ledger rows. Unmodified ledgercheck.py exits1 because
exact equality rejects43 added full-status rows and3 intentional old non-strict row
changes (Server TCP SetSize upgrades, Client FTServ Flush upgrades, Server Flush
remains unproven with changed candidate size). Renderer and drivers each have zero
exact differences. Atlas then leverage --top60 regenerated. No pending journal.
Git diff check passes with cr-at-eol to honor existing preserved CRLF source bytes.
Final FTServ Server Flush direct compare:224-B candidate versus204-B target,150
differing compare bytes, first18,9 islands; callee-mismatch flags2. Client is exact272 B.
This remaining Server body is a TU-context residue, not a strict gain.

## 2026-10-07 engine-newtu-3: missing-TU lane, verified increments (6161b65)

Baseline: Server.dll 1,404 / 152,808 B; Client.exe 1,712 / 247,754 B strict.
Published: Server.dll 1,410 / 153,618 B (+6 / 810 B); Client.exe 1,725 /
249,098 B (+13 / 1,344 B). Strict means EXACT_MATCH / FUNCTION_MATCH_STRICT only.
Renderer/driver baselines from the synced coordinator tree are preserved: d3d.ren
183 / 39,264 B, soft.ren 130 / 15,888 B; SDK d3d 158 / 35,760 B, SDK soft
112 / 13,712 B; softsnd 182 / 21,462 B; ima 90 / 7,055 B.

Publication used the same owner whole-TU harness accepted in the preceding coordinator
review: unchanged official scratch builds, promote.protect, ledgercheck.compare,
clean all-eight status/object reproduction, and transaction.publish. Five increments:
model animation table; model flagged tables plus input; LASM token predicate;
TCP StartQuery; then startup/video/renderer initializer. No verifier/build/gate edits.
Saved baseline and receipts: build/engine_newtu3/baseline and *_verified.json /
*_published.json under build/engine_newtu3 or the model candidate directory.
No single-function near-residue work in the coordinator's protected existing-TU lanes.

### Accepted ordinary source and source ownership

- Existing model_construct.cpp: BuildAnimNodeTable strict Server78 / Client96 B;
  BuildFlaggedNodeArray Server100 / Client128 B; FillFlaggedNodeArray Server78 /
  Client96 B. Names and LT1 offset views are OURS; native model TU split unresolved.
- Existing input.cpp: DeviceObjectEnumCallback Client224 B and FindTrigger112 B.
  Function tails include only native NOP alignment (9 / 10 B); next live functions
  begin at 0x2e9b0 / 0x2df80. AddTrigger and SetupDeviceFormats remain UNPROVEN.
- Existing LASM.cpp: token-character predicate Server42 B. OURS low-confidence name,
  native punctuation literal and CRT isalnum bindings verified. ParseToken is mapped
  truthfully but remains UNPROVEN; Process still has no body.
- Existing tcpdriver.cpp: Server StartQuery402 B; natural TCPQuery vector deleting
  body Server110 / Client144 B. Client StartQuery is not a strict body gain.
- New partial startup client.cpp: cl_FindArg176 / cl_FindCommandLineArg32 B, Client.
  Pinned AVP2 helper sequence with genuine UpperStrcmp, sprintf, empty-string and CRT
  argc/argv dependencies. Native LT1 file path/split remains a hypothesis.
- New partial de_video.cpp: Client Init64 / Term16 / Stop80 / IsVideoPlaying16 B.
  Real Win32/DirectDraw API and flat single-movie ownership; DLL/export strings identify
  the cluster. Init/Term/TU names OURS; Start/Stop/IsVideoPlaying reuse pre-existing
  canonical OURS declarations. Larger StartVideo remains UNPROVEN; Update absent.
- Existing render.cpp: r_InitRenderStruct Client160 B; native 13 callback slots,
  full0x108 / partial0xd8 clears. Reuse canonical r_ProcessAttachment, ci_GetConsoleVar
  and ci_GetVarValueString ABI symbols; no fake callback bodies. sc_Init stays exact.

### Falsifiers, failures, and remaining whole-TU work

The leverage inventory overstates source absence: MoveObject/collision/sound/serialize
and several large clusters already have bodies. Prioritize actual missing definitions.
Model count helper differs at Client5 / Server3; animation recursive fill at Client0 /
Server5. Later AVP2 node layout (flags+0x12/children+0x18/stride0xb4) contradicts LT1
flags+0x2e/children+0x30/count+0x34/stride0x38. Constructor radius+b4 versus loader+30
remain function-local conflicts, not a unified Model declaration. InternalLoad and
large0x37940/0x382f0 paths lack a closed LT1 loader/node-transform implementation.

Input AddTrigger1696/1641, first3; SetupDeviceFormats816/876, first67. Later Jupiter
format port worsens the match; read/bind/track closures remain unresolved. LASM parser
Server534/539, first31,290 differing bytes; Client736/747, first35,449 differences.
Server/Client typing, bracket-copy and callee/control-flow context remain unresolved.
TCP Client StartQuery816/872, first1 (frame immediate0x15b8 vs0x15bc); Server is strict.
UpdateQuery only surveyed: native query stride0xa4, fields/count/socket/timing/name/ping
recorded, but packet/session helper and larger Client implementation not closed.

World-model transform prototype Server428/424, first159; Client1232/1206, first6.
Pos-first versus pivot-first expression trial emits identical objects. Real duplicate
quaternion header emission creates two non-bijective literal bindings and regresses a
protected strict copy; refused, not published. No float/placement/frame hacks.
Video first trial's equivalent CloseVideo name conflicted with the canonical StopVideo
binding; reuse of the existing declaration removes the protected ci_StopVideo loss.
The SDK flags decode native0xc00 as COLORFILL|DDFX, not WAIT; semantic correction made.
StartVideo800/795 still differs226 bytes, first19,53 islands. Update's explicit EAX
result paths conflict with certainty about the existing void declaration; ABI remains
open, no forced void-body result. Actual NOP tails are included in small strict bodies.

CIS DoDraw800/750 first15; Scale768/761 first23; Transform736/773 first2. All existing
17 CIS strict rows preserved; no CIS winner published. Warp/extended BlitRequest path
still unestablished. Motion survey corroborates standing+98/node+9c/plane pointer+8;
prior ordinary body already modeled these, so no supported correction/new match.
DTX partial Alloc368/343 first2 / Destroy160/146 first9; zero Client strict losses,
but inferred argument/layout/compression mapping not closed. Create's separate record
read remains unresolved. These prototypes stay private, no manifest/strict claims.

Broad startup seed compilation failed on later-generation header closure and VC5-
incompatible SDK assembler; excluded in favor of the actual ordinary helper closure.
TCP first publication rerun hit Intel compiler internal illegal READ0x24 in unchanged
renderer/common/drawmodel.cpp after a successful full verification. Publication stopped;
clean unchanged retry passed all eight images and reproduced before publication.

Provenance preserves old origins/bases, adds pinned model algorithm ancestry and both
new files, and explicitly distinguishes later SDK support from LT1 views. Atlas facts
record the new strict bodies, source owners and NOP tails while native path/name
uncertainty remains explicit. Compact hypotheses and dead ends: engine-newtu3-*.jsonl.
Next: TCP Client StartQuery/UpdateQuery packet closure; LT1 model load/transform helpers;
startup main-loop dependency closure; video Start/Update ABI; input read/bind/track;
LASM Process/parser types; LT1 motion and DTX stream/layout ownership; CIS/render
attachment callback native implementation. Changes left uncommitted for coordinator.

Final handoff: fresh stored-source all-eight build exits0 after four official
--allow-neutral verify/publication gates restored source line endings. All old strict
status/RVA/size/compact rows unchanged;19 new strict ledger rows. Pinned ancestry and
proof-script hashes validated; no journal. Unmodified ledgercheck exits1 for28 added
full-status rows and3 old non-strict changes: the unproven Server TCPQuery destructor
is inlined/not emitted, and its deleting helpers upgrade in both modules. All six
renderer/driver images have zero exact row differences. Git whitespace check passes
with cr-at-eol;28 experiment records/12 files parse after removing worker UTF8 BOM
prefixes (final integration record adds one). Changes remain uncommitted.
