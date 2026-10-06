# LT1-derived engine implementation source: leads (2026-10-06)

Targeted archival search for surviving **engine implementation** source (Client.exe / Server.dll /
renderer level: `DE/`, `DE/MiniServ/`, `DE/NewNet/`, `DE/Shared/`, `DE/win/`, `StdLith/`, `Rezmgr/`) of a
LithTech 1.0-derived engine. Scope excludes material already held or measured (Jupiter/jsj2008,
AVP2-Reconstructed, Sudden Attack/Johnson, NOLF/AVP2/FEAR releases, Blood II/Shogo game source,
LT1 SDK 24.2a, os_ltdev, Shogo Linux/Mac/Amiga binaries, TNN/KISS/Sanity/Ozymandias, KISS Dreamcast;
see `external_material_survey.md`, `online_projects_survey.md`, `debug_artifact_search.md`,
`sibling_symbols.md`, `suddenattack_johnson.md`). Public reading only; nobody was contacted, nothing
was downloaded into `assets/` (no source was found to download).

## 0. Bottom line

* **[EVIDENCE] No LT1/LT1.5 engine implementation source is publicly available** on any venue searched
  (section 6). A positive/negative identifier probe over GitHub code search and Sourcegraph using ten
  engine function names that exist in the Hyperion Mac binary but in none of Jupiter/AVP2-Recon/Johnson/
  NOLF2/Shogo-game source returned zero hits (section 6.1), so no Shogo-line engine tree is indexed there.
* **[EVIDENCE] The only concrete surviving copy we can name is private:** Hyperion Entertainment's
  Shogo port tree (Amiga/Linux/Mac 2000-01, AmigaOS 4 2019). Steffen Häuser ("MagicSN", Hyperion)
  stated on 2025-01-18 that he holds the source of the **OS4 version** (section 1). This is a
  **source-holder lead**, not a find. We do not have it.
* Nothing found for the BeOS port (Wildcard Design, 1999-2000): never released; secondhand report
  that the developer's material was lost (section 3).
* Side finds (not LT1 source): the "404" `jmarshall23/Blood2` engine recreation is mirrored at
  `gitlab.com/icecoolduke-archives/blood2` (clean-room modern engine, section 5.1); more Jupiter-derived
  forks (section 5.2). Neither changes the seed picture.

## 1. Ranked leads

| rank | lead | what concretely exists | public? | generation | could seed | beyond Jupiter/AVP2/current evidence | expected leverage |
|---:|---|---|---|---|---|---|---|
| 1 | **Hyperion Shogo port source tree** (holders: Hyperion Entertainment; Steffen Häuser has the OS4-version tree; porters Thomas & Hans-Jörg Frieden, Axel Deising, Joe Sera, Frank Menzel (OS4)) | full engine + game source as ported to GCC (Amiga/Linux) and CodeWarrior (Mac), later OS4 GCC | **no** (private; commercial product, Warner/Monolith IP) | Shogo 2.2.x engine line (same line as Blood II 2.1; snapshot after Apr 1999, see 2.3) with port edits | essentially every platform-neutral TU of Client.exe / Server.dll: server/object/world/BSP/physics/model/animation/console/REZ/net protocol/input semantics; renderer-side only via OpenGL/soft ports | **yes, decisively**: same LT1 generation, not two generations later like Jupiter; would turn most `CURRENTLY_UNRESOLVED` engine TUs into version deltas | very high **if** ever obtainable; currently zero (inaccessible) |
| 2 | Hyperion OS4 build 1.5-1.9 (2019) binaries | paid digital download (EUR 14.95) | binary, paid | same tree, GCC PPC ELF | names (if unstripped), boundaries | **[HYPOTHESIS]** OS4 ELF may retain symbols like the Linux `server.dll`; Mac PEF already gives client names, so marginal | low-medium; owner purchase decision |
| 3 | Monolith-internal LT1 Linux/multi-platform port by Jeremy "Loki" Blackman (1998-11 .. 1999) | unfinished; per blood-wiki "recycled" into Hyperion's ports | no | LT1.0 | - | subsumed by lead 1 | none independent |
| 4 | Shogo for BeOS (Be Inc. + Wildcard Design, announced 1999-09-07) | ran far enough for BeOS screenshots (wcdesign.com, captured 2000-08); never released | no; reportedly lost | LT1.0 (1999) | - | would have been a third port tree | none (lost, per secondhand report) |
| 5 | Monolith/Warner archives (original `\proj\DE` tree) | presumably exists in some form | no | exact | everything | exact | out of reach; no public statement either way |

## 2. Lead 1 in detail: Hyperion's Shogo port tree

### 2.1 What MagicSN said (primary source)
* Thread: amigaworld.net, forum "Amiga News & Events", topic 45410, page title "3D support on PiStorm32
  (Pi4/CM4) Campaign" (posts' subject "New Warp3D compatible library for PiStorm32 (Pi4/CM4) Campaign"),
  https://amigaworld.net/modules/newbb/viewtopic.php?forum=16&mode=viewtopic&order=0&start=0&topic_id=45410&viewmode=flat
  (12 pages, 2025-01-17 .. 2025-03; all 12 pages fetched and grepped for "Shogo"/"source"/"LithTech").
* Post #15, **2025-01-18 15:10:09**, user **MagicSN** (profile badge "Hyperion", joined 2003-03-10),
  replying to user manga303 (post #14, who hoped for Shogo, NOLF, Rune ... as 68k ports for the new
  PiStorm 3D library).
* Content (paraphrased, except one quote): he had some time ago examined a possible **68k port of
  Shogo**; he ran into problems with the source he received, suspecting an outdated file in it; he
  states "the source code I got BTW being the one of the OS4 version"; he is not continuing (too many
  other projects) but does not rule out returning to it at some undefined future time.
* No further Shogo statements by him in the thread (post #160 by Hammer, 2025-01-22, only quotes it).
  Nothing about licensing, Warner/Monolith, or any plan to publish source. Same user (manga303) claims
  elsewhere (itch.io comment on Arcziii's Red Alert 68k page, ~2025) to hold Shogo, SiN and Tomb Raider
  source; in context this is the public game-logic release (listed next to SiN and Dune/Python
  projects), **[HYPOTHESIS]** not engine source.

### 2.2 What the tree is, from Hyperion's own 2000-2002 progress reports [EVIDENCE]
Wayback copies of `hyperion-software.com/.de` `_linux|_mac|_amiga/shogo_progress_*.html` and
`hyperion-entertainment.com/_amiga/...` (32 distinct pages fetched; captures 2000-05 .. 2003-05):
* Linux and Mac ports were **built from the sources of the Amiga port** (H.-J. Frieden / A. Deising,
  reports dated 2000-04-02); the common work was removing Windows/VC++ dependencies (D3D->OpenGL, MFC),
  implementing a DLL mechanism, and endian fixes.
* The Amiga server took ~5 months to bring up; the Linux server ran in under a day (same GCC).
* They brought up the SDK sample **Clawbert** first, reasoning that it exercises the whole engine.
* Input: no DirectInput replacement; the **InputMgr was re-coded** (~98 % system independent).
* Sound: the sound sources in the engine's Windows-specific ("WIN") directory were ported; the sound
  library was re-coded (AHI); Smacker video replaced.
* Server-side compile issues named concrete files: `CPP_EngineObjects_DE.cpp` split into
  `CPP_EngineObject_DE.cpp` + `engineobjects.c` in an `API/` directory; `serverobj_de.h` macros (these are AppHeaders).
* Hyperion was also contracted by Monolith to write the **LithTech V2 (Windows) software renderer**
  (for Monolith's "Bots"); they considered back-porting it to the engine used for Shogo, which they call
  LithTech V1.5.
* Credits (held Linux CD `Documentation/bcredits.html`): engine port Thomas Frieden, Hans-Jörg Frieden,
  Axel Deising, Joe Sera; additional Amiga programming incl. **Steffen Häuser**. OS4 port (2019,
  v1.5 -> 1.6 2019-04-02 -> 1.9 2019-07) by **Frank Menzel** (hyperion-entertainment.com news item 278).

### 2.3 Lineage relative to Blood II 2.1
* **[EVIDENCE]** Engine line: Shogo 2.2.x (the held Linux `server.dll` and Mac PEF are built from it;
  `debug_artifact_search.md` sections 2 and 7). Monolith-Hyperion agreement April 1999 (blood-wiki), i.e.
  the tree Hyperion received is a post-Blood-II-2.1 snapshot of the same line.
* **[HYPOTHESIS]** Hyperion's own "LithTech V1.5" wording and the class renames seen in the Mac/Linux
  binaries (`ClientDE`->`LTClientDE`, `CPhysicsLT`->`Eng_CPhysicsLT`, `Eng_LVideoMgr`) suggest an
  intermediate 1.0->1.5 snapshot rather than the exact Shogo 2.2 retail engine. Still far closer to
  Blood II 2.1 than Jupiter (LT 3.x/Jupiter EX) or AVP2 (2.2 Talon).
* **[HYPOTHESIS]** Port edits would be concentrated in platform plumbing (renderer D3D->OpenGL/Warp3D,
  DSound->AHI/SoundSprocket, DInput->recoded InputMgr, DPlay->sockets, DLL loader, endian swaps,
  GCC/CW portability). The platform-neutral core (CServerMgr, CClientMgr, object/world/BSP, model,
  animation, physics, packet/protocol, console, REZ) would be near-original Monolith code. The OS4 tree
  (2019) adds a further port layer on top of the Amiga tree.

### 2.4 Provenance class and constraints
* Class if ever obtained: original first-party source as modified by a licensee (`ORIGINAL_LICENSEE_PORT_SOURCE`
  / seed only; same rule as all sibling material in GOALS section 4). Rights: Warner Bros. (Monolith IP)
  plus Hyperion's licence; Hyperion still sells the game. MagicSN mentioned no licence terms.
* Not contacted (out of scope for this worker). Any approach is an owner decision; nothing public
  suggests a release is planned.

### 2.5 Hyperion's public download surfaces (negative)
* Current Hyperion downloads folder 17 (Shogo): only `ShogoMAD_OS3_LauncherUpd.lha` (34,959 B, 2019-03-17).
* Wayback CDX of `hyperion-software.de` (371 URLs), `hyperion-software.com` (11,343),
  `hyperion-entertainment.com` (2,264), `hyperion-entertainment.biz` (1,793): archives captured are only
  Heretic II/SiN updates, MiniGL, `shogo_deutsch.lha` (404) and the 2004 `download/Downloads/games/shogo`
  index page; **no source, SDK or patch archive** for Shogo.
* Aminet: `ShogoDemo.lha`, `ShogoDemoUpd.lha` (held), `game/shoot/LauncherUpd.lha` (binary launcher
  fix by Hyperion, uploader ThomasF), `shogo_red_crs.lha`, `gametracker.lha`, `qstat-2.8_mos.lha`. No source.
* OS4Depot: only a game-icon pack. Steffen Häuser's GitHub (`SteffenHaeuser`, 32 public repos, 0 gists,
  no orgs; listed 2026-10-06): SDL2/SDL3 68k, MiniGL 68k, PiStorm3D, Warp3DPiStorm4, KeeperFX,
  hlsdk-portable, Heretic268k (issue tracker only, per its description), RetroArch issue repos,
  genealogy, forks (HPL1Engine, PowerslaveEX, sin-ex-game, snes9x-rr, amiga-gcc). **Nothing Shogo/LithTech**;
  code search `shogo` / `lithtech` restricted to the user: 0 hits. Precedent: his 2024 Heretic II 68k
  re-port for Hyperion shipped as a commercial binary, not source.
* GitHub accounts `hfrieden` (1 repo, profile README), `tfrieden`/`ThomasFrieden` (0 repos): nothing.

## 3. Lead 4: Shogo for BeOS (Be Inc. / Wildcard Design)
* Be Inc. press release 1999-09-07 (mirror: asleson.org `www.be.com/press/pressreleases/99-09-07_shogo.html`):
  developed and published by **Wildcard Design** (contact John Fehr), planned for 1999.
* Wayback `wcdesign.com/games/Shogo/index.html` (1999-11-28) and BeOS screenshots `screen2..6.jpg`
  (captured 2000-08-23); `progress.html` and `beosss.html` 404; downloads directory (`*.pkg`, `Doom192.zip`,
  CivCTP/EUS/Axia/Abuse updates) contains **no Shogo file** (CDX, 308 URLs).
* John Fehr's public CV lists porting Shogo MAD to BeOS among Wildcard's titles (no engine detail).
* Haiku forum thread "Eric's Ultimate Solitaire for BeOS (Wildcard Design)" (2022-06-11): a former
  customer relays that Fehr's software collection is gone. **[EVIDENCE: secondhand]** No Shogo BeOS
  binary or source on IA (search `beos shogo` = 0), BeBits mirrors or Haiku archives via web search.
* Conclusion: unreleased; likely lost; not actionable.

## 4. Lead 3: Monolith's own early Linux port
blood-wiki "Shogo Development": Blackman announced a Linux LithTech port (server first) in 1998-11,
reported it nearly finished in 1999-01; Hyperion took over Linux in 2000. Credits list "Jeremy Blackman"
under additional LithTech/Shogo engineering. Nothing public; any surviving code is inside lead 1 or
Monolith's archive. Slashdot/LCDB (2000-01-19/24) and GameSpot items only announce the Hyperion deal.

## 5. Other material encountered (not LT1 engine source)

### 5.1 `jmarshall23/Blood2` recreation -> `gitlab.com/icecoolduke-archives/blood2`
* Resolves the 404 entry in `online_projects_survey.md` A.1. GitLab project created 2026-09-24, commits by
  Justin Marshall dated 2026-06-15/16 ("x64 bit port", "Added Quake 2 Collision/PVS", "Switched movement to
  recast", raytraced shadows), 1,110 tree entries.
* Content: official B2 game source (`src/AppHeaders`, `ClientShellDLL`, `ObjectDLL`, `Shared`, `Misc/*.lib`,
  `Blood2Serv`) + a **new** host engine `src/Blood2/*.cpp` (Blood2Host, Blood2Renderer/VulkanRenderer,
  Blood2Physics, Blood2Network, Blood2OpenAL, Blood2Dat/Dtx/Abc loaders, Blood2PVS, Blood2Console),
  `WorldEditor/BspCompiler.cpp`, Recast/Detour, Dear ImGui, SPIR-V shaders. Modern C++17, written from
  scratch (Quake 2-style collision substituted).
* Class: `PORTABLE_NEW_IMPLEMENTATION` by a third party; **no ancestry** to the original engine, not a
  matching seed. At most a behavioural cross-check for file loaders (DAT/DTX/ABC) and a reference for how
  the original CShell/Object.lto can be hosted. No licence file seen at root.

### 5.2 Jupiter-generation repos not previously listed (all derived from the 2009 Jupiter EX release)
`no-lith/Jupiter`, `5hif7y/lithtech`, `Open-FoM/fom-emulator` (vendors `External/LithTech`),
`liquiddeath13/crossfire_base` (CrossFire, Jupiter-derived), `MatzeLoCal/NOLF2`, `branung/lithtech`
(fork of Katana-Steel, pushed 2026-10-06), GitLab `duron27/lithtech` (fork of Katana-Steel),
`Katana-Steel/lithtech` (GitLab mirror). Same generation as `jupiter_jsj2008`; nothing LT1.

### 5.3 Other negatives
* `KyodanCFG/ShogoFRESH` (MIT, 2026-08/10): C# launcher, configs, docs; no engine code.
* `BrandonW24/Shogo-VR` (2026-10): OpenXR bridge + game-side hooks + launcher; no engine code.
* IA `shogo-mad-dev-tools` (2026-06-12, `shogo_tools.zip` 3,774,581 B): DEdit/ModelEdit/LithRez 1.0 tools,
  same class as `lt-tools.zip`; IA `shogo-mad-src` = held `ShogoSource.zip`.
* IA `WINRAGE` ("MONOLITH Compound 3D demo", 1995 RAGE raycaster, WINRAGE.zip/DOSRAGE.zip): pre-DirectEngine,
  unrelated code base.
* Pyra handheld "Shogo demo" (ptitSeb, 2020-04-02): x86 Linux binaries under box86/gl4es, not a source port.

## 6. Evidence trail (so it is not repeated)

| venue | queries / method | result |
|---|---|---|
| amigaworld.net topic 45410 | all 12 pages downloaded, grepped `shogo`, `source`, `lithtech`, `monolith` | post #15 (MagicSN) + quote in #160; rest is Warp3D/PiStorm debate |
| amigans.net | Shogo OS4 release thread (post 114171) | OS4 port by Frank Menzel; no source talk |
| amigafrance.com `forums/topic/shogo` | read | platform/version history (PC 1998, BeOS 1999 [announced], Mac 2000, WarpOS 2001, OS4 2019, changelog 1.6-1.9); no source |
| EAB (eab.abime.net) | "heretic 2 and shogo not on hyperion website?" | blocked (Anubis); web-search snippets show no source discussion |
| hyperion-entertainment.com | Shogo news 278, downloads parent=17 | binaries / launcher only |
| Wayback CDX | hyperion-software.de/.com, hyperion-entertainment.com/.biz, wcdesign.com | section 2.5 / 3 |
| Aminet, OS4Depot | `shogo`, `lithtech` | section 2.5 |
| Internet Archive advancedsearch | `title:shogo` (64), `title:lithtech OR subject:lithtech` (35), `beos shogo` (0), `wildcard design beos` (2: civctpbeos, wabeos), `title:(heretic II) AND amiga`, `hyperion entertainment`; metadata of 11 Shogo items | retail ISOs/rips, scans, manuals, tools, game-source mirror; no engine source; no Amiga/OS4 Shogo item |
| GitHub | user `SteffenHaeuser` (repos, gists, orgs, public events, scoped code search); users hfrieden/tfrieden/ThomasFrieden/FrankMenzel/fmenzel; repo search `shogo`, `lithtech linux`, `lithtech amiga`, `shogo amiga`, `lithtech beos`, `directengine`, `blood2 engine`; code search `CServerMgr`, `LTClientDE`, `Eng_CPhysicsLT`, `Eng_LVideoMgr`, `sm_ProcessNagledPackets`, `ci_GetLobbyLaunchInfo`, `clientde_impl_sys`, `cis_DrawWarp`, `LTServerDE`, `ProcessNagledPackets`, `dsi_ConsoleOutput`, `MiniServ lithtech`, `"ServerDE" __amigaos4__`, `"ClientDE" WarpOS`, `ShogoLauncher`, `"LithTech" Warp3D`, `"Shogo" "__amigaos4__"`, `Shogo BeOS BApplication` + section 6.1 probe | only Jupiter-family hits (section 5.2) |
| Sourcegraph (public stream API) | `Eng_CPhysicsLT`, `LTClientDE`, `ProcessNagledPackets`, `file:MiniServ`, `ServerDE_Impl`, `file:streamsim`, `clientde_impl_sys`, `DirectEngine` + section 6.1 probe | only Jupiter/ltjs hits |
| GitLab / Codeberg project search | `shogo`, `lithtech`, `blood2`, `directengine` | section 5.1/5.2; Codeberg 0 |
| SourceForge | directory search + web search | nothing relevant (directory page returns no project links to scripts) |
| grep.app | API endpoint returned non-JSON; not usable from here | - |
| web search | the owner's query list (Hyperion/Linux/Amiga/OS4/Mac/BeOS/Frieden/Häuser/MagicSN/Wildcard/DirectEngine BeOS/`servermgr.cpp` "LithTech"/engine-source-leak) + Steam "Is there a Lithtech source port?" + blood-wiki (LithTech, Shogo Development, Source Ports list, Blood Source Campaign) | all agree: LT1.0 engine source never released; only Jupiter EX surfaced (2009) |
| Be / BeOS | Be press-release mirror, wcdesign.com Wayback, Haiku forum, Fehr CV | section 3 |
| held Linux ISO | listing of all 149 files | installer, data/bin tgz, docs, movie; no source |

### 6.1 LT1-only identifier probe [EVIDENCE]
Method: base names of the 4,133 named functions in the Mac retail PEF (`build/candidates/shogo_mac/symbols/
retail10_Shogo.tbnames.txt`) minus every identifier occurring in the held Jupiter (jsj2008), AVP2-Recon,
Johnson, NOLF2 and Shogo game source trees -> 1,561 LT1-only names (470 with engine module prefixes).
Ten were searched on GitHub code search and Sourcegraph: `lasm_StartVMachine`, `model_InterpolateDVertices`,
`ic_ReallyWriteCompressRotation`, `cm_UpdatePolyGrids`, `con_ColorrefToWord`,
`obj_RecurseAndAddObjectToLeaves`, `model_RecurseAndCreateTransforms`, `input_FlagsToHType`,
`cf_CloseUnsuccessful`, `lasm_PushGeneric`. **0 hits each**; positive control `ci_GetLobbyLaunchInfo`
(present in Jupiter) returns jsj2008/ltjs/NOLF2. Limits: GitHub code search covers default branches and
files < 384 KB; Sourcegraph indexes a subset of public repos; archives (zip/7z) inside repos are not searched.

## 7. Measurement step
Not run: no public implementation source was found, so there was nothing to download, `srcsim.py`,
compile or `deltaclass.py`. No files were added under `assets/external/`.

## 8. If anything changes (for the coordinator)
* If the Hyperion tree ever becomes available (owner-level decision; Warner/Hyperion rights), measure first
  with `scripts/srcsim.py` against Client.exe/Server.dll/d3d.ren/soft.ren, then classify per TU:
  platform-neutral core vs port layer, and map against the Mac PEF `__sinit_<file>_cpp` partition.
* Cheap residual binary lead: the OS4 1.9 build (paid) may be unstripped GCC ELF (hypothesis); only worth
  buying if the Mac PEF names prove insufficient for some subsystem.
