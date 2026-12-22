# Portability inventory

Assumptions in the matched source (VC5 and Intel C 3.0, x86) that a later port (x64, SDL3, modern compiler) must know about.
No port work is in the tree. `portability.tsv` holds the same entries in machine-readable form. Paths are relative to `src/`.
"x64" means 64-bit pointers (LLP64); "LP64" also means a 64-bit `long` (Linux, macOS); "CC" is another compiler; "CPU" is a non-x86 target.

Method: source searches, reading the code at the hits, and a `clang-cl -fsyntax-only` probe (x86 and x64 targets) used to find
truncating casts and unset reads. A syntax probe is not a build or behaviour test, and not every translation unit parsed cleanly, so an absent entry is not proof of absence.
Per-unit portability categories (A to E) remain in `recon/knowledge/portability/units.tsv`.

## Summary by risk

**1. Stops or corrupts an x64 build.** Pointers in 32-bit fields (message helper, sound handles, link ids, world BSP, leaf polygon lists);
a 12-byte `DLink` offset; hard-coded object, model and bank sizes; renderer reads at raw byte offsets; asserted 32-bit layouts.

**2. Breaks data compatibility (files, saves, network).** `DDWORD`/`DWORD` is `unsigned long` and appears in file and packet layouts; rotation
decompression needs signed `char`; structs are read whole with `sizeof`; unaligned access; little-endian throughout.

**3. Memory safety that works by luck today.** Rider array off by one, script arrays off by one, unset file-name pointer, packet read past the end,
double release of a sound stream, fixed `vsprintf`/`strcat` buffers, 1000-entry warp and BSP stacks, writes into string literals (cheat codes).

**4. Behaviour drift.** x87 single precision (client only), round-to-nearest helper versus truncating casts, float-to-unsigned conversions, `rand`, operand order.

**5. Platform work.** Win32 window and file code, DirectDraw/Direct3D 6, DirectInput, DirectPlay, Miles, DirectMusic, GDI, MFC (server tool), inline asm.

Checked and found absent: `volatile`; `.asm` files; registry use in the engine; a proven order-of-evaluation dependence; a write to a string literal inside the engine.

## Pointer size

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/audio/SoundInstance.cpp: CSoundInstance::Init, Term | HSOUNDDE (pointer type) holds either a 16-bit sound id (indexes the object map, cast to WORD), 0xffff, or `this` | x64: truncation; id/pointer confusion | separate id and pointer; keep 16-bit ids on the wire |
| engine/client/shellnet.cpp: sound update handler | object id stored as HSOUNDDE | x64 | typed id field |
| engine/audio/SoundMgr.cpp: CSoundMgr (sample list handling) | pointers and ids pass through AIL user data (S32) and casts | x64: truncated pointers | audio backend with void* user data |
| engine/audio/SoundInstance.cpp: CSoundInstance 3D sample setup | CSoundBuffer* stored as S32 in AIL 3D user data and compared | x64 | same |
| engine/networking/packet.h: CPacket::ReadPointer/WritePointer | a pointer travels as DDWORD (used in-process, not real network data) | x64 | replace by handle table or uintptr_t; keep the wire form 32 bit |
| engine/networking/lmessage.cpp: LMessageImpl::GetHelper (m_pHelper) | LMessageHelper* kept in a DDWORD; set in ClientMgr.cpp and ServerMgr.cpp, used by every message | x64: crash on first message | real pointer type |
| engine/server/servermgr_lt1.h: GetLinkID, SetLinkID | a DWORD id lives in DLink::m_pData; allocated ids are kept as pointers (ServerMgr.cpp) | x64: casts need care | uintptr_t wrapper; never dereference |
| engine/server/ServerMgr.cpp: sm_IterateVisList | world BSP pointer stored in VisitPVSRequest DDWORD; the struct is declared three times (ServerMgr.cpp, s_client.cpp, world/visit_pvs.cpp) | x64: truncated; layout/ODR drift | one shared struct with a pointer member |
| engine/server/s_concommand.cpp: server console command state | CServerMgr* stored in a DDWORD field | x64 | pointer field |
| engine/world/de_mainworld.cpp: world BSP loader (leaf polygon lists) | 32-bit disk polygon index is stored in a pointer slot, then replaced by the pointer | x64: disk record is 4 bytes, slot 8 | read into uint32, then assign |
| engine/networking/tcpdriver.cpp: TCPDriver::GetQueryResults | query pointer stored in DGUID field a | x64 | side table |
| engine/effects/sprite.cpp: spr_Create | sprite pointer written at byte offset 8 of a DLink (assumes 12-byte DLink) | x64: DLink is 24 bytes, corrupts memory | use the named m_pData member |
| engine/effects/sprite.cpp: sprite frame table load | SharedTexture* stored as unsigned long (SpriteEntry m_Value); cast back in client/C_Util.cpp and cobject_wave.cpp | x64: truncated on LLP64 | typed pointer member |
| engine/console/consolecommands.cpp: sky texture console command | SharedTexture* stored in m_SoftSkyTextures DDWORD | x64 | pointer array |
| engine/effects/particlesystem.cpp: particle system texture setup | integer to pointer conversion of a 32-bit field | x64 | typed field |
| engine/core/lasm.cpp: lasm VM (push/call) | pointers live in 32-bit VM stack slots | x64: VM model is 32 bit | widen slots or replace the VM |
| renderer/common/visit_pvs.cpp: GetBacksideObjects, GetFrontsideObjects | stack overflow test compares pointers cast to int | x64: wrong result | compare pointers |
| renderer/d3d/d3d_model_core.cpp, d3d_model_backend.cpp, d3d_model_pose.cpp: model draw and pose | engine structures read through raw byte offsets (e.g. +0x38, +0x8c, +0xb0, +0xc8) with 4-byte pointer strides | x64: every offset after a pointer moves | replace by the real engine structs (shared headers) |
| renderer/d3d/d3d_world_gouraud.cpp, d3d_objectqueues.cpp, software/soft_objectqueues.cpp, common/common_draw.cpp: world/object queues | raw offsets into poly, object and RenderStruct (+0x10, +0x128, +0x140, +0xe0) | x64 | named fields |
| engine/objects/objectmgr.cpp: om_Init (sb_Init2 per object type) | hard-coded object sizes (0x128..0x1178) for struct banks | x64: objects larger than slots, heap overrun | sizeof of the real type |
| engine/models/model_construct.cpp: model loader | pointer tables sized count*4 (also <<2, <<6); ModelInit dalloc(0xfc) and memory accounting; strip triangle pointer array count*4 | x64: overrun | sizeof(*p); separate file count from memory size |
| engine/client/ClientMgr.cpp, core/lasm.cpp, effects/effects.cpp: init code | fixed allocation sizes for pointer-bearing records (FileIDInfo bank, SharedTexture 0x24, dalloc_z 0x40/0x70/0x108, packet new 0x5c) | x64 | sizeof |
| libraries/stdlith/struct_bank.cpp: sb_Init | element size rounded to 4, not to pointer alignment | x64/ARM: misaligned pointers | round to alignof(void*) |
| engine/public/serverobj_de.h, server_de.h: ClassDef_t, EngineMessageFn, ObjectMessageFn | long size fields, DDWORD returns and void* plus DDWORD message parameters in the game/engine ABI | x64: game module ABI changes; LP64: long is 8 | fixed-width ABI header; audit every DDWORD that carries a handle |

## Alignment and packing

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| libraries/rezmgr/rezmgr.cpp: FileMainHeaderStruct and directory records | #pragma pack(1) header; directory DWORDs read through unaligned pointers | CPU: ARM strict alignment; CC: pragma support | byte-wise readers |
| libraries/barelist/BareList.h: list node layout | packing pragma changes layout for includers | CC, x64 | keep the pragma scoped or remove with a new layout |
| engine/networking/packet.h: CPacket::ReadType/WriteType | unaligned *(T*)&m_Data[pos] access | CPU: fault or slow on strict-alignment targets; UB under sanitizers | memcpy |
| engine/core/lasm.cpp: vm_Number | float read from an unaligned code byte stream | CPU | memcpy |
| engine/rendering/dtxmgr.cpp: dtx_Create (SectionHeader) | struct with char[15]+char[10]+DDWORD read with sizeof (3 padding bytes, size 32) | CC with different padding; LP64 size 40 | explicit field reads |
| renderer/common/r_common.h, tools/renderer_trace/abi_check.cpp and about 250 size/offset asserts in engine and renderer: compile-time layout checks | 32-bit offsets of engine/renderer shared structs are asserted (clientmgr_lt1.h, servermgr_lt1.h, netmgr_lt1.h, de_mainworld.cpp, ...) | x64: these stop the build (useful map of assumptions) | keep as a 32-bit-only check; port replaces raw views |

## Aliasing and type punning

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| renderer/d3d/d3d_worldpoly_singlepass.cpp, d3d_world_lightmap_dualpass.cpp, d3d_world_material.cpp: lightmap setup | colour struct read as uint32 (*(uint32*)&g_GlobalLightScaleColor) | CC: strict aliasing; CPU: byte order | memcpy or explicit packing |
| renderer/d3d/d3d_extra_consolevars.cpp, d3d_sky_objects.cpp: fog state setup | float cvar bits passed to SetRenderState through *(DWORD*)& | CC: aliasing | bit_cast/memcpy |
| renderer/d3d/d3d_extra_consolevars.cpp, d3d_init.cpp, renderer/common/common_stuff.cpp: g_CV_MipmapBias | integer cvar holds float bits, read as *(float*)& | CC, x64 (long) | float cvar type |
| engine/core/lasm.cpp: lasm_PushFloat | float/unsigned long punning and union | CC, LP64 | memcpy, uint32 |
| engine/public (DVector.h) and users of DRotation: VEC_INDEX, quat functions | vector/rotation struct used as float array ((float*)&v)[i]; quaternion = DVector + spin | CC: aliasing, padding | array union or accessors |
| engine/core/impl_common.cpp: DMatrix indexing | m[i>>2][i&3] over the matrix | CC: optimiser may assume in-row index (already in range) | fine; keep index below 16 |
| engine/world/de_mainworld.cpp: light grid load | DRGBColor read as *(DDWORD*) | CC, CPU byte order; LP64 reads 8 bytes | uint32 and memcpy |
| libraries/rezmgr/rezmgr.cpp: CRezDir directory read | char buffer read as *(DWORD*) | CC, CPU, LP64 | memcpy uint32 |
| engine/core/dhashtable.cpp: hs_GetCode_2ByteNumber | key bytes read as *(unsigned short*) | CPU alignment/byte order | memcpy |
| engine/server/serverde_impl.cpp, server/servermgr_lt1.h: property accessors PROP_VEC/FLOAT/BOOL | char m_String[] viewed as DVector, float, DBOOL, DRotation | CC aliasing | union or memcpy |
| renderer/common/world_visibility.cpp: view clip planes | (float*)&m_ClipPlanes[0] walks planes as floats | CC, layout | index the struct |

## Integer shifts and fixed point

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| renderer/software/soft_extra.cpp, soft_polyraster.cpp: g_nShiftTable | log2 table of 1<<14 entries indexed by textureWidth*4: widths must be powers of two below 4096 | any: out of range for larger textures | bounds check or bit scan |
| renderer/software/soft_gradients_perspective.cpp, soft_gradients_affine.cpp: FloatToFixed16_16 | 16.16 fixed point returned as long | LP64: 64-bit value in 32-bit arithmetic | int32_t |

## Signedness and overflow

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/core/impl_common.cpp, impl_common.h: ic_UncompressRotation, CompRot | plain char bytes tested with <0 to decode sign | CPU: ARM/PPC char is unsigned, rotations decode wrong (network) | signed char / int8_t |
| engine/core/impl_common.cpp: ic_ReadYRotation | (float)(char)ReadByte expects signed char | CPU: unsigned char | int8_t |
| engine/core/dhashtable.cpp: hs_GetCode_StringNoCase, Raw | (DDWORD)char * i sign-extends high bytes; wraps | CPU: different bucket order (iteration order) | use unsigned char only if order does not matter |
| engine/filesystem/client_filemgr.cpp: file name hash | same char-signedness hash, modulo table size | CPU, non-ASCII names | fixed signedness |
| engine/client, objects/objectmgr.cpp, server/server_extradata.cpp: ctype calls | char passed to toupper-style tables (negative index) | any non-MSVC CRT: UB for bytes >= 0x80 | cast to unsigned char |
| renderer/software/soft_spans.cpp, soft_rasterize_poly.cpp: r_DrawFRW, step setup | float*4294901760.0f and float*65536*65535 converted to uint32, may be negative or out of range | CPU: ARM saturates, x86 wraps; UB | convert through int64 |
| engine/core/timemgr.cpp, platform/win32/counter.cpp: time_GetTime, cnt_* | float seconds from a ms tick lose precision with uptime; only low 32 bits of the QPC frequency returned | any: long uptime, GHz timers | double / uint64 |

## Order of evaluation

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/server/serverde_impl.cpp and random users: IntRandom, rand()/RAND_MAX | no order dependence found; depends on the MSVC rand sequence, RAND_MAX 32767, and max-min+1 non-zero | CC/CRT: different sequences; large RAND_MAX changes float scaling rounding | own LCG if demos must replay; check divisor |

## Uninitialised reads

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/networking/packet.h: CPacket::ReadType | returns an unset value when the read passes the end | any: random data from short packets | return 0 and set the error |
| engine/filesystem/client_filemgr.cpp: server file lookup by FileRef | file name pointer unassigned on cache miss or type mismatch of FILE_SERVERFILE (original bug) | any optimiser: crash | return NULL |
| engine/objects/game_serialize.cpp: sm_CreateNextObject | writes curTime to the stream instead of reading it; variable stays unset (original) | any; also shifts the load stream semantics | fix as a read, keep the byte position |
| engine/server/SoundTrack.cpp: CSoundTrack::Init | pObj read uninitialised when the sound is not attached | any | initialise to NULL |
| drivers/music/imamgr/ImaMgr.cpp: CImaMgr::LoadMotif | pMotif unset when list empty and style lacks the motif | any | initialise |
| engine/audio/SoundMgr.cpp: 3D provider enumeration | hDigDriver closed although open may not have run | any | initialise and test |
| renderer/d3d/d3d_model_backend.cpp: model shadow light loop | scales pointVectorsStorage[i] while writing [acceptedCount]; after a skipped light it reads stale stack entries (original) | CC: values differ, maybe NaN | use one index |
| renderer/software/soft_triangles.cpp: edge delta setup | DeltaU/DeltaV stale when WidthMod reaches 0; value only added after the last pixel | CC: sanitizer report only | initialise |
| engine/client/client.cpp: WinMain launch.dll path | nArgs depends on the launch DLL setting it | any | initialise to 0 |
| game/ClientShellDLL/SurfaceFragmentFX.cpp: fragment sprite selection | spriteFile unset for surface case 2 | any | default sprite or skip |
| game/ObjectDLL/Door.cpp: door wave speed | fNewSpeed unset for an unknown wave type | any: only bad data | default to fSpeed |
| libraries/ltguimgr: LTGUIOnOffCtrl constructor | m_pbValue not initialised by the constructor | any | initialise |
| engine/objects/objectmgr.cpp, rendering/dtxmgr.cpp: object and texture creation | some fields (+0x140 vtable slot, unknown DTX field) are never set; SceneDesc has a stale field | any: only if read later | zero initialise |

## Use after free and object lifetime

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/audio/SoundBuffer.cpp: streaming buffer init failure paths | stream released but pointer kept; Term may release again (original) | any: heap corruption | null after release |
| drivers/audio/dsndmgr/DSMStrmThread.cpp: CDirectSoundMgrStreamThread::Init | failure path leaves a critical section never entered (original bug) | CC/OS: non-Windows mutex aborts | RAII lock |
| engine client and server message helpers, sound streams, CRezMgr: delete sites | polymorphic classes with non-virtual destructors are deleted (CImaNotifySink, CMoveAbstract, CL/SLMessageHelper, CSoundStream...) | CC: UB only if subclassed | virtual destructors |
| game/ClientShellDLL/NewStatusBar.cpp: stat drawing | new char[] freed with scalar delete (original) | CC: allocator mismatch | delete[] |
| engine/audio/SoundInstance.cpp: SoundInstanceEndOfSample | audio-thread callback keeps a pointer and sets flags on an object the main thread may release | any backend with real threads | queue events, lock |

## Buffer limits

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/physics/MoveObject.cpp: move with standing objects (two sites) | startPosInfo[32] filled while index < 32 before increment: 33rd rider writes index 32 | any: stack overrun | test index < 31 |
| game/ObjectDLL/Script.cpp: Script constructor, destructor | loops to MAX_MOVEOBJS+1 over arrays of MAX_MOVEOBJS (original) | any: overwrites neighbours | loop to MAX_MOVEOBJS |
| engine/client/clientde_impl_sys.cpp: InternalWarpSurfaceToSurface | two 1000-row warp tables on the stack; destination taller than 1000 overruns | high resolutions | size by destination height |
| renderer/d3d/d3d_worldmodel_queues.cpp, d3d_world_light_add.cpp, software/soft_light.cpp: BSP traversal | 1000-entry node stacks, unchecked | large custom maps | dynamic stack |
| renderer/d3d/d3d_sky_objects.cpp: sky BSP walk | 500-entry stack | large sky worlds | same |
| renderer/d3d (vertex arrays): world/particle drawing | fixed local vertex arrays (30, 80, 128*4) | data with larger polygons | check counts |
| engine/console/console.cpp, concommand.cpp, core/lasm.cpp, client/clientde_impl.cpp, server/serverde_impl.cpp: print functions | vsprintf into char[256] or char[500] | any: long messages from game code or network | vsnprintf |
| engine/console/consolecommands.cpp: con_ServerCommand, world name | sprintf/strcat into 300 and 500 byte buffers | any: long console input | bounded formatting |
| engine/input/input.cpp: binding save | strcat into fixed string, then fprintf(fp, str) with data as format | any: % in names, long lists | fputs, bounded append |
| engine/client/client.cpp: WinMain argument copy | argv copied into argBuffer for all __argc with no count check | long command line | clamp argc |
| engine/networking/packet.h: MAX_PACKET_LEN 1024 | all messages fit one packet buffer | larger game messages are cut or fail | keep for protocol compatibility |
| engine strings: str_FormatString, rezmgr sExt[5], server_extradata, tcpdriver: string handling | fixed buffers with strcpy/strcat (5000 byte format buffer, 4 char extensions) | long names, long extensions | bounded strings |

## Floating point

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/client/client.cpp: StartClient | sets x87 to single precision for the process (client only; a dedicated server keeps the CRT default) | x64/SSE: no control word; double intermediates change results; client and dedicated server differ already | use float math, /fp:precise; do not expect bit equality |
| renderer/common/common_draw.cpp: d3d_SetFPState | sets single precision every frame | SSE: drop | remove with x87 |
| renderer/common/r_common.h: RoundFloatToInt | fld/fistp: rounds to nearest-even, not truncate | CC without MSVC asm; (int) cast is not equivalent | lrintf |
| renderer/d3d/d3d_worldpoly_singlepass.cpp, lt1_light_grid_sample.h, d3d_model_core.cpp: float to colour/int | truncating casts, including (uint8)(int) narrowing; negative or large values wrap | CPU: ARM conversion saturates | clamp explicitly |
| engine/physics/MoveObject.cpp, value cvars: collision and option tests | exact float equality (== 0.0f, == 1.0f) computed under x87 rules | SSE: branches may differ by one ulp | epsilon where a behaviour difference appears |
| engine simulation (physics, prediction): summation order | float results depend on operand order and x87 register spills of the old compiler | CC /fp:fast or vectorising: drift between client prediction and server | /fp:precise, no reassociation |

## Calling conventions and function pointers

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/audio/mss.h, platform/win32/de_video.cpp: AIL_* and Smacker imports | __stdcall imports and decorated names (_SmackOpen@12) resolved by GetProcAddress | x64, other OS | replace middleware |
| engine/rendering/render.cpp, modules (bindmgr, classbind, shellbind), drivers loaders: module entry points | DLL exports looked up by name and cast | other OS: dlsym, symbol names; x64 ABI | one typed loader, static linking where possible |
| engine/rendering/render.cpp: pal_ForEachPalette with r_DeletePalette | callback cast to a different signature | CC with CFI, WASM; x64 tolerates | matching adapter |
| engine/objects/objectmgr.cpp, networking/ftclient.cpp, client/clientde_impl_sys.cpp: function tables | untyped function pointers (m_Fn0.., m_Fn10, DrawFn tables) cast at call site | CC CFI; x64 argument widths | typed tables |
| engine/core/CSBase.cpp, lmessage.cpp, stringmgr: WriteHStringArgList, str_FormatString | va_list passed by pointer and to FormatMessage | x64/SysV: va_list is an array type, reuse needs va_copy | va_copy; own formatter |

## Vtables and module ABI

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/public (client_de.h, server_de.h): ClientDE/ServerDE | function-pointer tables filled by the engine and called by game modules; order and signatures are the ABI | CC: keep all modules on one header and compiler; x64 new ABI | rebuild game with engine; no 1998 binaries |
| engine/public (common_de.h, physics_lt.h, lmessage.h, dstream.h): virtual interfaces | virtual method order (MSVC groups overloads) shared across modules | CC: Itanium ABI differs (destructor slots, overloads) | same compiler for all modules |
| engine/public/engineobjects, cpp_engineobjects: ClassDef tables | C and C++ views of the same class records; engine constructs game objects by size | x64, CC | one description |
| renderer/common/r_common.h, tools/renderer_trace/abi_check.cpp, engine/rendering/render.cpp: RenderStruct | engine/renderer contract of fields and 34 callbacks at fixed offsets | x64 | shared real struct (see docs/renderer_modern_interface.md) |

## Old-compiler rules

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| renderer/software/soft_addpoly.cpp, engine/client/C_Util.cpp: r_AddPoly, cm_UpdateAnimations area | variable declared in for-init used after the loop | CC: ISO scope rules, clang/gcc error | declare before the loop (or /Zc:forScope-) |
| game/ClientShellDLL/NetInfo.cpp, SpecialFXList.cpp: player list, slot search | same for-scope extension | CC | same |
| libraries/stdlith/AbstractIO.cpp, renderer/common, console.cpp, DSndMgr: various | accepted only by old headers/compilers: throw with exceptions off, void* to typed pointer, iobuf _file, ambiguous abs | CC | small source fixes |
| game/ObjectDLL, ClientShellDLL, Shared: vector temporaries, includes | temporaries bound to non-const references, string literal to char*, includes of ../Misc paths that need scripts/mktree.py | CC | /permissive or fix; use mktree layout |
| whole tree: headers | include names differ in case from the files (DSMStrm.h, Helpers.h, packet.h, DVector.h...) | case-sensitive file systems | rename includes |

## Inline asm, pragmas, volatile

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| renderer/d3d/d3d_texture.cpp: d3d_ConvertTo16Bit | __asm pixel conversion loop | x64, CC: no inline asm | C loop |
| renderer/d3d/d3d_dynamic_lightmap.cpp: d3d_LightmapFixedMul | __asm imul, takes high dword | x64 | int64 multiply |
| renderer/d3d/d3d_panning_sky.cpp, d3d_world_lightmap_dualpass.cpp, common/r_common.h, engine/console/console.cpp: copy/fill helpers | __asm rep movsd/stosd/stosw | x64 | memcpy/memset/fill_n |
| engine/client/client.cpp, renderer/common/common_draw.cpp: FPU control word | __asm fstcw/fldcw | x64 | remove |
| engine/networking/LocalDriver.cpp, core/FullIntersectLine.cpp, renderer/common/common_draw.cpp: functions under #pragma optimize | optimisation switched off for matching; no volatile is used anywhere in engine code | none functionally; CC warnings | drop in the port |

## Threads

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/audio/SoundMgr.cpp: StreamingThreadProc, m_bStopThread | plain flag and one critical section; thread priority highest, 10 KB stack | other OS; optimiser may cache the flag if the lock is removed | atomic + condition variable |
| drivers/audio/dsndmgr/DSMStrmThread.cpp, engine/filesystem/de_file.cpp: stream thread, file trees | static and per-tree CRITICAL_SECTION | other OS | std::mutex |

## String literals

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| game/ClientShellDLL/MessageMgr.cpp: CCheatMgr::Decrypt (ENCRYPT_CHEATS) | decrypts cheat codes in place inside string literals | CC: literals are read-only (MSVC /Zc:strictStrings, GCC), access violation | char arrays |
| whole engine (tcpdriver, engine_vars, consolecommands, lasm, NetMgr, input...): char* from literals | several hundred literal to char* conversions; no write found in the engine | CC: ill-formed in C++11 | const char* |

## Win32 dependencies

| Place | Assumption | Breaks on | Treatment |
|---|---|---|---|
| engine/client/client.cpp: WinMain, MainWndProc | window, message loop, MessageBox, launch.dll, SetCurrentDirectory | other OS | SDL3 app |
| engine/platform/win32: dsys_interface, de_video, counter | COM init, LoadLibrary de_msg.dll, LoadString/FormatMessage, DirectDraw video, Smacker, QPC | other OS | platform layer |
| engine/input/input.cpp: DirectInput devices | custom data format with offsets index<<2; scan codes in saved bindings | other OS | SDL3 input with a key code map |
| engine/audio, drivers/audio, drivers/music: Miles, DirectSound, DirectMusic/IMA | Miles 3D/reverb providers, EAX, COM music | other OS, x64 (no 1998 libraries) | new audio and music backends |
| engine/networking/DPlayDriver2.cpp, tcpdriver.cpp: DirectPlay, Winsock (UDP despite the name) | DirectPlay sessions and Winsock types | x64/other OS: DirectPlay gone | keep UDP protocol, drop DirectPlay |
| renderer/d3d, renderer/software, renderer/common, engine/rendering: DirectDraw, Direct3D 6, DIB | display modes, surfaces, palettes, execute state | other OS; x64 | new renderer per docs/renderer_modern_interface.md |
| engine/client/text_mgr, libraries: GDI bitmaps and fonts, serial port code in rezmgr dprintf | GDI BITMAPINFO; outp port writes | other OS | drop or replace |
| engine/filesystem/client_filemgr.cpp, others: paths | backslashes, a hard-coded drive-letter cache directory, _findfirst, _strupr, case-insensitive names | other OS | path layer, case folding |
| game/ClientShellDLL, Blood2Serv: settings and server tool | Get/WritePrivateProfileString, MFC server application, _mbs* functions | other OS | own ini reader; console server |

## Serialised formats

All are little endian with 32-bit `long`.

| Format | Exact owner | Layout | Hazard | Treatment |
|---|---|---|---|---|
| Stream primitives | public/dstream.h STREAM_READ/WRITE, filesystem/dstream.cpp ReadString/WriteString | sizeof(variable) bytes, little endian; string = u16 length + bytes, no NUL | widths follow the variable type; DDWORD/DWORD is unsigned long (8 on LP64) | fixed-width types |
| World .dat (version 56) | world/de_mainworld.cpp world and BSP readers; server/S_Object.cpp and client loaders for objects | version, object-data pos, BSP pos, info string, extents; BSP: 8 unused dwords, flags, name, counts, boxes, translation, texture names, polys, planes (3 float + dist), surfaces, points (3 float), PBlock table (6-byte entries), nodes, leaves, portals; lightmaps; objects: count, u16 size, name, properties (type, flags, len, data) | index stored in pointer slots; DRGBColor as DDWORD; property data cast to float/vector/BOOL | explicit little-endian readers |
| Model .abc | models/model_construct.cpp (model_views_lt1.h) | field by field 1/2/4/12/0x1c bytes, strings, raw count*4 strip lengths | memory sizes computed from 32-bit sizes; 0x1c vertex/key records read whole | separate disk and memory records |
| Sprite .spr | effects/sprite.cpp spr_Create | u32 frames, frame rate, transparent, translucent, colour key (unsigned long), per frame u16 len + texture name | colour key 8 bytes on LP64; frame rate 0 divides by zero; counts over 1000 rejected | uint32; validate rate |
| Texture .dtx | rendering/dtxmgr.cpp DtxHeader, DtxPaletteBlock (0x408), SectionHeader | header read with sizeof: type, version, u16 w,h,mips,sections, flags, 3 extra; palette keys + 256 ARGB; sections char[15]+char[10]+u32 len; mips, alpha mask | long = 8 on LP64; struct padding; TextureData m_Mips[1] trailing array (stride 0x14) | explicit reads |
| REZ archive | libraries/rezmgr/rezmgr.cpp FileMainHeaderStruct, CRezDir | pack(1): CR LF, FileType[60], titles, EOF byte, 10 DWORDs, sorted flag; directory entries of DWORDs + NUL strings; resource type = reversed 4 characters in a DWORD | DWORD is unsigned long; unaligned; byte order; write side uses sizeof | uint32, memcpy, keep char order |
| Save game | objects/game_serialize.cpp sm_SaveObjects and sm_RestoreObjects; game modules via MID_SAVEOBJECT | version 1113, counts, times, portal flags, console vars, then per object: next/data offsets, class name, type, flags, position, scale, rotation (16), user flags, names, physics, model state, client name, packet + u16 CRC; -1 ends | widths of DDWORD/long; raw struct writes; curTime read bug; game message bytes depend on the game build | fixed-width, versioned; test with original saves |
| Network packets | networking/packet.h CPacket; lmessage.cpp; core/impl_common.cpp rotation/position compression; NetMgr.cpp | byte 0 = id (low 6 bits); little-endian raw scalars; lengths u16; floats raw; rotation 4 floats or 3/6 signed bytes; positions scaled by world extents; max 1024 | char signedness; alignment; DDWORD width; byte order | int8/uint16/uint32, memcpy |
| UDP handshake and file transfer | networking/tcpdriver.cpp, ftserv.cpp | raw DGUID in query/connect (port 27888), compared with memcmp; file transfer: u16 file id, u32 size, name | DGUID.a is unsigned long: 24 bytes on LP64, incompatible with old peers | uint32 GUID |
| Demo file | client/demo/DemoMgr.cpp | version DDWORD, 16 zero dwords, world name, two floats, 4-byte axis offsets, packets with sync byte | same width issues; replay needs same float behaviour | fixed-width |
| Huffman data | networking/Huffman.cpp | u16 node count; bits LSB first; 3-bit tail count in byte 0 | DWORD width | uint32 |
| WAV sound | audio/SoundData.cpp GetWaveInfo, SoundBuffer.cpp | mmio RIFF chunks, WAVEFORMATEX, 32-bit sizes read as DDWORD | Win32 mmio and struct; LP64 width | own RIFF reader |
| Character file (.b2c) | game/Shared/SharedDefs.h B2C (15 DDWORD); ClientShellDLL ConfigMgr, MenuCharacter | raw fread/fwrite of the struct | LP64 doubles the size | uint32 |
| Game option files | game/ClientShellDLL/Menu.cpp, StatusBar.cpp | u16 version, shorts, char[64], single bytes | byte order only | keep |
| GUI font data | libraries/ltguimgr CoolFont.cpp | native shorts from resource data | byte order | LE16 reads |

## Apparent original bugs

Found through source comments ("original bug", "as in the original", "sic") and this survey. The port decides to keep or fix each one;
matching builds must keep them.

| Place | Behaviour | Suggestion |
|---|---|---|
| drivers/audio/dsndmgr/DSMStrmThread.cpp: CDirectSoundMgrStreamThread::Init | leaves a critical section it never entered | fix |
| drivers/audio/softsound/voicemgr.cpp: voice slot search | a better victim goes into pLowSlot instead of pTypeSlot | keep (audible priority) or fix; low risk |
| drivers/music/ima/JukeBox.h: CPlayList::GetSong | song pointer passed by value, caller gets nothing | fix |
| drivers/music/imamgr/ImaMgr.cpp: LoadMotif | uninitialised motif returned | fix |
| engine/audio/SoundBuffer.cpp: stream buffer init | released stream stays set | fix |
| engine/objects/game_serialize.cpp: sm_CreateNextObject | writes curTime during restore | fix, keep stream position |
| engine/server/ClassMgr.cpp: InitExtraClassData | returns DE_ERROR on success; caller ignores it | fix or keep |
| engine/world/de_mainworld.cpp: world lightmap load | world-model lightmaps read into the original BSP | verify visually before changing |
| engine/server/SoundTrack.cpp: CSoundTrack::Init | uninitialised object pointer | fix |
| engine/filesystem/client_filemgr.cpp: server file lookup | unassigned file name on cache miss | fix |
| engine/core/CSBase.cpp: ReadFromMessageString | reports errors as ReadFromMessageWord | fix (text only) |
| engine/client/clientde_impl.cpp: error reports | copy-pasted function names in errors (SetObjectDims, OpenFile in GetPointShade) | fix (text only) |
| engine/modules/bindmgr.cpp: bm_GetInstanceHandle | error reported under the Set function name | fix (text only) |
| engine/physics/MoveObject.cpp: standing-object lists | one-past-end with more than 32 riders | fix |
| renderer/d3d/d3d_model_backend.cpp: shadow lights | stale stack entries used after a skipped light | fix; compare screenshots |
| libraries/ltguimgr: LTGUIFadeItemCtrl::Create | never stores bOwnSurfaces (surface leak) | fix |
| game/ObjectDLL/FlagObjects.cpp: flag team checks | m_nTeamID = 2 assigns inside a condition | decide by gameplay test |
| game/ObjectDLL/Script.cpp: constructor/destructor | loop one past MAX_MOVEOBJS | fix |
| game/ClientShellDLL/NewStatusBar.cpp: stat drawing | scalar delete of an array | fix |
| game/ClientShellDLL/ConfigMgr.cpp: config writing | %d used for unsigned long values | fix |
| game/ObjectDLL/ClientWarpGateSFX.cpp: particle setup | statements like wPS1.vOffset; are no-ops: the vectors are never set | fix after checking defaults |

## Recommended port layout

- A separate CMake project with targets for engine, renderer, platform (SDL3), audio and network; the historical VC5/Intel build stays unchanged.
- No `#ifdef PORTABLE` inside matched units; replace platform units and provide port headers for fixed-width types and shared structs.
- First steps: fixed-width integer types for every serialised layout; one real definition for each shared struct now read by offset; 32-bit layout asserts kept only for the matching build.
- Test data compatibility with original worlds, models, textures, REZ files and saves before changing any format.
