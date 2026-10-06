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
| CShell 2.1 / NM | NEAR_MATCH | 96.09 % / 96.18 % | 99.30 % / 99.32 % |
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

## Next steps
1. Obtain link 5.10.7287 and the matching `c2.exe`; re-run `scripts/measure.py` over the compiler
   matrix.
2. Reconstruct the shipping LTGUIMgr objects (LIBRARY_ONLY, 4.8 KB) — check sibling SDK sources first.
3. Close Object/Server residuals; then aim for byte-identical files (timestamps aside).
4. Demo configurations vs the Blood II demo; 1.0/2.0 as differential evidence.
5. Engine: catalogue sibling-source coverage (Shogo, LithTech SDKs) per engine module before any
   decompilation.

## Known tool limitations
- Function matching proves instruction bytes modulo relocations and rel32 targets; it does not yet
  verify that each relocation targets the corresponding symbol.
- `objmatch` counts linker-discarded COMDATs as NOT_FOUND; the linked-image comparison
  (`pecompare --map`, used by `measure.py`) is authoritative.
- Library subtraction for no-source modules uses VC5 RTM+SP3 CRT/MFC libraries; unidentified
  library code is counted as missing (debt figures are upper bounds).
- The released source must not be redistributed (EULA §8b): the repository stores only patches
  (`recon/patches/`), materialised onto `assets/blood2src` by `scripts/mktree.py`.
