# Toolchain

What built the shipping binaries, how we know, and how to reproduce the build environment.
Status markers: **[EVIDENCE]** measured fact, **[HYPOTHESIS]** not yet proven, **[OPEN]** unresolved.

## Command-line environments

| variant | tree | env script | notes |
|---|---|---|---|
| `msvc5_sp3` | `C:\tools\msvc5_sp3` | `scripts/env/msvc5_sp3.cmd` | Visual C++ 5.0 + Visual Studio 97 SP3. Current default. |
| `msvc5_rtm` | `C:\tools\msvc5_rtm` | `scripts/env/msvc5_rtm.cmd` | Visual C++ 5.0 RTM (tree lacks `rc.exe`; use `--link-tc msvc5_sp3`). |
| `msvc6_rtm` | `C:\tools\msvc6_rtm` | `scripts/env/msvc6_rtm.cmd` | differential reference only. |
| DirectX SDK | `C:\tools\dx6sdk`, `C:\tools\dx61sdk` | `B2_DXSDK=<name>` before calling an env script | `build.py --dx dx6sdk` (default). |
| `intel_cc_2.4` | `C:\tools\intel_cc_2.4_icc98012` | `scripts/env/intel_cc_2.4.cmd` | Intel C/C++ 2.4 P98012 (+ msvc5_sp3 headers/libs/link): B1.0 / SDK 24.2a renderers. |
| `intel_cc_3.0` | `C:\tools\intel_cc_3.0_p98309` | `scripts/env/intel_cc_3.0.cmd` | Intel C/C++ 3.0 98309 (+ msvc5_sp3): B2.0/2.1 renderers (`recon/manifests/renderer.json`). |

`C:\tools` is the default place; set `B2_TOOLS` to use another one. A strict match depends on these exact files:

| Compiler | File | SHA-256 |
|---|---|---|
| Visual C++ 5.0 SP3 | `CL.EXE` | `bf9f9c74f756fed96e13f7f9a4273495c7dde0a1fb968e3ef6d760ad6d73dfeb` |
| Visual C++ 5.0 SP3 | `C1.DLL` | `7f12a4a889c5a0277f12c391ca462657dc81ef7be769faf629331bd117983d5d` |
| Visual C++ 5.0 SP3 | `C1XX.DLL` | `e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9` |
| Visual C++ 5.0 SP3 | `C2.EXE` | `e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae` |
| Visual C++ 5.0 SP3 | `LINK.EXE` | `04c892989f4cc8076ef45e033215eb7aefbdf1459cbee9b13a81f8ddb718b579` |
| Intel C++ 3.0 | `icl.exe` | `52cf776fef327cff805828da63f405b169f776812a918124f35b26ecfde5844a` |
| Intel C++ 3.0 | `mcpcom.exe` | `e91f52e238f84185a40384531440e204bd274008be503174045ec813221890c9` |
| Intel C++ 2.4 | `icl.exe` | `3fb83eae6ceb07338db78fbcf6f88e297d500790ab7fa67fe6da6066952de8e2` |
| Intel C++ 2.4 | `mcpcom.exe` | `bb669984c9cb4c154dceae5b948a5674102e499a412465dbc92aad3960be67ad` |

Note: link.exe
needs `msvcp50.dll` next to it (copied from `VC\REDIST` into `SHAREDIDE\BIN`).
Env scripts touch only PATH/INCLUDE/LIB of the calling process (no registry, no IDE).

Build: `python scripts/build.py {cshell|object|cres|serv} "<config>" --tc <compiler tree> [--link-tc <linker tree>] --src build/src/game --map`
(`scripts/measure.py` builds and measures all eight source-available targets).

## Toolchain policy (owner, 2026-10)
- The exact historical tool binary is **not** a prerequisite. Nearby builds are ranked by measured
  output against Blood II (`scripts/tcrank.py`: per target and per function, which back ends reproduce
  the shipping code strictly with the same linker). The best-measured back end is used; a function
  reproduced only by another nearby back end is labelled COMPILER_VARIANT_MATCH (source proven, exact
  back end not).
- link.exe 5.10.7287 is desirable for whole-image identity only. A module is **CODE_CLOSED** when every
  function is EXACT_MATCH/FUNCTION_MATCH_STRICT and the remaining image differences are deterministic
  linker layout/metadata (Rich linker build, import/thunk order, section layout, timestamps);
  whole-file identity stays a separate, higher state (EXACT / EXACT_EXCEPT_TIMESTAMP).
- First ranking (same SP3 linker): CShell -- SP2 = NT5-beta 7156 = SP3 97.71 % strict, RTM 88.4 %;
  Object -- SP3 87.46 % > NT5 85.79 % > SP2 85.34 % >> RTM 49.2 % >> VC6 15.7 %; Blood2Sv -- SP2 = NT5 =
  SP3 88.73 % > RTM 86.1 %. Object union over back ends: +58 functions only other back ends reproduce.
- **Caveat (measured):** VC5 code generation also depends on *TU context* (how many declarations /
  functions precede a function). Crude context variants (forced-include fillers) reproduce 70 of the 261
  Object functions SP3 misses -- including 40 of the 58 "other back end only" ones. So part of the
  apparent back-end difference is header/TU-context difference (original header revisions), not a
  different `c2.exe`; COMPILER_VARIANT_MATCH must be confirmed against the real TU context.

## Evidence

### Linker
- **[EVIDENCE]** All 2.x game modules and all 1.0/2.x engine modules have PE linker version 5.10
  and a Rich header. Exporting modules record `Linker510` build **7287** in the linker-generated
  export object. Non-exporting EXEs, including Client.exe 2.x and Blood2sv.exe, have no such
  entry; their Rich header alone cannot distinguish 7287 from 7303 (see Rich-header semantics).
- **[EVIDENCE, host control 2026-10-18]** With the unmodified VS97 SP3 `link.exe` 5.10.**7303**,
  frozen cached inputs/libraries/order and CVTRES, binding all 111 imported MSVCRT entries to
  the authentic VC5 SP3 redistributable reproduces the oracle's complete INT/IAT order for
  CShell 2.1 (**128/128**, modern host 52/128) and Blood2sv 2.1 (**375/375**, modern host 24/375).
  Both hosts already reproduce the raw import descriptor directories and the target order
  of the 3/33 measured `FF 25 [IAT]` sites (including embedded tail jumps); historical binding
  also reproduces all raw INT/IAT bytes. Thus 7287 is **not required for these import-order
  properties**. LINK calls its host CRT's unstable `qsort`: comparator `0x40f8d0` compares
  case-sensitive archive member names, and `0x432130` sorts ICF candidates by effective raw
  size and relocation count without a tie-break. Identical before-sort vectors acquire
  different tied permutations and map survivor owners under the two hosts. Full traces,
  hashes, strict diagnostic results and limits: `docs/experiments/2026-10-18-crossproject/xp-link/REPORT.md` and its
  `measurements.json`, `icf-oracle.json`, `summary.json`.
- **[OWNER DECISION, PROVISIONAL, 2026-12-12]** The default VC5 SP3 game build uses the historical
  linker host for Object.lto (2.1 and Nightmare) and the standalone servers (Blood2sv and B2NmSrv).
  Both CShell and CRes configurations use the stock host. Switch all game targets to the historical
  host once the LTGUIMgr residue is resolved and a strict comparison under that host preserves
  the 2.1 `CLTGUIFadeItemCtrl` deleting destructor. That function became ambiguous in the
  all-historical, source-built CShell control.
- **[END CONDITION MET, 2026-12-12]** With per-TU `/YX`, the SP3 LTGUIMgr build and the lane astra-object
  control-source corrections (`candidates/astra-object/gui6/CENSUS.md`), every mapped CShell 2.1 and
  Nightmare function is exact (685,231/685,231 and 701,258/701,258 strict bytes), zero LTGUIMgr residue,
  and both deleting destructors stay exact under the historical host. All game projects (CShell, Object,
  CRes, servers) now use the historical host; `--stock-link-host` remains as a control. The hardened
  eight-target gate passed +24/0. LTGUIMgr defaults to `msvc5_sp3`: SP3 reproduces the order of all 219
  public archive code symbols; the original service pack is not uniquely identified.
- **[EVIDENCE, 2026-12-12]** The `candidates/astra-object/series/CENSUS.md`, `profile.json` and
  `audit.json` experiment on the two game source patches and selected host reproduced 59/59 Object
  imports and 375/375 server imports with fixed response input order. It measured 100% strict
  function bytes for both Objects and 99.82% for both servers. The combined eight-image game gate
  recorded 363 new strict names and zero losses, including 17 gains from the source patches alone.
  With the series held fixed through 0005, the three-round game gate recorded 346 new strict names,
  zero losses and reproducible candidate images across all eight targets. Every compiler object
  agreed between hosts after COFF timestamp normalization. This run used the private Git patch
  backend to materialize the series because GNU patch could not start in the sandbox.
- `scripts/build.py` holds the per-project switch and checks the SHA-256 pins from the host
  control for SP3 `VC/BIN/link.exe` and `VC/REDIST/msvcrt.dll`. It runs byte-identical copies with an
  empty `link.exe.local` in a fresh directory under `build/link-host/`, removed after the link.
  The compiler and resource compiler use the existing toolchain environment. Explicit alternative
  linker toolchains and `B2_LINK_DIR` overrides retain their diagnostic behavior. For a fixed-source
  comparison, use `scripts/measure.py --stock-link-host` and `scripts/gate.py --compare-link-hosts`.
- **[EVIDENCE, 2026-12-12, astra-object]** LTGUIMgr now builds with a fresh VC5 automatic
  `/YX` cache per translation unit and a shared `/Zi` PDB. The control matched 198/219
  released archive function positions, up from 45/219 without `/YX`, and gained 38 strict
  names with zero name-level losses on each linker host across both CShell configurations.
  Cross-TU cache reuse changes the emitted size of `LTGUIListCtrl::GetLastDisplayedIndex`
  from the native 96 bytes to 112. The historical PCH filenames are unknown.
  `--shared-pch` enables that reuse for diagnostics, with the mode recorded in the
  measurement and gate reports.
- **[EVIDENCE]** Rich counts/order are unchanged by this CRT switch: CShell has 456 unmarked
  modules, one Cvtres500 1668 module and one Linker510 7303 export object; Blood2sv has 889
  unmarked modules plus one Cvtres500 1668 module and no export stamp. Moving `.res` from
  first to last changes both images from Cvtres-first to unmarked-first under **both**
  hosts. Resource-last reproduces the oracle's entry order; CShell retains the genuine
  7303-versus-7287 export stamp difference. Therefore “7303 emits Cvtres first regardless
  of input order” is false for both these Blood II image kinds, not just Blupi.
- **[EVIDENCE]** The exporting-module stamp still identifies the original linker as
  **5.10.7287**; recovering that binary remains necessary to reproduce its authentic stamp.
  The import-order and Rich-order controls do not establish full 7287/7303 equivalence.
  CShell retains source/layout differences, while Blood2sv's historical `.text` differs by
  two bytes; conservative ambiguity/data-target checks remain in force. The scoped parent
  clock does not freeze CShell's generated export-directory timestamp; an unchanged frozen
  generated EXP control repeats byte-for-byte and preserves every measured sort property.
  Known builds: 5.00.7022 (RTM), 5.02.7132 (SP1/SP2, no Rich), 5.10.7168 (PSDK 11/97,
  no Rich), 5.010.7255 (CE beta1, no Rich), **5.10.7287 (target)**, 5.10.7303 (SP3),
  5.011.7351 (CE 2.0). The 7287 binary was not found on the media searched. **[HYPOTHESIS]** It was an SP3 pre-release;
  remaining source/input/layout differences require their own controls before attribution
  to that unavailable patch build.
- **[EVIDENCE]** 1.0 game modules (CSHELL/OBJECT/CRES/SRES, Nov 1998) were linked by a **5.00**
  linker (no Rich header, separate `.idata` section) — the game team updated its linker between
  1.0 and 2.0; the engine team already used 5.10.7287 in Nov 1998.
- **[EVIDENCE]** `cvtres` 5.00.1668 (Rich prodid 6) in every module with resources; SP3's cvtres
  emits the same build (CRes.dll rebuild has an identical Rich header).

### Compiler
- **[EVIDENCE]** All first-party objects in shipping 2.x modules are "unmarked" in the Rich header,
  i.e. compiled by a pre-VC6 compiler (VC 5.0 `cl` 11.00.x emits no `@comp.id`).
- **[EVIDENCE]** CShell (built with `/Ot /Oi /Oy /Ob1`, no `/Og`): with patches 0001–0002 every game
  function matches with the SP3 compiler (and LIBCMT objects match SP3's LIBCMT).
- **[EVIDENCE]** ObjectDLL (`/G5 /O2`): SP3 compiler → 95.6 % of linked function bytes match;
  RTM compiler → 64.9 %. Remaining SP3 differences are instruction-scheduling permutations of
  identical size (`c2.exe` back end). `/G6`, `/GB`, `/Ox` give byte-identical results to `/G5 /O2`
  with SP3; `/Ob2` is far worse (68 %). So the released `.dsp` flags are right and the
  **back end differs from SP3's `C2.EXE`**. Measured: RTM 66.0 %, SP2 94.1 %, SP3 = SP3-JPN = SP3-DEU
  95.6 % (ObjectDLL located bytes). There is no VC5 Processor Pack for x86; VB5 SP3's c2 (11.00.7182)
  is not a VC back end. **[HYPOTHESIS]** the original c1xx/c2 come from the same SP3 pre-release as
  link 7287 (SP3's c1xx/c2 are build 7303; SP2's 7149/7153).
- **[EVIDENCE]** Release flags per project (from the `.dsp`, confirmed by codegen):
  CShell `/G5 /MT /W3 /Ot /Oi /Oy /Ob1`; Object `/G5 /MT /W3 /O2`; CRes `/MT /W3 /GX /O2` (no code);
  CoolServ `/MT /W3 /GX /O2 /Yu"stdafx.h"` + static MFC (`Use_MFC 5`).

### Libraries
- **[EVIDENCE]** CRT: LIBCMT objects in CShell/Object match VS97 SP3 `LIBCMT.LIB` 100 %.
  Server (static MFC) residual of ~5 KB in `strgtold`/`open`/`wincore`/`occcont` suggests a slightly
  different CRT/MFC revision for that build. **[OPEN]**
- **[EVIDENCE]** Released `Misc/StdLith.lib` is VC6-compiled (`Utc12_CPP` 8168, 1999-03-18) — it is
  **not linked** into any shipping 2.x game module (no StdLith function present, no VC6 entries in
  Rich headers). `LTGUIMgr.lib`/`BareList.lib`/`GameSpyMgr.lib` are VC5-compiled (no `@comp.id`).
- **[EVIDENCE]** `Linker512` 8034 Rich entries come from DirectX 6.0/6.1 import libraries (ddraw,
  d3dim, dplayx, dsound members carry that comp.id; reproduced by linking with the DX SDK).
- **[EVIDENCE]** Client.exe 2.x has 3 `Linker600` 8168 + 60 `Import0` entries; no DX 6.x lib contains
  such members. **[HYPOTHESIS]** a VC6-built `mss32.lib` (Client 2.x imports 59 functions from
  mss32.dll; Miles was added in 2.0). Not verifiable without that lib.

### DirectX SDK
- Builds use `dplobby.h`, `dplay.h` etc. from `C:\tools\dx6sdk` (DirectX 6.0). The game modules'
  code does not distinguish 6.0 vs 6.1 headers so far (identical results). **[OPEN]** confirm with
  the engine modules once relevant.

### Renderers: probably not MSVC (measured 2026-10)
- **[EVIDENCE]** Idiom counts over whole code sections: `add esp, -N` d3d.ren 411, soft.ren 153 vs
  Client.exe 2, Server.dll 0, Object.lto 0 (known VC5); stack-argument stores `mov dword ptr [esp+N]`
  d3d.ren 3,364 vs 3,622 pushes (Server.dll: 0 vs 8,820). VC5 does not emit `add esp, -N`.
- **[EVIDENCE]** Their Rich headers contain only Unmarked objects + Linker510 7287 + Cvtres 1668: a
  compiler without `@comp.id`, linked with the same Microsoft linker.
- **[EVIDENCE]** further Intel idioms: `lea esi,[esi+0]` padding (8D B4 26 00 00 00 00) d3d.ren 123,
  soft.ren 125, Client/Server 0; `push edi,esi,ebp,ebx` prologues / `pop ebx,ebp,esi,edi` epilogues
  ~50/~100 vs ~0. Intel C/C++ Compiler **2.4 (P98012, binaries 1998-01-13)** obtained from the Intel
  Developers Insight CD (Aug 1998), statically unpacked, `scripts/env/intel_cc_2.4.cmd` (uses the
  msvc5_sp3 headers/libs/link; `-Qvc5`): its output reproduces the d3d.ren call shape exactly
  (`add esp,-0Ch`, `mov [esp+N]` argument stores, `call [reg+N]`), its objects carry no `@comp.id`
  (= "Unmarked"). **[HYPOTHESIS, strong]** renderers = Intel C/C++; **[OPEN]** 2.4 vs 3.0 (late 1998;
  not obtained) -- decide by matching real renderer functions. Engine/game modules remain VC5.
- **[EVIDENCE] Renderer toolchain pinned:** Intel C/C++ **2.4, `-O2 -Qip`** (default blend scheduling)
  reproduces soft.ren StartOptimized2D 0x14320, EndOptimized2D 0x14330, DeleteContext 0x14280 and
  UnbindTexture 0x25620 byte-for-byte at their RVAs (`scripts/iclpin.py`, candidate C in
  `recon/renderer_pin/soft_slots.c`). `/G5` breaks StartOptimized2D; without `-Qip` UnbindTexture's
  call into the file-local helper 0x255c4 does not get Intel's register (eax) argument passing. ICL 3.0
  is therefore not required (policy: measured nearby build).
- **[EVIDENCE] Correction (2026-10, docs/seed_pass/renderer_avp2.md): the B2.0/2.1 renderers come from a newer Intel
  compiler than ICL 2.4 P98012.** ICL 2.4 never emits memory-operand indirect calls (`call [reg+N]`: 0 of 1,225 in 46 compiled
  units); the renderers built up to Dec 1998 have none either (B1.0, LithTech SDK 24.2a), B2.0/2.1 d3d.ren has 546. One
  reconstructed source compiled by ICL 2.4 reproduces the SDK 24.2a d3d.ren/soft.ren functions of the surface and common_stuff
  units byte for byte (38 functions, `scripts/build_renderer.py`), while their B2.1 copies differ only in code generation
  (memory-operand calls, hoisted `&&` operand loads, `lea` stack addresses). The four soft.ren pin functions contain none of
  these constructs. Flags measured per module on those units (`build_renderer.py --rank`): **d3d.ren -O1 -Qip** (18 of 20
  functions vs 4 with -O2; per-file settings -- d3d.ren also has -O2-style regions and mixes truncating `fldcw` conversions
  with plain `fistp`), **soft.ren -O2 -Qip** (20 of 23 vs 7 with -O1); `-Qip` is needed for the dual (stack/register) entry
  of non-static functions called inside the unit. **[HYPOTHESIS]** ICL 3.0; until it is found, ICL 2.4 reproduces B2.1 only
  where none of the new idioms occurs (64.5 % of d3d.ren's first-party bytes are in functions with memory-operand calls, 7.1 %
  of soft.ren's), and the SDK 24.2a builds serve as the second (ICL-2.4-era) oracle.
- **[EVIDENCE] Renderer toolchain pin (2026-10): B2.0/2.1 d3d.ren and soft.ren = Intel C/C++ 3.0** (measured with build
  **3.0 98309**, the "Plug-in V3.0 P98309 Patch" of 12/18/98, binaries 1998-11-10; `C:\tools\intel_cc_3.0_p98309`,
  `scripts/env/intel_cc_3.0.cmd`). Probes: ICL 3.0 emits `call [reg+disp]`
  through struct members/vtables, `(x-1)|(y-1)` for `x==1 && y==1`, `add r,r` chains for `*8`, where ICL 2.4 P98012 emits
  `mov r,[r+disp]; call r`, two compares and `shl`/`lea [r*8]`. Strict (`build_renderer.py`, unchanged engverify) with the
  same source and flags: **d3d.ren 2.1 18 of 20 functions EXACT_MATCH (2,144 B; ICL 2.4: 5 / 208 B), soft.ren 2.1 21 of 23
  (3,088 B; ICL 2.4: 7 symbols / 176 B)**; the SDK 24.2a oracles stay ICL 2.4 (2.4: 18/20 and 20/23; 3.0: 4 and 6), so the
  LithTech renderers switched compilers between the SDK build (1998-12-17) and B2.0 (1999-02-12). Flags unchanged: d3d.ren
  `-O1 -Qip`, soft.ren `-O2 -Qip` (3.0 `-G6` = blend; `-G5`, `-Op`, `-O1`/`-O2` swapped all worse). The four soft.ren pin
  functions match with both compilers (`B2_ICL_TC=intel_cc_3.0 scripts/iclpin.py`). Not proven to be the exact build:
  the earlier 3.0 builds B98121/B98152/B98171 (VTune 3.0 CD only) and 4.0 P99026 (Jan 1999) are not obtained; the residues
  (d3d.ren ReallyBlitToScreen frame-slot order, SwapBuffers block layout; soft.ren StrUpper `[ebp+esi]`/`[esi+ebp]` operand
  order, ReallyBlitToScreen) may be source, TU context or build differences. Policy: nearby build ranked by measured output
  -> intel_cc_3.0 for the 2.x renderers, intel_cc_2.4 for the B1.0 / SDK 24.2a / Shogo-1998 renderers.
- **[EVIDENCE] Rich header / CRT do not constrain the Intel version:** every 2.x renderer object is "Unmarked" (Intel
  objects carry no `@comp.id`; 261 / 276 entries, same as B1.0 260 / 273), plus `Linker512` 8034 (DirectX 6.x import libs),
  `Cvtres500` 1668 and `Linker510` 7287; native startup/thread-management code has unique body-pattern matches to VC5 SP3 LIBCMT. Private natural links
  load Intel `libm`/`libmmt` members; selected floor/modf/sin/cos members, plus D3D sqrt/tr_X, have masked native
  body-pattern correspondences in the four oracles. Ancillary loaded sections without native hits stay unproven.
  These patterns do not establish complete original archive identity or strict relocation-target equivalence; the
  exact original math-library selection and literal per-TU `/MT` spelling remain inferred. No successful PE/link/gameplay
  claim follows from these diagnostics. `chkstk` alone is interchangeable across runtime variants. See immutable diagnostics in `recon/results/20261012T044620658401Z-fullgame-renderer-crt-selection-1012-f015a473a056.json`. Idiom census (`scripts/iclidioms.py`, non-esp memory-operand calls / `shl;sar 24`):
  B1.0 and B2-demo d3d.ren (Oct/Nov 1998) 1-2 / 17, SDK 24.2a and Shogo smpr21u (Dec 1998) 1 / 11-16, ICL 2.4 objects 0 / 19;
  B2.0 = B2.1 d3d.ren 552 / 0 (identical `.text`), soft.ren 62 / 0. **Shogo 2.214 soft.ren (1999-03-01) is the B2.1 soft.ren
  build** (6 differing bytes, timestamps); Shogo 2.214 d3d.ren (1999-03-09) is still an ICL 2.4 build (the 2.4 objects of
  the surface/common_stuff units match it 16 times, the 3.0 objects 4 times; 1 / 5 in the census). TNN Hunter 2 (1999-09)
  and Sanity (2000-07) renderers mix ~55 Intel objects (memory-operand calls, no `shl;sar 24`, Intel padding) with ~110 VC6
  objects: a 3.0-or-later Intel compiler, not datable from the census; Ozymandias and KISS renderers are VC6 only.

### Reproducible Intel builds (2026-12-21)

ICL 2.4 and 3.0 let two accidental inputs reach the generated code: heap memory they never initialised, and
the numeric addresses of their own memory blocks. Current Windows randomises both, so a unit near a
decision boundary can come out in several versions from identical input. Measured on `world_visibility.cpp`:

| Environment | d3d.ren (ICL 3.0) | d3d.ren@sdk24.2a (ICL 2.4) |
|---|---|---|
| normal process | 2 versions, 33 of 400 differ | 2 versions, 15 of 200 differ |
| debug heap only | 3 versions, 40 of 400 differ | 1 version (200 runs) |
| debug heap and fixed block addresses | 1 version (500 runs) | 1 version (500 runs) |

For ICL 3.0 the version is a function of the address of one 4 MB block: 44 of 46 observed addresses always gave the
same code. The cause inside the compiler (most likely ordering by pointer) is not traced. Address randomisation
flags do not help, because heap creation adds its own random gap.

`scripts/compiler_process.py` therefore runs `icl.exe` and `mcpcom.exe` as debuggees and places every
reservation at a fixed address. It changes no compiler file, code, option or system setting. All Intel builds
(suites, private builds, gate) use it; 187 renderer objects compiled 12 times each do not vary, and all accepted
rows of the eight images hold. The layout is one fixed choice for all units; the original machines' layout is unknown.
`scripts/test_compiler_process.py` guards this. Never retry a gate build to get past a varying object.

**The folder (2026-12-23).** With fixed addresses the text of the folder still reached the code. A gate refused
`r_DrawBSP` in d3d.ren although only a member name in a header had changed. In the folder of that private build
the unit gave the refused version in 100 of 100 runs, in 91 other folders of the same length never. The names in
the source count in the same way: they lie in the same uncleared memory. So a checkout in an unlucky folder, or
a gate build with an unlucky random name, could differ from the same source elsewhere.
The compiler processes therefore get their own drive letters, which no other process sees: `B:` is the source
tree, `O:` the folder of the object, `T:` the temporary folder. Commands, paths and environment are now equal in
every checkout, and two folders give the same object, byte for byte apart from the time stamp. All accepted rows
of the four renderer images hold with it. What remains is a real property of the source: a longer or shorter
name in a shared header can change `world_visibility.cpp`, and then it does so everywhere.

### Rich-header semantics (measured)
- **[EVIDENCE]** The `Linker510` entry is not "the linker" in general: it is the linker-generated
  export object and appears exactly when a module has exports (test: same object linked by SP3 link
  with a `dllexport` -> `Linker510 7303 x1`; without -> no entry). Hence Client.exe 1.0 (2 exports)
  shows `Linker510 7287`, Client.exe 2.x (0 exports) and Blood2sv.exe show none. It still identifies
  the linker build used for every exporting module: 5.10.7287.
- **[EVIDENCE]** VC6 `link.exe` stamps PE linker version 6.00 even with `/LINK50COMPAT`, so no shipping
  module (all 5.10) was linked by VC6's linker.

### Public VC5 compiler sources (cross-check)
- GitHub org `archaic-msvc` hosts VC 5.0 RTM / SP1 / SP2 / SP3 trees (commits pinned by
  isledecomp/reprobit: RTM `8abf95ce980161ad87b0b02402269cce76988953`, SP1
  `401174749393c9991a6b91425a795e04e8bdeedb`, SP2 `4ebf02022705b4c9e9108d3ed3f286ed80ba2ed9`, SP3
  `259a03f0bc863de5baf657ec064cb60cb20a2cdc`). Our RTM/SP2/SP3 compiler and linker files are
  blob-identical to them. **SP1 and SP2 ship the same compiler and linker** (only `eecxx.dll`
  changed), so `msvc5_sp2` = the SP1/SP2 toolchain. c2 builds: RTM 11.00 (1997-01-23), SP1/SP2
  11.00.7153 (1997-06-05), SP3 11.00.7303 (1997-11-04). decomp.me hosts no VC 5.0 at all.

## Build-procedure notes (deviations from the IDE that are codegen-neutral)
- **Corrected 2026-10:** `/YX` is *not* codegen-neutral (it shifts the TU symbol count, on which VC5
  code generation depends; docs/object_residue.md). `build.py` now keeps `/YX /FD` and compiles
  serially in `.dsp` order with one shared PCH (`--pch ide`, default; `--pch drop` = the old parallel
  procedure without `/YX /FD`). CoolServ's explicit `/Yc`/`/Yu` PCH is honoured.
- msdev adds `/incremental:no`, `/pdb:`, `/implib:` to Release links; `build.py` does the same.
- Objects are passed to the linker in `.dsp` order (= msdev order). Full original input
  parity is a separate question from this convention. The fixed-input CShell/Blood2sv
  host-runtime control reproduces all oracle INT/IAT slots with unchanged LINK 7303 and
  the historical CRT; a different linker build is not needed to explain those permutations.
  Resource position also controls Rich entry order. Remaining LTGUI/source/layout and
  export-stamp differences are not resolved by either result (see Linker).
