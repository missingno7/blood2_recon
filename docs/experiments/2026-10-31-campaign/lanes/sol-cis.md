# sol-cis: TU context and the color-order family

STATUS: partial — the diagnostic cause is established for ten color rows; a genuine no-loss source/header completion is not yet found.

The eleven `reorder_regalloc` labels do **not** identify one allocator problem. Ten rows share the same **front-end color-key ordering mechanism**. A measured regional declaration-context diagnostic closes all ten and retains all 35 prior strict TU rows. `cis_GetSurfaceMemory` is a separate entry test/copy-order residue. The three larger rows retain structural/source-form differences. No diagnostic object is a reconstruction candidate or accepted proof.

## Identity and starting evidence

* TU: `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp`; Client.exe, pinned VC5 SP3 `/O2 /MT`, `DE_CLIENT_COMPILE` defined.
* Canonical source and `base.cpp` SHA-256: `8cf5f76acbee086a42f72ea4faf68017f6f3de9451fbe75f346d57f1dc6e8b9e`. Fresh source hash at handoff is unchanged.
* Fresh capture: `build/c2trace/cap/sol-cis-base/`, FE next-symbol seed **33318**. Its complete function payload inventory equals `eqcost-client-clientde_impl_sys`; all 8002 event kinds/key pairs also equal the earlier capture. Process addresses differ, so the raw JSON files are not identical.
* Current local baseline: **35 strict rows**, 22 named non-strict rows, plus six ambiguous `$E*` rows. No accepted source/state publication occurred.
* Read the requested goals/workflow/common/compiler/phase/toolkit documents, the pinned `codex-cis` report, `claude-1013-cis/insight.json`, and the equal-cost report before testing. The swarm-clientde folder concerns the other clientde TU and supplies no cis color-order proof.
* The 2026-10-20 screen labels GetBorderSize, DrawSurfaceMasked, the four transparent wrappers, and GetSurfaceMemory **OPEN**, not KEY-ORDER or CLOSED. Its +/-512 single-event screen has no full closure for these seven. The other seven requested rows were not in that table. It explicitly limits its negatives to the tested window/topology.

## Deciding comparisons and native profile

Stock `c2trace.py predict --native-profile` was invoked for all 14 rows and **refuses all 14**: no verified cis profile is implemented. See `*-native-profile.log`. I did not turn that refusal into a claimed prediction. The explicit lane profile below comes from the actual native listings (`*-asm.txt`), the captured recipes, stock `predict --choice --target` FE/BE results, and measured full-function probe closures. `*-window.json` retains every equal-cost event; `native-color-model.json` retains the representative deciding pairs, recipes, domains and windows; `profiles.json` retains all color comparisons, not just the representatives.

For all ten functions the native 565 order is **blue, green, red**, and 555 is **red, blue, green**. Representative comparisons have equal high half **0x0101** and caller **0x409324**. Low keys are `F(id) XOR C`, with `F(id)=(id XOR (id>>16)) & 0xffff`:

| Term | 565 C | 555 C |
|---|---:|---:|
| blue | 0x0124 | 0x0124 |
| green | 0x06dd | 0x02de |
| red | 0xf930 | 0x7d31 |

The native descending-key order therefore requires **`F(id+K) & 0xc600 == 0x8600`**. The first absolute ID band is **34304..34815 (0x8600..0x87ff)**. Every listed dependency is the caller's FE color argument; **BE-only shifts cannot repair any wrong color comparison**. A normal earlier declaration addition moves both domains, but its FE movement is the deciding part. This is VC5-CTX-10 / RA-06 / DIA-03, not an inferred callee-saved tie. VC5-CTX-12 remains a warning for genuine header changes: template timing/inline walks and other live ranges are not reconstructed by a final scalar seed delta.

Events below are **global event IDs in the fresh baseline capture**, with the three 565 representative pairs followed by the three 555 pairs. Solid-color wrappers have separate transparent/fill groups. They are a jointly constrained sort family, not six independent single-event byte closures. Exact node IDs, constants, target signs, function-local indices and repeated comparisons are retained in the JSON files.

| Function | FE color ID(s) | 565 events / 555 events | First joint FE K band | Baseline bytes / first diff | +1739 diagnostic | Regional diagnostic |
|---|---|---|---|---:|---:|---:|
| `cis_SetPixel` | 32566 | 1171,1172,1177 / 1207,1208,1209 | +1738..2249 | 43 / +0x97 | 0 | 0 |
| `cis_GetBorderSize` | 32612 | 1805,1806,1811 / 1841,1842,1843 | +1692..2203 | 26 / +0xe9 | 0 | 0 |
| `cis_OptimizeSurface` | 32667 | 2513,2514,2519 / 2549,2550,2551 | +1637..2148 | 43 / +0x6e | 0 | 0 |
| `cis_DrawSurfaceSolidColor` | 32741, 32742 | 2833,2834,2839 / 2869,2870,2871; 2909,2910,2915 / 2945,2946,2947 | +1563..2073 | 86 / +0x4f | 0 | 0 |
| `cis_DrawSurfaceMasked` | 32860 | 4202,4203,4204 / 4239,4240,4241 | +1444..1955 | 84 / +0x59 | 0 | 0 |
| `cis_DrawSurfaceToSurfaceTransparent` | 32917 | 4817,4818,4819 / 4854,4855,4856 | +1387..1898 | 84 / +0x4f | 0 | 0 |
| `cis_ScaleSurfaceToSurfaceTransparent` | 32986 | 5066,5067,5068 / 5103,5104,5105 | +1318..1829 | 87 / +0x4f | 0 | 0 |
| `cis_WarpSurfaceToSurfaceTransparent` | 33049 | 5463,5464,5465 / 5500,5501,5502 | +1255..1766 | 79 / +0x4f | 0 | 0 |
| `cis_WarpSurfaceToSurfaceSolidColor` | 33057, 33058 | 5628,5629,5630 / 5665,5666,5667; 5706,5707,5708 / 5743,5744,5745 | +1247..1757 | 153 / +0x4f | 0 | 0 |
| `cis_TransformSurfaceToSurfaceTransparent` | 33135 | 6307,6308,6309 / 6344,6345,6346 | +1169..1680 | 105 / +0x4f | 105 | 0 |

The model exhaustively evaluates **K=0..65535** under its fixed-recipe assumptions. All ten have **no common scalar K** in that range. The first nine intersect at **1738..1757** (later sampled intersections are retained without asserting a global period). SetPixel requires at least 1738 in the first band; Transform allows at most 1680, a **58-ID minimum conflict**. Thus one uniform missing-header count is falsified for the complete family in this range, while a regional context pattern is positively demonstrated.

## Measured discriminators and strict protection

All count-probe sources/headers/objects remain solely in `build/c2trace/probes/`. There are no filler/count-probe C++ candidates in this lane. Probe numbers differ from actual ID cost where `/FI` adds one symbol; the gl seed and regional FE leaves were measured, not inferred from K.

| Diagnostic | Actual early / late FE shift | Target effect | Local strict observations | Lost prior strict |
|---|---|---|---:|---|
| baseline / top K=0 | 0 / 0 | baseline | 35 | none |
| end K=1739 | 0 / 0, BE seed +1739 | all 14 target diff counts unchanged | 35 | none |
| top K=1679 | +1680 / +1680 | eight full color-row closures; SetPixel 14, Border 275 | 42 | CreateColor |
| top K=1738 | +1739 / +1739 | nine full color-row closures; Transform stays 105 | 43 | BackupSurface |
| two-region corrected probe | +1739 / +3728 from Transform | all ten color rows become 0 bytes | **45** | **none** |

The regional object is `build/c2trace/probes/clientde_impl_sys-Client-top-k1738-sol-cis-regional2/clientde_impl_sys.obj`. It was made with a late stock K=3727 probe before source line 1354, then a top K=1738 probe. Stock probes reuse the same filler names: the overlapping 1738 declarations are redeclarations, leaving **1989** additional IDs at the late point, not 3727 additional ones. The first composition attempt used late K=1989, measured total +1990, and failed to move Transform into its band; it is recorded in `regional-probe-diagnostic.json` and is not evidence for the corrected pattern. `regional-id-shifts.json` confirms +1739 on every early color argument and +3728 on Transform/FillRect. `additional-probes.json` preserves native comparisons, per-row verifier observations, gained/lost lists, seed costs, and the end-only negative control.

The regional probe's 45 local strict observations include all prior 35 and the ten new color rows. **Accepted strict claims remain 35**: the probe is diagnostic only, has invented filler, and is forbidden from search/promotion. It is not a winner. The regional values constrain a missing-source explanation; they do not prove the original contained 1989 late declarations, or that the original absolute IDs were in the first band. For example, the first-band alternative would need a negative regional drift of at least 58 IDs. No such genuine source change has been recovered here.

All 14 `colour` replays reproduce their captured function payloads and agree with the register/SIB/queue/key decision model (zero reported model mismatches). This validates observation, not historical cause. A single `ctxwindows --plan` for SetPixel event 1172 can preserve all recorded strict decisions at other offsets without satisfying the entire six-pair profile; `setpixel-peer-context-plan.json` must not be read as a complete native-profile solution.

## Remaining four rows

| Function (requested extent) | Fresh differing bytes / first diff | Deciding event or shift | Diagnosis and limits |
|---|---|---|---|
| GetSurfaceMemory (64 B) | 4 / +0x0a | no causal key event found; no closing shift established | Native `test edi,edi; mov esi,edi`, ours `mov esi,edi; test esi,esi`. Same surrounding list walk. Entry ordering/copy propagation/scheduling remains unresolved. |
| MaskedDraw (656 B) | 537 / +0x02 | no full native key profile; regional probe unchanged | Native frame 0x20 vs ours 0x24, different guard/error and loop structure; current native/ours call multisets differ (dsi_OnReturnError vs extra dsi_PrintToConsole). Source form before allocator tuning. |
| InternalTransformSurfaceToSurface (736 B) | 646 / +0x02 | no full native key profile; regional probe unchanged | Native frame 0x6c vs ours 0x7c, different local lifetimes, early exits and float/coordinate lowering. Some other probes move a byte (645) without repairing structure. Source form; no RA-14/15/16 causal witness established. |
| FillRect (624 B) | 464 / +0x07 | color subprofile events 6487,6488,6489 / 6524,6525,6526; FE id 33142, first +1162..1673 | Native converts color before destination validation; ours validates first. Frame 0x28 vs 0x20 and rect/lock flow differ. Its color subset is context-sensitive, but correcting that subset cannot close the structural residue. |

Memory has **87 comparisons / 28 equal-cost**. Of those, **27** can reverse under an FE, BE or combined shift in **0..65535** (the earlier +/-512 screen tested eight). Each of these 27 was individually forced in a fresh replay. Minimum remaining residue is 4; **none changes any byte in [0x0a,0x0e)**. See `memory-wide-forces.json`. This closes those single-event explanations, not arbitrary combinations or topology-changing edits. The earlier commentary's count of 28 reachable pairs should be read as 28 equal-cost pairs, 27 reachable.

`memory-ties.json` contains **zero equal-priority queue insertions**, so DIA-02 supplies no tie to flip. `memory-freelist.json` has no decisive split group/children or emitted boundary reloads explaining the entry island (RA-14). `memory-costs.json` replays 8 cost checks and 20 operand checks with zero mismatches; the measured live ranges and priorities are retained. This is not proof of an RA-15 quantity cause: no cost perturbation has been shown to cause the entry change. There is no SETcc result in the mismatch, so RA-16 is inapplicable. Do not relabel Memory as a proven allocator issue merely because a key or queue negative exists.

Mac sibling evidence (`mac-*.log`): SetPixel and TransformTransparent call **ColorToWord**, supporting a shared color helper (native helper name is stronger evidence than our `cis_ConvertColor` name). InternalTransform calls the two warp entrypoints; MaskedDraw calls the lock/unlock helper with error guards; FillRect calls ColorToWord, RectIntersection, lock/unlock in the evidenced order. These are ancestry observations, not permission to transplant PPC or newer-engine code. `debug_sibling.py cis_SetPixel` finds no Server.dll body; Memory's Mac lookup produced no call-list body.

## Genuine header/source candidates measured with try --peers

Owner priority was bdefs/dsys, then client headers. Existing `dsys_interface.h` already has the ClientGlob block under `DE_CLIENT_COMPILE`, Windows/tchar/mmsystem/setjmp includes, and the older Tools API subset. There is no evidence here for changing the build macro or removing that genuine conditional.

Jupiter Tools `tools/shared/engine/bdefs.h` directly evidences the **StdLith**, memory and CRT include closure, and bdefs -> dsys under engine compilation. I restored those in **private bdefs.h copies**, not TU-local prototype/count blocks. The StdLith umbrella is the released `recon/libs/misc/common/StdLith.h`, including its real inline/template bodies. Header names alone were not used as padding. The later client header experiment follows the descendant winclientde_impl include of clientmgr.h, replaces the TU's opaque CClientMgr view with the established shared header, and uses its evidenced `m_hFileMgr` name for the same +0x1044 field. It is a reconstruction draft, not surviving LT1 source.

| Candidate | SetPixel bytes | Strict before -> after | Gains / losses | Disposition |
| `crt.cpp` | 115 | 35 -> 35 | 0 gained; none lost | no strict gain |
| `stdlith.cpp` | 14 | 35 -> 39 | 5 gained; cis_CreateColor | reject strict loss |
| `crt-stdlith.cpp` | 14 | 35 -> 39 | 5 gained; cis_CreateColor | reject strict loss |
| `dsys-crt-stdlith.cpp` | 14 | 35 -> 39 | 5 gained; cis_CreateColor | reject strict loss |
| `stdlith-memory.cpp` | 14 | 35 -> 39 | 5 gained; cis_CreateColor | reject strict loss |
| `clientmgr-closure.cpp` | 115 | 35 -> 34 | 0 gained; cis_CreateColor | reject strict loss |
| `stdlith-clientmgr-closure.cpp` | 115 | 35 -> 34 | 0 gained; cis_BackupSurface | reject strict loss |

The five StdLith gains are **DrawSurfaceToSurfaceTransparent, ScaleSurfaceToSurfaceTransparent, WarpSurfaceToSurfaceTransparent, WarpSurfaceToSurfaceSolidColor, TransformSurfaceToSurfaceTransparent**. The loss is CreateColor, freshly **12 bytes** (different parameter load/order). StdLith's captured FE color-argument shift is **+1417**, while the final gl seed moves **+1436** (33318 -> 34754), showing why final seed cost must not be treated as the local parameter shift. GetBorderSize worsens 26 -> 275 and Memory 4 -> 6. Exact per-row counts for this header are retained in `header-summary.json`. Shared-header experiments were rejected on this consumer's strict losses; other consumers were not built. Any future viable shared-header completion must measure every consumer through the normal scope/gate.

CRT only retains 35/35 but supplies no strict gain (SetPixel 43 -> 115). Adding the evidenced dsys path, the memory include and CReal/CDReal typedefs to StdLith does not remove CreateColor's loss or change its five-gain outcome. Full clientmgr header closure alone is 35 -> 34, loses CreateColor, gains none; with StdLith it is 35 -> 34, loses BackupSurface, gains none. The initial manager attempts failed because the target TU lacks the managers/packet include dirs. `client_header_closure.py` then copied 43 genuine/reconstructed headers privately, adapting only quoted include paths using the established sibling clientde_impl search path, and both completed try --peers measurements. No canonical include directories were changed. These are rejected experiments, not portable winner files.

## Hypotheses, falsifiers, and next discriminator

* **Uniform small context (+/-512) is enough:** falsified for the complete color profile by its explicit first windows (all >512). Earlier OPEN classifications remain correct; their window was too narrow for joint closure.
* **Uniform wider context explains all eleven:** falsified for the ten-color profile over K=0..65535 (empty intersection), and Memory has a distinct untouched entry island. Do not reopen a single scalar family without new topology/ID evidence.
* **A common color mechanism with regional ID drift explains most rows:** supported strongly; predicted native term order and the measured +1739/+3728 regional probe close ten full functions, preserve all 35 strict peers, and leave the unrelated structural rows unchanged.
* **Back-end-only count/earlier inline rotor history explains these color orders:** falsified for the captured deciding recipes (all depend on one FE color argument); end-only +1739 changes no target byte count. CTX-12 can still matter when real source/header changes alter intermediate timing or topology.
* **Genuine bdefs/StdLith completion supplies a safe improvement now:** fails the peer requirement (five gains, CreateColor lost). Extra CRT/dsys/memory closure does not fix the loss. Complete shared client headers also lose a strict peer with no gains. These exact candidate families must not be repeated without a new discriminator.
* **Memory is a single key reversal, a queue tie, split/reload swap, or SETcc rotor issue:** no positive witness. Twenty-seven single key forces leave the entry island untouched; there is no queue tie or relevant split/reload/SETcc. The actual entry lowering/scheduling cause remains open; the evidence does not justify inventing a stronger allocator classification.

Next useful work is recovery of the genuine bdefs/client declaration closure **together with** the FE source form/count drift between WarpSolidColor and TransformTransparent (especially the still-structural InternalTransform body), and the strict BackupSurface/CreateColor constraints. Demand measured per-function FE IDs and all peer results for each change. A lone +1739 declaration block, moved prototypes, dummy locals, or the regional filler object is explicitly not a solution.

## Handoff / gate / images

**Winner: none. `search.py` result: none. `safe`: N/A.** Every genuine gain has a strict peer loss, so no candidate qualified for the requested one search. No promotion or verify-only gate was run. No accepted counters, manifests, provenance or canonical C++/headers were hand-edited. No commits or history operations occurred.

Only Client.exe TU objects were freshly compiled/diagnosed by this lane. Server.dll, d3d.ren, soft.ren, d3d.ren@sdk24.2a, soft.ren@sdk24.2a, softsnd.dll and ima.dll have no claimed before/after change and were not freshly rebuilt here. All eight-image protections, RVAs/sizes, NOT_LINKED/IGNORED, vtables, relocation/linker checks and conflicts remain required for any future real candidate; a local 45-row diagnostic is not an all-eight certificate.

Workflow failures were preserved rather than bypassed: the basename must be `clientde_impl_sys.cpp` (the stem alone does not resolve in agent context); `context --diff` refused the cached baseline because ServerMgr.obj `sm_LoadWorldProgress` at 0x25cdb changed from EXACT_MATCH to UNPROVEN. Temporary index-lock failures later cleared. Claim retry succeeded (`recon/results/20261031T152043280442Z-region-owner-988d9867dfbb.json`), and the HOT context retry is retained in `context-retry.json`. The Server baseline refusal remains a separate integration prerequisite, not a reason to weaken verification.

Reproducible lane drivers: `diagnose.py`, `profiles.py`, `model.py`, `predict_and_memory.py`, `check_probes.py`, `header_candidates.py`, `client_header_closure.py`. The lane report and JSON evidence are the resumable result. Diagnostic names/field interpretations are OURS; surviving source names and uncertainty are labelled above and in the copied source comments.

Returned immutable context handoff (not a search/gate result): `recon/results/20261031T153310415492Z-sol-cis-d4fd1b47373a.json`. `resume-final.json` confirms status `returned`.
