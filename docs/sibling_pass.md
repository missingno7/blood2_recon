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

## Integration of the DirectEngine dev pack (os_ltdev) and softdib.ren (2026-10, follow-up)
- **os_ltdev debug DLLs** (`ima.dll`, `softsound.dll`, `cdaudio.dll`, `DirectExport.dll`; May 1998,
  `/Od`, NB10 references to absent PDBs, no COFF symbols, a few FPO records): integrated as
  *debug siblings* through structural matching in `scripts/engine_inventory.py` (strings, constants,
  imports, call graph, link order). Source-file attribution: ima.dll 63 %, softsnd.dll 16 % of
  first-party bytes. Instruction-level correspondence (`scripts/nearmap.py --abstract`) cannot add more:
  release-vs-`/Od` results are indistinguishable from an unrelated control (0-1 %). `cdaudio.dll` has
  no Blood II counterpart. The dev pack's `code/` tree is sample *game* code only.
- **softdib.ren** (source release, VC6, 1999-02-20) is **not** a rebuild of soft.ren: it shares the
  renderer framework (184 of its 207 strings, e.g. console variables) but only 5.3 % near-identical
  code (`binsim`; Blood II's own d3d.ren: 26.6 %; identical source under VC6 would be ~50 %) and
  ~2 % function-level correspondence. Integrated at that weight (atlas `near_siblings`).
- **Cross-compiler sibling correspondence** (`scripts/nearmap.py`, now an atlas coverage kind, 21 % of
  runtime first-party bytes): Server.dll<->Sanity server 43.6 %, Client.exe<->KISS client 28 %,
  Client.exe<->Sanity client 23 % (unique, function level; Miles control ~0 %). Validated by names:
  where both sides print a RETURN_ERROR name they agree (KISS 100/100, Sanity 88/89 and 71/75), but the
  siblings add essentially no *new* names (`scripts/siblingnames.py`: 1 function). Value: verified
  correspondence and a second-compiler (VC6) check for reconstructed TUs, not fewer unresolved bytes.

## TNN Outdoors Pro Hunter 2 and Elite Forces WWII (2026-10, follow-up)
- **TNN Outdoors Pro Hunter 2** (Sept./Oct. 1999; engine files fetched individually from the retail
  image with the owner's approval, provenance in `analysis/external_material.json`): all modules VC6,
  no debug data, no PDB or source-path strings. It is the **closest sibling found**:
  near-identity (binsim, first-party) Client.exe 52.6 %, Server.dll 64.0 % (above the ~50 % ceiling
  of identical source under VC6, i.e. the code is largely unchanged); unique function-level
  correspondence Server.dll 63.4 %, Client.exe 41.4 % (atlas `near_siblings`, build `tnn_*`);
  renderers 1-2 % (no shared renderer code despite 53-58 pre-VC6 "Unmarked" objects in TNN's renderers).
  RETURN_ERROR names agree with Blood II's own without a single conflict (Client 160/160, Server
  102/102) -- strong validation of the correspondence -- but add **no new names**; its 22 TNN-only
  identifiers belong to code added after Blood II (LVideoMgr, LThread/LThreadQueue, loader threads,
  ServerDE::SetAttachmentRotation/ThreadLoadFile/UnloadFile, ClientDE::OpenFile/StartVideo), useful for
  version-delta reasoning (what is *not* in 2.1).
- **Elite Forces WWII: Normandy / Iwo Jima** (3LV/ValuSoft 2001, LT 1.5 "Talon" family): no demos;
  Normandy's official v1.1 patch is an RTPatch delta (needs retail files); both exist only as retail
  images and were not downloaded. Given that TNN -- a closer, earlier and largely unchanged sibling --
  adds no names, the expected value of these later VC6 LT1.5 builds is low; not pursued.
- **Net effect on the unresolved remainder: none.** The siblings strengthen correspondence and
  provide second-compiler checks; they do not supply names, types or source for Blood II functions.

## Correction (2026-10): cross-compiler correspondence numbers
The first `scripts/nearmap.py --abstract` runs silently used plain k=3 instruction shingles (the
compiler-robust feature function had been lost to a shell-quoting error while the flag was accepted).
Re-run with the real features (mnemonic k-grams over operand kinds + constants + memory displacements);
controls (unrelated Miles DLL) stay at 0-0.7 %. Unique function-level correspondence of first-party
bytes:

| 2.1 module | TNN | Sanity | KISS | softdib |
|---|---|---|---|---|
| Server.dll | **82.7 %** | 73.7 % | 12.0 % | - |
| Client.exe | **67.7 %** | 53.4 % | 61.9 % | - |
| soft.ren | 9.2 % | - | - | 13.3 % |
| d3d.ren | 6.1 % | 5.4 % | - | - |

Precision check by names (sibling RETURN_ERROR name vs Blood II's own, where both exist): 620 of 625
agree (KISS 151/151, Sanity client 125/127, Sanity server 81/82, TNN client 168/168, TNN server 95/95).
New names contributed: ~2.4 KB in total. Atlas coverage kind "cross-compiler sibling correspondence":
46 % of runtime first-party bytes. Conclusion unchanged: strong, validated correspondence (and
second-compiler checks), negligible naming gain; the earlier per-sibling percentages in this document
are superseded by this table.
