# Blood II calibration audit

2026-10-07; calibration-audit worktree, baseline `6161b65`. Main checkout and other lanes were read-only. This is an audit, not a reconstruction wave. Measurements and candidate receipts are in [calibration-audit.json](../recon/experiments/calibration-audit.json); bulky logs, frozen main-status snapshots, profilers and one-off measurement scripts are under ignored `build/calibration_audit/`.

## Current diagnosis: mixed

Convergence is slowing. Easy source/compiler discoveries have been consumed, especially in the renderer. However, the current process amplifies the slowdown by repeatedly assigning mature byte residues to isolated workers, failing to surface relevant negative evidence, and spending integration effort on small gains. New-TU runs with the same Codex lead recovered substantially better yields than residue runs. The evidence supports changing selection and ownership before adding automation or changing verification.

The supplied wall times are approximate. The table sums reported Server/Client or retail D3D/software strict function counts per lead-run hour; these are image/object rows, not distinct native functions, model tokens, or total parallel worker hours. Different evidence, toolchain discoveries, historical rules and model configurations confound comparisons. There is no adequate token/active-agent-time record for a defensible per-model-effort rate.

| Runs | Approximate strict rows / lead-run hour |
| --- | ---: |
| Engine phase 3; wave 4, Opus TU waves | 198; 237 |
| Engine waves 5 / 6 / 7, Codex | 49 / 40 / 12 |
| Residue swarm, 41 min / 58 min | 7 / 3 (last run: two distinct Client functions) |
| Engine new-TU / new-TU-2, Codex | 45 / 26 |
| Renderer phases 2 / 3 / 4 / 5 | 90 / 36 / 26 / 15 |
| Renderer phases 6 / 8 / 10 | 8 / 26 / 3 |
| Renderer phase 11 | Three distinct D3D gains in two hours; substantial unfinished work |

The standalone-proposal integration run is excluded from rate comparison: its roughly 0.6 hours omit proposal-production effort. These observations establish slowdown and a useful selection contrast; they do not establish that model substitution caused the slowdown.

| Potential cause | Assessment and evidence |
| --- | --- |
| 1. Natural difficulty / depletion | HIGH. Regenerated atlas native first-party coverage is about 74% Server, 54% Client, 14% D3D. Represented remaining bodies are larger; tiny residues have survived many families. Engine still has substantial unwritten regions. |
| 2. Insufficient evidence | HIGH. Client name-paired near seeds cover only 5,490 B (1% of its total); binary-guided routes cover 85,767 B and structurally related seeds 46,064 B. D3D has 186,092 B (70%) with no practical route. Older binary identity is evidence, not surviving source or a recovered layout. |
| 3. Compiler/codegen | HIGH for mature residues, not a universal explanation. `/O1` and `/O2`, Intel `Qip`, template instantiation and actual TU context matter. Controlled local edits changed strict peers outside the edited body. Broad frame/control-flow differences still indicate missing implementation evidence. |
| 4. Tooling | MEDIUM. Good strict gates and caching; weak failure diagnostics, disconnected histories, coarse cache dependencies, cached unsuccessful baselines, and a single mapped-function promotion interface limit use. |
| 5. Build/verification cost | LOW for warm exploration, MEDIUM for frequent small promotions. Warm searches are seconds; a successful all-eight gate is about two minutes. Repeating verify-only immediately before publication doubles its three clean builds. |
| 6. Fine-grained decomposition | HIGH. It fragments shared layout/inline-context recovery and favors the closest byte distance over expected strict yield. A source-file candidate already receives whole-module verification; decomposition is largely an assignment/interface problem. |
| 7. Orchestration | MEDIUM/HIGH. Coordinator reports ledger/LOG merge hotspots, repeated briefing, shared-status corruption and the two-hour supervisor cutoff. Isolated worktrees and one writer solve part of this already. No attempt was made to reproduce another lane's race. |
| 8. Duplicated approaches | HIGH. About 65% of successful agent observations repeat an earlier effective target output. Some are useful controls/falsifications, so this is not a 65% waste estimate. |
| 9. Stale rules | Historically HIGH; partly fixed. Private ordinary-source migration retired copy-range/public-export hygiene as a gate. Older waves spent effort on those requirements. Current rules still say both “prefer TU closure” and “one worker per function”; the latter fits local experiments poorly as the default assignment. |
| 10. Measurement/confounding | Material. Header/COMDAT rows, native RVAs, lead wall time and total model effort are different quantities. A run can increase rows without adding the same number of native functions. |

## Repository measurements

The pre-audit corpus contains 108 JSONL histories: 47 per-function agent histories with 612 variants, and 61 wave/manual histories with 336 top-level records. Grouped manual records describe additional variants; do not add summaries to raw records as independent builds. There are also 92 JSON files, including environment/patch receipts. Four wave histories contain UTF-8 BOMs; decoding with `utf-8-sig` recovered all twelve records, rather than treating them as corrupt.

Agent histories contain 580 observed builds, 24 compile-error outcomes and eight rejected candidates. Of the 580 observations, 374 repeat an effective output within the same function history. Recorded build times total about 30.6 minutes, with median 3.2 s, p90 3.4 s and maximum 13.1 s. Recorded compiler-cache counts are 77,319 hits / 1,064 misses (98.6% hits); failure records omit build timing/cache data, so these are incomplete compile totals.

Only nine function histories contain a strict target gain observation, covering ten function/image pairs and 53 repeated gain observations. An exact-symbol cross-check finds seven of those pairs in the baseline ledger. These are **not ten promotions**: candidates may regress peers or the other oracle, and some header/compiler identities need object/context interpretation. Roughly 61 candidate variants per observed gain pair, or 106 recorded compile misses per gain pair, are descriptive proxies only. A reliable attempts-per-promotion metric cannot be reconstructed from this heterogeneous history: promotion receipts and candidate histories lack a universal event join. Keep accepted gains separate from exploratory strict observations.

| Function/image plateau before audit | Successful observations | Best byte distance; first offset | Observations at that best | Last reported stagnant rounds |
| --- | ---: | --- | ---: | ---: |
| Client ReadByteFL | 27 | 4; 137 | 27 | 4 |
| Client ReadVectorFL | 11 | 4; 372 | 11 | 0 |
| Client SSMemStream::Write | 27 | 1; 98 | 19 | 7 |
| Client PopSmallest | 24 | 1; 33 | 9 | 0 |
| Client EncodeCompressRotation | 25 | 19; 175 | 19 | 0 |
| Client CSoundMgr::Update | 28 | 3; 1727 | 13 | 0 |
| Server ic_GetFileList | 35 | 1; 166 | 14 | 0 |

The search definition of “productive” includes any new effective output or supplied insight. A worsening output resets stagnation. Peer regressions do not prevent that reset. Novelty therefore measures exploration, not improvement or convergence. Among the latest historical non-strict observations, 55 have a measured first difference; median offset is 30. Those candidates are not necessarily the current canonical bodies. Full status JSON does not retain first differences, so it cannot supply a repository-wide current first-offset distribution without new comparisons.

Frozen main status agrees with the baseline ledger's strict counts. UNPROVEN size medians are 194 B Server, 432 B Client, 960 B D3D and 288 B software. Byte-comparable UNPROVEN rows distribute as follows; absent mappings/bindings and other failure classes are excluded.

| Image | UNPROVEN rows | Comparable rows | 1–9 differing bytes | 10–49 | 50–199 | 200+ |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Server | 51 | 34 | 5 | 15 | 9 | 5 |
| Client | 128 | 91 | 15 | 13 | 18 | 45 |
| D3D retail | 26 | 13 | 1 | 1 | 2 | 9 |
| Software retail | 31 | 11 | 1 | 2 | 1 | 7 |

These are represented source rows, not the entire remaining inventory. Regenerated atlas/leverage still ranks Client MoveObject, s_client, impl_common, S_Net and collision highly; several contain already-exhausted residues. Leverage rewards potential bytes/closure but does not consume failure history. Apply the measured blockage before commissioning another sweep.

Main `build/engine_wave{4,5,6,7}` and `build/renderer_phase{4..9}` reports were inventoried and representative final/failure reports read. Engine wave 6 documents a cached failed baseline requiring quarantine; wave 7 records publication/schema/include failures and several hygiene-only gates. Old calibration files contain 1,054 same-source positive pairs, with raw byte-weighted near/exact coverage 74.8% versus 3.2% negatives; coordinator reports a later 78.8% / 3.1%. Neither is a current precision estimate. The classifier is guidance, especially across inlining differences, and must not reject a source ancestor merely for a low score.

## Tool and workflow audit

| Real call / isolated probe | Wall time and result |
| --- | --- |
| Cold PopSmallest context, body/diff/seed/history/asm | 47.8 s, including fresh all-eight baseline |
| Warm contexts, body/diff/history | About 4.7–4.9 s |
| Canonical input hashing / cached baseline load | 0.075 s / 0.013 s |
| Warm all-eight build | 6.2 s; 266 object hits, zero misses |
| Same scratch plus an unreferenced metadata text note | 40.1 s; zero hits, 266 misses; identical canonicalized statuses |
| Successful neutral verify-only gate | 129.1 s; three clean all-eight builds, reproducibility passed |
| Traced PopSmallest rejection | 77.5 s; fresh baseline passed; candidate rejected for Server regression |

The metadata note was only in private timing scratch and was removed there. No source, oracle, ledger or proof input was edited for that cache test. `_tree_key` includes noncompiler files such as the ledger/provenance and arbitrary non-Markdown metadata; it is conservative across all suites. Changes to one private header likewise invalidate every cached object. `canonical_inputs` also includes documentation/ledger/provenance, making a new baseline identity even for noncode changes. This is safe but demonstrably overbroad. A dependency-filter experiment could save about 34 s per demonstrated false invalidation; do not implement exclusions until actual include inputs and cache correctness are tested.

The object key hashes the compiler driver executable and INCLUDE path string, but not the contents of installed compiler-pass binaries or standard headers from that environment. Its identity assumes those installations remain immutable. No stale toolchain-cache result was observed; clean promotion does not reuse this object cache. Include these dependencies in any cache-correctness experiment before narrowing the key.

Warm context profiling spent 4.8 of 6.3 profiled seconds in private-header closure discovery: 227 closure traversals, including repeated selected-suite work. This is a small absolute cost, not the principal convergence limit. Context packets are recomputed; baselines and objects are reused. Concurrent cold readers can build the same baseline redundantly; publication is atomic but does not serialize baseline production. Caches are worktree-local. Baseline code can store an rc!=0 result; cached failures need explicit diagnosis/invalidation.

`context --history` reads only the per-function suite JSONL. It does not read the 61 wave journals, LOG or phase failed-hypothesis lists. Engine LOG has 1,871 lines and ten phase documents total 1,790 lines. Stored predictions/falsifiers are usually good (597/612 agent records have them), but no shared cause/family exclusion drives selection. Returning a short relevant wave-reference list would address this concrete evidence-reuse gap; do not build a new evidence service.

Search locks individual histories and copies sources privately. Promotion holds one checkout-local lock, protects all eight images, independently rebuilds, checks ledger/peers/facts/vtables/conflicts, then journals publication. Keep these guarantees. Direct build scripts write generated status with ordinary `json.dump`; they are not a concurrent publication interface. One designated status writer per checkout remains necessary.

Current generated-symbol handling uses uniquely manifest-declared regex identities, and the neutral all-eight gate reproduced them successfully. The reported Intel mapping failure was not reproduced here. `ledgercheck.py` CLI is an **exact migration comparison**, expects all three suite snapshots, and intentionally reports added rows. Use the gate's monotonic strict comparison for reconstruction growth; don't reinterpret an exact-comparison exit 1 as a strict regression, or weaken either check.

There was one opaque, intermittent clean-baseline rc=1 refusal during the original PopSmallest gate call (39.4 s). Its tail lost the cause. A diagnostic clean all-eight build then passed (38.7 s, zero ledger failures), and the traced gate baseline passed. Cause remains unknown; attributing it to Intel hashes, concurrency or compilation would be speculation.

## Controlled experiment

Four remaining targets were chosen: the small, well-evidenced `si_GetClientRefInfoFlags` (easy-looking, not demonstrably easy), medium `HNode::Load`, stagnating `PopSmallest`, and `LMessageImpl::ReadObjectFL` with its coherent reader TU. Five local variants and two whole-TU proposals used the same source/flags/evidence. Each searched candidate compiled its owning TU for **both Server.dll and Client.exe**, reused the other 150 objects, and verified both complete engine images. Other suites were exercised by the gates, not the search results.

The Huffman TU proposal composed the same local lifetime changes tested individually. The LMessage TU proposal expanded the existing auto-reset algorithm at all fourteen real reader call sites and removed the now-unused helper. These are ordinary source hypotheses, with invented local edits labelled as audit candidates; no declaration padding, placement sweep, asm, pragma, volatile or flag change was used.

| Proposal | Server baseline → candidate; distance/first | Client baseline → candidate; distance/first | Strict collateral |
| --- | --- | --- | --- |
| Flags dword view; two equivalent spellings | UNPROVEN → UNPROVEN; 10/9 unchanged | UNPROVEN → UNPROVEN; 12/9 → 11/12 | None; both candidates reproduce one output |
| Load scoped child local | UNPROVEN → UNPROVEN; 32/37 unchanged | UNPROVEN → UNPROVEN; 141/6 unchanged | Save loses strictness in both images |
| Pop scoped loop index | EXACT → UNPROVEN; 0 → 1/38 | UNPROVEN → EXACT; 1/33 → 0 | Target Server regression; ineligible |
| Huffman composed TU | Pop as above | Pop as above | Save also loses strictness in both images |
| ReadObject local reset expansion | EXACT → UNPROVEN; 0 → 47/3 | UNPROVEN → UNPROVEN; 4/30 unchanged | Server target regression |
| LMessage reset expansion throughout TU | ReadObject as above; TU strict 44 → 29 | ReadObject as above; TU strict 29 → 27 | Includes lost helper/readers; Client ReadType and WriteDWord regress |

Seven candidates / six search invocations took 33.1 s, with 24.3 s recorded build time and fourteen compiler invocations (two per candidate). Preparation/context reasoning time was not separately instrumented. This experiment wrote no new native functions: one of four edited targets gained exploratory Client exactness immediately, but **zero candidates were strict-safe**. No amount of “fresh code matched” or first-pass yield for a newly recovered large region can be inferred from this sample.

Winner: none. `candidates/calibration-audit/pop_scoped_index.cpp` is an interesting diagnostic, not a promotion-ready winner. The unchanged official gate refused it because Server PopSmallest weakened. No publication/reproducibility claim was made for it. The unchanged-source neutral gate passed all eight images and independent object/status reproduction. The experiment exposes context dependence and falsifies these source families; it does not establish that function-level work outperforms authentic whole-TU back-evolution.

Fresh instruction comparisons separate two LMessage causes that a previous summary conflated:

- Six Client readers have four-byte reset residues: loads from packet +0x34/+0x38 and their subtraction/test registers are swapped, first offsets 137, 143, 30, 372, 30 and 49. Treat this as one shared reset schedule/context investigation.
- WriteWord/WriteFloat have four-byte base/index addressing residues at 106 in the expanded container copy loop. PopSmallest (+33) and SSMemStream::Write (+98) belong to the broader commutative-addressing family, but context-sensitive/opposite operand choices mean one global header edit is not established as a cure.

x87 operand/scheduling residues occur in collision, compression and transforms; older journals show repeated operand/local permutations with unchanged or broader differences. Broad renderer frame/extent/call deficits belong to missing helper/layout/ancestry recovery. A closer LT1 source/header or a genuine declaration/context recovery could affect multiple functions. Automating arbitrary declaration counts would add prohibited byte forcing, not leverage. Probe only real, evidence-supported declarations/includes/active source forms, and measure the complete TU distribution.

## Current workflow health

| Area | Rating | Reason |
| --- | --- | --- |
| Task decomposition | NEEDS WORK | TU/cluster ownership should be the default for source recovery; functions for bounded discriminators. |
| Orchestration | NEEDS WORK | Repeated briefing, merge hotspots, cutoff and fragmented integration; worktree isolation is sound. |
| Tooling | OK | Capable common search/gate; diagnostics and new-TU packaging need attention. |
| Caching | OK | Excellent warm reuse; broad invalidations and failed baselines remain. |
| Verification | HIGH | Strict dual/four-oracle, eight-image regression and reproduction gates work; transient failure remains unexplained. |
| Evidence reuse | NEEDS WORK | Wave failures and corrected diagnoses do not reach normal context/selection. |
| Stagnation handling | NEEDS WORK | Output novelty resets a counter even when convergence/peer safety worsen. |
| Model utilization | NEEDS WORK | Strong lead effort should recover coherent layouts/ancestry; cheaper local search needs bounded, falsifiable tasks. Token efficiency is unmeasured. |

## Biggest bottlenecks, ranked

1. Evidence and target selection: easier closures depleted, yet difficult residues remain attractive in leverage lists. Prefer missing coherent Client regions with actual ancestry/layout support.
2. Repeated local families without an improvement frontier or usable negative knowledge: many outputs repeat, while novelty can disguise stagnation.
3. Fragmented TU recovery: inline/shared-helper/declaration context and peer effects exceed a single body. Single-function mapping/gain requirements add new-TU packaging friction.
4. Orchestration/integration: generated ledger and shared LOG conflicts, repeated reads, and the two-hour cutoff discard unfinished region work.
5. Small-gain gate duplication, false cache invalidations and hidden error causes: measurable, but improving these alone will not restore early-wave yield.

## What should change now

Immediate process changes: give one owner a native TU or tightly related cluster; use one integrator/status writer per checkout. Give that owner a short evidence/failure handoff, linked to existing journals, rather than a requirement to reread all phase history. Reserve the last 15–20 minutes for gates and a resumable handoff. Merge ordinary source plus evidence, then rebuild the ledger against both parent claim sets; treat ledger as generated protected state, not a manually combined count. Use separate lane reports instead of concurrent LOG appends.

Run publication once when it is already authorized and reviewable; retain verify-only when an actual intermediate review needs it. Do not replace clean reproducibility with a trusted exploratory receipt. Retire already-obsolete public-export hygiene expectations in worker briefs. Keep native-RVA gains, bytes, duplicated rows, total agent/model effort and lead wall time separate; add token or active-agent-minute fields to existing run receipts when available, not a new telemetry framework.

One small tooling improvement was made here: `search.py` and `promote.py` now put compiler/worker failure lines before the unrelated verifier tail. None of 23 engine compile-error records retained a compiler error line; replaying an existing failed Huffman candidate now exposes C2664 and the actual pointer-template deduction immediately. This changes messages only, with no status/gate/cache/locking/verifier/publication predicate change. VC5/Intel/worker message checks and the real failed-candidate replay passed; the final neutral all-eight gate passed in 111.1 s, including independent status/object reproduction.

Minimal stagnation record, in the existing journal: **best candidate + per-image distance/first shape + strict-peer safety + tried family + blocking cause + evidence needed to re-enter**. Four practical causes suffice: missing source/layout; shared TU/compiler context; reference/binding proof; integration/tool failure. “Unknown” stays available. Change strategy when a family leaves the safe frontier unchanged; reopen for a closer ancestor, newly recovered caller/helper/layout, or a distinct falsifiable compiler hypothesis. This removes demonstrably repeated work without quotas or another classifier.

Next experiments: prospectively compare function and TU ownership on matched Client regions with the same evidence and total model-effort budget, then independently gate accepted gains. Measure first-compile strict fraction of newly written functions, native strict bytes/RVAs, peer losses, reasoning/compile cycles and integration time. The present controlled comparison is too small and contains no new-region writing to settle that question. Separately test compile-cache dependency filtering and per-packet include-closure reuse; prioritize only if measured aggregate time justifies them. Investigate the reset cluster once with its corrected instruction diagnosis before allocating another residue swarm.

Keep unchanged: shipping-oracle authority and read-only use; EXACT_MATCH/FUNCTION_MATCH_STRICT only; Server/Client and renderer SDK oracles; protected locations/sizes/NOT_LINKED/IGNORED/vtables/conflicts; all-eight promotion, clean reproducibility, isolated experiments, provenance and journaled deterministic publication. No verifier or proof normalization was weakened.

## Recommended granularity and agile reconstruction verdict

**Default: TU or cluster, with a strong model owning the hypotheses and integration.** Use a function task when the boundary, layout, context and discriminator are already established. Use a cluster for one shared helper/layout/inline cause. Use a whole TU for missing implementations or authentic back-evolution; preserve existing strict bodies and historical headers/flags. Use a subsystem for evidence/layout planning across native TUs, with TU-sized build/gate checkpoints. A hybrid is useful when cheaper workers test genuinely independent local hypotheses in private copies; they should not each rediscover the same type/context or publish shared state.

A stronger model can write a coherent region, compile, measure its match distribution and iterate. Early TU waves and later new-TU runs demonstrate practical feasibility. Success depends on close ancestry and recovered interfaces, not region size alone. Procedure: recover the native boundary and closest seed; state layout/version uncertainties; write the missing active region in private ordinary source; build all its images; classify the distribution into immediate strict matches, shared context differences, binding failures and broad source deficits; solve shared causes once; retain the safe strict frontier; gate a coherent checkpoint; leave an evidence-based handoff. Do not substitute a later-generation large body merely because its semantics look plausible. The incomplete renderer TU attempt demonstrates that a two-hour cap can be too short, and that unproven bulk code is not strict progress.

## Expected impact and final state

Expected impact: **moderate overall**, potentially large relative to an exhausted residue swarm, small from diagnostics alone. The same-era new-TU versus residue yields suggest useful upside, but not a return to early-wave rates or a quantified token saving. Natural difficulty and absent evidence remain.

Canonical strict coverage did not change: 3,971 image/object rows / 533,703 B. Zero canonical strict regressions; no candidate promoted, no commits, no main/other-worktree edits. Before/after counts are identical for every image:

| Image | Strict rows | Strict bytes |
| --- | ---: | ---: |
| Server.dll | 1,404 | 152,808 |
| Client.exe | 1,712 | 247,754 |
| d3d.ren | 183 | 39,264 |
| soft.ren | 130 | 15,888 |
| d3d.ren@sdk24.2a | 158 | 35,760 |
| soft.ren@sdk24.2a | 112 | 13,712 |
| ima.dll | 90 | 7,055 |
| softsnd.dll | 182 | 21,462 |

Changed files: this report; the two diagnostic-only agent scripts; one compact audit receipt; seven appended records across four existing engine function journals; seven content-addressed candidate texts and four environment receipts. No canonical C/C++, manifests, provenance, ledger, oracle, constitution, build script or verifier changed. Existing source ancestry was retained; audit edits are our hypotheses. Coordinator review/commit is the next publication step.
