# KISS Psycho Circus: The Nightmare Child, Dreamcast port: evidence pass (2026-10)

Question: does the Sega Dreamcast port (Windows CE for Dreamcast, Hitachi SH-4, LithTech 1.5) contain
client-side structural evidence that the PC build lacks, and how much of it carries over to Blood II 2.1?
Markers: **[EVIDENCE]** = measured, **[HYPOTHESIS]** = inferred. Survey rows are merged separately; this
file is the acquisition and provenance record.

**Answer:** the port carries one kind of evidence the PC builds lack. It contains `__FILE__` source paths for
22 LithTech engine translation units (`E:\Projects\KissDC\Code\LITH\DE\...`), and the PC KISS demo, Blood II
and TNN have none. However, those paths add almost nothing to Blood II that we do not already hold. At
>= medium confidence the new TU attributions cover **Client.exe 6 functions / 1,711 B (0.4 %)** and **Server.dll
5 / 1,339 B (0.7 %)**. One new name (795 B) and no class, vtable or RTTI evidence were found. The function
correspondence it gives is well validated (see below), but it duplicates what the KISS PC, TNN and Sanity
siblings already give.

## 1. Acquisition [EVIDENCE]

| item | value |
|---|---|
| disc | KISS Psycho Circus - The Nightmare Child (USA), Sega Dreamcast GD-ROM, Redump dump (cue + 33 tracks) |
| source URL | https://archive.org/download/efsegadreamcastredump_1487/KISS%20Psycho%20Circus%20-%20The%20Nightmare%20Child%20%28USA%29.zip (IA item `efsegadreamcastredump_1487`, "SEGA DreamCast Redump Set Collection") |
| local path | `assets/external/kiss_dreamcast/KISS Psycho Circus - The Nightmare Child (USA).zip` (git-ignored) |
| size | 794,522,763 B |
| md5 / sha1 | c8ecd3e4e1c3c7e129699fa02dab0401 / 57f14dca114c8bf7e36add2171da1bf2ccf9c45c (equal to the IA metadata of this item and of the login-only Redump mirrors `sega_dreamcast`, `dreamcast_202602`) |
| sha256 | 0899b7e7b6359482e583a084e9b33d07fd2b21d5751e7cb1719a23c08e6d2405 |
| track sha1 | Track 01 448f064d56dc311411b9beb94bef9a6714e808c3, Track 02 a3705cb0ce53c7adf906c5af76887406984de6a9, Track 03 b1b2ccf2870e0b142bbf44681cd12f6c5ca01e47, Track 33 68562a362e95b3e70f2dfd1d6128a3c83c842e97, cue 8246bb4725275468e73ea95b679491c12b7cc23d (not checked against a redump.org dat offline) |
| provenance class | **retail disc image** (official retail product, third-party Redump-set mirror on archive.org); downloading it was approved by the owner as a retail-evidence download, like TNN. Never commit or redistribute it. |
| IP.BIN | product T41901N, version V1.000, release date 2000-10-18, area U, maker field "SEGA LC-T-419", boot file `0WINCEOS.BIN` (WinCE), device "E7A5 GD-ROM1/1" |
| ISO volume | `KISSDC_GOLD1`, created 2000-10-09 20:11, modified 2000-10-17 22:15, preparer "CRI CD CRAFT VER.2.32" |

Not downloaded: the European release (Redump `(Europe)`, TOSEC "v1.100 (PAL)(M3)", 821,952,509 B zip, md5
deb90714c53484a6163c415251d8f815 in the same item). It is a later disc revision. Given the low yield of the US disc
it was not pursued. The fan-made "Enhanced Edition" GDIs (`kpc_dreamcast_enhanced_*`) are modified images and
are not evidence. Equivalent CHD/7z copies exist (e.g. `dc-chd-zstd-redump`, `rr-sega-dreamcast`).

Extraction: `scripts/gdrom.py` (new). It reads Redump `.cue` and `.gdi` sets and maps absolute LBAs to the track
files. The HD area starts at LBA 45000 in track 3. This game's file data sits in the last data track 33
(LBA 416365), and track 3 holds only the file system and `DUMMY.TMP`. It also prints IP.BIN.
`python scripts/gdrom.py extract "<cue>" build/candidates/kiss_dc/fs` writes 854 files, 262 MB, to working copies
under `build/` (git-ignored). The originals of the executables are copied to
`assets/external/kiss_dreamcast/extracted/`:

| file | size | sha256 | md5 | PE time (UTC) |
|---|---:|---|---|---|
| `APPLICATIONS/CLIENTDC.EXE` | 664,576 | 9e95136d77143c3bec5ac9ef526759ef69e4d7fa2ec3d3d39cbd6a19d202910c | 9e61fe16a32436d6998a0287e6afde2b | 2000-10-18 21:32:59 |
| `APPLICATIONS/CSHELL.DLL` | 800,768 | d8f1d40774b9ef2c0d7a36011ad48fac87ea92fc6c4e07a2c66e32af82f1656c | 3610723638ca60237c4e58394cd7da9a | 2000-10-18 21:33:18 |
| `APPLICATIONS/OBJECT.LTO` | 1,270,272 | c4fdf6db0a9eb9bd2bf141b45018ad6fd445c9387124578790439fe840f49c2c | 8c9c649017fb59632dcf4321c270d8af | 2000-10-17 23:29:22 |
| `DCMOVIE.DLL` | 177,152 | 0fbb4391e163b91148f7825e4601bae026d83597e6a442498a21329a88928bd6 | e529c083a92767b33bb6170219d764ed | 2000-10-12 07:46:43 |
| `0WINCEOS.BIN` (WinCE ROM image) | 1,202,176 | 0fe894cfd69748d1f6e63c5800815cd2cda000a899fc6bb3c49f60d9cd96bfb4 | 234bb56b6ca15449f9344595fef606b4 | - |
| `APPLICATIONS/AUTOEXEC.CFG` | 6,016 | 23ad89494ae8ab88c673fd43f3934bd9a6d70881b32c92d999207f89f67fd737 | 36521b563fd25f2d5284e281cbc0a9c4 | - |

### Disc contents and Dreamcast-specific containers
- There is no REZ. Game data uses headerless packs: `PSYCHO/MODELS.DAT` (4.7 MB), `TEXTURES.DAT` (39 MB),
  `SOUNDS.DAT` (8.4 MB), `SPRITES.DAT` and `TXT.DAT`. They start with an entry count and offset/size records and
  were not decoded.
- Other formats: worlds `*.OTG` (a text header `WorldName "..."` followed by binary data, 32 files), Dreamcast
  textures `*.KDT` (magic `KDTX`), PowerVR `*.PVR` (`GBIX`/`PVRT`), font descriptors `*.PCF`, CRI Sofdec movies
  `*.SFD`, and `DCMOVIE.DLL`. That DLL is CRI middleware: SFD 1.21, ADXENC, MPS/MPV 1.21, Dec 1999. It is third
  party.
- Leftovers: designer test scripts under `PSYCHO/MAPDATA/DEV/<name>/` (`*.SC`, `*.SCR`, `*.MSC`), 76 SourceSafe
  `VSSVER.SCC` files, and `WORLDS/PROCESSWORLDS.BAT`, which calls a PC tool `datparsepc.exe` that is not on the
  disc. `DUMMY.TMP` (3 MB) is padding.
- No `.map`, `.sym`, `.pdb`, debug build or test executable is on the disc.
- `0WINCEOS.BIN` is the WinCE OS image (nk.exe, coredll, filesys, ddraw/d3dim HAL, ...) and contains no
  LithTech code. Its COREDLL export directory (910 named of 2,100 ordinals) is used to name the games' ordinal
  imports (`scripts/shsyms.py coredll_ordinals`).

## 2. Binaries [EVIDENCE]
All four PE files: machine 0x1a6 (SH-4), subsystem 9 (WinCE GUI), OS 4.0 / subsystem 2.12, linker 6.10. They
have a Rich header, but its comp.ids are not in the desktop VC5/VC6 table: raw ids 0x0020209d, 0x002f0178 and
0x00010000 (imports), plus two entries whose values read as ASCII. The compiler is the WinCE SH-4 C/C++
compiler, a different code generator from Blood II's VC5 x86. There is no debug directory, no CodeView/PDB
record, no COFF symbols and no MSVC RTTI (no `.?AV` type descriptors). `.pdata` (WinCE compressed entries)
gives exact function boundaries: CLIENTDC.EXE 2,806 entries plus 445 extra starts from call targets and gaps,
covering 524 of 534 KB of `.text`.

| module | role | imports | exports | evidence strings |
|---|---|---|---|---|
| CLIENTDC.EXE | engine client **with the server linked in** (`LITH\DE\MiniServ\*`), Dreamcast renderer `PD\*`; LithTech build string `25.1NMC` (the same as the KISS PC demo client; Blood II 2.1 is `26.8`) | COREDLL (133, by ordinal), DDRAW, DINPUTX, MAPLEDEV, PLATUTIL, MMTIMER, ole32 | none (fixed base 0x10000, no relocations) | 22 engine TU paths, 10 `PD\` paths, `PDVIDEO.CPP :` / `TEXTURE.CPP` / `PDEXIT.C` / `PDERR.C` message prefixes; 274 RETURN_ERROR fnName identifiers (202 functions print exactly one unique name); 166 `Class::Method` strings |
| CSHELL.DLL | KISS game client shell | COREDLL, ole32, MAPLEDEV, PLATUTIL | GetClientShellFunctions, GetClientBuild, GetClientShellVersion, GetClientTimeStamp, GetGameState, SetInstanceHandle, ShowSplashWithProgressBarUpdate, initialize_input_cshell_dll | no source paths and no RETURN_ERROR; game code (Blood II's game code is released source anyway) |
| OBJECT.LTO | KISS server game objects | COREDLL, ole32 | GetServerShellFunctions, GetServerBuild, GetServerShellVersion, GetServerTimeStamp, ObjectDLLSetup, SetInstanceHandle | one `TB.C` string only |
| DCMOVIE.DLL | CRI Sofdec player | DDRAW, COREDLL | PlayMovie | third party |

TU paths in CLIENTDC.EXE (directory layout of the original LT1-generation tree): `DE\Client\` C_Util,
ClientShell, client_filemgr, linesystem; `DE\Common\World\` FullIntersectLine, de_objects; `DE\MiniServ\`
S_Net, S_Object, ServerMgr, interlink, s_client, server_filemgr, serverde_impl; `DE\NewNet\NetMgr`;
`DE\Shared\` Leech, dhashtable, ftserv, objectmgr; `DE\Win\` SoundInstance, SoundMgr, clientde_impl_sys,
de_file. Four of these file names (de_objects, interlink, Leech, linesystem) appear nowhere in the Blood II
atlas. Only 3 of the 47 LITH path strings (ClientShell, FullIntersectLine, s_client) are referenced by code. The rest are left in `.data` by asserts that
the release build compiled out, and are usable only through data layout (section 3).

DC-only identifiers (absent from every Blood II string) belong to post-Blood II additions: LVideoMgr /
SmackVideoInst / SmackVideoMgr, `ClientDE::Get/SetCanvasFn`, `Get/SetCanvasRadius`, `SetObjectUserFlags2`,
`ServerDE::ThreadLoadFile`, `UnloadFile`, `OpenFile`, `ThreadLoadTexture`, `OnThreadLoadPacket`,
`SPhysicsLT::SetStoppingVelocity`, `CPhysicsLT::SetClipFlags`, `SetClipToFlags` and others. Like TNN's extra
identifiers, they are version-delta evidence: they show what is *not* in 2.1.

## 3. Method
- `scripts/shsyms.py` (new) extracts SH-4 features in the vocabulary of `elfsyms`/`pefsyms`. Strings come from
  `mov.l @(d,PC)` literals and literal+`add #imm`. Calls come from `bsr`/`bra` and from `jsr @Rn` with Rn loaded
  from a literal. Imports come from `jsr` through an IAT slot, with COREDLL ordinals named and W APIs mapped to A.
  Constants come from literal / `mov.w` / `mov #imm`. Floats come from literals moved to FPUL, `fmov.s` through a
  literal or `mova` address, and round literals. It also extracts function-pointer literals, globals,
  data-table words, `__FILE__` references and RETURN_ERROR names. Capstone 5's SH backend (`CS_ARCH_SH`, mode
  SH4) works for integer instructions but does not decode FPU opcodes, so the extractor decodes the opcodes it
  needs itself.
- **DC-side TU inference (independent of Blood II).** The linker emits `.text` and `.data` in the same object
  order. Function order against referenced-string order is monotone except at 38 of 504 steps. A string that
  lies between two `__FILE__` markers of the same TU therefore lies in that TU's `.data` contribution. Classes:
  - `dc_assert_file`: the function references the path itself (high).
  - `dc_data_bracketed`: all its uniquely located strings lie between two markers of one TU (high if one of the
    strings is used by this function only).
  - `dc_data_adjacent`: a rarely shared string within 64 B of a single marker (low).
  - `dc_text_interpolated`: the function lies between two same-TU functions in `.text` (medium if both ends
    are high, else low).

  Totals: assert-file 33 functions / 13.2 KB (mostly the `PD` renderer), bracketed 27 / 9.7 KB, interpolated
  medium 68 / 7.1 KB, adjacent low 41 / 16.0 KB, interpolated low 143 / 19.9 KB.
- **Correspondence:** `scripts/sibling_symbols.Aligner`, unchanged, run from `scripts/kiss_dc.py` (new). It uses
  compiler-independent tokens, call graph, link order and tables. Two passes are run: a blind pass with no
  anchors and with name-like strings dropped, and a final pass anchored on held Blood II names. Function and
  interface **table** slot pairs are forced to low confidence. Every table pair checked against a held name
  disagreed (0/10), because the LT1.5 interfaces gained slots (Canvas, UserFlags2, video, thread loading).
- **Calibration** uses Blood II functions of known identity: held names (RETURN_ERROR, strict reconstruction
  symbols, exports, interface slots) and held TUs (strict reconstruction objects, atlas TU >= medium).
- **Triangle check:** the DC->Blood II pair is compared with DC->KISS PC demo client.exe (same aligner) composed
  with KISS PC->Blood II (`analysis/nearmap/Client.exe__kiss_client.json`, instruction-feature method).

## 4. Measured precision [EVIDENCE]

| check | Client.exe | Server.dll |
|---|---|---|
| pairs, blind / final | 553 / 787 | 294 / 446 |
| blind pass: DC RETURN_ERROR name = held Blood II name | 44/45 (high 25/26, medium 10/10, low 9/9) | 24/24 |
| final pass, non-anchor non-table pairs with a held name | 0 differ except 2 (`cm_LoadModelData` vs `LoadModel`, an order pair onto a SoundTrack setter) | none checked |
| triangle DC->B2 vs DC->KISS PC->B2 | high 177/178, medium 104/105, low 132/135 | - |
| DC TU vs strict reconstruction object | 30/32 | 24/27 |
| DC TU vs atlas TU >= medium | 13/14 | 9/9 |
| ... by rule: bracketed (high) | 11/11 | 9/9 (+1/1 medium) |
| ... interpolated (medium / low) | 2/2, 19/19 | -, 15/16 |
| ... adjacent (low) | 10/13 | 8/10 |

The TU failures are all marker-adjacency cases around the sound files: Blood II `SoundTrack.cpp` and
`SMoveAbstract.cpp` strings sit next to the DC `SoundMgr.cpp` / `SoundInstance.cpp` markers, and those two TUs
have no marker of their own. That is why `dc_data_adjacent` stays low. The correspondence itself is as reliable
as the earlier sibling passes (blind name precision 98 %, triangle 99 %).

## 5. Value for Blood II 2.1 [EVIDENCE]
Compared with `analysis/atlas.json`. A TU or name counts as "new" only if the atlas has no >= medium TU/name for
the function and no strict reconstruction. Bytes are first-party bytes.

| | Client.exe (423,690 B) | Server.dll (191,114 B) |
|---|---|---|
| paired with a DC function (high / medium / low) | 103,478 / 36,712 / 61,136 B (301 / 198 / 288 fn) | 42,135 / 16,822 / 26,100 B |
| ... pairs with no earlier sibling correspondence or sibling symbol (>= medium) | 14 fn / 3,246 B | 9 fn / 1,719 B |
| TU attribution transferred (high / medium / low) | 6,000 / 602 / 17,529 B | 4,228 / 254 / 5,347 B |
| **new TU, >= medium** | **6 fn / 1,711 B (0.40 %)** | **5 fn / 1,339 B (0.70 %)** |
| new TU, low | 35 fn / 10,006 B | 11 fn / 1,025 B |
| new name | 1 fn / 795 B (`SmackVideoMgr::Init`, medium, Client.exe 0x1d5f0, Smacker loader, unique smackw32 import-name strings) | 0 |
| new class / vtable / signature / layout | none (no RTTI; interface tables differ by version) | none |

New TU by file, client-side first:
- **Client-side TUs, all low:**
  - `DE\Win\SoundMgr.cpp`: 7 fn, 3,591 B
  - `DE\Client\client_filemgr.cpp`: 8 fn, 1,272 B
  - `DE\Win\clientde_impl_sys.cpp`: 3 fn, 827 B
  - `DE\Client\linesystem.cpp`: 1 fn, 157 B (Server.dll 1 fn, 118 B)
- **Server code inside Client.exe:**
  - `DE\MiniServ\serverde_impl.cpp`: high 4 fn / 880 B, medium 1 / 248 B, low 6 / 2,007 B (Server.dll: high
    4 / 788 B, low 2 / 120 B)
  - `interlink.cpp`: low 1 / 693 B
  - `s_client.cpp`: low 3 / 636 B (Server.dll 3 / 274 B)
- **Shared:**
  - `DE\Shared\objectmgr.cpp`: high 1 / 583 B, low 5 / 597 B (Server.dll: high 1 / 551 B, low 5 / 513 B)
  - `dhashtable.cpp`: low 1 / 226 B

Why so little: most of the 22 marked TUs already had Blood II attribution from the Shogo 2.2 debug server.dll
paths, the Shogo Mac asserts and the strict reconstruction. The markers are mostly orphan strings, so DC
attribution reaches only functions whose strings fall inside a marker's string block. The client-only TUs that
Blood II lacks most (ClientMgr, client_de, render, ...) have no marker in the DC binary at all. Of the four TU
file names new to the atlas, linesystem and interlink reach one Blood II function each (low), and de_objects and
Leech reach none.

**Verdict:** the port is a validated ancestry and correspondence snapshot, a third compiler (SH-4) next to VC6 and
GCC/CodeWarrior. It gives a few kilobytes of TU hints. It does not materially reduce the unresolved remainder.

## 6. Files and regeneration
- `scripts/gdrom.py` (GD-ROM/Redump reader), `scripts/shsyms.py` (SH-4 WinCE PE features and COREDLL ordinals),
  `scripts/kiss_dc.py` (TU inference, alignment, calibration, value).
- Outputs (generated): `build/sibling_symbols/sh_*.json`, `build/sibling_symbols/pe_kiss_demo_client.json`,
  `build/candidates/kiss_dc/coredll_ordinals.json`; `analysis/kiss_dc_evidence.json` (generated; not yet listed in `.gitignore`, unlike `sibling_symbols.json`).
- Regenerate: `python scripts/gdrom.py extract "<cue>" build/candidates/kiss_dc/fs`, then `python scripts/shsyms.py`,
  then `python scripts/kiss_dc.py [--report]`.
- `analysis/kiss_dc_evidence.json` has the same `module -> rva -> [entry]` shape as `analysis/sibling_symbols.json`.
  Each entry holds `sibling_addr`, `pair_confidence`, `method`, `evidence[]`, optional `name` / `name_confidence` /
  `agrees_with_held_name`, optional `tu` / `tu_confidence` / `tu_evidence` (class `SIBLING_TU`), `new_tu` /
  `new_name`, and an atlas snapshot `held`. Top-level keys `calibration`, `summary`, `dc_tu_markers` and
  `dc_tu_summary` carry the numbers above.
