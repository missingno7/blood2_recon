# Related sources: what we hold and what is left in them

State: 2026-12-22, commit 197590f04. The rows are in [source_inventory.tsv](../../recon/knowledge/source_inventory.tsv). This page replaces no
evidence note; it re-checks the October to December 2026 surveys against the files on disk. The internet was not searched.

## How to read the table

One row is one source or one binary set. `local_place` is relative to the repository. Hashes are the first 16 digits of
SHA-256; a source tree has its file count. `exhausted`: `yes` = nothing more is expected for reconstruction, `partly` = a
named use is still open, `no` = not examined or not held.

**Content search** is new in this inventory. Every function of the 2.1 images with at least 24 bytes was taken from
`recon/state`, its absolute addresses and outgoing call targets were masked, and the result was searched in the code sections of
each other binary. 3,842 functions (1,066,883 bytes) could be tested; a control of unrelated libraries matched none. A hit means
the same instruction shape, not proven identity: two small wrappers that differ only in the call target look equal. A miss can be
one changed byte. `ima.dll`, `softsnd.dll` and short functions are weighted the same as the rest.

| Set | Functions present | Bytes |
|---|---:|---:|
| Blood II 2.0 | 3,727 | 994,128 |
| Shogo releases 1.0 to 2.2.14, together | 2,849 | 479,077 |
| Shogo 2.2.14 alone | 2,057 | 322,675 |
| LithTech SDK 24.2a | 2,172 | 286,692 |
| Blood II retail 1.0 / demo | 1,277 / 969 | 149,160 / 115,282 |
| TNN / Sanity / KISS PC (VC6) | 1,187 / 712 / 580 | 87,328 / 45,868 / 39,791 |

## New against the older surveys

* Shogo 2.2.14 `soft.ren` holds all 225 testable `soft.ren` functions, and its `ima.dll` all 58. The older passes compared only
  `softdib.ren` with it.
* The `d3d.ren` and `soft.ren` code of Blood II 2.0 holds every testable 2.1 renderer function. The 2.0 to 2.1 change is in
  Client.exe (83 functions not found in 2.0) and Server.dll (32).
* The Shogo Mac build names source files that our tree does not have, among them renderer units (`drawmodel.cpp`,
  `drawpanningskypoly.cpp`, `lm_singlepass.cpp`, `lm_dualpass.cpp`, `lightmap_page.cpp`, `tagnodes.cpp`, `drawlight.cpp`).
* 13 structure sizes of the third-party LT1 renderer study, now on disk, agree with ours.
* The newer AVP2-Reconstructed clone has a CC0 licence file; the old survey says it has none.
* `assets/external/gh_fear_sdk` is in no survey and has no provenance record.

Old "no match" and "nothing useful" statements were about names. They still hold for Sanity, KISS, TNN and Sudden Attack.
They do not hold for code content of the Shogo releases.

## Order of trust

The original binaries are the only immutable evidence. Everything below is interpretation and can be corrected.

| Question | Order, strongest first |
|---|---|
| Behaviour | 1. Blood II 2.1 bytes and traces of the unmodified game. 2. Other shipping Blood II builds and SDK 24.2a. 3. Shogo releases. 4. Later engines |
| Code shape | 1. 2.1 bytes (strict match). 2. Debug builds of the same engine (Shogo 2.2 server, SoftSnd, 1998 developer pack). 3. Sibling releases from the same compiler. 4. Linux and Mac builds (call order, constants). 5. Jupiter, AVP2-Reconstructed |
| Names | 1. Text in the 2.1 files (error names, imports, exports). 2. Released headers and libraries. 3. Assertions and paths of debug builds. 4. Linux and Mac symbols, with content evidence for the pair. 5. Later source. 6. Own names, marked as such |
| Types and layouts | 1. Released headers. 2. Layouts forced by 2.1 code and measured with the original compilers. 3. Debug assertions and parameter types of the symbol builds. 4. Later source and third-party studies |

## Excluded, and why

* Sudden Attack tree: leaked commercial source. Measured as adding nothing beyond Jupiter and AVP2. Evidence only, no file is
  based on it. The few names, macros and short pieces that follow it are disclosed in [licensing.md](../licensing.md). Its row stays so that it is not mined again.
* Developer dumps of later titles, warez images, unlicensed re-uploads: not downloaded.
* The private Hyperion port tree: not held. Asking for it is an owner decision.
* Jupiter is not excluded, but its licence statement is uncertain (`docs/licensing.md`).
* No text of other projects is copied into this inventory.

## Remaining opportunities, ranked

1. **Debug assertions.** Done on 2026-12-23. 36 identifiers of the assertions were not in `src` when the campaign started. 25 are
   in it now; 11 belong to debug helpers, model editing or tools that Blood II does not contain.
2. **Mac renderer file names.** Done as far as possible on 2026-12-23. `tagnodes.cpp`, `drawlight.cpp`, `lm_singlepass.cpp` and
   `drawparticles.cpp` have their names, and `drawlinesystem.cpp`, `drawpolygrid.cpp`, `drawworldmodel.cpp` those of Jupiter and AVP2.
   Open: `d3d_lightmap_pages.cpp` (`lightmap_page.cpp`) and `d3d_sky.cpp` (`drawsky.cpp`). The gate reads a rename as a deleted and a
   new file, and refuses a new file with their Windows header or non-empty macro.
3. **Shogo 2.2.14 as a twin for `soft.ren`.** Next step: run our built `soft.ren` in an isolated Shogo 2.2 install and capture one
   scene with both renderers.
4. **Linux and Mac methods without a namesake.** The 34 Linux symbols on `Model` were reviewed on 2026-12-23: only
   `Model::NumNodes` fits, as an inline accessor of a count that our code reads directly. The others belong to model editing or to code
   paths of Shogo. The Mac build calls
   inline members out of line. All 162 places where a paired function of ours did not use the accessor were tried on 2026-12-23: 38 use it
   now, the others are in `findings.tsv` (region `mac-accessors`) with the reason.
5. **Debug types in LT2 libraries** (NOLF and AVP2 debug `StdLith.lib`). Done: the types are in a separate debug file that was never
   shipped, and every member name in the libraries is already in `src`.
6. **Debug readers.** Done on 2026-12-23. The 252 assertions of the Shogo alpha `SoftSnd.dll` stand in our driver source with the same
   text and number per file. `ima.dll` and `cdaudio.dll` of 1998 hold only those of the Microsoft library; `DirectExport.dll` holds
   those of the model tools.
7. **Third-party renderer study.** Next step: compare its `BaseObject` and camera offsets with our object views.
8. **Version record.** Next step: write one table with the first and last build that holds each function, from the content search.
9. **Shogo 2.1 source and tool packages** still packed. Next step: unpack in a new empty directory and diff the headers.
10. **Housekeeping.** `gh_fear_sdk` needs a provenance record or removal (owner). `Launch.dll` needs a scope decision.
11. **Acquisition only** (owner decision, no internet used here): the publisher FTP backup, demo build 109, the Hyperion tree.

## File boundaries from the Shogo ports

Two symbols of the compilers give the original split into source files. Nothing else in our evidence is this direct.

* **Linux (GCC 2.95).** Every object ends with a local symbol `Letext` in `.text`. The functions between two such marks come from one
  source file. `server.dll`, `glx.ren` and `soft.ren` have them.
* **Mac (CodeWarrior).** A file with static constructors has a function `__sinit_<file name>_cpp`. It gives the original name of the file.
  141 names are in the retail program, most of them game code. Files without static constructors have no such function.

Found on 2026-12-23 with these marks. All rows are in `src`.

| Original file | Before | Evidence |
|---|---|---|
| `C_Util.cpp` holds `cm_UpdateSpriteSurfaces` | own file `cobject_wave.cpp`, function named `UpdateAnimations` | Mac function order and name; address between two functions of `C_Util.cpp` |
| `DE_NODES.cpp` holds only the two leaf markers `NODE_IN` and `NODE_OUT` | part of `de_objects.cpp` | Linux file with one initializer keyed to `NODE_IN`; Mac `__sinit_DE_NODES_cpp` |
| `DebugOut`, `ServerIntersectSegment` and `CServerEvent::DecrementRefCount` each stand alone in a file | end of `de_objects.cpp`, end of `s_concommand.cpp`, start of `ServerMgr.cpp` | Linux files with one function each; Jupiter names `debugging.cpp`, `s_intersect.cpp` and `serverevent.cpp` |
| `model_ops.cpp` starts at `model_DestroyNode` | most of it in `model_load.cpp` | Linux mark between `model_Destroy` and `model_DestroyNode`; `glx.ren` has the second file without the loader |

The link order of Client.exe and Server.dll confirms each of them: the original objects stand in alphabetical order, and every new file
fits between its neighbours.

The compiler numbers all declarations of a file, so a function in the wrong file can change the code of its neighbours. With the
original division, `de_objects.cpp` and `model_ops.cpp` are exact without the private type copies they needed before.

**Not every boundary of Shogo holds for Blood II.** In Shogo's `glx.ren` the functions of `lm_singlepass.cpp` and
`d3d_worldpoly_singlepass.cpp` stand between the same two marks. We merged them on 2026-12-23 and compiled the result. In the retail
`d3d.ren`, `r_DrawLMPolies` calls the normal start of `r_DrawLMPoly`. In one file, the interprocedural optimisation of the Intel
compiler (`-Qip`) gives `r_DrawLMPoly` a second, private entry for this call, and both functions change. Without `-Qip`, other
functions change as well. Four orders of the headers and helpers gave the same result. So the two files stay separate, and the
name `d3d_worldpoly_singlepass.cpp` is ours. The SDK 24.2a renderer is exact with either division.

## Limits of this inventory

* The content search compared whole code sections; it did not align function boundaries or report near matches.
* Name counts test whether an identifier occurs anywhere in `src`, so they understate missing class members with common names.
* The Shogo debug server has no symbols, so "names not taken over" can only be counted from its strings and assertions.
* Archive contents that were never unpacked (Shogo 2.1 source, tool packages, AVP2 and NOLF libraries) were not opened again.
  Their rows rest on the older surveys where `examined` says so.
