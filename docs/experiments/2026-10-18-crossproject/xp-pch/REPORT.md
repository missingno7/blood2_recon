# xp-pch: causal PCH/front-end experiment

STATUS: DONE. Diagnostic experiment only; no reconstruction candidate or accepted-state change.

## Preregistered protocol (before any experiment compile)

[EVIDENCE] Read candidates/CODEX_COMMON.md, docs/GOALS.md, README.md,
docs/WORKFLOW.md, docs/object_residue.md section 2, docs/toolchain.md,
VC5-CTX-06, VC5-FLG-02, scripts/build.py, scripts/c2trace, and the read-only
blupi_recon/scratch/sol-xfer/FINDINGS.md. The legacy claim supplies count-equivalent
windows, not a unique measured ID delta. Blupi's create controls are neutral;
its cross-TU reuse control is +1. Neither determines Blood II's real-header delta.

[HYPOTHESIS P] For each of prophet.cpp and Gideon.cpp, a fresh automatic /YX
creation changes the c1 continuation seed by ONE TU-specific integer delta.
That independently measured delta, applied to the baseline c2trace key recipes,
predicts the changed expression decisions/functions. The old count-equivalent
windows suggest odd for prophet and 4 modulo 16 for Gideon, but no N is chosen
from those windows. Zero is an admissible measured delta and predicts neutrality.

[HYPOTHESIS H] RTM c1xx plus SP3 c2, under the real Object flags/headers,
is explained by ONE directly measured seed delta per TU, applied to the SP3
baseline. This is a bounded test of VC5-FLG-02, not a universal compiler claim.

Prediction/falsifier: measure gl continuation (and any naturally emitted $S)
before inspecting function differences. Lock predictions from baseline keys at
that delta. FALSIFIED if the measured delta fails to explain the changed set,
or any changed function lacks a corresponding predicted key-order change.
Also report false-positive key changes and any nonuniform symbol-ID/topology
changes; never replace a failing measured delta with a sweep-selected N.

Procedure: lane-only source/header copies; DSP Release and Release AddOn
Object /G5 /MT /W3 /O2 defines/includes; scripts/build.py --pch drop/ide
semantics; fresh private PCH per TU for creation and serial shared-PCH control.
Capture c2 IL through the existing read-only stub; use scripts/c2trace keys /
predict with all generated output redirected into this lane. No filler probes
or modified compiler executables. Compare uninstrumented outputs and verify
unperturbed c2 replay. Strict oracle gate is not run or claimed; no promotion.

All tools, evidence, scratch, logs and proposed KB/doc corrections stay here.

## Locked measurements and falsifier result

[EVIDENCE] `experiment.py measure` compiled 20 serial diagnostic TUs with the
real DSP flags, SP3/DX6 includes, and the copied game header tree. `inputs.json`
and `source-hashes.json` preserve identities. Each /YX capture created a fresh
PCH. `measurements.json` records commands, seeds, all six emitted $S names,
PCH size/hash and compiler return codes. `/FD` alone changes neither readout.

| TU/config | SP3 gl seed | /YX delta | hybrid seed | hybrid delta | hybrid $S delta |
|---|---:|---:|---:|---:|---:|
| prophet 2.1 | 6641 | 0 | 6957 | +316 | +298 |
| Gideon 2.1 | 6670 | 0 | 6986 | +316 | +298 |
| prophet NM | 6643 | 0 | 6959 | +316 | +298 |
| Gideon NM | 6672 | 0 | 6988 | +316 | +298 |

[EVIDENCE] /YX preserves all six natural $S suffixes in every row. The hybrid
values above hold both with and without /YX. A uniform front-end numbering
offset is already inconsistent with the two independent hybrid readouts.

[EVIDENCE] Baseline `keys` traces were captured and all `predictions/*.json`
were written BEFORE `outcomes.json` was generated. Existing c2trace `keys`
and `predict` APIs also recorded two-point predictions at 0 and exactly +316
in the per-function text files; no fitted-N scan was performed. The initial
/YX prediction is the empty changed set because the measured delta is zero.

| TU/config | /YX predicted / observed changed functions | hybrid predicted / observed |
|---|---|---|
| prophet 2.1 | none / AttackClose, AttackFar, Escape_RunAway | Close, Far, Escape, Fire / Close, Far, Escape |
| Gideon 2.1 | none / AttackClose | Close, Far / Close |
| prophet NM | none / AttackClose, AttackFar, Escape_RunAway | Close, Far, Fire / Close, Far, Escape |
| Gideon NM | none / none | Close, Far / Close |

[EVIDENCE] **P falsified:** 7 changed function instances are not predicted by
the measured zero delta. **H falsified:** the +316 prediction misses NM
Prophet Escape_RunAway and predicts four unchanged function instances
(Prophet Fire and Gideon AttackFar in both configurations). The 2.1 hybrid
has no false-negative changed function, but its predicted set still differs.
An expression-order flip need not change emitted bytes; that limitation does
not rescue either the missed function or the nonuniform measured IDs.

[EVIDENCE] All 16 baseline/changed-mode c2 key traces replay every captured
function payload exactly (36 functions per Prophet object, 43 per Gideon).
`--pch drop/ide` through the actual scripts/build.py entrypoint, without the
capture stub, independently reproduced all 8 TU payload sets. `/FD` alone is
payload-neutral. Prediction snapshots have 1 incomplete comparison per Prophet
and 27 per Gideon; they are explicitly retained, not treated as predicted.

[EVIDENCE] The first observed Prophet AttackClose key-input difference under
/YX has an unchanged front-end `_this` ID 6437, but a backend anonymous ID
6986 -> 6973 (-13). The gl seed stays 6641. The c2 function-entry sequence moves
AI_Mgr's inherited AI_STATE_* inline visits from before the Prophet constructor
to after the last Prophet function. The detailed entry/allocator investigation
is SECONDARY DIAGNOSIS, not replacement of the failed preregistered delta.

[HYPOTHESIS, secondary] Reordered deferred/inline work changes persistent c2
symbol allocation without changing the c1 continuation count. This explains
why a declaration-count sweep can imitate selected bytes while $S/gl stay
unchanged. The trace observation establishes the ordering/ID changes; it does
not yet establish every upstream PCH/front-end cause.

## Secondary causal discriminator (registered before intervention)

[EVIDENCE] Read-only c2 entry traces (`entries.json`, address 0x491050 at
0x4280e8) measure one backend cursor delta at the first AttackClose visit:
Prophet **-13**, Gideon **-12**, in both configurations. Unlike the gl total,
these deltas give exactly the observed changed-function sets when applied to
backend IDs only, holding front-end IDs fixed. This is retrospective, recorded
separately in `secondary-pch-key-predictions.json`; it does not erase P's failure.

[HYPOTHESIS P2] While replaying baseline fixed IL, override expression comparator
returns ONLY according to c2trace key recipes with that single measured backend
delta (FE=0). Prediction: complete payload equality with the /YX output for the
scoped functions, potentially the complete TU. Falsifier: any scoped function
still differs. No new N, no source/IL/compiler-file modification and no sweep.
All resulting objects remain diagnostic and never enter a linked game image.

[EVIDENCE, prior negative] Forcing only the first observed comparator reversal
does not reproduce any of the 23 changed function/mode instances, including
all 7 /YX changes (`interventions.json`). Multiple decisions may matter.

## Natural linked-image validation (unchanged strict comparator)

[EVIDENCE] Four complete SP3 ObjectDLL builds compiled all 134 TUs serially,
then linked normally. Both /YX builds changed the shared PCH after every TU:
134/134 creates/recreates in each configuration; no unchanged-PCH reuse.
`images/{21,nm}-ide/pch-lifecycle.json` records before/after size, mtime and hash.
The full-image target-TU payloads also equal the isolated captures.

[EVIDENCE] Four additional natural links use those SP3 source objects with
ONLY prophet/Gideon recompiled by RTM c1xx + SP3 c2. These are called
`hybrid-pair`, not full-project hybrid builds. They use ordinary link response
files and unchanged strict target verification. No diagnostic/forced object is
linked. All 8 hybrid TU payloads equal their corresponding captured controls.

| Linked image/configuration | Strict bytes / total | Strict % | Newly strict / lost strict vs stated baseline |
|---|---:|---:|---:|
| 21-drop | 638221 / 729709 | 87.46 | 0 / 0 vs 21-drop |
| 21-drop-hybrid-pair | 640909 / 729709 | 87.83 | 4 / 0 vs 21-drop |
| 21-ide | 660605 / 729709 | 90.53 | 337 / 101 vs 21-drop |
| 21-ide-hybrid-pair | 657773 / 729709 | 90.14 | 1 / 7 vs 21-ide |
| nm-drop | 635494 / 753142 | 84.38 | 0 / 0 vs nm-drop |
| nm-drop-hybrid-pair | 638182 / 753142 | 84.74 | 4 / 0 vs nm-drop |
| nm-ide | 654150 / 753158 | 86.85 | 264 / 116 vs nm-drop |
| nm-ide-hybrid-pair | 651990 / 753158 | 86.57 | 0 / 3 vs nm-ide |

[EVIDENCE] These independently reproduce the old SP3 percentage table:
Object 2.1 **87.46 -> 90.53%**, Object NM **84.38 -> 86.85%**. The unchanged
pecompare target-binding checks determine these strict classes. They are
diagnostic measurements, not accepted-state publication or a monotonic gate.
Detailed status/ownership changes, including map entry additions/removals,
are preserved in `image-status-changes.json`. Missing map entries are null.

| /YX changed target function | 2.1 strict before -> after | NM strict before -> after | first raw object difference |
|---|---|---|---:|
| Prophet AttackClose (848 B) | UNPROVEN -> FUNCTION_MATCH_STRICT | UNPROVEN -> FUNCTION_MATCH_STRICT | +0x70 |
| Prophet AttackFar (784 B) | UNPROVEN -> FUNCTION_MATCH_STRICT | UNPROVEN -> FUNCTION_MATCH_STRICT | +0x66 |
| Prophet Escape_RunAway (528 B) | UNPROVEN -> FUNCTION_MATCH_STRICT | UNPROVEN -> FUNCTION_MATCH_STRICT | +0x9e |
| Gideon AttackClose (528 B) | UNPROVEN -> UNPROVEN | unchanged UNPROVEN | +0x4f in 2.1; no NM difference |

[EVIDENCE] `outcomes.json` records every changed function's size, first offset
and byte distance for all 16 single-TU comparisons. `target-strict-changes.json`
preserves exact decorated names and strict statuses for all seven /YX changes.
Gideon's changed 2.1 body remains non-strict; no gain is invented for it.

## Secondary model outcome

[EVIDENCE] P2's falsifier did NOT fire. With FE IDs fixed, one directly read
backend cursor delta per TU (-13 Prophet, -12 Gideon) predicts all changed
functions and no extras across both configurations. On the trace prefixes
before the first reversal, **349/349 predicted key pairs** equal their actual
/YX pairs. Every changed function has an observed comparator reversal before
any structural divergence (`witnesses.json`).

[EVIDENCE] In fresh fixed-IL compiler-child runs, recomputing comparator results
with those same deltas reproduces the COMPLETE target TU function-payload set:
21 Prophet: 108 overrides / 36 functions; 21 Gideon: 20 / 43; NM Prophet:
99 / 36. No incomplete expression was encountered in the selected functions.
NM Gideon: 0 overrides / 43 equal functions is a neutral control, not an active
intervention. These 227 overrides exist only in debugger child memory.
`key-model-interventions.json` and the separately named diagnostic objects
preserve the result. None establishes relocation binding or accepted proof.

[EVIDENCE] Backend cursors at AttackClose entry are 6986 -> 6973 (Prophet 2.1),
6988 -> 6975 (Prophet NM), 6991 -> 6979 (Gideon 2.1), and 6993 -> 6981
(Gideon NM). These are read at 0x491050, not inferred from matching bytes.
For hybrid/no-PCH the corresponding cursor shifts are +327 for Prophet and
+326 for Gideon, contrasting with gl +316 and local-static +298. A single
uniform global offset is therefore the wrong model for the hybrid too.

[HYPOTHESIS] The upstream cause is changed front-end emission/defer order
affecting persistent c2 inline-allocation history. Direct traces establish
the moved visits, changed cursors and causal key-order effect; they do not
fully reverse-engineer why /YX selects that front-end emission order.

## Handoff / scope limits

STATUS: DONE. No ordinary-source winner: this was a compiler-context
experiment. Retain faithful /YX; do not adopt the hybrid pair (it reduces
strict bytes relative to faithful /YX in both images). See
`KB_DOC_CORRECTIONS.md` for coordinator-reviewed edits to VC5-CTX-06,
VC5-FLG-02, object_residue section 2 and toolchain build-procedure wording.

The preregistered scalar gl/$S explanation was falsified. The secondary
backend-only explanation is supported by direct IDs, exact changed sets and
causal intervention; it must not be mislabeled as a successful original
prediction. No filler declarations or count sweep were used. Hybrid-yx
comparisons are additional diagnostics; the locked hybrid prediction tests
use hybrid-drop versus SP3-drop.

Gate: the unmodified linked-image strict comparator ran for all eight images
above. The all-eight reconstruction promotion gate was NOT RUN (lane brief
forbids promotion); no gate acceptance/refusal or new accepted strict claim
is asserted. Canonical state and sibling files were not edited. No commit,
push, search receipt or context claim was written outside this lane.
All scoped compilation, linking and replay commands ran serially.
