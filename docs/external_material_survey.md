# External material survey (LithTech 1.x / Blood II recovery)

Survey date: 2026-10-06. Machine-readable twin: `analysis/external_material.json` (same item ids).
Downloaded material lives under `assets/external/<short_name>/` (archives unmodified; hashes verified against the
publisher's listing where one exists). Anything marked "hypothesis" is unverified.

## 0. Bottom line

* No public source for the LithTech 1.0/1.5 engine (Client.exe, Server.dll, renderers, DE_Msg, ima, softsnd, Launch) exists in any
  official release. Monolith's own 1999 site said engine source was a licensee-only item ($250k licence, Wayback
  `lith.com/lithtech/licensing.asp` and `faq.asp`, 1999-10). Every Monolith public source drop (Shogo 2.1/2.2, Blood II, NOLF 1.003,
  AVP2 1.0.9.6) is game code + engine API headers + prebuilt libs.
* What we did find that helps most, in order of value:
  1. **`22-beta.zip` (Shogo v2.2 "Server Beta", server.dll built 1999-01-26)** - an official, public, **unoptimised debug build** of the LithTech 1.0
     Server.dll (MSVC debug CRT, NB10 PDB reference `C:\proj\DE\Build\Server\Debug\server.pdb`, ~60 original source paths and assertion strings).
     17 days older than Blood II 2.0's Server.dll (1999-02-12). No PDB, but the best single anchor for Server.dll reconstruction.
  2. **`ltsdk242.zip` (LithTech 1.0 SDK, "Build 24.2a", 12/30/98)** inside the LithTech FTP dump - engine binaries (Client.exe, server.dll, d3d.ren,
     soft.ren, softdib.ren, DE_Msg, ima, SoftSnd) built 1998-12-17, i.e. between Blood II 1.0 (1998-11-04) and 2.0 (1999-02-12); plus 29 API headers
     (older revisions of our AppHeaders) and sample game source. Binaries + headers only, no engine source.
  3. **`os_ltdev.zip` (LithTech/DirectEngine dev pack, May 1998)** - contains **debug builds of ima.dll, softsound.dll, cdaudio.dll** (with
     `C:\proj\de\build\ima\...` paths, `\proj\imamgr\ImaMgr.cpp`, MFC debug), plus Client.exe, d3dRender.dll, NullRender.dll, Processor.exe etc.
  4. **NOLF 1.003 source** contains `Shared/BareList.cpp` - the only public .cpp of one of our missing libs (BareList). Header is byte-identical to ours except one
     `#pragma comment(lib)` block. Same release has LT2-generation lithshared headers + StdLith/LTGUIMgr/GameSpyMgr `.lib` (Debug + Release).
  5. **AVP2 source 1.0.9.6** - lithshared headers + a full set of LT2-gen `.lib` (Debug + Release): StdLith (13 objs), lith, rezmgr, controlfilemgr, ltguimgr_LT2,
     GameSpy*, etc. **Debug StdLith.lib carries CodeView type/symbol data and original source paths** (`...\Temp_LT2\lithshared\stdlith\*.cpp`).
  6. Third-party/community, not downloaded: **`lemiur/AVP2-Reconstructed`** (byte-matching decompilation of AVP2 `lithtech.exe` 1.0.9.6, LT 2.2 Talon,
     with `src/lithshared/{stdlith,lith,rezmgr,controlfilemgr}` and ~4.5k matched engine functions + toolchain) - methodology and a structural reference only;
     different generation. `Five-Damned-Dollarz/LithTech-1-Renderer` (LT1 renderer interface RE).
  7. Jupiter-generation engine **source** (LithTech Jupiter Ex, "Enterprise Edition build 69") exists on GitHub (`jsj2008/lithtech`, 9150 files) - **provenance
     unverified** (claimed GPL release; not downloaded into assets). Contains `libs/stdlith`, `libs/lith`, `libs/ltmem`, `libs/LTGUIMgr`, `runtime/*`. It is two
     engine generations after B2, so only usable as a structural cross-reference.
* No Blood II PDB/MAP/debug build, no Blood II beta engine builds, no GameSpy 1998-99 source, no LithTech 1.5 SDK and no KISS Psycho Circus SDK were found.

## 1. Downloaded items (all under `assets/external/`)

Classification key: **official-mirror** = unmodified copy of a Monolith/publisher release hosted by a third party; **official-repack** = official content
re-archived/unpacked by a third party. SHA-256 in the JSON and below.

| id | local path | size | origin / source URL | date | LT gen | class | contents (concrete) |
|---|---|---:|---|---|---|---|---|
| shogo_src22_dd | `shogo_datadungeon/shogsrc22.zip` | 1,835,217 | https://archive.thedatadungeon.com/shogo_mobile_armor_division_1998/source/1999-03-11_v2.2_game_code/shogsrc22.zip (orig. `ftp://ftp.lith.com/pub/shogo/shogsrc22.zip`; size equals ModDB listing) | 1999-03-11 | 1.0 | official-mirror | InstallShield-3 package (`data.z` 1,278,521 B + setup files). Unpacked content = `shogo_src_ia` below. |
| shogo_src21_dd | `shogo_datadungeon/shogo_src-21.zip` | 1,933,768 | .../source/1998-12-12_v2.1_game_code/shogo_src-21.zip | 1998-12-12 | 1.0 | official-mirror | Same packaging, `data.z` 1,377,073 B. Older (v2.1) game code + older AppHeaders. NOT unpacked (needs i3comp-style extraction). |
| lt_tools_dd | `shogo_datadungeon/lt-tools.zip` | 5,750,997 | .../builds/1998-11-25_microsoft_windows_source_and_tools/lt-tools.zip (Blue's News lists the same 5,750,997 B) | 1998-11-25 | 1.0 | official-mirror | First public LithTech tools drop (DEdit, ModelEdit, lithrez, 3ds2abc, Max exporter, HLP). InstallShield-3 (`data.z`, `system.z`). |
| shogo_tools21_dd / shogo_tools22_dd | `shogo_datadungeon/shogo-tools-21.zip`, `shogo_tools22.zip` | 5,809,824 / 5,347,706 | .../builds/1998-12-12_..._v2.1_tools/, .../1999-03-11_..._v2.2_tools/ | 1998-12-12 / 1999-03-11 | 1.0 | official-mirror | Tools packages (InstallShield). 2.2 tools binaries are byte-identical to our `b2-tools` (see section 4). |
| shogo_demo21_dd | `shogo_datadungeon/shogodemo21.zip` | 43,908,856 | .../builds/1998-12-14_microsoft_windows_v2.1_demo/shogodemo21.zip | 1998-12-14 | 1.0 | official-mirror | Shogo demo: Client.exe, server.dll, d3d.ren, soft.ren, SoftSnd, ima, DE_Msg, cdaudio, ShogoDem.exe, ShogoDSv.exe (PE 1998-12-07..14). |
| shogo_server22b_dd | `shogo_datadungeon/22-beta.zip` | 269,989 | .../builds/1999-01-27_microsoft_windows_v2.2_server_beta/22-beta.zip | 1999-01-27 | 1.0 | official-mirror | One file: `server.dll` 758,272 B, PE 1999-01-26, **debug build** (see section 3). |
| softdib_dd | `shogo_datadungeon/softdib.exe` | 763,680 | .../builds/1998-12-07_microsoft_windows_debug_renderer/softdib.exe | 1998-12-07 | 1.0 | official-mirror | Self-extracting "Debug Renderer" (softdib.ren). Our tree already has three different softdib.ren (blood2src, Shogo src, SDK). |
| shogo_src22_ia | `shogo_src_ia/ShogoSource.zip` | 1,148,704 | https://archive.org/details/shogo-mad-src (mirror of ModDB "unzipped source") | 1998-99 | 1.0 | official-repack | Unpacked v2.2 tree, 550 files: AppHeaders 30, ClientRes 10, ClientShellDLL 188, Misc 3 (GameSpyMgr.h/.lib, server_interface.h), ObjectDLL 262, ServerRes 4, Shared 25, ShogoServ 23+2, softdib.ren. |
| shogo_tools_ia | `shogo_tools_ia/shogo_tools.zip` | 3,774,581 | https://archive.org/details/shogo-mad-dev-tools | 1999-03-11 | 1.0 | official-repack | Unpacked Shogo tools 2.2 (Bin: DEdit, ModelEdit, Processor, lithrez, LITHTECH.HLP, plugins). Binaries identical to our `b2-tools`. |
| lithtech_ftp_dump | `lithtech_ftp_dump/LithTech FTP Dump.7z` | 61,443,308 | https://archive.org/details/lith-tech-ftp-dump.-7z (dump of `ftp://ftp.lith.com/pub/LithTech/`, per BetaArchive thread t=36492, 2016-12-13) | 1998-99 | 1.0 | official-ftp-dump-mirror (third-party upload, contents match what the thread describes; no signature) | 5 files: `ltsdk242.zip` 20,618,319; `os_ltdev.zip` 5,236,374; `New3DMax.zip` 362,464 (abcexp.dle, dedit.exe 1999-01-26, ShogoObjects.doc); `lithtech_lg.avi` 47.9 MB; `lithtech_sm.avi` 17.1 MB. Details in section 2. |
| b2demo_ia | `blood2_demo_ia/B2Demo.zip` | 37,695,395 | https://archive.org/details/B2demo (size == Blue's News `b2demo.zip`, which also lists `ftp.gtinteractive.com/pub/games/blood2/demo/B2Demo.zip`) | 1998-11-02 | 1.0 | official-mirror | Blood II demo v1.0 (build 108): `B2Demo.exe`, Client.exe (PE 1998-10-30), d3d.ren/soft.ren (1998-10-29), DE_Msg, ima, softsnd, cdaudio, B2Demo.rez, MSVCRTD.DLL (debug CRT shipped in the zip; reason unknown). No Server.dll. |
| nolf1_src | `nolf1_src_ia/NOLFSource003.exe` | 5,727,089 | https://archive.org/details/nolfsource-003 (also GitHub `osgcc/no-one-lives-forever`) | 2001-05-15 | 2.x (NOLF, "LT2") | official-repack (3rd-party upload of Monolith's installer) | `LT2/lithshared` (butemgr, cryptmgr, gamespy, lith, lithfontmgr, ltguimgr, mfcstub, stdlith: **headers only**) + `LT2/lithshared/libs/{Debug,Release}` 9 libs each + `LT2/sdk/inc` (API headers, `ltengineobjects.cpp`, `ltquatbase.cpp`, `compat/*_de.h`) + `NOLF/` game code (ClientRes, ClientShellDLL, ObjectDLL, Shared; includes **BareList.cpp**). 998 files. |
| avp2_src | `avp2_src_ia/si_avp2_sourcecode_v1.zip` | 12,948,012 | https://archive.org/details/AvP2_src | 2002-07-15 | 2.2 "Talon" | official-mirror | `proj/LT2/lithshared` (headers + 31 libs each in `libs/debug`, `libs/release`; STL port), `proj/LT2/sdk` (inc + Miles/Bink DLLs), `proj/AVP2/{AVP2Serv,ClientRes,ClientShellDLL,ObjectDLL,ServerRes,Shared}`. 2019 files. Game code + headers + prebuilt libs only. |

Hashes (SHA-256):
```
shogsrc22.zip      04d2fe73223a829670ea9395468c0bb8097e084ae5c9c10233a693f603f3dacd
shogo_src-21.zip   3da4689c790e1d070be78dc1d4bffb261245c823f4752e64426789730725c640
lt-tools.zip       993234dce9961d4ebd4625553ae59e6167e60916e07c637cbb5d0bcdc1ef38fc
shogo-tools-21.zip 4ec0765bdee1972e882cccc98603f0b40cb8d45cb89c2e4caa6726ae8d8e9455
shogo_tools22.zip  2196f47ce8842c21296d6a2a27c75701a1279f9b17a097b3bf277141c2b1b9cf
shogodemo21.zip    a08d365939fe3a6ca0187ff1c7e05b0d616e9a5a2ce2f1f47eed9993d55af97a
22-beta.zip        0fc4eb32b5f41cc3248dd6cc916ca67be8fa3dbe3fa5587b028d0adaea4c8aeb
softdib.exe        d542d90d5c66d92a9068046a7b58d164dff609fde03a69f7370ad05fbe491102
ShogoSource.zip    6949592a132b6cd301c251fa83b3c8e912750c126a93a4d112e3b933d2d87dcb
shogo_tools.zip    1958bcaadbfb8dca375863d6e9271da73bc406a9790e4602106cec93b169080c
LithTech FTP Dump.7z 17674bb7a535631ef4765ca26071a4bf68234de239903664a6442f65adc043bd
B2Demo.zip         2f22bed184ed2a9c39b448041603ee7199310f83cfa791e1a26cd4bdc67b9bc1
NOLFSource003.exe  f9fb637a1504ed73a897a6d588e4f2b6d965107e95d5ed368a0418e13495dd5a
si_avp2_sourcecode_v1.zip 06083ef6dea9e410acb71ceb0a15b1f6cfdd1ea79fefacda2f871d8f0bbeaf56
```
(`shogo_datadungeon/*.sha256.remote` are the publisher's own hash files; all matched. MD5 values and inner-file hashes are in the JSON.
Inner hashes of `ltsdk242.zip` = a1fca8a3...fbe1, `os_ltdev.zip` = e1316b63...dec9a.)

## 2. Contents of the LithTech FTP dump (most important archive)

### `ltsdk242.zip` = "LithTech SDK, LithTech 1.0 Build 24.2a, 12/30/98" (README.TXT inside)
Installer (InstallShield 3 image; data is in a plain zip tree): `data\api` (30 headers), `data\core` (9 binaries), `data\doc` (LITHTECH.HLP 1999-01-06,
README, CONTACT), `data\samples` (Clawbert / Sample1-4 / MyProject: **game-side source** + prebuilt cshell.dll/object.lto), `data\utils` (DEdit, ModelEdit, Processor,
lithrez, 3ds2abc, ABC23DS, plugins), `system\*` (GLU32/OPENGL32). The README credits the engine team (Dussault, Bouwman, Pendleton, Blackman, Pultz, Saettler).

Engine binaries in `data\core` (PE link time, UTC) next to our builds - **bit-different from every B2 build we hold except ima.dll**:

| module | ltsdk242 (24.2a) | B2 1.0 | B2 2.0 / patch2.0 | B2 2.1 |
|---|---|---|---|---|
| Client.exe | 1998-12-17 09:21 (580,608) | 1998-11-04 20:11 (569,856) | 1999-02-12 02:35 (601,600) | 1999-02-24 19:17 (602,624) |
| Server.dll | 1998-12-17 10:23 (331,264) | 1998-11-04 20:13 (317,440) | 1999-02-12 02:44 (330,752) | 1999-02-24 19:26 (330,752) |
| d3d.ren | 1998-12-17 09:28 (319,488) | 1998-11-03 01:47 (312,320) | 1999-02-12 01:08 (361,472) | 1999-02-24 19:35 (361,472) |
| soft.ren | 1998-12-17 09:26 (241,664) | 1998-11-03 01:57 (242,688) | 1999-02-12 01:28 (258,048) | 1999-02-24 20:16 (258,048) |
| DE_Msg.dll | 1998-11-07 (32,768) | 1998-10-30 | 1999-01-06 | 1999-01-06 |
| ima.dll | 1998-10-08 (63,488) = **identical** to B2 2.0/2.1 (md5 1c78f7f7...) | 1998-10-30 | 1998-10-08 | 1998-10-08 |

The SDK build is therefore an intermediate build between B2 1.0 and 2.0 (useful for ordering engine changes; hypothesis: byte-diffing neighbouring builds localises
renderer/net/model changes).

`data\api` vs our `blood2src\AppHeaders`: 20 of the SDK's 30 headers are byte-identical; 10 differ (older revisions, Dec 1998): basedefs_de.h, client_de.h, clientshell_de.h, common_de.h,
cpp_servershell_de.h, de_codes.h, engineobjects.c, server_de.h, serverobj_de.h, servershell_de.h. The SDK lacks `generic_msg_de.h` (present in ours and Shogo 2.2) and has `SpriteControl.h`
(present in ours, absent in Shogo 2.2). Shogo 2.2 AppHeaders (Mar 1999) are identical to the Blood II source AppHeaders except `generic_msg_de.h` (29 of its 30 files identical).

### `os_ltdev.zip` = DirectEngine/LithTech developer pack, ~1998-05-04 (setup.pkg + `image\`)
`image\appheaders`, `cpp_appheaders`, `code\demo\object|clientshell` (sample source), `demo` (Captain Claw "Claw3D" prototype), binaries:
Client.exe (1998-05-02), d3dRender.dll, NullRender.dll, DE_Msg.dll, DEdit, ModelEdit, Processor/TProcessor, resource.dll, conv39to40...conv44to45,
and **debug builds** `ima.dll` (966,656 B), `softsound.dll` (1,040,896), `cdaudio.dll` (954,880): MSVC debug, MFC debug, NB10 PDB refs
(`C:\proj\de\build\ima\Debug\ima.pdb`), sources `C:\proj\de\build\ima\ima.cpp`, `JukeBox.h`, `C:\proj\imamgr\ImaMgr.cpp`, `Section.cpp`, `softsound\softsound.cpp`,
`\proj\incs\../StdLith/DynArray.h`. This is two engine generations earlier than B2 (pre-"24.x"), so layouts will differ (hypothesis).

## 3. The debug Server.dll (`22-beta.zip` -> `server.dll`)
PE 1999-01-26 05:41 UTC, 758,272 B, `.text` 636,928 B, debug directory with MISC + FPO + CodeView (`NB10`, `C:\proj\DE\Build\Server\Debug\server.pdb`), no COFF symbols.
Debug-CRT/`dbgheap.c` asserts. Embedded source paths (assert/`__FILE__` strings) give the original module layout, e.g.:
`DE\MiniServ\{ClassMgr,S_Net,S_Object,ServerMgr,SoundTrack,s_client,serverde_impl}.cpp`, `DE\NewNet\{DPlayDriver2,LocalDriver,NetMgr,Packet,tcpdriver}.cpp`,
`DE\Common\World\{de_mainworld,FullIntersectLine,visit_pvs}.cpp`, `DE\Common\Model\{model_load,model_ops}.cpp`,
`DE\Shared\{Huffman,MoveObject,PacketCompress,ftserv,impl_common,lasm,objectmgr,nexus.h,refobj.h}`, `DE\win\{SoundData,bindmgr,dsys_interface,server_interface,stringmgr}.cpp`,
`Lith\{BASEHASH,BASELIST,virtlist}.CPP`, `Rezmgr\{REZHASH,REZMGR,RezFile}.cpp`, `StdLith\{DynArray.h,StringHolder.cpp,struct_bank.cpp,GoodLinkList.h,MultiLinkList.h}`
(full list: 61 strings in JSON `evidence.debug_server_dll_source_paths`). No release (B2/ltsdk) binary contains any `proj\` path string.
It is a **Shogo-line** build; whether it shares source revision with Blood II's 2.0 Server.dll is a hypothesis (same engine line, 17 days apart).

## 4. Relevance check against our tree
* `assets/blood2src/AppHeaders` vs Shogo 2.2: 29/30 identical (see section 2). `Misc/server_interface.h` and `Misc/GameSpyMgr.lib` byte-identical to Shogo's `Misc/`.
  60 file names are common-and-identical between Shogo 2.2 and Blood II trees (GameSpyMgr, server_interface, dynarray.h, CoolServ/ServerUtils/Sparam, particle/plasma FX...).
  Shogo's `Misc` has only 3 files - **no StdLith/LTGUIMgr/BareList at all**; Shogo carries `ObjectDLL/DynArray.h` and `ClientShellDLL/DynArray.h` copies.
* No engine-side implementation files in any downloaded Monolith source release: no `server_interface.cpp`, `clientmgr`, renderer, `dynarray.cpp`, StdLith `.cpp`
  (searched by name in Shogo 2.2, NOLF 1.003, AVP2 1.0.9.6). The only lib-source hit is **NOLF `Shared/BareList.cpp`** (header dated 05/29/95 "MONOLITH, Inc.").
  Our `BareList.lib` has one member (`.\Release\BareList.obj`, 1,749 B), consistent with that single .cpp (hypothesis: NOLF's BareList.cpp is the source of that obj).
* Library inventory (members of our `.lib`s vs LT2-gen libs in NOLF/AVP2):
  * B2 `StdLith.lib` 10 objs (struct_bank, StringHolder, MemoryIO, Memory, LithException, LinkList, Helpers, FileIO, CompressedIO, AbstractIO). LT2-gen release lib 13 objs = the same 10 +
    `l_allocator`, `goodlinklist`, `dynarray`. Debug variants (NOLF + AVP2) include CodeView data (paths `C:\Documents and Settings\benc\Desktop\Temp_LT2\lithshared\stdlith\*.cpp`).
    **CompressedIO.cpp is not in any public source tree** (not in Jupiter either).
  * B2 `LTGUIMgr.lib` 14 objs (13 LTGUI* + CoolFont). LT2 `ltguimgr_LT2.lib` 16 objs (adds ScrollBarCtrl, BitmapCtrl; CoolFont replaced by LithFontMgr). Jupiter source has a rewritten set
    (button/window/frame...). No public B2-gen LTGUIMgr `.cpp`.
  * B2 `GameSpyMgr.lib` 2 objs (gsutils, GameSpyMgr, header "09/21/98 [blg]" Monolith). LT2 GameSpyMgr.lib has the same 2 objs, larger. NOLF/AVP2 ship GameSpy "C Engine SDK" **headers** (goaceng.h, (c) 1999 GameSpy Industries, updated 2000) only.
* Jupiter-gen StdLith source (unverified provenance, read for comparison only, kept out of `assets/`) vs our `Misc/*.h` after stripping comments/whitespace:
  identical: `glink.h`, `lithexception.h`, `stdafx.h`; near-identical (>=0.93 line similarity): `fastlinklist.h` 0.98, `multilinklist.h` 0.93; related: `goodlinklist.h` 0.80,
  `morect.h` 0.71, `linklist.h` 0.65, `object_bank.h` 0.65, `dynarray.h` 0.60 (604 vs 413 lines), `struct_bank.h` 0.61; diverged: `stdlith.h` 0.09. LTGUIMgr headers diverge strongly (ltguictrl.h 0.14, ltguimgr.h 0.03).
  Interpretation (hypothesis): list/exception primitives are old and stable; allocator/array/IO layers were reworked between 1998 and 2001.

## 5. Not downloaded (recorded only)

| item | url | size | gen | class | what it is / why not |
|---|---|---:|---|---|---|
| GitHub `jsj2008/lithtech` (+ forks MWisBest, poz1, Katana-Steel, pauliver, branung) | https://github.com/jsj2008/lithtech | ~30 MB repo, 9150 files | Jupiter Ex (LT 4.x), plus NOLF/NOLF2/FEAR/Shogo/Blood2 game trees | **claimed-GPL, provenance unverified; modified (CMake port)** | Top dirs: `runtime` (engine: client, server, kernel, render_a/b, model, physics, sound, world, ui), `libs` (stdlith 40, lith 24, ltmem 19, LTGUIMgr 31, rezmgr, WONAPI...), `sdk`, `tools` (DEdit, ModelEdit...). README: "apparent GPL release of the Jupiter Ex engine ... PC Enterprise Edition Build 69" by Touchdown Entertainment. I found no licence file in the tree; `sdk/Legal.txt` is a LithTech copyright notice. Its `Blood2/` and `Shogo/` dirs are the official game-code releases. I read ~70 small stdlith/LTGUIMgr files into the scratchpad for comparison only. |
| IA `Lithtech-Jupiter-System-Enterprise-Edition-Build-69` | https://archive.org/details/Lithtech-Jupiter-System-Enterprise-Edition-Build-69 | 1,209,792,105 | Jupiter Ex | claimed-GPL, unverified (uploader says "supposedly released officially by Touchdown Entertainment via the GPL"; says it differs from the GitHub fork) | Closest thing to an unmodified Jupiter source snapshot. >300 MB, unclear provenance: not downloaded. |
| IA `lithengine` (LithTech Jupiter build 51 CD) | https://archive.org/details/lithengine | 607 MB ISO + 1.5 MB PDF | Jupiter (LT 3.x) | licensee CD; "public domain mark" set by uploader (not credible as a licence) | Dev guide + engine libs + NOLF2 game code. Not downloaded. |
| `lemiur/AVP2-Reconstructed` (fork `burmaraider/AVP2-Reconstructed`) | https://github.com/lemiur/AVP2-Reconstructed | 3.5 MB repo, 502 files | LT 2.2 "Talon" (AVP2 lithtech.exe 1.0.9.6) | **community reverse-engineering** (derivative of retail binary; no binaries or licence file in repo; created 2026-10-03, very active) | Matching decomp: `src/{client,server,shared,world,model,kernel,sound,lithshared,d3dren}`, `include/` (~150 reconstructed engine headers incl. `ltdynarray.h`, `mss.h`, `netmgr.h`, `d3dren/*`), `config/` (Ghidra symbol CSVs, unit splits), `tools/` (build/check/relink/permuter/library matching/Ghidra scripts). 4,558 of 4,774 functions (92.2% of function code) byte-matched with VC6 SP5 + Processor Pack; d3d.ren 48.9% matched. Most valuable as method + structure reference for our own matching effort. |
| `Five-Damned-Dollarz/LithTech-1-Renderer` and sibling repos `LithTech-1.5-Interface`, `DTXTool`, `LithTracker`, `Blood2` (VS2019 build of the B2 source) | https://github.com/Five-Damned-Dollarz/LithTech-1-Renderer | 314 KB | LT 1.0 / 1.5 | community RE (D language; Vulkan renderer driving the LT1 renderer interface) | RE of the `d3d.ren`/`soft.ren` renderer interface; useful for interface structs. No licence file. |
| other community: `haekb/ltel` (Lithtech Engine Link prototype), `haekb/LithTools`, LithFix (itch.io), `alex-nax/relith` (LT2.x engine reimplementation), `Open-FoM/lithtech-singularity`, `bibendovsky/ltjs`, "OpenBlood2/OpenLithTech wrapper" (announced on X by Yannick Comte, https://x.com/cyannick/status/2002296292408426577; no repo found) | various | - | LT 1.0 .. Jupiter | community | Reimplementations/tools. OpenBlood2 claims to wrap the original gameplay code on an SDL3 OpenLithTech layer - nothing downloadable found. |
| IA `Blood2NightmareLevels19990227` | https://archive.org/details/Blood2NightmareLevels19990227 | 803 MB (two TIFF disc images + 365 MB 7z) | 1.0 | prototype/pre-release disc image (CVLT OF OSIRIS dump; "18 minutes after the release build") | Nightmare Levels pre-release CD-R, content reportedly the same as release. >300 MB. |
| IA `BloodIITheChosenUSA`, `blood-ii`, `BloodIITheChosenTheNightmareLevelsUSA`, `box-1_20210520_2133`, `setup_blood2_2.0.0.5_202606` (GOG installer) | https://archive.org/details/BloodIITheChosenUSA etc. | 527 / 382 / 406 / 375 / 388 MB | 1.0 | retail game images | Not needed: we already hold retail disc content (`original_disc`, `nightmares_disc`). |
| ModDB (Cloudflare 403 to automated fetch; not verified) | https://www.moddb.com/games/blood-2-the-chosen/downloads/blood-ii-demo (35.59 MB = 37,319,831 B, hypothesis: `b2demoa.zip`, demo v1.0a build 109), `.../blood-2-source-code`, `.../blood-2-patch-v20`, `.../blood-2-patch-v21`, `.../blood-2-fix-pack`, https://www.moddb.com/downloads/shogo-mobile-armor-division (shogo_sourcecode22.zip 1,835,217 B), `.../shogo-unzipped-source-code`, `.../no-one-lives-forever-source-code-v1003`, `.../no-one-lives-forever-2-toolkit`, `.../lithtech-22-toolset`, https://www.moddb.com/downloads/avp-2-sdk, `.../kisspsycho-circus-objectlto`, https://www.moddb.com/downloads/rez-tool-pack | - | 1.0 / 2.x | mirrors of official releases | Could not be fetched. Updated demo `b2demoa.zip` (1998-11-07, 37,319,831 B) and patch `B2D09AP.zip` (2,800,466 B, demo build 108 -> 109) per Blue's News file pages; neither located for download. |
| Blue's News file pages | https://www.bluesnews.com/files/demos/b2demoa.shtml, `.../b2demo.shtml`, `.../b2demopatch.shtml`, `.../blood2/patches/b2patch.shtml` (B2P_224b.zip 12,424 KB, 1999-02-17), `.../shogo/tools/*.shtml` | - | 1.0 | metadata only | Provide sizes/dates; `ftp.bluesnews.com` / `ftp.gamesnet.net` / `ftp.cdrom.com` links are dead. |
| IA `tron-devbuild`, `fear-source-code`, `sudden-attack-full-source-dev-tools`, `sanity-aikens-artifact-...-cd`; Data Dungeon `jack_claw_cancelled` ("Complete" source 2.66 MB, "Prototype" 807 MB) | https://archive.org/details/tron-devbuild (883 MB), `.../fear-source-code` (254 MB), `.../sudden-attack-full-source-dev-tools` (637 MB, Nexon Korea), `.../sanity-aikens-artifact-2000-monolith-lithtech-fox-cd` (545 MB retail CD), https://archive.thedatadungeon.com/jack_claw_cancelled.html | - | LT 2.x / Jupiter / unknown | **leak or unclear** | Developer builds / full source+tools dumps of later titles. Recorded, not downloaded, not inspected. |
| IA `nolf-2-official-toolkit` (`si_nolf2_tools_en_10.exe`) | https://archive.org/details/nolf-2-official-toolkit | 140,787,790 (md5 731b2488...) | Jupiter | official-repack | Downloaded, inspected (InstallShield CAB: DEdit, ModelEdit, FxED, lithrez, CRes/CShell/Object binaries, CHM docs, no source), then **deleted**. Its EULA forbids reverse engineering. |
| GameSpy: `OpenXRay/GameSpy`, `thomasnet-mc/RetroSpySDK` (BSD-3), `derkalle4/gamespy-stuff` (contains `GameSpyOpenSDKs_v1_00.zip`, 4.1 MB; repo tagged GPL-3), IA `ZLG-GS-Archive` (339 MB), `gamespy-archive-collection` (501 MB) | https://github.com/OpenXRay/GameSpy ... | - | n/a | third-party (GameSpy Industries SDK, 2000s vintage) | The B2 `GameSpyMgr` is Monolith's own wrapper (header "09/21/98"), not the GameSpy C engine. A 1998-99 GameSpy SDK source was not found. NOLF/AVP2 releases carry (c) 1999 GameSpy C-engine headers. Third-party classification only. |
| Miles Sound System headers | `mss.h` in https://github.com/CookiePLMonster/VBdec , `VSES/SourceEngine2007` (that tree is itself a leak), AVP2-Reconstructed `include/mss.h`; RAD history https://www.radgametools.com/msshist.htm | - | n/a | third-party (RAD Game Tools), unclear redistribution | Classification only. NOLF/AVP2 releases ship Miles 6.x runtime DLLs (`mss32.dll`, `.m3d`, `.flt`) but no `mss.h`. |
| Wayback (web.archive.org; WebFetch blocked, `curl` works) | `.../19991104054634/http://lith.com/lithtech/source.asp` (source/tools page, sizes B2_Tls 3.92 MB, B2_Src 2.34 MB, shogsrc22 1.75 MB, stools22 5.09 MB), `.../19991003052646/http://www.lith.com:80/lithtech/{licensing,faq,3rdparty,demos}.asp`, `.../19991004070142/http://www.lith.com:80/patches/`, snapshots of planetblood.com (1999-05, 2000-06), the-chosen.com (1999-04, 2000-05), blood2.com (1999-04/11, 2000-06) | - | - | metadata | `ftp.lith.com` is essentially not archived (CDX: root, a few NOLF update URLs only); developer.lithtech.com not archived. Page 1999-11 lists mirrors for B2_Src.zip / B2_Tls.zip (quakecity, planetblood `dl.asp`). Page said the B2 release includes "Lithtech engine API headers". Not yet crawled: b2-mod list archive (signup page: `signup.asp?l=b2-mod`), PlanetBlood file areas, magazine coverdiscs (LEVEL CD 1998-12 / 1999-04 on IA list B2 demo/tools - 675-684 MB each, not inspected). |
| BetaArchive thread | https://www.betaarchive.com/forum/viewtopic.php?t=36492 (Cloudflare-gated; read via Wayback 2023-04-27) | - | - | metadata | Source of the FTP-dump provenance. Contains a MEGA.nz link (not followed). |
| KISS: Psycho Circus (LT 1.5, Third Law) | IA `object_202510` (https://archive.org/details/object_202510): `object.zip` 596 KB | 0.6 MB | 1.5 | game-DLL patch (Object.LTO update) | Only KISS item found: compiled game DLL, **no SDK/source**. Wayback LithTech page names the KISS partnership; 1999 site says source for 3rd parties is "provided upon request" to licensees. |

## 6. LithTech generation map (from the above)
* **1.0** - Shogo (1998-10), Blood II (1998-11 .. 1999-08): public = game source + `AppHeaders` + `*_de.h` API; our `lithshared`-equivalents are `Misc/*.lib`.
* **1.5** - KISS Psycho Circus (Third Law), Monolith "LithTech 1.5" (adds Max/Maya/SoftImage/Lightwave exporters, Miles 3D): nothing public beyond Object.LTO.
* **2.x / Talon (2.2)** - NOLF 1, AVP2, Sanity: official game source + `LT2/sdk/inc` (new `ilt*.h` interfaces; `compat/*_de.h` shims map the old DE API) + libs. AVP2 engine exe decompilation is community-made (see section 5).
* **Jupiter / Jupiter Ex (3.x - 5.x)** - NOLF2, Tron 2.0, F.E.A.R., CA: engine source only via the Build 69 GPL claim / leaks; not recommended as a primary source.

## 7. Suggested next steps (hypotheses, not done)
1. Use `22-beta.zip server.dll` + `ltsdk242` binaries as intermediate reference builds around B2 2.0/1.0; check B2 2.0 Server.dll function layout against the debug build (names from assert strings, class/vtable structure).
2. Compile NOLF `BareList.cpp` with VC6 (/O2, /MT) and compare to `BareList.lib` -> first "StdLith-family" matching win.
3. Recover StdLith `.cpp` for the 10 B2 objects from the Jupiter/NOLF headers plus AVP2/NOLF debug `StdLith.lib` CodeView types (member layouts), then match against B2 `StdLith.lib` objects with the same compiler flags.
4. Look at `AVP2-Reconstructed` for toolchain recipes (`tools/build.py`, `libmatch.py`, `relink.py`, `permute*.py`) and reconstructed LT2.2 `lithshared` sources as shape hints for rezmgr/dynarray.
5. Unpack the InstallShield-3 packages (`shogo_src-21.zip`, `lt-tools.zip`, `shogsrc22.zip`) with an i3comp-capable tool to diff older AppHeaders/game code (v2.1 vs v2.2 vs B2).
6. Locate `b2demoa.zip` (build 109) and `B2D09AP.zip` (demo patch) - extra engine builds from Nov 1998; try Wayback copies of planetblood/the-chosen download pages, FilePlanet/MegaGames mirrors.
