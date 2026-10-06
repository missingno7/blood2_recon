# LithTech sibling evidence pass (2026-10)

Question: does any of these sources reduce the Blood II 2.1 runtime code that currently has to be
reconstructed without ancestry or context? Acquisition details and provenance:
`docs/external_material_survey.md` section 8, `analysis/external_material.json`.

## Method
- Binaries: `scripts/binsim.py` -- share of each 2.1 module's first-party code bytes (Microsoft
  library code excluded) lying in 10-instruction normalized windows that also occur in the candidate.
  Calibration: Blood II 2.0 98-99 %, SDK 24.2a 78 % (Client) / 86 % (Server), unrelated Miles/Smacker
  1-4 % (noise); the *same source* compiled with VC6 instead of VC5 reaches only 52 % (Object.lto), so
  ~50 % is the ceiling for VC6-built siblings.
- Then the decisive check: do the binaries carry *additional naming/debug evidence* (debug
  directories/PDBs, exports, RTTI, source paths, function-name strings absent from Blood II)?
- Source trees: `scripts/srcsim.py` -- share of each module's first-party strings explained by
  literals of the tree (Jupiter `jsj2008` baseline: Client 27 %, Server 25 %, d3d 27 %).

## Results

| source | kind / provenance | near-identity vs 2.1 (Client / Server / d3d) | extra naming / debug evidence | verdict |
|---|---|---|---|---|
| Ozymandias (LithTech Film Producer alpha, 10/1999) | engine binaries only, VC6; CC BY-NC-SA notice for Strange Company's content, no LithTech licence statement | 1.7 % / 3.2 % / 0.3 % (noise) | 25 new identifier-like strings; no debug data | **no reduction** |
| KISS: Psycho Circus demo (LT 1.5, 7/2000) + KPC Tools | demo + official tools, VC6 | 41 % / 10 % (server code is inside client.exe) / 0.5 % | PDB *path* only (no PDB); 39 new identifiers | ancestry snapshot only; **negligible reduction** |
| Sanity: Aiken's Artifact demo (LT 2.x, 7/2000) | demo, VC6 | 36 % / **48 %** / 3 % | no debug data; 23-58 new identifiers | strong ancestry (server near same-source ceiling) but no names -> **negligible reduction** now; candidate bridge for later LT2-era correspondence |
| TNN Outdoors Pro Hunter 2 (LT1, 9/1999) | retail only (no demo/patch exists) -- **not obtained** | - | - | see decision below |
| Katana-Steel/lithtech, bibendovsky/ltjs, no-lith/Jupiter, MatzeLoCal/NOLF2 | Jupiter Ex Build 69 derivatives; claimed GPL, unverified | source: Client 27-33 %, Server 24-30 %, d3d 27-35 % (vs jsj2008 27/25/27 %) | small increments from tools (`shared/engine/dsys_interface.cpp`, `DEdit/draw/draw_d3d.cpp`: 10 d3d.ren strings) | **marginal** (renderer string hints only) |
| pylt (CMU, 2001) | documentation only; no source archive survives | - | describes an embedded-Python server shell API | **no reduction** |

## Answer
None of these sources materially reduces the blind remainder: there is no engine source of the LT1
generation, and the LT1.5/2.x binaries (KISS, Sanity) are VC6 builds without symbols or debug data,
so their (real) ancestry adds version snapshots rather than names, types or source. Recorded as
evidence; the atlas is **not** updated with them.

What did reduce it in the same session was evidence *inside* Blood II itself: reconstructing
`DE\win\bindmgr.cpp` exactly identified the engine's error-reporting functions, which made every
`RETURN_ERROR` site name its enclosing function (original symbols for 134 KB of runtime code; see
docs/STATUS.md).

## Decision for the owner
TNN Outdoors Pro Hunter 2 (Sept. 1999) is the only LT1-generation title in this list and possibly
VC5-built, i.e. the one candidate that could be a closer snapshot than KISS/Sanity. It exists
publicly only as a retail ISO (archive.org `TNNHunter2`, 462 MB; engine files ~2 MB). It was not
downloaded. Expected value is limited (another symbol-less snapshot) unless it turns out to carry
debug data.
