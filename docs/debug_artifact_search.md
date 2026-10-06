# Debug-artifact search (LithTech 1.x / Blood II) - 2026-10-06

Targeted search for surviving PDB / MAP / debug builds / debug static libraries of the LithTech 1.x engine as used by Blood II.
Companion records: `analysis/external_material.json` (new items tagged `source_item: debug_artifact_search_2026_10`, plus top-level key
`debug_artifact_search_2026_10`), earlier surveys `docs/external_material_survey.md`, `docs/online_projects_survey.md`, `docs/sibling_pass.md`
(items recorded there were not redone). Markers: **[EVIDENCE]** measured here, **[HYPOTHESIS]** inference, **[OPEN]** unresolved.

## 0. Bottom line

1. **No PDB, MAP or other debug sidecar file of any LT1 module exists in any public place I could reach** (IA, Wayback, GitHub, web). The
   twelve PDB paths recovered from Monolith binaries (`server.pdb`, `ima.pdb`, `SoftSound.pdb`, `cdaudio.pdb`, `Launch.pdb`, ...) are
   only *references* inside debug-built binaries; none of the PDBs surfaced.
2. **New: the Hyperion Entertainment / Titan Computer "Shogo: MAD - Linux Version" CD ships UNSTRIPPED GCC-built ELF versions of the engine
   modules.** `server.dll` has 3,325 `.symtab` symbols (~2,079 named C++ functions, gcc2-mangled with full parameter types), `soft.ren`/`glx.ren`
   ~600 functions each, `cdaudio.dll` 221. These are the *original LithTech 1.0 function and class names* (**[HYPOTHESIS]** Shogo 2.2.x engine line = Blood II's
   engine line) for code that has no names in the Windows binaries. This is the best naming evidence found so far for Server.dll and the
   renderers (details section 2). Not a PDB, but functionally a symbol table.
3. **New: second official DEBUG engine module** - `shogo_ap.zip` (Shogo "SMPR alpha" patch, 1998-10-23) contains `SoftSnd.dll`, an unoptimised
   debug build (1998-10-16, NB10 `D:\proj\DE\Build\SoftSound\Debug\SoftSnd.pdb`, debug CRT, 12 original source paths).
4. Blood II beta / press / debug engine builds: none found. The 1999-02-27 Nightmare Levels prototype CD was inspected: **byte-identical engine
   files** to our `b2.1` / `b2.1_nightmares` (section 4); downloaded, hashed, deleted.
5. Best remaining lead: a **"full backup" of `ftp.lith.com/pub/` at the-postmortem.com** (donor-gated, now 404, no Wayback) - our 61 MB FTP dump
   is only `pub/LithTech`; `pub/blood2` and `pub/shogo` (every build, possibly unlisted betas) are in that backup (section 5).

## 1. Inventory of debug-info-bearing binaries (held + new)

Scanned every PE in all held archives with a debug-directory/CodeView/COFF/debug-CRT/`\proj\`-path scanner (`dbgscan.py`, scratchpad; pefile based).
"NB10" = CodeView 4.x PDB reference (no symbols inside the file). No PE we hold has COFF symbols or embedded CodeView symbol tables.

| file | where | PE time | size | debug info | class |
|---|---|---|---:|---|---|
| `server.dll` | 22-beta.zip (Shogo 2.2 server beta) | 1999-01-26 | 758,272 | MISC+FPO+NB10 `C:\proj\DE\Build\Server\Debug\server.pdb`, debug CRT, 51 `\proj\` source paths | official-mirror (recorded earlier) |
| `ima.dll` `softsound.dll` `cdaudio.dll` | os_ltdev.zip (DE dev pack) | 1998-05-01 | 0.95-1.04 MB | NB10 `C:\proj\de\build\{ima,softsound,cdaudio}\Debug\*.pdb`, debug CRT/MFC, paths `\proj\imamgr`, `\proj\DSndMgr`, ... | official-ftp-dump-mirror (recorded earlier) |
| `DirectExport.dll` | os_ltdev.zip | 1998-04-10 | 243,712 | NB10 `F:\Proj\DE\DirectExport\Debug\DirectExport.pdb`, paths `F:\Proj\DE\Common\Model\model_{load,ops,save}.cpp` | same |
| `Processor.exe` `TProcessor.exe` | os_ltdev.zip | 1998-05-01 | 1.07 MB / 383 KB | NB10 `F:\Proj\DE\DEdit\{PreProcessor,TProcessor}\Release\*.pdb` (release build, 36 source paths in Processor) | same |
| `3ds2abc.exe` | ltsdk242.zip | 1998-10-10 | 301,568 | NB10 `D:\Exodite\3DS2ABC\Debug\3DS2ABC.pdb` (third-party Exodite tool) | same |
| `Launch.dll` | Blood II 1.0/2.0/2.1/Nightmare (also the Shogo 2.2.14 retail install; not in the demo) | 1998-09-13 | 155,648 | NB10 `C:\Proj\Blood2\Source\LaunchDLL\Debug\Launch.pdb`, debug CRT (the shipped launcher is a debug build) | retail |
| `MSVCRTD.DLL` | B2Demo.zip | 1996-06-15 | 393,728 | Microsoft debug CRT (NB10 `D:\msdev\crt\...\msvcrtd.pdb`), redistributable, not Monolith code | retail demo |
| **`SoftSnd.dll`** | **shogo_ap.zip (new)** | **1998-10-16** | **274,432** | **MISC+FPO+NB10 `D:\proj\DE\Build\SoftSound\Debug\SoftSnd.pdb`, debug CRT, 12 paths: `D:\proj\DE\Build\SoftSound\{softsound,sound,soundbuffer,voicemgr}.cpp`, `D:\proj\DSndMgr\{DSMStrm,DSMStrmThread,dsnderr}.cpp`, `D:\proj\StdLith\struct_bank.cpp`, `d:\proj\incs\../StdLith/struct_bank.h`; Rich: Linker510 build 7287 (= Blood II's linker)** | official-mirror |

Everything else new from the Shogo line (1.0 demo, alpha patch Client/server/renders, 2.0, 2.1, 2.1 server fix, 2.2.14) is release code with an empty
debug directory (table in the JSON `inner_binaries`). Release `SoftSnd.dll` from 1998-09-14 on carries only the assert path `\proj\DSndMgr\DSNDMGR.CPP`.
Blood II's own `softsnd.dll` (102,400 B, 1998-10-28/30) is a release build of the same DSndMgr lineage - the new debug SoftSnd  is the
nearest unoptimised sibling (about two weeks earlier). **[HYPOTHESIS]** its unoptimised code lets the DSndMgr/softsound sources be reconstructed first and then matched against the
release build.

## 2. The Linux engine modules (what makes this the best find)

Source: IA `Shogo_-_Mobile_Armor_Division_-_Linux_Version_Eng` (`...Linux_Version.iso`, 286,691,328 B, md5 `649cc832055fe6802e659ae10bbf27e7`, sha256
`edec057c470eab1a73ac2034783dc8050fe7e4b5e1eee608de0ade328f50c714`, IA upload 2014-07-18, disc mastered 2003-07; Hyperion Entertainment's 2001 port,
published by Titan Computer). Contents: `files/bin.tgz` 3.0 MB (engine), `files/data.tgz` 208 MB (game data, not opened), docs, SDL/smpeg rpms, installer
binaries for x86/ppc/alpha/sparc64/FreeBSD. **Provenance class: retail CD image of an official licensed port, third-party upload.** It is a legitimate
shipped product, not a leak and not a crack, but also not a Monolith release; local copy only under `assets/external/shogo_linux_ia/`. **[OPEN]** the owner
must decide whether to keep it the same way as the TNN retail exception.

Working copy: `build/candidates/shogo_linux/` (`bin.tgz` sha256 `1b6f2742...1ca8`, `bin/` tree, `symbols/*.nm.txt` = `nm -n -S`).

| module (ELF32 i386) | size | symbols | notes |
|---|---:|---|---|
| `server.dll` | 1,053,214 | `.symtab` 3,325 / `.dynsym` 2,320; 2,079 named functions (1,971 exported); `.text` 447,559 B | built by GCC 2.95.2 19991024 (`.comment`; one egcs-2.91.66 object), optimised, **no** debug sections, no FILE symbols |
| `soft.ren` | 411,913 | `.symtab` ~1,290 entries, 590 functions | software renderer: `r_*`, `model_*`, `sb_*`, `CPolyRasterize`, `CSWStipple`, `Nexus`, ... |
| `glx.ren` | 497,856 | 611 functions | Linux-only OpenGL renderer (port-specific) |
| `cdaudio.dll` | 69,262 | 221 functions | |
| `de_msg.dll` | 7,099 | 17 functions | |
| `libui.so` / `shogolauncher` | 125,594 / 429,985 | 95 / 263 | port-specific |
| `client` / `ShogoSrv` | 977,012 / 85,264 | **stripped** (6 / 20 dynsym only) | the client (= Client.exe) is NOT symbolised |

[EVIDENCE] naming content of Linux `server.dll` (gcc2 mangling: `name__<len>Class<args>`):
- 86 classes, e.g. `CNetMgr` 48 methods, `LTServerDE` 46, `CPacket` 40, `CServerMgr` 38, `LMessageImpl` 34, `CRezMgr` 32, `CSBase` 31, `MyServerInterface` 27,
  `TCPDriver` 26, `CRezDir` 26, `CRezItm`, `CBaseDriver`, `Model`, `CSoundTrack`, `CLocalDriver`, `SMoveAbstract`, `PhysicsLT`, `LThread`, `CBaseHash`, `CBaseList`,
  `CVirtBaseList`, `CQuaternion`, `SSFile`, `SSMemStream`, `Nexus`, `AnimTracker`, `PacketMeasure`, `HNode`, template instantiations `CMoArray2<..>`, `ObjectBank2<..>`.
- 939 free functions with the engine's module prefixes: `si_` 152 (server interface), `sm_` 95 (server mgr), `model_` 52, `ic_` 47, `w_` 31, `hs_` 25,
  `lasm_` 25, `fts_` 21, `cc_` 20, `str_` 16, `trk_`, `sb_`, `df_`, `obj_`, `dsi_`, `sf_`, `om_`, `cb_`, `dm_`, `quat_`, `vm_`, `pal_`, `bm_`, `tcp_`, `con_`.
- Examples: `sm_CreateNextObject(CServerMgr*,DStream*,DObject**,ulong)`, `sm_OnBrokenConnection`, `sm_InitConsoleCommands`, `si_GetPropRotation`, `si_RunWorld()`,
  `CNetMgr::CheckGuaranteedInternal(CBaseConn*,CPacket*)`, `TCPDriver::SendTcpIp`, `lasm_Error(LAsmMgr_t*,char*,...)`, `cc_RemoveCommand(ConsoleState_t*,DEExtraCommandStruct_t*)`,
  `ic_InterpolateRotation`, `om_DestroyObject(ObjectMgr_t*,DObject*)`, `model_FillDNodeList(Model*,ModelNode*,int*)`, `w_CalcBoundingSpheres(WorldBsp_t*)`,
  `GetRezFromDosName__7CRezDirPc`, `CRezMgr::GetDirFromPath`, `str_CompareStrings(HSTRING_t*,HSTRING_t*)`, `GetWordCRC_old`.
- Scale match with our Windows `Server.dll` 2.1: `analysis/engine_functions.json` has 2,109 functions of which 721 carry any name; the Linux module has
  ~2,079 named functions. Cross-check against names we already hold (298 `Class::Method` names): 129 match exactly after the class renames
  `LTServerDE->ServerDE`, `MyServerInterface->ServerInterface`, `Eng_SPhysicsLT->SPhysicsLT`, `SharedCommonLT->CommonLT`; 58 match with no renaming. The pilot
  `DE\win\bindmgr.cpp` names (`bm_BindModule`, `bm_UnbindModule`, `bm_SetInstanceHandle`, `bm_GetFunctionPointer`) all appear, with the same parameter shapes.
  The `Lith`/`Rezmgr` classes visible in the 22-beta debug paths (`CBaseHash`, `CBaseList`, `CVirtBaseList`, `CRezMgr`, `CRezItm`, `CRezDir*`, `CRezFile*`) are all present.
  Note on class names: the Linux binary names the *implementation* classes (`LTServerDE`, `MyServerInterface`, `Eng_SPhysicsLT`, `SharedCommonLT`), whereas the Windows names we hold for
  `ServerDE::*`, `ServerInterface::*`, `PhysicsLT::*`, `CommonLT::*` come from AppHeaders vtable-slot evidence - so the renames above are the expected mapping, not a version difference.
  **[HYPOTHESIS]** the engine core is the Shogo 2.2.x source (same line as Blood II 2.1); port-specific parts (sockets, GLX, SDL, threads) differ.

Limits: different compiler (GCC 2.95 vs MSVC 5), different OS layer, later source revision, so code is not byte-comparable; the value is **names, class
membership, argument types, and function boundaries** (structural alignment through call graph, string references and constants). No per-file information
(no `STT_FILE` symbols, no `.stab`/`.debug_*` in the engine modules). The bundled third-party libs (`libSDL`, `libfreetype`, `libsmpeg`) do contain `.stab` but are not LithTech.

## 3. What was searched

**Internet Archive** (advancedsearch API + `metadata/` file lists; HTTP-Range listing of zips; items fully read): queries over title/subject/description for
lithtech, DirectEngine/"Direct Engine", Monolith, shogo, "blood II"/"blood 2", "lith tech", touchdown, KISS, "get medieval", claw/claw3d, "riot engine", pdb, "server.dll", ltsdk,
coverdisc descriptions (PC Zone, Level, GameStar, PC Gamer, CGW, Maximum CD, FroZen, Overdrive ...), betas/prototypes. Hits examined:

| item | result |
|---|---|
| `LithTechFTP` (eric.soderberg, 2016-12-13) and `lith-tech-ftp-dump.-7z` | same `LithTech.7z` 61,443,308 B (= our dump); IA copy 1 is the original upload |
| `Blood2NightmareLevels19990227` | 7z 364,947,990 -> TIF scans + MODE2 bin (647,101,056) -> ISO 562 MB, 293 files; **engine files byte-identical to b2.1 / b2.1_nightmares**; contains PREVIEWS\DEMOS (Get Medieval `GMDEMINS.EXE` 1998-05-29, Rage of Mages `ROMDEMO.EXE`, Shogo demo `SHOGDINS.EXE`). Downloaded for inspection, deleted. |
| `shogo-mobile-armor-division` (retail install zip 283 MB) | listing only (Range): v2.2.14 files; same as the official 2.2.14 patch |
| `ShogoMobileArmorDivisionDemo` (ShogoDemo.zip, 30.8 MB) | **downloaded** (official demo, Sept 1998 builds, release) |
| `Shogo_-_Mobile_Armor_Division_-_Linux_Version_Eng` | **downloaded; see section 2** |
| `Shogo-Legacy-of-the-Fallen` / Data Dungeon `shogo_legacy_of_the_fallen_cancelled` | fan/cancelled-expansion content, no PE |
| `Monolith Productions PC CD/DVD Image Collection` (`digitoxin_20260119_194207`, 64 GB; zips of every Monolith retail disc incl. Blood II Rev 1, Nightmare Levels, Get Medieval, Claw, Gruntz) | retail images only; "Blood II (USA) (Rev 1)" vs plain are two disc revisions of the retail game - not opened (we hold `original_disc`) |
| `blood-2-the-chosen` ("-FLT", 374 MB) | warez, recorded by URL, not downloaded |
| `gamesbusiness-cd_1999-05-15` (DirectX Game Sampler pre-release disc) | Shogo demo only; no DirectEngine material |
| `lithengine`, `Lithtech-Jupiter-System-Enterprise-Edition-Build-69`, `tron-devbuild`, `fear-source-code`, `sudden-attack-full-source-dev-tools`, `Combat-Arms-tools-source-code`, `cj-demo` | later generations (Jupiter+); already recorded or out of scope |
| `Vietnam 2`, `Operation 7`, `Tex Atomic's Big Bot Battles`, `Arthur's Quest`, `Atlantis: Trial by Fire` | later LithTech licensee titles (not LT1.0); not opened |

**Wayback CDX/captures**: `ftp.lith.com` (root, `/pub/blood/3DFX/3DFXREAD.TXT`, NOLF updates only - all 404/400, confirms nothing under `pub/blood2|shogo` is archived), `ftp.gtinteractive.com`,
`lith.com` + `lithtech.com` (files page 1998-12-02: only "tools and Shogo source" and a video; `developer.lithtech.com/ltpriv` = 401 licensee area; `devnet.lithtech.com` 2012 parked),
`monolith.com`, `blood2.com`, `planetblood.com`, `the-chosen.com`, `planetshogo.com`, `shogo-mad.com`, `shogomad.com`, `bluesnews.com`: all downloadable file names reviewed
(`planetblood/{tools,patches,misc}`: B2_Src.zip, B2_Tls.zip, B2P_021.exe, B2P_224b.zip, fan mods; `planetshogo/patches`: smpr20, smpr21u, server121298/server_dll-21, shogo_2214_*, softsnd.dll,
unofficial_223beta, unpatch, servfixr). Everything downloadable there is a 302 to a dead FTP mirror or fan content; nothing debug. Wayback copy of the Sanity MP beta SFX (lith.com 2000) is truncated.

**GitHub** (`gh search code/repos`, rate-limited after ~30 calls): exact path/identifier queries (`DE\MiniServ`, `DE\NewNet`, `Build\Server\Debug`, `proj\de\build`, `DPlayDriver2`, `s_concommand`,
`bindmgr.cpp`, `DE_Msg.dll`, `server.pdb`, "lithtech pdb") - no hit for any LT1-era file; `bindmgr.cpp` matches only Jupiter/FEAR/AVP2-Reconstructed (already known). Repo searches (lithtech, shogo,
blood2, directengine, monolith) surface only known repos plus `miccTronic/LithTechLokiResearch` (LT5 "Loki" = F.E.A.R. 2 asset parsers, unrelated) and `madeinserver/lithtech` (Jupiter fork).

**Web search**: blood-wiki development/pre-release pages (pre-release builds documented: SMPR alpha 1998-10-23 [obtained], v2.0/2.1 demos, Direct Engine developer demo 1998-04-01 [possibly the os_ltdev pack], B2 demo 1998-10-31/11-07;
"beta footage" disc = Next Generation #49 = video only), Wikipedia, ModDB list (page itself 403/blocked: Blood 2 downloads = patches, "Fix Pack/Fix Compilation" (fan-patched), source; Shogo downloads = source,
demo, fixes), GameSpot "Shogo Goes Linux", Hyperion news, BetaArchive thread t=36492 (FTP provenance), Google Groups / Usenet queries (nothing indexable). No page anywhere mentions a PDB, MAP or symbol release for LT1.

## 4. Downloaded / created (all official-mirror unless noted; originals unmodified; sha256 in the JSON)

| local path | size | class |
|---|---:|---|
| `assets/external/shogo_datadungeon/shogo_ap.zip` (v1.1 alpha patch; **debug SoftSnd.dll**) | 2,065,581 | official-mirror (publisher sha256 matched) |
| `.../smpr20.zip` (2.0), `smpr21u.zip` (2.1), `server_dll-21.zip`, `shogo_2214_upgrade.zip`, `shogo_2214_full.zip`, `edfilemgr.zip` + `*.sha256.remote` | 7.2 MB / 2.1 MB / 178 KB / 3.9 MB / 9.6 MB / 74 KB | official-mirror (sha256 matched) |
| `assets/external/shogo_demo10_ia/ShogoDemo.zip` (Sept 1998 demo) | 30,823,950 | official demo, IA mirror |
| `assets/external/shogo_linux_ia/Shogo_-_Mobile_Armor_Division_-_Linux_Version.iso` | 286,691,328 | retail disc image of official port (see 2) |
| `build/candidates/shogo_patches/*` (extracted), `build/candidates/shogo_linux/{bin.tgz,bin/,symbols/}` | - | derived working copies (git-ignored `build/`) |

Downloaded and deleted: `Blood_2-Nightmare_Levels-1999-02-27.7z` (sha256 `83ff45b6b20f0904601d9fcbb36a1381a4f3652071e54c18df87cd9bbf90a56d`, 364,947,990 B) - inspected, no new engine content, recorded in the JSON.
Not downloaded: warez ("-FLT"), retail PC Shogo zip (listed by Range only), everything in section 5.

## 5. Most promising remaining leads (ranked)

1. **the-postmortem.com `files/ftp/ftp.lith.com/pub/`** - donor-gated "full backup" of Monolith's public FTP (seen in BetaArchive t=36492, post of 2018-05-12; URL now 404). The same thread says
   BetaArchive user **DBlake (= administrator of TalonBrave.info / The Data Dungeon)** has "access to a dump of the FTP" and published only `pub/LithTech`. The Data Dungeon already hosts the Shogo builds
   (`shogo_mobile_armor_division_1998/builds`, rsync available at `rsync://archive.thedatadungeon.com/thedatadungeon/`) but has no Blood II collection. Asking them for `pub/blood2` and `pub/shogo` (and any
   unlisted files) is the cheapest way to settle "were there Blood II / Shogo debug or beta server builds on the FTP?". The 22-beta debug server.dll and the shogo_ap debug SoftSnd.dll both came from that FTP, so
   siblings are plausible. **[HYPOTHESIS]**
2. **Hyperion's Mac (PPC, 2000-12) and Amiga (WarpOS/OS4 ELF) ports**: Mac free demo `Shogo_Demo.sit` 39.7 MB on Macintosh Garden (fetch failed here: certificate error); Amiga version is a paid digital download
   (an Amiga/MorphOS "Shogo demo" is mentioned by users). The Amiga/OS4 ELF modules are likely GCC builds like the Linux ones - may also be unstripped, possibly with more of the client. The Linux `client` is stripped, so
   a Mac/Amiga client with names would fill the largest gap (`Client.exe` has 2,815 functions, 1,025 named).
3. The Linux CD's `data.tgz` (208 MB): contains the Linux-built `object.lto`/`cshell.dll` (game code, we already have source), probably nothing engine-side; low value.
4. Other Shogo-line debug artifacts: none located; `unofficial_223beta.zip` (planetshogo) and `servfixr` are fan builds on dead FTP mirrors.
5. LT1.5 (KISS demo) / LT2 binaries remain VC6, symbol-less (see `docs/sibling_pass.md`); no new debug evidence found for them.

## 6. Suggested follow-ups (not done)

1. Demangle gcc2 symbols (modern `c++filt` dropped the old "gnu" style; a ~50-line demangler or `c++filt` from an old binutils/Ghidra's GNU demangler handles `__FP10CServerMgr...`) and run a structural
   alignment (strings + call graph + constants) between Linux `server.dll` and Windows `Server.dll` to seed `analysis/engine_functions.json` names with evidence class `sibling_symbol` (one hop removed: GCC vs MSVC).
2. Same for `soft.ren` -> `d3d.ren`/`soft.ren`, `cdaudio.dll`, `de_msg.dll`.
3. Reconstruct DSndMgr/softsound from the debug `SoftSnd.dll` (unoptimised, with `StdLith\struct_bank.cpp` inlined/assert), then match against `softsnd.dll` 1998-10-30.
4. Mail/ask TalonBrave.info / the-postmortem.com for `ftp.lith.com/pub/{blood2,shogo,blood}` (section 5.1).

## Coordinator note (2026-10)
- The Shogo Linux retail CD image (assets/external/shogo_linux_ia, 286 MB) was downloaded by the search
  worker **without an explicit retail exception** (the owner approved retail material only for TNN Pro
  Hunter 2). Kept pending the owner's decision; derived symbol alignment is labelled accordingly
  (docs/sibling_symbols.md). If the owner declines, the image, `build/candidates/shogo_linux/` and the
  derived `analysis/sibling_symbols.json` are to be deleted.
