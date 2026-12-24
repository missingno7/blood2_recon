# Source restoration campaign

Goal: source that is as close as the evidence allows to what Monolith wrote: right names, right types, understood fields, natural code.
Every byte proof stays. It started on 2026-12-22 from commit e9e842c46, when every first-party function matched. The port to SDL3 has not
started. [CHECKLIST.md](CHECKLIST.md) holds the audit items that must be answered before the end.

Since the evening of 2026-12-22 the campaign covers the complete linked programs. Matching functions prove each function by itself; two of
them can still use different variables for the same original memory. So every difference between a finished program and its original is a
question to the source, and the answer comes from the evidence: original symbols first, then related source.

## How the work runs

1. A worker gets one region and a private workspace (`python tools/restore/restore.py new DIR`) and follows [WORKER.md](WORKER.md).
2. The supervisor reads the findings, checks the doubtful ones against the evidence, combines the workspaces and publishes through
   `scripts/agent/promote.py`. Findings go to `recon/knowledge/semantics/findings.tsv`, also those that could not be applied.
3. A reviewer who did not write the change challenges names and mappings.

## Data

| File | Content | Made by |
|---|---|---|
| `recon/knowledge/semantics/functions.tsv` | counterpart of each function in Shogo (Linux, Mac, debug), Jupiter and AVP2-Reconstructed, with evidence and conflicts | `scripts/correspondence.py build` |
| `recon/knowledge/semantics/types.tsv` | offset, size and declaration of every member in every view, measured with the original compilers | `scripts/type_layouts.py build` |
| `recon/knowledge/semantics/views.tsv` | which view describes which native type | reviewed by hand |
| `recon/knowledge/semantics/canonical.tsv` | the reviewed name, type, offset and size of the members of the main types, and the views that show them | reviewed by hand, checked by `scripts/type_layouts.py canonical --check` |
| `recon/knowledge/semantics/opaque_views.tsv` | members that a view leaves untyped or incomplete, with the reason | the same |
| `recon/knowledge/semantics/findings.tsv` | what was learned, its evidence, and whether the source has it | workers, reviewed |
| `recon/knowledge/semantics/file_names.tsv` | the original name of each source file as far as known, its strength and evidence, and whether the file has it | reviewed by hand |
| `recon/knowledge/semantics/original_assertions.txt` | assertions of debug builds: original members, locals, files, lines | `tools/restore/asserts.py` |
| `recon/knowledge/source_inventory.tsv` | every related source and binary: relation, strengths, limits, what is still open | reviewed by hand |
| `recon/baselines/2026-12-22-before-restoration.json.gz` | everything the verifier accepted before the campaign | `scripts/baseline.py` |

## Workers

The first trial compared two models on the same region (networking) and three more regions. Both kept every match. Claude Sonnet 5.6 was
the better finder: the assertions of the debug builds, with original member names, were its discovery, and it merged duplicate structures
boldly. GPT-6.2 Sol (medium) explained fields and packet flow better and recorded more negative results. Mistakes of the trial, now
caught by tools: original names or comments replaced by own ones (`tools/restore/words.py`), invented constants without a mark, one lost
match hidden in a compiler copy (`restore.py check`). Both models work on the campaign; the supervisor reviews every diff.

## Progress

| Step | Content |
|---|---|
| 1 | Physics, collision and networking: block table members named, movement state from Jupiter, queues and packet flags explained |
| 2 | Direct3D textures and lightmaps: four private copies of structures replaced by shared headers, `LMPoly` was the known `WorldPoly_t`, a console variable has its original name again |
| 3 | Core, audio, world, server, models and networking (second round): member names from the assertions of debug builds, one description per model field, packet and world structures explained, swapped world pointers and a wrong angle constant of the software sound driver corrected; `LocalDriver.cpp` under the reviewed whole-file optimization rule |
| 4 | `GameSpyMgr.lib` is built from source, so no program links a prebuilt Monolith library; inventory of all related sources (`source_inventory.md`) and of portability assumptions (`docs/portability.md`) |
| 5 | Whole images: `scripts/imageproof.py` accounts for every byte of the six linked programs; mutation tests show that it notices changes |
| 6 | Original file split and order: variables show the owner and order of definitions, 17 Direct3D units joined into seven original files; `d3d.ren` has the original number of objects |
| 7 | Functions that nothing calls, found by the constants and variables they left behind: `r_RasterizePoly2`, `Math::ATan2`, `Eul_FromHMatrix` |
| 8 | All 64 open renderer findings decided again; the shared renderer helpers stand once, under Shogo's names; 54 more engine members named |
| 9 | All types compared with the reviewed list, no difference left; Intel compiles no longer depend on the folder (`docs/toolchain.md`) |
| 10 | Original file names: a table with the evidence for all 226 C++ files (`file_names.tsv`); nine units renamed, among them `tagnodes.cpp` and `model_load.cpp`, both named by the Shogo Mac build |
| 11 | Accessors: the call lists of the Mac build show which small member functions the original called; 38 places use them again |
| 12 | Comments say what a reader needs, in 334 files; the research history is in `recon/knowledge/source_notes`. Clip planes have the names of the released Jupiter source |
| 13 | Faults of the original programs that the source keeps, 25 places (`recon/knowledge/original_defects.md`) |
| 14 | Original engine files restored as in Shogo: `model_load.cpp`, `model_ops.cpp`, `C_Util.cpp`, `de_nodes.cpp`, `debugging.cpp`, `s_intersect.cpp` and `serverevent.cpp`, with the shared types in place of private copies |
| 15 | Data that no code uses, found in the unexplained bytes: the DirectPlay identifiers, the unused variables of `3d_ops.cpp`, the triangle index tables of the software renderer |
| 16 | The renderers compile the engine's own `intersect_line.cpp`, as the original did, and use the engine's model types; three private copies are gone |
| 17 | One `visit_pvs.cpp` for the server, the client and both renderers. The statements and locals of Shogo's unoptimized Linux server made the exact form possible that earlier attempts missed |
| 18 | Every server and driver function compiled without optimization and compared with Monolith's own debug builds, statement by statement (`tools/restore/odcompare.py`). 1,526 of 2,097 functions of Server.dll have the same statements as the debug server of Shogo 2.2, 218 of 341 in softsnd.dll and 93 of 149 in ima.dll. The rest differ by the version of the engine, or a change there would lose a match |
| 19 | Shared headers: packet and change flag constants, file codes, internal object flags and the checked conversions of `objectmgr.h` stand once. One name for each packet, where files had several. The reason why each remaining declaration is local was measured again |
| 20 | Order and include lists of the engine files: the server files have their functions in the original order, data marks in the programs show which files include the quaternion header, the server headers are complete and two header switches are gone. `client_ticks.cpp`, `C_Net.cpp` and `client_intersect.cpp` are separate files again |
| 21 | File borders of the software renderer: no file is interrupted by another one any more. `soft_extra.cpp` is gone, its functions are in `soft_device.cpp` and `soft_draw.cpp` |

`python scripts/semantic_debt.py --since e9e842c46` shows the counts before and now, `python tools/restore/findings.py summary` the findings.
