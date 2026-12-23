# Closure and integrity checklist

What has to be answered before the historical reconstruction is called complete. The findings come from an independent review of the
repository (2026-12-22) and are claims to verify, not facts. Update the row when something changes; never delete one. The campaign itself
is described in [CAMPAIGN.md](CAMPAIGN.md).

Status: `open`, `running`, `done`, `deferred` (with the reason), `rejected` (the finding was wrong, with the evidence).
Belongs to: `H` historical reconstruction, `P` future port, `H+P` both.

## Decisions of the owner

- The SDL3 port does not start during this campaign.
- Runtime testing stays small in this phase (owner, 2026-12-22): linked-program integrity, global data, vtables and initialisation, running
  the complete historical build, representative play, save and load against the original, base game and Nightmare Levels, both renderers
  where feasible. Keep one reproducible verified historical build as the reference for later. Deterministic replay, per-tick comparison,
  mathematical regression suites and framebuffer comparison wait until the port begins. Write down useful test ideas and keep cheap fixtures.
- No matching rule is relaxed. The policy for copies that the linker discards stays as it is.

- Runtime testing stops here (owner, 2026-12-22, later the same day). The results are in rows 3b and 8a to 8d; one small smoke test
  follows at the very end. The effort goes into static proof of the complete linked programs and into the source.
- The proof and the source work belong together (owner, 2026-12-22): every repair rests on existing evidence, first of all original symbols
  and related source, and leaves the code better and cleaner. A repair that removes something invented is preferred.

## Items

| # | Item | Belongs to | Status | Work area | Evidence and result | Left to do |
|---|---|---|---|---|---|---|
| 1a | Same type name, different definitions: list every case (AnimKeyFrame_t 0x2c and 0x20 bytes; Model_t, ModelAnim_t, AnimTracker_t) | H | running | types | Every unit measured with its own compiler: 71 types had more than one definition in one program. All differences in size, layout and member names are resolved since edb19ce4e (`type_layouts.py odr`) | the hidden cases of row 14 |
| 1b | LatentPacket changes with `__NETMGR_DRIVER_CALLS__` | H | open | types | | |
| 1c | Canonical layout description for types that must stay split | H+P | open | types | | |
| 2a | Which linked function copies are proven, not only which native functions | H | running | link integrity | scripts/linkcheck.py compares every linked copy. Finding was right: the gate checks only the listed discarded copies. The linker files `scripts/link/*.order` now choose the original order of the units | proof levels of row 12 |
| 2b | Global data, initialised data, vtables, function tables compared in the linked programs | H | running | link integrity | Values and pointers compared; two wrong values found and fixed (console variable DynamicLight, angle constant of softsnd.dll 180.0f / 3.14159f). Two further checks on 2026-12-22, for what function matching cannot see: one original address must be one variable of ours, and no variable may cover another. 1,752 variables: one real overlap (soft.ren `g_CurrentTexture`, 8 bytes in Shogo, had two invented members on top of `g_uMul` and `g_vMul`) and one invented variable (`g_EmptyString` is the shared literal `""`) | the literal still costs matches in six client units (row 16); make the checks permanent (row 12) |
| 2c | Static constructors, destructors and their order | H | running | link integrity | Order equal in Client.exe, Server.dll, softsnd.dll and ima.dll; three constructors of d3d.ren in another order | object order of d3d.ren |
| 2d | Imports, exports, cross-module interfaces | H | running | link integrity | Import sets, export names and ordinals equal in all five programs | vtable and table signatures between modules |
| 2e | Missing or unexpected first-party code and data in the linked programs | H | running | link integrity | Resources (icon, version, dialogs) missing in Client.exe, Server.dll, d3d.ren | resource sources; unidentified units |
| 3a | Link soft.ren from source and compare it with the original | H | done | soft.ren link | Links from the main source since 2026-12-22, after the declarations got their right types and owners; what still differs is in row 12 and 13 | |
| 3b | Run soft.ren with the reconstructed engine | H | done | runtime | 2026-12-22: our soft.ren starts with our engine, shows the menu and the first level. Posters appeared in one flat colour: the overlap of row 2b. The original and ours crash alike, at the same place, with the console settings of the test installation, so it runs with defaults.cfg. After the repair of row 2b the posters show their texture | |
| 3c | soft.ren in the normal build and in the checks | H | done | soft.ren link | `python scripts/build_all.py` builds all 14 programs, soft.ren included | |
| 4a | measure.py `--only` mixes old results with new hashes and times | H | done | measurement | Confirmed and fixed, `docs/restoration/audits/measurement.md`: each target records its sources, toolchain and time; mixed, stale or old rows are not totalled |  |
| 4b | BUILD_FAILED does not give a failing exit status | H | done | measurement | Confirmed and fixed, `docs/restoration/audits/measurement.md`: exit status 1 |  |
| 4c | Completion decided from a rounded percentage | H | done | measurement | Confirmed and fixed, `docs/restoration/audits/measurement.md`: exact counts decide; an incomplete value never shows as 100 % |  |
| 4d | Regression tests for 4a to 4c | H | done | measurement | `scripts/test_measure.py` |  |
| 5a | Does StdLith.lib contribute anything to the 2.x game modules | H | done | libraries | Right: StdLith.lib of the released source gives nothing to any program. Removed from the build; all eight game modules stay equal. docs/restoration/audits/prebuilt-libraries.md |  |
| 5b | GameSpyMgr.lib and any other prebuilt first-party library: functions and bytes | H | done | libraries | GameSpyMgr.lib was the only one: 31 functions, 5,534 bytes in Blood2Sv.exe, 32 and 5,550 in B2NmSrv.exe. Now 0 |  |
| 5c | Build the remaining first-party libraries from source | H | done | libraries | src/libraries/gamespy/GameSpyMgr.cpp and gsutils.cpp: all 42 code and 31 data sections equal to the library, both servers unchanged |  |
| 6a | `ours_unknown04` in model_construct.cpp is `m_AnimLength` | H | running | models | servermgr_lt1.h, S_Net.cpp and shellnet.cpp know it | |
| 6b | Same field known in one file and unknown in another, everywhere | H | running | types | `python scripts/type_layouts.py gaps` lists them | the region workers use the list |
| 7 | Inventory of historical C++ and floating point assumptions (aliasing, alignment, pointer size, shifts, evaluation order, x87, serialised layouts) | P | done | port notes | docs/portability.md (155 places by class: pointer size, serialised formats, uninitialised reads, buffer limits, x87, ABI, Win32) and the same rows in recon/knowledge/semantics/portability.tsv; three strong claims checked against the source by the supervisor |  |
| 8a | One reproducible, verified historical build kept as reference | H | done | runtime | Row 19: docs/historical_build.md, BUILD.json with revisions and hashes |  |
| 8b | Start, play, save and load in the reconstructed game; saves of the original load and the reverse | H | done | runtime | 2026-12-22, d3d.ren: a new game with our Client.exe, Server.dll and d3d.ren is equal to the control run of the original; a save made by ours loads in the original and the reverse (82 of 82 objects, same life cycle) | |
| 8c | The same for Nightmare Levels | H | done | runtime | 2026-12-22: Nightmare Levels starts and plays the same (32 of 32 objects). The dedicated server on BB_BLOODARENA has the same state with either Server.dll | |
| 8d | Both renderers | H | done | runtime | d3d.ren as in 8b; soft.ren as in 3b | |
| 8e | List of later test ideas, cheap fixtures kept | P | open | runtime | | |
| 9a | README, STATUS, cleanup_status, GOALS, architecture, build text agree with the present state | H | open | documents | | |
| 9b | Metrics kept apart: matching, source, prebuilt code, linked programs, runtime, base game, expansion, resources, launcher and setup | H | open | documents | | |
| 9c | README game total counts only the base game | H | done | measurement | Confirmed. README shows both editions apart: 1,327,843 and 1,367,358 bytes, all exact |  |
| 10 | Independent final review of this list | H | open | supervisor | | |
| 11 | `LocalDriver.cpp` cannot be edited: its `#pragma optimize("", off)` spans several functions and the gate accepts an evidence record only for one function | H | done | owner | Owner approved reviewed whole-file optimization settings (2026-12-22). The gate has the record kind optimize-unit with tests for legitimate and refused overrides; first cases LocalDriver.cpp and FullIntersectLine.cpp, evidence in docs/unit_optimization.md; the new names are published |  |
| 12 | Whole-image verification: every byte of both images has an owner and a class, both directions, one level per module (FUNCTION_STRICT to IMAGE_BIT_EXACT), with mutation tests | H | running | whole image | scripts/imageproof.py, tools/restore/mutate_image.py, docs/restoration/audits/whole_image.md: all six programs compared in the main repository on 2026-12-23, level FUNCTION_STRICT; 240 altered places all noticed | the unexplained bytes, by cause in findings.tsv |
| 13 | Original link layout, smallest programs first (ima.dll, softsnd.dll), with the original linker | H | running | link layout | docs/restoration/audits/link_layout.md: order of all units recovered from addresses, 17 Direct3D units joined into seven original files, object counts of the Rich record: d3d.ren, softsnd.dll and ima.dll equal, soft.ren 275 of 276, Server.dll 419 of 426, Client.exe 492 of 507 | the missing objects; the original linker build 7287 is not available |
| 14 | Type checks: equal text that hides another size, skipped members, silent failures, the same type in different programs, canonical layouts | H | done | types | `scripts/type_layouts.py`: 435 configurations, callbacks included, no silent failure; 50 of 639 records cannot be measured and are listed; `odr` compares programs, `canonical --check` compares every view with canonical.tsv: no difference on 2026-12-23; opaque_views.tsv lists 183 members that stay untyped or incomplete, each with its reason, and the check refuses an entry that is wrong or no longer needed | |
| 15 | Declarations repeated in single files instead of coming from their header | H | running | headers | 158 removed in the workspace, none lost | the rest with a measured reason |
| 16 | Every open finding of findings.tsv tried again with the present types and names | H | done | source | 2026-12-23: engine and driver findings in 747b3d35e, all 64 open renderer findings in 9d2c08686; every row now has its present reason in findings.tsv |  |
| 17 | Remaining historical evidence used (source_inventory.tsv, column "open") | H | open | evidence | | |
| 18 | Second source quality pass over all files | H | running | source | client, server, core, audio, d3d model and d3d world done; second round over the renderer (shared helpers stand once) and the engine types (54 members named) on 2026-12-23 | |
| 19 | One documented historical build of all programs with revisions, hashes and maps, including soft.ren, resources and DE_Msg.dll | H | done | build | docs/historical_build.md; `build_all.py` writes BUILD.json, `historical_build.py` compares. 15 programs; 7 files equal the originals except time stamps (4 of them also the build number of the linker, 7287 is not available); both dedicated servers differ only in two members of NAFXCW.LIB | the engine, renderer and driver files (row 13) |
