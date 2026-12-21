# Game source

Monolith released the source of the Blood II game modules in 1999. That source is in `src/game`. We did not reconstruct it: we
corrected it where the shipped 2.1 programs prove a difference, and it now builds programs whose code is identical to the originals.

| Module | Built from | Result against the original 2.1 and Nightmare Levels files |
|---|---|---|
| `CShell.dll` | `ClientShellDLL`, `Shared` | All first-party functions identical |
| `Object.lto` | `ObjectDLL`, `Shared` | All first-party functions identical |
| `Blood2sv.exe`, `B2NmSrv.exe` | `Blood2Serv` | All first-party functions identical |
| `CRes.dll` | `ClientRes` | File identical except for timestamps |

`scripts/measure.py` regenerates these results in `analysis/match_status.json`.

## Layout

`src/game` keeps the released directory names, because the released project files use them. Two directories of the release are
not repeated there. The projects see them as `..\AppHeaders` and `..\Misc`:

| Released directory | In this repository |
|---|---|
| `AppHeaders` | `src/engine/public`, shared with the engine. Two source files that only the game compiles stay in `src/game/AppHeaders` |
| `Misc/*.h` | `src/libraries`, shared with the engine and the renderers. `server_interface.h` stays in `src/game/Misc` |
| `Misc/*.lib` | `StdLith.lib` and `GameSpyMgr.lib` are in `src/libraries`. `BareList.lib` and `LTGUIMgr.lib` are not included, because the build makes them from source |

`python scripts/mktree.py` puts these together in `build/src/game` in the released layout, in about a second, and the historical
builds run there. A build with its own project files can use the directories under `src/` directly.

`EULA.txt` and `Readme.txt` are Monolith's and apply to this code: see [licensing.md](licensing.md). Left out are `softdib.ren`
(a renderer binary) and three workspace files of the original development tools (`CoolServ.ncb`, `CoolServ.opt`, `vssver.scc`).

## Base game and expansion

There is one source tree. Nightmare Levels is the `Release AddOn` configuration of the same projects:
`python scripts/build.py object "Release AddOn"`.

## Changes from the released source

All other files are byte-identical to the release. `recon/provenance.json` holds the hash of every released file.

| Change | Files | Evidence |
|---|---|---|
| `_DeleteAndDestroyArray` deletes without a null test | `src/libraries/stdlith/game/Dynarray.h` | The released header is newer than the one the shipped programs were built with. `Client.exe` 2.1 RVA 0xb000 (32 bytes) calls `delete []` and clears the pointer unconditionally |
| `Insert` has no range check and stores the item once, after the count is raised | the same header | `Client.exe` 2.1 RVA 0x21280 (208 bytes) and 0x102c0 (192 bytes). An index beyond the end is not rejected; that is the original behaviour |
| `Misc` is no longer in the compiler's include path, so `<memory.h>` finds the C runtime header | `ObjectDLL/ObjectDLL.dsp`, `ClientShellDLL/ClientShellDLL.dsp` | The released path picks LithTech's allocator header `Misc/Memory.h` instead. `Object.lto` calls the size-first `Grow` form at RVA 0x91790 (expansion 0x96f40), which only the C runtime header gives. In `CShell.dll` it restores the order of the `SFXMgr.cpp` constructors (RVAs 0x437f0, 0x438a0, 0x43900). The project files keep `AppHeaders` and `Shared` only in their retained expansion flags |
| Includes of `Misc` headers name the directory | `Shared/TeamMgr.h`, 15 files in `ClientShellDLL` | Follows from the row above. The relative spelling is ours; the developers' real include path is unknown |
| The soccer options dialog copies the goal settings, not the capture-the-flag settings | `Blood2Serv/NetStart.cpp` | Both original server programs load the addresses that the dialog stored (RVAs 0x88a8 and 0x88cb; expansion 0x8958 and 0x897b). The path without a dialog uses the same variables |

## Changing the game source

Edit `src/game` in a private copy and write the difference as a patch: a line that starts with `Evidence:`, then the output of
`git diff --relative=src/game`. `python scripts/gate.py PATCH` makes three clean builds of all eight programs and compares them
with the originals. `--promote` writes the accepted files to `src/game`, and it refuses any loss.

Headers under `src/engine/public` and `src/libraries` belong to the engine as well, so they change through `promote.py`. That gate
also builds the game modules when such a header changes, and it refuses if a linked game program differs.
