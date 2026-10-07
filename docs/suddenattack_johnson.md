> Historical pass report. One-off helpers cited below were retired by the private workflow migration; recover them from commit 369fe26 for historical pass reproduction. Current builds and experiments use [WORKFLOW.md](WORKFLOW.md).

# Sudden Attack "Johnson" engine tree: catalogue and differential mining

Survey date: 2026-10-06. Evidence only (see section 1, provenance). No text of this tree is stored in the repository: this
note, the scripts and the JSON outputs hold paths, function names, counts and similarity numbers only.
Machine-readable outputs: `analysis/suddenattack_johnson.json` (file map), `analysis/suddenattack_strings.json`,
`analysis/suddenattack_names.json`, `analysis/suddenattack_lines.json`, `analysis/suddenattack/*.json` (compile/sweep results).

## 0. Bottom line

* Johnson is a **LithTech Jupiter-generation engine (DX8 era) plus Sudden Attack game-specific edits**. 1,795 of the 3,409
  source/header files of `Johnson_Engine` + `Johnson_Libs` are line-for-line (comment/whitespace-normalised) identical to a file in the
  two Jupiter clones, 480 more are within 15 % of one; only 27 non-tool, non-third-party files exist in Johnson alone, and they are
  Sudden Attack features (packet debug, GameGuard, Bink/Smacker headers, SIMD transforms, DX8 pixel-shader manager, MBCS helpers).
* **For Blood II it adds nothing beyond Jupiter and AVP2-Reconstructed.** Numbers:
  * string ancestry: of the 1,043 first-party strings in Client.exe, 355 occur in Johnson (34 %), 411 in Jupiter, 372 in AVP2; Jupiter
    union AVP2 explain 504 (48 %). Strings explained by Johnson and by neither other tree: **0** in Client.exe, Server.dll, d3d.ren and
    soft.ren (10 / 2 / 0 / 0 before a raw-text re-check against all Jupiter/AVP2 files, all of which are found there).
  * compiled head-to-head (VC5 SP3 /O2, Blood II's toolchain), per Blood II function: Johnson vs Jupiter is equal on 678 of 698
    paired Client.exe functions (131,959 of 136,027 B); Jupiter is closer on 13 (3,124 B), Johnson on 7 (944 B). **Functions where Johnson is
    closer than both AVP2 and Jupiter: 0 in Client.exe, 3 (395 B, all spurious) in Server.dll.**
  * the only extra reach over AVP2 is the *Jupiter family itself* (Johnson is textually the same code): near seeds on 57 non-strict
    Client.exe functions (6.3 KB, of which 1.5 KB name-paired) and 21 Server.dll functions (1.6 KB), concentrated in AVP2-less units
    (`winclientde_impl.cpp`, `udpdriver.cpp`). Section 6 lists them; they are Jupiter evidence, not Johnson evidence.
* No LT1-era implementation is preserved only in Johnson. The one place with an older form, `Johnson_Engine/Tools/shared/engine`
  (an orphaned, stripped copy of an earlier engine snapshot: object/BSP linking declarations, an older 1,197-line `3d_ops.h`), was
  measured and gives nothing above AVP2 (section 5.4).

## 1. Catalogue record

| field | value |
|---|---|
| URL | https://github.com/robertveloso/suddenattack_legacy |
| local clone | `assets/external/gh_suddenattack`, commit `05ff49cced2ba651c25c18379fed156c58a577d7` (author date 2020-05-07) |
| size | pack 50.1 MiB; working tree 245 MB, 7,844 files (excluding `.git`), plus `data.zip` 1.96 MB |
| top level | `code` (7,760 files, 215 MB), `data` (13 files, 23 MB: SQL-Server database files; not opened), `launcher` (68 files, 9.5 MB: a .NET launcher, VS2010 solution), `data.zip` |
| `code/` | `Johnson_Engine` 3,735 files / 92 MB; `Johnson_Libs` 746 / 7.9 MB; `Johnson_Client` 2,748 / 94.7 MB (Sudden Attack game code: ClientShellDLL, ObjectDLL, ClientRes, ServerRes, ServerApp, Launcher, autorun); `server` 516 / 18.9 MB (the online game server: Netmarble/Casual/Jolyo/GameServer libs, VS2008); `directx` 12 DX8 headers; `CurseFilter.lib`, `d3dx8.lib` |
| `Johnson_Engine` | `Runtime` (client, server, kernel, shared, world, model, physics, sound (DX8 driver), ui, info, esd, controlfilemgr, render_a (D3D8 shader renderer + null/shadows), render_b, winbuild), `Libs` (EngineModelLib, ExternalESD, LTAMgr, ltmem, rezmgr), `ClientFx`, `SDK` (Inc, Rez, win), `Tools` (DEdit, ModelEdit, FxED, PreProcessor, LithRez, Max/Maya plug-ins, ...) |
| `Johnson_Libs` | Lith, StdLith, ButeMgr, CryptMgr, DibMgr, GenRegMgr, MFCStub, RegMgr/RegMgr32, STLPort-4.0, ZLib, build batch files |
| languages | C/C++ (2,283 `.cpp`, 56 `.c`, 3,457 `.h`), C# (launcher), resource scripts (69 `.rc`), LTA/other game data |
| build files / compiler generation | 102 `.dsp` (98 "Format Version 6.00", 4 "60000") + 31 `.dsw` = **VC6**; `vc60.pdb` files; every committed PE has linker 6.0; engine also has `Engine.sln` (VS2003 format 8.00), `build7.bat` scripts and one `LIB_D3DRender.vcproj` (7.10) = VC7.1 path; `server/` is VS2008 (`Test.sln` format 10.00, 8 `.vcproj`) |
| committed binaries | 25 dll / 45 lib / 15 exe / 9 pdb, among them prebuilt engine outputs: `Runtime/winbuild/lithtech/SuddenAttack.exe` (2.88 MB), `winbuild/server/server.dll` (0.90 MB), `LTMsg.dll`, `sound/src/sys/s_dx8/SndDrv.dll` (PE timestamps 2008-12-04), `Johnson_Client/Launcher/SuddenAttack.exe` (2007-07-31), `FxED.exe` (2002-10-08); the rest is third-party (3ds Max/Maya SDK libs, Bink/Smacker, RealArcade) |
| engine headers | file banners read "LithTech Inc., 1996-2000" (67 `Runtime` files also name Touchdown/Monolith); SDK = Jupiter interface set (`ilt*`, `cui*`, WorldTree, LTShader, `ltpixelshadermgr`) |
| provenance class | **unclear / leaked commercial source re-hosted on GitHub** (game by Nexon/GameHi, 2005, on a licensed LithTech Jupiter-family engine). Not an official release. Evidence only |
| licence status | no `LICENSE` or README at any level; no redistribution right. Rule applied here: read and measure only, never copy text into this repository, never compile it into a deliverable |
| survey row (for `docs/external_material_survey.md`) | `gh_suddenattack` / 7,844 files / 245 MB / provenance unclear / LT Jupiter-family (DX8) + Sudden Attack game code / measured: textually Jupiter plus game edits, adds nothing to Blood II beyond Jupiter + AVP2 (this note) |

Date reading: the clone's commit date is 2020, the code itself is 2002-2008 (see PE timestamps). Johnson uses DX8
(`d3d8*.h`, `d3dx8.lib`, `LIB_D3DRender`), while the Jupiter clones' headers use d3d9, so by DirectX generation Johnson looks
like an **earlier** Jupiter snapshot than "Enterprise Edition Build 69" (hypothesis; not needed for any conclusion below).

## 2. Differential map (Johnson_Engine + Johnson_Libs vs Jupiter and AVP2-Reconstructed)

Tool: `scripts/johnsonmap.py` (output `analysis/suddenattack_johnson.json`, one row per file: class, best Jupiter and AVP2 counterpart
and similarity). Comparison unit: normalised source lines (comments stripped, whitespace collapsed, blank/brace-only lines dropped);
similarity = difflib ratio over the line sequences; counterparts searched by base name and by shared-line index in
`gh_jupiter` + `jupiter_jsj2008` (10,877 code files) and `gh_avp2_recon` (323). Classes: IDENTICAL_TO_JUPITER (sequence
equal), NEAR_JUPITER (ratio >= 0.85), DIVERGENT (counterpart exists, best < 0.85, best of either tree >= 0.25), JOHNSON_ONLY
(nothing >= 0.25). `closer_to_avp2` = AVP2 ratio exceeds the Jupiter ratio by >= 0.05.

| class | .cpp/.c files | bytes | headers | bytes | all | bytes |
|---|---:|---:|---:|---:|---:|---:|
| IDENTICAL_TO_JUPITER | 718 | 4,637,683 | 1,077 | 3,334,237 | 1,795 | 7,971,920 |
| NEAR_JUPITER | 271 | 6,579,759 | 209 | 1,941,341 | 480 | 8,521,100 |
| DIVERGENT | 94 | 1,844,151 | 76 | 531,112 | 170 | 2,375,263 |
| JOHNSON_ONLY | 174 | 1,713,775 | 790 | 6,205,615 | 964 | 7,919,390 |

The JOHNSON_ONLY bulk is not engine code: STLPort-4.0 (371 files, 2.4 MB), 3ds Max/Maya SDK files under `Tools/Plugins/sdkfiles`
(389 files, 3.6 MB), RealMedia ExternalESD (66 files, 0.7 MB), zlib (12), and tool sources. By area (files; IDENT / NEAR / DIV / ONLY):

| area | files | I / N / D / O | note |
|---|---:|---|---|
| Runtime | 871 | 584 / 217 / 47 / 23 | the engine proper |
| Johnson_Libs (Lith, StdLith, ButeMgr, ...) | 97 | 79 / 12 / 3 / 3 | |
| Libs (rezmgr, ltmem, LTAMgr, EngineModelLib) | 60 | 54 / 6 / 0 / 0 | |
| ClientFx | 68 | 58 / 10 / 0 / 0 | |
| SDK | 129 | 95 / 26 / 7 / 1 | |
| Tools | 1,718 | 923 / 206 / 101 / 488 | editors, plug-ins |
| ExternalESD / zlib / STLPort | 71 / 23 / 372 | - | third party |

"Core" = Runtime + Libs + ClientFx + SDK + Johnson_Libs minus third-party: 1,225 files, 10.04 MB = 870 identical (3.97 MB),
271 near (4.72 MB), 57 divergent (1.11 MB), 27 Johnson-only (0.23 MB).

* **Closer to AVP2 than to Jupiter ("older form"): 2 files.** `Johnson_Libs/Lith/baselist.cpp` (Jupiter 0.90, AVP2 1.00: AVP2 already
  carries the identical text) and the tool copy `Tools/shared/engine/counter.cpp` (0.57 vs 0.80, 55 lines). Nothing else; AVP2 recon
  contributes few engine files, so this probe is weak for the engine, but see the line-level and compile probes below.
* **DIVERGENT in the Blood II engine path** (Johnson edited vs Jupiter; Jupiter / AVP2 best ratio): `kernel/net/src/sys/win/udpdriver.cpp`
  (0.81 / 0.08), `client/src/clientmgr.cpp` (0.77 / 0.17), `client/src/shellnet.cpp` (0.77 / 0.12), `kernel/src/sys/win/client.cpp`
  (0.79 / 0.15), `kernel/net/src/netmgr.cpp` (0.81 / 0.18), `client/src/clientshell.cpp` (0.72 / 0.19), `shared/src/concommand.cpp`
  (0.59 / 0.42), `shared/src/engine_vars.cpp` (0.81 / 0.57), `world/src/fullintersectline.cpp` (0.71 / 0.58), `ui/src/cuivectorfontOriginal.cpp`,
  `kernel/net/src/packet.h`, and in the renderer `render_a/src/sys/d3d/*` (18 files, 0.32 MB) and `render_b/.../d3ddrawprim.cpp`.
  Johnson's own edits (reading the diff of `serverde_impl.cpp` as the sample): added server-to-client effect messages, a pitch
  getter, debug packet tracing, developer-tagged patches (137 bracketed all-caps developer tags in comments across 47 differing runtime files).
* **JOHNSON_ONLY in the engine path** (23 `Runtime` files): `kernel/net/src/NFPacketDebug.*`, `kernel/src/sys/win/{HGameGuard,NFMngr,GameUtil,HError}.h`
  (packet/anti-cheat/error plumbing), `kernel/src/sys/win/{bink,smack,rad,radbase}.h` (video SDK headers), `render_a/src/sys/d3d/{SimD_Utilities,SimD_Transforms,pixelshadermgr,d3d_rendershader_base}`,
  `shared/src/sys/win/shellbind.*`, `ui/src/MBCSUtil.*`, `Johnson_Libs/StdLith/Sys/compressedio.*`. All are Sudden Attack additions.
* Renderer: `render_a`/`render_b` source+headers = 164 files, 1.53 MB; 139 are identical/near Jupiter. Against AVP2's `d3dren` the
  best line similarity averages 0.04 (max 0.57, five small headers >= 0.3): the DX8 shader renderer shares essentially nothing with the
  DX7 renderer that descends from Blood II's d3d.ren.

Line-level "older form" probe (`scripts/johnsonlines.py`; core Runtime/Libs/ClientFx files that differ from Jupiter): 4,808 lines are
Johnson-only; 4,179 occur nowhere else (new), 356 elsewhere in Jupiter (moved code), 273 (5.7 %) in AVP2; conversely Jupiter has
5,385 lines Johnson lacks, 193 of which are in AVP2. The two directions are balanced: Johnson does not systematically keep an older form.

## 3. String ancestry against the Blood II binaries (`scripts/johnsonstrings.py`, rules of `scripts/srcsim.py`)

First-party printable strings (>= 8 chars, >= 3 letters, not in the MSVC5 CRT/MFC libraries); a source literal explains a binary
string it is contained in. "U or A" = explained by Jupiter or AVP2-Reconstructed.

| binary | strings | Johnson | Jupiter | AVP2 | U or A | Johnson not in Jupiter/AVP2 |
|---|---:|---:|---:|---:|---:|---:|
| Client.exe | 1,043 | 355 (34.0 %) | 411 (39.4 %) | 372 (35.7 %) | 504 (48.3 %) | 0 |
| Server.dll | 577 | 168 (29.1 %) | 212 (36.7 %) | 194 (33.6 %) | 265 (45.9 %) | 0 |
| d3d.ren | 281 | 96 (34.2 %) | 114 (40.6 %) | 170 (60.5 %) | 194 (69.0 %) | 0 |
| soft.ren | 190 | 60 (31.6 %) | 76 (40.0 %) | 90 (47.4 %) | 106 (55.8 %) | 0 |

Johnson is a strict subset of Jupiter + AVP2 for every binary; the heaviest Johnson contributors are the same files the other
trees have (`engine_vars.cpp` 43 / 42 strings in Client / Server, `consolecommands.cpp`, `input.cpp`, `shellnet.cpp`, `s_concommand.cpp`,
`udpdriver.cpp`, `netmgr.cpp`). For the renderers AVP2's d3dren explains 60 % / 47 % and Johnson 34 % / 32 % (its hits are the console
variable header and the shared engine files, 19 and 11 strings not in AVP2, all present in Jupiter): **renderer ancestry runs through
AVP2, not Johnson**.

## 4. Name ancestry (`scripts/johnsonnames.py`)

Blood II atlas names (held names + Shogo sibling symbol names, last identifier), tested as identifiers in each tree:

| module | names | in Johnson | in Jupiter | in AVP2 | Johnson only |
|---|---:|---:|---:|---:|---:|
| Client.exe | 2,120 | 1,310 | 1,366 | 1,437 | 7 |
| Server.dll | 1,409 | 774 | 819 | 811 | 7 |
| d3d.ren / soft.ren | 242 / 295 | 41 / 44 | 43 / 45 | 43 / 44 | 2 / 3 |

The Johnson-only identifiers are all in `Tools/` (`VisitPVS`, `obj_AddNodeObjToBsp`, `obj_FindMinimumNode`, `obj_RemoveNodeObjFromBsp`,
`w_GetInfoString`, `ReadTraverseBit`, `r_GetSphereClipMask`, plus compiler-internal `__lock`/`__shift`): they come from the orphaned
older engine copy of section 5.4 and are declarations, callers or one inline helper, not implementations the atlas lacks.

## 5. Compiled triage against Blood II (`scripts/johnsonsweep.py`, `johnsoncompare.py`, `johnsonrelevance.py`)

Method: the same machinery as `scripts/seedsweep.py` (imported, not modified): compile each unit natively with VC5 SP3 `/O2 /Ob2 /GX`
(Blood II's compiler) with the project's include set and defines, pair every Blood II function with its best compiled seed function
(by name key, then by semantic-event 4-grams), classify with `scripts/deltaclass.py`. Three seed sets, all under identical
naming data and flags: **AVP2** (re-run of the existing sweep on current atlas names, reproduces `docs/leverage_pass.md`: Client.exe 27.3 KB
exact/codegen/layout + 42.2 KB local delta), **Jupiter** (`jupiter_jsj2008` runtime + libs) and **Johnson** (runtime + libs).

Compile coverage: Johnson Runtime 267 / 329 units (client variant, `DE_CLIENT_COMPILE`), 262 / 329 (server variant), libs 32 / 38;
Jupiter 246 / 282 and 33 / 39. Failures are Linux/null-platform units, DX8 interface revisions (stubbed by typedefs), missing
headers that no tree ships (`iltperfcounter.h`), and a few VC6-only constructs; VC6 RTM in `C:\tools` lacks `<exception>` so it cannot
serve as fallback for the STLport units. Scratch shims (VC5 inline-asm `rdtsc`, DX7 `dsound.h` vs DX8 `d3d8types.h`, `d3d9.h` ->
`d3d8.h` for the Jupiter clone) live in `build/johnson_shim/` only.

### 5.1 Totals

| module | seed | functions paired | exact+codegen+layout | local delta | structural | major |
|---|---|---:|---:|---:|---:|---:|
| Client.exe | AVP2 | 794 | 27,282 B | 42,214 | 60,416 | 23,426 |
| | Jupiter | 704 | 17,734 | 22,107 | 38,980 | 58,063 |
| | Johnson | 701 | 17,813 | 20,978 | 38,641 | 58,717 |
| Server.dll | AVP2 | 614 | 11,828 | 17,683 | 25,787 | 34,265 |
| | Jupiter | 548 | 8,054 | 12,254 | 14,874 | 45,868 |
| | Johnson | 548 | 8,096 | 12,562 | 14,652 | 45,662 |

AVP2 is the stronger seed everywhere (it descends from the same code with fewer intervening changes); Johnson tracks Jupiter to within
1 %. These totals include functions already strict; the leverage routes are the relevant view:

### 5.2 Johnson versus the other two, per Blood II function

| | Client.exe | Server.dll |
|---|---|---|
| Johnson closer than AVP2 **and** Jupiter | **0 funcs** | 3 funcs, 395 B (`CServerMgr::GetPlayerName`, already strict; two feature-paired mismatches such as `Nexus` dtor vs a `Cross` helper) |
| Johnson closer than AVP2, Jupiter equal or better | 148 funcs, 21,767 B (of which near on non-strict functions: 51 funcs, 5,115 B) | 126 funcs, 11,841 B (19 funcs, 1,479 B) |
| Johnson not the closest | 760 funcs, 150,223 B | 575 funcs, 85,522 B |
| Johnson vs Jupiter head to head (both paired) | equal 678 funcs / 131,959 B; Johnson closer 7 / 944 B; Jupiter closer 13 / 3,124 B | equal 529 / 79,277 B; Johnson 7 / 572 B; Jupiter 7 / 657 B |

Where Johnson is closer than Jupiter the cause is the Jupiter clone's own porting edits (e.g. `df_GetFileInfo`: 0.95 vs 0.79); where Jupiter is
closer it is Sudden Attack's edits (e.g. `cc_RunConfigFile`, `cc_SaveConfigFile`: 0.95 / 0.95 Jupiter vs 0.63 / 0.77 Johnson; `CSoundMgr::Create3DSamples`,
`CreateSWSamples`: 0.80 / 0.77 Jupiter vs structural in Johnson).

### 5.3 By Blood II cluster (`analysis/suddenattack/relevance.json`)

Non-strict (weak-route) bytes with a *near* seed: Client.exe 352,365 B weak; AVP2 23.7 KB, Jupiter 14.5 KB, Johnson 13.2 KB, Johnson closer than both **0 B**.
Server.dll 132,574 B weak; AVP2 4.7 KB, Jupiter 2.5 KB, Johnson 2.9 KB, closer than both 326 B (feature-paired noise). Largest weak clusters and what Johnson
has for them (Johnson file class vs Jupiter, similarity J / A):

| cluster (weak B) | Johnson counterpart | near bytes on weak functions: AVP2 / Jupiter / Johnson |
|---|---|---|
| serverde_impl (16,971) | `server/src/serverde_impl.cpp` NEAR 0.87 / 0.21 | 515 / 247 / 247 |
| shellnet (13,845) | `client/src/shellnet.cpp` DIVERGENT 0.77 / 0.12 (+ `sys/src` copy near 0.99) | 207 / 207 / 207 |
| s_client (13,599) | `server/src/s_client.cpp` NEAR 0.93 / 0.13 | 0 / 0 / 0 |
| de_mainworld (11,879) | `de_mainworld.cpp` NEAR 1.00 | 2,217 / 0 / 0 |
| clientde_impl (10,069) | `client/src/clientde_impl.cpp` NEAR 0.90 | 460 / 169 / 92 |
| moveobject (9,333) | `shared/src/moveobject.cpp` NEAR 1.00 | 0 / 0 / 0 |
| netmgr (8,984) | `kernel/net/src/netmgr.cpp` DIVERGENT 0.81 | 406 / 138 / 138 |
| clientde_impl_sys (8,148) | `client/src/sys/win/winclientde_impl.cpp` NEAR 0.97 | 56 / 673 / 673 |
| soundmgr (7,884) | `sound/src/soundmgr.cpp` NEAR 0.97 / 0.62 | 281 / 913 / 227 |
| s_net (7,822), servermgr (5,788), game_serialize (5,065) | NEAR 0.87-0.96 | 0 / 0 / 0 |
| clientmgr (5,346), clientshell (4,630) | DIVERGENT 0.77 / 0.72 | 216 / 180 / 180; 331 / 45 / 0 |

Johnson differs from Jupiter in these clusters only where Sudden Attack edited the engine, and every edit moved the code away from
Blood II. Johnson never leads.

### 5.4 The one older-form lead: `Tools/shared/engine`

`Johnson_Engine/Tools/shared/engine` holds a stripped, project-orphaned copy of an earlier engine snapshot (91 files; Jupiter's tool
tree has a slimmer copy without `clientmgr.cpp`, `objectmgr.cpp`, `consolecommands.cpp`, `de_objects.h`, `mathlt_impl.cpp`, `counter.cpp`). It
is pre-WorldTree in places (it still declares `obj_AddNodeObjToBsp`, `obj_FindMinimumNode`, `obj_RemoveNodeObjFromBsp`, `VisitPVS`,
`FastNode`, all present in Blood II with matching signatures for the 2-argument shapes) and contains a 1,197-line `3d_ops.h`
(Jupiter: 122/161 lines, AVP2: 49 + 92) that defines the clipping / projection inline library of the LT1-style renderers
(`r_ClipPoly`, `r_ClipLine`, `r_GetTriClipStatus`, `r_GetSphereClipMask`, `r_ProjectPoints`, `r_FullSetupPoly`, ...). Its `objectmgr.cpp` is the
older object layout (`LTObject::SetPos/SetDims`, `WorldModelInstance::AddToVis/DoVisQuery`, 56 definitions) against 78 in the live file.

Measured (scratch probe TU in `build/johnson_ops/`, not repository content): 125 functions out of the header's template/inline set,
instantiated for `TLVertex`, `LMVertex`, `TLVertexProjTCoords` and compiled with /Ob0, then paired with d3d.ren and soft.ren by name and
by features:
* soft.ren `0x1ac70` (123 B, `r_GetSphereClipMask`, NO_PRACTICAL_ROUTE in `analysis/leverage.json`): Johnson inline = NEAR_LOCAL_DELTA 0.625;
  the AVP2 d3dren seed from `analysis/seedsweep/avp2_d3dren__soft.ren.json` is already NEAR_LOCAL_DELTA 0.812. This is the only function that Johnson
  alone *names and defines*; AVP2 is closer.
* d3d.ren `0x9290` (416 B, `r_ClipPoly<TLVertex>`): NEAR_LOCAL_DELTA 0.912 = the AVP2 seed's 0.912.
* No other d3d.ren / soft.ren function pairs (the LT1 software renderer is not built from this header in the same form).
So this older header confirms the shape of two functions already covered by AVP2; it adds 123 B of confirmation at most. The orphan
sources that would be most useful for `Client.exe` object/world code (`clientmgr.cpp`, `objectmgr.cpp`) do not compile standalone (their
companion headers were stripped out of the tree) and are labelled UNPROVEN here; the measured text-level similarity of that copy to the live
Johnson / Jupiter / AVP2 files is 0.32-0.67 (e.g. `objectmgr.cpp` 0.43 / 0.42 / 0.45), i.e. an unrelated intermediate fork rather than a closer ancestor.

## 6. What Johnson adds beyond Jupiter and AVP2 for Blood II

**Nothing measurable**, with these numbers: 0 unique string ancestry, 0 functions closer than both other seeds in Client.exe (3 spurious,
395 B, in Server.dll), 123 B of confirmatory overlap in the older tool copy, and every file where Johnson differs from Jupiter is a Sudden
Attack feature edit. The sections of Jupiter that *are* closer than AVP2 (and therefore equally true for Johnson, whose text is the same) are
useful to the leverage layer as an extra seed route and are listed here only to avoid losing them (counts under current names; routes from
`analysis/leverage.json`; `P` = name-paired, `F` = feature-paired):

| Blood II function(s) | cluster / route | Jupiter-family unit | class (ratio), AVP2 | bytes |
|---|---|---|---|---:|
| Client `0xcf80` `InternalWarpSurfaceToSurface` (519), `0xc480` (139), `0x1d910` Start3D (76), `0xf190` End3D (66), `0x7aa0/7b30/7bc0` (3 x 139, F), `0xcf10` `cis_WarpSurfaceToSurface` (98, P) | clientde_impl_sys; BINARY_GUIDED / NAMED | `client/src/sys/win/winclientde_impl.cpp` (`cis_*`) | NEAR_LOCAL_DELTA 0.58-0.80; AVP2 none (P: structural) | 1,315 |
| Client `0x662b0` `TCPDriver::GetLocalIpAddress` (538), `0x646e0` (282), `0x65870` `GetSessionList` (116), `0x65170` (43); Server `0x29943` (264) | netmgr / tcpdriver; BINARY_GUIDED | `kernel/net/src/sys/win/udpdriver.cpp` | NEAR_LOCAL_DELTA 0.71-0.92; AVP2 none | 979 (Client) / 672 (Server) |
| Client `0x619e0` `CSoundMgr::Create3DSamples` (316), `0x61be0` `CreateSWSamples` (316) | soundmgr; SEED_RELATED | `sound/src/soundmgr.cpp` | NEAR_LOCAL_DELTA 0.80 / 0.77 (P); AVP2 structural 0.44 | 692 |
| Client `0x58970` `LoadSprite` (416) | SEED_RELATED | `client/src/setupobject.cpp` | NEAR_LOCAL_DELTA 0.63 (P); AVP2 structural | 416 |
| Client `0x1e60` `CClientMgr::ForwardMessagesToScript` (155), `0xe090` `MaybeDrawConsole` (30), `0xf8a0` `ClientStringWhine` (19) | BINARY_GUIDED | `client/src/cutil.cpp`, `clientmgr.cpp` | NEAR 0.69 / 0.77 / 0.67 (P); AVP2 none | 204 |
| Client `0x8060` `PlayList` etc. (10 music/playlist functions, 0x7e80-0x8190) | SEED_NEAR_UNCONFIRMED | `client/src/clientde_impl.cpp` | EXACT_CANDIDATE 1.0 (F); AVP2 NEAR_CODEGEN 1.0 (tie) | 555 |
| Server `0x25b01` / `0x25aa6` `GetContainedObjects` / `GetObjectContainers`, `0xfada-0xfb44` `EulerRotateX/Y/Z` | BINARY_GUIDED | `server/src/serverde_impl.cpp`, `shared/src/mathlt_impl.cpp` | NEAR 0.67-0.88 (short-name); AVP2 none | 344 |

Total: Client.exe 57 functions / 6.3 KB (1.5 KB name-paired), Server.dll 21 functions / 1.6 KB (0.4 KB name-paired), on a weak-route base of 352 KB /
133 KB. Confidence: name-paired entries medium (right function, local delta); feature-paired entries low (about 50 % precision on known pairs,
`docs/leverage_pass.md`). These are **Jupiter-sourced** leads (`jupiter_jsj2008`, `gh_jupiter`), and Jupiter's text is what a back-evolution would use.

## 7. Recommendations

* Do not use Johnson as a seed or as corroboration beyond what `docs/seed_pass/{managers,rezmgr,util}.md` already did (textually Jupiter plus game
  edits); where a seed is wanted for the AVP2-less units above, cite Jupiter, class `SIBLING_SOURCE_GUIDED`.
* Possible follow-ups, ranked by value/cost: (1) add a Jupiter compile route to `scripts/seedsweep.py` (the harness here shows 246/282 units compile
  with small header shims) so that `winclientde_impl.cpp` / `udpdriver.cpp` / `soundmgr.cpp` appear in `analysis/leverage.json`; (2) nothing else from
  Johnson. The committed prebuilt `SuddenAttack.exe` / `server.dll` (VC6 builds of this code) are a binary oracle for the Jupiter-family code only.
* Weak spots of this measurement: the AVP2 recon source only contains 323 files in the line-similarity corpus (so "closer to AVP2" is a weak
  probe by text); atlas names are a moving snapshot (other agents regenerate them), so absolute byte counts shift slightly between runs, the
  three-way comparison was run back-to-back under one snapshot; feature pairing is unconfirmed.

## 8. Reproduction (all new files; nothing under `assets/`, `recon/` or the shared scripts was modified)

```
python scripts/johnsonmap.py                                # file map -> analysis/suddenattack_johnson.json
python scripts/johnsonstrings.py                            # string ancestry -> analysis/suddenattack_strings.json (+ build/johnson_strings/)
python scripts/johnsonnames.py                              # identifier ancestry
python scripts/johnsonlines.py                              # line-level older-form probe
python scripts/johnsonsweep.py sweep --tree avp2   [--variant client|server]   # AVP2 re-run on current names
python scripts/johnsonsweep.py sweep --tree johnson|jupiter|johnsonlibs|jupiterlibs --variant client|server
python scripts/johnsoncompare.py [--module Server.dll --variant server] --json analysis/suddenattack/compare_*.json
python scripts/johnsonrelevance.py                          # per-cluster table -> analysis/suddenattack/relevance.json
```
`johnsonsweep.py` also has `probe --file F` and `failures` for compile diagnostics. Scratch (git-ignored): `build/johnson_shim/`, `build/johnson_libs_ws/`
(junctions), `build/johnson_ops/`, `build/seedsweep/{johnson,jupiter,johnsonlibs,jupiterlibs}_<variant>/`.
