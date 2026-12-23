# Blood II historical build

## Tools

Use Windows with 32-bit process support, Git and Python 3.11. Install
`pefile==2024.8.26` and `capstone==5.0.7` with `python -m pip install`.
Set `B2_TOOLS` to a private tool directory with the following subdirectories.
Use the supplied `scripts/env` batch files for the bin, include and library
layout. Extract the tool media separately from the checkout.

| Tool directory | Distribution and source | SHA-256 of source media |
|---|---|---|
| `msvc5_sp3` | Visual C++ 5.0 Professional [base media](https://archive.org/details/microsoft-visual-c-plus-plus-1997) | `3328b827ad403957b6b621bffb9d9619e1407950c52d4663e4c9d0315291a1aa` |
| `msvc5_sp3` | Overlay Visual Studio 97 SP3 [X03-50158](https://archive.org/details/Microsoft_Visual_Studio_97_Service_Pack_3_X03-50158_1997) | `23cacc6604150cb45cce4fb18ac3735e49e6505ce6e848a0ee8a9c72634032da` |
| `intel_cc_3.0_p98309` | Intel C/C++ 3.0, P98309.EXE from the [Intel May 1999 support CD](https://archive.org/details/Intel_Technologies_Developers_Insight_CD-ROM_May_1999) | `dfb09cd09bad8820c6cf8ee7bb9f5415bc14bb703d5e76b9a17371ce1ac6456b` |
| `dx6sdk` | [DirectX 6.0 SDK](https://archive.org/details/dx-6-sdk), game modules and all links | `f592938992031fd0e68ecd34211b0c14f902ac3b346a50720ba16b3e12245abe` |
| `dx61sdk` | [DirectX 6.1 SDK Gold](https://archive.org/details/ms-dx61-sdk), headers for the engine and renderers | `c327a81858ef0356cd26f7d0d86e3bfadfa069422743ff30238d4f8e4295e791` |

| Installed component | Version | SHA-256 |
|---|---|---|
| CL.EXE | 11.00.7022 | `bf9f9c74f756fed96e13f7f9a4273495c7dde0a1fb968e3ef6d760ad6d73dfeb` |
| C1XX.DLL | 11.00.7303 | `e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9` |
| C2.EXE | 11.00.7303 | `e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae` |
| LINK.EXE | 5.10.7303 | `04c892989f4cc8076ef45e033215eb7aefbdf1459cbee9b13a81f8ddb718b579` |
| RC.EXE | 5.00.1472.1 | `14a84379d318c76760bd550afaece03b5e8b39b49cbf6de7e0f7f0eac8216242` |
| CVTRES.EXE | 5.00.1668.1 | `16a45886f9257d990a9478c32ee6c1cbf4ac1fbcf889e5755960539233962465` |
| MSVCRT.DLL, linker host | 5.00.7303 | `e390b0529fb9ee1214bb68302a4658b578134d92ab76bc5eb48f3badd843d210` |
| LIBCMT.LIB, static CRT | VC5 SP3 | `200eb3e8aa6744fdd6dc1726911e16c58ee4d25b338f4677e8621f334aa280b3` |
| ICL.EXE | 3.0 P98309 | `52cf776fef327cff805828da63f405b169f776812a918124f35b26ecfde5844a` |
| MCPCOM.EXE | 3.0 P98309 | `e91f52e238f84185a40384531440e204bd274008be503174045ec813221890c9` |
| LIBMMT.LIB | 3.0 P98309 | `0202864c943246370cae0a79d43133e4a8eaa17168cc481424a9840b9e840723` |

## Build and verify

1. Make a clean checkout of the build source. Set `B2_TOOLS` in PowerShell.
   Use the stock tool paths and clear inherited `CL`, `LINK`, `B2_CL_DIR`
   and `B2_LINK_DIR` overrides.
2. Set `BLOOD2_ORACLE_ROOT` to a private directory with the two installed
   editions under `assets/b2.1` and `assets/b2.1_nightmares`. For comparison,
   extract the DLL and LTO entries from `BLOOD2P2.REZ` and `BLOOD2NM.REZ`
   with `python scripts/rez.py extract ARCHIVE DESTINATION --filter dll,lto`.
   Use `oracle/extracted/EDITION/ARCHIVE_NAME` under that private directory as
   the destination. Keep the edition media and extracted files outside the checkout.
3. Extract the Client icon, cursors, four bitmaps and splash into the ignored
   `scripts/link/client` directory. The build omits the entire Client resource
   section when any required artwork is missing. This also omits its dialogs,
   strings and version resource.

   ```powershell
   python scripts/link/pictures.py (Join-Path $env:BLOOD2_ORACLE_ROOT 'assets/b2.1/Client.exe')
   python scripts/build_all.py
   python scripts/historical_build.py
   ```

4. Save `build/game/BUILD.json` outside the checkout. Repeat the artwork and
   build commands in another checkout, then run
   `python scripts/historical_build.py --against PREVIOUS_BUILD.json`.
   Run the same build and comparison again. Full builds took about two to four
   minutes with at most six compiler jobs. The comparison took a few seconds.

Each build writes one receipt with its source revision and input tree hash,
tool versions and hashes, library hashes, compiler arguments, link response,
object and resource hashes, map and staged output hashes. The comparison
adds the original hashes, full section and resource checks, and repeat results.
Only the separate artwork extraction and comparison commands read original
game binaries.

LINK writes the wall-clock time in each PE header and in export directories
where present. The comparison hashes below exclude those timestamp fields and
the other PE timestamp and checksum fields handled by the comparator. The
repeat test observed changes only in the COFF and export timestamps. Map
files and intermediate COFF objects and archives also carry tool-generated
timestamps. The receipt retains raw hashes. LINK 5.10.7303 has no verified
documented option here for fixing the timestamps. The build writes the tools'
outputs as emitted.

DE_Msg links `Init.obj`, `ltmsg.res` and `kernel32.lib` in that order.
`Init.obj` requests the VC5 SP3 static CRT and `OLDNAMES.LIB`. The VC5 SP3 host
runtime gives LINK the original import order. The original does not have
an export-generated Rich record that would identify its precise 5.10 linker
build. The result is 32,768 bytes with entry RVA `0x1120`, no exports, and
identical raw bytes in all five sections. The resources are dialogs 130, 131
and 139, and string-table blocks 1, 2, 3, 5 and 6, all in language 1033.
Both editions ship the same DE_Msg binary with SHA-256
`9e3635d7320d1e732d741658a3eb6e6d11facedc42c2a255623f69c602a684a5`.

The hashes of the six engine programs belong to the source of commit `f6b988621` (2026-12-23). They change with every
change of the source that moves a function.

| Program | Original comparison | Rebuilt comparison SHA-256 |
|---|---|---|
| Client.exe | Layout and resource metadata differ. 27 of 28 resource payloads agree. | `0c12d777e0ccfc298bf2122399a73bc75f6cf413889cfa29499a9ae744955edb` |
| Server.dll | Layout differs. Both resource payloads agree. | `e70a15e3c5c721a91b92a6167cdc1fd9439e8774a1b56ea0da62a78eac03f42a` |
| d3d.ren | Layout differs. Resource payload agrees. | `7ad1ec8276efa26e0680f1ecd87bc1dde304083eb4ea12e5f39d6421f01c824c` |
| soft.ren | Layout differs. Resource payload agrees. | `9b852e19e621279d78ce9aa8672791d1bbe2a74cc350cc167949326a0e50f2e4` |
| softsnd.dll | Linked image differs. | `b3306ac27d6b7c9f5ce352814d7b592de3cebeb83bbd5da9fefee6f7d91e1b19` |
| ima.dll | Linked image differs. | `430bb398fb7d001edfe26d502943f9b9a463f8baee56b75394b0222cad941ec9` |
| DE_Msg.dll | Timestamp only. | `bb85715ef1a821ddb6886ad9201dddb3941adeb07ea908b24ebba8369f8cbf5f` |
| CRes.dll, 2.1 | Timestamp only. | `7036a9149b572eff1bfcd942077f618f0ee6ed67db9d29c4fcb4e84811f3127a` |
| CRes.dll, Nightmare Levels | Timestamp only. | `6dce1584fb9f7753b7fbc8ce5e9863b183a9d1837084e80b011f1a29a888c7b6` |
| CShell.dll, 2.1 | Timestamps and the build number of the linker only. | `efffab5efa93d348c0865ea8aaf7f373328aa74d77b85370c3f10af73660e00e` |
| CShell.dll, Nightmare Levels | Timestamps and the build number of the linker only. | `0497834c62872a6bd7a8ebb0a8c5d1804ee0ea8e12aa7f845f81ea42aff7e5f3` |
| Object.lto, 2.1 | Timestamps and the build number of the linker only. | `7b34f251c1cee01026d4d16679d1ccd9c764865a4ad38e2f1c3016105c7a48b2` |
| Object.lto, Nightmare Levels | Timestamps and the build number of the linker only. | `218cb09fd03defe9aba4fb86a43ed1678a4b614faf352d0598172fdcd8d7433b` |
| Blood2Sv.exe | Two MFC library members only, see below. | `105ec179c9caa0dff1afa40376b32ac84dc5de6439933bacc1640cdc450de532` |
| B2NmSrv.exe | Two MFC library members only, see below. | `1499957551a841a41e076e59482479601fac082a0907d6ee26aad17398d69ee8` |

CShell.dll and Object.lto were linked with LINK 5.10 build 7287. It writes its
build number into the encoded Rich block before the PE header. Build 7303 of
Visual Studio 97 SP3 is the nearest linker that could be found. The comparison
decodes that block and accepts only another build number of the same linker.
Every other header field, all sections and the relocation tables are equal.

The dedicated servers differ in 350 bytes, all of them inside two members of
Microsoft's static MFC library, `occsite.obj` and `olemsgf.obj`: their run-time
type records stand in another order. Code, resources and every byte that comes
from the game source are equal. The order of these records changes from one
build of `NAFXCW.LIB` to the next (VC5, SP2 and SP3 were compared; none has the
original order in both members). With the linker build above this points to a
Service Pack 3 build other than the public one. It has not been found.

## Resource and runtime staging

Start from separate private installations of each edition. Place the common
rebuilt programs from `build/game` beside each installation's executables.
Place the edition's rebuilt dedicated server beside them. Copy that edition's
`CRes.dll`, `CShell.dll` and `Object.lto` to a private overlay directory.
Mount the overlay last with `-rez` so the loose modules override the archives.
For 2.1 use `Client.exe -rez BLOOD2.REZ -rez SOUND.REZ -rez BLOOD2P.REZ -rez BLOOD2P2.REZ -rez overlay`.
For Nightmare Levels add `-rez BLOOD2NM.REZ` before the overlay.
For the dedicated server, add the same overlay to its custom resource list.

| Resource library | Source and build | Stage or mount |
|---|---|---|
| CRes.dll, 2.1 | `src/game/ClientRes`, Release | `build/game/blood2/CRes.dll` to the 2.1 overlay. Original in `BLOOD2P2.REZ`. |
| CRes.dll, Nightmare Levels | Same source, Release AddOn | `build/game/nightmare/CRes.dll` to the Nightmare overlay. Original in `BLOOD2NM.REZ`. |
| SRes.dll, 2.1 | No source in the released game project. Owner supplies the original dummy server resource library. | Keep in the mounted original `BLOOD2P2.REZ`. |
| SRes.dll, Nightmare Levels | No source in the released game project. Owner supplies the original server resource library. | Keep in the mounted original `BLOOD2NM.REZ`. |
| DE_Msg.dll, both editions | `src/engine/resources/de_msg` | `build/game/DE_Msg.dll` beside Client.exe and the servers. |
| Client, server and renderer embedded resources | RC sources in the tree. Client artwork comes from the owner's copy. Both dedicated servers include their own RC resources. | Embedded in their respective programs. |

Keep the original `BLOOD2.REZ`, `BLOOD2P.REZ`, `BLOOD2P2.REZ`, `SOUND.REZ`
and, for Nightmare Levels, `BLOOD2NM.REZ` in the private installation. Retain
`autoexec.cfg`, `defaults.cfg`, `detailhi.cfg`, `detailmd.cfg`, `detaillo.cfg`,
`console.PCX` and the installed `Music`, `Players` and `joystick` directories.
Retain Miles `Mss32.dll` and its installed providers and companions
(`Mss*.m3d`, `Mss16.dll`, `Mssb16.tsk`), Smacker `Smackw32.dll`,
`AM18.dll`, and the music runtime `IMUSIC25.DLL`, `MSynth25.dll`,
`IMRT25.DLL`, `IMRT1625.DLL` and `IMRT3225.DLL`. These files come from the
owner's installed copy and stay outside the checkout. The build stages the rebuilt
programs only.

## Disc programs outside the runtime build

| Program | Owner | Shipping source in tree | Status |
|---|---|---|---|
| Blood2.exe launcher | Monolith | No | Front end to the engine. Invoke Client.exe directly for the rebuilt runtime. |
| Launch.dll | Monolith | No | Separate debug launcher DLL, identified by its Debug CodeView record. |
| Setup | Third-party InstallShield, with game-specific setup data | No | Installation and uninstallation. Use the owner's installed copy. |
| AutoRun.exe | Monolith | No | Disc menu and installer entry point. |
