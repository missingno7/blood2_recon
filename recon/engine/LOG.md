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
