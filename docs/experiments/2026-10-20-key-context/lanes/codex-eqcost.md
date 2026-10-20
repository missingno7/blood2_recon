# codex-eqcost - symbol-ID and header-context residue screen

STATUS: partial. The full requested Client/Server screen and seven single-event byte closures are complete. 'Closed' below is bounded to reversible uniform symbol-ID changes within +/-512; not every equal-high pair was individually forced, so those rows are not a proof against arbitrary nonuniform source edits.

## Findings

The compiler comparator's high 16 bits are compared before the symbol-hash low bits. Across the 42 requested Client.exe and Server.dll rows, fresh traces contain 17,842 comparisons, of which 4,982 have equal high halves. The row screen forced 1,671 equal-high comparisons whose order is reachable by a uniform front-end, back-end, or combined ID shift in `[-512,+512]`, serially one replay at a time. Forced objects are causal diagnostics and do not change reconstructed source or accepted strict claims.

The screen found 7 KEY-ORDER closures, 22 OPEN residues with a reversible key event changing bytes inside the residue's disassembly instruction spans, 10 bounded CLOSED rows with no such span touch, and 3 rows that remeasure byte-exact now. The 7 closures are only single-comparison causal proofs; the needed shifts below come from `predict --choice` and are not measured costs of a real declaration.

Fresh `compiler_kb.py try --module` measures 872 differing bytes across the 42 rows, versus 671 bytes recorded in the older `residues.csv`; 3 rows now measure 0 bytes. Biggest stale-map increases are the six `cis_*` rows: GetBorderSize 19->26, DrawSurfaceMasked 43->84, DrawSurfaceToSurfaceTransparent 43->84, ScaleSurfaceToSurfaceTransparent 45->87, WarpSurfaceToSurfaceTransparent 43->79, TransformSurfaceToSurfaceTransparent 45->105. These are remeasurement deltas, not source changes made by this lane.

## Controls

- **Positive: PopSmallest, Client.exe.** 538 function comparisons, 93 equal-high pairs. Event 1183 (function event 18, caller `0x4058e1`) compares `0x0102000b` vs `0x01020008`, both high half `0x0102`. Reversing only that event changes byte `+0x21`; the 1-byte function residue becomes 0. `predict --choice` gives target `b-first`, FE first positive shift `+3` (combined domain also `+3`).
- **Positive: ic_EncodeCompressRotation, Client.exe.** 745 comparisons, 423 equal-high pairs. Event 10285 (function event 508, caller `0x409324`) compares `0x0102fb81` vs `0x010284dd`, both high half `0x0102`; leaves include `_zs` BE + `_pRot` FE versus `_ys` BE. Reversing only the event changes all 19 bytes to 0. `predict --choice` gives `b-first`, FE `+312` (also both `+312`; BE alone has no target shift).
- **Negative: CSoundInstance::StartRendering, Client.exe.** Prior row diagnosis attributes the 44-byte residue to quantity/source-form and late instruction order. Fresh trace has 510 comparisons, 36 equal-high pairs; all 20 bounded ID-shift candidates were individually forced and 0 changed bytes inside its residue instruction spans. This is the bounded negative control.
- **Proposed cis_GetBorderSize negative rejected.** Fresh trace has 662 comparisons, 109 equal-high pairs; 82 candidate reversals, with 14 forced events changing bytes inside the residue instruction spans and no full closure. The row's earlier color lowering/order diagnosis does not make it a valid "no key-order event touches the residue" control. `cis_GetSurfaceMemory` also had 4 instruction-span touches among 8 forced candidates despite no mismatching-byte island hits, so it is not used as the span-level negative.

## Full row table

`comparisons/equal` counts all function comparisons and equal high halves. `forced` counts only uniform-shift-reachable equal-high events tested. `span hits` counts those reversals whose changed native bytes intersect the first-difference instruction spans from `residues.csv` (each span is conservatively bounded by the next start and x86's 15-byte maximum). `CLOSED*` means no tested bounded event hit a span. `EXACT-NOW` means current `try` reports 0 differing bytes, so no force was run for that row.

| Image | Function | TU | Residue class | CSV->try bytes | First diff | Comparisons/equal | Forced | Span hits | Result |
|---|---|---|---|---:|---:|---:|---:|---:|---|
| Server.dll | `MatVMul` | de_mainworld.cpp | count-window FE | 14->14 | +0xe | 297/94 | 55 | 4 | OPEN |
| Server.dll | `FitIntoPushawayPlanes` | collision.cpp | count-window FE | 5->5 | +0xf6 | 550/107 | 17 | 1 | KEY-ORDER e5769/f269 FE +2 |
| Server.dll | `AddAndMoveBack` | collision.cpp | x87 order | 10->10 | +0x3f | 248/87 | 28 | 4 | OPEN |
| Server.dll | `StairStepCollide2` | collision.cpp | mixed x87/immediate | 36->36 | +0x70 | 894/231 | 95 | 5 | OPEN |
| Server.dll | `DoInterObjectCollisionResponse` | collision.cpp | count-window FE | 2->2 | +0xae | 594/238 | 68 | 1 | KEY-ORDER e8234/f459 FE +1 |
| Server.dll | `ic_UncompressSuperRotation` | impl_common.cpp | x87 order | 4->4 | +0x7c | 294/114 | 35 | 3 | OPEN |
| Server.dll | `ic_GetFileList` | impl_common.cpp | count-window FE | 4->4 | +0x8a | 146/40 | 4 | 4 | OPEN |
| Server.dll | `si_RecurseAndFindObjectsInCone` | serverde_impl.cpp | x87 order | 34->34 | +0xc2 | 575/269 | 85 | 7 | OPEN |
| Server.dll | `si_GetAttachedModelNodeTransform` | serverde_impl.cpp | x87 order | 12->12 | +0xe3 | 527/159 | 63 | 6 | OPEN |
| Server.dll | `si_TiltToPlane` | serverde_impl.cpp | x87 order | 6->6 | +0xb8 | 527/355 | 36 | 2 | OPEN |
| Server.dll | `quat_ConvertToMatrixTransposed` | model_construct.cpp | x87 order | 11->0 | - | 366/179 | 0 | 0 | EXACT-NOW |
| Server.dll | `Cross` | motion.cpp | x87 order | 8->8 | +0xa | 84/38 | 20 | 2 | OPEN |
| Server.dll | `IntersectLine` | intersect_line.cpp | mixed frame/SIB/load | 39->39 | +0xa1 | 738/136 | 61 | 8 | OPEN |
| Client.exe | `StartRendering` | SoundInstance.cpp | mixed SIB/branch | 44->44 | +0x3 | 510/36 | 20 | 0 | CLOSED* |
| Client.exe | `Update` | SoundMgr.cpp | SIB/register-only | 4->4 | +0x6bf | 1894/237 | 43 | 3 | OPEN |
| Client.exe | `ClipBoxIntoTree2` | collision.cpp | count-window FE | 2->2 | +0x1f7 | 2029/513 | 174 | 8 | KEY-ORDER e5155/f1303 FE +2 |
| Client.exe | `StairStepCollide2` | collision.cpp | mixed x87/immediate | 9->9 | +0x83 | 894/231 | 95 | 6 | OPEN |
| Client.exe | `PopSmallest` | Huffman.cpp | count-window FE | 1->1 | +0x21 | 538/93 | 11 | 1 | KEY-ORDER e1183/f18 FE +3 |
| Client.exe | `ic_EulerRotateZ` | impl_common.cpp | x87 order | 33->33 | +0x75 | 244/149 | 9 | 2 | OPEN |
| Client.exe | `ic_EncodeCompressRotation` | impl_common.cpp | mixed x87/frame | 19->19 | +0xaf | 745/423 | 6 | 1 | KEY-ORDER e10285/f508 FE +312 |
| Client.exe | `ReadByteFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0x89 | 138/12 | 7 | 0 | CLOSED* |
| Client.exe | `ReadWordFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0x8f | 138/12 | 7 | 0 | CLOSED* |
| Client.exe | `ReadObjectFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0x1e | 60/6 | 3 | 0 | CLOSED* |
| Client.exe | `ReadVectorFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0x174 | 328/24 | 15 | 0 | CLOSED* |
| Client.exe | `ReadCompVectorFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0x1e | 52/6 | 3 | 0 | CLOSED* |
| Client.exe | `ReadCompPosFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0x31 | 67/6 | 3 | 0 | CLOSED* |
| Client.exe | `ReadMessageFL` | lmessage.cpp | mixed SIB/load | 4->4 | +0xac | 139/6 | 3 | 0 | CLOSED* |
| Client.exe | `cis_GetBorderSize` | clientde_impl_sys.cpp | SIB/register alloc | 19->26 | +0xe9 | 662/109 | 82 | 14 | OPEN |
| Client.exe | `cis_DrawSurfaceMasked` | clientde_impl_sys.cpp | SIB/register alloc | 43->84 | +0x59 | 160/64 | 64 | 14 | OPEN |
| Client.exe | `cis_DrawSurfaceToSurfaceTransparent` | clientde_impl_sys.cpp | SIB/register alloc | 43->84 | +0x4f | 160/64 | 64 | 14 | OPEN |
| Client.exe | `cis_ScaleSurfaceToSurfaceTransparent` | clientde_impl_sys.cpp | SIB/register alloc | 45->87 | +0x4f | 160/64 | 64 | 14 | OPEN |
| Client.exe | `cis_WarpSurfaceToSurfaceTransparent` | clientde_impl_sys.cpp | SIB/register alloc | 43->79 | +0x4f | 160/64 | 64 | 14 | OPEN |
| Client.exe | `cis_TransformSurfaceToSurfaceTransparent` | clientde_impl_sys.cpp | SIB/register alloc | 45->105 | +0x4f | 160/64 | 64 | 14 | OPEN |
| Client.exe | `cis_GetSurfaceMemory` | clientde_impl_sys.cpp | SIB/register alloc | 4->4 | +0xa | 87/28 | 8 | 4 | OPEN |
| Client.exe | `Init` | SoundTrack.cpp | x87 order | 11->11 | +0xe6 | 539/45 | 18 | 0 | CLOSED* |
| Client.exe | `sm_FlushUpdate` | s_client.cpp | SIB/register-only | 3->3 | +0x168 | 513/85 | 44 | 4 | OPEN |
| Client.exe | `Write` | streamsim.cpp | SIB/register-only | 1->1 | +0x62 | 284/81 | 37 | 0 | CLOSED* |
| Client.exe | `MoveAttachments` | SMoveAbstract.cpp | x87 order | 23->23 | +0x49 | 113/8 | 8 | 1 | KEY-ORDER e406/f87 BE +166 |
| Client.exe | `Rotate_Init` | effects.cpp | count-window FE | 2->0 | - | 142/54 | 0 | 0 | EXACT-NOW |
| Client.exe | `gr_SetupTransformation` | geomroutines_includes.cpp | count-window FE | 2->2 | +0x1cd | 627/243 | 64 | 5 | KEY-ORDER e583/f580 FE +1 |
| Client.exe | `obj_AddPolyGridToLeaves` | de_objects.cpp | mixed frame/SIB/load | 49->49 | +0x172 | 418/188 | 124 | 9 | OPEN |
| Client.exe | `pal2_ArePalettesEqual` | palette_mgr.cpp | SIB/register alloc | 13->0 | - | 41/20 | 0 | 0 | EXACT-NOW |
### KEY-ORDER closures

| Image / function | TU | Event (global/local) | Forced result | Bytes before->after | `predict --choice` first positive shift |
|---|---|---:|---|---:|---|
| Server.dll `FitIntoPushawayPlanes` | collision.cpp | 5769 / 269 | `b-first` | 5->0 | FE +2 |
| Server.dll `DoInterObjectCollisionResponse` | collision.cpp | 8234 / 459 | `b-first` | 2->0 | FE +1 |
| Client.exe `ClipBoxIntoTree2` | collision.cpp | 5155 / 1303 | `b-first` | 2->0 | FE +2 |
| Client.exe `PopSmallest` | Huffman.cpp | 1183 / 18 | `b-first` | 1->0 | FE +3 |
| Client.exe `ic_EncodeCompressRotation` | impl_common.cpp | 10285 / 508 | `b-first` | 19->0 | FE +312 |
| Client.exe `MoveAttachments` | SMoveAbstract.cpp | 406 / 87 | `b-first` | 23->0 | BE +166; both +166 |
| Client.exe `gr_SetupTransformation` | geomroutines_includes.cpp | 583 / 580 | `b-first` | 2->0 | FE +1 |
All seven force reports show exactly one comparator hit; `scratch.compare` reports 0 differing bytes for the forced function. The pairs are: Server FitIntoPushawayPlanes event 5769; Server DoInterObjectCollisionResponse 8234; Client ClipBoxIntoTree2 5155; Client PopSmallest 1183; Client ic_EncodeCompressRotation 10285; Client MoveAttachments 406; Client gr_SetupTransformation 583. Every forced decision was `b-first`.

The six FE closures are the rows potentially addressable by genuine header/context completion; their predicted shifts are +1, +2, +3, or +312. MoveAttachments is BE-only, with first positive BE shift +166. The predictor is a discriminator, not evidence that a real header supplies that cost. Existing x87 evidence says Encode's pair mixes `_zs` BE, `_pRot` FE, `_ys` BE and an internal LR temporary, so a small uniform count window is not established as a source fix.

## TU diagnoses

- `collision.cpp`: Server FitIntoPushawayPlanes and DoInterObjectCollisionResponse, plus Client ClipBoxIntoTree2, all have exact single FE-sort closures. A genuine dsys header candidate can close Server Fit but loses three strict peers; it does not solve the other two.
- `Huffman.cpp`: Client PopSmallest closes at FE +3. Restoring the genuine dsys interface shifts too far to close the byte and loses Load/Save strict peers in both images.
- `impl_common.cpp`: Client ic_EncodeCompressRotation closes under a forced FE+312 choice, but the expression includes BE inline symbols and an internal LR pointer temp. The recorded source form does not establish a uniform count fix.
- `SMoveAbstract.cpp`: Client MoveAttachments closes with a BE+166 choice. The genuine VEC_ADD helper-boundary probe worsens both image residues and loses a Server strict peer.
- `geomroutines_includes.cpp`: Client gr_SetupTransformation closes at FE +1. Existing geometry API declarations help Client but change Server from exact to 4 bytes off and lose a strict peer.
- Other screened rows are recorded at function granularity in the table; OPEN means at least one tested equal-high reversal changes a byte in the mapped residue instruction span, while bounded CLOSED rows had no tested span touch.

## Genuine candidate checks and strict-peer effects

- `Huffman-dsys.cpp` is a genuine system-interface include candidate related to the PopSmallest FE closure. Copied into this lane and checked with `try --peers`: Client Pop stays 1 byte; peers 17->15, losing `HNode::Load` and `HuffmanBuilder::Save`. Server Pop stays exact at 0 bytes; peers 23->21, losing the same functions. Rejected; no `search.py` run.
- `collision-dsys.cpp` restores the genuine dsys interface for collision.cpp. `try --peers` on Server FitIntoPushawayPlanes gives 5->0, but strict peers 29->27 (Fit gained; CalculateCollisionResponse, ReallyClassifyPointsGeneric, and SimpleBoxBSPIntersect lost). Server DoInterObjectCollisionResponse is 2->16; same peer result. Client ClipBoxIntoTree2 is 2->71 with peers 28->26, losing DoInterObjectCollisionResponse and ReallyClassifyPointsGeneric. Rejected; no `search.py` run because strict losses are present.
- Existing source-backed geometry helper prototypes for gr_SetupTransformation were already checked with `try --peers` in `candidates/codex-fewindows/REPORT.md`: Client 2->0 and strict 0->1; Server 0->4 and strict 2->1. They fail the paired-image no-loss requirement; no search was run.
- Existing LT1 `VEC_ADD` helper-boundary probe for MoveAttachments was checked with `try --peers` in `candidates/codex-x87/REPORT.md`: Client 23->170; Server 0->163 and loses one strict peer. It does not supply the BE `+166` count solution; rejected.

No candidate has a no-loss gain suitable for search. `search.py`, whole-image verification, promotion, and the all-eight gate were not run. No winner or receipt exists. Canonical source, manifest, provenance, status rows, verifier, compiler and shipping images were not modified. Client.exe and Server.dll were the only images compiled; renderer and driver images were not rebuilt. Strict accepted facts therefore remain the prior accepted state, with no new strict claim from diagnostic forces or `try` rows.

## Method, hypotheses, and falsifiers

The lane used `candidates/CODEX_COMMON.md`, `docs/GOALS.md`, `README.md`, `docs/WORKFLOW.md`, and rules VC5-RA-06, VC5-CTX-01/03/09/10, and VC5-X87-04 as pinned constraints. Reference binaries remained read-only; all source experiments used private lane copies.

- Hypothesis: unequal high halves decide before symbol-ID XOR bits; only equal-high pairs can be affected by count/order context. Falsifier: a forced count-window context reversal at an unequal-high pair. The filter reports none because no such reversal can change its comparator result.
- Prediction: if a bounded uniform FE/BE symbol-ID shift reverses a decisive key sort, single-event forcing should change the mapped residue instruction region; if a single reversal makes the entire function exact, that event is a causal KEY-ORDER closure. PopSmallest and Encode controls validate this positive path.
- The trace wrapper reads only `build/c2trace/cap/NAME/keys.json`; reports both function-local and global event numbers, high halves, operand symbols/domains, residue byte class and instruction starts, and maps any saved force report back to an instruction span. It never changes the compiler or source.
- Row inputs: fresh serial key captures for the manifest Client/Server TU pairs; fresh serial `compiler_kb.py try FUNC --module M`; `predict --choice` for closures; single force replay for each tested shift-reachable equal-high event; byte comparison against the shipping oracle via `scripts/agent/scratch.compare`.

## Tested families and falsifiers

- High-half equality filter: every selected comparison records both 16-bit high halves. An unequal pair cannot be reversed by changing the low symbol-ID hash; the positive controls both have equal high halves.
- Uniform ID-count windows: each equal-high pair was predicted under FE-only, BE-only, and combined shifts over +/-512. All 1,671 predicted-reversible decisions were individually forced; 3 rows already exact had no force trials. This falsifies bounded context sensitivity only where no tested reversal touches the mismatching instruction span; it does not cover larger or nonuniform ID edits.
- Single-comparison causal reversal: 7 events close the full function; 175 events across 22 other rows touch a mismatch instruction span without full closure; 10 rows have no tested span hit. Any claimed source winner must also pass the genuine peer gate.
- Negative-control selection: `StartRendering` has 36 equal-high pairs, 20 tested shift reversals and 0 span hits. `cis_GetBorderSize`, initially proposed as the negative, is falsified as a zero-hit control by 14 span hits.
- Genuine source families tried: system-interface headers (`Huffman-dsys.cpp`, `collision-dsys.cpp`), real geometry helper prototypes (prior fewindows lane), and the LT1 `VEC_ADD` helper boundary (prior x87 lane). Each has a strict-peer loss or fails the target profile, so no `search.py` candidate qualifies.

## Lane files

- Key/event and instruction-region filter: [`c2trace/keywindow.py`](c2trace/keywindow.py). Region-hit mapper: [`c2trace/instruction_span_screen.py`](c2trace/instruction_span_screen.py).
- Serial screen drivers: `c2trace/try_screen.py`, `c2trace/screen_keys.py`, `c2trace/predict_screen.py`, `c2trace/force_screen.py`, `c2trace/predict_closures.py`.
- Immutable row inputs/results: `try-screen.json`, `key-screen.json`, `id-shifts.json`, `force-screen.json`, `instruction-span-screen.json`, `predict-closures.json`; control JSONs include the PopSmallest, Encode, StartRendering (`start-negative-window.json`), cis_GetBorderSize, and cis_GetSurfaceMemory traces and force maps.
- Genuine candidate copies used only by `try --peers`: [`Huffman-dsys.cpp`](Huffman-dsys.cpp), [`collision-dsys.cpp`](collision-dsys.cpp).

