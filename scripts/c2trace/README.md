# c2trace

Diagnostic toolkit for the pinned VC5 SP3 c2.exe (SHA-256 e75aecaf...0515fae). Run commands from the repository root.
Captures, replay objects, count probes and debugger temporaries are stored under `build/c2trace/` (`cap/`, `probes/`,
`tmp/`, `alloc/`). The captured compiler and shipping game images remain read-only.
(Paths fixed 2026-10-19: this file had been committed with a study lane's `candidates/codex-x87/` paths.)

New command:

```text
python scripts/c2trace/c2trace.py x87 NAME FUNCTION [--module Client.exe|Server.dll] [--json OUT]
python scripts/c2trace/c2trace.py x87 NAME FUNCTION --physical [--json OUT]
```

`x87` captures the ordered inputs, virtual stack top/aliases, arithmetic
lowering calls and resulting machine opcode. It checks the residence/reversal
decision table at c2 0x462ba7 and opcode table at0x45f3df against captured
inputs. It refuses a changed compiler hash, changed unperturbed function code,
missing return, or a model disagreement. Full snapshots include operand kinds,
source/front-end names where available, per-function LR IDs, descriptors,
definitions, and the stack array. Overflow/flush plans also identify the selected
virtual spill slots and the alias/byte-overlap inputs. All compiler field/routine
names are OURS.

For commutative operand order, use the existing `keys` -> `predict` -> `force`
workflow. The lane's `keys` snapshots additionally record the operand's 16-bit
type field; `(type & 0xf000) == 0x4000` identifies float operands at these
comparisons. Keep caller0x409324 (actual merge-sort comparisons) separate from
other comparator consumers. Original source term spelling does not determine
the sorted order. See `candidates/codex-x87/REPORT.md` for isolated controls and held-out checks.

`--physical` independently replays the later0x46333c permutation pass from
ordered aliases, required stack positions, types and opcodes. It checks the
complete physical stack state, operand descriptors and inserted `fxch` sequence
at each visited instruction. This pass is not invoked for every function: a
zero-event trace is reported as not invoked, not a successful check. The tool
does not claim complete upstream scheduling, global FP retention or generic
frame-slot reuse. A causal key-sort intervention can change these downstream,
as demonstrated by the entire
19-byte `ic_EncodeCompressRotation` residue disappearing, but the forced object
is still only a diagnostic and must never enter a reconstructed build.

Three additional `predict --native-profile` shapes are recognized, with refusal
for unrecognized or ambiguous inputs:

```text
python scripts/c2trace/c2trace.py predict impl_common-Server ic_UncompressSuperRotation --native-profile
python scripts/c2trace/c2trace.py predict impl_common-Client ic_EncodeCompressRotation --native-profile
python scripts/c2trace/c2trace.py predict SMoveAbstract-Client MoveAttachments --native-profile --domain back_end --max-shift 512
```

The first profile constrains only two of four rotation bytes. The other two
were isolated by a single comparison reversal removing the complete target
residue. Profile shifts are conditional on fixed expression topology and fixed
definition-free internal LR numbers, as in the inherited counter model. Genuine
inline/local/header context can change those assumptions; declaration filler is
never a source candidate.

Offline checks run from the repository root:

```text
python -m unittest discover -s scripts/c2trace -p "test_*.py"
```

`c2trace` is a diagnostic toolkit for the pinned VC5 SP3 compiler. Run commands
from the repository root. Captures, replay objects, count probes and debugger
temporaries are stored under `build/c2trace/`:
`cap/`, `probes/` and `tmp/`. The existing shared stub in `build/c2trace/stub/` is read-only; a missing stub is built privately under `work/stub/`. The captured compiler and shipping
game images remain read-only.

## Commands

```text
python scripts/c2trace/c2trace.py build-stub
python scripts/c2trace/c2trace.py capture NAME TU [--suite engine|drivers] [--module M] [--src CANDIDATE]
python scripts/c2trace/c2trace.py capture-micro NAME SOURCE
python scripts/c2trace/c2trace.py assigns NAME SYMBOL [--suite engine|drivers] [--module M]
python scripts/c2trace/c2trace.py shift NAME SYMBOL [--suite engine|drivers] [--module M]
python scripts/c2trace/c2trace.py map NAME SYMBOL K [K ...] [--module Client.exe|Server.dll]
python scripts/c2trace/c2trace.py colour NAME SYMBOL [--suite engine|drivers] [--module M] [--json OUT]
python scripts/c2trace/c2trace.py keys NAME SYMBOL [--suite engine|drivers] [--module M] [--json OUT] [--refresh]
python scripts/c2trace/c2trace.py predict NAME SYMBOL [--suite engine|drivers] [--module M] [--native-profile] [--choice N] [--max-shift N] [--domain both|front_end|back_end] [--target a-first|b-first] [--overhead N]
python scripts/c2trace/c2trace.py sweep NAME SYMBOL [--suite engine|drivers] [--module M] [--only-change] [--json OUT]
python scripts/c2trace/c2trace.py force NAME SYMBOL EVENT RESULT [--module Client.exe|Server.dll]
python scripts/c2trace/c2trace.py probe TU MODULE K [--at top|end|line:N] [--source CANDIDATE] [--tag TAG]
```

For the PopSmallest study, run the capture and traces in order:

```text
python scripts/c2trace/c2trace.py capture pop-client Huffman.cpp --module Client.exe
python scripts/c2trace/c2trace.py colour pop-client PopSmallest --module Client.exe
python scripts/c2trace/c2trace.py keys pop-client PopSmallest --module Client.exe
python scripts/c2trace/c2trace.py predict pop-client PopSmallest --module Client.exe --native-profile --max-shift 39 --domain both --overhead 1
```

The `--suite` option defaults to `engine`. Select `drivers` for `ima.dll` or
`softsnd.dll`; capture uses the selected driver's manifest compiler, DirectX
environment, flags, and include paths. The same option on the trace commands
selects that suite's native image and RVA lookup. For example:

```text
python scripts/c2trace/c2trace.py capture ima ima.cpp --suite drivers --module ima.dll
python scripts/c2trace/c2trace.py colour ima ima_GetPlayList --suite drivers --module ima.dll
python scripts/c2trace/c2trace.py keys ima AddPlayList --suite drivers --module ima.dll
python scripts/c2trace/c2trace.py predict ima AddPlayList --suite drivers --module ima.dll
python scripts/c2trace/c2trace.py sweep ima AddPlayList --suite drivers --module ima.dll --only-change
```

`TU` is a unique source-name substring within the selected suite, such as
`Huffman.cpp` or `ima.cpp`. `SYMBOL`
is an exact decorated function name or a unique substring. The `keys` and
`predict` commands consume a named capture; `keys` records all expression-key
comparisons to `cap/NAME/keys.json` and prints the selected function's events.
The output includes symbol IDs and their front-end/back-end domain, determined
by comparison with the capture's `gl` next-symbol seed. `predict` re-derives
expression recipes from that trace. `--choice` selects an event index printed
by `keys`; `--native-profile` recognizes the measured PopSmallest or
MaybeCollideWorldModel operand profile. `--overhead` models measured
diagnostic `/FI` symbol cost; it is zero by default.

`force` uses a zero-based event index from `keys` and overrides exactly one
comparison return in c2's child process. It writes a separate diagnostic
object and byte-delta report under the capture directory. `sweep NAME SYMBOL
[--module M] [--only-change] [--json OUT]` forces every key comparison of the
function in turn (result flipped) and reports the native differing bytes of each
forced object; a single closing event whose key halves differ means source shape
(e.g. a shared address temporary), which the equal-cost screen cannot see
(lane sonnet-lmsg, 2026-10-31: the seven LMessageImpl readers). `probe` inserts a
diagnostic count probe at the requested source location and stores the copied
source, generated include, listing, object, and compiler log under
`build/c2trace/probes/`. A probe output directory is never reused.

## What the traces mean

`assigns`, `shift`, and `map` trace the temp-register rotor, register preference,
and the emitted instruction effect. Their observations relate to [VC5-RA-01
through VC5-RA-05](../../recon/knowledge/compiler/vc5.json): the per-function
eax/ecx/edx rotor, compare-only scratch picker, copy preference, and call
argument lowering.

`colour` records graph-colouring scores, priority-queue order, expression-sort
keys, address-formation inputs, and SIB bytes. The first-minimum score model
and queue replay concern callee-saved register assignment ([VC5-RA-07](../../recon/knowledge/compiler/vc5.json));
sorted expression keys flowing into address base/index concern
[VC5-RA-06](../../recon/knowledge/compiler/vc5.json). Function names are
read from c2's current-function symbol, and an unperturbed replay must match
every captured function's code bytes before results are reported.

`keys` and `predict` focus on the VC5-RA-06 symbol-counter path. Expression
keys combine expression cost/shape with an XOR of symbol-ID hashes; the
commutative sort uses those keys, so a changed order can change the SIB base
and index. The predictor distinguishes front-end IDs from back-end temporary
IDs, evaluates requested shift windows, and reports sampled windows rather
than extrapolating a global period. See [codex-c2colour findings](../../candidates/codex-c2colour/REPORT.md)
and [codex-c2counter findings](../../candidates/codex-c2counter/REPORT.md), especially
P02-P08.

## Diagnostic limits

Debugger breakpoints, forced comparison results, and count probes affect only
the compiler child process or diagnostic copies. They do not change source or
the compiler executable. Any zero-byte object comparison is a local byte
observation, not relocation/binding verification or strict-match evidence.
Perturbations are diagnostics only: never use a probed or forced object as a
reconstruction candidate, and never use these commands to weaken normal strict
verification.

The compact test fixtures in `fixtures/` replay captured colouring decisions
and the 40 locked PopSmallest predictions without launching c2:

```text
python -m unittest discover -s scripts/c2trace -p "test_*.py"
```

## Allocator diagnostics: tie vs quantity, per-block costs, fragment order (2026-10-19)

Ported from blupi_recon `tools/c2trace/{freelist,tiesweep}.py` (branch claude/final-blockers) by Codex lane
codex-alloc, with a new per-block cost reader; adapter `alloc_common.py` (replays under `build/c2trace/alloc/`,
300-second bound via `c2dbg.run(deadline=)`, unperturbed replays must reproduce the whole captured COFF except its
timestamp, native comparison = the `shift` comparator). Rules: vc5.json VC5-RA-14..16, VC5-DIA-02.

```text
python -B scripts/c2trace/c2trace.py capture NAME TU --module Client.exe [--src CAND]
python -B scripts/c2trace/costs.py NAME --function SUBSTR --json OUT          # per-block crowding sum = traced priority
python -B scripts/c2trace/tiesweep.py enum|sweep NAME --function SUBSTR --json OUT
python -B scripts/c2trace/tiesweep.py flip NAME K front|back|PRIORITY --function SUBSTR --json OUT
python -B scripts/c2trace/freelist.py trace NAME --function SUBSTR --json OUT
python -B scripts/c2trace/freelist.py force NAME LR[,LR] --function SUBSTR --json OUT   # forced first-pass drop
python -B scripts/c2trace/test_alloc.py
```

* `costs.py`: every cost pass (0x40ee1d) with block weight W, crowding n_b (0x40eda6/0x40f5f5), referenced/live sets,
  operand benefits (0x40fada) and per-range deltas; each range's sum is checked against the priority at pass return.
  Range IDs are local to a pass (descriptors are reused). Benefits are cost-time IR, before late peepholes.
* `tiesweep.py`: queue insertions (0x41b6fa; +0x0c signed priority, +0x40 rank, exact ties newest first) that land in
  an equal-priority group; `flip` moves one to the other end (`front` rank := UINT_MAX, `back` priority - 1) or sets
  an absolute priority. A negative sweep excludes only those single endpoint placements (not combinations, splits,
  requeues, key sorts or x87 order), so it is not by itself proof of a quantity cause.
* `freelist.py`: first-pass drops, the first group split's free-list top and children, boundary reloads (0x40fbfa)
  with invocation numbers; `force` redirects one first-pass drop check (diagnostic only).
* Controls passed on 2026-10-19 (docs/experiments/2026-10-19-blupi-transfer/lanes/codex-alloc.md): P1 HNode::Load Client tie flip changes code;
  P2 CDPlayDriver2::Term pooled zero per-block sum = traced priority in Client /O2 (+12) and Server /O1 (+20);
  P4 CSoundStream::Init forced drop flips the emitted boundary-reload order exactly as predicted.

## Key-context screen and lifetime (2026-10-20)

```text
python scripts/c2trace/c2trace.py keys NAME FUNC --module M
python -B scripts/c2trace/keywindow.py NAME FUNC --equal-cost [--events A-B] [--force-results] [--json OUT]
python -B scripts/c2trace/lifetime.py NAME [--function SUBSTR] [--base CAP | --base-function SUBSTR] --json OUT
```

* `keywindow.py` (port of Blupi `keyforce.py list --equal-cost --events`, lane codex-eqcost): only key comparisons
  with equal high (cost) halves can depend on symbol IDs, i.e. on declaration/header context (vc5.json VC5-DIA-03).
  `--force-results` maps existing `forced-event*.json` reports onto the residue instruction spans.
* `lifetime.py` (port of Blupi `lifetime.py`, lane codex-steer): tuples, blocks, referenced range-id maximum and
  web-allocator id high water at C1 read, first cost pass and preference pass, plus temp assignments and byte
  identity with a base. Equal counts are not proof of an identity-only change (VC5-RA-15, VC5-DIA-04).
* Lane reports: `docs/experiments/2026-10-20-key-context/lanes/`.

## TU context windows (2026-10-22)

```text
python -B scripts/c2trace/ctxwindows.py NAME                                  # per-function windows
python -B scripts/c2trace/ctxwindows.py NAME --plan EVENT:a-first|b-first [--confine] [--at-id P] [--edit P:N]
python -B scripts/c2trace/ctxwindows.py NAME --check FUNCSUBSTR:N [--check ...]  # same edit, every flipped decision
```

Reads cap/NAME/keys.json (`c2trace.py keys`). Model: a genuine change of cost N before front-end id P moves front-end
ids >= P and all back-end ids by N (idea: blupi_recon tools/c2trace/ctxwindows.py). Predicts comparator decisions only;
inline-walk renumbering (VC5-CTX-12) is not modelled. Controls: PopSmallest event 1183 needs +3 (eqcost force result).

## SP3 allocation and scheduler observers (2026-12-01)

```text
python -B scripts/c2trace/c2trace.py capture NAME TU --module Client.exe
python -B scripts/c2trace/c2trace.py pool NAME SYMBOL --json OUT
python -B scripts/c2trace/c2trace.py split NAME SYMBOL --json OUT
python -B scripts/c2trace/c2trace.py cut NAME SYMBOL --json OUT
python -B scripts/c2trace/c2trace.py costs NAME SYMBOL --json OUT
python -B scripts/c2trace/c2trace.py registers NAME SYMBOL --json OUT
python -B scripts/c2trace/c2trace.py sched NAME SYMBOL --json OUT
```

Capture a second name with `--module Server.dll` for its manifest flags. Each
observer uses the capture's module and rejects a conflicting `--module`. Both
profiles use the same SP3 addresses. TU captures carry the compiler hash
from `capture`. Older standalone micro captures retain replay support,
with a null capture hash and the same full COFF replay check. Symbol selection
accepts a decorated name or a unique substring of the COFF function names.

The observers use breakpoints in a private replay and compare the entire
replay COFF with the unhooked capture, with only the timestamp excluded. The
JSON includes model check counts and disagreements, plus the same diagnostic
native distance used by `shift`. A zero check count means the relevant
checkpoint did not execute for the selection. Strict status and bindings come
from the ordinary verifier and accepted rows. See [REPORT.md](../../REPORT.md)
for the controls, two Client near misses and replay commands.

### `pool`

Ported from blupi_recon `tools/c2trace/pool_trace.py` at
`b1974ac7675607aac4151e5a74ef1fdc402c3324`. Checks the eligibility gate at
`0x4156b6` against the observed return, including opcode vetoes, virtual-zero
forms and fixed-result descriptors. Reports interning calls and the initial
kind-13 webs at the first cost-pass entry. Their reference counts are
provisional at this checkpoint. Use `costs` for the post-pass census.

### `split`

Ported from blupi_recon `tools/c2trace/split_trace.py` at
`b1974ac7675607aac4151e5a74ef1fdc402c3324`. Predicts the fixed-point masks,
including the optional auxiliary pass, and reconstructs the components from
live CFG and uncut through-block edges. Compares those groups with the native
child membership. Range IDs and mask bits are scoped to a split invocation.

### `cut`

Ported from blupi_recon `tools/c2trace/cut_trace.py` at
`5e33b05669df32662e480d17b54b751761a6c97a` with membership logic from
`tools/c2trace/colour_trace.py` at `8c31c7a97fbc1fb79ebb2f8fed56861e73d5e1c9`.
Checks instruction pressure, members of emitted cuts, the scan's colour and
cut decisions for adoption and rematerialization, and mask construction.
`anchor` identifies the tuple after which c2 inserts a cut. The pressure
formula uses the observed pressure-set counts. `split` verifies the resulting
downstream masks and partitions.

### `costs`

Per-write priority checks and the pooled-read census were ported from
blupi_recon `tools/c2trace/cost_trace.py` at
`b1974ac7675607aac4151e5a74ef1fdc402c3324`. They extend Blood II's existing
block-weight/crowding, operand-benefit and pass-total checks. The census
counts read operands in the lowered tuples before comparing the descriptor's
reference count. The standalone `costs.py NAME --function SYMBOL --json OUT`
entry point runs the same checks.

### `registers`

Late saved-register demotion and the eviction scan were ported from
blupi_recon `tools/c2trace/colour_trace.py` at
`8c31c7a97fbc1fb79ebb2f8fed56861e73d5e1c9`. Uses Blood II's existing score
and first-minimum colour model. Also checks the backwards local eviction
scan when reached and the late saved-register score threshold. `assigns`
remains the trace for the ordinary per-function temp rotor.

### `sched`

Ported from blupi_recon `tools/c2trace/sched/{tracer,model}.py` at
`b536b151f97e5614168bfb1b04afde8e517c2a63`. Finds the function at the scheduler
driver, which runs outside the allocator observer's scope. Records the DAG,
physical operand bindings, heights, critical paths, priorities, ready-list
insertions, pipe trials and actual issues. Predictions for complete windows
are written to the replay's `predictions.jsonl` before c2 begins scheduling.
Complete simulation covers postallocation Pentium integer windows with hard
edges and zero priority boost. Other windows carry the exclusion reason
alongside their local checks. `--line-min` and `--line-max` select windows by
their function-relative c2 tuple lines. The JSON reports every window's lines
even when its full trace was filtered out.
