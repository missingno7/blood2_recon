# Lane luna-sweep report

Date: 2026-10-31. Diagnostic-only lane; no source candidate, build verification, or promotion was run.

Sweep command: `python scripts/c2trace/c2trace.py sweep CAPTURE SYMBOL --module M --only-change --json OUT`.
Captures were reused from `build/c2trace/cap/` where available; `predict.cpp` and `de_video.cpp` were captured once for Client.exe. Existing canonical captures for ClientMgr and input were reused. The four missing key traces were generated and saved under this lane.

`forced builds` below is the full all-event total from the exact census function's key trace. A parenthesized fraction gives completed trials for a bounded partial sweep. Partial sweeps were stopped near ten minutes. Since the CLI writes its JSON only after the full sweep, partial arrays were reconstructed from completed `forced-event*.json/.obj` artifacts and compared against the native image; adjacent `.partial.meta.json` records the cutoff. No partial row without a decisive close is assigned a final class.

| Module / object / symbol | Key events | Forced builds (completed) | Closing events and key high halves (`a/b`) | Class / best reduction |
|---|---:|---:|---|---|
| Server.dll / de_mainworld.obj / w_LightLightTable | 869 | 932 (352) | none seen through event 8856 | PARTIAL, unclassified; no target changes in covered prefix |
| Server.dll / de_mainworld.obj / MatVMul | 297 | 312 (0) | not run | UNRUN |
| Server.dll / collision.obj / FitIntoPushawayPlanes | 550 | 550 (475) | 5767 `0101/0001`; 5768 `0102/0001`; 5769 `0203/0203`; 5770 `0203/0103` | SOURCE_SHAPE (partial, decisive); 3 unequal-half closures seen |
| Server.dll / collision.obj / AddAndMoveBack | 248 | 254 (254) | none | MULTI; best 8 B reduction (10 → 2 B) |
| Server.dll / collision.obj / StairStepCollide2 | 894 | 900 (467) | none seen through event 6767 | PARTIAL, unclassified; best seen reduction 4 B (36 → 32 B) |
| Server.dll / collision.obj / DoInterObjectCollisionResponse | 594 | 658 (0) | not run | UNRUN |
| Server.dll / serverde_impl.obj / si_RecurseAndFindObjectsInCone | 575 | 636 (241) | none seen through event 6462 | PARTIAL, unclassified; best seen reduction 0 B; target changed in 16 trials |
| Server.dll / serverde_impl.obj / si_GetAttachedModelNodeTransform | 527 | 527 (243) | none seen through event 11274 | PARTIAL, unclassified; no target changes in covered prefix; x87: 36 checks, 0 disagreements |
| Server.dll / serverde_impl.obj / si_TiltToPlane | 527 | 777 (0) | not run | UNRUN |
| Server.dll / motion.obj / _CVector<float>::Cross | 84 | 84 (84) | none | MULTI; best 4 B reduction (8 → 4 B) |
| Server.dll / intersect_line.obj / IntersectLine | 738 | 746 (746) | none | MULTI; best 11 B reduction (39 → 28 B) |
| Client.exe / collision.obj / StairStepCollide2 | 894 | 900 (423) | none seen through event 6870 | PARTIAL, unclassified; best seen reduction 31 B (36 → 5 B) |
| Client.exe / Huffman.obj / PopSmallest | 538 | 547 (547) | 1182 `0101/0001`; 1183 `0102/0102`; 1546 `0001/0001` | SOURCE_SHAPE; one unequal-half closure |
| Client.exe / ClientMgr.obj / cm_Init | 442 | 442 (442) | none; no trial changed the target | NOT_KEY |
| Client.exe / predict.obj / pd_Update | 756 | 786 (0) | not run | UNRUN |
| Client.exe / SoundTrack.obj / CSoundTrack::Init | 539 | 544 (544) | none | MULTI; best 8 B reduction (11 → 3 B) |
| Client.exe / SMoveAbstract.obj / SMoveAbstract::MoveAttachments | 113 | 113 (113) | 406 `0001/0001` | ID_ORDER; deciding back-end IDs 35163 vs 35162; `predict --choice 406`: no shift in sampled k=0..64 |
| Client.exe / input.obj / input_GetDeviceBindings | 244 | 247 (247) | none | MULTI; best reduction 0 B; target changed in 3 trials |
| Client.exe / effects.obj / Rotate_Update | 706 | 706 (0) | not run | UNRUN |
| Client.exe / de_video.obj / vid_StartVideo | 154 | 154 (154) | none | MULTI; best 3 B reduction (226 → 223 B) |

## Closing-event evidence

`FitIntoPushawayPlanes` is already decisive despite the bounded sweep. `keys` shows unequal high halves at 5767, 5768, and 5770 (source-shape closures). Event 5769 has equal high halves and terms `_pts` 30738, anonymous 30742, `_pPlane` 30747 on both sides; `predict --choice 5769` finds flips beginning at k=2 (also 3, 4, 6–9, 13, 18–20, 22–25, 29, 34–36, 38–41, 45, 50–52, 54–57, 61). Four closers are observed in the completed prefix; later closers, if any, are untested.

`PopSmallest` event 1182 has unequal high halves and makes the row SOURCE_SHAPE. At equal-half event 1183, `predict` reports IDs 30644 (anonymous) and 30645 (`_iSmallest`), sharing `_nodes` ID 30642, with flips at k=3, 11, 19, 35, 43, 51. Event 1546 has equal halves but no symbol terms and no sampled shift.

`MoveAttachments` event 406 has equal high halves. `keys` shows left ID 35163; `predict` derives the right expression from back-end ID 35162 and finds no sampled shift. Its closure is therefore ID_ORDER under the recorded key halves, but the predictor did not find a shift in the sampled window.

## Sweep artifacts

Complete sweep JSONs are the direct CLI outputs. Partial JSON arrays and their metadata are named `*.partial.json` and `*.partial.meta.json`. Key traces for closers and `predict --choice` outputs are saved beside them. The ambiguous substring attempt for `IntersectLine` was discarded; the reported sweep uses the exact census symbol and covers 738 events, excluding `IntersectLineNode`.

Class counts across all 20 rows: SOURCE_SHAPE 2 observed (one partial), ID_ORDER 1, MULTI 6 complete, NOT_KEY 1, PARTIAL/unclassified 5, UNRUN 5. Most promising SOURCE_SHAPE rows: FitIntoPushawayPlanes and PopSmallest.
