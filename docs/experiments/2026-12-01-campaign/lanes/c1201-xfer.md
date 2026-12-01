# c1201-xfer | VC5 SP3 observer transfer

## Pre-registered experiments

| ID | Hypothesis and prediction | Falsifier |
|---|---|---|
| XFER-01 | Both engine profiles use the same SP3 backend. Read-only hooks preserve each captured COFF apart from its timestamp. The pooling predicate, pressure-weighted cost, liveness and graph partition, cut/adoption, and scheduler checks agree with their observed decisions wherever the relevant phase executes. | Changed COFF, a model disagreement, or a required positive branch with zero observations. Report unsupported scheduler models and zero-event rows separately. |
| XFER-02 | The ReadByteFL load order and ClipBoxIntoTree2 sphere order are already determined before scheduling. Trace the existing key comparator and the new allocator/scheduler checkpoints on the canonical Client captures, with strict Server ReadByteFL and strict ReadFloatFL/CollideWithWorld in both images as comparisons. Expect the differing instruction order to be consistent with earlier key decisions. | The relevant pre-schedule tuple order is native and final scheduling introduces the reversal, or the traced expression inputs contradict the previously reported key class or IDs. If no tuple mapping is available, leave scheduling causality unverified for that island. |
| XFER-03 | CDPlayDriver2::Term provides an independent strict pooled-constant control in both profiles. Expect a pooled zero web, independently reconstructed block priority, and intact COFF. Use strict reader and collision functions as independent transfer holdouts for the general models. | Missing zero web, an incorrect reconstructed priority, or replay payload drift. |
| XFER-04 | Scheduler entry may lie outside the allocator's function lifetime markers. Count unfiltered scheduler-driver visits and resolve their current function from 0x495f1c. Expect entry visits even if manifest flags gate off scheduling windows. | With the full-function name matched at the driver, no entry occurs, or an active window cannot be attributed to the same c2 function. |
| XFER-05 | Pinned c2 instructions at 0x430b7a–0x430bb4 and 0x431c80–0x431c95 distinguish a nonterminal sink's height 1 from the synthetic end's height 0, and compare the tuple type nibble exactly to 4. These rules should eliminate the Clip local scheduler disagreements and also hold on the strict controls. | Any remaining mismatch in DAG heights or P5 pipe pairing on Clip or the holdouts. |
| XFER-06 | The existing Blood II first-minimum colour model still predicts the picked registers when hooked alongside Blupi's late saved-register threshold. Expect the late pass to remove registers with score below 3 and the independent literal read census and per-write priority deltas to agree. | A different register or demotion, or a priority delta/census disagreement for a measured web. |
| XFER-07 | The allocation models should transfer to another strict geometry function (`SetupBox` or `DoObjectCollisionResponse`) and an independent message-writer TU path (`WriteMessage`). Additional positive evictions and rematerialization may occur in these longer functions. | Any model mismatch or a changed replay COFF. Report each rare path with zero visits as unexercised unless a measured positive control reaches it. |
| XFER-08 | ReadByteFL event 158 is the previously isolated mixed-cost comparison. ClipBoxIntoTree2 has four equality-of-cost comparisons with the exact sphere recipe in the same capture. Reversing ReadByteFL 158 should remove four bytes. A reversal at one of Clip's four sites should remove the two-byte sphere residue. | Target still differs after the bounded forces, or a zero target distance accompanies changes to other function payloads. Treat the results as compiler-child diagnostics. |
| XFER-09 | The six baseline objects never call the rare rematerialization or temporary eviction helpers. Survey larger canonical world-load and serialization TUs in both profiles. | Zero visits, or a positive visit confined to a function outside the accepted strict set. Keep the scope of any unexercised branch explicit. |

## Transfer inventory

The explicit lane brief supplied the task. The worktree lacks the generated
`analysis/leverage.json` used by the advisory `context.py next` query.

The installed `C:\tools\msvc5_sp3\VC\BIN\c2.exe` hashes to
`e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae`.
The shared SP3 offsets worked with the actual manifest `/O2` Client.exe and
`/O1` Server.dll captures. The adapter checks both the installed hash and the
TU capture stamp, and reads the active scheduler profile from c2.

| Blupi source or capability | Blood II before transfer | Lane result |
|---|---|---|
| `keyforce.py` list/force, `trace_order.py` | `keywindow.py`, `keys`, `force`, `sweep` already provide recipe-bearing comparisons and the screen | Used the existing CLI for both residue controls |
| `hashmodel.py`, `ctxpredict.py`, `ctxwindows.py` | `counter.py` models SP3 folding, FE/BE recipes and shift windows. Blood II also has `ctxwindows.py` | Retained the existing SP3 path. Blupi's extra legacy hash and predictor front ends are outside this SP3 transfer |
| `profiles.py` | Capture metadata, `colour.check_compiler`, Blood II suite and module lookup | Shared those in `observe.py`. The two manifest optimization profiles use one backend address map |
| `cost_trace.py` | `costs.py` already checks block pressure, operand benefit and cumulative priorities | Added each actual priority write and the independent literal read census to `costs` |
| `colour_trace.py` | `colour`, `assigns`, `freelist`, `tiesweep` cover scoring, temp rotor, free-list order and priority ties | Added `registers` for late saved-register demotion and the backwards local eviction scan. Blupi's separate stack packing, clone and fragment-reprioritization study remains outside the measured residue path |
| `pool_trace.py` | Existing visibility into some pooled webs at cost time | Added `pool` for the upstream tuple eligibility predicate, interning and initial webs |
| `split_trace.py` | `freelist` observes first splits and child/reload order | Added `split` for independent fixed-point masks and live CFG component partitions |
| `cut_trace.py` | First-pass drop and boundary reload tracing | Added `cut` for per-instruction pressure, cut membership, compatible colours, adoption, rematerialization and mask construction |
| `sched/{tracer,model}.py` | x87 and register lowering traces, no P5 scheduling observer | Added `sched` with pre-issue predictions for supported windows and local graph/issue checks |
| `alloc_micros.py`, `validate.py`, `sched/{lab,micros}.py` | Blood II has a capture stub, replay supervisor and offline fixtures | Used the existing capture/replay pipeline and Blood II strict controls. Blupi's target-specific runners and micro corpora were not needed |

The CLI and exact source commits are documented in the
[c2trace README](scripts/c2trace/README.md).

## Validation

The ordinary object verifier `engverify.verify` checked fresh capture objects
against the manifest RVAs and shipping images, with the original NOT_LINKED
and IGNORE inputs. Accepted symbol, RVA, extent and status facts agree with
the fresh object results. There were zero binding conflicts.

| Object | Client strict before → after | Server strict before → after | Client / Server binding entries |
|---|---:|---:|---:|
| lmessage.obj | 32 → 32 | 44 → 44 | 19 / 29 |
| collision.obj | 28 → 28 | 29 → 29 | 54 / 59 |
| DPlayDriver2.obj | 82 → 82 | 91 → 91 | 66 / 76 |
| de_mainworld.obj | 28 → 28 | 26 → 26 | 53 / 54 |

All 80 observer runs in the validation matrix reproduce their entire unhooked COFF with
only the timestamp excluded, and all measured model checks agree. The table
uses counts of observed decisions or verified fields. A zero is an unvisited
checkpoint. Sched reports complete windows over total windows, followed by
the number of independently predicted issue choices. Its local models cover
the remaining measured windows.

| Function and image | Pool predicate | Split fields / partitions | Cut members / adoptions | Cost totals / writes / literal censuses | Colour picks | Sched full / total (choices) |
|---|---:|---:|---:|---:|---:|---:|
| ReadFloatFL Client, strict 0x33b50 / 176 B | 24 | 0 / 0 | 3 / 0 | 7 / 31 / 1 | 7 | 6 / 8 (40) |
| ReadFloatFL Server, strict 0x12af1 / 36 B | 5 | 0 / 0 | 0 / 0 | 1 / 1 / 0 | 1 | 0 / 1 (0) |
| ReadByteFL Server, strict 0x12a6e / 32 B | 5 | 0 / 0 | 0 / 0 | 1 / 1 / 0 | 1 | 1 / 1 (13) |
| CollideWithWorld Client, strict 0x132d0 / 1072 B | 78 | 267 / 18 | 83 / 166 | 164 / 347 / 26 | 20 | 16 / 21 (143) |
| CollideWithWorld Server, strict 0x294f / 966 B | 75 | 360 / 21 | 80 / 200 | 192 / 401 / 32 | 19 | 14 / 18 (89) |
| CDPlayDriver2::Term Client, strict 0x1f320 / 256 B | 44 | 0 / 0 | 0 / 0 | 14 / 86 / 2 | 13 | 21 / 21 (98) |
| CDPlayDriver2::Term Server, strict 0x93b4 / 210 B | 30 | 0 / 0 | 0 / 0 | 15 / 58 / 1 | 15 | 10 / 15 (59) |
| ReadByteFL Client, 4 B at +0x89 | 24 | 12 / 1 | 5 / 0 | 15 / 35 / 2 | 7 | 8 / 8 (57) |
| ClipBoxIntoTree2 Client, 2 B at +0x1f7 | 152 | 759 / 45 | 143 / 436 | 366 / 1729 / 47 | 45 | 27 / 52 (192) |

- **XFER-01 / XFER-03.** The `Term` zero web verifies at 23 reads and final
  priority +12 in Client, and 15 reads and +20 in Server. `ReadFloatFL` and
  `CollideWithWorld` are independent holdouts for pooling, costs, colours,
  pressure and local scheduling. Exact integer scheduling also passes
  `Term` and `CollideWithWorld` in both profiles.
- **XFER-04 / XFER-05.** The allocator-scoped scheduler pilot missed all
  windows. The driver at 0x40d9be uses the symbol at 0x495f1c and the relevant
  ReadByteFL and Clip windows were observed in phase 0. The Clip pilot also
  exposed a pseudo-tuple boundary at kind 0x18. Corrections for nonsynthetic
  sink height and exact FP type nibble were verified against pinned c2
  instructions, then exercised on the strict controls and both residues.
- **XFER-06 / XFER-07.** Late saved-register demotion agreed on all 17 measured
  functions. Additional positive split holdouts were `SetupBox` (84 / 14
  Client, 402 / 26 Server fields / partitions), Client
  `DoObjectCollisionResponse` (12 / 10) and Client
  `LMessageImpl::WriteMessage` (309 / 24). The writer also supplies 300
  verified adoption decisions. Server's writer and response did not visit
  the split stage.
- **XFER-09.** Strict `w_LoadWorldBsp` (Client 0x19a20 / 4400 B, Server
  0x5f3c / 3538 B) verifies 242 / 829 rematerialization scans and 49 / 98
  inserted cuts. Total checks for `cut` were 15,789 / 15,206. The local
  eviction helper at 0x48a4a2 had zero visits in the 12 TU/profile survey.
  Its backwards scan has an offline test and remains unexercised live in
  this Blood II sample.

## Client near misses

ReadByteFL at 0x33940 has a 176-byte extent and is still UNPROVEN, with four
unmasked differences at +0x89, +0x8d, +0x8f and +0x91. The ordinary object
loads `[eax+0x34]` into DX and `[eax+0x38]` into CX. Native loads the same
fields in the opposite order while keeping the DX then CX destination order,
which changes the subtraction and test encodings. The strict Server reader
calls the out-of-line reset helper.

ClipBoxIntoTree2 at 0x13c00 has a 2304-byte extent and is still UNPROVEN,
with two unmasked differences at +0x1f7 and +0x202. The ordinary object's
sphere test loads the Y and Z plane components from `[eax+4]` then
`[eax+8]`. Native reverses the two product terms and their corresponding
relocated `g_WholeSphere` addends. Source context and the declaration
placement conflict remain as described by the
[lmessage lane](../blood2_recon/docs/experiments/2026-12-01-nearmiss/lanes/sol62-lmsg.md)
and [collision lane](../blood2_recon/docs/experiments/2026-12-01-nearmiss/lanes/sol61-coll.md).

| Observer | ReadByteFL | ClipBoxIntoTree2 |
|---|---|---|
| `pool` | 24 decisions, nine interning calls and one initial literal web (1). The exchanged operands are the two packet field loads. | 152 decisions, 46 interning calls and ten initial webs. The swapped product operands read live memory: the plane fields and `g_WholeSphere`. |
| `costs` | Two passes independently count four reads and priority −5 for the pooled 1. This accounts for a separate literal web. | All 1,729 priority writes and 47 literal censuses agree. For example, the first-pass zero has 17 reads and priority −506. This explains the captured priority inputs outside the sphere-expression decision. |
| `split` | The single partition check has an empty endpoint group set. The reset load bindings are already present in the input to the scheduler. | Of 45 parent checks, 28 have empty groups, 16 have one group, and one has three. These are valid allocation splits in the surrounding function. |
| `cut` | Five cut memberships and 191 pressure checks agree. This function takes no region-adoption or rematerialization path. | 143 cuts, 436 adoption decisions, and 220 merges agree. The pressure and colour decisions explain the observed allocation path. The sphere order is isolated by the separate key control below. |
| `registers` | Seven colour picks agree. EBX has late score 2 and is demoted. The relevant scheduler-input nodes already have the DX/CX bindings. | All 45 picks agree and the late saved set has zero demotions. The sphere loads already share their EAX base entering the relevant window. |
| `sched` | Window 6 starts with the `+0x34` and `+0x38` loads in ordinals 6 and 8. The complete model predicts 6 then 8 in cycle 4, both feeding the subtract at ordinal 9. | Phase-0 window 13 enters with the two relevant plane loads in ordinals 20 (`+4`) and 23 (`+8`). The native scheduler issues them in cycles 23 and 28, with hard dependencies through the multiplies and adds. Its local checks pass. Soft/address-rewrite edges make this window ineligible for complete simulation. |

**XFER-02 / XFER-08.** The recorded comparison reversals demonstrate an
upstream cause in both cases. ReadByteFL event **158**, caller 0x4058e1,
compares `0x01017d08` and `0x000100d5`. The high halves already differ,
so changing the IDs alone cannot reverse this canonical comparison. For
Clip, event **5155**, caller 0x409324, is equal cost and compares the two
recipes `F(30510)^0x392` and `F(30510)^0x39e`. Reversing each event from
−1 to +1 in its compiler child yields **4 → 0** and **2 → 0** differing
bytes respectively. Only the target function changes in either object.
Clip's earlier same-recipe events 5137, 5143 and 5146 are inert individually.
These are diagnostic results. The canonical source residues remain open.

## Reproduce and hand off

```powershell
python -B -m unittest discover -s scripts/c2trace -p "test_*.py"
python -B scripts/c2trace/c2trace.py build-stub
python -B scripts/c2trace/c2trace.py capture xfer-lmessage-c lmessage.cpp --module Client.exe
python -B scripts/c2trace/c2trace.py capture xfer-collision-c collision.cpp --module Client.exe
python -B scripts/c2trace/c2trace.py capture xfer-DPlayDriver2-s DPlayDriver2.cpp --module Server.dll
python -B scripts/c2trace/c2trace.py capture xfer-de_mainworld-s de_mainworld.cpp --module Server.dll
python -B scripts/c2trace/c2trace.py sched xfer-lmessage-c ReadByteFL --json build/c2trace/readbyte-sched.json
python -B scripts/c2trace/c2trace.py split xfer-collision-c ClipBoxIntoTree2 --json build/c2trace/clip-split.json
python -B scripts/c2trace/c2trace.py costs xfer-DPlayDriver2-s 'Term@CDPlayDriver2' --json build/c2trace/term-costs.json
python -B scripts/c2trace/c2trace.py cut xfer-de_mainworld-s w_LoadWorldBsp --json build/c2trace/world-cut.json
python -B scripts/c2trace/c2trace.py keys xfer-lmessage-c ReadByteFL
python -B scripts/c2trace/c2trace.py force xfer-lmessage-c ReadByteFL 158 1
python -B scripts/c2trace/c2trace.py keys xfer-collision-c ClipBoxIntoTree2
python -B scripts/c2trace/c2trace.py force xfer-collision-c ClipBoxIntoTree2 5155 1
```

The offline suite passes 35 tests. Full evidence is under
`build/c2trace/xfer-validation/` including `*-strict.json`,
`*-force-*.json`, observer logs and the rare-path survey. Observer JSON
records the replay object path. Scheduler JSON also points to predictions
registered before issue. Client captures use suffix `-c`, Server `-s`.
For each other tool or control, substitute the command and function from
the table, with a matching `capture` for that image.

Winner is the c2trace tool diff. There is no source winner or search receipt.
The six other images (retail d3d.ren, soft.ren, both SDK renderers, softsnd.dll
and ima.dll) had no build or verification run. Promotion and the all-eight
gate were outside this tool lane. The ordinary object checks above leave
whole-image vtable and linker protection with the existing gate.
