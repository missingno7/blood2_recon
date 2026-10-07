# Status

Goals: see [GOALS.md](GOALS.md) (project constitution).

Primary target: **Blood II 2.1** (+ Nightmare Levels as secondary oracle). Authoritative data:
`analysis/match_status.json` (per-target match state, `scripts/measure.py`),
`analysis/reconstruction_debt.json` / `docs/reconstruction_debt.md` (`scripts/debt.py`),
`docs/component_inventory.md` (`scripts/components.py`). Numbers below are copied from those at the
time of writing; regenerate rather than trusting this page when they disagree.

## First-milestone questions

**Which Blood II 2.1 files are generated from the released source?** [EVIDENCE]
`CSHELL.DLL`, `OBJECT.LTO`, `CRES.DLL` (all inside `BLOOD2P2.REZ`), `SRES.DLL` (a byte copy of
CRES.DLL in every 2.x REZ), and `Blood2sv.exe` (CoolServ project). For Nightmare Levels the
`Release AddOn` configurations produce `BLOOD2NM.REZ`'s CSHELL/OBJECT/CRES/SRES and `B2NMSRV.EXE`.
The `Demo` configurations target the Blood II demo (not yet examined).

**Which compile?** [EVIDENCE] All of them, unmodified, with VC 5.0 SP3 + DirectX 6 SDK headers
(0 errors across 8 targets).

**Which are byte-identical without source changes?** [EVIDENCE]
- `CRES.DLL` 2.1 (`Release`) and NM (`Release AddOn`): identical to the shipping files except the PE
  timestamp (all sections, headers, Rich header, resources). Hence `SRES.DLL` too.
- None of the code modules yet; blockers are toolchain (link 5.10.7287, Object's `c2.exe` build)
  and two `Misc` revision differences (below).

**Which require source changes?** [EVIDENCE]
- The released *game* source (ClientShellDLL/ObjectDLL/Shared/Blood2Serv) appears to be the exact
  shipping revision: after fixing `Misc/Dynarray.h` every CShell game function matches, and the
  only binary-only strings in shipping modules are CRT strings.
- `Misc/Dynarray.h` (dated 1999-03-17, after the 1999-02-27 build) differs from what shipped:
  recovered in `recon/patches/b2_21/0001`, `0002` with binary evidence. More `CMoArray` methods may
  differ in the Object build (to be checked once the compiler is pinned).
- `Misc/LTGUIMgr.lib` (built 1999-04-15 against the newer Dynarray.h) differs in 4.8 KB of functions
  from the LTGUIMgr code linked into CShell; no LTGUIMgr source is released (LIBRARY_ONLY).

**Which Blood II binaries are LithTech engine code without released source?** [EVIDENCE]
`Client.exe`, `Server.dll`, `d3d.ren`, `soft.ren`, `softsnd.dll`, `ima.dll`, `DE_Msg.dll` (engine);
`Blood2.exe`, `Launch.dll`, `AutoRun.exe` (launchers, first-party, no source).

**How much first-party executable code remains genuinely missing?** [EVIDENCE, upper bound]
≈ **1.18 MB** of code bytes in no-source modules after subtracting identified Microsoft library
code (CRT/MFC), out of ≈ 2.51 MB first-party code in 2.1; ≈ 1.27 MB (50.7 %) is already built from
released source and matching. See `docs/reconstruction_debt.md`.

**Additional historical material found?** See `docs/external_material_survey.md` and
`analysis/external_material.json` (31 items, hashes, provenance). [EVIDENCE] No official public
release contains LithTech 1.x engine, StdLith, LTGUIMgr or GameSpyMgr implementation source (engine
source went to licensees only). Most useful finds (official, preserved under `assets/external/`):
LithTech 1.0 SDK build 24.2a (1998-12-30; engine binaries built 1998-12-17, between B2 1.0 and 2.0;
its `ima.dll` is bit-identical to B2 2.0's), a debug Shogo 2.2 beta `server.dll` (1999-01-26, 61
embedded engine source paths), a May-1998 DirectEngine dev pack with debug `ima`/`softsound` DLLs,
Shogo 2.1/2.2 source+tools (Shogo tools 2.2 are byte-identical to our `b2-tools`; AppHeaders 29/30
identical), the Blood II demo (Oct 1998), and NOLF 1.003's `BareList.cpp` (only public source of a
missing library; untested). Later-generation sources (AvP2, NOLF, Jupiter) are structural evidence only.

**Most likely toolchain?** [EVIDENCE + HYPOTHESIS] Visual C++ 5.0: compiler back end SP3-adjacent
(SP3 matches CShell fully and Object at 95.6 %; RTM is far off); linker **5.10.7287** (from Rich
header; SP3's is 7303); cvtres 5.00.1668; DirectX 6 SDK headers. See `docs/toolchain.md`.

**How closely does the Nightmare Levels addon configuration match?** [EVIDENCE]
Same picture as 2.1: CRes exact; CShell 99.3 % of linked function bytes (all game code matches,
LTGUIMgr skew only); Object 94.6 %; B2NmSrv 93.6 %. The 2.1 and NM OBJECT.LTO were linked 20 s
apart (1999-02-26 21:42) — one source tree, two configurations.

## Current match state (toolchain msvc5_sp3, patches 0001-0002)

Evidence classes (docs/GOALS.md section 6), per linked function, from `scripts/pecompare.py --map`:
- `EXACT_MATCH`: strict, and raw-identical at the same RVA.
- `FUNCTION_MATCH_STRICT`: identical code bytes; every relocation, call, import and data operand
  proven to point at the corresponding target (code: the identified original location of the same
  symbol; imports: same DLL!function; named data: one consistent original base per symbol, injective;
  unnamed data: consistent bijective address mapping image-wide plus equal initialized contents).
- `CONTENT_EQUIVALENT_AMBIGUOUS`: equivalent, but some target or the function's own identity is
  only established up to duplicate content (identical copies; inconsistent address mapping).
- `CODEGEN_EQUIVALENT`: identical bytes after masking addresses; some target unproven or different.
- `UNPROVEN`: no relocation-normalized counterpart located.
Strict % = EXACT_MATCH + FUNCTION_MATCH_STRICT bytes / linked function bytes. Each non-strict
operand is counted by reason in `compare.json` (`functions.reasons`).

| target | state | strict | effective (masked bytes only) |
|---|---|---|---|
| CRes 2.1 / NM | EXACT_EXCEPT_TIMESTAMP | - | - |
| CShell 2.1 / NM | NEAR_MATCH | 97.71 % / 97.76 % (with reconstructed LTGUIMgr) | 99.72 % / 99.73 % |
| Object 2.1 / NM | PARTIAL | 87.46 % / 84.38 % | 95.56 % / 94.57 % |
| Blood2Sv 2.1 / B2NmSrv NM | PARTIAL | 88.73 % / 83.84 % | 97.19 % / 93.60 % |

CShell's non-strict remainder: LTGUIMgr functions (UNPROVEN, 4.8 KB) and their callers
(CODEGEN_EQUIVALENT), plus identical-copy ambiguity. Object's: the unidentified compiler back end
(UNPROVEN 32 KB and callers of those functions). Compiler matrix for Object (effective):
SP3 = SP3-JPN = SP3-DEU 95.56 %, SP2 94.06 %, RTM 66.0 % -- none is the original back end.

## Workflow (acceptance)
Reconstruction changes enter `recon/patches/<series>/` only through `scripts/gate.py CANDIDATE.patch
--name NNNN-title --promote`: fresh baseline and candidate builds, no FUNCTION_MATCH may regress,
at least one must be gained, and a second clean build must reproduce all objects and images
(timestamps aside). Then `scripts/measure.py` refreshes `analysis/match_status.json`.

## Source-available modules: further progress
- LTGUIMgr: reconstructed source `recon/ltguimgr/` (14 TUs) reproduces the released `LTGUIMgr.lib`
  for 225/232 code COMDATs (RTM back end; 222 with SP3), all data/.drectve sections identical; the
  shipping revision (one CoolFont source difference + the recovered Dynarray.h) is linked into CShell
  by `measure.py`: CShell 2.1 strict 97.71 %, NM 97.76 %. Some LTGUIMgr functions reproduce only
  with RTM's back end and others only with SP3's -- further evidence for an unavailable intermediate
  `c2.exe`.
- BareList: NOLF 1.003's official `Shared/BareList.cpp` compiles to Blood II's `BareList.lib`
  exactly (verified sibling source; referenced from `assets/external`, not redistributed).

## Engine phase (no-source runtime)
Authoritative map: `docs/atlas.md` (generated by `scripts/atlas.py`). Runtime first-party code
1,068,928 bytes (Client.exe, Server.dll, renderers, sound/music drivers); at the time of writing:

| coverage kind | bytes | share |
|---|---|---|
| strictly reconstructed (EXACT_MATCH/FUNCTION_MATCH_STRICT; engine, renderers, ima.dll) | 393,309 | 38 % |
| named at >= medium confidence | 496,454 | 46 % |
| ... of which original symbols printed by Blood II itself (RETURN_ERROR, unique) | 81,121 | 8 % |
| ... sibling symbols (Shogo Linux ELF / Mac PEF, aligned, 88-96 % precision) | 435,814 | 41 % |
| type/signature known (interface slots, verified renderer ABI) | 101,529 | 9 % |
| original translation unit recovered (>= medium) | 147,578 | 14 % |
| **currently unresolved** (no trustworthy implementation guidance) | **446,427** | **43 %** |

Engine reconstruction (`recon/engine`, `recon/seeded`, `recon/engine/LOG.md`): Server.dll 1,312 functions /
146,341 B EXACT_MATCH, Client.exe 1,547 / 225,434 B (same sources, /O1 vs /O2 -- a second oracle). Complete
or near-complete TUs: RezMgr+Lith, Packet, NetMgr, de_file, stringmgr, bindmgr, SoundData, streamsim,
Huffman, console commands, server file manager, S_Net, S_Object, s_client (Server whole TU), serverde_impl
(216/223), ServerMgr, s_record, server_extradata, SMoveAbstract, SLMessageHelper, PacketCompress, lmessage
(Server 35/35), the client API tables (clientde_impl ci_Init + 88, clientde_impl_sys cis_Init + 11),
dsys_interface, impl_common (whole TU; one owner-approved displacement, LOG.md), dutil, load_pcx,
parse_world_info, ratetracker, LocalDriver, lttimer, game_serialize, FullIntersectLine, NetMgr,
ServerMgr (all CServerMgr methods), ClientMgr, ClientShell, and partial MoveObject, de_mainworld,
collision, SoundMgr (Miles), text_mgr, shellnet. Seed text of
unclear licence is never stored verbatim: seeded units hold copy-range references to pinned seed commits
plus our edits (`scripts/materialize_seeded.py`; `scripts/seedtext_audit.py` keeps every stored file below
10 verbatim seed lines).

Renderers (`recon/renderer`, `scripts/build_renderer.py`): 2.0/2.1 built by Intel C/C++ 3.0 98309, the
1.0/SDK 24.2a renderers by ICL 2.4 (second oracle). d3d.ren 2.1 158 functions / 34,032 B, soft.ren 95 /
11,168 B strict (SDK oracles 141 / 81 functions). Drivers (`recon/drivers`, `scripts/build_drivers.py`): ima.dll 90 / 7,055 B, softsnd.dll
182 functions (not loaded by 2.x Client.exe, which uses Miles directly).

Exploratory leverage layer (`docs/leverage_pass.md`): `scripts/deltaclass.py` (calibrated delta classes),
`scripts/seedsweep.py` (AVP2-Reconstructed, AVP2 d3dren, Jupiter, Jupiter legacy layers compiled natively),
`scripts/leverage.py` (best practical route per function): no practical route left for 29 % of runtime
bytes, concentrated in the renderers. Parallel agent workflow: `AGENTS.md`, `scripts/agent/`.

Evidence sources that moved the most: Blood II's own RETURN_ERROR strings (original names), the
unstripped Shogo Linux and symbolised Shogo Mac ports (names, signatures, TU attribution), descendant
source seeds back-evolved to strict matches (Jupiter for RezMgr/Lith, AVP2-Reconstructed for
managers/network/packet), the Shogo 2.2 debug server.dll (source paths). Sibling binaries without
symbols (TNN, KISS, Sanity, Ozymandias) give validated correspondence but no names
(`docs/sibling_pass.md`). Renderers are probably Intel C/C++ compiled (`docs/toolchain.md`).

## Next steps (priority order)
1. Client.exe client engine (product route): source for code that has none yet (engine-newtu lane), then
   near-miss residues where new evidence exists (recon/experiments/).
2. d3d.ren (the behavioural reference for the future SDL3 renderer backend): whole-TU closure.
3. Server.dll / shared TUs: mainly as the second oracle for shared code.
4. soft.ren: optional software renderer (launcher fallback), not needed to play 2.1 nor for the SDL3 port.
   Keep the files it shares with d3d.ren (common_stuff, common_init, surface, StdLith: second oracle);
   its own rasterizer is low priority (archival completeness).
5. Toolchain/residual leftovers (link 5.10.7287 hunt, source-module CRT/MFC skew).

## Known tool limitations
- Function matching proves instruction bytes modulo relocations and rel32 targets; it does not yet
  verify that each relocation targets the corresponding symbol.
- `objmatch` counts linker-discarded COMDATs as NOT_FOUND; the linked-image comparison
  (`pecompare --map`, used by `measure.py`) is authoritative.
- Library subtraction for no-source modules uses VC5 RTM+SP3 CRT/MFC libraries; unidentified
  library code is counted as missing (debt figures are upper bounds).
- The released source must not be redistributed (EULA §8b): the repository stores only patches
  (`recon/patches/`), materialised onto `assets/blood2src` by `scripts/mktree.py`.

## Residue characterisation 2026-10 (see [object_residue.md](object_residue.md))
- VC5 code generation depends on the TU's **symbol count** (every declaration and every distinct
  source file counts; names, comments, macros, paths do not). `/YX` shifts that count, so it is not
  codegen-neutral: `scripts/build.py` now reproduces msdev's serial `/YX /FD` build (`--pch ide`,
  default). The RTM front end is likewise only a count shift; SP2/NT5/SP3-DEU/JPN `c2.exe` reproduce
  nothing SP3's misses -- the Object residue is TU context, not a missing back end.
- `scripts/pecompare.py` masks switch jump tables in relocation-less EXEs; the Blood2Sv "CRT/MFC
  revision skew" was this artefact.
- Strict after `measure.py`: CShell 97.95 / 99.03 %, Object 90.53 / 86.85 %, Blood2Sv 93.31 %,
  B2NmSrv 90.47 % (were 97.71 / 97.76, 87.46 / 84.38, 88.73, 83.84). Object UNPROVEN (33.4 / 34.6 KB)
  is all context-type (operand order, registers, scheduling); 63-64 % reproducible by a per-TU count
  shift common to 2.1 and NM. No shared header delta fits; no source/header patch was promoted.
