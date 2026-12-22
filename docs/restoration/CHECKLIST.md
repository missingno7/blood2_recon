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

## Items

| # | Item | Belongs to | Status | Work area | Evidence and result | Left to do |
|---|---|---|---|---|---|---|
| 1a | Same type name, different definitions: list every case (AnimKeyFrame_t 0x2c and 0x20 bytes; Model_t, ModelAnim_t, AnimTracker_t) | H | running | types | Every unit measured with its own compiler: 632 types, 71 with more than one definition in one program (22 differ in size, 22 in layout, 27 only in names): `python scripts/type_layouts.py odr` | unify or explain each |
| 1b | LatentPacket changes with `__NETMGR_DRIVER_CALLS__` | H | open | types | | |
| 1c | Canonical layout description for types that must stay split | H+P | open | types | | |
| 2a | Which linked function copies are proven, not only which native functions | H | running | link integrity | scripts/linkcheck.py compares every linked copy. Finding was right: the gate checks only the listed discarded copies. WriteType(unsigned long) in Client.exe and d3d_ClipPolygon in d3d.ren are linked from an object whose copy is not exact, although an exact copy exists | link order of the original |
| 2b | Global data, initialised data, vtables, function tables compared in the linked programs | H | running | link integrity | Two wrong values found that function matching cannot see: the console variable DynamicLight was renamed by mistake in commit e9e842c46, and the angle constant of softsnd.dll is 180.0f / 3.14159f, not 57.29578f | fix both; classify the open data units |
| 2c | Static constructors, destructors and their order | H | running | link integrity | Order equal in Client.exe, Server.dll, softsnd.dll and ima.dll; three constructors of d3d.ren in another order | object order of d3d.ren |
| 2d | Imports, exports, cross-module interfaces | H | running | link integrity | Import sets, export names and ordinals equal in all five programs | vtable and table signatures between modules |
| 2e | Missing or unexpected first-party code and data in the linked programs | H | running | link integrity | Resources (icon, version, dialogs) missing in Client.exe, Server.dll, d3d.ren | resource sources; unidentified units |
| 3a | Link soft.ren from source and compare it with the original | H | running | soft.ren link | All 58 objects compile. The link stops at 5 duplicate and 71 missing symbols: declarations with another type or without the owning unit | right owners |
| 3b | Run soft.ren with the reconstructed engine | H | open | runtime | | |
| 3c | soft.ren in the normal build and in the checks | H | open | soft.ren link | | |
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
| 8a | One reproducible, verified historical build kept as reference | H | open | runtime | | |
| 8b | Start, play, save and load in the reconstructed game; saves of the original load and the reverse | H | open | runtime | | |
| 8c | The same for Nightmare Levels | H | open | runtime | | |
| 8d | Both renderers | H | open | runtime | | |
| 8e | List of later test ideas, cheap fixtures kept | P | open | runtime | | |
| 9a | README, STATUS, cleanup_status, GOALS, architecture, build text agree with the present state | H | open | documents | | |
| 9b | Metrics kept apart: matching, source, prebuilt code, linked programs, runtime, base game, expansion, resources, launcher and setup | H | open | documents | | |
| 9c | README game total counts only the base game | H | done | measurement | Confirmed. README shows both editions apart: 1,327,843 and 1,367,358 bytes, all exact |  |
| 10 | Independent final review of this list | H | open | supervisor | | |
| 11 | `LocalDriver.cpp` cannot be edited: its `#pragma optimize("", off)` spans several functions and the gate accepts an evidence record only for one function | H | done | owner | Owner approved reviewed whole-file optimization settings (2026-12-22). The gate has the record kind optimize-unit with tests for legitimate and refused overrides; first cases LocalDriver.cpp and FullIntersectLine.cpp, evidence in docs/unit_optimization.md; the new names are published |  |
