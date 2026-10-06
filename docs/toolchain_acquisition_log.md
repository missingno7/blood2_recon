# Toolchain acquisition log

Retrieved 2026-10-06 (all from archive.org; nothing installed on the host - 7-Zip extraction only).
Machine-readable provenance: `C:\tools\provenance\blood2_*.provenance.json` (per artifact) and
`blood2_toolchain_trees.provenance.json` (how each tree was composed), `blood2_toolchain_inventory.json`
(version / size / SHA-256 of every tool binary). Raw downloads: `C:\tools\download\{vs97,vc5x,vc6,dx,msdn,ce,ftp}`.

## Downloaded artifacts (all "original media ISO rip" unless stated)

| name | archive.org item / file | size | sha256 (prefix) | md5 | notes |
|---|---|---|---|---|---|
| vs97_pro_disc3 | microsoft-visual-studio-97-professional-edition-disc-3 | 655605760 | 99101fb01f564ba9 | bf71b8fc2d23c5de13734b189dc341cb | VC++ 5.0 RTM (DEVSTUDIO\VC) |
| vs97_sp3_X03-50158 | Microsoft_Visual_Studio_97_Service_Pack_3_X03-50158_1997 | 296183808 | 23cacc6604150cb4 | afdd3e3a9089a7a9f6396f9f628cf4de | SP3 CD |
| vs97_sp3_MSDN_Dec1997 | MSDN_VisualStudio_97_SP3_December_1997 | 295876608 | fd90bf08b2ee8a76 | ba129ef798350687cc4ffcc37a28f496 | same payload as SP3 CD |
| vs97sp3_web | vs97sp3/vs97sp3.zip | 95851751 | bd47cf619297b3d4 | e25a5de59a663cd0b5bd3d1089f8adc8 | REPACK (zip of the web download); VC payload byte-identical to CD |
| vc50_tech_preview_ie40 | ms-vc50tp-ie40/VC_TECH_PRE.ISO | 592238592 | b45a94cd0c143fd9 | 51333ba95de97fb256fc080c8d2c57df | contains the full **VS97 SP2** tree (\VSSP2) |
| vc50_enterprise_cd1 / vc50_pro_cd1 / vc_vj_select_apr1997 | various | - | - | - | all RTM compiler; cross-check only |
| vc50_learning_edition | Microsoft_Visual_C_Learning_Edition_Version_5.0_Microsoft_1997 | 549036032 | 4088c7bdd50d4d6a | c46881834386ff176c5c92d8561d5751 | own cl.exe 44544 and c2.exe **10.099** (no P5 optimizer) - not usable |
| vc6_pro_cd1 | vsp600enu/VSP600ENU1.iso | 619120640 | 2634ca4481635398 | 37f23ed6de2ec1c96249813d7aea6b67 | VC6 RTM (cl 12.00.8168) |
| dx60_sdk | dx-6-sdk/Dx6SDK.iso | 430223360 | f592938992031fd0 | 563fad13207f30c0435a19aff4a46cea | DirectX 6.0 SDK CD |
| dx61_sdk_gold | ms-dx61-sdk/Dx6_1_Gold.iso | 613111808 | c327a81858ef0356 | 4e94ad1177dea0d853f5ba21e8d74f74 | DirectX 6.1 SDK Gold |
| dx61_sdk_image_exe | dx61sdkimage.exe | 75224112 | 4ce3b6737683cb2e | c43d0071c84244858d40a94ed9a37ceb | InstallShield image; include/lib identical to Gold ISO |
| psdk_nov1997 | msdn-disc5-november-1997-1197-partno-99609 | 682524672 | a4ecbf99a18fd83e | 2a9682942c00dfcce45e32ce8e2149fa | Platform SDK; source of link 5.10.7168 |
| ce20_toolkit_beta1_link, ce200_toolkit_link_7351 | ms-wince20-toolskit-beta1, visual-studio-6-for-windows-ce | 450560 / 474112 | 4f0a3922e0471f19 / 41dca4f3638aa843 | see json | single files extracted over HTTP |
| msdn_oct1997_disc1, msdn_aug1997_disc9, ftp_developr_mirror | ... | - | - | - | searched for SP1/SP2/other linkers; nothing used |

VS97 Pro discs 1 and 2 were downloaded to check the layout (they are VB/VFP/VI/VJ, no VC++) and then deleted.

## Trees (C:\tools)

| tree | cl | c1 | c1xx | c2 | link | cvtres | mspdb50 | Rich emitted by link |
|---|---|---|---|---|---|---|---|---|
| msvc5_rtm | 11.00.7022 | 11.00 | 11.00 | 11.00 | 5.00.7022 | 4.00 | 5.00.7022 | none |
| msvc5_sp2 | 11.00.7022 | 11.00.7113 | 11.00.7149 | 11.00.7153 | 5.02.7132 | 4.00 | 5.00.7113 | none |
| msvc5_sp3 | 11.00.7022 | 11.00.7113 | 11.00.7303 | 11.00.7303 (sha e75aecaf4073) | 5.10.7303 | 5.00.1668.1 | 5.00.7113 | Linker510 7303, Cvtres 1668 |
| msvc5_cc_sp3_jpn / _deu | compiler-only overlays (SP3 JPN/DEU c1/c1xx/c2) | | | | | | | identical output to sp3 |
| msvc5_link_psdk1197 | linker-only: 5.10.7168 "(NT)" | | | | | | | none |
| msvc5_link_ce_beta1_7255 | linker-only: 5.010.7255 | | | | | | | none |
| msvc5_link_ce200_7351 | linker-only: 5.011.7351 | | | | | | | Linker511 (prodid 16) 7351 |
| msvc6_rtm | 12.00.8168 | | | c2.dll 8168 | 6.00.8168 | 5.00.1720.1 | mspdb60 6.00.8168 | Linker600 8168 (.exp) etc. |
| dx6sdk, dx61sdk | headers + libs only | | | | | | | |

Notes
* cl.exe is the same 11.00.7022 driver in RTM/SP2/SP3 (banner never changes); the back end differs (c1xx/c2).
* cl.exe locates c1/c1xx/c2 next to itself, not on PATH: compiler overlays must include cl.exe (they do).
* msvcp50.dll is copied from VC\REDIST into SHAREDIDE\BIN of the trees (needed by msdis100.dll / link.exe). The host's msvcrt.dll is used (KnownDLL).
* Env scripts: `scripts/env/<tree>.cmd`; knobs `B2_TOOLS`, `B2_DXSDK=dx6sdk|dx61sdk`, `B2_LINK_DIR`, `B2_CL_DIR`.
* Windows 11 x64 runs all of the above directly. Smoke test (cl /G5 /MT /W3 /Ot /Oi /Oy /Ob1, link /dll, with .res and DX 6.x headers/libs; DLL loaded with ctypes and exported function called) passed for rtm/sp2/sp3 and VC6.

## Rich header evidence
Shipping (b2.1 CShell.dll): `0 x456, Cvtres 1668 x1, Linker510 7287 x1` (b2.x Client.exe also `Linker512 8034 x5`, `Linker600 8168 x3`, `Import0 x60`).
msvc5_sp3 rebuild of CShell: `0 x456, Cvtres 1668 x1, Linker510 7303 x1` - everything matches except the linker build (7287 vs 7303). Note entry **order** differs (ours: cvtres first, original: objects first) - link command order (.res vs .obj).
* Linker512 8034: DirectX 6.0/6.1 SDK import libs (DDRAW, D3DIM, DPLAYX, DSOUND members are comp.id prod19/b8034; DINPUT, DXGUID, DSETUP, D3DRM, D3DXOF unmarked). Reproduced: DX-using DLL links with `prodid 19 build 8034`.
* Linker600 8168 x3 + Import0 x60 are **not** from any DX 6.0/6.1 lib (none contains Linker600 or short-import members). Client.exe 2.x additionally imports 59 functions from **mss32.dll** (Miles Sound System); the VC6-lib.exe-built mss32.lib (3 descriptor objects + short imports) is the explanation. mss32.lib is not in the repo/assets.
* Linker510 7287 itself is not in any obtained package. Known linker builds: RTM 7022, SP1/SP2 5.02.7132 (no Rich), PSDK Nov97 5.10.7168 (no Rich), CE toolkit beta1 5.10.7255 (no Rich), **7287 (Rich, Linker510)**, SP3 5.10.7303 (Rich Linker510), CE v2.0 5.11.7351 (Rich Linker511). So 7287 is an unreleased/unobtained build between CE beta1 and SP3 (Oct 1997), probably an SP3 pre-release/NT-branch build.

## Compiler comparison (ObjectDLL Release vs shipping OBJECT.LTO 2.1, linked with msvc5_sp3)
located% / FUNCTION_MATCH%: rtm 66.01 / 51.44; sp2 94.06 / 88.38; **sp3 95.56 / 89.78**; sp3_jpn 95.56 / 89.78; sp3_deu 95.56 / 89.78.
c2.exe from VB5 SP3 payload (11.00.7182) is not a VC back end: it exits without writing an object (rc 2 in the build driver); discarded.

## Not obtainable
* VS97 SP1 standalone (SP2 contents obtained via the tech-preview CD; KB says SP1 and SP2 share link 5.02.7132). Not on archive.org / developr mirror.
* A VC5 "Processor Pack" does not exist for x86 (only VC6 PP; archive.org item `vcpp5` holds VC6 PP + SP5 - not fetched, irrelevant to VC5).
* link.exe 5.10.7287 / matching c2 (see above). Searched: VS97 Pro/Enterprise/Select discs, SP2 (tech preview CD), SP3 CD/web/MSDN, VB5 SP3, Platform SDK Nov 1997, MSDN Aug/Oct 1997, Jan 1998 Win32 SDK, Jul/Oct 1998 and 1999 dev-platform discs (listings), Win32/Platform SDK Apr/Jun 1999 (listings), CE toolkits (beta1, v2.0, VC6 CE), ftp.microsoft.com/developr mirror.

## Hunt 7287 (2026-10-06): targeted search for link 5.10.7287 / unreleased VC5 back end, and the renderer compiler

Provenance: `C:\tools\provenance\blood2_hunt7287.provenance.json` (hashes of every extracted file); downloads in `C:\tools\download\hunt7287\`
(single files pulled out of archive.org ISOs over HTTP, small zips/7z; nothing installed; no downloaded installer was executed, only the extracted compilers).
Method: archive.org advanced-search enumeration of ~670 software items (MSDN 1997-99, Platform SDK/DDK, VS97/VS6, CE, NT5 betas,
BEP volumes, DirectX SDKs, Intel CDs) and listing of every ISO/ZIP via `view_archive` for `link.exe|c2.exe|c1xx.dll` (also `.ex_/.dl_` forms).
Limit: tools hidden inside InstallShield/Wise CABs, `.7z`/`.rar`-packed items and raw `.BIN` images were not listed.

### A. link 5.10.7287 / c2 between 7153 and 7303 - NOT FOUND
New compiler/linker builds that were found (all measured; none is 7287):

| source (archive.org item / file) | c1 | c1xx | c2 | link | cvtres |
|---|---|---|---|---|---|
| `cairo5.00.1592.1` (NT 5.0 beta 1 build 1592) `I386\MSTOOLS` (also items `5.00.1592.1-workstation`, `windows_nt_5.0_i_guess`, ...) | 11.00.7156 | 11.00.7156 (1997-07-05) | **11.00.7156** (1997-06-06) | 5.00.7168 (1997-07-04, sha 858a26bd0c18..) | 5.00.1591.1 |
| `cairo5.00.1691.1` (NT 5.0 beta 1 build 1691, 1997-10-23) `I386\MSTOOLS` (also `5.00.1691.1-x-86fre-client-...`) | 11.00.7156 | 11.00.7156 (1997-10-22) | 11.00.7156 | 5.00.7168 (1997-10-19, sha aa43191f503e..) | 5.00.1687.1 |
| `msvcceu.100` (Visual C++ for Windows CE 1.0) `wcedev\VC\BIN` | - | - | - | **5.02.7188** (1997-07-08) | 4.00 |
| `wincetoolkits` (CE toolkits for VC5/VB5/VJ1.1) `VCCE\VC\BIN` | - | - | - | 5.011.7351 (= known CE 2.0) | 5.00.1720.1 |
| `ms-wince30-studio-beta1/2` `WCE\wce200\BIN`, `COMMON\VCCE\BIN` | RTM / VC6 12.00.8168 | RTM / VC6 | RTM 11.00 / VC6 | 5.011.7351 / VC6 6.00.8168 | 5.00.1720.1 |
| `vc-tech-pre` (Dec-1997 BETA VC++ Technology Preview, Japanese) `VSSP2\{ENU,DEU,JPN}\VC\BIN` | 7113 | 7149 | 7153 | 5.02.7132 | (DEU c1 599824 B / c2 636688 B / link 399872 B are localised variants of the same builds) |
| `vc-5.0-ent-japanese-beta` (VS97ENT3.iso) | RTM | RTM | RTM | 5.00.7022 | 4.00 |
| `101890` (MS Select Feb 1998, VS97 SP3 EN/FR/JA/ES; raw .mdf, 2448-byte sectors converted to ISO) | 7113 | 7303 | 7303 | 5.10.7303 | 5.00.1668.1 |
| `cvf-61-alpha-pro` DVF-X86-50B/C/D.exe (DIGITAL Visual Fortran 5.0 updates) | EZPatch binary patches of DF\Bin, no linker | | | | |
| `DEC_VisualFortran-6` (DVF 6.01) `X86\VC\BIN` | VC6 | | | 6.00.8168 | 5.00.1720.1 |

Measured effect of the new back end (`build.py object Release --tc msvc5_cc_nt5_<n> --link-tc msvc5_sp3`, then `pecompare.py ... | grep functions`):
- **c1xx/c2 11.00.7156 (NT5 beta; builds 1592 and 1691 give byte-identical Object.lto)**: located **94.42 %**, strict FUNCTION_MATCH **85.79 %**
  (EXACT 17 968 B, UNMATCHED 40 720 B) vs SP3 95.56 % / 87.46 % and SP2 (7153) 94.06 %. 7156 behaves like SP2 (worse than SP3); it is not the missing back end.
- link 5.00.7168 from NT5 1592/1691 (`--link-tc msvc5_link_nt5_<n>`, CShell Release): PE linker version 5.10, **no Rich header** (same as the PSDK 7168 link). Not useful.
Env scripts: `scripts/env/msvc5_cc_nt5_{1592,1691}.cmd`, `scripts/env/msvc5_link_nt5_{1592,1691}.cmd`; trees `C:\tools\msvc5_cc_nt5_*`, `C:\tools\msvc5_link_nt5_*`.
Link-build list is now: 7022, 7132, 7168 (PSDK 8/97; NT5 beta rebuilds 7/97 and 10/97 carry the same number), 7188 (VC for CE 1.0, 7/97), 7255 (CE 2.0 beta1), **7287 (target)**, 7303 (SP3), 7351 (CE 2.0).
Build numbers are not date-monotonic across branches (7188 is dated 1997-07-08, 7168 1997-08-24), so the "7287 = late Oct 1997" estimate in `online_projects_survey.md` B.4 is weak.

Checked, no new VC5 back end/linker (only the known RTM/SP2/SP3/PSDK/CE builds, or VC6): ~640 items incl. MSDN Oct/Nov/Dec-1997, Jan/Jun/Jul/Oct-1998 and 1999 development-platform discs, NT5 builds 1515-2195
(only 1592 and 1691 carry `MSTOOLS`), Win98/NT5-beta2 DDKs, DirectX 5.0/5.2a/5.1 beta/6.0/6.1 SDKs, Beta Evaluation Program vols 4-43 (scan partly incomplete), VS6 beta/RC/Enterprise discs, Fortran PowerStation 4.0, DVF 6.01, CVF 6.5.
Not covered: DVF 5.0 original media (not on archive.org), `.7z/.rar` items (NT 4.0 DDK 1/1997, Win95 DDK 7/98, CE 2.0 technical information beta CD `Disc01.rar`), raw `.BIN` Intel CDs of Nov 1998, some BEP volumes with very large listings.
Remaining leads for 7287: BEP multi-ISO items not fully listed; `7z`/`rar` MSDN items; NT 4.0 SP4-era DDK/SDK; a VS97 SP3 beta is not on archive.org. Intel's ICL 2.4 does not ship link.exe (its `xilink.exe` is only a driver for Microsoft's link.exe).

### B. The renderers (d3d.ren / soft.ren) were compiled with the Intel C/C++ Compiler - tool obtained
Evidence (`.text` byte counts, `assets/b2.1`): `lea esi,[esi+0]` padding (8D B4 26 00 00 00 00) d3d.ren 123 / soft.ren 125 / Client.exe 0 / Server.dll 0;
prologue `push edi,esi,ebp,ebx` (57 56 55 53) 50 / 48 / 1 / 0; epilogue `pop ebx,ebp,esi,edi` 106 / 70 / 9 / 0; `add esp,-12/-16/-24` (83 C4 F4/F0/E8) 235 / 62 / 52 in d3d.ren.
All of these are what Intel C/C++ Compiler 2.4 emits (test below); none is MSVC code generation.
- Item: archive.org `Intel_Developers_Insight_CD-ROM_Tools_and_Motherboards_August_1998` (also `intel-developer-insight-august-1998-1` disc 3, `intel-developers-insight-05-99` `support/perfor~1/c/icc98012.exe`),
  file `DESIGN/PERFTOOL/ICL24/EXES/ICC98012.EXE` (5 520 406 B, sha256 510e2f2584c78371..., original Intel CD rip) = **Intel C/C++ Compiler 2.4 P98012** (plug-in for Visual C++ 4.x/5.0; binaries dated 1998-01-13;
  `icl.exe`, `mcpcom.exe` 4 218 368 B, `xilink.exe` (driver for Microsoft link.exe, "2.4 Beta B97101"), `xicl.exe`, `profmerge`, `proforder`, `libirc*.lib`, `libm*.lib`, `mmintrin.h`, docs). No trial limit.
  Packaging: InstallShield-3 single-exe. Unpacked **statically** (the installer was NOT executed): overlay records at 0xCC00; 2.8 MB IS3 `Z` archive (sig 8C655D13); members are consecutive PKWARE-DCL streams from 0xFF; plain directory at the end.
  Script + DCL decoder: `C:\tools\intel_cc_2.4_icc98012\tools\{unpack_icc98012.py,blast.py}`. Tree `C:\tools\intel_cc_2.4_icc98012\{bin,include,lib,doc,samples}`; env script `scripts/env/intel_cc_2.4.cmd`
  (Intel bin first, falls back to `msvc5_sp3` for headers/libs/link.exe/rc; use Intel option `-Qvc5` for VC5 header compatibility, `_MSC_VER=1100`).
- Also fetched: `intel-developers-insight-05-99` / `Intel_Technologies_Developers_Insight_CD-ROM_May_1999` `design/perftool/icl/compeval.exe` = **Intel C/C++ Compiler 4.0 update 99100 TRIAL** (14-day, registry + date-window trial code,
  "current time is not within the trial period"). Statically extracted (i5comp) to `C:\tools\intel_cc_4.0_trial99100`; **not run** (registry writes; expired). Contains `mcpcom.exe` (1999-04-10), `icl.exe`, `xilink*.exe`.
- Test (`C:\tools\intel_test\t2.c`, `icl /nologo /G5 /O2 /c`; ICL 2.4 P98012 runs on Win11): a `__stdcall` call through a COM vtable compiles to
  `add esp,0F4h ; mov edx,1Bh ; mov ecx,1 ; mov [esp+4],edx ; mov [esp+8],ecx ; mov edx,[eax] ; mov [esp],eax ; mov edx,[edx+58h] ; call edx` (i.e. `add esp,-12`, arguments stored with `mov [esp+N],reg`, no pushes) -
  the same shape as the d3d.ren sequences `83 C4 F4 ... C7 44 24 08 .. C7 44 24 04 .. 89 04 24 FF 52 58`. A cdecl call (`t1.c`) shows the preallocated frame `sub esp,2Ch ... mov [esp+N]`, prologue `push edi/esi/ebp/ebx`,
  epilogue `add esp / pop ebx,ebp,esi,edi / ret` and padding `lea esi,[esi+0]` (8D B4 26 00 00 00 00). The object has a `.comment` section and no `@comp.id` (-> "Unmarked" objects in the Rich header, as observed).
- Open: ICL versions 2.4 (P97xxx..P98012, Jan 1998), 3.0 (late 1998), 4.0 (Apr 1999 trial) exist; d3d.ren of b1.0 (Nov 1998) probably used 2.4 or 3.0 - compare real instruction idioms against 2.4 output before adopting a version.

## DirectX 7 SDK headers and the B2.0/2.1 renderer compiler (2026-10-06, renderer seed pass)
Purpose: compile the AVP2-Reconstructed d3d.ren (LT2.2 Talon, DirectDraw7/Direct3D7) as a seed for Blood II's renderers
(`scripts/seedsweep.py --seed avp2_d3dren`, docs/seed_pass/renderer_avp2.md). Blood II's own renderers use DX6 interfaces
(IDirectDraw4 / IDirectDrawSurface4 / IDirect3D3 / IDirect3DDevice3 / IDirect3DTexture2: the IIDs referenced from their code)
and are rebuilt with `C:\tools\dx61sdk`.
- **DirectX 7.0 SDK headers** -> `C:\tools\dx7sdk\include` (38 files = the CD's `DXF\include` directory, headers only; no libs).
  Source: archive.org item `ms-dx70-sdk`, file `Dx7.iso` (379,971,584 B, IA sha1 31041c5880f9b40c1b086a776e6610a5892007d9 --
  the same sha1 as `cdrom-directx-7-sdk/Dx7.iso`, an independent upload of the official CD), fetched member by member through
  archive.org's ISO view: `https://archive.org/download/ms-dx70-sdk/Dx7.iso/DXF%2Finclude%2F<file>`. Header dates 1999-09-08.
  Per-file sha256: `C:\tools\dx7sdk\SHA256SUMS` (sha256 of that list aa9a1ab6d4fa7e222b87e4eeac8fd444e1da912e63a08d132990778fd3428cd6);
  ddraw.h 48f1cb4499591694..., d3d.h 97cec9643e6e574c..., d3dtypes.h d5985c15c245110a..., d3dcaps.h ce8d3097538b03ab...,
  d3dvec.inl f041f307b41aa6ca.... Used with ICL 2.4 and VC5 SP3 (`B2_DXSDK=dx7sdk`); all 52 AVP2 d3dren units compile.
- **[EVIDENCE] B2.0/2.1 renderers were not compiled by ICL 2.4 P98012.** Indirect calls through a register+displacement operand
  (`call dword ptr [reg+N]`): ICL 2.4 output (46 AVP2 d3dren units, 1,225 indirect calls) 0; renderers built up to 1998-12:
  B1.0 d3d.ren 0 / soft.ren 1, SDK 24.2a d3d.ren 0 / soft.ren 1; renderers built 1999-02: B2.0 = B2.1 d3d.ren **546** (vs 87
  `call reg`), B2.1 soft.ren 54; later LT1 licensees (TNN Hunter 2, Ozymandias, 1999-09/10) 631 / 545. The same source compiled by
  ICL 2.4 reproduces the SDK 24.2a renderers byte for byte (surface + common_stuff units, `scripts/build_renderer.py`), while
  the B2.1 copies differ by (1) memory-operand indirect calls, (2) both operands of `a && b` loaded before the first branch,
  (3) `lea r,[esp+N]` instead of `mov r,N; add r,esp`, (4) `(x-1)|(y-1)` for `x==1 && y==1`, (5) `add r,r` chains instead of
  `shl`. **[HYPOTHESIS]** Intel C/C++ 3.0 (late 1998). Not found: archive.org `Intel_Developers_Insight_CD-ROM_November_1998`
  (`...November 1998.BIN`, 703,640,784 B, sha1 fe6567b9a4a490c3753ea06371f212341d122683, MODE2/2352 "TECHNOLOGIES" disc; its
  `design\perftool\icl` page refers to the separate "Tools/Motherboards" disc, which is not on archive.org; image deleted
  after inspection); `..._Products_Two_and_Tools_February_1999` (ISO lists only `perftool/icl24` HTML pages, build 1999-05).
  Lead: the Nov-1998 / Feb-1999 "Tools/Motherboards" Developer Insight discs or a VTune 3.0 CD.

## Intel C/C++ 3.0 for the B2.0/2.1 renderers (2026-10-06) - tool obtained

Provenance: `C:\tools\provenance\blood2_intel_cc_3.0_p98309.provenance.json` (+ entry `intel_cc_3.0_p98309` in
`blood2_all_downloads.index.json`); downloads in `C:\tools\download\intel\`. Nothing executed except the extracted compiler.

**Obtained: Intel C/C++ Compiler Plug-in V3.0 P98309 patch** = full `bin` + `lib` of **Intel C/C++ 3.0 build 98309**
(banner `Intel C/C++ Compiler Version 3.0 98309`, `mcpcom.exe` "Intel C Compiler Version 3.0 98309", PE timestamps 1998-11-10).
- Source: archive.org `Intel_Technologies_Developers_Insight_CD-ROM_May_1999`, ISO `Intel Technologies Developers Insight CD-ROM May 1999.ISO`
  (675,715,072 B, md5 1cf1c54b62566e09c9bcfe4f46d221d6, sha1 50433de9ae2658cc71996f8ba08dfc73c38a5e7b; original Intel CD rip),
  file `support/perfor~1/c/p98309.exe` fetched over HTTP through the ISO view
  (`https://archive.org/download/Intel_Technologies_Developers_Insight_CD-ROM_May_1999/Intel%20Technologies%20Developers%20Insight%20CD-ROM%20May%201999.ISO/support%2Fperfor~1%2Fc%2Fp98309.exe`):
  2,980,456 B, md5 a8287c062ed8ff1ab896585b0573ea0d, sha256 dfb09cd09bad8820c6cf8ee7bb9f5415bc14bb703d5e76b9a17371ce1ac6456b.
  The disc's support page `p98309.htm` (Version 3.0 section): "Intel(R) C/C++ Compiler Plug-in P98309 Patch [P98309.EXE] Size: 2980456 Date: 12/18/98".
  It was missed by the earlier hunts because it sits under `support\perfor~1\c\` (not `design\perftool\icl\`).
- Packaging: Microsoft CAB self-extractor (7-Zip) -> InstallShield 5 `data1.cab` (`ISc(` 0x01000004, 18 files: icl.exe, mcpcom.exe
  4,244,480 B, xicl.exe, xilink.exe, profmerge/proforder, pickcomp, icl.msg, libirc/libircmt/libkirc/libm*.lib, Iccnotes.wri).
  Extracted **statically** with `C:\tools\intel_cc_3.0_p98309\tools\is5cab.py` (minimal IS5 reader after the unshield format;
  this IS5 variant stores no per-file hash: exact sizes, clean inflate, valid PEs). The installer was not run.
- Tree `C:\tools\intel_cc_3.0_p98309\{bin,lib,doc}` + `SHA256SUMS` (mcpcom.exe e91f52e238f84185..., icl.exe 52cf776fef327cff...).
  No include directory in the patch: the env script `scripts/env/intel_cc_3.0.cmd` takes Intel's `mmintrin.h` from the 2.4 tree
  and everything else (headers, libs, link.exe, rc.exe) from `msvc5_sp3`, as `intel_cc_2.4.cmd` does. Runs directly on Win11
  (no trial/serial/licence check; nothing forged or patched).
- Release history (Nov-1998 disc `design/perftool/icl/iclnws.htm`, 3.0 P98309 `Iccnotes.wri`, May-1999 `iccnotes4.htm`):
  2.4 P97176 / P97241 / P98012; **3.0 B98121, B98152, B98171** (VTune 3.0 CD only, "VTune Performance Enhancement
  Environment CD V3.0", US $429); **3.0 98309** (patch, VC6 IDE integration + `/Qvc6`, binaries 1998-11-10, released 12/18/98);
  4.0 P99026 (release notes 1999-02-24); 4.0 99100 (trial, Apr 1999). Build numbers are YYDDD.

**Searched, nothing usable** (2026-10-06):
- archive.org `Intel_Tools_and_Motherboards_November_1998` (the "Tools/Motherboards" disc missing in the earlier hunt; public
  2026-06-27): `Intel Tools and Motherboards November 1998.BIN` 775,395,600 B, md5 d77cf600be59597a4029c94ef8e5d243, sha1
  56326e62846cf365bd6b10847b7bfbfac788a937, sha256 367670a68ff7d8c7...; MODE2/2352, read with `scripts/rawiso.py`. Its
  `design/perftool/icl/` holds only HTML (ICL 3.0 "available as part of the VTune CD"); `vtune/exes/demo/VTDemo.exe` (VTune 3.0
  demo, IS5) has no compiler. Image deleted after inspection; the ICL/VTune-CD HTML pages are kept in
  `C:\tools\download\intel\nov1998_tools\x`.
- Other Intel discs on archive.org (listed for `perftool|icl|vtune|mcpcom`): May-1998 Technology, Aug-1998 Tools/Products/
  Technologies (`ICL24\EXES\ICC98012.EXE` only), Nov-1998 Technologies/Products, Feb-1999 Products Two and Tools (= the May-1999
  set's `products 2 and tools.iso`), May-1999 Products One; `intel-software-developer-tools-trial` (2002: ICL 6.0, VTune 6.0);
  no VTune 3.0 CD exists on archive.org (searched titles/descriptions: vtune, "Performance Enhancement Environment",
  "Intel C/C++ Compiler", Developer Insight).
- Wayback CDX of developer.intel.com/design/perftool, /vtune, download.intel.com, support.intel.com: HTML only, no compiler
  executables archived. WinWorld, Vetusware: no Intel C/C++ for Win32. BetaArchive database: Cloudflare challenge (not queried).
- **Found but out of scope:** ICL 4.0 99100 trial (`compeval.exe`, already in `C:\tools\intel_cc_4.0_trial99100`; trial
  registry/date window, its installer ships `uninstC30.exe`); ICL 4.0 on the warez compilation archive.org `twilight-cd43`
  (CD2 `Apps/IntelCom/IntelC++.exe` 5,016,112 B + replacement `icl.exe` 155,648 B = crack) - not downloaded. Other warez
  compilations list VTune 2.0 / ICL 2.4 beta / 4.5+ only.
