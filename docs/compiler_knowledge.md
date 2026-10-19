# Compiler knowledge base (VC5 first, ICL separate)

Evidence-backed rules about how the historical compilers turn source into the bytes we must match, with
retrieval wired into the matching workflow. Guidance only: strict status still comes only from engverify and
the promotion gate. Established 2026-10-16.

| what | where |
|---|---|
| VC5 rules (reviewed, edited by hand) | `recon/knowledge/compiler/vc5.json` |
| ICL renderer rules (kept separate) | `recon/knowledge/compiler/icl.json` |
| corpus measurements + tag model (derived) | `recon/knowledge/compiler/vc5_corpus.json` (`vc5mine.py publish`) |
| real historical fixes (validation set) | `recon/knowledge/compiler/vc5_history_cases.json` |
| portable reference for other VC5 projects (generated) | `docs/vc5_compiler_reference.md` (`compiler_kb.py portable`) |
| extractor, retrieval, CLI | `scripts/compiler_kb.py` |
| perturbation miner (diagnostic, scratch only) | `scripts/vc5mine.py` |
| held-out and history evaluation | `scripts/compiler_kb_eval.py` |
| tests | `scripts/test_compiler_kb.py` |

The rule files are WARM reviewed facts: `knowledge.index()` ignores them (no `id`/cluster), GC never collects
them, and no proof script reads them, so editing them changes no build identity.

## Using it while matching

```powershell
python scripts/agent/context.py FUNC              # packet: coarse hints from the stored residual class
python scripts/agent/context.py hints FUNC        # build-based: symptom tags + ranked rules per image
python scripts/compiler_kb.py try FUNC --body candidates/me/body.cpp [--module Server.dll]
python scripts/compiler_kb.py rule VC5-CTL-03     # full rule: evidence refs, experiment, limits
python scripts/compiler_kb.py query --text "memcpy struct copy" [--symptom native_calls_more]
python scripts/debug_sibling.py GrowDim           # Shogo /Od body (name, symbol or Server RVA; candidates if unmapped)
python scripts/vc5phase.py bisect MoveObject.cpp GrowDim --src CAND   # where a count window holds (VC5-CTX-03)
python scripts/vc5phase.py listing Server.dll MoveObject.cpp          # /FAs listing: constants, temps, line map
python scripts/c2trace/c2trace.py build-stub                          # once; then per TU / function:
python scripts/c2trace/c2trace.py capture NAME Huffman.cpp --module Client.exe [--src CAND]
python scripts/c2trace/c2trace.py assigns NAME PopSmallest --module Client.exe   # c2.exe temp register choices
python scripts/c2trace/c2trace.py shift NAME PopSmallest --module Client.exe     # rotor step that closes a residue (VC5-RA-01)
python scripts/c2trace/c2trace.py colour NAME PopSmallest --module Client.exe    # SIB inputs/sort keys, callee-saved picks (VC5-RA-06/07)
python scripts/c2trace/c2trace.py keys NAME PopSmallest --module Client.exe      # expression-key comparisons with symbol ids
python scripts/c2trace/c2trace.py predict ... --native-profile                   # id shifts / declaration cost giving the native order (VC5-CTX-10)
python -B scripts/c2trace/costs.py NAME --function F --json OUT          # per-block crowding sum = range priority (VC5-RA-15)
python -B scripts/c2trace/tiesweep.py enum|sweep|flip NAME ...            # queue tie vs cost quantity (VC5-DIA-02)
python -B scripts/c2trace/freelist.py trace|force NAME ...               # split fragments, boundary reload order (VC5-RA-14)
python -B scripts/c2trace/booltemps.py NAME                              # SETcc temp routes pref/rotor/rotor-skip (VC5-RA-16)
python scripts/agent/receipts.py --stage "20261017T*" > list.txt     # commit: receipts + the fact files they need
```

`try --body` takes a braced body or a whole definition; without a manifest anchor it uses the accepted strict
row's RVA.

* `try` compiles the TU in scratch with a candidate body (seconds) and prints the remaining instruction diff,
  differing bytes and ranked rules. `search.py` stays the regression-checked step; its output lines and
  receipts now carry `hints=` rule ids for every non-strict image.
* Hints come in three lists: `likely` (rules calibrated on the corpus, with a relative `corpus_score` -- not a probability),
  `also_consider` (rules whose symptom predicate matches but which the corpus cannot calibrate, ranked by tag
  specificity) and `already_falsified` (inert spellings: do not spend experiments there).
* Symptom tags describe NATIVE vs OURS (`regalloc_only`, `reorder_only`/`store_reorder`, `x87_operand_order`,
  `sib_order`, `native_more_loads`/`native_fewer_loads`, `native_calls_more`, `block_reorder`, `branch_flip`,
  `ret_count_differs`, `condition_mirrored`, `condition_differs`, `immediate_differs`, `displacement_differs`,
  `bool_idiom`, ...; full list in the `compiler_kb.py` docstring). Relocated fields are normalised (object
  DIR32 fields get an in-image sentinel; in-function switch tables their linked value and are cut).

Practical reading order for a residue: a register/x87/SIB-only diff is usually TU context (VC5-CTX-01) — prove
it with a count probe before touching the function; if no probe reaches it, it is source form (the rule says
so). Load-count, store-order, branch-layout, exit-structure and call-list diffs are source form in the
function: apply the rule, check an unoptimised sibling body (VC5-DIA-01). Constant/condition/offset diffs are
real differences (VC5-SEM-01).

## Rule format and evidence tiers

Each rule: `id`, `section`, `title`, `tier`, `scope`, `applies.opt`, `symptoms` (machine predicate over tags:
`any`/`all`/`none`), `symptom`, `construct`, `explanation`, `experiment`, `not_when`, optional
`portable_example`/`portable` overrides, `evidence` (`examples` with function, image and receipt/commit/doc
reference; `refs`; `corpus_transforms` naming the miner transformations that measure it), `keywords`.

* Tiers: PROVEN (strict gains in real code), CORPUS (measured by perturbing strict functions), MICRO (compiler
  micro-experiment), INDICATED, HYPOTHESIS, FALSIFIED.
* Scopes: general, optimization-specific, tu-context, project-specific (excluded from the portable doc),
  hypothesis, negative.
* Evidence is by reference (receipts, `git:` commits, LOG/doc line ranges); no function bodies are copied.

## How it was built

1. **Audit and consolidation** of `docs/vc5_codegen_map.md`, `docs/vc5_phase_model.md`, `docs/object_residue.md`,
   `docs/toolchain.md`, the frozen `recon/engine/LOG.md`, the 205 falsified/blocked families and 1,306 insights of
   the receipt index, 95 source-changing commits (63 attributed strict-gain levers) and the agents' private memory
   notes (which held most of the 2026-10-12..15 source-form rules and were not reachable by other agents).
2. **Perturbation mining of the strict corpus** (`vc5mine.py`): 23 mechanical rewrites applied to bodies of
   1,457 already-strict engine functions in 111 TUs, both images (Client /O2, Server /O1): 14,074 variants,
   13,661 compiled, 2,951 changed the target; plus 1,288 count-shift probes (26,460 strict function-probes).
   Each change records the symptom tags and collateral changes in other functions of the TU. TUs are split
   train/test by path hash (19 test TUs); the tag model uses train only.
3. **Retrieval**: Bernoulli naive Bayes over tags for corpus-backed rules (uniform prior over rewrites that
   visibly change code), predicate matching weighted by tag specificity (-log base rate) for the rest. Chosen
   after the first, purely hand-written predicate ranking measured below the frequency prior.

## Validation (2026-10-16)

| test | cases | top-1 | top-3 | baseline |
|---|---:|---:|---:|---|
| held-out perturbations (test TUs only), all mapped | 508 | 60.4% | 78.1% | frequency prior 28.5% / 68.7% |
| same, macro-average over 9 rewrites with >= 10 cases | | 59.9% | 80.4% | prior: 0% on 6 of 9 |
| semantic controls (constant / comparison changed) -> VC5-SEM-01 | 145 | 84-90% | 85-93% | |
| context control (count shift only) -> VC5-CTX-01 | 77 | 53% | 56% | |
| real historical strict gains, pre-fix source replayed | 75 | 27% | 43% (48% of the 5 shown) | |
| same after pass 2 (exact TU-call tags, 77 cases) | 77 | 27% | 40% (47% shown) | pass-1 tree 28/41/47 |

* First (hand-written predicates) version: 31.9% / 48.2% held out, below the prior — kept as the reason for the
  calibrated model. Relocation normalisation (found by the real-object test) raised held out to 58.7% / 78.2%.
* History replay is the honest real-world number: strong where the corpus calibrates the lever (store order 89%,
  cached-local both directions 77-80%, branch order 83%, TU context 75% top-3), weak for wrapper/inline-budget,
  loop-form, macro and boolean levers (0-20%): their symptoms are generic (`size_differs`, `structural`), so use
  `query --text` and the debug body there. 10 of 93 historical gains had identical code before the fix
  (binding/context gains elsewhere in the TU).
* Extractor audit: 3,848 strict engine functions -> 98.3% give no tags; the rest are mostly compiler-generated
  `_$E*` initialisers whose inventory size disagrees with the object.

## New empirical findings (corpus, all in `vc5.json`)

* Fully inert in both modes (0 of 150..1,022 compiled sites changed): `if (!x)`/`x == 0`, `if (x)`/`x != 0`,
  `x++`/`++x`/`x += 1`, `p[i]`/`*(p + i)`. Near-inert: local renames (0% /O2, 1-2% /O1), declaration swaps (1-2%),
  for->while (0% /O2, 2% /O1), compound assignment (2-3%), arithmetic operand order (2-6%).
* Visible: if/else inversion 87-90%, adjacent statement swap 77-84%, member-wise copy vs struct assignment 100%,
  chained vs separate zeroing 100%, cached local vs direct access 59-73% (both directions), `?:` vs if/else
  (78% /O1), comparison operand order 18-20% (not commutative for VC5, unlike arithmetic).
* TU coupling: one extra declaration before the file moves 1.1-1.2% of strict functions per probe; adding a
  local moves other functions of the TU in 16% of /O2 cases; `else` after a returning `if` is almost never
  visible in the function itself (3-6%) but moves other functions in 6-20% of cases.

## Application to unresolved functions (2026-10-16)

Promoted through the gate (two `DPlayDriver2.cpp` promotions, zero losses): Client 2209 -> 2213, Server 1635 ->
1640 strict (+9 rows, 1,775 B): EnumerateSessions and JoinSession (VC5-CTL-03 separate guard returns +
VC5-EXP-01 HRESULT local; attribution: each lever alone leaves 17-206 B), SetDesc (VC5-EXP-10), GetPublic
(VC5-INL-03 + ORD-01), Term (VC5-MAC-04), all from /Od sibling forms (VC5-DIA-01); InitializeAddress Server
108 -> 5 B with Client kept strict (VC5-FLG-06 memcpy by mode). Each had 3-4 earlier unsuccessful region
attempts; today 1-4 variants each.
Falsified/negative: the calibrated VC5-CTL-01 hint for EnumerateSessions Server (block reorder was a downstream
effect of the merged guard); the Read*FL load-order family is count-unreachable (so source form, not context;
insight receipt 20261016T193458520512Z); HNode::Load exposed an extractor false positive (`and [m],0` counted
as a read; fixed) and an open zero-register-CSE pattern (VC5-EXP-09, hypothesis). Partial, recorded for
resumption: ReceiveClient (Server 177 -> 117, Client 416 -> 46), ConnectTCP (58 -> 28 / 132 -> 72).

## Pass 2: knowledge-assisted matching (2026-10-16)

Strict: Client 2213 -> 2232 rows (335,514 -> 339,802 B), Server 1640 -> 1648 (185,643 -> 187,258 B); zero strict
losses (every promotion through `promote.py`). Closed: all of `DPlayDriver2.obj` except `??_GOursDPlayService`
(ReceiveHost, ReceiveClient, ConnectTCP, InitializeAddress, the inline ctors/dtors and the template copies they
release), `lasm` internal_Printf (both images), `clmessagehelper` WriteHStringArgList.

What the KB contributed, honestly: the levers that closed functions were VC5-DIA-01 (write the complete /Od
statement form), VC5-INL-05 (inline members: /O1 calls, /O2 expands), VC5-CTL-07 (new: loop failure exit as
else-return/break), VC5-CTL-03 (per-guard evidence) and VC5-CTX-03 (anchor bisection: internal_Printf needed the
library prototypes before line 149). The calibrated `likely` list was right for none of the closing levers;
the exact TU-call tags (`ours_calls_tu_function`/`native_calls_tu_function`, compared by native RVA) were the
retrieval change that pointed at INL-05 directly. Misleading: CTL-01 for merged guards (pass 1), mechanical
guard splitting for ConnectTCP's lobby guard (58 -> 152 B), inlining `~OursDPlayService` (VC5-CPP-05: sibling
vtables bind ambiguously).

Measurements:
* Repair sweep (`vc5mine.py repair`): each KB transformation applied alone to the 185 unresolved engine
  functions, 3,682 variants: 37 small improvements, **0 strict**. Single mechanical levers do not close real
  residues; levers are jointly necessary (VC5-DIA-01).
* Retrieval: name-based TU-call tags gave false positives (replaced by address-based ones); promoting
  `bool_idiom` by evidence lowered history top-3 (reverted); giving the new `stack_slot_differs` /
  `x87_sign_form` tags the evidence lead lowered history top-1 28% -> 23% (they fire inside large structural
  diffs; kept as plain predicate tags).

Parked with evidence (next experiments in the rules named):
* GrowDim (Server 13 B): exact with the debug body's separate half-range local (VC5-LOC-03), but that symbol
  costs Client MaybeCollideWorldModel; K = 5..7 extra symbols anywhere from the file top to line 1346 keep every
  function strict in both images (VC5-CTX-03) -- look for genuine missing declarations, not filler.
* CollideAgainstObjects (Server 5 B): `a + b*0.5f` compiles to a folded `-0.5`/fsubr; 13 spellings and the TU
  constant table ruled out; parenthesising the product changes evaluation order (VC5-X87-03, hypothesis).
* FitIntoPushawayPlanes, collision.cpp dot products: front-end count windows conflict (no K keeps all).
* effects Rotate_Init (>= 11 symbols before it), model_GenerateGeometry (24..39 before line ~1000),
  gr_SetupTransformation (1 symbol), internal_Pow / CheckIntersectOnMovement (count-unreachable: source form),
  CSoundMgr ctor (CPacket header family), w_DoLightLookup (best private 839 -> 539 / 1174 -> 959),
  ic_ReadCompressWorldPosition (x87), ours_InterpolateAnimNodesRecursive (VC5-CPP-06 atexit stubs).

## Compiler study: how c2.exe decides (2026-10-18)

Codex study lanes traced VC5 SP3 c2.exe (read-only binary, debugger perturbations in process memory only) and turned
the mechanisms into rules and `scripts/c2trace` commands; every claim below was verified causally (forcing one
compiler decision changes exactly the predicted bytes) and by locked predictions.

| Mechanism | Rule | Tool |
|---|---|---|
| Temp registers: preference, per-function eax/ecx/edx rotor, first free (blupi_recon) | VC5-RA-01..05 | `assigns`, `shift`, `map` |
| Commutative operands (SIB base/index, x87 operand order) sorted by hashed symbol-id keys, F(id) = (id ^ id>>16) & 0xffff | VC5-RA-06, VC5-X87-04 | `keys`, `force` |
| Callee-saved registers: graph colouring scored by copy affinity, queue by priority then reverse-tuple ordinal | VC5-RA-07 | `colour` |
| Inline expansion renumbers callee symbols by hash bucket (id & 1023) | VC5-RA-08 | (trace scripts in candidates/codex-dynarray) |
| Count windows = inequality on hashed ids (not a period); front-end vs back-end domains; required genuine declaration cost | VC5-CTX-10 | `predict --native-profile`, `probe` |
| x87 lowering by stack residence, fxch by the physical permutation pass | VC5-X87-04 | `x87 [--physical]` |

Applied the same day: internal_Equals (shift said +2 temps; the debug form adds exactly 2 -> strict), Rotate_Init
(predictor said genuine cost +15; the ancestor include plus registration prototypes give exactly +15 -> strict).
Insight: PopSmallest needs opposite comparison results in Client and Server from identical ids, so no declaration
count fixes both: the original builds differed in per-image context. Residue map of all 59 small engine rows
(candidates/codex-residues): register choice and x87 order dominate; every count window is a front-end one.

## Cross-project experiments (2026-10-18, sibling project Speedy Blupi 1, same c1xx/c2)

| Experiment | Prediction / falsifier | Result |
|---|---|---|
| (a) LINK 7303 host-CRT control (docs/experiments/2026-10-18-crossproject/xp-link) | historical CRT reproduces oracle import order -> 7287 attribution falsified | **Falsified the attribution**: CShell 128/128 and Blood2sv 375/375 INT/IAT slots with the VC5 SP3 msvcrt (modern host 52 / 24); .res placement decides Cvtres Rich order (VC5-LNK-01). The 7287 export stamp stays genuine. |
| (b) per-function resets vs persistent ids (docs/experiments/2026-10-18-crossproject/xp-reset) | resets identical, generated ids shift, every byte change key-mapped | **Held**: all sampled resets pass; 16 changed offsets in NetMgr/SoundMgr all mapped to key comparisons over inline-renumbered ids (VC5-RA-13, RA-08). |
| (c) /YX and RTM-c1xx hybrid with $S readout (docs/experiments/2026-10-18-crossproject/xp-pch) | one measured front-end delta predicts the changed set | **Scalar falsifier fired**: /YX front-end delta 0, back-end cursor -13/-12 predicts the set (349/349); hybrid gl +316 vs $S +298 (VC5-CTX-06, FLG-02 corrected). |
| (d) allocator / scheduler model transfer (docs/experiments/2026-10-18-crossproject/xp-model) | locked predictions hold | Allocator 13/13 on ObjectDLL CDebris::ReadProp; scheduler unreachable in three CShell functions (no phase driver under CShell flags). No falsifier fired. |

## Blupi VC5 transfer (2026-10-19)

Speedy Blupi 1's allocator findings (blupi_recon@7a500f2) were classified against this KB and tested on Blood II
(docs/experiments/2026-10-19-blupi-transfer/REPORT.md; return handoff BLUPI_HANDOFF.md there). New rules VC5-RA-14/15/16,
DIA-02, EXP-12, NEG-05; corrections to RA-01 (**rotor off under /O1**), RA-03, RA-09, RA-11, EXP-09. Strict gain:
pal2_ArePalettesEqual 13 -> 0 B through block membership of the loop advances (RA-15). Code-neutral quantity witness:
if/else vs `?:` for a result local changes pooled-constant priorities with identical bytes.

## Extending it

* New lesson from a strict gain: add or extend a rule in `vc5.json` (evidence = receipt path or `git:` commit),
  then `python scripts/compiler_kb.py lint`, `python scripts/compiler_kb.py portable`,
  `python scripts/test_compiler_kb.py`.
* New measurable construct: add a transformation to `vc5mine.TRANSFORMS` (+ `t_<name>`), name it in the rule's
  `evidence.corpus_transforms`, then `python scripts/vc5mine.py run --jobs 16` (~10 min),
  `python scripts/vc5mine.py publish`, `python scripts/compiler_kb_eval.py` and `--history`. Never tune
  predicates on the test split; report evaluation changes with their before/after numbers.
* New historical cases: append to `vc5_history_cases.json` (commit, decorated function, TU, image, lever, rule ids).
* Another compiler: a new `<compiler>.json` with the same schema; `compiler_of()` routes by module toolchain/flags.

Limitations: the corpus is one codebase (late-90s game C++); the tag model knows only its 23 rewrites;
history replay compiles the parent tree with its own manifest, so header context differences can blur it;
symptom tags are heuristics on instruction alignment.

## Verified Blupi transfer checks (sol-xfer, 2026-10-18)

[EVIDENCE] Provenance: blupi_recon@303e9742c06bad9b2d966f7c25a43b89202c9746 (source inputs),
docs/SYMBOL_ORDER.md, ALLOCATOR.md, SCHEDULER.md, HISTLINK.md and LINK_ICF.md;
docs/COMPILER_STUDY.md at 21fb0292618fe636917e54e12d2872fbaf8f4787 includes the latest
sol-env summary. Full experiment/provenance: blupi_recon/scratch/sol-xfer/
FINDINGS.md and provenance.json. This patch was prepared against Blood II
4e3f16bcc523bf981e9a521b4b2f3efa75b4acf1; no Blood II build was performed.

[EVIDENCE] Fresh micros through Blupi tools with our Object and CShell flag
sets reproduce Blupi's declaration and statement ID costs (VC5-CTX-11).
The c1xx and c2 hashes match the Blood II tool inventory exactly. Those flags
are not equivalent: saved-register/stack/key-call micro payloads agree between
the two /O2 profiles but differ under /Ot /Oi /Oy /Ob1. Do not transfer exact
code or corpus rates across these settings from binary identity alone.

[EVIDENCE] Blupi's serial 19-TU shared-/YX rebuild recreates every PCH and
changes no function payload or emitted $S suffix; event stays $S33910.
A shared-header positive micro uses A's PCH in B and adds one ID, whereas
same-TU reuse does not, under all three flag sets. /YX's non-neutrality is
context-specific (VC5-CTX-06), not a guaranteed nonzero shift.

[EVIDENCE] sol-env's per-function rotor/LR/value-number/web resets do not
reset c2's TU-wide generated-symbol counter (VC5-RA-13). These findings
exclude inherited rotor history, not inline-renumbered symbol-ID history.

[EVIDENCE] Blupi's unchanged LINK 5.10.7303 imports MSVCRT qsort; changing
only the host CRT changes ICF survivors and import INT/IAT order. The Rich
writer counts all loaded modules, including weak OLDNAMES aliases and members
later discarded by REF. Existing modern- and historical-host EXEs both have
Rich order (0,268) then (6,1668,1), directly contradicting a universal
"7303 emits Cvtres first" rule. This does not resolve exporting-DLL ordering
or compare unavailable 7287 against 7303 on identical inputs/host. An EXE
without exports records no Linker510 export-object stamp; its linker build
cannot be inferred from that absence.
