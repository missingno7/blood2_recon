# Online projects survey (Blood II / LithTech 1.x and MSVC matching-decomp tooling)

> This survey is a record of October 2026. Its remarks on the licence of Jupiter and AVP2-Reconstructed, and its advice not to use
> Jupiter source, are replaced by [licensing.md](licensing.md). Parts of the engine source here did start from Jupiter files, which
> [source_origins.tsv](../recon/knowledge/licensing/source_origins.tsv) lists one by one.

Survey date: 2026-10-06. Machine-readable twin: `analysis/online_projects.json`.
Method: GitHub API (`gh`), web search, and raw-file range reads of PE headers (first 1 KB and last 20 KB only; nothing
downloaded). No compiler, archive or binary was downloaded. Nothing here was run or built.
Items already recorded in `docs/external_material_survey.md` (lemiur/AVP2-Reconstructed, Five-Damned-Dollarz/LithTech-1-Renderer,
jsj2008/lithtech, haekb, ltjs, relith, OpenBlood2 tweet...) are only extended where this survey looked deeper.
Markers: **[EVIDENCE]** read or measured by me, **[HYPOTHESIS]** inference, **[OPEN]** unresolved.

## 0. Bottom line

1. **No public engine source or matching decompilation of LithTech 1.0/1.5 exists.** What exists is (a) reverse-engineered *interface/struct*
   knowledge (Five-Damned-Dollarz: renderer interface, BaseObject, world BSP, model, DTX), (b) engine re-hosts that load the original
   CShell/Object (haekb/ltel for Shogo; OpenBlood2, closed so far), (c) file-format tools, (d) later-generation (LT2.2 "Talon", Jupiter)
   decompilations/sources. The only byte-matching LithTech decomp is `lemiur/AVP2-Reconstructed` (LT 2.2, VC6 SP5+PP).
2. **VC5 compiler binaries: the source is the GitHub org `archaic-msvc`** (`msvc500`, `msvc500sp1`, `msvc500sp2`, `msvc500sp3`).
   **decomp.me has no Visual C++ 5.0 at all** (only 4.0/4.1/4.2, 6.0/6.3/6.4/6.5/6.5pp/6.6, 7.0/7.1, 8.0/8.0p). I compared git blob SHAs of every
   file of our local `C:\tools\msvc5_rtm|sp2|sp3` trees with the archaic repos: all compiler/linker files are **byte-identical**
   (section 3.1). So archaic-msvc gives provenance and pinned revisions, but **no new build**: in particular no link 5.10.7287 and no c2 between 7153 and 7303.
3. **link 5.10.7287 was not found in any public source** (section 3.3). Microsoft's own KB lists only 5.00.7022 / 5.02.7132 / 5.02.7132 / 5.10.7303
   for VS97 RTM/SP1/SP2/SP3. Bracketing evidence puts 7287 at about late October 1997, i.e. an **SP3 pre-release** (hypothesis).
4. **VC5 SP1 and SP2 are the same compiler**: archaic's `msvc500sp1` and `msvc500sp2` have identical c1/c1xx/c2/link/cvtres/mspdb50
   (Microsoft KB: SP2 changed only `eecxx.dll` for VC++). So the SP matrix collapses to 3 distinct back ends: 7022 (RTM), 7153 (SP1=SP2), 7303 (SP3),
   plus the 7182 back end that is already in `C:\tools\msvc5_cc_vb5c2` (VB5 CCE).
5. Best new tooling to adopt: reccmp (annotations + reports), objdiff (x86 COFF) with synthetic target objects built from the PE
   (`lemiur` `mktarget.py`/`libmatch.py`/`relink.py` pattern), `sdw-decomp`/`lemiur` documented MSVC layout rules, ReproBit (has VC5 profiles pinned to archaic-msvc revisions).

## A. Existing Blood II / LithTech 1.x projects

Provenance classes: **official** (Monolith release), **RE** (reverse engineering of retail binaries), **clean-room**, **leak/unclear**, **tool**.
"Risk" = risk to *us* if we read or copy it. Rule for this repo: leak/unclear material is not used as source; structural cross-reference only, noted as such.

### A.1 LithTech 1.x specific

| project | URL | owner / last push | licence | what it concretely contains | relevance to us | provenance / risk |
|---|---|---|---|---|---|---|
| LithTech-1-Renderer | https://github.com/Five-Damned-Dollarz/LithTech-1-Renderer | Five-Damned-Dollarz / 2022-09-19 (314 KB) | none | D-language Vulkan renderer for the LT1 `.ren` interface. `source/renderer_interface.d`, `worldbsp.d`, `object/{baseobject,model,...}.d`, `texture.d`, `ltcore.d` with `static assert` sizes. | **High.** Struct sizes for the d3d.ren/soft.ren boundary and engine objects (list below). Cross-check against our Client.exe/d3d.ren. | RE of retail binaries by a hobbyist; reads original `Client.exe`/`d3d.ren` (cites addresses `Client.exe:0x0040b09a`, `d3d.ren @ 0x100374c2`). Borrows `DLink/DList` from the public Blood II `dlink.h`. Low risk; no licence, so use as notes, not copied code. Which build (B2 1.0 vs 2.x) it targets is not stated **[OPEN]**. |
| LithTech-1.5-Interface | https://github.com/Five-Damned-Dollarz/LithTech-1.5-Interface | same / 2021-10-06 | none; contains Monolith `EULA.txt` | Blood II/Shogo AppHeaders updated toward LT 1.5 using AVP2 SDK headers (client_de.h 51,153 B vs 48,295 B in B2; `LT_UNSUPPORTED`, vtable updates for ClientDE/ServerDE/PhysicsLT/CommonLT) + `Misc/*.h`/`.lib`. | Medium: shows which `ClientDE`/`ServerDE` functions changed between LT1.0 and 1.5 (diff against our AppHeaders). | Derived from the official Monolith source release + AVP2 SDK headers (official). Monolith EULA applies (§8b: no redistribution). |
| Blood2 (VS2019) | https://github.com/Five-Damned-Dollarz/Blood2 | same / 2021-11-04 | none; Monolith EULA | Official B2 source with VS2019 projects. README lists the **fixes needed for a modern compiler** (below). | Medium: a list of latent bugs/UB in the released source. We are matching, so these are *differences from shipping*, useful only to know which functions the original binary may miscompile or behave oddly. | Official source + hobbyist patches. Do not take the patches into the matching tree. |
| DTXTool, LithTracker | `.../DTXTool`, `.../LithTracker` | same / 2021 | none | 8-bit PNG -> LT1 DTX; LT1 music (`.dls .sty .sec`) tools. | Low (formats). | clean |
| ltel (+ ltel-shogo, IMAL) | https://github.com/haekb/ltel , https://github.com/haekb/ltel-shogo | haekb / 2021-08-05 | none | "Lithtech Engine Link": Godot-hosted engine that **loads the original Shogo CShell/Object.lto** and implements `client_impl.cpp`, `client_render_impl`, `client_object_impl`, `client_physics`, ... of the LT1 `ClientDE`/`ServerDE` vtables, over `LT1/AppHeaders`. Repo also commits prebuilt `CShell.dll/Object.lto/SRes.dll/CRes.dll` (Shogo). | **Medium-high.** Concrete example of what the engine must provide to the game DLLs; engine-function behaviour notes. | Clean-room API implementation against official headers. Committed Shogo binaries are third-party copies; do not take. |
| LithFix | https://github.com/haekb/LithFix | haekb / 2020-02-16 | none | DLL-proxy/detour fixes for NOLF. Also vendors NOLF `lithshared` (`ButeMgr.cpp`, `CryptMgr`, `blowfish.cpp`, `MFCStub/*.cpp`, `ltengineobjects.cpp`) - these come from the official NOLF release. | Low. Confirms again: **no `StdLith`/`LTGUIMgr` `.cpp`** in the NOLF release (headers only). | official parts |
| Blood2Talon | https://github.com/burmaraider/Blood2Talon | burmaraider / 2022-09-18 | none | Goal: Blood II object classes in Talon's DEdit (`B2BaseClass.cpp`, `LT2/sdk/inc/compat/*_de.h`). | Low. LT1-API-to-LT2 `compat` headers exist in the NOLF/AVP2 SDKs. | official headers |
| OpenBlood2 / NoMadEngine | announced: https://x.com/cyannick/status/2002296292408426577 ; forum https://forums.transfusion-game.com/viewtopic.php?t=12995 ; list https://blood-wiki.org/index.php/List_of_Source_Ports_and_Recreations | Yannick "demonixis" Comte / 2026-01 | **no public repo found** (GitHub account `Demonixis` has none) | Cross-platform remake that links the **original gameplay code** (modified for Mac/Linux) to an "OpenLithTech" SDL3/OpenGL engine wrapper; loads levels/textures/models; VR; Shogo too; "big effort to document everything". | Potentially the first open LT1 engine reimplementation; nothing to read yet. Watch for a release (docs on DAT56/ABC/DTX/`ILTClient` semantics). | clean-room per announcement; unverified. |
| "jmarshall23/Blood2" | https://deepwiki.com/jmarshall23/Blood2 (DeepWiki index) | jmarshall23 | `github.com/jmarshall23` and the repo return **404** (2026-10-06) | DeepWiki describes a "recreated engine" for Blood 2: 64-bit, Vulkan, ObjectDLL/ClientShellDLL, world editor, BSP compiler. | Unverifiable; repo withdrawn/renamed/private. **[OPEN]** | **Unknown provenance** (reimplementation vs. leak). Do not rely on it. |
| matt105/Blood-2-Port-VC- | https://github.com/matt105/Blood-2-Port-VC- | matt105 / 2017-11-17 | GPL-3.0 | **Empty**: LICENSE + one-line README. | none | n/a |
| videogamepreservation/blood2 | https://github.com/videogamepreservation/blood2 | / 2014-10-27 (archived) | none (Monolith EULA) | Mirror of the official B2 source (AppHeaders, Blood2Serv, ClientRes, ClientShellDLL, Misc, ObjectDLL, Shared, `softdib.ren`). Same as our `assets/blood2src`. | none beyond what we have; a convenient citation. | official |
| Katana-Steel/lithtech, MWisBest/lithtech, Lastnote/lithtech | e.g. https://github.com/MWisBest/lithtech | various / ~2012-15 | none | forks of jsj2008 | see jsj2008 | same as jsj2008 |
| jsj2008/lithtech | https://github.com/jsj2008/lithtech | jsj2008 / 2015-09-01 (30 MB, 9,150 files) | **none in repo**; README: "apparent GPL release" of Jupiter Ex PC Enterprise Edition Build 69 | CMake port of Jupiter-Ex engine (`runtime/`, `libs/stdlith,lith,ltmem,LTGUIMgr,rezmgr`, `sdk`, `tools`) + official game trees (`Blood2/`, `Shogo/`, NOLF, NOLF2, FEAR). The author **ported the Shogo game tree to the Jupiter engine** (so Shogo-API-to-newer-engine compatibility changes are in the history). The `Blood2/` dir is the official source release (`Readme.txt`, `EULA.txt`, `softdib.ren`). | Structural cross-reference for StdLith/LTGUIMgr/rezmgr class shapes only (already recorded; ≥0.93 header similarity for list primitives). | **Leak / unclear release (two generations after B2). Flagged: do not use as source.** Already handled in `external_material_survey.md` §4. |
| AVP2-Reconstructed (lemiur) | https://github.com/lemiur/AVP2-Reconstructed | lemiur / 2026-10-06 (created 2026-10-03; 102+ commits; 3.5 MB) | none | LT 2.2 "Talon" `lithtech.exe` 1.0.9.6 + `d3d.ren`, byte-matching with VC6 SP5 + Processor Pack (`/MT /O2`): 4,558/4,774 functions; **d3d.ren with VC6 RTM 12.00.8168 (48.9 % by bytes)**; reccmp-style `// FUNCTION: LITHTECH 0x...`; objdiff reports published on decomp.dev (`lithtech_1.0.9.6`, `d3dren_1.0.9.6`). Tooling in `tools/` (see B.7). | **Method reference** (very high), structure reference (medium: LT2 engine headers `include/` ~150, `ltdynarray.h`, `netmgr.h`, `d3dren/*`). LT2 != LT1. | RE of retail binary; README says the build needs "the Talon SDK and lithshared headers, **and the LithTech Jupiter source used as a reference for some headers**" - i.e. it consults the Jupiter leak. Names partly from burmaraider fork. **Risk: derived from Jupiter-source naming; do not import names/headers wholesale.** Tools (Python) are reusable ideas. |
| AVP2-Reconstructed (burmaraider fork) | https://github.com/burmaraider/AVP2-Reconstructed | pushed 2026-10-05 | none | Fork contributing renderer type/field names (`d3d.ren`). | see above | same |

**Structures documented by LithTech-1-Renderer (LT1, retail-binary derived; sizes asserted in D)** [EVIDENCE: read from source]:
`RenderStructInit` 424 B, `Mode` (= `RMode_t`) 420 B, `SceneDesc` 240 B (draw mode, per-pass tick pointers, camera, fov, object list, model hook), `MainWorld` 204 B (`self`@172),
`WorldBsp::Node` 52, `Surface` 92, `Leaf` 48, `Object` 296; `ModelNode` 56, `ModelVertex` 28, `ModelFace` 10, `ModelAnim` 116, `ModelData` >=252 (`nodes`@128, `node_count`@132,
`animations`@244, `animation_count`@248), `ModelObject.texture`@296; `DEPalette` 1048; `LTAllocation` 28, `LTFileStream` 32, `ObjectList` 24, `SoftSky` 24; `DString` data@20;
DTX header with `DtxVersion=-2`, 4 mip levels. `BaseObject` derives Model/WorldModel/Sprite/Light/ParticleSystem/LineSystem/Container. These are directly testable against `d3d.ren`/`Client.exe` in `assets/b2.*`.

**Modern-compiler fixes recorded by Five-Damned-Dollarz/Blood2** (README) [EVIDENCE]: `B2_LITE` (Shared/SharedDefs.h) was unset to enable effects/sounds; `CWeaponFX::GetImpactSound` rewritten (access violation);
`CCheatMgr::Check/Decrypt` changed/stubbed (access violation); many switch fall-throughs in `ClientShellDLL/*FX.cpp`; FlagStand `=` used instead of `==`; wrong loop stride in `CPolyGridFX`;
`CNewStatusBar` array delete; `Script` constructor initialises past array bounds; GameSpyMgr stubbed so server links; Nightmare Levels need both `_ADD_ON` and `_ADDON`; demo build uses `_DEMO`; defines `_CRT_SECURE_NO_WARNINGS` and `NO_STRICT` (>5000 warnings).
Relevance: the `B2_LITE` item is worth checking against our shipping-flag decision (shipping binary had which value?).

### A.2 File-format and tool projects (data structure evidence, none contain engine code)

| project | URL | last push / licence | covers | note |
|---|---|---|---|---|
| LTWorldConverter (`shogo` branch) | https://github.com/thecanonmaster/LTWorldConverter (branch `shogo`) | 2024-07 / none | **DAT v56 (Blood II / Shogo)** reader (`ltworldreader.pas`, `ltworlddata.pas`, `ltworldtree.pas`, `ltworldtypes.pas`, `ltworldobject.pas`) + LTA/ED exporter; master branch = v70 AVP2 | Pascal; best public v56 parser (WorldHeader, WorldInfo, WorldTree, WorldModel/WorldBSP). |
| RezExtractor, ABCD, EDUnpacker, d3d7fix_avp2... | https://github.com/thecanonmaster | 2024-07 / none | REZ, ABC->LTA, ED unpack | Pascal/C++ |
| gorez | https://github.com/K4rian/gorez | 2023-10 / MIT | REZ parser/extractor (Go) | format reference |
| io_scene_lithtech / io_scene_abc | https://github.com/haekb/io_scene_lithtech (also `Five-Damned-Dollarz/io_scene_lithtech`, upstream https://github.com/cmbasnett/io_scene_abc) | 2025-10 / GPL-2.0 | ABC v6 (Shogo) and v13 (NOLF) model import/export; format wiki at the cmbasnett repo | closest thing to ABC v6 doc (LT1 models) |
| DAT-Reader, godot-dat/abc/dtx-reader, msLTBImporter, DTX-EYES, LithtechDTX, LithTools (itch) | e.g. https://github.com/burmaraider/DAT-Reader , https://github.com/haekb/godot-dtx-reader , https://haekb.itch.io/lithtools | various | DAT 66/70 viewers, DTX, LTB | DAT 66 = LT1.5, 70 = AVP2, 85/127 = later (Kaitai: https://github.com/leoschur/kaitai_lithtech_dat_struct is v85 only) |
| LTDeditDocs | https://github.com/acegoibniu/LTDeditDocs | 2026-01 / CC-BY-4.0 | DEdit/tool feature docs | |
| gsmaster | https://github.com/maraakate/gsmaster | 2026-05 / none shown | GameSpy EncType 0/1 master-server emulator | helps GameSpyMgr behaviour only |
| Wiki | https://blood-wiki.org/index.php/LithTech | - | LT1.0: DAT v56, DTX v1, REZ; 1.5: DAT v66 | hub for links |
| ModDB tutorials | https://www.moddb.com/tutorials/upscaling-lithtech-10-engine-games ; https://www.moddb.com/tutorials/lith-tools-overview | - | LT1 data-format notes, tools | |

### A.3 LithTech 2.x / Jupiter material (structural evidence only; different generation)

| project | URL | note |
|---|---|---|
| relith | https://github.com/alex-nax/relith | LT2.x engine **replacement** (NOLF1 playable; AVP2 next; VR). No licence, 2026-09-29. Not LT1. |
| ltjs | https://github.com/bibendovsky/ltjs | NOLF2 source port on Jupiter source. |
| lithtech-singularity | https://github.com/Open-FoM/lithtech-singularity | Jupiter revamp (Vulkan/DX12). |
| globalops-modernization | https://github.com/ColettesCorvette/globalops-modernization | RE of a Talon game (MIT). |
| AVP2 mod/fix repos | https://github.com/acegoibniu/AVP2-Mod-Stub , `avp2-dinput`; https://github.com/thecanonmaster/d3d7fix_avp2 | how people hook LT2 `lithtech.exe`; Talon client/server DLL interface notes. |
| FEAR/NOLF2 modernizers | https://github.com/haekb/nolf2-modernizer , https://github.com/DR-89/fear-vr | later engines |

### A.4 Takeaways for us

* Cheapest concrete wins: (1) compare LithTech-1-Renderer struct sizes with our `d3d.ren`/`Client.exe`; (2) run `LTWorldConverter shogo` over B2 `.DAT` files to validate world-structure understanding;
  (3) diff `LithTech-1.5-Interface` AppHeaders against our `assets/blood2src/AppHeaders` and `ltsdk242` headers to see which engine entry points changed between builds (helps date engine revisions).
* Nobody has published a Client.exe/Server.dll function-level RE for LT1 (no names, no symbol CSV). The 22-beta debug `server.dll` and AVP2-Reconstructed remain our best anchors.
* **Watch**: OpenBlood2 release; any `jmarshall23` reappearance (treat as unknown provenance).

## B. Matching-decompilation tooling for MSVC (1990s) PE targets

### B.1 Tool capability table

| tool | URL | licence / activity | MSVC / PE capability | fit for us |
|---|---|---|---|---|
| **reccmp** | https://github.com/isledecomp/reccmp | AGPL-3.0 / 2026-10-05 | Annotation-driven (`// FUNCTION: MOD 0xaddr`, `STUB`, `TEMPLATE`, `SYNTHETIC`, `LIBRARY`, `VTABLE`, `GLOBAL`, `STRING`, `LINE`; `FOLDED` for ICF). Compares original PE with recompiled PE **using the recompiled PDB** (bundled `cvdump.exe`), per-function asm diff with relocation/const normalisation, `stackcmp`, `vtable`, `datacmp`, `verexp`, HTML/JSON reports, Ghidra import. README: "C++ compiled to 32-bit x86 with old versions of MSVC (like 4.20)"; newer MSVC "in progress". | **Good fit** for reporting/annotation. Unverified for VC5 PDBs (mspdb50 / PDB v5.0 vs. 4.20 PDB) **[HYPOTHESIS]**: needs a smoke test with `/Zi` build of CShell. Original needs no PDB. |
| **objdiff** | https://github.com/encounter/objdiff | Apache-2.0 / 2026-09-29 | Diffs relocatable objects incl. **x86/x86_64 COFF**, MSVC demangling, `objdiff.json`, report JSON for decomp.dev. Needs a *target object*, so the original must be delinked (B.4) or synthesised per function (lemiur `mktarget.py` writes per-function COMDAT-style COFF from the PE with relocation recovery). | **Good**; our existing `objmatch`/`pecompare` could emit `objdiff.json`. |
| **decomp.me** | https://decomp.me ; https://github.com/decompme/decomp.me , https://github.com/decompme/compilers | MIT / active | Runs `cl.exe /c` through **wibo** (not Wine). win32 compilers hosted: see B.2. **No Visual C++ 5.0.** Compile-only (no link), so link/Rich issues are out of scope. | Useful only for ad-hoc function scratches; **not available for VC5** unless a PR adds one (template `templates/win32/msvc.j2` takes a zip URL; archaic-msvc `.../archive/<rev>.zip` would fit **[HYPOTHESIS]**). |
| **decomp-permuter** | https://github.com/simonlindholm/decomp-permuter | MIT / active | README: MIPS(IDO/GCC), PowerPC, ARM32 only; **no x86/MSVC**. | Not usable as is. Reference implementations for VC6 C++: `lemiur/AVP2-Reconstructed` `tools/permute.py` (simulated-annealing source mutator, per-function scoring from checker output, private scratch compiles, timeout that kills `cl`/`c1xx`/`c2` children), `hillclimb.py` (statement-move/commute search), `inline_scan.py` (ballast/extra inline-call-site insertion for /Ob1 budgets), `flagscan.py` (flag-set sweep). |
| **ghidra-delinker-extension** | https://github.com/boricj/ghidra-delinker-extension | Apache-2.0 / 2026-09-26 | Exports selected Ghidra address ranges as relocatable **x86 COFF** (also ELF, OMF) with a **relocation-table synthesizer**. | Candidate to produce target `.obj` per source unit for objdiff, if we model module splits. lemiur/mktarget achieves the per-function version without Ghidra. |
| **wibo** | https://github.com/decompals/wibo | MIT / 2026-09-29 | Minimal Win32 loader for Linux/macOS; used by decomp.me for MSVC 4.x/6.x `cl.exe`; known issues closed: MSVC 4.2 hang, `/Z7` segfault, MSVC6 SP5 PP crash on invalid source; **open: `lstrcmpiW` missing for MSVC linker (issue #105)**. | We are on Windows: not needed; only if CI moves to Linux (compile-only is OK, link needs Wine). |
| **ReproBit** | https://github.com/isledecomp/reprobit | LGPL-3.0 / 2026-09-10, pre-release | Byte-identity framework: reproducible builds with Wine/native, declarative "interventions" with a cost/authenticity ledger (clean source vs. donor bodies vs. oracle copy), link ordering records, toolchain lock files. **Has profiles for MSVC 5.0 RTM/SP1/SP2/SP3 pinned to archaic-msvc revisions** (`src/reprobit/toolchains.py`); README: 4.2 has end-to-end proof, **5.0 profiles are "modeled", not yet proven**. | **Worth reading and possibly adopting** for the final "byte-identical modulo timestamp" certification and honesty accounting. |
| **MSVC portable trees** | https://github.com/archaic-msvc/* ; https://github.com/itsmattkc/MSVC420 , `MSVC400`, `MSVC600` ; https://github.com/isledecomp/MSVC600-8168 , `MSVC600-8447` | none (Microsoft binaries) | portable command-line toolchains | see B.3 |

### B.2 decomp.me win32 compiler inventory [EVIDENCE: `decompme/compilers` tree, `cromper/.../compilers.py`, `frontend/.../compilers.json`]

| id | display label | origin of binaries (from the Dockerfile) |
|---|---|---|
| msvc4.0 | Microsoft Visual C/C++ 4.0 | `itsmattkc/MSVC400` @821e942 |
| msvc4.1 | 4.1 | `github.com/decompme/compilers/releases/.../msvc4.1.tar.gz` |
| msvc4.2 | 4.2 | `itsmattkc/MSVC420` @df2c13a |
| msvc6.0 | 6.0 (RTM) | `OmniBlade/decomp.me/releases/download/msvcwin9x/msvc6.0.tar.gz` (6.26 MB) |
| msvc6.3 / 6.4 / 6.5 / 6.5pp / 6.6 | 6.0 SP3 / SP4 / SP5 / SP5+Processor Pack / SP6 | same release, `msvc6.3.tar.gz` 6.58 MB, `6.4` 6.60 MB, `6.5` 6.28 MB, `6.5pp` 6.67 MB, `6.6` 6.60 MB (release dated 2023-07-04) |
| msvc7.0 | 7.0 .NET 2002 | `roblabla/MSVC-7.0-Portable` |
| msvc7.1 | 7.1 .NET 2003 | its Dockerfile fetches the *`msvc7.0.tar.gz`* URL from the OmniBlade release (possible copy/paste quirk in the repo) |
| msvc8.0 / 8.0p | 8.0 / patched | `widberg/msvc8.0` @d6c4aa2 / @52c8293 |
| icc5.0.1-010525z | Intel C/C++ 5.0.1 w/ MSVC 6.0 | |
| (xbox360) msvc_ppc_14.00.2110, 16.00.11886.00 | | |

**There is no Visual C++ 5.0 (and no 5.x service pack) on decomp.me**; I found no open request issue in `decompme/decomp.me` or `decompme/compilers`. cl/c1/c1xx/c2 version strings for the 6.x entries were not extracted (would need the tarballs; not downloaded).

### B.3 Visual C++ 5.0 builds available publicly [EVIDENCE: GitHub trees + PE header range reads]

`archaic-msvc/msvc500`, `msvc500sp1`, `msvc500sp2`, `msvc500sp3` (no licence; Microsoft binaries; "stripped version that can reliably compile C++"; READMEs are copy-pasted and wrong (they claim 5.00.7022 for all)). Pinned commits used by ReproBit:
RTM `8abf95ce980161ad87b0b02402269cce76988953`, SP1 `401174749393c9991a6b91425a795e04e8bdeedb`, SP2 `4ebf02022705b4c9e9108d3ed3f286ed80ba2ed9`, SP3 `259a03f0bc863de5baf657ec064cb60cb20a2cdc`.

| file | RTM | SP1 = SP2 (identical blobs) | SP3 |
|---|---|---|---|
| cl.exe (driver) | 46,080 B, 11.00.7022 | same | same (**all four identical**; the driver is *not* the SP indicator, so the claim "cl 11.00.7022 = SP3" in other projects is meaningless) |
| c1.dll | 563,984 B, 11.00 (1997-01-23) | 565,008, 11.00.7113 (1997-04-24) | same as SP1 |
| c1xx.dll | 1,047,312, 11.00 (1997-01-23) | 1,049,360, 11.00.7149 (1997-05-30) | 1,051,408, 11.00.7303 (1997-11-04) |
| **c2.exe** | 630,544, 11.00 (1997-01-23 04:36) | 633,616, **11.00.7153** (1997-06-05) | 660,240, **11.00.7303** (1997-11-04 02:04) |
| link.exe | 359,424, 5.00.7022 (1997-01-23) | 392,704, **5.02.7132** (1997-05-13; optional header 5.0) | 464,896, **5.10.7303** (1997-11-04; Rich: Linker510 7303, Cvtres 1668) |
| cvtres.exe | 16,144 (4.00, 1996-07) | 16,144 | 15,120, 5.00.1668.1 (1997-09-20) |
| mspdb50.dll | 167,424 | 174,592 | 174,592 |
| msdis100.dll | 117,520 | 127,760 | 127,760 |
| libcmt.lib | 951,142 | 952,760 | 952,914 |
| libc.lib | 898,826 | 900,472 | 900,626 |
| nafxcw.lib | 7,712,394 | 7,719,382 | 7,720,024 |
| crt/src | absent | 98 files (CRT C sources shipped with VC) | 98 files |

* `msvc500sp3` also contains the CRT **sources** (`crt/src`, 98 files) and MFC sources (`mfc/src`, all repos) - useful to reconstruct/identify CRT/MFC code in the Server (static MFC) residual.
* Microsoft KB (Q170367, Q172610): link.exe 5.00.7022 / 5.02.7132 / 5.02.7132 / **5.10.7303** and `eecxx.dll` 5.00.7122 / - / 5.00.7198 / 5.00.7198 for Release/SP1/SP2/SP3; SP2 "includes all of the fixes in SP1" and for VC++ only touched the debugger EE (this agrees with the identical archaic SP1/SP2 compiler blobs).
* **All files in our `C:\tools\msvc5_rtm`, `msvc5_sp2`, `msvc5_sp3` that I compared have the same git blob SHA as the corresponding archaic repo** (cl, c1, c1xx, c2, link, cvtres, mspdb50, msdis100, lib). So `msvc5_sp2` == `msvc500sp1` == `msvc500sp2` for the compiler (hence `msvc5_sp2` adds nothing over a hypothetical SP1).
* Other VC5-family back ends we already hold: `C:\tools\msvc5_cc_vb5c2` c2 **11.00.7182** (1997-07-02), German SP3 `c1xx` 1,086,736 B (c2 7303, same as SP3), PSDK-Nov-1997 `link.exe` **5.00.7168** / 5.00.1641.1 (1997-08-24, no Rich header).
* **No VC5 Processor Pack exists in anything I found.** `vcpp5.exe` ("Visual C++ Processor Pack") is the **VC6 SP5** pack (Rich prodid 48/49, Utc12.2 build 9044). The "Processor Pack" item in the task is therefore a VC6-only concept **[EVIDENCE from Devilution Rich-header table and lemiur `pefacts.py`]**.
* VC5 Learning/Standard Compiler: skips back-end optimisation entirely (`mk4decomp/docs/MSVC50.md`: banner "Standard Compiler" vs "Optimizing Compiler"). Not our case (our builds use the Optimizing compiler).

Codegen differences between the VC5 builds: **no public document found** (KB Q178335 lists only front-end ICE fixes). Our own data is the only evidence: Object `/G5 /O2` matches 64.9 % (RTM) vs 95.6 % (SP3), with the remaining SP3 differences being scheduling permutations (`docs/toolchain.md`). Back ends we can still test: 7153 (SP1/SP2) and 7182 (VB5 CCE) - **recommended next run of `scripts/measure.py`** if not yet done **[OPEN]**.

### B.4 link.exe 5.10.7287 - identity [OPEN; evidence and hypotheses]

What I could establish:
* [EVIDENCE] No public document, KB article, Rich-header database (richprint `comp_id.txt`, binref `rich.json`, DiE), or GitHub code search mentions "5.10.7287"/Linker510 7287. `comp_id.txt` knows only 7303 for Linker510 and e.g. build 7291 = VC6-era `OLDNAMES.LIB`, 7299 = MASM 6.13.
* [EVIDENCE] Official VS97 numbering: RTM 7022, SP1/SP2 7132 (link 5.02), SP3 7303 (link 5.10). The Platform SDK Nov 1997 linker in our tree is 5.00.7168 (1997-08-24). SP3's `cvtres` 5.00.1668.1 is dated 1997-09-20 and is the cvtres recorded in all Blood II modules (Rich prodid 6).
* [EVIDENCE, local] Over all PE files in `assets/`, 7287 is the linker of: `Launch.dll` (1998-09-13), `ima.dll` (1998-10-08/30), `softsnd.dll`, `d3d.ren`, `soft.ren`, `Client.exe` **1.0**, `Server.dll` (1.0-2.1), `DEdit.exe` (1999-01-14). Games modules too per `docs/toolchain.md`. No Microsoft/third-party binary I could scan uses it. **Observation:** `Client.exe` 2.0/2.1 has *no* Linker510 entry (Rich = Cvtres 1668, Import0 x60, Linker600 8168 x3, Linker512 8034 x5), while PE header says 5.10 - the 2.x client was linked differently from the other engine modules **[OPEN: worth a dedicated look]**.
* [HYPOTHESIS] Interpolating 7168 (Aug 24) -> 7303 (Nov 4) gives ~1.9 builds/day, so 7287 is about 8 days before SP3's link, i.e. **late October 1997**, after the SP3 `cvtres` (Sep 20). Most likely product: a **Visual Studio 97 SP3 pre-release (beta/RC) or an early SP3 slipstream/hotfix drop**, or a Microsoft-internal drop given to partners. Monolith used it from at least Sep 1998 across engine and game teams, which suggests one shared installed toolchain, not a per-developer download.
* Candidate places to look (not done): MSDN Library/VS97 subscription discs from Q4 1997-Q1 1998, "Visual Studio 97 SP3" CD (IA `Microsoft_Visual_Studio_97_Service_Pack_3_X03-50158_1997`, 305 MB; `vs97sp3`) - compare its `link.exe` against 7303; later Platform SDK / Win32 SDK bin directories (Jan-Sep 1998); Windows NT 4.0 DDK / Windows 98 DDK (they ship no compiler per MS, so unlikely); Visual J++ 1.1/InterDev SP3 CDs. A cheap scan: run `scanrich.py`-style Rich-header checks over any MS-built PE from late 1997-1998 (a MS DLL linked by 7287 would date it); our DX6 SDK trees contain no PEs.

### B.5 How other VC5/VC6 projects identified toolchains (documented learnings)

| project | compiler | what they learned | URL |
|---|---|---|---|
| **Devilution** (Diablo 1) | **mixed**: VC6 SP3-class compiler `/O1` + **VC5 SP3 linker 5.10.7303** | Rich header gave Linker510 7303, Cvtres 1668, Linker600 8447, Utc12.2 build 9044 (Processor Pack x72), Linker512 9049. A VC6 compiler's `.lib` made with `lib /LINK50COMPAT` is linkable by the VC5 linker; PE header still says 5.10. Page-size rounding, `/O1` shown by `and byte [ecx],0` and inter-function padding. Binary size bracketing by SP excluded SP2/SP4/SP5. Timestamp of the exe bounded the newest service pack. | https://github.com/diasurgical/devilution (issue #111), `docs/BACKGROUND.md` |
| **mk4decomp** (Mortal Kombat 4 PC 1998) | **VC5, 100 % function match** (2,914) | Rebuild by custom mini-linker overlay of `.obj` functions onto the original PE (scaffold: header/IAT/.rdata/.data/.rsrc from original). ~49 % of functions are pure C; the remaining ~896 are `__asm` "NON-COAXABLE" (register-allocator quirks: flag preservation across stores, SIB forms, byte-register peepholes). **Caution: claims "SP3 = cl 11.00.7022" (that is just the unchanged cl driver) and "link 5.00.7022"; not a rigorous SP identification, and not a clean C match.** Documents Standard-vs-Optimizing compiler pitfall. | https://github.com/nathan-casabieille/mk4decomp (docs/MSVC50.md, MATCHING.md) |
| **sdw-decomp** (Sheep, Dog 'n' Wolf) | VC6 SP5 + PP, link 6.00.8447 | 3,305/3,305 functions, 328 objects byte-identical in the original link order, **stand-in objects** for code the linker discarded (they steer which COMDAT copy ICF keeps, CRT pull-in order, a count in the header); **ICF survivor chosen by MSVCRT's qsort**; measured compiler rules incl. **uninitialised-globals (.bss) ordered by a hash of the name** (`(h ^ (h>>16)) & 1023`, `h=(h<<2)+(h>>4)+c`), /Ob1 inline budget, literal ordering. Rules are for VC6 - the hash may or may not be unchanged in VC5 **[HYPOTHESIS]**. | https://github.com/SheepStealer2001/sdw-decomp (`src/README.md`) |
| **lemiur/AVP2-Reconstructed** | VC6 SP5+PP (engine); VC6 RTM (`d3d.ren`) chosen per module from Rich header | per-module compiler/flags, `icfscan.py` (identical-COMDAT-folded addresses), `libmatch.py` (identify prebuilt CRT/STL/WONAPI/StdLith objects in the image by byte+reloc consistency, several LIBCMT variants RTM/SP3/SP5/SP6 with priority), `relink.py` mixed relink with stand-in data/imports and `/ORDER`, `pefacts.py` Rich decoding, unit splits recovered from the binary layout (`d3dren_units_*.py`). | https://github.com/lemiur/AVP2-Reconstructed |
| **CMR2Decomp** | VC6 SP3 (Rich build 8447) | Uses reccmp + a `fetch_vc6sp3.py` to overlay SP3 compiler passes onto a VC6 tree; runs under Wine. | https://github.com/pablocpas/CMR2Decomp |
| **isledecomp/isle, racers** | VC4.20 / VC6 | reccmp origin; "compiler entropy" (path length in debug info, declaration order, parallel `cl`, link order; MSVC 4.2 has small path buffers: short project paths). | https://github.com/isledecomp/isle , https://github.com/isledecomp/racers |
| SummonerDecomp | MSVC 6 `cl` 12.00.8804 `/O2` (itsmattkc/MSVC600) | objdiff + decomp-toolkit pipeline on decomp.dev | https://github.com/AARosson48/SummonerDecomp |
| oregontrail-win32-decomp | VC 4.0 | decomp.dev listed | https://github.com/emoluvjd2/oregontrail-win32-decomp |
| OpenRCT2 / fallout-ce / CorsixTH | n/a | **reimplementations / behaviour-equivalent**, not matching decomps; no compiler learnings. StarCraft/FF7 PC: referenced by lists only, not examined. | |

General learnings recorded across these (all [EVIDENCE] from the cited sources, none re-measured by me): (1) Rich header identifies tools but not the *product*; SP cannot be read from `cl.exe`; (2) mixed tool generations in one link are common (VC6 compiler + VC5 linker via `/LINK50COMPAT` in Devilution; Client.exe 2.x in our data looks similar); (3) match unit = original `.obj`, ordered as in the original link, with stand-ins for discarded objects; (4) /Gy COMDAT order, ICF and CRT order change addresses even if all functions match; (5) data (.bss/.rdata) ordering depends on names/definition order, so names matter; (6) keep a "honesty ledger" for non-clean matches (ReproBit).

## Recommended adoptions (ranked)

1. **Treat `archaic-msvc/msvc500*` as the canonical, pinnable VC5 source** and record the four pinned commits + git blob SHAs in `docs/toolchain.md`. Confirms our trees are the complete set of *public* VC5 builds. Drop `msvc5_sp2` from the matrix as a separate entry (it is `msvc500sp1`), or keep it only as an alias. Value: stops the "is there another SP?" search for public sources.
2. **Spend effort on the missing back end/linker by bracketing, not searching**: run `measure.py` with c2 7153 (SP1/SP2) and 7182 (VB5 CCE) if not done. The facts in B.4 say Monolith's link (7287) postdates cvtres 1668 (Sep 1997) and predates 7303 (Nov 1997): look for **SP3 pre-release/early media** (MSDN Q4-1997 discs, VS97 SP3 CD variants) and compare `link.exe`/`c2.exe`. Hypothesis: the same pre-release c2 explains Object's 4.4 % residual.
3. **Adopt objdiff + a PE-to-COFF "target object" generator** (port of lemiur `mktarget.py` ideas) so every function result is an `objdiff` report (x86 COFF supported) and can feed decomp.dev-style progress; our linked-image `pecompare` stays authoritative.
4. **Adopt reccmp annotations (`// FUNCTION: CSHELL 0x...`) for the no-source engine modules** (Client.exe, Server.dll, d3d.ren) when decompilation starts; first smoke-test reccmp on a `/Zi` VC5 build of CShell (PDB v5 compatibility untested **[HYPOTHESIS]**).
5. **Mine LithTech-1-Renderer for structure sizes** (A.1) and test them against `d3d.ren`/`Client.exe` in `assets/b2.*`; and the 22-beta debug `server.dll` for names. These are the only public LT1 RE facts.
6. **Read the sdw-decomp "compiler rules" and the lemiur tools** (`libmatch.py`, `relink.py`, `icfscan.py`, `permute.py`) before building our own relinker/permuter: .bss ordering by name hash, /Ob1 inline budgets, stand-in objects for ICF/CRT order. Verify each rule on VC5 before relying on it (all were measured on VC6).
7. **Look at ReproBit** for the final certification/authenticity ledger and its VC5 profile definitions (not proven for 5.0 by its own README).
8. **Investigate `Client.exe` 2.x linker anomaly** (no Linker510 entry; Linker600 8168 x3 + Linker512 8034 x5): it suggests a VC6-linker step in the client build. Cheap, local, and may explain why the engine pins were hard to reproduce.
9. **Decide a stance on `jsj2008/lithtech` and `jmarshall23/Blood2`**: leak/unknown provenance, keep out of the source tree; use only generic knowledge (already so in `external_material_survey.md` §4).
10. Optional: contribute VC5 (archaic-msvc) as a compiler to decomp.me/compilers (Dockerfile from `templates/win32/msvc.j2` + `values.yaml`), which would make VC5 scratches shareable. Low priority; Microsoft binaries.

## Not verified / limits
* PE header range reads for archaic repos were of `master` at survey time; files could change (pin by commit).
* decomp.me cl/c1/c2 version strings for 6.x were not extracted. reccmp VC5 PDB support, ReproBit VC5 proof, wibo+VC5 and decomp.me VC5 are all untested.
* Twitter/X posts, DeepWiki and blood-wiki pages were read through search snippets/fetch summaries only.
* No Doomworld, planetblood or SourceForge project dealing with Blood II engine RE turned up; ModDB pages were not fetchable. "Blood 2 Extra Crispy" (source released, v6.1 Feb 2022) and "Fix Pack/Fix Compilation" are mods/fixes on ModDB (https://www.moddb.com/games/blood-2-the-chosen/downloads); not engine work.


## Measured relevance of jsj2008/lithtech (coordinator, 2026-10-06)

Cloned to `assets/external/jupiter_jsj2008` (commit `0eab18289bed72879eddb648d3311075b108cf46`,
2012-08-27). Provenance: README claims an "apparent GPL release" of LithTech Jupiter Ex (PC
Enterprise Edition Build 69); **no licence file** -> UNCLEAR. Used as labelled evidence only; no code
is copied into this repository.
- `Blood2/` is byte-identical (627/627 files) to the official Blood II source release.
- String-literal ancestry vs Blood II 2.1 engine binaries (literals >= 8 chars found in the binary):
  `runtime/shared/src/engine_vars.cpp` 50 (Client.exe + Server.dll),
  `runtime/render_a/src/sys/d3d/rendererconsolevars.h` 30 (d3d.ren, soft.ren),
  `runtime/kernel/src/sys/win/input.cpp` 23, `runtime/client/src/consolecommands.cpp` 22,
  `shellnet.cpp` 14, `clientmgr.cpp` 13, `kernel/src/sys/win/client.cpp` 11,
  `server/src/s_concommand.cpp` 11, `servermgr.cpp` 8, `d3d_device.cpp` 8, `dsys_interface.cpp` 8,
  `netmgr.cpp` 7, `world_shared_bsp.cpp` 6, `libs/rezmgr/rezutils.cpp` 4, `sound/soundmgr.cpp` 4
  (67 files with any overlap). Conclusion: shared ancestry of console variables/commands, client/
  server managers, input, networking, world BSP and REZ code -> useful for subsystem attribution and
  naming hypotheses (class `SIBLING_SOURCE_GUIDED`, later generation); far too diverged to transplant.
