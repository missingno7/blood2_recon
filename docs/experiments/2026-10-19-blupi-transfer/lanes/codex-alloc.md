# codex-alloc handoff — 2026-10-19

STATUS: partial. Tool ports and P1/P2/P4 controls pass within the scopes below.
One complete ordinary-source TU wins: palette comparison is 13 → 0 differing
bytes and passes `search.py` with one new strict function and no losses.
Four assigned residues remain open. Three do not support a causal global-queue
tie/quantity classification; a negative tie sweep alone cannot establish one.
Target B is negative in the explicitly tested scope. No promotion was run.

## Winner and gate

- Winner: `candidates/codex-alloc/palette-increments.cpp`.
- Canonical destination: `recon/engine/DE/Shared/palette_mgr.cpp`.
- Source change: compare `*p` and `*q`, then advance the two local cursors in
  separate statements. The prior postincrement expressions advanced local
  cursors even on the immediately returning mismatch path; those cursor values
  are unobservable after returning. No data access or external write is added.
- Native function: `?pal2_ArePalettesEqual@@YAHPAUDEColor_t@@0@Z`, Client.exe
  RVA `0x42f80`, protected COMDAT extent 64 B (inventory code extent 59 B).
- Search receipt:
  `recon/results/20261019T181506240163Z-codex-alloc-01447b23db40.json`.
  `safe: true`, stage `whole-module/regression-checked`; 1 newly strict,
  5 unchanged strict, 0 regressed, 0 reference failures, 0 structural
  mismatches, 0 binding conflicts, 0 whole-module losses, 0 protected failures.
- Candidate identity in receipt:
  `6eb402ae8f205a4948e077a27b75308b5529ef505d28d1a77b2539919f9b3cb9`.
- This TU is Client.exe-only. The receipt is exploratory evidence; the
  coordinator must run the normal three-clean-build all-eight promotion gate.
  No gate refusal occurred. Canonical source and accepted rows remain untouched.

## Port and replay integrity

`c2trace/README.md` gives runnable commands. Ported `freelist.py` supports
capture/trace/force; `tiesweep.py` supports enum/flip/sweep and an absolute
priority diagnostic; `costs.py` reads costs per block. `common.py` adapts them
to Blood II, and a private `c2dbg.py` adds a 300-second wall-clock deadline
including waits without breakpoint hits. Every compiler/replay ran sequentially.

Capture uses Blood II's manifest compiler, under `build/c2trace/cap/al-*`.
Replay IL, COFF, listing, browse, IDB, and temporary outputs stay in this lane.
`common.finish` calls the same Blood II `_compare` used by `c2trace.py shift`,
with native RVA lookup. No BLUPI.EXE comparison or Blupi compile invocation
remains. The original game images were only read; compiler perturbations touch
child-process memory only and are never candidate source.

Unperturbed replay checks protect the whole COFF, including data, symbols,
relocations and every function payload; only COFF TimeDateStamp bytes 4–7 are
excluded. `replay-integrity-audit.json` independently checks 48 retained
unperturbed replay objects: **48/48 reproduce a captured COFF**, zero failures.
The final reader additionally checks the crowding count and operand-benefit
table before comparing independently summed block deltas with pass-return
priorities. Numeric LR IDs can be reused; interpret them within their cost
pass, not across descriptor lifetimes.

Port provenance: read-only `D:/Prog/blupi_recon`, confirmed HEAD
`refs/heads/claude/final-blockers`. The audit pins SHA-256 for the transfer,
allocator and residual documents, all four requested tool references and the
catalog. The toolchain hash is the required
`e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae`.
Names in the new Python tooling are OURS reconstructed names. Canonical source
hashes for all nine captured baseline contexts remain unchanged in the audit.
No scripts, manifests, provenance, accepted TSVs, assets or other lanes were
edited. Official capture/search-generated build artifacts and the immutable
search receipt are the authorized outputs outside this lane.

Three offline tests pass: signed priorities, newest-first exact ties, and
crowding arithmetic. `alignment.py` also ports the reporting method from the
read-only Blupi residues reader: normalized instruction sequence alignment,
masking relocated numeric operands and branch/call destinations, retaining
registers and memory structure. Its numbers are guidance, not strict proof.
Padding is excluded. Full results are in `instruction-alignment.json`.

## Positive controls

| Control | STRICT function / flags | Result |
|---|---|---|
| P1 | Client `HNode::Load`, `/O2` | PASS: baseline 0 masked bytes, all captured function bytes equal. Four saved registers are present. Insertion k10 has equal priority75 for LR14/rank43 and LR9/rank44; front flip gives 132 masked differences, first byte +2; back is inert. |
| P2 | Client `CDPlayDriver2::Term`, `/O2` | PASS: native 0; pooled zero LR1 spans blocks in EBX, 23 refs, sum **+12 = traced +12**. 24 blocks, 14/14 range checks, 51/51 operand-benefit checks, zero disagreements. |
| P2 | Server `CDPlayDriver2::Term`, `/O1` | PASS in this measured function: native 0; pooled zero LR1 spans blocks in EBX, 15 refs, sum **+20 = traced +20**. 16 blocks, 15/15 range checks, 34/34 operand checks, zero disagreements. This is bounded `/O1` validation, not a claim for every flag combination. |
| P4 | Client `CSoundStream::Init`, `/O2` | PASS for emitted C2 boundary-reload order; see exact prediction below. Final machine code is unchanged, so this does not establish a final-code reload swap. |

P1 artifacts: `P1-huffman.json`. The initial weaker choice, STRICT
`pal_GetPalette`, had baseline0 and three identity placements, but all six
endpoint flips were inert (`P1-enum.json`, `P1-sweep.json`); it alone would not
have satisfied P1. The HNode control did.

P2 artifacts: `P2-client-term.json`, `P2-server-term.json`. Earlier HNode
cost-reader probes passed 35/35 Client and 31/31 Server checks, but their
pooled-zero machine-code uses did not supply the required cross-block witness;
they were not substituted for the Term controls.

P4 was registered before forcing in `P4-prediction.json`. The first split's
group is [1,4], with free-list top [8,11]. It pops zero/8 then source3/11;
mode1 invocation20 emits zero/8 then source3/11. Forcing the first-pass drop
of LR2 (constant10240, refs2) predicts free-list [8,2,11], children zero/8 and
source3/2, and ascending-ID reloads source3/2 then zero/8. All three predictions
hold exactly in `P4-stream-force2.json`, compared with `P4-stream-trace.json`.
The final native comparison remains0 in both; later passes erase the ordering
effect. Boundary records include invocation numbers to avoid treating repeated
visits to the same block address as one pair. Initial `P4-scan-*` discovery
artifacts predate that discriminator and are not the P4 proof.

P3 boolean routing and the optional CShell/no-`/Og` probe were not requested as
mandatory controls and were not run. No transfer claim is made for CShell.

## Residue inventory and classification

All five baseline `try --peers --frame` outputs are retained as `baseline-*.txt`.
The current BorderSize residue is26, not the earlier19. Every unperturbed
diagnostic reproduces its captured object. Individual equal-priority endpoint
flips never reach the oracle on any assigned residue.

| Client function | Before bytes; first byte | Aligned instructions | Tie sweep | Classification / gap / outcome |
|---|---|---|---|---|
| `CSoundInstance::StartRendering` | 44; +0x3 | 193/211 | 4 flips, all44 | A **quantity component**: zero21 vs pointer expression14, gap7. Priority decrease8 reduces44→25 (206/211), first remaining +0x1d3. Complete residue also has late instruction order. Early-cache source falsified, 44→63. |
| `pal2_ArePalettesEqual` | 13; +0x7 | 20/27 | 0 equal-priority placements | **Quantity plus loop scheduling**, endpoint13 vs pointer difference23, gap10. Priority increase11 alone gives7 B, 26/27, first +0x1b. Genuine separated increments change gap by24 and reach0 B, 27/27; search safe. |
| `CSoundMgr::Update` | 4; +0x6bf | 596/600 | 26 flips: 25 remain4, k44/front gives1042 | **Outside a causal queue tie/quantity classification**: four SIB base/index bytes, shared inline `_i`/`_tPtr` expression-key order. No competing queue-priority gap established; N/A. No source candidate repeats prior header/count/packet negatives. |
| `obj_AddPolyGridToLeaves` | 49; +0x172 | 185/197 | 2 flips: front49, back54 | **Mixed x87/stack operand order, not solved by the queue tie**. Two loop address ranges do tie240/240 (gap0), but reversing their priority order only worsens the residue; neither flip gives the oracle. No causal quantity gap established. |
| `cis_GetBorderSize` | 26; +0xe9 | 204/216 | 8 flips, all26 | **Color expression lowering/order**, not a demonstrated queue allocation conflict. The corresponding helper fragments64/64 live on different branches; that numeric tie is not evidence that they compete. No causal priority gap established; N/A. Prior helper-boundary, accumulator, format-local and unsafe branch-order families were not repeated. |

The binary tie/quantity taxonomy is useful only after the queue is shown to
cause the mismatching instructions. In particular, a negative sweep is not
proof of quantity: it excludes the tested individual endpoint placements,
not combinations, later group splits/requeues, expression-key sorts or x87
ordering. This limitation is also stated in the port's CLI documentation.

The final per-block reader checks for the five baselines are: StartRendering
127/127 ranges, palette5/5, Update532/532, PolyGrid8/8, BorderSize18/18.
The last three additionally pass 351/351, 9/9, and 50/50 operand-benefit checks
respectively. Their full snapshots are `cost-{start,palette,update,polygrid,border}.json`.

### StartRendering: measured quantity and failed source route

`quantity-predictions.json` registered zero21/pointer14 before perturbing.
Zero is inserted at k24 after its third recost, while pointer-expression LR20
was queued at k15 with priority14. Setting zero to13 lets the pointer take EAX
first and zero take ECX. The guard prefix then matches through +0x1d2, but a
25-byte late island remains. That falsifies “priority alone closes all44 B”.

Cost pass3's zero sum is21: relevant nonzero deltas are -1,-1,-1,+4,-1,+21.
The competing pointer's pass0 sum is14: +12,-4,+6. Thus lowering zero8 or
raising the pointer8 is sufficient for a strict priority overtake; an equal
key is a separate identity question.

`source-predictions.json` registered using the existing early `pSoundBuffer`
local before the early null/flags tests, retaining the later re-fetch after
AIL calls. The hypothesis was an additional benefit2 reference at crowding4
(+8); it explicitly depended on early C2 retaining the copy. It fails: the
named early pointer scores12, zero remains21, the guard still keeps zero in
EAX, and the function worsens44→63 (174/211), first +3. All32 strict peers
remain strict. No search was run for this rejected source. Artifacts:
`SoundInstance-cache.cpp`, `try-start-cache.json`, `cost-start-cache.json`.

### Palette: actual per-block quantities, contradiction, and held-out control

Ranges: endpoint LR4; generated pointer-difference LR5. Block numbers below
are the pass's root-list indices, so they remain comparable across captures.

| Block | W | Baseline n | Baseline end / difference delta | Winner n | Winner end / difference delta |
|---|---:|---:|---:|---:|---:|
| 1 | 1 | 3 | +12 / 0 | 3 | +12 / 0 |
| 2 | 1 | 2 | -2 / +8 | 2 | -2 / +8 |
| 3 | 1 | 1 | -1 / -1 | 1 | -1 / -1 |
| 4 | 4 | 3 | -12 / +24 | 2 | -8 / +16 |
| 5 | 4 | 2 | +16 / -8 | 3 | +24 / -12 |
| **Sum** | | | **13 / 23** | | **25 / 11** |

The constant4 increment and pointer references move between the compare and
latch blocks. Crowding changes3/2→2/3; endpoint gains12 and difference loses12.
The endpoint-minus-difference gap moves -10→+14, a **quantity change24**, with
no equal-priority placement. Final endpoint ECX / difference EDX and increment
schedule both match the oracle. Both traces pass5/5 range and10/10 operand
checks. `cost-palette-winner.json` retains the full evidence.

The precompile source prediction correctly proposed the comparison/increment
boundary, but incorrectly expected unchanged priorities13/23. **That cost
prediction is falsified despite the strict winner.** Under the transfer
protocol it supplies no successful general source-to-priority predictive rule;
do not import such a rule. The block arithmetic itself independently agrees
with all measured inputs. No KB or constitution rule was changed.

After observing that new discriminator, `palette-control-prediction.json`
registered a held-out control: standalone `p++; q++;` should discard their
postfix results before costing while retaining the boundary, priorities25/11,
zero native differences, and six strict peers. It passes exactly
(`palette-post-control.cpp`, `try-palette-post-control.json`,
`cost-palette-post.json`). No second search was run for this TU/hypothesis.
The searched winner remains `palette-increments.cpp`.

### Other TU facts and negatives

Update's prior positive expression-key evidence identifies the inlined
`CMoArray` `_i`/`_tPtr` leaves; the new queue sweep supplies no alternative
closure. The k44/front disruption changes other allocation heavily and
introduces1042 differences, so it is not a source lever. All48 strict peers
are unchanged in the baseline; there was no new source candidate or search.

PolyGrid's tied LR34/LR35 have source IDs616/621 and priorities240, ranks208/209.
Both receive `W4 * n5 * benefit12 = 240` in block3. The tie controls only the
two address ranges; it does not recover the x87 grouping and stack operand
sequence. Client retains14 strict peers in the unchanged baseline. Server
`/O1` is already strict at0 bytes and retains all18 strict peers; any future
source change must preserve it. No change was submitted here.

BorderSize's native saved-register roles agree; the first mismatch is the
565/555 shift/mask term sequence. Merely finding equal64 priorities on the
two separate conversion branches does not identify a competing pair or an
interning-first expression to rewrite. Its baseline retains35 strict peers.
No new shared-helper source rewrite was justified by the queue experiment.

## Target B: bounded negative result

A native-code scan of STRICT Client functions sized100–2299 B found ten
functions with two distinct saved-register literal values surviving at least
one branch and three register reads. They were ClientMgr::Init,
HuffmanBuilder::Save, SoundMgr::Init, ic_WriteCompressVector, input_AddTrigger,
input_Term, CRezMgr::Open, WriteEndUpdateInfo, OnFogLightPacket, and
TCPDriver::ReadInternalPacket. This was a candidate screen, not proof that
each has two overlapping pooled constant ranges.

The traced control is STRICT `HuffmanBuilder::Save`: constant1 is selected
into EBX at -23, pooled zero into EBP at -36 (gap13); both are visible in native
code. `source-predictions.json` registered the named-root-count and inline
predicate-argument routes. If an ordinary range survived at the same cost
sites, benefits2 would replace1,1,0, contributing +1,+16,+2 = +19 instead of
the constant's current contributions (before accounting for any changed
blocks/lifetimes). Neither route survives that discriminator: constant1
remains -23 and zero remains -36 in both captures; selected registers and
all per-block deltas are unchanged.

`Huffman-root-count.cpp` and `Huffman-root-helper.cpp` both retain all18
Client TU function payloads byte-for-byte. Client target remains0 with all17
strict peers retained; Server target remains0 with all23 strict peers
retained. Each Client trace passes27/27 range and41/41 operand checks.
The invented helper/local names are explicitly marked OURS. Artifacts:
`B-save-base.json`, `try-B-{count,helper}.json`, `cost-B-{count,helper}.json`.
There is no code-neutral quantity-change witness in these two constructs;
this is a bounded negative, not a general impossibility result. No search was
justified for byte-neutral/no-gain TUs.

## Resumable next work

The coordinator can review the tiny palette source diff and receipt, then
promote the winner through the normal gate. For StartRendering, seek a genuine
cost-time operand/reference difference that changes the zero/pointer gap by8
without altering the later guard semantics; the early pointer-local copy is
now a measured negative. Its remaining diagnostic-priority island starts at
+0x1d3 and concerns later code order, not the initial zero-register choice.
For the other three targets, resume their established expression-key/x87 or
conversion-lowering contexts rather than relabeling a negative queue sweep
as quantity. No other candidate is a winner.

## Round 2 — quantity controls and StartRendering recost timing

Round 1's palette winner was promoted by the coordinator: receipt
`recon/results/20261019T182424173421Z-worker-62f960fb2f64.json`, Client strict +1.
This section supersedes the earlier pending-promotion next step. Round 2 has
no source winner, no `search.py` submission and no promotion/gate attempt or
refusal. StartRendering remains 44 masked bytes; the useful new results are
a two-point recost discriminator and positive code-neutral quantity controls.

All Round 2 allocator work uses canonical `scripts/c2trace/{costs,tiesweep,
freelist,alloc_common,c2dbg}.py`. No Round 1 lane tool copy is used. Captures
have `al-r2-` names under `build/c2trace/cap/`; canonical replays are under
`build/c2trace/alloc/replays/`, bounded by the canonical 300-second deadline.
Compiler/replay invocations were sequential. Authored files are confined to
this lane; no scripts, canonical source, rules, manifests, accepted rows,
assets or shipping binaries were edited.

### StartRendering: another quantity route, still no source gain

The fresh unchanged Client `/MT /O2`, no `/GX`, capture is `al-r2-start`:
44 bytes, first +0x03, 640-byte COFF payload / 631-byte native extent.
`r2/start-base.json` reproduces the complete captured COFF except its timestamp,
with 127 range and 104 operand checks passing. The decisive zero is priority21
in EAX and the early pointer expression priority14 in ECX. The current
canonical source hash still equals the capture's hash (see
`r2/canonical-source-integrity.json`). SoundInstance.cpp is Client-only.

Requested sibling evidence is retained in `r2/shogo-debug.txt` and
`r2/shogo-mac.txt`. `debug_sibling.py StartRendering` finds zero Server.dll
matches, so there is no available Shogo debug body to authenticate local
statement forms. The Mac call list confirms the buffer accessors and AIL
structure; its later streaming implementation differs and is not statement
proof for Blood II.

The streaming-position result-local experiment changes the *order of recost
and selection*, although the final zero21/pointer14 priorities stay fixed.
At cost-pass index2 the kind10/source97 range, inferred from its five AIL_lock
uses, is priority15. It is live but unused in block22. A genuine joined
position result makes that block's crowding1 ->3 with W1: its contribution
changes -1 ->-3, and the range total15 ->13. Every other contribution to this
range is unchanged. `r2/start-iat-decomposition.json` contains the entire sum
and referenced/unused classification for both versions.

`r2/queue_timeline.py` is an observational supplement importing the canonical
adapters, debugger and deadline. It records queue insertions, selections,
cost passes and constant deferrals, changes no decisions, and delegates the
unperturbed COFF/native check to canonical `finish`. In the retained timelines:

| Baseline event | Joined-position event |
|---|---|
| pass2 inserts AIL_lock-related15 | pass2 inserts AIL_lock-related13 |
| selects that15 before pointer14 | selects pointer14 before that13 |
| its selection triggers pass3 | its later selection triggers pass3 |
| pass3 inserts zero21 before pointer14 is selected | pass3 inserts zero21 after pointer14 is selected |
| zero EAX, pointer ECX | pointer EAX, zero ECX |

The timeline files are `r2/timeline-{base,position}.json`. This falsifies the
source experiment's original assumption that the streaming component cannot
affect the early choice, and narrows the old "need8" statement: changing the
zero/pointer gap by8 is sufficient in that isolated diagnostic, but is not
necessary when a source change alters when zero enters the queue.

Before the confirming diagnostic, `r2/lock-priority-prediction.json` registered
absolute priority13 at baseline insertion22. Canonical
`tiesweep.py flip al-r2-start 22 13 --function '?StartRendering@CSoundInstance@@'`
gives **25 bytes, first +0x1d3**, exact prefix467, in
`r2/lock-priority13.json`. Its effective output ID
`75d1446dd44b2f436d383c9863f0b4cb84f925acc35b243e8bb6e9ce318337c8`
is the same as the direct-zero priority diagnostic. It is a diagnostic compiler
mutation, never a candidate. The separate late load/conversion island remains.

All seventeen genuine source forms had predictions and falsifiers registered
before their compiles in `start-predictions.json`, `start-block-predictions.json`,
`start-join-followup-predictions.json`, `start-setter-prediction.json` and
`start-final-predictions.json` and `start-late-predictions.json` under `r2/`.
Counts below are masked native bytes;
**every form retains all32 previously STRICT Client peers**. No source form
improves on44; `r2/start-summary.json` retains exact first offsets and sizes.

| Form (`r2/start-*.cpp`) | Bytes; first | Measured result / falsifier |
|---|---:|---|
| flags-first | 435; +0x36 | Predicted pointer18/zero21 is false: pointer22/zero20, zero ECX; guard schedule changes. |
| check-local | 63; +0x03 | Checked-pointer local survives as a named range (12), rather than early-copy elimination. |
| file-size | 44; +0x03 | DDWORD size copy disappears; late load order and zero21 are unchanged. |
| double | 147; +0x03 | Double casts change emitted arithmetic; zero21 stays. |
| joined-error | 489; +0x03 | Joining equal error exits changes CFG/scheduling. |
| loop-arms | 57; +0x03 | Reorients calls; decisive21/14 unchanged. |
| position-result | 299; +0x9f | Real result phi lowers AIL_lock-related15 ->13 and gives correct early zero ECX, but wrong stores/schedule. |
| position-reuse | 299; +0x9f | Reusing dwCurPos gives the same result as the extra real result name. |
| position-select | 321; +0x9f | Conditional offset retains correct early zero ECX, changes later code. |
| position-setter | 44; +0x03 | Active inline setter parameter coalesces before costing; no added crowding. Helper is OURS/unproven. |
| loop-bool | 487; +0x03 | Named bool survives; zero20 EAX, changes guard lowering. |
| stream-bool | 44; +0x03 | One-use stream bool is eliminated; zero21 EAX. |
| samples-bool | 492; +0x03 | Named error bool survives; zero18 ECX, changes guard lowering. |
| float-size-first | 149; +0x03 | Actual float result locals change conversion schedule/arithmetic; zero21 EAX. |
| float-timer-first | 149; +0x03 | Same negative as size-first. |
| multiply-first | 44; +0x03 | Commuting final finite multiplication is canonicalized; quantities and late load order unchanged. |
| position-increment | 320; +0x03 | Real initialize/advance stores retain AIL_lock-related15 and zero21; emitted payload grows640 ->656. |

The next useful discriminator is an authenticated, real source form that
lowers the AIL_lock-related range by2 without moving the branch stores, or
changes a decisive operand/reference cost while preserving the native
instruction sequence. The inline-setter and named-bool routes above are
measured negatives; filler ranges are not a source remedy. The +0x1d3 island
still needs its own source-form evidence.

### Target B: Blood II witness with register-only differences

STRICT Client `ic_GetFileList` in impl_common.cpp is the positive corpus
control. `r2/B-file-result.cpp` replaces the conditional expression assigned
to the entry type with a real DDWORD result assigned in if/else and then
stored once. The new name/comment is explicitly OURS. The value is consumed;
there is no dummy local, filler, unused declaration, or compiler patch.

In cost-pass0 block10, W8, the ordinary `_entryType` range survives and
crowding rises7 ->8. Zero and literal4 are live but **unused** there, so their
contribution becomes -56 ->-64. Zero's priority is **-121 ->-129**, literal4
**-140 ->-148**. `_pEntry` benefit18 gives1008 ->1152; `_pList` benefit4 gives
151 ->183 and retains EBX. The zero-minus-pList priority gap moves
-272 ->-312. `_entryType` itself has benefit14 and priority896, selected EAX.
The registered memory-result prediction's anticipated *positive* constant
contribution is falsified here: the exact negative sign follows the observed
live-but-unreferenced block membership. The per-block model remains exact.

The final target has **140/140 instructions in the same order**, identical
non-register operands, branch targets and relocation sites/targets, with
**9 differing bytes confined to GPR choices**. The entry-type arithmetic uses
EAX instead of ECX, with subsequent temporary rotor choices changing too.
`compiler_kb.py try --peers` labels it `regalloc_only`.

Limits matter: zero and4 are rematerialized here; neither is selected into a
saved register. This is a real code-neutral *constant-quantity* control in a
STRICT Blood II baseline, not a claim that its zero wins saved-register
competition. The independently constructed micros below supply that part.
The changed target loses strictness: Client TU52 ->51, only ic_GetFileList
lost, no other Client peer loss. Server stays at4 target bytes and72 strict
functions. It is a diagnostic source witness, **not a winner**, and was not
searched. Changing only the local type DDWORD ->int repeats the9-byte result.
Evidence: `r2/{filelist-base,B-file-result-cost,filelist-block-decomposition,
positive-comparisons}.json`, `B-file-result-try.json`, and precompile
`B-memory-predictions.json` / `B-type-predictions.json`.

### Independent minimal witnesses: quantity changes with identical bytes

`r2/minimal-{if,select}.cpp` are generic C++ independently written for this
experiment, containing no Blood II source text. A State has seven used int
fields. Both functions select17 or0 into the result field, store each literal
three times in total around one opaque `Observe(State*)` call, and return.
The only source distinction is explicit if/else versus a conditional
expression initializing the real `result` local. Every field and local is
used. `r2/minimal-prediction.json` predicts the exact quantities before these
reduced sources are compiled.

Explicit if/else retains an ordinary result range at cost time; the
conditional expression does not. The one cost block has W1 and crowding4
versus3. Each pooled constant has benefit3, so **both priorities12 ->9**.
Zero stays EDI and17 stays EBX across Observe in both versions. This is a
quantity change with no final instruction or register change, not a tie-order
experiment. Both18-instruction payloads and relocation targets are identical;
payload SHA256:
`7d4a5a32b59b7c206a530167318c21a190b2e38dc388f8787b432534c0ea2ffd`.

For a relative-gap witness, `r2/asym-{if,select}.cpp` adds one real used output
field storing17. `r2/asym-prediction.json` predicts17 benefit4, zero benefit3,
with the same crowding4 versus3. It passes exactly:

| Source | Constant17 | Zero | 17-minus-zero gap | Saved registers |
|---|---:|---:|---:|---|
| Explicit if/else | 16 | 12 | 4 | 17 EDI; zero EBX |
| Conditional expression | 12 | 9 | 3 | 17 EDI; zero EBX |

Both22-instruction payloads and relocation targets remain identical, SHA256:
`f039066c1e7be0219a92e3b50da9b5210350090cfd1e190fc3ef17f000d00fd4`.
Thus a real source construct changes **both saved pooled constants' quantities
and their relative gap**, while final bytes stay identical. It supplies the
requested ChangePhase positive control; it does not establish a general
source recipe for ChangePhase or make a Blood II non-strict function strict.

Reproduction (sequentially, from the Blood II root):

```powershell
python -B scripts/c2trace/c2trace.py capture-micro al-r2-asym-if candidates/codex-alloc/r2/asym-if.cpp
python -B candidates/codex-alloc/r2/run_costs.py al-r2-asym-if --function Test --json candidates/codex-alloc/r2/asym-if.json
python -B scripts/c2trace/c2trace.py capture-micro al-r2-asym-select candidates/codex-alloc/r2/asym-select.cpp
python -B candidates/codex-alloc/r2/run_costs.py al-r2-asym-select --function Test --json candidates/codex-alloc/r2/asym-select.json
```

The requested canonical capture-micro defaults are `/W3 /GX /O2 /ML /Gd /Gy`,
the Blupi flag set; this is separate from engine `/MT /O2` without `/GX`.
Canonical costs currently routes finish through a native image, absent for
a standalone micro. The small lane `r2/run_costs.py` calls **canonical
`costs.trace`** and supplies only a module-less finish adapter: full COFF
equality excluding timestamp, equality of all function payloads, function
hash, and no native-RVA claim. Engine finish delegates unchanged. Breakpoints,
allocator reads, cost/operand formula and replay deadline remain canonical.
Balanced pair checks4/9 and3/8; asymmetric pair4/10 and3/9 (ranges/operands);
all agree. Full equality proofs are in `r2/positive-comparisons.json`.

### STRICT corpus and historical pre/post scope

All ten starting functions were freshly captured and cost-read, each baseline
0 masked bytes against Client native. The selections below are representative
constant selections, not a claim that every listed pair overlaps in one web.

| STRICT function | Traced constant value:priority/register | Range checks |
|---|---|---:|
| CClientMgr::Init | 0:23/ESI, 1:4/EBP | 32 |
| CSoundMgr::Init | 0:48/EDI, 1024:5/EBX (plus split ranges) | 630 |
| ic_WriteCompressVector | 2:2/EBP, 0:-28/EBX, 4:3/EBP | 181 |
| input_AddTrigger | 0:37/EDI, float1bits:32/EAX, -1:10/EAX | 136 |
| input_Term | address-constant:2/EDI, 0:-11/EBX | 89 |
| CRezMgr::Open | 0:2/EDI, 1:2/EBX | 140 |
| WriteEndUpdateInfo | 2:2/EDI, 1:-27/EBP, 4:4/ESI | 68 |
| OnFogLightPacket | 0:32/EDI, 0:16/EBP, 1:-19/EDI, 2:-19/EBX | 185 |
| TCPDriver::ReadInternalPacket | 1:7/EDI, 0:5/EDI | 348 |
| HuffmanBuilder::Save | 1:-23/EBX, 0:-36/EBP | 27 |

Captures, selectors, native results and costs are indexed by
`r2/screen-results.json`; `r2/screen-prediction.json` predates compilation.
The historical screen examined the93-case history catalog and captured both
sides of seven relevant fixes with `git show COMMIT^:PATH` / `COMMIT:PATH`.
These use current headers/manifest flags, not recreated historical builds.
Only the function's masked bytes are reported below; no clean whole-image
gate claim is made for old TU snapshots.

| Case / commit / function | Pre ->post bytes | Constant quantity and final-code finding |
|---|---:|---|
| 91 / 5185d40f29 / GetLocalIpAddress | 1 ->0 | No quantity change;185/185 instruction shapes equal, register roles differ. |
| 89 / 369fe263d0 / Huffman::Encode | 9 ->0 | No quantity change;109/109 instructions but cursor/limit schedule changes. |
| 56 / 3abb7a9f89 / model_LoadAnimation | 6 ->0 | No initial constant quantity change; selected zero remains1/EBX;196/196 instructions reorder loads. |
| 58 / 3abb7a9f89 / model_Destroy | 248 ->0 | No initial constant quantity change;127 ->126 instructions, no selected constant. |
| 82 / 6bfa971b6c / r_InitRender | 653 ->0 | Initial zero11 ->20 (refs19 ->22), selected zero9 ->17; one11 ->14;274 ->288 instructions. Quantity changes, not code-neutral. |
| 86 / c0014620d0 / WriteEndUpdateInfo | 1 ->0 | No quantity change:2=2,1=-27,4=4;174/174 shapes equal. |
| 79 / 6bfa971b6c / cm_UpdateParticleSystems | 115 ->0* | Initial zero-68 ->-52 with8 refs; other bit constants gain8;79/79 instructions but schedule/operand forms differ. No selected constant. |

For case82, zero's initial full-web increase includes changed references and
CFG, not just a renamed local. Its full vectors are retained rather than
assigning an unsupported unique corresponding block across different CFGs.
Removing only the current real Init-result local produces2 native bytes,
unchanged selected zero17, and loses strict r_InitRender: no neutral witness.

*Case79 raw pre/post sources both fail against the current header: their old
`void obj_AddNodeObjToBsp` declaration conflicts with the current `void*`
return. The diagnostic compatibility copies apply the **same prototype
correction to both sides**, registered in `r2/h79-compat-prediction.json`.
Only those adapted current-context captures produce the table's115 ->0.
Raw snapshots and compile errors are retained; this is not represented as
an authentic old-tree compile. Case56/58 share captures of the same TU/revision
but have separate function cost reads. `r2/history-comparisons.json` and
`r2/history-block-decomposition.json` retain all seven comparisons and every
constant's per-block contributions in every cost pass.

Other tested source families are bounded negatives, with precompile
predictions in the corresponding `r2/B-*-predictions.json` files:

- CRezMgr::Open version local: native0 retained, one remains-34 at the initial
  cost pass; the one-use operand copy is eliminated.
- CSoundMgr::Init real if/else and combined bool routes change quantities but
  give1517/1557 bytes and lose strict Init. Isolated `!flags` retains exact
  function bytes/relocations and native0 but changes no quantities.
- ReadPlaySound/ReadNewSoundInfo named branch result: targets stay0 with no
  useful quantity change, while OnUpdatePacket loses strictness. `!!flags`
  stays byte-identical with unchanged quantities. pg_Init's if/else has the
  same no-quantity result at target0.
- input_SetupDeviceFormats result local changes some initial constants by1
  (one-341 ->-342,16 -134 ->-133,4 -141 ->-140), but native69 and changed
  store/load schedule. Early placement gives492, late/int/inverted forms69.
- df_FindNext result local gives589 Client /413 Server with a byte NOT/AND
  sequence and an extra255 constant; int and inverted-predicate follow-ups
  repeat it. sm_OnNewConnection was not STRICT in Client initially and is
  rejected as a corpus control; its candidate also loses Server strictness.

### Validation and handoff

`python -B candidates/codex-alloc/r2/summarize.py` regenerates the audit,
StartRendering summary, exact IAT sum and canonical-source integrity proof.
There are **88 retained unperturbed cost traces**, all full captured-COFF
matches except timestamp, **13,446 range checks and10,719 operand checks,
zero disagreements**. The two observational timelines separately reproduce
their captured objects. These counts exclude the forced-priority diagnostic.
`r2/compare.py` compares COFF payloads/relocation targets and Capstone instruction
shapes with GPR names abstracted, ESP/operand widths retained, and branch
targets mapped to instruction indices. Shape equality is a diagnostic;
only the existing strict verifier counts as accepted proof.

Round 2 delivers two exact-byte generic quantity witnesses and one register-only
Blood II control, plus the smaller StartRendering recost discriminator.
There is no new strict gain and no search receipt to integrate. All rejected
variants remain private diagnostics. The palette promotion remains the only
accepted gain from this lane's two rounds.
