# Lane xp-model — Experiment (d): allocator and scheduler transfer gate

Status: partial — Object allocator gate complete; no CShell phase-0 scheduler window was observed.

## Scope and prediction lock

The predictions below were written before any game-TU capture or c2 replay. They apply to the measured decisions in these two real game functions; they do not predict cross-profile object bytes.

### ObjectDLL allocator case

Target: `assets/blood2src/ObjectDLL/Debris.cpp`, `CDebris::ReadProp`, built as Object `Release AddOn` through `scripts/build.py` with the project `/G5 /MT /O2` profile and its IDE `/YX` procedure.

[EVIDENCE] The transfer findings report the same pinned VC5 SP3 `c1xx`/`c2` binaries in both projects, and identify the Object profile as `/G5 /MT /O2`. They also show allocator models agreeing in Blupi and Blood II on a shared `/O2` core, while warning that cross-flag byte predictions and workloads do not transfer.

[HYPOTHESIS — LOCKED] For every bounded allocator check exercised by `CDebris::ReadProp`, Blupi's allocator model will predict the c2 observation: queue insertions use descending signed priority then unsigned definition rank, with newest-first exact ties; graph-colour selections use the observed availability, copy preferences, neighbour profitability and compiler register order to reproduce the penalty vector and selected register; any captured cost, pressure/cut, late-demotion, stack-reference, packing or frame-home check will also agree with its published rule. Parts not exercised by this function remain untested.

Falsifier: any exercised model check disagrees with the captured decision or input-derived result, a replay changes function payloads, or the target function cannot be uniquely identified. A missing optional event class is untested, not a pass. No exact byte prediction is made.

### CShell phase-0 scheduler case

Target: `assets/blood2src/ClientShellDLL/ClientUtilities.cpp`, `GetRandom(int range)`, source lines 25–34, built as CShell `Release` through `scripts/build.py` with `/G5 /MT /Ot /Oi /Oy /Ob1` and its IDE `/YX` procedure.

[EVIDENCE] The transfer findings report the same pinned c2 binary and compatible P5 configuration, but limit SCHED-01 to integer, post-allocation, phase-0 windows with hard dependencies, zero priority boost and no soft/address-rewrite edges. The CShell profile differs from Blupi `/O2`; its byte predictions are not being transferred.

[HYPOTHESIS — LOCKED] Select the first phase-0 window intersecting lines 25–34 that is P5, integer-only, post-allocation, zero-boost, and has only hard edges. Before c2 schedules it, the published model will reproduce every observed node height, critical-path flag, base priority, ready insertion and P5 issue/pair decision, and its complete-DAG prediction will exactly equal the selected tuple sequence and cycles.

Falsifier: any in-scope model check or full schedule differs. If no qualifying window exists, the scheduler gate is inconclusive for this target; an excluded window will not be reclassified as a pass. No exact byte prediction is made.

## Measurements

The predictions above remain unchanged.

### ObjectDLL allocator case — measured

[EVIDENCE] `capture_game.py object-debris object "Release AddOn" Debris.cpp` built one TU through `scripts/build.py`, with its `/G5 /MT /O2`, `/YX` profile. Captured `CDebris::ReadProp` was uniquely identified as `?ReadProp@CDebris@@AAEDPAUObjectCreateStruct_t@@@Z` (compile index 4). The local compiler hashes are c2 `e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae` and c1xx `e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9`.

[EVIDENCE] The lane-adapted Blupi `colour_trace.py` recorded 132 events, zero final trace errors, and 13/13 model checks passed. This included all four queue insertions and the final queue order; both register choices and both penalty vectors; saved-register demotion; stack-reference history and weights; slot packing and frame offsets. The observed queue order was LR 17 (+50, rank 3), LR 18 (+22, rank 4), LR 15 (-4), LR 4 (-11). The selected registers were ESI for LR 17 and EDI for LR 18; the demotion pass removed EBX and EBP at score 0. The stack frame used 109 ordinary bytes.

[EVIDENCE] Independently, Blood II's local `scripts/c2trace` colour tracer recorded 225 expression-comparator calls, four queue insertions and two colour choices; its recorded queue orders and register/score predictions agree with the full-model trace. The original compile and the final full-model replay contain the same 16 function payloads. The lane-local full-model adapter matches by decorated function name and skips optional block-chain detail unless use chains are requested; the initial index-only attempt logged invalid reads in that optional detail path and was not scored.

[EVIDENCE] The Object falsifier did not fire for the decisions exercised. The exact-tie queue rule, positive singleton-overlap penalty, pressure/cut decisions and >128-byte density sort were not exercised here. Cost operands were recorded, but this function does not establish a new cost formula. Thus this trace supports transfer of the exercised queue, register-choice, demotion and stack-home rules only.

### CShell scheduler case — initial candidate inconclusive

[EVIDENCE] `capture_game.py cshell-clientutilities cshell Release ClientUtilities.cpp` built one TU through `scripts/build.py` with `/G5 /MT /Ot /Oi /Oy /Ob1` and IDE `/YX`. The captured overload `?GetRandom@@YAHH@Z` was uniquely identified. Its c1xx/c2 hashes match the Object capture and the pinned cross-project hashes. The lane replay preserved every function payload, but the scheduler tracer saw zero phase-driver callbacks and therefore no candidate window in source lines 25–34.

[EVIDENCE] This meets the lock's no-qualifying-window condition: the `GetRandom(int range)` scheduler subcase is inconclusive; it did not falsify SCHED-01.

### CShell scheduler case — follow-up candidate inconclusive

Target: `assets/blood2src/ClientShellDLL/FragInfo.cpp`, `CFragInfo::AddClient`, source lines 118–169, built as CShell `Release` through `scripts/build.py` with `/G5 /MT /Ot /Oi /Oy /Ob1` and IDE `/YX`. The body uses integer IDs/counts and a client-list traversal.

[HYPOTHESIS — LOCKED] Select the first phase-0 window intersecting lines 118–169 that is P5, integer-only, post-allocation, zero-boost, and has only hard edges. Before c2 schedules it, the published model will reproduce every observed node height, critical-path flag, base priority, ready insertion and P5 issue/pair decision, and its complete-DAG prediction will exactly equal the selected tuple sequence and cycles.

[EVIDENCE] The captured `CFragInfo::AddClient` TU replay preserved every function payload, but the scheduler tracer saw zero phase-driver callbacks anywhere in `FragInfo.cpp`. No qualifying window was observed, so this follow-up is inconclusive and did not falsify SCHED-01.

### CShell scheduler case — second follow-up candidate inconclusive

Target: `assets/blood2src/ClientShellDLL/MessageMgr.cpp`, `CInputLine::AddChar(DBYTE ch)`, source lines 562–575, built as CShell `Release` through `scripts/build.py` with `/G5 /MT /Ot /Oi /Oy /Ob1` and IDE `/YX`. The body has one integer bound check and byte-buffer/index updates.

[HYPOTHESIS — LOCKED] Select the first phase-0 window intersecting lines 562–575 that is P5, integer-only, post-allocation, zero-boost, and has only hard edges. Before c2 schedules it, the published model will reproduce every observed node height, critical-path flag, base priority, ready insertion and P5 issue/pair decision, and its complete-DAG prediction will exactly equal the selected tuple sequence and cycles.

[EVIDENCE] The captured `CInputLine::AddChar` function was uniquely identified as `?AddChar@CInputLine@@QAEDE@Z`. The scheduler replay preserved every function payload, but recorded zero phase-driver callbacks anywhere in `MessageMgr.cpp`; no qualifying window was observed. This follow-up is inconclusive and did not falsify SCHED-01.

[EVIDENCE] Across the three captures (`ClientUtilities.cpp`, `FragInfo.cpp`, `MessageMgr.cpp`), the adapter recorded no `0x40d9be` phase callbacks. Each trace replay preserved the captured function payloads. The scheduler predictions remain untested on Blood II input so far.

### Scheduler adapter positive-control lock, before tracing

Control: the read-only published Blupi `DrawButtons` capture at `D:/Prog/blupi_recon/scratch/sol-sched/captures/baseline-c2c916d61112`, source-line window 636–643. Only its capture files will be copied into this lane; the sibling tree remains read-only.

[HYPOTHESIS — LOCKED] The adapted scheduler tracer will observe the P5 phase-0 window, register a complete-DAG prediction before scheduling, and reproduce the observed heights, priorities, ready insertions, pipe/pair checks and exact selected tuple/cycle sequence.

Falsifier: no phase/window callback or any in-scope local/full-schedule check differs. This is only an adapter positive control, not Blood II transfer evidence.

[EVIDENCE] The read-only Blupi control produced 1,020 trace events. Window 130 was a 66-node, complete all-hard-edge P5 phase-0 graph; the model prediction was registered at window entry. Offline model validation passed 66 heights, 66 critical-path flags, 66 priorities, 193 ready insertions, 167 pipe attempts and all 64 selected tuple/cycle decisions. There were zero failures, and replay payload equality was verified. The positive-control falsifier did not fire.

## Transfer decision and documentation recommendation

[EVIDENCE] Object transfer is supported for the measured queue, register-choice/penalty, saved-register demotion and stack-home/packing decisions in `CDebris::ReadProp`. This does not validate exact-tie insertion, pressure cuts, the >128-byte density sort, all allocator paths, or byte predictions under other flags.

[EVIDENCE] SCHED-01's adapter and complete-DAG predictor pass the published Blupi control. The requested Blood II CShell gate is still inconclusive: no phase-0 scheduler window was emitted in the three captured `/Ot /Oi /Oy /Ob1` CShell TUs, so no SCHED-01 decisions were compared against Blood II.

[HYPOTHESIS] The CShell profile's omission of `/Og` may explain the absence of phase-driver callbacks. This is not established as the cause. Recommend adding a context limitation to the scheduler KB/docs: the Blupi `/O2` validation does not establish scheduler reachability under Blood II CShell flags; retain the SCHED-01 transfer as open until a real CShell phase-0 window is observed. Record the bounded Object allocator transfer as separate flag-scoped evidence. No shared docs or KB were edited in this lane.
