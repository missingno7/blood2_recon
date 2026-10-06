# Seed pass: AVP2-Reconstructed d3d.ren (LT2.2 Talon) as a seed for Blood II's renderers

Strand of the seed-ancestry work (docs/GOALS.md section 4 and the engine addendum: a descendant implementation is a
*hypothesis*; the Blood II 2.1 shipping binary is the authority). Two layers are kept apart throughout:

* **Proof** -- strict verification by `scripts/engverify.py` (unchanged rules: identical bytes, every relocation proven:
  imports by IAT name, literals by contents, other symbols by a bijective symbol <-> address binding), driven by the new
  `scripts/build_renderer.py`.
* **Hypothesis** -- seed correspondence measured by `scripts/seedsweep.py` + `scripts/deltaclass.py` (exploratory layer,
  calibrated on known same-source pairs) and reported by the new `scripts/renseed.py`.

## 1. Result in one paragraph

The LT2.2 renderer is a **weak** seed for the LT1 renderers: 3.0 % of d3d.ren's and 2.0 % of soft.ren's first-party bytes
have a NEAR seed (feature-paired NEAR pairs alone: 3.0 % / 1.8 %), concentrated in a few units (polygon clipping,
surface interface, common_stuff/common_init, matrix helpers); the world/model/texture drawing code was rewritten for DX7.
Where the seed is near, back-evolution works: one reconstructed source for the **surface interface** and **common_stuff**
units reproduces their functions in *both* renderers' LithTech SDK 24.2a builds byte for byte (d3d.ren 18 of 20
functions, 2,480 B; soft.ren 20 of 23 functions at 18 addresses, 2,848 B; Intel C/C++ 2.4, `-O1 -Qip` for d3d.ren,
`-O2 -Qip` for soft.ren). In **Blood II 2.1** the same source is strict for only 5 d3d.ren functions (208 B) and 7
soft.ren functions at 5 addresses (144 B): the measurement shows that **the 2.0/2.1 renderers were built by a newer Intel
compiler than ICL 2.4** (memory-operand indirect calls, hoisted `&&` operand loads, `lea` stack addresses -- idioms ICL
2.4 never emits and that are absent from the Dec-1998 SDK and Nov-1998 B1.0 renderers). 14 further 2.1 functions differ
from their strictly reproduced SDK 24.2a twins only in code generation (COMPILER_VARIANT_CANDIDATE, 1,184 B). The
missing compiler (probably ICL 3.0), not missing source, is the main blocker for strict renderer reconstruction.

**Update (2026-10, toolchain):** the missing compiler was found -- **Intel C/C++ 3.0 98309** (Plug-in V3.0 P98309 patch on the
May-1999 Developers Insight CD, `scripts/env/intel_cc_3.0.cmd`, docs/toolchain.md / docs/toolchain_acquisition_log.md). With it
the same source is strict for **18 of 20 d3d.ren 2.1 functions (2,144 B) and 21 of 23 soft.ren 2.1 functions (3,088 B)**;
`recon/renderer/manifest.json` now pins the 2.1 modules to `intel_cc_3.0` and keeps the SDK 24.2a oracles on `intel_cc_2.4`.
The seed sweep (section 3, hypothesis layer) still compiles the AVP2 seed with ICL 2.4.

## 2. Method and toolchain

**Seed compile.** `SEEDS['avp2_d3dren']` in `scripts/seedsweep.py`: the 52 units of `src/d3dren` of
`assets/external/gh_avp2_recon` (pinned clone, commit 589e337b99e8), workspace junctions under `build/seedsweep/ws`
(Talon SDK headers from `build/seedpass/util/shim/avp2rel`). Compiler: Intel C/C++ 2.4 P98012 `-Qvc5 -O2 -Qip` (Blood II's
renderer compiler family, docs/toolchain.md) for the 46 units its EDG front end accepts; the 6 units whose STLport headers it
rejects (`type_traits.h(244): "__type_traits" has already been declared`) fall back to VC5 SP3 `/O2` (`fallback` entry;
per-unit compiler recorded in `build/seedsweep/avp2_d3dren/obj/_toolchains.json`). Headers: **DirectX 7 SDK**
(`C:\tools\dx7sdk\include`, from the official DX7 SDK CD on archive.org, docs/toolchain_acquisition_log.md) before the VC5
tree. Loader additions only (no classification change): optional `dx`, `compiler`, `fallback`, and seed name folding
(`name_prefix_strip ['d3d_']`, `name_alias {getscreenformat: getbufferformat, unoptimizesurface: deoptimizesurface}` = the
"alias in Talon/Jupiter header" column of docs/seed_pass/renderer.md), plus `--features-only` (no name pairing; output under
`analysis/seedsweep/features_only/`, not read by `scripts/leverage.py`).

**Blood II's DirectX interfaces** (needed for the back-evolution). Both renderers link DX 6.1 `dxguid` wholesale (DirectMusic
GUIDs present); their *code* references only IID_IDirectDraw4 (d3d.ren 0x15dfa, 0x1d35b; soft.ren 0x4345, 0x2422c),
IID_IDirect3D3 (0x1d41f), IID_IDirect3DTexture2 (5 sites), IID_IDirectDrawColorControl and the HAL/RGB/MMX/Ref device
GUIDs. Imports: ddraw.dll `DirectDrawCreate`, `DirectDrawEnumerateA` only. So the LT1 renderer is DirectDraw4 /
IDirectDrawSurface4 / Direct3D3 / IDirect3DDevice3 (DX6); reconstruction builds use `C:\tools\dx61sdk`.

**Strict build.** `scripts/build_renderer.py` + `recon/renderer/manifest.json` (modelled on build_drivers/build_engine):
modules (image, toolchain env script, DX tree, compiler, flags, defines), translation units (own source or seeded unit,
per-module flags/defines, expected RVAs by plain function name), `engverify.verify` + `check_vtables` unchanged, results to
`analysis/renderer_recon_status.json` (git-ignored). Two additions: (a) **oracle modules** `d3d.ren@sdk24.2a` /
`soft.ren@sdk24.2a` = the LithTech SDK 24.2a builds (`build/engine_evidence/ltsdk242/data/core`, 1998-12-17, extracted from
`ltsdk242.zip`, docs/external_material_survey.md), verified with the same rules (their CRT call targets are bound by
consistency only: no library inventory exists for those images); (b) `oracle_crosscheck`: for a function strict on the oracle
but not on 2.1, deltaclass compares the two *shipping* functions; identical semantic events = COMPILER_VARIANT_CANDIDATE
(a separate label; 2.1 status unchanged). `--rank` compiles every TU with a list of flag variants (the tcrank idea).

## 3. Sweep (hypothesis layer)

`python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren [--features-only]`;
`python scripts/renseed.py` (report + `analysis/seedsweep/renseed.json`). 1,796 seed functions. Numbers below with
`PYTHONHASHSEED=0`: the sweep's feature-candidate ties (`votes.most_common(4)` over set-ordered grams) depend on the
string hash seed; across seeds d3d.ren NEAR_LOCAL moves by up to two 192-byte pairs (unk/10007930 FUN_10007ddb), nothing
else changes. Suggested (not applied, shared pairing code): break vote ties by seed-function index.

| class (bytes / functions) | d3d.ren name+features | d3d.ren features only | soft.ren name+features | soft.ren features only |
|---|---|---|---|---|
| first-party (inventory, >= 8 B) | 263,624 / 465 | | 161,418 / 425 | |
| STRICT_EXACT_CANDIDATE | 48 / 1 | 48 / 1 | 48 / 1 | 48 / 1 |
| NEAR_CODEGEN_ONLY | 1,474 / 11 | 1,441 / 10 | 1,036 / 7 | 995 / 6 |
| NEAR_LOCAL_DELTA | 6,457 / 21 | 6,399 / 19 | 2,165 / 16 | 1,846 / 13 |
| STRUCTURALLY_RELATED | 1,216 / 9 | - | 2,293 / 6 | - |
| MAJOR_SOURCE_DELTA (name-paired) | 7,473 / 15 | - | 5,636 / 16 | - |
| **NEAR total** | **7,979 (3.0 %)** | 7,888 (3.0 %) | **3,249 (2.0 %)** | 2,889 (1.8 %) |

Per AVP2 unit (d3d.ren, bytes near / related / major): unk/100062e0 (plane clippers) 4,099/0/0; common_init 554/75/1,437;
common_draw 532/0/0; drawmodelshadows 416; d3d_surface 374/498/1,119; d3d_texture 311/223/29;
drawparticles 289; setupmodel 277; unk/10001000 271; drawsprite 191; drawmodel 189; drawlight 127; tagnodes 94;
d3d_optimizedsurface 81/114/1,480; d3d_init 33/162/63; common_stuff 21/144/0; d3d_draw 0/0/2,654; intersect_line 0/0/691.
soft.ren: common_draw 681; common_init 448/1,532/314; setupmodel 407; unk/10031d18 378; d3d_surface 360/598/1,427;
drawparticles 289; drawsprite 191; drawpolygrid 151; drawlight 127; common_stuff 102/163/48; d3d_texture 0/0/1,536.

**Regions (link order = RVA order; runs of >= 2 consecutive paired functions from one AVP2 unit):**
d3d.ren 0x40a0-0x50d9 unk/100062e0 (6 plane clippers, 4,099 B NEAR_LOCAL), 0x8ec0-0x8f18 d3d_texture (StructBank/link
helpers), 0x15db0-0x15ec5 common_init (GetSupportedModes, FreeModeList), 0x1ed10-0x1efd6 d3d_surface (7 functions).
soft.ren 0x13d0-0x1685 common_draw (MatMul, perspective matrix), 0x3f70-0x415b and 0x42f0-0x4b31 common_init (GetHook,
Term, GetSupportedModes, FreeModeList, Init), 0x4ce0-0x4de1 common_stuff, 0x4eb0-0x537c d3d_surface (8 functions).
The code-generation style map (push-argument / frame-pointer vs `add esp,-N` + `mov [esp+N]`) splits d3d.ren into
alternating -O1-like and -O2-like regions (e.g. 0x1df4c-0x1f5af = surface unit, -O1); soft.ren is -O2 almost throughout.
AVP2's own per-unit flags agree with d3d.ren on the units measured (its d3d_surface and common_stuff objects are `/O1`).

**Precision** (truth independent of the pairing being tested):

| truth set | module | run | truth fn | paired | correct | NEAR-class pairs correct |
|---|---|---|---|---|---|---|
| ABI slot functions + exports (slot member of the AVP2 RenderDLLSetup, parsed from the seed at run time) | d3d.ren | features only | 34 | 7 | 6 (0.86) | 6 of 7 |
| | d3d.ren | name+features | 34 | 32 | 31 (0.97) | 8 of 9 |
| | soft.ren | features only | 32 | 6 | 6 (1.00) | 6 of 6 |
| | soft.ren | name+features | 32 | 29 | 29 (1.00) | 9 of 9 |
| unique shared string literal (one Blood II fn, one seed fn) | d3d.ren | features only | 15 | 1 | 0 | 0 of 1 |
| | soft.ren | features only | 5 | 1 | 1 | 1 of 1 |

The single error in both d3d.ren truth sets is RenderCommand (0x1cfb0) feature-paired NEAR_LOCAL to `d3d_GetHook`
(both are string-compare chains); its name pairing to `d3d_RenderCommand` classifies MAJOR and loses to the feature
candidate by rank. Feature recall on the slots is low (18-19 %): most slot functions are not near their Talon version.

## 4. Toolchain measurements

* **d3d.ren vs soft.ren flags** (`build_renderer.py --rank`, strict functions of the two reconstructed units on the
  ICL-2.4-era SDK 24.2a oracles): d3d.ren `-O1 -Qip` 18 / `-O1` 16 / `-O2 -Qip` 4 / `-O2 -G5 -Qip` 3 of 20; soft.ren
  `-O2 -Qip` 20 / `-O2` 18 / `-O2 -G5 -Qip` 10 / `-O1 -Qip` 7 of 23. `-Qip` gives non-static functions called in their
  unit the dual stack/register entry (d3d_ReallyBlitToScreen: `mov eax,[esp+4]` falls into the register entry that
  BlitToScreen calls). `-Qrcd` has no effect on these units (soft.ren has 1 `fldcw` for 394 `fistp`, d3d.ren 260 / 600:
  per-file settings or inline-asm conversions; the console-variable conversion is the inline `fld/fistp` helper).
* **B2.0/2.1 compiler != ICL 2.4 P98012** (docs/toolchain.md, docs/toolchain_acquisition_log.md): memory-operand
  indirect calls `call [reg+disp]` -- ICL 2.4 0 of 1,225 indirect calls; B1.0 d3d.ren 0, SDK 24.2a d3d.ren 0 (soft.ren 1
  each); **B2.0/B2.1 d3d.ren 546** (87 `call reg`), soft.ren 54; TNN Hunter 2 631, Ozymandias 545. With the source fixed by
  the SDK match, every remaining 2.1 difference in the two units is one of: memory-operand calls; both operands of an `&&`
  loaded before the first branch; `lea r,[esp+N]` for `mov r,N; add r,esp`; `(x-1)|(y-1)` for `x==1 && y==1`; `add r,r`
  chains for `shl r,3`; `movsx` for `shl/sar 24`. 64.5 % of d3d.ren's first-party bytes (107 functions) and 7.1 % of
  soft.ren's (27 functions) contain memory-operand calls alone. **[HYPOTHESIS]** ICL 3.0 (late 1998). The Intel
  Developer Insight Nov-1998 "Technologies" disc (archive.org) only points to its "Tools/Motherboards" disc, which was not
  found.

## 5. Chosen cluster and why

Surface interface (d3d.ren 0x1ed10-0x1f5b0, soft.ren 0x4eb0-0x5940: the RenderStruct slots CreateSurface .. SwapBuffers +
GetBufferFormat and the static blit helper) and common_stuff (d3d.ren 0x16430-0x1667b, soft.ren 0x4b40-0x4e0f: dalloc,
dalloc_z, dfree, AddDebugMessage, Create/ReadConsoleVariables, string helper, CountSetBits): the best seed closeness per byte
(STRICT_EXACT_CANDIDATE GetSurfaceInfo, NEAR_CODEGEN_ONLY DeleteSurface/UnlockSurface/dfree, NEAR_LOCAL LockSurface,
BlitToScreen), slot identities proven by the ABI pass, strings shared verbatim ("d3drender.dll: out of memory", "Warning:
drawing a nonoptimized surface while in 3D mode.", "%s %f" in *both* renderers -- soft.ren reuses the D3D renderer's source),
and a **dual oracle**: one source must reproduce d3d.ren (-O1) and soft.ren (-O2), and each again in the SDK 24.2a build.
The plane-clipper cluster is nearer in bytes (4 KB) but FP-heavy; it is next (section 8).

**Back-evolution** (AVP2 text -> LT1 form): IDirectDrawSurface7/DDSURFACEDESC2-on-DX7 -> IDirectDrawSurface4 (same vtable
offsets for the methods used: CreateSurface +0x18, Blt +0x14, BltFast +0x1c, Flip +0x2c, GetSurfaceDesc +0x58, Lock +0x64,
SetColorKey +0x74, Unlock +0x80); LT1 RSurface {surface, DDSURFACEDESC2, last colour key, tiles} (0x88 bytes, from
CreateSurface's dalloc_z and the field reads); LT1 BlitRequest (renderer.md A11); no DirtyRect/InvalidateRect,
WarpToScreen/BlitFromScreen (LT2 additions); MakeScreenShot writes a 24-bit BMP from the 16-bit 5-6-5/5-5-5 screen
(GetBufferFormat flag) instead of Talon's FormatMgr path; SwapBuffers blits/stretches to the window or flips;
CreateSurface sets an empty colour key; the console variables are a static 20-byte-entry table (95 entries in 2.1, 94 in
the SDK build) instead of ConVar objects, with the Talon/Jupiter `d3d_ReadExtraConsoleVariables` hook (empty in soft.ren);
the int conversion is the inline `fld/fistp` RoundFloatToInt. Statement forms that ICL 2.4 needs and the binaries
determine: early returns (LockScreen, UnlockScreen), block-form `if` (AddDebugMessage), block-local `DDCOLORKEY`
(CreateSurface), the inline rectangle copy, the screenshot's precomputed pixel count / line pointer / r-g-b order,
`if (!555) {5-6-5} else {5-5-5}` (ICL -O1 lays out the else block as the fall-through), cached name/default in the console
loop.

## 6. Strict results (proof layer)

`python scripts/build_renderer.py` (all four modules):

| module | functions in manifest | EXACT_MATCH | bytes (object) | notes |
|---|---|---|---|---|
| **d3d.ren 2.1** | 20 | **5** (GetSurfaceInfo, LockSurface, GetBufferFormat, dfree, CountSetBits) | **208** | inventory: 207 B in 9 inventory entries (incl. padding entries) |
| **soft.ren 2.1** | 23 | **7 symbols at 5 addresses** (GetSurfaceInfo, GetBufferFormat, dfree, CountSetBits; RenderCommand = DestroyTiles = ReadExtraConsoleVariables, the folded empty function 0x27c00) | **144** unique | inventory: 143 B |
| d3d.ren SDK 24.2a (oracle) | 20 | 18 | 2,480 | SwapBuffers, CountSetBits not |
| soft.ren SDK 24.2a (oracle) | 23 | 20 (18 addresses) | 2,848 unique | SwapBuffers, StrUpper, CountSetBits not |
| **d3d.ren 2.1, ICL 3.0 98309** (2026-10 pin) | 20 | **18** | **2,144** | ReallyBlitToScreen (frame-slot order, 10 B), SwapBuffers (block layout, 19 B) not; inventory: 2,126 B strict |
| **soft.ren 2.1, ICL 3.0 98309** (2026-10 pin) | 23 | **21** | **3,088** | ReallyBlitToScreen (174 B differ, NEAR_LOCAL vs SDK), StrUpper (`[ebp+esi]`/`[esi+ebp]`) not; inventory: 3,048 B strict |

With ICL 3.0 the oracle cross-check leaves 1 COMPILER_VARIANT_CANDIDATE (d3d.ren ReallyBlitToScreen) and 0 in soft.ren
(before: 8 / 784 B and 6 / 400 B). The rows above the pin are the ICL 2.4 measurement.

Oracle cross-check (2.1 function UNPROVEN, SDK twin EXACT, shipping-vs-shipping delta): d3d.ren 8 COMPILER_VARIANT_CANDIDATE
(DeleteSurface, UnlockSurface, LockScreen, UnlockScreen, ReallyBlitToScreen, BlitToScreen, dalloc, AddDebugMessage; 784 B),
soft.ren 6 (DeleteSurface, UnlockSurface, UnlockScreen, BlitToScreen, dalloc, dalloc_z; 400 B). The other SDK-strict
functions are labelled SOURCE_OR_COMPILER_DELTA by the classifier, but inspection shows the same compiler idioms (see the
classifier note below); they are not promoted.

**Residues with diagnosis** (2.1 unless stated):
* *Compiler* (newer Intel back end; source proven on the SDK oracle): CreateSurface, DeleteSurface, UnlockSurface,
  UnlockScreen, ReallyBlitToScreen, MakeScreenShot, dalloc, dalloc_z, AddDebugMessage, Create/ReadConsoleVariables (memory-
  operand calls); LockScreen, BlitToScreen (hoisted `&&` loads); LockSurface in soft.ren (`lea` stack address); StrUpper
  (`movsx`). Same list for both renderers where present.
* *Source form not found*: SwapBuffers in both SDK builds -- the target lays out the BltFast branch as fall-through with
  `destRect` above `fx` in the frame; the five control-flow and six declaration variants tried give either the layout or the
  block order, not both (153/400 bytes differ in d3d.ren). In 2.1 it is compiler-blocked anyway (memory-operand calls,
  `(x-1)|(y-1)`).
* *TU context / operand order*: soft.ren SDK StrUpper (6 bytes: `[ebp+ebx]` / `[ebx+ebp]` commuted; the d3d.ren -O1 build
  of the same text matches).
* *Source revision*: CountSetBits in the SDK builds uses 16-bit counters (`and r,0xffff` after each increment); 2.1 is
  reproduced with `int` counters -- the 2.1 text is the one stored.

**Classifier note (no change made to scripts/deltaclass.py):** ICL 2.4 forms stack addresses as `mov r,N; add r,esp`
where the newer compiler emits `lea r,[esp+N]`; deltaclass records the `N` of the former as an immediate event (`I<N>`), so
an otherwise identical pair is pushed out of NEAR_CODEGEN_ONLY (evidence: soft.ren LockSurface 2.1 0x5070 vs SDK 0x5070,
`~~ events insert candidate['I40']`, the only event difference). Suggested refinement: treat `mov r,imm` immediately
followed by `add r,esp|ebp` as a stack slot (no event). Not applied (calibration owner).

## 7. Licence hygiene

`recon/renderer/` holds only our text: `include/r_common.h` (ABI-derived declarations), `common/common_stuff.cpp`,
`soft/soft_stubs.cpp`, `manifest.json`. The surface unit, written with the Talon unit's structure, is stored as the
seeded unit `recon/seeded/renderer_surface` (base `assets/external/gh_avp2_recon` @ 589e337b99e8,
`src/d3dren/sys/d3d/d3d_surface.cpp` sha256 b9c88223..., 176 lines copied by range, 160 ours; 4 of our substantive text
lines also occur in some seed tree); `build_renderer.py` materializes it into `build/renderer/seeded/` and checks the
recorded sha256. `python scripts/seedtext_audit.py recon/renderer`: common_stuff.cpp 7/31, r_common.h 4/41,
soft_stubs.cpp 1/3 (the Talon/Jupiter declaration `void d3d_ReadExtraConsoleVariables()`; flagged by ratio only) -- no file
with >= 10 verbatim seed lines.

## 8. Next renderer clusters (ranked)

| # | cluster | evidence | expected effort / outcome |
|---|---|---|---|
| 1 | d3d.ren 0x40a0-0x50d9 plane clippers (6 fn, 4.1 KB) | NEAR_LOCAL 0.82-0.85 event ratio vs AVP2 unk/100062e0 ClipPoly*; no memory-operand calls; -O2-style region | medium: TLVertex layout + inline colour interpolation; prove on SDK 24.2a first; best chance of 2.1 strict bytes |
| 2 | soft.ren matrix / setup helpers (common_draw MatMul 532 B NEAR_CODEGEN_ONLY, perspective matrix, setupmodel/drawsprite/drawparticles helpers, ~1.9 KB) | NEAR, soft.ren is 93 % free of memory-operand calls | low-medium; FP scheduling may still differ in 2.1 |
| 3 | common_init (GetHook, Term, GetSupportedModes, FreeModeList, RenderDLLSetup, Init: d3d.ren 0x15aa0-0x16430, soft.ren 0x3f70-0x4b31, ~5 KB) | NEAR_LOCAL / STRUCTURAL, slot identities proven, RETURN-code semantics in renderer.md | medium; DirectDraw enumeration uses COM calls -> SDK-oracle proof, 2.1 compiler-blocked |
| 4 | d3d.ren optimized-surface unit (0x1ded0-0x1ed10: DestroyTiles, Optimize/Deoptimize, Start/EndOptimized2D, BlitToScreen3D) | same object as the surface unit in d3d.ren; Talon d3d_optimizedsurface STRUCTURAL/MAJOR | high (D3D3 vs D3D7 texture tiling) |
| 5 | toolchain: ~~obtain ICL 3.0~~ done (ICL 3.0 98309, 2026-10); optional: the VTune-3.0-CD builds B98121-B98171 or 4.0 P99026 for the four residues | section 4, docs/toolchain.md | 2.1 strict now follows the SDK oracle proof directly |

## Reproduce

```
set PYTHONHASHSEED=0                             # deterministic feature-candidate ties (section 3)
python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren
python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren --features-only
python scripts/renseed.py
python scripts/build_renderer.py                 # strict, all four modules + oracle cross-check
python scripts/build_renderer.py --rank          # flag ranking (writes nothing under analysis/)
python scripts/seedtext_audit.py recon/renderer
```
