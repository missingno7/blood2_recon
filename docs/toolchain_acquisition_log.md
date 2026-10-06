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
