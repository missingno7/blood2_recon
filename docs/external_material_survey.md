# External material survey (LithTech 1.x / Blood II recovery)

> This survey is a record of October 2026. Its remarks on the licence of Jupiter and AVP2-Reconstructed, and its advice not to use
> Jupiter source, are replaced by [licensing.md](licensing.md). Parts of the engine source here did start from Jupiter files, which
> [source_origins.tsv](../recon/knowledge/licensing/source_origins.tsv) lists one by one.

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


## 8. LithTech sibling pass (2026-10)

Acquisition only (no similarity analysis). Machine-readable twin: `analysis/external_material.json` (new item ids listed below; per-file PE records appended to `inner_binaries`,
full PE inventory with Rich summaries in `build/candidates/_pe_inventory_lithtech_sibling.json`). Archives/clones: `assets/external/<short_name>/`; extracted working copies: `build/candidates/<short_name>/`.

**Headline.** No LT1/LT1.5/LT2.0 engine *source* was found in this pass. The only engine source obtained is Jupiter-generation (Build-69 "apparent GPL release" derivatives: four GitHub repos),
which is two engine generations after Blood II. New engine *binaries* of the LT1.x-LT2.0 era were obtained from three titles (Ozymandias/LithTech Film Producer, KISS demo, Sanity demo), all built with
VC6 (Rich `Utc12` 12.00.8168 + `Linker512`), i.e. a different toolchain generation from Blood II's VC5. TNN Outdoors Pro Hunter 2 has no legitimate free distribution (retail ISO only) and was not obtained.
pylt is a documentation page only (no source/binary on the page or in the Wayback).

| id | local path | size | source | licence / classification | contents |
|---|---|---:|---|---|---|
| ozymandias_original | `assets/external/ozymandias/ozymandias-original` (git, 2 commits, HEAD 909cb2ea22a4b3a78a22df3a5c2dfb275b9678b1, 2021-09-06) | 19 MB, 113 files | https://gitlab.com/strange-company-archive/ozymandias/ozymandias-original | README: "licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International"; (c) Strange Company 1999-2000; no LICENSE file; says nothing about the LithTech licence. mirror | Playable Film Player build: client.exe 716,800, server.dll 491,520, d3d.ren, DE_Msg.dll, MSS16/32, scenc.exe; filmplay/ with cshell.dll ("LithTech Film Player v0.06 (pre-alpha)"), object.lto, loose models/worlds. Binaries only, no source. |
| ozymandias_directors_cut | `.../ozymandias/ozymandias-directors-cut` (HEAD d14635b6203e1c340cf7bdd466002df665ace20a) | 4.6 MB | https://gitlab.com/strange-company-archive/ozymandias/ozymandias-directors-cut | same CC BY-NC-SA 4.0 claim (c) 2000 | 6 DTX + readme; no PE files |
| strange_company_gitlab_group | metadata (+ `ozymandias/strangecompany-github-io`, `.../machinimafordummies-github-io` HTML clones) | - | https://gitlab.com/strange-company-archive | no licence text; only mention of LithTech is on `ozymandias/*.html` ("Ozymandias was made using an early, 'alpha' version of [Lithtech Film Producer]"; "Lithtech Film Producer is sadly no longer in production") | 9 projects: 2 Ozymandias repos, `tools/lippy` (Quake 2, not LithTech, not cloned), 6 website archives |
| gh_katana_lithtech | `assets/external/gh_katana_lithtech/lithtech` (depth 1, b7deefaf1e57cf6232514619508a31e7ee5ccd57, 2026-07-28) | 155 MB, 8,952 files | https://github.com/Katana-Steel/lithtech | no LICENSE; README "apparent GPL release of the Jupiter Ex engine ... Build 69"; `Blood2/EULA.txt` = Monolith Blood2 Source 2.1 EULA. claimed-GPL-unverified | Jupiter Ex engine (`runtime/`, `libs/stdlith|lith|ltmem|rezmgr|LTGUIMgr`, `sdk`, `tools/`) + game trees Blood2 (identical file list to `assets/blood2src`, 627 files), Shogo, NOLF (with BareList.cpp), NOLF2, FEAR |
| gh_ltjs | `assets/external/gh_ltjs/ltjs` (depth 1, 46aca1800c8b8d6761bc9314dcd8330f82c77998, 2026-04-12) | 176 MB, 5,428 files | https://github.com/bibendovsky/ltjs | `libs/ltjs/LICENSE.txt` = GPL-2.0 text; `engine/sdk/legal.txt` LithTech Inc. copyright 1998-2001 notice. claimed-GPL-unverified derivative | NOLF2 Jupiter engine port: `engine/runtime/*`, `libs/stdlith|lith|...`, `game/` NOLF2 code |
| gh_jupiter_nolith | `assets/external/gh_jupiter/Jupiter` (depth 1, a7ef98f792b6c814339e3c25d49d20705aeea28e, 2025-05-06) | 1.1 GB, 9,978 files | https://github.com/no-lith/Jupiter | `LICENSE` = GPL-2.0 text; README "Port of PC Enterprise Edition Build 69 to C++20 ... just the engine, server, sound, clientfx, libraries and samples". claimed-GPL-unverified | `Engine/runtime/*`, `Libs/LIB-STDLith|Lith|LTMem|RezMgr|GuiMgr|...`, `Samples/` (5k+ files) |
| gh_nolf2_matzelocal | `assets/external/gh_nolf2/NOLF2` (depth 1, 27aa3a722f12dd0ad937119922a29f6c283f37c7, 2026-09-25) | 94 MB, 3,616 files | https://github.com/MatzeLoCal/NOLF2 | no licence file; README "source code only ... no game assets" (macOS arm64 port of Jupiter EX) | `runtime/*`, `libs/*`, `sdk`, `NOLF2/` game code, `macbuild/` |
| pylt_page | `assets/external/pylt/index.html` (+ trigger_props.jpg) | 10,142 | https://www.cs.cmu.edu/~jparise/projects/pylt/ | none stated; author page, docs only | Python-in-LithTech-server-shell docs (Earth Theater, CMU). **No archive offered**; Wayback has no pylt files either |
| kiss_demo | `assets/external/kiss_psycho_circus/Kpcdmo1a.exe` | 76,977,465 | https://archive.org/details/KissPsychoCircus-TheNightmareChildDemo | official demo, IA mirror (md5 cf3ce233913... matches IA); bundled Third Law/GOD EULA. official-mirror | InstallShield 5/6 cabs: client.exe, d3d.ren, DE_Msg, CDAudio, cshell.dll, object.lto, PsychoDemo.exe launcher, Psycho.rez (2,764 entries) |
| kiss_patch_us_1_1 | `.../kiss_psycho_circus/kpcptch11.exe` | 12,296,752 | https://archive.org/details/KissPsychoCircus (single file) | official patch; RTPatch binary delta, **not extractable** without retail files | patch 1.1 (build 110) |
| kiss_tools | `.../kiss_psycho_circus/KPCTools.zip` | 2,481,793 | https://www.moddb.com/games/kiss-psycho-circus/downloads/kpc-tools (md5 0f0cafbe18e98a8e1d4e8f7bd733246a verified) | official tools (ex-FilePlanet) re-hosted on ModDB. official-mirror | dedit.exe, ModelEdit.exe, Processor.exe (+2 variants), LithRez.exe, 5 sample .ed, docs |
| kiss_object_lto_ia | `.../kiss_psycho_circus/object.zip` | 596,483 | https://archive.org/details/object_202510 (md5 5756fa89... = ModDB copy) | official game-DLL update | object.lto 1,511,424 (PE 2001-11-19) |
| sanity_demo | `assets/external/sanity_aiken/sanitydemosetup.exe` | 64,250,880 | https://archive.org/details/sanitydemosetup (md5 07abd642806497d7afd9da47a16aaf8d = ModDB) | official demo, IA mirror; bundled Fox EULA. official-mirror | WinZip SFX of IS3 image: LITHTECH/{client.dll, server.dll, d3d.ren, DE_Msg, Sanity.exe, SanityServ.exe, ...}, SANITY.REZ (embeds CRES/SRES/CSHELL/OBJECT.LTO) |
| tnn_pro_hunter2 | not obtained | - | https://archive.org/details/TNNHunter2 (retail ISO 462.7 MB) | no official demo/patch exists (ASC site: QuickTime movies only; PCGW: no patches) | listing only: GAME/CLIENT.EXE 585,728 (1999-09-14), SERVER.DLL 315,392, D3D.REN 368,640, SOFT.REN 278,528, IMA.DLL, DE_MSG.DLL, CDAUDIO.DLL |
| kiss_not_downloaded / sanity_not_downloaded | metadata | - | ModDB, PCGW, IA | RTPatch patches 1.1/1.12/1.13 (US/EU/CE), ModDB `kpc-uspatch.7z` 13.15 MB, LEVEL Aug-2000 coverdisc ISO 649 MB (skipped, likely same demo), Sanity talent plugins (data), retail images (skipped) | see JSON |

Engine PE modules (peinfo; `Rich` = non-import comp.ids as `tool/build*count`; "hdr" = optional-header linker version):

| module | size | PE time (UTC) | hdr | Rich summary |
|---|---:|---|---|---|
| ozymandias/client.exe | 716,800 | 1999-10-14 23:52 | 6.00 | Utc12_C/8168*150 Utc12_CPP/8168*8 Masm613/7299*45 Linker512/8034*17 Linker600/8168*63 ?/8168*134 (VC6) |
| ozymandias/server.dll | 491,520 | 1999-10-12 19:54 | 6.00 | Utc12_C/8168*145 Utc12_CPP/8168*10 Masm613/7299*43 Linker512/8034*16 ?/8168*88 |
| ozymandias/d3d.ren | 278,528 | 1999-10-12 19:56 | 6.00 | Utc12_C/8168*112 Utc12_CPP/8168*3 Masm613/7299*28 Linker512/8034*11 |
| ozymandias/DE_Msg.dll | 32,768 | 1999-10-12 20:19 | 6.00 | Utc12_C/8168*23 Masm613/7299*9 Linker512/8034*3 |
| ozymandias/filmplay/cshell.dll | 184,320 | 1999-11-09 10:09 | 6.00 | Utc12_CPP/8168*8 Utc12_C/8168*113 Linker512/8034*3 AliasObj60/7291*7 |
| ozymandias/filmplay/object.lto | 94,208 | 1999-11-05 16:13 | 6.00 | Utc12_CPP/8168*8 Utc12_C/8168*78 Linker512/8034*3 |
| ozymandias/scenc.exe | 114,688 | 1999-11-09 10:11 | 6.00 | Utc12_C/8168*99 Linker512/8034*3 (film encoder; zlib 1.0.4) |
| ozymandias/filmplay/CRes.dll, SRes.dll | 1,536 | 1998-08-24 / 1998-08-05 | 5.00 | no Rich (resource-only stubs) |
| kiss_demo/client.exe | 704,564 | 2000-07-13 23:04 | 6.00 | Utc12_C/8168*152 Utc12_CPP/8168*18 Utc12_CPP/8447*128 Masm613/7299*38 Linker512/9049*8 Linker512/8034*12 |
| kiss_demo/d3d.ren | 327,680 | 2000-07-10 19:54 | 6.00 | Utc12_C/8168*120 Utc12_CPP/8447*52 Linker512/8034*6 Linker512/9049*5 |
| kiss_demo/DE_Msg.dll | 32,768 | 2000-06-09 19:07 | 6.00 | Utc12_C/8168*23 Linker512/8034*3 |
| kiss_demo/CDAudio.dll | 86,016 | 2000-04-22 13:20 | 6.00 | Utc12_C/8168*74 Utc12_CPP/8168*50 Linker512/8034*17 |
| kiss_demo/cshell.dll | 1,245,240 | 2000-07-15 02:44 | 6.00 | Utc12_C/8168*137 Utc12_CPP/8447*261 Linker512/8034*9 |
| kiss_demo/object.lto | 1,331,200 | 2000-07-15 02:54 | 6.00 | Utc12_C/8168*114 Utc12_CPP/8447*264 Linker512/8034*7 |
| kiss_demo/CRes.dll, SRes.dll | 61,440 / 32,768 | 2000-07-12 23:27 / 2000-07-06 07:37 | 6.00 | Utc12_C/8168*22 Linker512/8034*3 |
| kiss_demo/PsychoDemo.exe (launcher) | 1,884,160 | 2000-07-14 18:17 | 6.00 | Utc12_C/8168*135 Utc12_CPP/8447*63 Linker512/8034*17 |
| kiss_demo/Mss32.dll (Miles, engine copy) | 319,488 | 1999-02-03 03:27 | 6.00 | Linker512/8034*7 Utc12_C/8168*105 |
| kiss_object_lto/object.lto | 1,511,424 | 2001-11-19 20:07 | 6.00 | Utc12_C/8797*116 Utc12_CPP/8799*288 Linker512/8034*7 |
| kiss_tools/bin/Processor.exe | 1,028,096 | 2000-05-31 20:55 | 6.00 | Utc12_C/8168*167 Utc12_CPP/8447*167 Linker512/8034*17 |
| kiss_tools/bin/dedit.exe | 1,523,712 | 2000-09-14 21:19 | 6.00 | Utc12_CPP/8447*155 Linker600/8447*4 Linker512/8034*15 |
| kiss_tools/bin/ModelEdit.exe | 524,288 | 2000-09-06 20:54 | 6.00 | Utc12_C/8168*165 Utc12_CPP/8447*128 Linker512/8022*37 |
| kiss_tools/bin/LithRez.exe | 81,920 | 1999-12-15 19:40 | 6.00 | Utc12_C/8168*95 Linker512/8034*3 |
| sanity_demo/.../client.dll (engine client as DLL) | 651,264 | 2000-07-03 19:16 | 6.00 | Utc12_C/8168*155 Utc12_CPP/8447*145 Linker600/8447*85 Linker512/9049*9 Linker512/8034*12 |
| sanity_demo/.../server.dll | 327,680 | 2000-07-03 19:16 | 6.00 | Utc12_C/8168*146 Utc12_CPP/8447*94 Linker512/9049*5 Linker512/8034*11 |
| sanity_demo/.../d3d.ren | 425,984 | 2000-07-01 23:05 | 6.00 | Utc12_C/8168*106 Utc12_CPP/8447*2 Linker512/8034*6 Linker512/9049*6 |
| sanity_demo/.../DE_Msg.dll | 45,056 | 1999-02-21 04:17 | 6.00 | Utc12_C/8168*57 Linker512/8034*3 |
| sanity_demo/.../Sanity.exe (launcher) | 1,028,096 | 2000-07-07 00:48 | 6.00 | Utc12_C/8168*134 Utc12_CPP/8447*56 Linker512/8034*17 |
| sanity_demo/.../SanityServ.exe | 303,104 | 2000-07-07 00:48 | 6.00 | Utc12_C/8168*152 Utc12_CPP/8447*94 Linker512/8022*37 |
| sanity_demo/_rez_pe/CSHELL.DLL (from SANITY.REZ) | 954,368 | 2000-07-08 02:20 | 6.00 | Utc12_C/8168*166 Utc12_CPP/8447*219 Linker512/8034*17 |
| sanity_demo/_rez_pe/OBJECT.LTO (from SANITY.REZ) | 1,880,064 | 2000-07-08 01:36 | 6.00 | Utc12_C/8168*160 Utc12_CPP/8447*283 Linker512/8034*19 |
| sanity_demo/_rez_pe/CRES.DLL, SRES.DLL | 610,304 / 20,480 | 2000-07-06 09:18 / 09:19 | 6.00 | resource-only (Cvtres500/1735) |

Notes: (1) The comp.id tool names are `peinfo.py`'s labels (e.g. `Linker512` = prodid 0x13, VC6-era link; `Utc12_*` 8168 = VC6 RTM cl 12.00.8168; 8447/8797/8799 = later 12.00 builds). Blood II's own binaries use `Linker510`/`Utc11`-era (VC5)
tools, so none of the new binaries is a same-toolchain sibling of B2 1.0-2.1. (2) The KPC demo has no separate Server.dll: server code lives in client.exe + object.lto (LT 1.5/2.0 architecture shift; Sanity splits into client.dll + Sanity.exe).
(3) Hash-identical copies between ModDB and IA were verified for kiss_tools (md5), kiss_object_lto (md5) and sanity_demo (md5).

Engine/source verdict per item: no engine source in ozymandias, KISS, Sanity, pylt, TNN. Engine-side (Jupiter-gen) source: `gh_katana_lithtech`, `gh_ltjs`, `gh_jupiter_nolith`, `gh_nolf2_matzelocal` (client/server/kernel/render_a/render_b/model/physics/sound/world/ui/shared/info/esd/controlfilemgr/lithtemplate + libs stdlith/lith/ltmem/rezmgr/LTGUIMgr/ButeMgr/CryptMgr/dtxmgr/ltamgr).
None of the four contains B2-generation `CompressedIO.cpp`, `CoolFont.cpp`, or `BareList.cpp` except `NOLF/Shared/BareList.cpp` (official NOLF release) in Katana-Steel; their StdLith has `zfstream.cpp` instead of CompressedIO.
Tool provenance: InstallShield 5/6 cabs extracted with `i6comp.exe` v1.03b from the local Universal Extractor install (`C:\Program Files (x86)\Universal Extractor\bin\`; i3comp/i5comp also there); the Sanity IS3 image was a plain WinZip SFX readable by 7-Zip 22.01.

### 8.1 Follow-up acquisition: TNN Pro Hunter 2 and the WWII Normandy / Iwo Jima titles (2026-10-06)

Supersedes the "not obtained" rows above for TNN. Provenance records: `analysis/external_material.json` (items `tnn_pro_hunter2`, `elite_forces_wwii_normandy_patch11`, `elite_forces_wwii_iwo_jima`; 14 new `inner_binaries`), PE inventory `build/candidates/_pe_inventory_tnn_hunter2.json`.

**TNN Outdoors Pro Hunter 2** (Monolith, XS Games/ASC, 1999; LT 1.x). Owner-approved retail exception, engine files only. archive.org serves files inside `TNN2.iso` individually
(`https://archive.org/download/TNNHunter2/TNN2.iso/GAME/<file>`), so the 462 MB ISO (md5 8d2c54bf804da5fcd05a57c3df334aa4 per IA metadata) was not downloaded. `DATA/TNNPH2.REZ` (240,229,938 B, sha256 248e00af6d3a2b135be725428a55d8a2293fde30bfc6ee36cfa84880efff8c19,
md5 cd971377efb9ed588091cf58f78a1431) had to be fetched whole (IA ignores Range) and was used only to extract CSHELL.DLL / OBJECT.LTO / CRES.DLL / SRES.DLL with `scripts/rez.py extract ... --filter dll,lto`; it was then discarded.
Originals: `assets/external/tnn_hunter2/GAME/*` and `.../rez_extracted/*`; working copies `build/candidates/tnn_hunter2/`.

| module | size | PE time (UTC) | hdr | Rich summary |
|---|---:|---|---|---|
| CLIENT.EXE | 585,728 | 1999-09-15 02:01 | 6.00 | Utc12_C/8168*148 Utc12_CPP/8168*141 Masm613/7299*38 Linker512/8034*17 Linker600/8168*63 AliasObj60*2 Unmarked*6 |
| SERVER.DLL | 315,392 | 1999-09-14 22:41 | 6.00 | Utc12_C/8168*145 Utc12_CPP/8168*97 Masm613/7299*43 Linker512/8034*16 Unmarked*2 |
| D3D.REN | 368,640 | 1999-09-16 21:52 | 6.00 | Utc12_C/8168*104 Utc12_CPP/8168*4 Masm613*20 Linker512/8034*11 Unmarked*53 |
| SOFT.REN | 278,528 | 1999-09-15 02:06 | 6.00 | Utc12_C/8168*105 Utc12_CPP/8168*11 Masm613*21 Linker512/8034*9 Unmarked*58 |
| IMA.DLL | 69,632 | 1999-08-05 18:12 | 6.00 | Utc12_C/8168*80 Utc12_CPP/8168*13 Linker512/8034*2 Unmarked*10 |
| DE_MSG.DLL | 45,056 | 1999-08-05 18:11 | 6.00 | Utc12_C/8168*57 Linker512/8034*3 |
| CDAUDIO.DLL | 102,400 | 1999-08-05 18:12 | 6.00 | Utc12_C/8168*76 Utc12_CPP/8168*51 Linker512/8034*17 |
| TNNPH2.EXE (launcher) | 376,832 | 1999-10-03 21:49 | 6.00 | Utc12_C/8168*134 Utc12_CPP/8168*63 Linker512/8034*17 |
| CSHELL.DLL (REZ) | 630,784 | 1999-10-11 17:50 | 6.00 | Utc12_C/8168*170 Utc12_CPP/8168*223 Linker512/8034*15 |
| OBJECT.LTO (REZ) | 716,800 | 1999-10-08 23:22 | 6.00 | Utc12_C/8168*145 Utc12_CPP/8168*200 Linker512/8034*15 |
| CRES.DLL / SRES.DLL (REZ) | 86,016 / 32,768 | 1999-10-06 / 1999-09-21 | 6.00 | resource stubs, Utc12 8168 |
| MSS32.DLL / SMACKW32.DLL | 319,488 / 83,456 | 1999-02-03 / 1997-05-15 | 6.00 / 2.18 | Miles / RAD (third party) |

Toolchain: **VC6** (Utc12 12.00.8168 + Linker512), not VC5 'Unmarked'/Utc11 as in Blood II; the "Unmarked" counts are objects without comp.id inside the same VC6 link (large in the two renderers). Debug directory is empty in every module and no PDB/source-path strings exist.
Related note: IMA.DLL (ADPCM/IMA codec) is an extra engine module not present in the other siblings' lists.

**WWII Normandy / Iwo Jima** (identified as *Elite Forces WWII: Normandy*, Third Law/3LV Games, ValuSoft, Feb 2001, and *Elite Forces: WWII - Iwo Jima*, 3LV Games/ValuSoft, 2001-09-30; LithTech 1.5, same engine family as KISS: Psycho Circus; Wikipedia lists them under "Talon" but secondary sources say 1.5).
No free demo exists for either. The only official artifact is the Normandy patch v1.1, `assets/external/elite_forces_wwii/normandy11.exe` (2,726,823 B; sha256 7f71a6fc28c1ee5026191d37e698dde6cd76bcf472e949c0c1e053d568e8b9e6; md5 ab72d3280fcf873c075eec4701b2a644; ModDB "Official" tag and GamePressure copies are byte-identical;
fetched through the browser pane because both sites gate curl). It is an RTPatch 5.21 (Pocket Soft) self-applying stub (PE 2000-03-06, linker 2.55) with a 2.5 MB binary-delta overlay for d3d.ren, soft.ren, client.exe, cshell.dll, object.lto -> **no engine PE module can be extracted** without the retail files, so nothing was placed in `build/candidates/`.
Retail only (recorded, not downloaded; retail exception covers TNN only): IA `eliteforcesnormandy` (loose CD files, client.exe 720,950 / server.dll 335,872 / object.lto 827,392 / cshell.dll 925,750 / d3d.ren 344,064 / soft.ren 282,694, NORMANDY.REZ 88.9 MB), IA `elite-forces-wwii-iwo-jima` (NRG 660 MB) and `...-2001-3lv-games-valusoft-cd` (7z 1.08 GB). A community "Normandy 1.1 Hotfix" (compat DLLs, ModDB, Jan 2024) was not fetched.

### 8.2 Later additions (2026-10-06)

| item | location | generation | provenance | what it is | value for Blood II (measured) | detail |
|---|---|---|---|---|---|---|
| KISS: Psycho Circus - The Nightmare Child, Dreamcast (USA) | archive.org Redump mirror `efsegadreamcastredump_1487` (794,522,763 B, md5 c8ecd3e4e1c3c7e129699fa02dab0401) -> `assets/external/kiss_dreamcast/` | LT 1.5 (`25.1NMC`, same as KISS PC demo), WinCE SH-4 | retail disc image, official product, third-party mirror | `CLIENTDC.EXE` (engine client + MiniServ + PowerVR renderer), `CSHELL.DLL`, `OBJECT.LTO`, `DCMOVIE.DLL` (CRI Sofdec) | no PDB/CodeView/RTTI/symbols; 47 `__FILE__` paths for 22 engine files, 274 RETURN_ERROR names. New medium+ TU attribution only Client.exe 1.7 KB, Server.dll 1.3 KB; 1 new name. Low leverage. | `docs/kiss_dreamcast.md` |
| Sudden Attack "Johnson" engine (GitHub) | https://github.com/robertveloso/suddenattack_legacy @ 05ff49c -> `assets/external/gh_suddenattack` | Jupiter generation (VC6/VC7.1, DX8), 2002-2008 | leaked commercial source re-hosted, no licence: evidence only | `Johnson_Engine` (Runtime client/server/kernel/world/model/physics/sound/render_a), `Johnson_Libs` (Lith, StdLith, ...), game code | file map: 870 core files identical to Jupiter, 271 near, 57 divergent, 27 Johnson-only (Sudden Attack features). Johnson-only Blood II strings: 0. Functions where Johnson beats both AVP2 and Jupiter: 0 (Client.exe). Adds nothing beyond Jupiter/AVP2. | `docs/suddenattack_johnson.md` |
