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

| TU (recon/engine/...) | original | Server.dll | Client.exe |
|---|---|---|---|
| DE/win/bindmgr.cpp | C:\proj\DE\winindmgr.cpp | 4 EXACT | 4 EXACT |
| DE/Shared/classbind.cpp | ours (classbind.cpp) | 8 EXACT (incl. folded empty hook) | 8 EXACT |
| DE/MiniServ/ClassMgr.cpp | C:\proj\DE\MiniServ\ClassMgr.cpp | 11 EXACT (incl. COMDATs sm_AllocateObjectOfClass, sb_Allocate) | 9 EXACT |
| DE/win/counter.cpp | ours | 8 EXACT (StartMicro folded into StartMS) | 7 EXACT |
| DE/Shared/CSBase.cpp | ours | 30 EXACT | 30 EXACT |
| DE/win/de_memory.cpp | ours (Jupiter: de_memory.cpp) | 7 EXACT, 2 NOT_LINKED | 9 EXACT |
| seeded dhashtable: dhashtable.cpp (+ DE/Shared/dhashtable.h) | ours (Jupiter: dhashtable.cpp) | 27 EXACT incl. static-init thunks | 27 EXACT |
| DE/Shared/dstream.cpp | ours | 2 EXACT (ReadString needs TU context: server_de.h) | 2 EXACT |
| DE/win/SoundData.cpp | C:\proj\DE\win\SoundData.cpp | 3 EXACT | 3 EXACT |
| DE/win/stringmgr.cpp | C:\proj\DE\win\stringmgr.cpp | 13 EXACT, 2 NOT_LINKED | 14 EXACT |
| StdLith/struct_bank.cpp | C:\proj\StdLith\struct_bank.cpp | 5 EXACT (/O2 /GX library) | 5 EXACT |
| StdLith/StringHolder.cpp | C:\proj\StdLith\StringHolder.cpp | 6 EXACT (incl. EH funclet) | 10 EXACT |
| StdLith/Helpers.cpp | StdLith | 4 EXACT | 4 EXACT |
| StdLith/AbstractIO.cpp | StdLith | 5 EXACT | 5 EXACT |
| StdLith/MemoryIO.cpp | StdLith | 9 EXACT (Write needs TU context: <windows.h>) | 10 EXACT |
| DE/Shared/conparse.cpp | ours (Jupiter: conparse.cpp) | 4 EXACT | 4 EXACT |
| DE/Shared/concommand.cpp | ours (Jupiter: concommand.cpp) | 18 EXACT, 1 NOT_LINKED | 18 EXACT |
| DE/win/server_interface.cpp | C:\proj\DE\win\server_interface.cpp | 36 EXACT (MyServerInterface, CreateServer/DeleteServer, static init) | not in Client.exe |
| DE/win/dsys_interface.cpp (+ appresource.h) | C:\proj\DE\win\dsys_interface.cpp | 10 EXACT + g_StringMap; dsi_OnReturnError folded (0x25cdb); dsi_Term strict since de_file | not in Client.exe (client has its own) |
| seeded defile: de_file.cpp (+ DE/win/de_file.h) | de_file.cpp (LT1; dir hypothesis) | 38 EXACT (df_*, Dos/Rez/BaseFileStream, banks + static init, ??_G x3 folded at 0x5b53, ErrorStatus folded at 0x2953f, df_Term at 0x25cdb) | 34 EXACT (df_Term 0x20b40, Write folded 0x1ec50) |
| DE/Shared/Huffman.cpp (+ Huffman.h) | C:\proj\DE\Shared\Huffman.cpp | 22 EXACT (no seed; incl. CMoArray<HNode>/<HBNode*> COMDATs, 4 folded); HNode::Load 30 bytes differ | 15 EXACT; HNode::Load, Encode, PopSmallest differ (context) |
| seeded managers (adopted): ServerMgr.cpp, NetMgr.cpp, S_Object_ids.cpp, C_Util.cpp, ClientMgr.cpp | C:\proj\DE\MiniServ / NewNet | 98 EXACT (managers seed pass) | 94 EXACT; sm_EndCachingFiles differs |
| seeded managers + engine strand: SoundTrack.cpp | C:\proj\DE\MiniServ\SoundTrack.cpp | 4 EXACT (Init, Update, SetSoundTrackChangeFlags inline, GetObject COMDAT) | Update EXACT; Init differs (x87 order) |
| seeded managers + engine strand: s_concommand.cpp | s_concommand.cpp (seed name) | 20 EXACT (sc_Alloc/Free, 10 con_* incl. PlayDemo/timedemo, sm_NewVar.., ServerIntersectSegment) | 19 EXACT (sc_Alloc/sc_Free folded with the client operator new/delete) |
| seeded managers + engine strand: interlink.cpp | interlink.cpp (seed name) | 5 EXACT (DisconnectLinks, BreakInterLinks, CreateInterLink, DoesLinkExist + sb_Allocate COMDAT) | 4 EXACT |
| seeded managers + engine strand: server_filemgr.cpp | server_filemgr.cpp (seed name) | 12 EXACT (sf_*, incl. sf_CloseFile, name ours) | 11 EXACT; sf_AddResources 11 bytes differ |
| seeded streamsim: streamsim.cpp (+ DE/win/streamsim.h) | streamsim.cpp (seed name) | 22 EXACT (SSFile, SSMemStream, streamsim_Open/MemStreamFromFile; Release()s, ErrorStatus, GetLen folded) | 21 EXACT; SSMemStream::Write 1 byte |
| seeded managers + engine strand: ServerMgr.cpp CServerMgr::Init / Term | C:\proj\DE\MiniServ\ServerMgr.cpp | 2 EXACT (1079 + 696 bytes) | 2 EXACT |
| seeded managers + engine strand: S_Net.cpp (partial) | C:\proj\DE\MiniServ\S_Net.cpp | 16 EXACT (connection notifications, HandleUnknownPacket, SendServerMessage, SendToClient, SendToClientsInWorld, CreateServerEvent, GetSoundFileIDInfoFlags, WriteEventToPacket, ProcessIncomingPackets, InitServerNetHandlers, 5 handlers); sm_AddOrQueueClientMessage 5 bytes (index operand order), OnClientUpdatePacket (register allocation) and OnMessagePacket (helper 0x1ec44 missing) unproven; FillPacketFromInfo, FillSoundTrackPacketFromInfo, FillInPlaysoundMessage not done | not registered |
| seeded packet: Packet.cpp | C:\proj\DE\NewNet\Packet.cpp | 24 EXACT + Append NOT_LINKED (adopted from the util seed pass; Insert copy IGNORED, kept copy 0xb6dd from another TU) | 19 EXACT; packet_Get, WriteRaw unproven |
| seeded rezmgr: rezmgr/rezhash/basehash/dprintf/rezfile/baselist/virtlist | C:\proj\Rezmgr, Lith | 120 EXACT + EH funclets (adopted from the RezMgr seed pass) | 121 EXACT + funclets |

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

## Unresolved (not strict, documented)
- Client.exe CClientMgr::BindSharedTextures (managers ClientMgr.cpp, 80 bytes) is CODEGEN_EQUIVALENT:
  its callee cm_OnTextureBound is identical-code folded at 0x20b40 with df_Term / con_ExhaustMemory,
  which are verified there; cm_OnTextureBound itself is not reconstructed, so its binding is flagged.
- Server.dll: nothing in the reconstructed TUs (all EXACT). The former residues CMemoryIO::Write and
  DStream::ReadString were the shipping Dynarray.h and TU context (see Toolchain facts).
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
