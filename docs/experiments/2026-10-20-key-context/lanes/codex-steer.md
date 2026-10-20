# codex-steer — lifetime and identity-class screen

STATUS: done (bounded diagnostic lane; no genuine-source winner).

The lifetime port and palette control pass. Blood II's asymmetry micros provide a
counterexample to a universal reading of BLUPI-NEG-05: a named result range survives
costing and changes priorities while final function bytes remain identical. Equal
tuple counts are insufficient to classify a change as identity-only. None of the
six named rows improves under a single equal-priority endpoint flip. Rotation's
19-byte residue is causally controlled by an expression-key comparison, but none
of the tested source forms closes it safely. Current GrowDim is already strict in
both images; the brief's historical Server 13-byte residue is stale.

## Scope, constraints and provenance

All authored files, sources, compiler temporaries, captures, replay objects and
receipts are private to `candidates/codex-steer/`. No reconstructed source,
manifest, accepted state, shared knowledge, verification logic or shipping image
was edited. Blupi was read-only and its `.git/HEAD` identified `refs/heads/main`.
No promotion, commit, source-steered reconstruction build, or weakened match was
attempted. The shared c2 stub was read-only. Compilers/replays ran sequentially.

Read: `candidates/CODEX_COMMON.md`, `docs/GOALS.md`, `README.md`,
`docs/WORKFLOW.md`, the allocator section of `scripts/c2trace/README.md`,
VC5-RA-11/14/15, VC5-DIA-02, VC5-LOC-03 and VC5-NEG-05. Read-only Blupi
references: `docs/STEERING.md`, `tools/c2trace/lifetime.py`, relevant steering
micros/README, BLUPI-STEER-01 and BLUPI-NEG-05. No Blupi code enters a game build.
All compiler labels and diagnostic names here are OURS.

`context-next.json`, `context-move.json`, `context-impl.json` retain context;
`claim-impl.json` points to a private claim receipt. The adapter redirects context
cache and new receipt writes to the lane while reading canonical WARM evidence.
The assigned diagnostic screen spans six separate TUs; it is not a claimed
multi-TU source repair. Header experiments were limited to private copies in
impl_common's context, with no global-header publication claim.

## Lifetime port and controls

Implementation: [`c2trace/lifetime.py`](c2trace/lifetime.py), private output adapter
[`c2trace/lane.py`](c2trace/lane.py), instructions [`c2trace/README.md`](c2trace/README.md).
Read 0x42491e, first cost entry 0x40ee1d, first preference entry 0x42ac33. The JSON
retains tuples, blocks, largest referenced range ID, global-web allocator ID high
water, all tuple operands/source lines and temporary assignments, plus byte
identity with another capture or selected base function. All ten final validation
replays passed complete COFF equality except timestamp, not merely target bytes.
Pinned compiler SHA-256:
`e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae`.

Port correction: C1 metadata opcode 0x179 has a scalar at +0x1c; the inherited
unconditional operand walk dereferenced it and failed on these captures. The port
counts C1/metadata tuples but decodes operands only for C2 expression opcodes below
0x11b. Read-stage counts are flat C1, before inline expansion. No C2 range operands
exist yet, so both read-stage ID measurements are zero. A referenced temporary ID
and an allocation-web ID are separate measurements, not interchangeable counts.

In the following tables, a stage cell is `tuples / blocks / referenced-ID-max`.
Web high water is listed separately. Exact receipts: [`lifetime-validation.json`](lifetime-validation.json),
`*-lifetime-v2.json` and `screen/*/lifetime-v2.json`.

| Control | C1 read | First cost | Preference | Cost web high water | Native byte distance |
|---|---|---|---|---:|---:|
| Palette pre-fix | 36/1/0 | 51/11/165 | 50/11/165 | 5 | 13 |
| Palette fix | 36/1/0 | 50/11/85 | 49/11/85 | 5 | 0 |
| asym-if | 39/1/0 | 28/3/73 | 28/3/73 | 4 | same as select |
| asym-select | 29/1/0 | 28/3/74 | 28/3/74 | 3 | same as if |

Palette sources were extracted byte-for-byte with `git show
e26196a2^:recon/engine/DE/Shared/palette_mgr.cpp` and the fix at `e26196a2`.
Prediction supplied by the brief: this is a quantity fix and must change cost-time
quantities; falsifier: unchanged cost structure/priorities. Confirmed: costing
loses one tuple, and the loop's competing endpoint/pointer-difference priorities
change 13/23 to 25/11 (gap -10 to +14). The other named pointer's priority changes
91 to 83. Both per-block/operand models report zero mismatches. Before/after first
native difference is +0x7 / none. Receipts: `palette-{pre,fix}-costs.json`.
This reproduces an already accepted historical fix; it is not a new strict gain.

An additional independent generic micro validates `--base-function V00` within
one capture. V00/V01 have C1 counts 11/21, both cost/pref counts 14/14, and identical
16-byte payloads; the V01 dead arm is diagnostic only. The whole captured COFF is
reproduced. This checks the base-function feature, not a Blood II repair or a
claim about the cause of cross-function temporary-ID differences.
Receipt: `lifetime-same-function-control.json`.

## NEG-05 counterexample: exact surviving operand and disappearance

The exact files from `docs/experiments/2026-10-19-blupi-transfer/micros/` were
copied privately and freshly captured as `steer-asym-if` and `steer-asym-select`.
Their 80-byte Test payloads are identical, SHA-256
`f039066c1e7be0219a92e3b50da9b5210350090cfd1e190fc3ef17f000d00fd4`.
Fresh receipts: `asym-{if,select}-exact-costs.json` and
`asym-{if,select}-lifetime-v2.json`. Earlier shared captures were independently
replayed first and gave the same counts, quantities and payload hash.

In the first cost pass, the if/else form has ordinary local `_result`, LR4,
descriptor kind 4, source ID 3; its priority is 56 and it contributes an additional
referenced web. In CFG block 1, the result-defining opcode-1 tuple writes LR4;
opcodes 0x23, 0x108 and 0x2e then read/write that same LR4, and the subsequent
opcode-1 tuple reads it to store `p->result`. The ternary form instead uses an
unnamed temporary LR74 at those positions, with no ordinary result web in costing.
This is a surviving range/operand distinction, **not an extra aggregate tuple**.

| First cost block (weight 1) | if/else | ternary |
|---|---:|---:|
| Referenced allocation webs / crowding | 4 | 3 |
| Constant 17 priority | 16 | 12 |
| Constant zero priority | 12 | 9 |
| Pointer priority | 72 | 54 |
| Named result priority | 56 | absent |
| Model / operand mismatches | 0/0 | 0/0 |

The result survives the first-pass drop check too (`asym-if-freelist.json`).
A hardware write watch on its first result-definition operand catches the precise
replacement at **c2 0x42abbb**, `mov [esi+0x18],eax`; the next EIP is 0x42abbe.
The operand's original range pointer is replaced with **0x4947a8**, the physical
EAX descriptor (LR1). At preference entry 0x42ac33 the same result-computation
tuples still exist, but reference EAX instead of the named local. Thus no whole
tuple deletion is needed: the allocation-web identity disappears in the
post-allocation operand rewrite, after it has already affected costs. The watch
is observational and its replay reproduces the full captured COFF.
Receipt: [`asym-watch.json`](asym-watch.json); reproduction: `c2trace/asym_watch.py`.

Conclusion: BLUPI-NEG-05's measured Blupi cases remain their own observations,
but “survivors always change code” and “only identity can survive a code-neutral
change” do not generalize to this Blood II witness. This does not show that a
forbidden dead-arm construct can tune a cost quantity. It shows that genuine
if/else source can retain an allocation web that a ternary omits, without changing
the ultimate machine code. Counts alone miss that difference.

## Six-row identity screen

Each row has a fresh canonical-source capture, unperturbed full-COFF replay,
lifetime snapshot, complete enumerated single front/back endpoint sweep, and
`compiler_kb.py try --peers --frame` baseline check. Hypothesis/prediction/falsifier
were written before each sweep in `screen/ROW/hypothesis.json`. Prediction:
a decisive equal-priority placement reduces the residue. All are negative;
this excludes those individual endpoint placements, not combinations, expression
sorts, splits/requeues or all possible identity effects.

| Row / image | C1 read | First cost | Preference | Web high water | Bytes / first diff | Tie groups / flips / best distance |
|---|---|---|---|---:|---|---|
| GrowDim / Server | 222/1/0 | 205/8/479 | 216/8/479 | 29 | 0 / none | 8 / 16 / 0 |
| Rotate_Update / Client | 36/1/0 | 209/3/400 | 208/3/400 | 92 | 37 / +0x3 | 2 / 4 / 37 |
| obj_AddPolyGridToLeaves / Client | 94/1/0 | 227/6/696 | 225/6/696 | 35 | 49 / +0x172 | 1 / 2 / 49 |
| ic_EncodeCompressRotation / Client | 154/1/0 | 369/17/712 | 374/18/712 | 53 | 19 / +0xaf | 2 / 4 / 19 |
| IntersectLine / Server | 307/1/0 | 291/30/607 | 292/30/607 | 40 | 39 / +0xa1 | 2 / 4 / 39 |
| cm_Init / Client | 227/1/0 | 255/17/559 | 250/17/559 | 25 | 45 / +0x96 | 8 / 16 / 45 |

46 endpoint perturbations total, none improves an unresolved target. GrowDim's
front flip at k18/LR28 worsens its already matching code to 436 bytes; all other
GrowDim endpoints retain zero. Rotate k6/front worsens to 77. Polygrid k6/LR35
has the specified **240/240 LR35/LR34** tie: front stays 49, back worsens to 54.
Every rotation, line and cm endpoint stays at its baseline distance.
Receipts: `screen/{grow,rotate,polygrid,rotation,line,cm}/ties.json`.

Object-level strict facts, before → after the unmodified baseline control:

| TU | Images measured | Strict peers before → after | New gain/loss |
|---|---|---|---|
| MoveObject | Server; Client | 32→32; 31→31 | none |
| effects | Client | 9→9 | none |
| de_objects | Client | 14→14 | none |
| impl_common | Server; Client | 72→72; 52→52 | none |
| intersect_line | Server | 2→2 | none |
| ClientMgr | Client | 56→56 | none |

These are per-object strict checks against the image, not new accepted whole-image
claims. Both GrowDim image copies have zero native differences and matching frame
maps (Server allocation 140 bytes, Client 144); its real half-range local is already
present. Do not reintroduce the historical fDiff reuse or report 13→0 as this lane's gain.

TU diagnoses:

* **MoveObject:** selected GrowDim is closed in both images. Other non-strict peers
  remain listed in its baseline receipt; this screen does not claim TU closure.
* **effects:** Rotate has the same 88-byte frame allocation and 17 frame slots;
  default weighted frame rows show no home-weight swap. The first differences are
  load scheduling and `FrameTime * speed` operand order, followed by inlined matrix
  operand order. A negative queue sweep is not a quantity diagnosis.
* **de_objects:** same 180-byte frame and 46 slots; differences are in the inlined
  matrix/vector transform's x/y product and operand order. LR34/35 is a real tie,
  but its endpoint order is not a repair for the 49-byte residue.
* **impl_common:** rotation's slot differences are downstream of a quaternion
  expression-key sort, not independently demonstrated equal-home ordering.
* **intersect_line:** same frame operand inventory; mixed x87 dot-product order
  and EAX/ECX movement order. Queue endpoints do not explain the 39-byte residue.
  The tool's chkstk/`$$$00001` call labels remain diagnostic naming uncertainty.
* **ClientMgr:** same 380-byte allocation and 68 slots; the residue is early push,
  cleanup-registration/string-copy scheduling, not a demonstrated equal-home or
  queue-tie problem. No identity-only cause is claimed.

Shogo debug queries are retained in `debug-{grow,rotation,line,polygrid}.txt`.
GrowDim/rotation resolve mapped bodies; line/polygrid only return bounded neighbour
candidates, so their original statement forms remain uncertain. None was silently
substituted as the Blood II implementation.

## Rotation: steering diagnostics and genuine forms

All forbidden constructs remain only in `diagnostics/`, explicitly marked as such;
none was sent to search or promotion. Each experiment directory contains the
pre-experiment hypothesis, prediction/falsifier, exact edit and lifetime receipt.

Initial bounded family: intern the byte-0 reconstruction or a forward/up product
before the uncompress arithmetic. These three probes move referenced-ID maxima
712→745/746 with cost/pref counts unchanged at 369/374, yet target bytes stay 19.
They do not demonstrate control of the decisive expression. Genuine nearby forms
were also tested across both image objects:

| Form | Client target distance | Client strict before→after | Server strict before→after |
|---|---:|---:|---:|
| Split negative dot from division | 296 | 52→51 | 72→72 |
| Split forward x/y scaling statements | 347 | 52→51 | 72→72 |
| Write forward y before x | 19 | 52→51 | 72→72 |

All lose strict Client `ic_UncompressRotation`; all are rejected. First bad target
offset is +0x2 for the split forms and +0xaf for y-first. Their exact edits and
both-image `try.json` receipts are under `genuine/rotation-*`.

New discriminator: a fresh key trace and the recognized x87 native profile locate
**event 10285**, caller 0x409324, in the earlier inlined **quat_ConvertToMatrix**
calculation `xz + wy`. Its recipes are `_pRot` FE32456 plus `_zs` BE33808
(constant 345), versus `_ys` BE33807 (constant 210), with equal high cost
0x01020000. Source permutations preserve this recipe. No fixed-ID shift 0..64 in
the sampled both-domain profile reverses it. This is a bounded observation, not a
global period or impossibility result.

A fresh diagnostic reversal of only event 10285 to +1 changes only
`ic_EncodeCompressRotation` and makes **all 19 native byte differences zero**,
including stack offsets at +0xaf/+0xb5/+0x10f. This verifies the causal identity
decision and explains why treating its frame component separately was misleading.
It is not a strict source result. Receipts:
`screen/rotation/{keys.json,keys.integrity.json,profile.json,force-key.json}`.

Private-header location control `genuine/quat-base` preserves target bytes and all
72 Server / 52 Client strict peers. New source probes therefore test actual body
forms rather than an include-location artifact:

| Quaternion form | Client distance / first diff | Client peer losses | Server target / strict peers |
|---|---|---|---|
| Diagnostic dead-arm wy product first | 19 / +0xaf | not used as candidate | not a source candidate |
| Diagnostic dead-arm xz product first | 19 / +0xaf | not used as candidate | not a source candidate |
| Genuine split wy assignment/multiply | 210 / +0x2 | 3 | 0 / 72→72 |
| Genuine split xz assignment/multiply | 612 / +0x47 | 3 | 0 / 72→72 |
| Genuine wy before wx | 19 / +0xaf | 2 | 0 / 72→72 |
| Genuine xz before wx | 19 / +0xaf | 2 | 0 / 72→72 |

The three losses are SharedCommonLT::GetRotationVectors, ic_RotateAroundAxis,
ic_WriteYRotation; the statement-order forms lose the first two. The dead-arm
forms change referenced-ID maxima to 747 while preserving 369/374 cost/pref
counts, but do not reduce the target. The split-xz form changes those counts to
368/373; equal aggregate counts in the other forms are not proof that all costs
or graph topology stayed fixed. No gain/no-loss candidate emerged. These shared
header forms were not measured on other consumer TUs because they already fail
the selected TU's peer check; no global-header safety is claimed.

## Winner, gates and resumable handoff

**Winner: none.** No steering construct reduces a target. The only new 19→0 result
is the explicitly perturbed compiler comparison, excluded from reconstruction.
Palette merely reproduces an existing accepted fix; GrowDim is already closed.

`search.py` was not run: no new genuine form has a gain with zero losses. The
promotion gate was not invoked, as prohibited for this worker lane. There is no
gate pass/refusal to report and no new accepted strict row. No verify-only run
or other full build was performed. Binaries, RVAs, sizes, relocations, linker
bindings, NOT_LINKED/IGNORED and vtable protections remain under the unchanged
normal integrator gate.

Useful re-entry: compare costing membership/benefits, not just tuple counts; seek
genuine FE/inline-clone/CSE history affecting the recognized quaternion operands.
The five rotation dead-arm probes and seven genuine rewrites above should not be
repeated without a new discriminator. Negative endpoint sweeps do not justify
calling the other rows quantity-driven. No additional Blood II row with a new,
meaningful strict-peer-preserving source variant and equal quantities was found
in this bounded screen. The unchanged private-header location control is a
measurement control, not an additional reconstruction gain.

Machine-readable validation, source identities and tool/reference hashes are in
`lifetime-validation.json` and `provenance.json`. This report plus the local claim,
receipts, exact source edits and retained diagnostic captures is the resumable
handoff; no accepted-state publication is implied.

The returned handoff was also written through the context tool to an immutable
private receipt; its exact path is recorded in `handoff-receipt.json` and its
unpacked input is `handoff.json`. No shared receipt or accepted-state file was written.
