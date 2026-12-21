# Blood II native portability assessment

The scan and Windows x64 syntax probe cover 218 unique reconstructed translation units and 246 released game translation units. The most consequential work is replacing the Win32 renderer, audio, input and transport boundaries, then separating native objects from 32-bit file records, IDs and plugin layouts. Some historical backends already parse on x64 because the Windows SDK still supplies their declarations.

Status: assessment of 2026-12-21, before any port work. The per-unit table is
[units.tsv](../recon/knowledge/portability/units.tsv). The line-level leads, compiler diagnostics and probe scripts are private
working files and were not published (42 MB); the probe settings below are enough to repeat them. Line numbers refer to
revision `246940dc2`; paths are translated to the current tree. No portable code is started here.

## Coverage and reading the results

- `units.tsv` assigns one category to each reconstructed source. Its image column preserves manifest membership, including sources with functions marked absent from an image. Engine and renderer source reused by other images is counted once. The renderer manifest has 82 entries for 78 paths, including separate object configurations for the same source. The driver fragments have 14 entries, three under the shared libraries.
- The compile probe has 426 primary reconstruction checks with 267 passes and 248 primary game checks with 208 passes. Thirteen follow-up checks bring the total to 687. The first-error fields record emitted diagnostics. A fatal include stops parsing at that point, and the number of errors is a diagnostic count rather than a count of fixes. 
- The findings list is a line-level inventory of portability leads. A line may have multiple categories. The scan covers the released game headers, compiler-observed checkout headers, and additional literal includes resolvable in the measured include contexts. Windows toolchain headers were inventoried by compiler include trace and diagnosed separately. The scanner records candidate casts, shifts, global construction, path strings and old for-scope patterns for review.
- The game totals use top-level source modules. Main game checks use the released projects' base Release defines and include paths where the .dsp lists the unit. The 12 unlisted sources get a separately marked inferred include context. Shared sources listed in more than one project are compiled in each of those project contexts. `ClientRes` is a resource project with no C/C++ units in this tree.

## Toolchain and diagnostic limits

- Installed MSVC found with `vswhere` includes VS 2022 toolset 14.44.35207 and VS 2026 toolset 14.50.35717. The latter reports compiler 19.50.35728 for x64. Installed LLVM Clang 23.1.7 under `C:/tools` ran the checks against that toolset's headers and Windows SDK 10.0.26100.0. PATH also has MSYS2 MinGW GCC/G++ 12.2.0 for `x86_64-w64-mingw32`. Zig was not located on PATH or in the checked compiler roots. `wsl.exe` exists but distro enumeration returned access denied, so Linux compiler availability was unverified.
- The probe uses `-fsyntax-only`, `--target=x86_64-pc-windows-msvc`, C++14 or C89, MS compatibility and extensions, and delayed template parsing. It keeps manifest defines, include ordering and explicit DirectX SDK paths. It downgrades writable literals and invalid token pasting to warnings. In particular `src/engine/public/basedefs_de.h:131` expands a handle-declaration macro that pastes punctuation onto an identifier. A syntax pass can still depend on that extension.
- The probe uses DX 6.1 for renderer manifests, DX 6 for driver manifests and the released game, plus the paths named by individual TUs. No private shim headers were needed. The modern Windows SDK lacks the `dplay.h` required by two engine configurations. A follow-up adds the installed DX 6 include directory after the standard headers. After that, project layout checks such as `src/engine/networking/DPlayDriver2.cpp:119` still fail. The engine's A–E decisions use both observations.
- Modern MFC headers were absent from the installed MSVC toolsets. Nine Blood2Serv TUs stop at `afxwin.h` in the primary pass. Follow-ups with the installed VC5 MFC and ATL headers expose an unsupported CPU branch in `afxv_cpu.h:14` and missing type specifiers in `afxwin1.inl:1027` and `:1029`. These 27 emitted historical SDK diagnostics are counted separately from game source diagnostics. Two unlisted `engineobjects.c` copies were also tried as C++ to test the mixed C/C++ header failure. The alternate mode still fails on incompatible declarations.
- Repository headers count as source diagnostics even when they are released SDK copies. This distinguishes the project declaration work from errors emitted by the installed legacy SDK. For example, `src/drivers/audio/dsndmgr/DSNDMGR.CPP:1452` and `:1588` access the old CRT's private `FILE::_file` member. The logs show remapped coordinates from the file's `#line` directives.
- Pointer-width warnings are separate from other 64-to-32 narrowing. The probe emitted 301 pointer-width warnings across 100 invocations, including repeat observations in shared headers and casts that encode small IDs in pointer-shaped fields. Inspect the expression and its consumers before interpreting a warning as loss of an address.

## Reconstruction decisions by subsystem

A is a direct shared-source candidate. B is shared logic that needs portable declarations or straightforward compatibility cleanup. C calls for a native implementation or a split with shared algorithms. D is an obsolete platform backend. E is historical-only code to exclude from the portable runtime. A and B are source-sharing estimates. C through E apply to the role of the TU even when parts of its code are reusable.

| Subsystem | A | B | C | D | E | Total |
|---|---:|---:|---:|---:|---:|---:|
| Engine audio | 0 | 2 | 0 | 5 | 0 | 7 |
| Engine files and formats | 0 | 8 | 3 | 0 | 0 | 11 |
| Engine networking | 0 | 8 | 0 | 2 | 0 | 10 |
| Engine objects and models | 0 | 19 | 8 | 0 | 0 | 27 |
| Engine platform | 0 | 1 | 4 | 6 | 0 | 11 |
| Other engine runtime | 1 | 27 | 4 | 0 | 0 | 32 |
| Renderer common | 0 | 6 | 6 | 2 | 3 | 17 |
| Renderer D3D | 1 | 4 | 29 | 13 | 0 | 47 |
| Renderer software | 1 | 3 | 6 | 1 | 1 | 12 |
| SoftSound driver | 0 | 0 | 0 | 8 | 0 | 8 |
| IMA driver | 0 | 0 | 0 | 3 | 0 | 3 |
| AppHeaders | 0 | 1 | 0 | 0 | 1 | 2 |
| BareList | 0 | 1 | 0 | 0 | 0 | 1 |
| DHashTable | 0 | 1 | 0 | 0 | 0 | 1 |
| Packet | 0 | 0 | 1 | 0 | 0 | 1 |
| RateTracker | 0 | 1 | 0 | 0 | 0 | 1 |
| RezMgr | 0 | 6 | 1 | 0 | 0 | 7 |
| StdLith | 1 | 5 | 0 | 0 | 0 | 6 |
| LTGUI | 0 | 14 | 0 | 0 | 0 | 14 |
| **Total** | **4** | **107** | **62** | **40** | **5** | **218** |

- **Engine core.** Keep object and server rules, local transport, file-transfer logic, math and resource handling where they can use native headers. Replace private offset views where the TU relies on them. `src/engine/models/animtracker.cpp:54–56` requires `AnimTracker` at 0x44, `ModelAnim` at 0x74 and `AnimKeyFrame` at 0x2c despite their pointer and callback fields. All three size checks fail on x64. `src/engine/server/servermgr_lt1.h:264` requires `SObjData` at 0x4c, and `:907–916` fixes numerous offsets of `CServerMgr`. `src/engine/networking/netmgr_lt1.h:255` requires `CNetMgr` at 0xd4. Shared headers cause those failures to recur in unrelated TUs.
- **Platform and networking.** SDL3 can own window, events, input and clocks. `src/engine/client/client.cpp:212` creates the Win32 window, `src/engine/input/input.cpp:820` creates DirectInput, and `src/engine/platform/win32/timemgr.cpp:18` uses WinMM. Replace DirectPlay session transport and Winsock calls behind a portable transport and discovery interface. `src/engine/networking/DPlayDriver2.cpp:613` calls `DirectPlayCreate`. `src/engine/networking/tcpdriver.cpp:416–433` takes an `int` socket and passes it to Winsock. Keep the transport's native socket type through its adapter.
- **Audio and video.** Use a portable mixer, stream scheduler, codec layer and SDL3 audio output. `src/drivers/audio/dsndmgr/DSNDMGR.CPP` calls `DirectSoundCreate` at its original diagnostic coordinate 1267. `src/drivers/music/imamgr/ImaMgr.cpp:46–52` loads IMRT25 and resolves x86 stdcall-decorated exports. Preserve track sequencing and streaming semantics through new services. `src/engine/platform/win32/de_video.cpp:70–75` binds Smacker and its Miles sound hook. SDL3 supplies audio output, while legacy media decoding and sequencing need their own implementations or libraries.
- **Renderer.** Retain clipping, transforms, quaternion/pose math, visibility traversal, light sampling and useful software raster maths where they can be expressed in native scene types. Rework legacy draw queues and fixed-function rendering around explicit render passes and resources. `src/renderer/common/common_init.cpp:399` and `src/renderer/d3d/d3d_init.cpp:487` call DirectDraw. `src/renderer/d3d/d3d_lightmap_pages.cpp:326–334` couples the atlas to DirectDraw surfaces and a D3D texture interface. The portable atlas can keep placement and lightmap math with new upload/storage code. Old renderer export shims, artificial out-of-line copies of header functions and software slot stubs belong to the historical targets.
- **Libraries and GUI.** Share list, hash, rate and GUI behaviour through native handles and headers. Both LTGUI configurations parsed for all 14 units. `src/libraries/ltguimgr/LTGUIEditCtrl.cpp:269` handles a Win32 virtual key and `src/libraries/ltguimgr/CoolFont.cpp:467–468` reads native shorts from font data. Adapt events and surface/font operations at the GUI boundary and preserve the font byte format. BareList parses but imports a packing pragma from `src/libraries/barelist/BareList.h:20`.

## Exact width and layout boundaries

| Structure or API | Evidence and consequence |
|---|---|
| `VisitPVSRequest::m_Unk_04` | `src/engine/server/ServerMgr.cpp:2194` declares a `DDWORD`. At `:2332` it receives a cast of `m_pWorldBsp`, a real pointer. Make it a typed native field and update the producer and consumer together. |
| `CPacket::ReadPointer` and `WritePointer` | `src/engine/networking/packet.h:167` and `:177` encode pointers through a `DDWORD` field in the packet stream. Use explicit IDs if the transfer crosses a persistent or network boundary. Audit whether these historical inline helpers are needed before implementing native alternatives. |
| `DLink::m_pData`, sound handles and sample user data | `src/engine/server/servermgr_lt1.h:69–70` stores a DWORD ID in a pointer slot. `src/engine/audio/SoundInstance.cpp:513–515` indexes the object map using a sound handle narrowed to WORD. These uses need typed ID paths. Contrast the real pointer to a `CSample` sent to Miles as `S32` in `SoundMgr.cpp:684`, and the `CSoundInstance` pointer at `:1404`. Replace those callback-data slots with native context or IDs. |
| BSP leaf polygon references | `src/engine/world/de_mainworld.cpp:492` puts a disk polygon index in `m_Polies[k]` as a pointer, then `:666–667` extracts the index and replaces it with a real `WorldPoly*`. Keep decode indices separate until the graph is resolved. |
| `DDWORD`, `HPOLY`, `DGUID` and `SOCKET` | `src/engine/public/basetypes_de.h:20–37` uses `unsigned long` for `DDWORD`, `HPOLY` and `DGUID::a`. Windows x64 keeps `long` and Windows `DWORD` at 32 bits. LP64 Linux/macOS widen `long` to 64 bits. Use fixed-width format and ID types. Native pointer-sized handles and Winsock sockets have different width requirements. |
| `SpriteLightTable`, `Node`, `OursParticle`, `OursParticleSystemView` | The x64 renderer tests fail the historical assertions at `src/renderer/common/lt1_light_grid.h:18–20`, `lt1_segment_query.h:21–22` and `lt1_particle.h:36–47`. These enforce a 0x48 light table, a 0x34 node with child pointers at 0x2c, and a 0x30 particle with position at 0x1c. Use native scene types for renderer data. |
| `LT1RenderStruct`, `LT1SceneDesc`, `LT1RMode`, `LT1BlitRequest` | `src/renderer/common/lt1_port_abi.h:39–120` and `:148–190` document the old plugin boundary, including the 0x110 callback table, 0xf0 scene record, 0x1a4 mode record and 0x14 blit record. `src/engine/modules/bindmgr.cpp:28–94` loads modules and resolves entry points, and the render host resolves `RenderDLLSetup`. Rebuild all sides of that interface together or use an explicit native API. |
| REZ `FileMainHeaderStruct`, `FileDirEntryDirHeader`, `FileDirEntryRezHeader` and `FileDirEntryHeader` | `src/libraries/rezmgr/rezmgr.cpp:28–83` uses pack(1), two 60-byte strings and 32-bit fields for the main header. Reads at `:1285` and `:1395` and writes at `:1760` use `sizeof(Header)`. Directory and resource fields are written individually at `:1815–1855` using each field's size. Encode widths, little-endian order and reserved bytes explicitly. |
| DTX `DtxHeader`, `SectionHeader` and `DtxPaletteBlock` | Defined in `src/engine/rendering/dtxmgr.cpp:23–60`, and read at `:139`, `:147` and `:168` via the `sizeof` stream macro in `src/engine/public/dstream.h:7`. Keep record decoding separate from native mip and texture structures. Apply the same rule to saved games, demos, worlds, messages, WAV and screenshots where the scan finds native reads or writes. |

## Source cleanup that syntax success can hide

- The Windows path probe found real include-case errors, for example `src/drivers/audio/softsound/softsound.cpp:32` spells `DSMStrm.h` as `dsmstrm.h`. Correct include paths and define virtual archive name, OS path, and case-normalization policies independently. Verify on case-sensitive storage.
- `src/engine/server/serverde_impl.cpp:288–291` treats a character array as a float through a typed dereference. The scan also finds word/float type-punning in the world and script code. Audit alignment and the C++ object model, and use explicit byte reads or defined bit copies. Shift matches are leads. Review the byte order of packet, resource and native-size stream operations against format fixtures.
- `src/engine/client/client.cpp:88–91` and `src/renderer/common/common_draw.cpp:549–552` change the x87 control word. Preserve the observed rounding/conversion semantics in portable math and test representative rendering and movement results on both architectures. Syntax-only Clang parsing provides no instruction or floating-point equivalence result.
- `src/drivers/audio/softsound/softsound.cpp:41–42` and `src/drivers/music/ima/ima.cpp:31–32` construct driver objects at global scope. Put equivalent native lifetimes under explicit startup and shutdown ownership. Cross-TU order is a review item. No active SEH construct was found by the literal scan in scoped sources. Macro-expanded SEH and the exact consequences of x86 convention changes were outside the probe.

## Released game sources by module

| Source directory | C/C++ TUs | Headers | Release checks passed / attempted | Portability implications |
|---|---:|---:|---:|---|
| AppHeaders | 2 | 29 | 1 / 2 | Native client/server declarations, conventions and export boundary. Legacy C copy needs separate treatment. |
| Blood2Serv | 9 | 11 | 0 / 9 | Win32/MFC launcher and server discovery UI. Replace the launcher shell and keep server configuration logic. |
| ClientRes | 0 | 0 | 0 / 0 | Resource project. Handle resources separately in the native build. |
| ClientShellDLL | 95 | 101 | 81 / 95 | Share gameplay and UI behaviour. Adapt the client interface, desktop and input calls, paths, fonts, sound and session UI. |
| Misc | 0 | 42 | 0 / 0 | Headers and libraries used across projects. Build available shared library source with portable declarations. |
| ObjectDLL | 138 | 160 | 122 / 138 | Share object/gameplay rules and rebuild class registration, object handles and save/message interfaces against native engine APIs. |
| Shared | 2 | 13 | 4 / 4 | Shared definitions and logic have a good starting syntax baseline. Check shared record widths and game protocol data. |
| **Total** | **246** | **356** | **208 / 248** | |

## Recommended native build layout

1. Add a separate CMake entry point with explicit source lists for shared core, formats, world/model math, renderer frontend, runtime UI and the rebuilt game modules. Keep architecture-neutral interfaces and native types in shared headers. Consume the measured historical layouts as format evidence where needed.
2. Select implementation targets in CMake. Use SDL3 for common window, input, event, timer and audio device services, and a renderer backend using SDL GPU or another chosen graphics API. Group OS-specific sockets, filesystem and module-loader implementations in their own targets. Shared code has no `#ifdef PORTABLE` or `#ifdef SDL3` branches.
3. Use fixed-width little-endian codec types and explicit IDs at external boundaries. Use native pointer types internally. If native plugins are required, define a versioned callback table and ownership rules, and build engine and plugins for the same architecture. Static registration is another option for the native game modules.
4. Exercise codecs against real file fixtures and test layout, rounding, input, audio timing and client/server behaviour on the intended platforms as those targets come online.

## Outside this assessment

No native Linux, macOS or ARM64 compiler runs, strict modern C++ mode, or x64 MSVC/GCC cross-checks. No linking, assembly/code generation, game execution, precision comparison, asset/protocol round-trip, or backend conformance check. Only the released base game project configs were tried. Resource compilers, proprietary library binaries, game add-on/demo configurations and sources outside the named scope were excluded. Missing manifest include directories were passed through as listed, and fatal errors can hide downstream diagnostics. No strict reconstruction build or verification gate ran.
