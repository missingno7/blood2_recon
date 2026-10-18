# c2trace

OURS: this study copy writes generated output only under
`candidates/codex-x87/work/`; the shared existing capture stub is read-only.
Canonical `scripts/c2trace` is unchanged. Compiler and game images remain read-only.

New command:

```text
python candidates/codex-x87/c2trace/c2trace.py x87 NAME FUNCTION [--module Client.exe|Server.dll] [--json OUT]
python candidates/codex-x87/c2trace/c2trace.py x87 NAME FUNCTION --physical [--json OUT]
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
the sorted order. See `../REPORT.md` for isolated controls and held-out checks.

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
python candidates/codex-x87/c2trace/c2trace.py predict impl_common-Server ic_UncompressSuperRotation --native-profile
python candidates/codex-x87/c2trace/c2trace.py predict impl_common-Client ic_EncodeCompressRotation --native-profile
python candidates/codex-x87/c2trace/c2trace.py predict SMoveAbstract-Client MoveAttachments --native-profile --domain back_end --max-shift 512
```

The first profile constrains only two of four rotation bytes. The other two
were isolated by a single comparison reversal removing the complete target
residue. Profile shifts are conditional on fixed expression topology and fixed
definition-free internal LR numbers, as in the inherited counter model. Genuine
inline/local/header context can change those assumptions; declaration filler is
never a source candidate.

Offline checks run from the repository root:

```text
python -m unittest discover -s candidates/codex-x87/c2trace -p "test_*.py"
```

`c2trace` is a diagnostic toolkit for the pinned VC5 SP3 compiler. Run commands
from the repository root. Captures, replay objects, count probes and debugger
temporaries are stored under `candidates/codex-x87/work/`:
`cap/`, `probes/` and `tmp/`. The existing shared stub in `build/c2trace/stub/` is read-only; a missing stub is built privately under `work/stub/`. The captured compiler and shipping
game images remain read-only.

## Commands

```text
python candidates/codex-x87/c2trace/c2trace.py build-stub
python candidates/codex-x87/c2trace/c2trace.py capture NAME TU [--module Client.exe|Server.dll] [--src CANDIDATE]
python candidates/codex-x87/c2trace/c2trace.py capture-micro NAME SOURCE
python candidates/codex-x87/c2trace/c2trace.py assigns NAME SYMBOL [--module Client.exe|Server.dll]
python candidates/codex-x87/c2trace/c2trace.py shift NAME SYMBOL [--module Client.exe|Server.dll]
python candidates/codex-x87/c2trace/c2trace.py map NAME SYMBOL K [K ...] [--module Client.exe|Server.dll]
python candidates/codex-x87/c2trace/c2trace.py colour NAME SYMBOL [--module Client.exe|Server.dll] [--json OUT]
python candidates/codex-x87/c2trace/c2trace.py keys NAME SYMBOL [--module Client.exe|Server.dll] [--json OUT] [--refresh]
python candidates/codex-x87/c2trace/c2trace.py predict NAME SYMBOL [--module Client.exe|Server.dll] [--native-profile] [--choice N] [--max-shift N] [--domain both|front_end|back_end] [--target a-first|b-first] [--overhead N]
python candidates/codex-x87/c2trace/c2trace.py force NAME SYMBOL EVENT RESULT [--module Client.exe|Server.dll]
python candidates/codex-x87/c2trace/c2trace.py probe TU MODULE K [--at top|end|line:N] [--source CANDIDATE] [--tag TAG]
```

For the PopSmallest study, run the capture and traces in order:

```text
python candidates/codex-x87/c2trace/c2trace.py capture pop-client Huffman.cpp --module Client.exe
python candidates/codex-x87/c2trace/c2trace.py colour pop-client PopSmallest --module Client.exe
python candidates/codex-x87/c2trace/c2trace.py keys pop-client PopSmallest --module Client.exe
python candidates/codex-x87/c2trace/c2trace.py predict pop-client PopSmallest --module Client.exe --native-profile --max-shift 39 --domain both --overhead 1
```

`TU` is a unique engine source-name substring such as `Huffman.cpp`. `SYMBOL`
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
object and byte-delta report under the capture directory. `probe` inserts a
diagnostic count probe at the requested source location and stores the copied
source, generated include, listing, object, and compiler log under
`candidates/codex-x87/work/probes/`. A probe output directory is never reused.

## What the traces mean

`assigns`, `shift`, and `map` trace the temp-register rotor, register preference,
and the emitted instruction effect. Their observations relate to [VC5-RA-01
through VC5-RA-05](../../../recon/knowledge/compiler/vc5.json): the per-function
eax/ecx/edx rotor, compare-only scratch picker, copy preference, and call
argument lowering.

`colour` records graph-colouring scores, priority-queue order, expression-sort
keys, address-formation inputs, and SIB bytes. The first-minimum score model
and queue replay concern callee-saved register assignment ([VC5-RA-07](../../../recon/knowledge/compiler/vc5.json));
sorted expression keys flowing into address base/index concern
[VC5-RA-06](../../../recon/knowledge/compiler/vc5.json). Function names are
read from c2's current-function symbol, and an unperturbed replay must match
every captured function's code bytes before results are reported.

`keys` and `predict` focus on the VC5-RA-06 symbol-counter path. Expression
keys combine expression cost/shape with an XOR of symbol-ID hashes; the
commutative sort uses those keys, so a changed order can change the SIB base
and index. The predictor distinguishes front-end IDs from back-end temporary
IDs, evaluates requested shift windows, and reports sampled windows rather
than extrapolating a global period. See [codex-c2colour findings](../../codex-c2colour/REPORT.md)
and [codex-c2counter findings](../../codex-c2counter/REPORT.md), especially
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
python -m unittest discover -s candidates/codex-c2int/c2trace -p "test_*.py"
```
