# Link layout of Blood II 2.1 and The Nightmare Levels

Measured 2026-12-22. **Only the two CRes images qualify here as
IMAGE_EXACT_EXCEPT_BUILD_METADATA under the timestamp-only rule.**
Both differ in the four bytes of the COFF clock. All six game images with
code reproduce every raw .text byte. The engine and drivers remain partial.
[Source findings](link_findings.md) gives addresses, owners and open questions.

## Whole files

O, B and A mean original, before and after. A single size or address means
all shown values agree. Counts are decimal. `equal@first` counts identical
bytes at the same offset, including padding and real timestamps, with the
first difference in hex. `=` means equal length and content. Unpaired bytes
earn no credit. File offsets include headers. Section offsets restart at zero
in each file, so a change of raw size can make the totals quite different.

| Target | File size O / B / A | Before | After | PE offset O / A | Entry RVA O / A |
|---|---|---|---|---|---|
| ima.dll | 63488 / 62976 / 62976 | 17304@3c | 42452@3c | c0 / b0 | 3330 |
| softsnd.dll | 102400 | 26225@3c | 26681@3c | c0 / c8 | 46c0 / 4620 |
| soft.ren | 258048 / 257536 / 257536 | 69221@3c | 86060@3c | d0 / c0 | 29ca0 / 29a00 |
| d3d.ren | 361472 / 361472 / 360960 | 64716@3c | 78414@3c | d0 / c0 | 42800 / 424c0 |
| Server.dll | 330752 / 330752 / 330240 | 47209@3c | 42323@3c | d0 / c0 | 2eea0 / 2f030 |
| Client.exe | 602624 / 601600 / 601600 | 43308@3c | 41240@3c | c8 / d8 | 6eae0 / 6ebf0 |
| cres_2.1 | 112640 | 112636@b0 | 112636@b0 | a8 | 0 |
| cres_nm | 112640 | 112636@b0 | 112636@b0 | a8 | 0 |
| cshell_2.1 | 820224 | 820003@3c | 820003@3c | c0 / c8 | 99180 |
| cshell_nm | 841216 | 840992@3c | 840992@3c | c0 / c8 | 9cff0 |
| object_2.1 | 938496 | 938275@3c | 938275@3c | c0 / b0 | a8470 |
| object_nm | 970240 | 970018@3c | 970018@3c | c0 / b0 | adf70 |
| blood2sv_2.1 | 308224 | 307868@b8 | 307868@b8 | b0 | fc20 |
| b2nmsrv_nm | 308224 | 307867@b8 | 307867@b8 | b0 | fcd0 |

The before run uses the incoming build_all.py and orders. Software initially
failed to link because g_BitDepth and g_SurfaceMemoryCaps had no definitions.
Its numeric baseline includes just the shared storage repair. The game path
was already using the historical host. Both columns for those eight targets
use the same fresh build since their inputs and commands did not change.
Server loses 4,886 and Client loses 2,068 equal bytes. On Server the
smaller DX6 GUID member removes a raw page of 200 hex bytes from .rdata,
moving later sections. The exact GUID content, the better decoded import
order on both and the correct Miles hints on Client justify retaining the
historical settings. Positional agreement alone cannot identify the host.

## Reproduction and limits of inference

Run `python scripts/build_all.py` with the toolchains in docs/toolchain.md
and the extracted client artwork in scripts/link/client. The default now
includes soft.ren. Named targets work individually. The game branch invokes
measure.BuildRound on the restored project trees. See `build/game/work`
for each link.rsp, archive response file, MAP and log, with game projects
under modules. For this comparison only the output roots were redirected
to .trial/before and .trial/after. The original images were read separately.
The build consumes no oracle code, layout patches, fabricated inputs or
timestamp overrides. The import lists contain export names only.

* All 14 originals have PE32 i386, LINK 5.10, GUI subsystem and OS 4.0,
  file alignment 200, section alignment 1000, stack and heap reserve
  100000 and commit 1000 (hex). Checksums, DLL characteristics and debug
  directory sizes are zero. No surviving PDB reference establishes a debug
  build. DLLs including REN and LTO have base 10000000 and characteristics
  210e. EXEs have base 400000, characteristics 10f and stripped relocations.
  Stock nonincremental release defaults suffice. There is no need to specify
  /ALIGN, /MERGE or /DEBUG. The shipping PE cannot distinguish redundant
  flags. IAT leads .rdata alongside read-only contributions, import and
  export records. CRT arrays lead .data and the virtual tail contains BSS.
  Intel .data1 and CONST remain separate. CRes contains only .rsrc and .reloc.
* Exporting originals carry Linker510 build **7287** in the export object's
  Rich record. The available genuine SP3 LINK is **7303**. Non-exporters
  including CRes cannot discriminate these builds from the stamp. At file
  offset 3c e_lfanew tracks differing Rich block lengths. The differing
  product/count pairs below and Rich encoding explain why PE headers can
  move even for identical sections. Comparing each game PE from its own
  signature through the section headers leaves only bytes 8..b, the clock.
* Used the hash-checked LINK and SP3 redistributable MSVCRT from
  `scripts/build.py` in an isolated .local directory. No link-time API
  hooks. The xp-link REPORT.md in the main repository under
  `docs/experiments/2026-10-18-crossproject/xp-link/` and its DOC_CORRECTIONS.md identify LINK's unstable host qsort ties on
  member names and ICF candidates. The host CRT is independent of the
  program CRT. For code-bearing images the working startup is static
  multithreaded VC5 SP3 LIBCMT (/MT), dllcrt0 for DLLs and wincrt0 for
  EXEs. No imported MSVCRT. Matching code and entry points constrain
  individual members more strongly than the exact release of the library.
* Relinking the final six engine/driver object sets with explicit
  `/OPT:REF,ICF` reproduced the default counts. With `/OPT:REF,NOICF`
  .text agreement fell to 1822, 2114, 11385, 37621, 7570 and 17802 bytes
  in table order. LINK rejected `ICF=2` and accepts `ICF,2`, which reproduces
  the two-pass default. Native shared addresses also prove folding. A folded
  address alone cannot establish the winning object. See [ICF](icf.md) for
  the controlled pass and COMDAT comparisons.
* `scripts/link/*.order` uses strict native code runs and identified data.
  Unplaced direct objects sort by path after the anchors. Direct objects
  precede the compiled resource, then SYSTEM and ARCHIVES in build_all.py.
  Archive packing uses manifest order except the recorded ImaMgr order.
  The appendix records observed member contributions. Unreferenced members,
  archive directory order and the full sequence of repeated searches cannot
  be recovered uniquely from a stripped PE.

### DirectX library control

Replacing only dxguid.lib gave the same section results as selecting
dx6sdk for the link. The DX6.1 member diverges after 920 hex bytes and
is c0 longer. DX6.0 reproduces all 379 consecutive GUIDs, 17b0 hex bytes
from CLSID_DirectDraw through TID_DXFILEHeader, in all four users.
Starts in .rdata (original / linked) are 130 / 130 soft, 120 / 120 D3D,
ce8 / c90 Server, 1330 / 12e8 Client. That isolates an earlier deficit
in both engine images. These are linker inputs, independent of the
compiler headers in each manifest.

### Initialized data and BSS

The linked MAP gives the BSS boundary. The original does not label it.
The last nonzero byte plus one gives a lower bound before trailing zero
initializers and alignment. The last 56 nonzero-terminated bytes match
at the corresponding ends except for softsnd, which ends with addresses.
The game images have matching .data extents and terminal bytes.

| Image | End of nonzero data O / A | Linked BSS start | First linked storage |
|---|---|---|---|
| ima | 1058a / 1058a | 10590 | g_pMusicMgr |
| softsnd | 18e8f / 18e7e | 18e80 | g_SoundBufferBank |
| soft | 3b3d2 / 3b3b2 | 3b3c0 | g_pClipVerts |
| d3d | 522c2 / 522e2 | 522f0 | g_DrawIndexedIndices |
| Server | 4e91f / 4e79f | 4e7a0 | g_ClipPolyTicks |
| Client | 8ed8c / 8ebdc | 8ebe0 | g_pCUtilCurrentModelInstance |

## Imports, construction and relocation

| Target | Descriptor order and sizes | IAT stock / VC5 / total | Jumps | XCU | Fixups |
|---|---|---|---|---|---|
| ima.dll | IMUSIC25/3 MSYNTH25/1 KERNEL32/58 | 6 / 62 / 62 | 3 | 2 = | 1263, 10e6 / 1126 |
| softsnd.dll | KERNEL32/68 WINMM/1 USER32/2 DSOUND/1 | 2 / 6 / 72 | 4 | 6, 10180 / f370 | 1851, 2427 / 24a7 |
| soft.ren | DDRAW/2 KERNEL32/63 USER32/7 | 50 / 69 / 72 | 5 | 8, f180 / 7490 | 5724 / 5729, 7491 / 74a1 |
| d3d.ren | DDRAW/2 WINMM/1 KERNEL32/58 USER32/7 | 15 / 68 / 68 | 4 | 8, 5200 / c220 | 7574 / 7581, 50fc / 50ec |
| Server.dll | WINMM/1 DPLAYX/3 KERNEL32/85 USER32/3 ole32/2 WSOCK32/19 | 34 / 89 / 113 | 6 | 30, 5b6f / 5b78 | 6309, 5945 / 594e |
| Client.exe | mss32/59 WINMM/1 DPLAYX/3 DINPUT/1 KERNEL32/99 USER32/24 GDI32/13 ole32/2 WSOCK32/19 | 39 / 79 / 221 | 8 | 36, b020 / afe0 | - |
| cres_2.1 | - | 0 = | 0 | - | - |
| cres_nm | - | 0 = | 0 | - | - |
| cshell_2.1 | KERNEL32/92 USER32/36 | 128 = | 3 | 7 = | 11119 = |
| cshell_nm | KERNEL32/92 USER32/36 | 128 = | 3 | 7 = | 11431 = |
| object_2.1 | USER32/1 KERNEL32/58 | 59 = | 2 | 504 = | 32007 = |
| object_nm | USER32/1 KERNEL32/58 | 59 = | 2 | 525 = | 33119 = |
| blood2sv_2.1 | WINMM/1 KERNEL32/120 USER32/152 GDI32/39 comdlg32/2 WINSPOOL.DRV.3 ADVAPI32/5 SHELL32/2 COMCTL32/2 oledlg/1 ole32/15 OLEAUT32/8 WSOCK32/21 WININET/4 | 375 = | 33 | 33 = | - |
| b2nmsrv_nm | WINMM/1 KERNEL32/120 USER32/152 GDI32/39 comdlg32/2 WINSPOOL.DRV.3 ADVAPI32/5 SHELL32/2 COMCTL32/2 oledlg/1 ole32/15 OLEAUT32/8 WSOCK32/21 WININET/4 | 375 = | 33 | 33 = | - |

Descriptor order, import names, ordinal sets and hints by name match in
every final link. Sizes follow the slash. IAT counts are matching decoded
slots with modern host and VC5 host on **the same final inputs**, then total.
For game targets `=` records full agreement on the historical host alone.
Jumps count all FF 25 operands resolving to known slots, including tail
jumps. Their decoded target sequence agrees throughout. This does not imply
identical operand bytes. XCU compares nonzero targets in the linked MAP's
.CRT$XCU range applied to both .data sections (Intel entries spaced 10 hex).
Fixups compare non-ABS relocation RVAs in directory order. Both columns give
counts followed by the first unequal target or location. Raw .reloc offsets
also reflect block headers, page boundaries and padding.

## Reconstruction by target

### ima.dll

The debug paths distinguish the driver from the manager project. The run
from ima.obj at 1000 ends before MusicEngineSimpleInitNT 1d50. ImaMgr.lib
supplies manager, IIDs, sink 29b0 and Section 2b40. The split is inferred
from CSection vtable b108, GUIDs b110..b30f, sink vtable b310, method runs
and 189 unmarked inputs. New filenames are descriptive. The split retains
all 93 strict matches including the 20 sink identities and the renumbered
EH funclet. The fresh automatic-PCH profile also verifies all 93. SoftSnd and
the two renderers retain 182, 296 and 394 strict matches respectively. Verification of individual functions does
not certify final COMDAT selection.

IMUSIC25, MSYNTH25, kernel32 and uuid precede ImaMgr and LIBCMT. Two
passes of LIB /DEF use an x86 name index then the complete public names
so hints include unused exports. VC5 SP2 produces compatible unmarked
imports. Its exact build is provisional. No resource. Automatic PCH on
ima and the sink reproduces the XCU pair 1000/1040, and LIBCMT onexit
2cb0, delete 2da0, new 2db0, trnsctrl 2dc0. The legacy stricmp reference
resolves through the old name to 9a90. Startup agrees at 3330.

The first .text operand at 1011 points to g_ImaMgr 105a0 vs 105b0.
The BSS start 10590 agrees. Inline constructor placement advances from
1a50 to 10e0, shifting Setup and the first diverging fixup by 40 hex.
The .rdata IAT starts c1c8 vs bff8. Only three of 32 IIDs have verified
roles. The 1d0 deficit moves the sink vtable to b140 and CRT pointer at
.data+264 from b634 to b464. Folded callbacks, playlist helpers and CRT
locale initialization still differ.

### softsnd.dll

softsound, sound, soundbuffer and voicemgr precede kernel32, winmm,
user32, dsound, dxguid, uuid and the archive sequence LIBCMT, StdLith,
dsndmgr, lith. SoftSnd.dll is the recorded export name. No resource.
The native runs are vsprintf 3b30, chkstk 3ba0, onexit 3bd0, struct_bank
ea10, DSNDMGR eb40, DSMStrmThread 10180, DSMStrm 104b0, dsnderr 108f0,
baselist 122d0 and dprintf 12360. The order of the last archives fits
the last two constructors. Here vsprintf and chkstk arrive at 106e0 and
12960. onexit wins 3b30, startup is a0 early and the archive boundaries
move to dc00, dd30 and fe20. The missing early request remains unresolved.

The first operand references g_DSoundMgr 18f18 vs 18f08 with the same
shift across all three preceding banks. .rdata+8 is an import name RVA
1433a vs 1435a. .data+14 is DSMStrmThread's initializer. The first
relocation divergence follows the alternative si_CheckAmbient/si_Check3D
fold ahead of si_UpdateAmbient. Only six of eight vtables are fully verified.

### soft.ren and d3d.ren

56 and 61 direct objects respectively. DDRAW, optional winmm (D3D),
kernel32, user32, dxguid and uuid precede StdLith, Intel LIBMMT and
LIBCMT. Native soft struct_bank 284c0, floor 28630, fpinit 28830 become
28560, 286d0, 288b0. D3D struct_bank 41080, sqrt 411b0, floor 41260,
sin 41300 and chkstk 41450 agree. The DEF names Soft.ren and
d3drender.DLL and the different export ordinals follow the originals.
One RC per renderer follows direct objects.

Both images place IsNullRenderOn after FreeDeviceList and GetSurfaceFormat
after Term. The strict rows plus the "nullrender" references at 3f39 and
15a29 justify restoring the common definitions in that order. Shared
drawobjects now owns g_ObjectHandlers. D3D's table lands at 4e9a0.
The first soft operand addresses g_CV_LightModels 37158 vs 37148.
D3D addresses g_LodNum 52410 vs 524a0. D3D .rdata now differs only at
the export timestamp +2b64 and three export RVAs +2b88..+2b93, all b0
early. Soft exports land exactly. In soft .rdata the only changes are
the rotation of QueryPerformanceCounter, GetModuleHandleA and GetProcAddress
in both IAT and INT, the CRT unwind pointers at +18e8..+18f8 and
+1a04..+1a74 into displaced ehvecdtr and frame code, and the export
clock at +2c54. The first .data pointers are folded Intel constructors. .data1 differs at the
camera float group in soft and the shadow geometry zero in D3D. CONST
matches. The smaller virtual .data extents move .rsrc by 5000 and 1000.
Only byte +49 of each resource changes, in its data RVA. The first soft
relocation change coincides with the extra folded initializer at 7490.
D3D lacks the folded
TLVertex array helper at 50e0 before r_ProjectWithBias2. It wins at
26c00 in d3d_model_debug_bounds instead. Split runs, literal
ownership and storage remain open.

### Server.dll and Client.exe

Server has 65 direct objects, including Leech after NetMgr at 1a2c8.
winmm, dplayx, kernel32, user32, ole32, wsock32, dxguid, uuid precede
StdLith, LIBCMT, rezmgr. The last three start at 2bc70, 2c2b4 and
3d3b0 in the original. Our visible runs start 2bc80, 2c2a0 and 3d550.
The first animtracker call reaches memset 2c3d0 vs 2c2a0. The original
leads with sqrt then fpinit, our CRT with memset then memcpy.
.rdata+10 is 45dbe vs 45d72 in the IAT. The nine-byte ErrorStatus fold
in de_file explains the first shifted fixup and de_mainworld initializer.
The export name server.DLL and server.rc bytes agree.

Client has 100 direct objects. Insert mss32 first, dinput after dplayx
and gdi32 after user32 in the same system list. The order here is
StdLith, rezmgr, LIBCMT. Native struct_bank 686c0 and fpinit 6c2c0
become 68690 and 6c250. VC6 RTM LIB recreates the three 8168 descriptor
objects and the Miles hints. One short-import count remains unexplained.
The first .text difference is the address of g_CV_ModelTransitionMS.
Array helpers originally precede bindmgr. The first .data entry shifted
by 40 hex is clientde_impl_sys's initializer. The IAT starts 839be vs
83976. Both engine links place g_ReturnErrString much too late. For
Client, client.rc then client_cursors.rc form one resource input. The
root version and group cursor 30977 fields differ. 27 of 28 payloads
agree. Both data regions start at +640. Native payloads are packed on
four-byte boundaries in numeric type order 1, 2, 3, 5, 6, 12, 14, 16,
255, 12345 through +6670. Linked order is 2, 5, 3, 14, 16, 255, 12345,
6, 1, 12 on eight-byte boundaries through +66b2. The 4.0 resource root
and page-rounded virtual size are consistent with a later resource tool.
The tool is unidentified. No resource rewrite was attempted.

In both engine builds lasm.cpp now contributes Shogo's writable nine-byte
opChars to .data. The original operator table precedes it. Here opChars
comes first. All 43 Server and 42 Client claims for this unit reverified
at the original addresses and sizes.

### Game projects, both editions

* **CRes** uses ClientRes.res alone, /DLL /NOENTRY /NODEFAULTLIB.
  Both .rsrc and the minimal .reloc match. No entry, imports or CRT.
* **CShell** takes 93 project objects from BloodSplatFX to TeamMgr,
  ClientShellDLL.res, LTGUIMgr starting CoolFont and BareList before
  LIBCMT. /NODEFAULTLIB:StdLith.lib is present. **Object** takes 134
  objects from AI_Mgr to WreckingBall, BareList then LIBCMT and no RC.
  Both projects have the DSP system list kernel32 user32 gdi32 winspool
  comdlg32 advapi32 shell32 ole32 oleaut32 uuid odbc32 odbccp32.
  All section bytes agree except four at export-directory +4, respectively
  .rdata+3324/3364 and +6f74/7544. This verifies the effective order of
  code, pools, initializers, folded bodies and fixups. Rich 7287 vs 7303
  and header placement preclude a timestamp-only file claim.
* **Blood2Sv and B2NMSrv** use nine objects from CoolServ to Utils,
  CoolServ.res and explicit winmm. NAFXCW, LIBCMT, GameSpyMgr and
  ctl3d32s code appears in successive searches. .text, imports and .rsrc
  agree. After the clock the first difference at 35908 is the locator
  before COleControlSite's vtable, VA 439848 vs 439920. Remaining clusters
  in .rdata and .data involve the site, IOleInPlaceSite, COleMessageFilter
  and IMessageFilter RTTI from occsite and olemsgf. SP2 and RTM NAFXCW
  trials lost .text agreement from +1. Retain SP3. The cause of the
  different ordering within MFC remains unknown.

## Raw sections

| Target | Section | RVA O / A | Virtual O / A | Raw bytes O / B / A | Before | After |
|---|---|---|---|---|---|---|
| ima.dll | .text | 1000 | 9215 | 37888 | 3828@6 | 28935@11 |
| ima.dll | .rdata | b000 | 1688 / 14b8 | 6144 / 5632 / 5632 | 596@0 | 568@0 |
| ima.dll | .data | d000 | 4df8 | 13824 | 11007@8 | 13381@264 |
| ima.dll | .reloc | 12000 | 100c | 4608 | 2420@a | 3819@28 |
| softsnd.dll | .text | 1000 | 11a95 / 11a85 | 72704 | 10408@11 | 9709@11 |
| softsnd.dll | .rdata | 13000 | 188c / 187c | 6656 | 2026@8 | 1646@8 |
| softsnd.dll | .data | 15000 | 5938 | 16384 | 10574@14 | 11875@14 |
| softsnd.dll | .reloc | 1b000 | 15fe / 15f2 | 5632 | 2381@190 | 2615@10e |
| soft.ren | .text | 1000 | 32006 / 320a2 | 205312 | 43416@16 | 49610@16 |
| soft.ren | .rdata | 34000 | 2ccd | 11776 | 3663@0 | 11732@c |
| soft.ren | .data | 37000 | 2b6c0 / 26ae0 | 17408 | 12258@10 | 12472@10 |
| soft.ren | .data1 | 63000 / 5e000 | 1720 / 1640 | 6144 | 1893@1a | 3237@1a |
| soft.ren | CONST | 65000 / 60000 | 16 | 512 | 512= | 512= |
| soft.ren | .rsrc | 66000 / 61000 | b8 | 512 | 511@49 | 511@49 |
| soft.ren | .reloc | 67000 / 62000 | 3af2 / 38a0 | 15360 / 14848 / 14848 | 6242@168 | 7260@50c |
| d3d.ren | .text | 1000 | 49ba0 | 302080 | 42921@f | 43679@f |
| d3d.ren | .rdata | 4b000 | 2be2 | 11264 / 11776 / 11264 | 3461@0 | 11256@2b64 |
| d3d.ren | .data | 4e000 | 8720 / 7a80 | 17408 | 12641@10 | 12592@10 |
| d3d.ren | .data1 | 57000 / 56000 | 24a0 / 2460 | 9728 | 2300@56 | 2906@56 |
| d3d.ren | CONST | 5a000 / 59000 | 3c | 512 | 512= | 512= |
| d3d.ren | .rsrc | 5b000 / 5a000 | b8 | 512 | 511@49 | 511@49 |
| d3d.ren | .reloc | 5c000 / 5b000 | 48d6 / 4728 | 18944 / 18432 / 18432 | 4882@228 | 6228@228 |
| Server.dll | .text | 1000 | 40b02 / 40b12 | 265216 | 24788@b | 24696@b |
| Server.dll | .rdata | 42000 | 41f1 / 4191 | 16896 / 17408 / 16896 | 2251@0 | 2497@10 |
| Server.dll | .data | 47000 | 9ef8 / 9d78 | 31232 / 30720 / 30720 | 12161@20 | 11891@20 |
| Server.dll | .rsrc | 51000 | 3a0 | 1024 | 1024= | 1024= |
| Server.dll | .reloc | 52000 | 3ad8 / 3a44 | 15360 | 5711@414 | 6139@598 |
| Client.exe | .text | 1000 | 7d252 / 7d1f2 | 513024 / 512512 / 512512 | 22788@201 | 20988@201 |
| Client.exe | .rdata | 7f000 | 5378 / 5330 | 21504 | 4072@0 | 4026@0 |
| Client.exe | .data | 85000 | e494 / e2fc | 40448 / 39936 / 39936 | 13265@4 | 13325@4 |
| Client.exe | .rsrc | 94000 | 7000 / 66b8 | 26624 | 6051@8 | 6051@8 |
| cres_2.1 | .rsrc | 1000 | 1b400 | 111616 | 111616= | 111616= |
| cres_2.1 | .reloc | 1d000 | c | 512 | 512= | 512= |
| cres_nm | .rsrc | 1000 | 1b400 | 111616 | 111616= | 111616= |
| cres_nm | .reloc | 1d000 | c | 512 | 512= | 512= |
| cshell_2.1 | .text | 1000 | a7c22 | 687616 | 687616= | 687616= |
| cshell_2.1 | .rdata | a9000 | 33b1 | 13312 | 13308@3324 | 13308@3324 |
| cshell_2.1 | .data | ad000 | 29024 | 91136 | 91136= | 91136= |
| cshell_2.1 | .rsrc | d7000 | 338 | 1024 | 1024= | 1024= |
| cshell_2.1 | .reloc | d8000 | 64a6 | 26112 | 26112= | 26112= |
| cshell_nm | .text | 1000 | aba92 | 703488 | 703488= | 703488= |
| cshell_nm | .rdata | ad000 | 33f1 | 13312 | 13308@3364 | 13308@3364 |
| cshell_nm | .data | b1000 | 2a124 | 95744 | 95744= | 95744= |
| cshell_nm | .rsrc | dc000 | 338 | 1024 | 1024= | 1024= |
| cshell_nm | .reloc | dd000 | 6748 | 26624 | 26624= | 26624= |
| object_2.1 | .text | 1000 | b2380 | 730112 | 730112= | 730112= |
| object_2.1 | .rdata | b4000 | 701a | 29184 | 29180@6f74 | 29180@6f74 |
| object_2.1 | .data | bc000 | 372e4 | 109056 | 109056= | 109056= |
| object_2.1 | .reloc | f4000 | 10d62 | 69120 | 69120= | 69120= |
| object_nm | .text | 1000 | b7e80 | 753664 | 753664= | 753664= |
| object_nm | .rdata | b9000 | 75ea | 30208 | 30204@7544 | 30204@7544 |
| object_nm | .data | c1000 | 39a24 | 113664 | 113664= | 113664= |
| object_nm | .reloc | fb000 | 1163c | 71680 | 71680= | 71680= |
| blood2sv_2.1 | .text | 1000 | 31209 | 201728 | 201728= | 201728= |
| blood2sv_2.1 | .rdata | 33000 | b3d2 | 46080 | 45919@2908 | 45919@2908 |
| blood2sv_2.1 | .data | 3f000 | b648 | 20992 | 20801@12cb | 20801@12cb |
| blood2sv_2.1 | .rsrc | 4b000 | 9470 | 38400 | 38400= | 38400= |
| b2nmsrv_nm | .text | 1000 | 312d9 | 201728 | 201728= | 201728= |
| b2nmsrv_nm | .rdata | 33000 | b3da | 46080 | 45918@2908 | 45918@2908 |
| b2nmsrv_nm | .data | 3f000 | b6a8 | 20992 | 20801@131b | 20801@131b |
| b2nmsrv_nm | .rsrc | 4b000 | 9470 | 38400 | 38400= | 38400= |

## Input evidence

Rich pairs are packed hexadecimal product/build times decimal count in
decoded order. Zero means unmarked. 60684 is CVTRES 1668. 21c77 and
21c87 are the two export-object builds. A census cannot name the missing
objects. The counts, especially D3D's 20 excess unmarked inputs, limit
claims of recovered project boundaries.

| Target | Original | Linked |
|---|---|---|
| ima.dll | `0*189 21c77*1` | `0*189 21c87*1` |
| softsnd.dll | `131f62*3 0*258 21c77*1` | `131f62*3 0*255 21c87*1` |
| soft.ren | `131f62*5 0*276 60684*1 21c77*1` | `131f62*5 0*279 60684*1 21c87*1` |
| d3d.ren | `131f62*5 0*261 60684*1 21c77*1` | `131f62*5 0*281 60684*1 21c87*1` |
| Server.dll | `131f62*5 0*426 60684*1 21c77*1` | `131f62*5 0*417 60684*1 21c87*1` |
| Client.exe | `131f62*5 10000*60 41fe8*3 0*507 60684*1` | `131f62*5 10000*59 41fe8*3 0*491 60684*1` |
| cres_2.1 | `60684*1` | `60684*1` |
| cres_nm | `60684*1` | `60684*1` |
| cshell_2.1 | `0*456 60684*1 21c77*1` | `0*456 60684*1 21c87*1` |
| cshell_nm | `0*456 60684*1 21c77*1` | `0*456 60684*1 21c87*1` |
| object_2.1 | `0*369 21c77*1` | `0*369 21c87*1` |
| object_nm | `0*370 21c77*1` | `0*370 21c87*1` |
| blood2sv_2.1 | `0*889 60684*1` | `0*889 60684*1` |
| b2nmsrv_nm | `0*889 60684*1` | `0*889 60684*1` |

<details>
<summary>Direct object order and first visible archive code by member</summary>

The direct lines transcribe response files. Archive lines give first
appearance by .text address in the linked MAP, including visible static
symbols. Repeated archive labels show later contributions. Extensions
.obj and .omu are omitted. Data-only members such as ImaGuids, import
descriptors, invisible members and discarded copies cannot be enumerated
this way. The executable orders below are measured candidates. Original
anchors are in the order files, the strict ledger and the findings above.

**ima.dll**

```text
direct  ima
ImaMgr  ImaMgr ImaNotifySink Section
libcmt  onexit delete new trnsctrl exsup dllcrt0 sprintf crt0dat realloc msize malloc free frame
    lowhelpr tidtable hooks ioinit stdenvp stdargv mbctype aw_env heapinit dllmain crt0msg _flsbuf
    output mlock handler sbheap unhandld validate exsup3 memmove calloc abort aw_map aw_str crtmbox
    strncpy lseek write _getbuf isatty _file wctomb ulldiv ullrem winsig dosmap osfinfo closeall fflush
    crt0fp fclose commit inittime initnum initmon initctyp initcoll strcspn strncmp strpbrk close
    _freebuf inithelp stricmp strnicmp isctype aw_loc tolower llmul strchr
```

**softsnd.dll**

```text
direct  softsound sound soundbuffer voicemgr
libcmt  onexit malloc free fpinit ftol delete new acos ehvecdtr ehvecctr trnsctrl exsup dllcrt0 crt0dat
    realloc msize handler heapinit mlock sbheap fp8 testfdiv cvt 87disp genexcep common exsup3 hooks
    frame lowhelpr tidtable ioinit stdenvp stdargv mbctype aw_env dllmain crt0msg _file ieee87 isctype
    tolower intrncvt _fptostr cfout memmove crt0fp 87except abort unhandld validate calloc aw_map aw_str
    crtmbox strncpy closeall fflush winsig setlocal mantold strgtold x10fout fpexcept fpctrl fclose
    commit write dosmap inittime initnum initmon initctyp strcspn strncmp strpbrk tenpow util close
    _freebuf osfinfo lseek inithelp stricmp strnicmp atox aw_loc ulldiv ullrem llmul getenv mbsnbico
    wtombenv aw_cmp setenv mbschr strdup strchr
StdLith  struct_bank
dsndmgr  DSNDMGR DSMStrmThread DSMStrm dsnderr
lith  baselist dprintf
libcmt  log pow purevirt sprintf strstr vsprintf strupr 87tran powhlp _flsbuf output adj_fdiv frnd
    ieeemisc _getbuf isatty wctomb chkstk
```

**soft.ren**

```text
direct  3d_ops common_draw common_init common_stuff d3d_renderer_tables counter d3d_surface soft_nodes
    soft_light soft_sky d3d_device_enumeration soft_gradients soft_gradients_affine
    soft_gradients_perspective intersect_line d3d_model_quat d3d_model_pose transform_q
    soft_edges soft_edges_perspective soft_edges_perspective_init soft_polyraster soft_triangles
    d3d_model_core soft_scanline soft_stubs soft_addpoly soft_polygon_state soft_render_table soft_device
    soft_rasterize_poly soft_spans soft_trw soft_pass soft_model soft_model_tris
    drawobjects d3d_particles setupmodel transform_s d3d_polygrid_queues d3d_sky_objects drawsprite
    soft_objectqueues soft_world_poly soft_draw world_visibility soft_texture soft_trwc
    soft_stipple renderer_visit_pvs lt1_port_abi soft_state
StdLith  struct_bank
libmmt  floor f_sin f_cos modf
libcmt  fpinit malloc strncpy free atox vsprintf sprintf toupper llmul lldiv fopen fwrite fclose exsup
    chkstk trnsctrl delete ehvecdtr onexit new dllcrt0 fp8 testfdiv cvt handler heapinit mlock sbheap
    isctype _flsbuf output setlocal aw_map _open stream write fflush close _freebuf frame lowhelpr
    tidtable hooks exsup3 crt0dat realloc msize ioinit stdenvp stdargv mbctype aw_env dllmain crt0msg
    ieee87 tolower intrncvt _fptostr cfout memmove crt0fp _file aw_str lseek _getbuf isatty wctomb
    ulldiv ullrem inittime initnum initmon initctyp strcspn strncmp strpbrk open dosmap osfinfo commit
    unhandld validate calloc abort crtmbox winsig mantold strgtold x10fout closeall inithelp stricmp
    strnicmp chsize read tenpow aw_loc setmode strchr
```

**d3d.ren**

```text
direct  drawmodel drawpanningskypoly d3d_quat_convert transform d3d_particle_driver intersect_line lm_dualpass
    d3d_model_core 3d_ops common_draw common_init common_stuff counter d3d_draw d3d_sky_objects d3d_init
    d3d_optimizedsurface d3d_surface d3d_texture d3d_texture_format_storage drawgouraudpoly
    d3d_world_light_add d3d_line_systems d3d_model_backend d3d_drawqueues drawobjects d3d_particles
    d3d_polygrid_queues d3d_sky drawsprite d3d_worldmodel_queues d3d_device_enumeration d3d_dynamic_lightmap
    d3d_lightmap_pages d3d_worldpoly_singlepass d3d_world_dispatch d3d_model_quat d3d_model_pose
    world_visibility d3d_world_visibility_storage renderer_visit_pvs
StdLith  struct_bank
libmmt  nsqrt floor f_sin f_cos tr_x tr_in tr_inf modf
libcmt  chkstk fpinit memcpy strcmp memset malloc strncpy free atox vsprintf sprintf strlen toupper
    llmul lldiv fopen fwrite fclose delete new onexit dllcrt0 dosmap fp8 testfdiv cvt handler heapinit
    mlock sbheap isctype _flsbuf output aw_map _open stream write fflush close _freebuf crt0dat realloc
    msize tidtable ioinit stdenvp stdargv mbctype aw_env dllmain crt0msg ieee87 tolower intrncvt
    _fptostr cfout memmove crt0fp _file aw_str lseek _getbuf isatty wctomb ulldiv ullrem inittime
    initnum initmon initctyp initcoll strcspn strncmp strpbrk open osfinfo commit calloc crtmbox mantold
    strgtold x10fout closeall inithelp stricmp strnicmp chsize read tenpow aw_loc setmode strchr
```

**Server.dll**

```text
direct  animtracker bindmgr classbind ClassMgr clippoly collision concommand conparse counter CSBase
    de_file de_mainworld de_memory de_objects dhashtable DPlayDriver2 dstream dsys_interface dutil
    engine_vars ftserv FullIntersectLine game_serialize gamemath geomroutines_includes Huffman
    impl_common interlink intersect_line lasm lmessage LocalDriver lttimer model_construct model_ops
    motion MoveObject NetMgr leech nexus objectmgr Packet PacketCompress parse_world_info ratetracker
    s_client s_concommand S_Net S_Object s_record server_extradata server_filemgr server_interface
    serverde_impl ServerMgr shellbind slmessagehelper SMoveAbstract SoundData SoundTrack streamsim
    stringmgr tcpdriver timemgr visit_pvs
StdLith  struct_bank StringHolder Helpers MemoryIO AbstractIO
libcmt  memset memcpy fpinit malloc free strcmp delete strlen new fabs sqrt ftol vsprintf atof strcat
    sprintf _ctype chkstk fclose fgets fopen fprintf lldiv llmul onexit findfile strncpy ftell fseek
    fwrite purevirt fread handler memcmp strstr crt0dat sin acos 87ctriga memmove rand cos pow atox
    87fmod 87ctran floor tan sscanf strupr mbsinc mbscmp mbsicmp strchr dllcrt0 trnsctrl exsup toupper
    typinfo throw fp8 testfdiv cvt heapinit mlock sbheap fpexcept util fpctrl 87disp genexcep common
    _flsbuf output cfin isctype close _freebuf fflush _filbuf _open stream _sftbuf realloc msize dosmap
    dtoxtime ioinit lseek write read 87triga 87cdisp tidtable 87tran powhlp adj_fdiv frnd input aw_map
    mbctype stricmp stdenvp stdargv aw_env dllmain crt0msg frame lowhelpr hooks unhandld ieee87 tolower
    intrncvt _fptostr cfout crt0fp _file matherr 87except _getbuf isatty wctomb ulldiv ullrem strgtold
    aw_str osfinfo commit open tzset calloc ieeemisc mbtowc llshl ungetc inittime initnum initmon
    initctyp strcspn strncmp strpbrk wcslen crtmbox validate exsup3 abort winsig mantold x10fout
    closeall tenpow chsize wcstombs getenv inithelp strnicmp setmode mbsnbico wtombenv aw_loc aw_cmp
    setenv mbschr strdup
rezmgr  rezmgr rezhash basehash dprintf rezfile baselist virtlist
libcmt  strncat splitpat time ehvecctr ehvecdtr stat mbsnbcpy mbsrchr fullpath drive mbtolwr mbspbrk
    strrchr getcwd
```

**Client.exe**

```text
direct  animtracker bindmgr C_Util cobject_wave classbind ClassMgr client client_filemgr clientde_impl
    clientde_impl_sys ClientMgr ClientShell clippoly clmessagehelper cmoveabstract collision concommand
    conparse console consolecommands counter CSBase de_file de_mainworld de_memory de_objects de_video
    DemoMgr dhashtable DPlayDriver2 dstream dsys_interface dtxmgr dutil effects engine_vars errorlog
    ftclient ftserv FullIntersectLine game_serialize gamemath geomroutines_includes Huffman impl_common
    input interface_helpers interlink intersect_line lasm linesystem lmessage load_pcx LocalDriver
    lttimer memorywatch model_construct model_ops motion MoveObject musicdriver NetMgr leech nexus
    objectmgr Packet PacketCompress palette_mgr parse_world_info particlesystem polygrid predict
    ratetracker render s_client s_concommand S_Net S_Object s_record server_extradata server_filemgr
    serverde_impl ServerMgr setupobject shellbind shellnet slmessagehelper SMoveAbstract SoundBuffer
    SoundData SoundInstance SoundMgr SoundTrack sprite streamsim stringmgr tcpdriver text_mgr timemgr
    visit_pvs
dinput  dilib3
StdLith  struct_bank Helpers StringHolder MemoryIO AbstractIO
rezmgr  rezmgr rezhash basehash dprintf rezfile baselist virtlist
libcmt  fpinit malloc free ftol chkstk sprintf crt0dat setjmp3 fclose fopen strncpy strupr purevirt
    floor vsprintf onexit atof _ctype fgets fprintf atox lldiv llmul findfile ftell fseek fread fwrite
    handler rand strstr longjmp toupper fflush sqrt acos memmove snprintf pow 87fmod sscanf qsort mbsinc
    mbscmp mbsicmp strchr wincrt0 trnsctrl exsup typinfo throw strncat splitpat time ehvecctr ehvecdtr
    strpbrk getenv fp8 testfdiv cvt heapinit mlock sbheap _flsbuf output close _freebuf _open stream
    aw_map frnd fpexcept util fpctrl realloc msize cfin isctype _filbuf _sftbuf dosmap dtoxtime ioinit
    lseek read write tidtable sehsupp commit _file 87disp genexcep common 87tran powhlp 87cdisp adj_fdiv
    input mbctype stricmp winxfltr ismbbyte stdenvp stdargv aw_env exsup3 crt0msg frame lowhelpr hooks
    unhandld mbsnbcpy mbsnbico wtombenv ieee87 tolower intrncvt _fptostr cfout crt0fp _getbuf isatty
    wctomb ulldiv ullrem osfinfo open inittime initnum initmon initctyp strcspn strncmp matherr strgtold
    aw_str tzset calloc closeall 87except ieeemisc mbtowc llshl ungetc wcslen crtmbox validate abort
    aw_cmp setenv winsig mantold x10fout chsize inithelp strnicmp tenpow wcstombs mbschr strdup setmode
    aw_loc stat mbsrchr fullpath drive mbtolwr mbspbrk strrchr getcwd
```

**cshell_2.1**

```text
direct  BloodSplatFX BloodTrailFX BloodTrailSegmentFX gibfx ParticleExplosionFX ExplosionFX LaserBeamFX
    LightningFX LightningSegmentFX MarkSFX ShellCasingFX SmokeFX SmokeImpactFX SmokePuffFX SmokeTrailFX
    SmokeTrailSegmentFX SurfaceFragmentFX TracerFX TripLaserFX WeaponFX WeaponPowerupFX BaseLineSystemFX
    BaseParticleSystemFX CastLineFX FlashlightFX IKChainFX LightFX ObjectFX ParticleStreamFX
    ParticleSystemFX PickupObjectFX PolyGridFX RainFX RippleFX SFXMgr SparksFX SplashFX WarpGateFX
    CommLink Credits CreditsWin FragInfo KeyFixes LoadSave LoadScreenData MainMenus MenuBase
    MenuBloodBath MenuCharacter MenuCharacterFiles MenuCharacterSelect MenuControls MenuCustomLevel
    MenuDifficulty MenuDisplay MenuJoystick MenuJoystickAxis MenuKeyboard MenuLoadGame MenuMain
    MenuMouse MenuOptions MenuSaveGame MenuSinglePlayer MenuSound NewStatusBar Splash BloodClientShell
    client_physics ClientUtilities ConfigMgr debugline GameStates GameWeapons MessageBoxHandler
    MessageMgr MoveMgr Music NetInfo NetStart plasma1 PlayerCamera SharedResourceMgr Sparam TheVoice
    viewcreature ViewWeapon VoiceMgr WeaponDefs WinUtil IpMgr SpecialFXList TeamMgr
LTGUIMgr  CoolFont LTGUIMessageBox LTGUIFont LTGUICtrl LTGUIListCtrl LTGUICommandHandler
    LTGUIFadeItemCtrl LTGUIFadeColorCtrl LTGUITextItemCtrl LTGUIColumnTextCtrl LTGUISliderCtrl
    LTGUIOnOffCtrl LTGUIEditCtrl
BareList  BareList
LIBCMT  fpinit mbscat sqrt _mbslen sprintf pow chkstk ftol purevirt delete sin cos 87fmod floor malloc
    new rand free mbscmp mbsnbcnt mbsinc atof mbsnbcmp mbsncpy mbsncat ctime time atox mbsicmp fclose
    fwrite fopen fread unlink findfile mbsstr strlwr qsort strncpy vsprintf sscanf fgets modf mbsncmp
    onexit strstr strncmp getcwd strtok localtim dllcrt0 trnsctrl exsup fp8 testfdiv cvt 87disp genexcep
    common mlock _flsbuf output 87tran powhlp 87cdisp adj_fdiv frnd fpexcept util fpctrl handler
    heapinit sbheap tidtable mbctype cfin isctype mbsbtype ismbsle strncat asctime dtoxtime llmul aw_map
    stricmp close _freebuf fflush write _open stream _filbuf read dosmap input ieeemisc crt0dat realloc
    msize strchr tzset gmtime ioinit stdenvp stdargv aw_env dllmain crt0msg frame lowhelpr hooks ieee87
    tolower intrncvt _fptostr cfout memmove crt0fp 87except _file inittime initnum initmon initctyp
    initcoll strcspn strpbrk lseek _getbuf isatty wctomb ulldiv ullrem calloc aw_str strgtold mbbtype
    osfinfo commit open mbtowc _ctype llshl ungetc wcstombs getenv wcslen crtmbox unhandld validate
    exsup3 abort winsig mantold x10fout closeall inithelp xtoa strnicmp tenpow chsize mbsnbico wtombenv
    aw_loc setmode aw_cmp setenv mbschr strdup mkdir chdir strupr stat mbtoupr mbsrchr fullpath drive
    mbtolwr mbspbrk strrchr toupper
```

**cshell_nm**

```text
direct  BloodSplatFX BloodTrailFX BloodTrailSegmentFX gibfx ParticleExplosionFX ExplosionFX LaserBeamFX
    LightningFX LightningSegmentFX MarkSFX ShellCasingFX SmokeFX SmokeImpactFX SmokePuffFX SmokeTrailFX
    SmokeTrailSegmentFX SurfaceFragmentFX TracerFX TripLaserFX WeaponFX WeaponPowerupFX BaseLineSystemFX
    BaseParticleSystemFX CastLineFX FlashlightFX IKChainFX LightFX ObjectFX ParticleStreamFX
    ParticleSystemFX PickupObjectFX PolyGridFX RainFX RippleFX SFXMgr SparksFX SplashFX WarpGateFX
    CommLink Credits CreditsWin FragInfo KeyFixes LoadSave LoadScreenData MainMenus MenuBase
    MenuBloodBath MenuCharacter MenuCharacterFiles MenuCharacterSelect MenuControls MenuCustomLevel
    MenuDifficulty MenuDisplay MenuJoystick MenuJoystickAxis MenuKeyboard MenuLoadGame MenuMain
    MenuMouse MenuOptions MenuSaveGame MenuSinglePlayer MenuSound NewStatusBar Splash BloodClientShell
    client_physics ClientUtilities ConfigMgr debugline GameStates GameWeapons MessageBoxHandler
    MessageMgr MoveMgr Music NetInfo NetStart plasma1 PlayerCamera SharedResourceMgr Sparam TheVoice
    viewcreature ViewWeapon VoiceMgr WeaponDefs WinUtil IpMgr SpecialFXList TeamMgr
LTGUIMgr  CoolFont LTGUIMessageBox LTGUIFont LTGUICtrl LTGUIListCtrl LTGUICommandHandler
    LTGUIFadeItemCtrl LTGUIFadeColorCtrl LTGUITextItemCtrl LTGUIColumnTextCtrl LTGUISliderCtrl
    LTGUIOnOffCtrl LTGUIEditCtrl
BareList  BareList
LIBCMT  fpinit mbscat sqrt _mbslen sprintf pow chkstk ftol purevirt delete sin cos 87fmod floor malloc
    new rand free mbscmp mbsnbcnt mbsinc atof mbsnbcmp mbsncpy mbsncat ctime time atox mbsicmp fclose
    fwrite fopen fread unlink strstr findfile mbsstr strlwr qsort strncpy vsprintf sscanf fgets modf
    mbsncmp onexit strncmp getcwd strtok localtim dllcrt0 trnsctrl exsup fp8 testfdiv cvt 87disp
    genexcep common mlock setlocal _flsbuf output 87tran powhlp 87cdisp adj_fdiv frnd fpexcept util
    fpctrl handler heapinit sbheap tidtable mbctype cfin isctype mbsbtype ismbsle strncat asctime
    dtoxtime llmul aw_map stricmp close _freebuf fflush write _open stream _filbuf read dosmap strchr
    input ieeemisc crt0dat realloc msize tzset gmtime ioinit stdenvp stdargv aw_env dllmain crt0msg
    frame lowhelpr hooks ieee87 tolower intrncvt _fptostr cfout memmove crt0fp 87except _file inittime
    initnum initmon initctyp strcspn strpbrk lseek _getbuf isatty wctomb ulldiv ullrem calloc aw_str
    strgtold mbbtype osfinfo commit open mbtowc _ctype llshl ungetc wcstombs getenv wcslen crtmbox
    unhandld validate exsup3 abort winsig mantold x10fout closeall inithelp xtoa strnicmp tenpow chsize
    mbsnbico wtombenv aw_loc setmode aw_cmp setenv mbschr strdup mkdir chdir strupr stat mbtoupr mbsrchr
    fullpath drive mbtolwr mbspbrk strrchr toupper
```

**object_2.1**

```text
direct  AI_Mgr AI_Shared AncientOne AncientOneTentacle behemoth boneleech CivilianAI CultistAI
    DeathShroud DrudgeLord drudgepriest EnhancedGideon Fanatic GabriellaAI GabriellaREV Gideon Gremlin
    IshmaelAI IshmaelREV MadScientistAI Naga nightmare OpheliaAI OpheliaREV prophet ShikariAI SoulDrudge
    TheHandAI thief UndeadGideon ZealotAI BulletImpactSFX clientbloodtrail ClientCastLineSFX
    clientdebugline ClientExplosionSFX ClientGibFX ClientLaserBeamSFX ClientLaserFX ClientLightFX
    ClientLightningSFX ClientMarkSFX ClientParticleStreamSFX ClientSFX ClientSmokeTrail ClientSparksSFX
    ClientSplashSFX ClientSplatFX ClientTracer ClientWarpGateSFX ClientWeaponSFX Explosion FireFX
    Impacts LightFX ParticleSystem PolyGrid Rain RandomSoundFX ShellCasing TripLaser AmmoPickups
    Anim_Sound B2BaseClass BaseCharacter BloodServerShell CalebAI CameraObj CameraSpot CinematicTrigger
    ConversationTrigger corpse cpp_engineobjects_de Debris Destructable DestructableBrush
    DestructableModel DetailSprite Door ExitHint ExitTrigger FlagObjects GameInvItems GameProjectiles
    GameStartPoint GameWeapons Gib GooSplat HandWeaponModel InventoryMgr InvItem ItemPickups Key KeyData
    KeyFramer ModelObject movement Music NagaCeilingDebris ObjectivesTrigger ObjectUtilities
    PathListData PathMgr pathpoint PickupObject PlayerObj PowerupPickups Projectile Rotating
    RotatingBrush RotatingDoor RotatingModel RotatingSprite Script SeeingEye SmellHint SoccerObjects
    SoundFX Sparam SparksObj Spawner Tchernotronic TeamMgr Trigger ViewWeaponModel VoiceMgr VolumeBrush
    VolumeBrushTypes Weapon WeaponDefs WeaponPickups WorldModelDebris WorldProperties WreckingBall
BareList  BareList
LIBCMT  fpinit mbscat new delete mbsncmp strupr ftol sprintf mbsncpy rand atof atox mbsicmp _mbslen
    onexit mbscmp strncmp pow free malloc purevirt xtoa strstr strlwr strncpy strtok _ctype mbsncat
    floor fclose fopen fgets mbschr mbsstr dllcrt0 fp8 testfdiv cvt mlock mbctype aw_map _flsbuf output
    tidtable cfin isctype llmul stricmp crt0dat realloc msize 87tran 87disp genexcep common powhlp
    heapinit sbheap handler ulldiv ullrem strchr mbsbtype ismbsle strncat frnd fpexcept util fpctrl
    close _freebuf fflush _open stream _filbuf mbsinc ioinit stdenvp stdargv aw_env dllmain crt0msg
    ieee87 tolower intrncvt _fptostr cfout memmove crt0fp _file aw_str inittime initnum initmon initctyp
    strcspn strpbrk lseek write _getbuf isatty wctomb calloc strgtold adj_fdiv 87except ieeemisc mbbtype
    dosmap matherr osfinfo commit open read crtmbox mantold x10fout closeall inithelp strnicmp tenpow
    chsize aw_loc setmode chkstk
```

**object_nm**

```text
direct  AI_Mgr AI_Shared AncientOne AncientOneTentacle behemoth boneleech CivilianAI CultistAI
    DeathShroud DrudgeLord drudgepriest EnhancedGideon Fanatic GabriellaAI GabriellaREV Gideon Gremlin
    IshmaelAI IshmaelREV MadScientistAI Naga nightmare OpheliaAI OpheliaREV prophet ShikariAI SoulDrudge
    TheHandAI thief UndeadGideon ZealotAI BulletImpactSFX clientbloodtrail ClientCastLineSFX
    clientdebugline ClientExplosionSFX ClientGibFX ClientLaserBeamSFX ClientLaserFX ClientLightFX
    ClientLightningSFX ClientMarkSFX ClientParticleStreamSFX ClientSFX ClientSmokeTrail ClientSparksSFX
    ClientSplashSFX ClientSplatFX ClientTracer ClientWarpGateSFX ClientWeaponSFX Explosion FireFX
    Impacts LightFX ParticleSystem PolyGrid Rain RandomSoundFX ShellCasing TripLaser AmmoPickups
    Anim_Sound B2BaseClass BaseCharacter BloodServerShell CalebAI CameraObj CameraSpot CinematicTrigger
    ConversationTrigger corpse cpp_engineobjects_de Debris Destructable DestructableBrush
    DestructableModel DetailSprite Door ExitHint ExitTrigger FlagObjects GameInvItems GameProjectiles
    GameStartPoint GameWeapons Gib GooSplat HandWeaponModel InventoryMgr InvItem ItemPickups Key KeyData
    KeyFramer ModelObject movement Music NagaCeilingDebris ObjectivesTrigger ObjectUtilities
    PathListData PathMgr pathpoint PickupObject PlayerObj PowerupPickups Projectile Rotating
    RotatingBrush RotatingDoor RotatingModel RotatingSprite Script SeeingEye SmellHint SoccerObjects
    SoundFX Sparam SparksObj Spawner Tchernotronic TeamMgr Trigger ViewWeaponModel VoiceMgr VolumeBrush
    VolumeBrushTypes Weapon WeaponDefs WeaponPickups WorldModelDebris WorldProperties WreckingBall
BareList  BareList
LIBCMT  fpinit mbscat new delete mbsncmp strupr ftol sprintf mbsncpy rand atof atox mbsicmp _mbslen
    onexit mbscmp strstr strncmp pow free malloc purevirt strncpy xtoa strlwr strtok _ctype mbsncat
    floor fclose fopen fgets mbschr mbsstr dllcrt0 fp8 testfdiv cvt mlock mbctype aw_map _flsbuf output
    tidtable cfin isctype llmul stricmp crt0dat realloc msize strchr 87tran 87disp genexcep common
    powhlp heapinit sbheap handler ulldiv ullrem mbsbtype ismbsle strncat frnd fpexcept util fpctrl
    close _freebuf fflush _open stream _filbuf mbsinc ioinit stdenvp stdargv aw_env dllmain crt0msg
    ieee87 tolower intrncvt _fptostr cfout memmove crt0fp _file aw_str inittime initnum initmon initctyp
    initcoll strcspn strpbrk lseek write _getbuf isatty wctomb calloc strgtold adj_fdiv 87except
    ieeemisc mbbtype dosmap osfinfo commit open read crtmbox mantold x10fout closeall inithelp strnicmp
    tenpow chsize aw_loc setmode chkstk
```

**blood2sv_2.1**

```text
direct  CoolServ GameServDlg MyGameSpyMgr NetStart RezFind ServerUtils Sparam StdAfx Utils
nafxcw  apphelpx appcore thrdcore dlgcore wincore sockcore afxstate occmgr dlgclr wingdi except filecore
    winmenu occevent occcont occsite occdlg arccore winctrl2 viewcore olevar arcstrm arcex occlock
libcmt  onexit purevirt strncpy strstr crt0dat trnsctrl chkstk exsup fpinit ftol vsprintf atox sprintf
    atof findfile strncmp fclose fgets fopen wincrt0 typinfo ehprolog strdup free memset memcmp malloc
    mbscmp throw memcpy wcslen mbschr strtol mbsrchr mbclen ismbdgt mbsinc ismbspc memmove expand msize
    mbctype abs dosmap xtoa wcscat realloc mktime gmtime localtim strlen strchr mlock frame lowhelpr
    tidtable hooks fp8 testfdiv cvt _flsbuf output isctype llmul cfin dtoxtime close _freebuf fflush
    _filbuf _open stream winxfltr ismbbyte stdenvp stdargv aw_env ioinit heapinit exsup3 crt0msg sbheap
    calloc handler unhandld strpbrk aw_map strrev toupper strspn strcspn strrchr aw_str ulldiv ullrem
    tzset stricmp _file validate abort ieee87 tolower intrncvt _fptostr cfout crt0fp lseek write _getbuf
    isatty wctomb strgtold osfinfo commit read open crtmbox wcstombs getenv inittime initnum initmon
    initctyp initcoll closeall winsig mantold x10fout tenpow chsize mbsnbico wtombenv inithelp strnicmp
    setmode aw_cmp setenv aw_loc
GameSpyMgr  GameSpyMgr gsutils
ctl3d32s  CTL3D
nafxcw  appmodul tooltip
libcmt  strupr strlwr chdir mbtoupr
nafxcw  strex dlgcomm timecore list_s list_p plex map_pp map_sp cmdtarg afxmem winocc strcore winstr
    objcore auxdata winhand dlgtempl filest filex winmain appui winutil viewscrl doccore dlgdata winfrmx
    appui3 filemem apphelp winctrl1 olelock winfrm wingdix app3ds afxtls afxcrit app3d appinit oledisp1
    oleinit olecnvrt olemisc olemsgf oledlgs2 oledata oleunk oleenum oledobj2 oledisp2 olecall olefact
    appterm
```

**b2nmsrv_nm**

```text
direct  CoolServ GameServDlg MyGameSpyMgr NetStart RezFind ServerUtils Sparam StdAfx Utils
nafxcw  apphelpx appcore thrdcore dlgcore wincore sockcore afxstate occmgr dlgclr wingdi except filecore
    winmenu occevent occcont occsite occdlg arccore winctrl2 viewcore olevar arcstrm arcex olemisc
    occlock
libcmt  onexit purevirt strncpy strstr crt0dat trnsctrl chkstk exsup fpinit ftol vsprintf atox sprintf
    atof findfile strncmp fclose fgets fopen wincrt0 typinfo ehprolog strdup free memset memcmp malloc
    mbscmp throw memcpy wcslen mbschr strtol mbsrchr mbclen ismbdgt mbsinc ismbspc memmove expand msize
    mbctype abs dosmap xtoa wcscat realloc mktime gmtime localtim strlen strchr mlock frame lowhelpr
    tidtable hooks fp8 testfdiv cvt _flsbuf output isctype llmul cfin dtoxtime close _freebuf fflush
    _filbuf _open stream winxfltr ismbbyte stdenvp stdargv aw_env ioinit heapinit exsup3 crt0msg sbheap
    calloc handler unhandld strpbrk aw_map strrev toupper strspn strcspn strrchr aw_str ulldiv ullrem
    tzset setlocal stricmp _file validate abort ieee87 tolower intrncvt _fptostr cfout crt0fp lseek
    write _getbuf isatty wctomb strgtold osfinfo commit read open crtmbox wcstombs getenv inittime
    initnum initmon initctyp closeall winsig mantold x10fout tenpow chsize mbsnbico wtombenv inithelp
    strnicmp setmode aw_cmp setenv aw_loc
GameSpyMgr  GameSpyMgr gsutils
ctl3d32s  CTL3D
nafxcw  appmodul tooltip
libcmt  strupr strlwr chdir mbtoupr
nafxcw  strex dlgcomm timecore list_s list_p plex map_pp map_sp cmdtarg afxmem winocc strcore winstr
    objcore auxdata winhand dlgtempl filest filex winmain appui winutil viewscrl doccore dlgdata winfrmx
    appui3 filemem apphelp winctrl1 olelock winfrm wingdix app3ds afxtls afxcrit app3d appinit oledisp1
    oleinit olecnvrt olemsgf oledlgs2 oledata oleunk oleenum oledobj2 oledisp2 olecall olefact appterm
```

</details>

<details>
<summary>Original image SHA-256</summary>

| Target | Oracle SHA-256 |
|---|---|
| ima.dll | `7a1055f3225d64e5e88cfedb83250728677cb9de917253e325fea4fbddf4e339` |
| softsnd.dll | `fcec0ad153d6e743dd70002191c8054dc1efd939b7e1142afdae46273308811b` |
| soft.ren | `71d97989b560b3320047b76b57979abf56b87a5fa4ff030ca7178f70d86c8f2e` |
| d3d.ren | `7aae288739ea01d20697ef81b3aba0b496a40764b4b49276bcbdb693320d9510` |
| Server.dll | `4f56e6d9729c1b07e387eb9e5b1dd06344c53dd543071df7baa543ddd95ccfa5` |
| Client.exe | `edf7442f26dcbef72c3b69b4560d0fa41d6c9dafa45e603fb12bd32fe6eb2dd7` |
| cres_2.1 | `acbd1df00c38a3e1af070048cc09d4fe150c0c1c69b613734167e358797333e0` |
| cres_nm | `99a0d17c56cf6b319f45f9dd545f8d25af70cfbb0dc6f5937fce3fed10c96e66` |
| cshell_2.1 | `d86d89883ac8d776c10808d4d2c9c52dd21185acc02763ac8643effd1a1f65c3` |
| cshell_nm | `7bc35eda5b3e3a739dbcc1622a8de47ddfae4e36ff53fdb81e9a7dd9c5f0bc9d` |
| object_2.1 | `f7fe5db1d8664872bd051100daa8bf82169aeb11c15408b9fd9db21d8390efa7` |
| object_nm | `1fcf726cc29d65967bb4360df317d59c06565a32d20e2260ae49307737c514bb` |
| blood2sv_2.1 | `95a4aeb87ef20fafb8cb97bc600273e7cf13562252419d173083b1242e2d32fb` |
| b2nmsrv_nm | `81c88ca88e46550442bd86080c2de009d36172c6e12564ec2f3887377b2e8715` |

</details>

## Object counts of the Rich record

LINK 5.10 writes one entry per tool into the header, with the number of objects that carry its mark. VC5 objects carry none, so they
are counted together under product 0. Controlled links of ima.dll (2026-12-23) show what this number contains: every object of the command
line, also one whose code the linker drops completely (189 to 190), and every library member that is pulled in, also by dropped code (one
dropped function that calls `sin`: 189 to 214; one that calls a new import: 189 to 191).

| Program | original | ours | our first-party objects on the command line |
|---|---|---|---|
| ima.dll | 189 | 189 | 1 and ImaMgr.lib |
| softsnd.dll | 258 | 258 | 5, dsndmgr.lib and lith.lib |
| Server.dll | 426 | 423 | 67, StdLith.lib and rezmgr.lib |
| Client.exe | 507 | 498 | 104, StdLith.lib and rezmgr.lib |
| d3d.ren | 261 | 261 | 41 and StdLith.lib |
| soft.ren | 276 | 274 | 51 and StdLith.lib |

- ima.dll and softsnd.dll agree, with all members that only dropped code pulls in (19 of LIBCMT in softsnd.dll). This supports their file split.
- d3d.ren: our library members are all in the original program or belong to the group that ima.dll pulls in as well. That left at most 41
  first-party objects for the original, and we had 51. The next section joins ten of them. The count is equal now. It proves the number, not
  each border: one wrong join and one missing split would cancel out.
- Client.exe had 495 until 2026-12-24. The three files that the data of the program showed (`C_Net.cpp`, `client_intersect.cpp`, `client_ticks.cpp`,
  see [whole_image.md](whole_image.md)) raise it to 498. The data shows two more objects without a name, one after `bdefs.cpp` and one before
  `SMoveAbstract.cpp`.
- Server.dll and Client.exe have fewer objects than the original. The rest are files or library members whose code the linker dropped.
- Client.exe counts 60 marked imports of the Miles library against our 59, with equal import tables: one more Miles function was called
  in code that the linker dropped. No witness names it.
- The LINK build is 7287 in the originals and 7303 here. Client.exe exports nothing and has no entry for it.

## soft.ren: file borders

Four of our files were interrupted by other files in the original program, which LINK never does with one object. Since 2026-12-24
every function is in a file whose code is one piece. The exceptions are `soft_triangles.obj`, whose exit callbacks have a section of
their own, and one merged empty function inside `visit_pvs.obj`.

| Functions | From | To | Witness |
|---|---|---|---|
| `CSLEdgeTable::Init`, `r_ProjectPoint2` | `soft_scanline.cpp`, `project_screen.cpp` | `soft_addpoly.cpp` | the projection constant 0x63f48 lies between constants of `AddPolygon` and `AddEdge` |
| `r_InternalTermExtra`, `r_TermExtra` | `soft_extra.cpp` (gone) | `soft_device.cpp` | 0x141d0 lies directly before the state functions; Shogo for Linux has both in one object |
| `r_PreInitializeDevice` | `soft_extra.cpp` (gone) | `soft_draw.cpp` | 0x240d0 follows the drawing functions; Shogo for Linux has both in one object |
| `d3d_ProcessModel`, `r_DrawSolidModels` | `soft_objectqueues.cpp` | `soft_model.cpp` | 0x15e90 follows `r_DoModelDrawing`; Shogo for Mac and for Linux |
| `SLPolygonInit` | `soft_scanline.cpp` | `soft_polygon_state.cpp` (new) | only Shogo for Linux, which has it in an object of its own. As the end of `soft_addpoly.cpp` it is exact as well |

Refused, because constants, data or functions get another place: scanline with edge table, edge table with `CSLRenderer`, world model
queue with world polygons, rasterizer with triangles.

The number of objects is now 274, further from the original 276 than before. So two objects are missing: files without code in the
program, or library members. The place of `soft_stubs.obj` in the link order is not known. It stands where LINK keeps the same copies
of the empty functions as the original.

## d3d.ren: joined units

LINK places the code of one object in one piece, and the Intel compiler keeps one constant pool (`.data1`) and one block of `.bss` per
object. Our earlier split broke these rules: runs of one of our files were interrupted by another one. Every function stayed exact, and the proven
bytes of the program rose from 122,998 to 125,302.

| Unit | Joined parts | Witness | Name |
|---|---|---|---|
| `drawmodel.cpp` | model triangles, both shadow routes, the SDK clippers | one pool 0x57000..0x5706c, shared data 0x52374, 0x523a4, 0x4e108; SDK clippers 0x97b0..0xa870 | Shogo Mac |
| `drawpanningskypoly.cpp` | polygon lighting, panning sky, vertex projection | pool base 0x57070 used by 0x9000 and 0xaaf0; the projection lies between the sky draw and its queue | Shogo Mac |
| `lm_dualpass.cpp` | dual pass, overlay pass, `r_SetLightmap` | 0xc6c0 lies between the sort 0xc650 and the helpers 0xc740; projection 0x5717c and overlay 0x57180 in one pool | Shogo Mac |
| `intersect_line.cpp` | the rest of the segment query | flags and pool 0x57100 differ from both neighbours | Jupiter |
| `d3d_draw.cpp` | draw states, fill info, scene | `r_FreePolyList` 0x190d0 between draw functions; the call at 0x17d65 enters 0x169e4 directly | ours |
| `d3d_init.cpp` | extra console variables, capability list, device init | the init floats 0x57e54 lie in the console pool, the capability strings before `ForceMode` 0x58180 | ours |
| `drawgouraudpoly.cpp` | Gouraud polygons and their blend states | 0x240e0 and 0x24130 lie before the queue drain 0x24160 | Shogo Mac |

Open or refused:

- `world_visibility` and `d3d_world_visibility_storage` are one unit: the constructor 0x40760 follows `r_TagVisibleLeaves` and the queue
  0x54fd0 follows the unit's statics. The joined form compiles exactly. The manifest tools cannot move a generated initializer name yet.
- `d3d_quat_convert` and `transform` can be one or two objects. The joined form needs an unusual include order, so they stay apart.
- Refused, because a joint compile changes functions or places constants wrongly: texture and format storage, model matrix and
  pose, model backend and draw queues, sky objects and init, light add and Gouraud, single pass and dispatch, visibility and `VisitPVS`.
