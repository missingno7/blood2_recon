# xp-reset: fixed-IL c2 reset / generated-symbol separation

STATUS: done. All compiler-internal names below are OURS descriptions.
Diagnostic compiler-process edits are not reconstruction candidates or strict proof.

## Locked experiment, before execution

[EVIDENCE] Read candidates/CODEX_COMMON.md, docs/GOALS.md, README.md,
docs/WORKFLOW.md, sibling scratch/sol-xfer/FINDINGS.md and sol-env E2/method.
The sibling is read-only. E2 changes c2's pending root list at 0x453305,
head 0x4973d4, next link symbol+0x66. Captured c1 IL and its IDs stay fixed.
Blood II codex-dynarray traces establish inline renumbering at 0x44ac08,
assignment 0x44ac20, and persistent generated-symbol counter 0x491050.

[HYPOTHESIS / PREDICTION] On fixed-IL Huffman.cpp, NetMgr.cpp and SoundMgr.cpp
Client.exe captures, varying prior roots leaves all sampled post-reset values
identical: rotor=0x491100 after 0x42a90b; LR free list=NULL and next ID=1
after 0x414aa7/0x414ab3; 101 value-number buckets and 64 constant-web buckets
zero immediately after their respective clearing loops (0x4218dc/0x414ba6).
The generated-symbol counter 0x491050 persists across roots and may shift
inline-renumbered IDs. Any changed function payload must map to a measured
expression-key comparison; Sound Update's Dynarray _i/_tPtr copies are the
primary inline-history discriminator. No byte change is required for a reset
negative, and persistent-ID differences alone are not a causal byte claim.

[HYPOTHESIS / FALSIFIER] A post-reset carried value, or a changed payload
without a measured key-comparison explanation, falsifies this prediction.
A failed/aborted replay is inconclusive and remains recorded. Reordering may
change emission/COFF record order; compare common named function payloads and
relocation signatures separately, not whole-object timestamps/order.

[HYPOTHESIS / CONTROLS] Per TU: observe, reverse, target-first, target-last,
target alone, target after one and three ordinary roots. Select an
expansion-heavy predecessor where present. Record actual root order and c2
function ownership. Preserve input hashes. First run static address checks,
then capture, reset/origin/key traces; use comparator force diagnostics only
to map an observed changed payload. Force objects never enter builds.

## Scope and publication

[EVIDENCE] Writes are restricted to candidates/xp-reset. Tools are private
copies/adapters of scripts/c2trace. One compiler/debugger command at a time.
No canonical source/state, shared receipt, asset, sibling, or history changes;
no commit, push, search, promotion, or verification weakening is authorized.
Only Client.exe local compiler diagnostics are planned. All eight images'
accepted strict facts remain unchanged. No ordinary-source winner is expected.

## Results

[EVIDENCE, initial controls] Observe replays reproduce all 18 Huffman, 75 NetMgr,
and 54 SoundMgr payloads and raw relocation signatures. Reversing the root list
changes 0/3/1 payloads respectively, while every sampled reset passes. Sound's
three changed byte offsets are +0x6bf, +0x6dc and +0x755. Raw literal-symbol
relocation names/placements also vary; they will be retained and diagnosed
separately rather than called strict equality.

[EVIDENCE, control limitation] Huffman PopSmallest's initial root flag is 0x8,
where ordinary emitted roots have bit 0x20 set. Its alone/prefix1/prefix3 list
controls emit no PopSmallest and are INCONCLUSIVE for target isolation. Their
zero common-target changes are not target negatives.

[HYPOTHESIS, additional locked discriminator] Setting only PopSmallest's root
emission bit 0x20 in the owned compiler process will permit alone/prefix controls
without changing captured IL or its body. Predict identical PopSmallest bytes
and reset constants, differing generated-symbol counters. Failure to emit the
target makes these controls inconclusive; unexplained changed bytes or carried
post-reset values retain the original falsifier.

[HYPOTHESIS, causal mapping prediction before force] On changed root-order
controls, replay the baseline comparator decisions within each changed function,
checking event count, caller and operand identities. This should restore its
baseline payload exactly, with no changes in other common functions. Record the
actual differing key pairs and forced return sites. Any residual changed byte
without a measured comparison mapping fires the original byte falsifier.

Gate: not run (diagnostic experiment; worker publication prohibited).

## Completed result

[EVIDENCE] **The prediction passes; the stated falsifier did not fire.**
Three fresh Client.exe TU captures and **49 serial c2 replays** completed:
24 valid requested root-order controls (eight per TU), three inconclusive
unrooted Huffman isolation attempts, three detailed trace repeats, eight joint
comparator-restoration controls, and eleven narrower key-pair controls.
All original IL files retain their hashes. The three observe replays reproduce
all **18 / 75 / 54** named function payloads and raw relocation signatures.

[EVIDENCE] Eight primary controls change payloads: NetMgr reverse, last and
after-CreateGroupPacket; SoundMgr reverse, last, prefix1, prefix3 and after-Init.
These contain 40 changed-byte instances at **16 distinct offsets in five
functions**. All eight joint restoration predictions pass with every common
payload equal to baseline. All eleven per-key-pair predictions pass, changing
exactly the predicted offsets relative to the corresponding unforced control.
No observed changed payload byte lacks a measured comparator mapping.

[EVIDENCE] **1,895 samples of each reset family pass**, including controls
where stale LR state is present at function entry. For example, Sound Update
has next LR=11 and a non-NULL free list in the ordinary-order entry, versus
next LR=0 / NULL alone; both reach next LR=1 / NULL after the reset. Numerical
heap addresses vary and are retained in the raw records, not treated as IDs.

| State | Checked location | Every post-reset observation |
|---|---|---|
| Temp rotor | 0x42a918, after store at 0x42a90e (reset sequence starts 0x42a90b) | 0x491120 = 0x491100 |
| LR free list / next ID | 0x414ab8, after stores at 0x414aa7 / 0x414ab3 | NULL / 1 |
| Value-number buckets | 0x4218fd, after clearing loop in 0x4218dc | All 101 dwords at 0x48f8a0 zero |
| Constant-web buckets | 0x414bc3, after clearing loop in 0x414ba6 | All 64 dwords at 0x494250 zero |

[EVIDENCE] A hardware write watch on **0x491050** sees exactly one initial seed
write per replay (49 writes, stopped at 0x452f21), followed by **74,782 strictly
consecutive +1 writes**, all stopped at 0x40d5f4 after the allocator's store.
There is no intervening counter reset. GL continuation seeds are Huffman
30906, NetMgr 36062, SoundMgr 37195. The counter has already advanced by the
root-list interception, so the continuation seed is not the first caller's
counter value. The audit checks both the initial seed and every increment.

### Same IL, different preceding roots

[EVIDENCE] The following counter samples are at the target's LR entry, before
its LR reset. NetMgr's selected primary root is CNetMgr::Update; all emitted
NetMgr peers are also compared, and its packet-copy peers supply the positive.

| TU / target | Alone | After first ordinary root | After first three | Observe | Reverse | Last |
|---|---:|---:|---:|---:|---:|---:|
| Huffman / PopSmallest, isolation emission bit set | 31041 | 31042 | 31055 | 31427 | 31177 | 31471 |
| NetMgr / CNetMgr::Update | 36429 | 36435 | 36453 | 36768 | 38205 | 38903 |
| SoundMgr / CSoundMgr::Update | 37647 | 37730 | 37746 | 38533 | 37906 | 38811 |

[EVIDENCE] PopSmallest's initial flag 0x8 means requested list placement does
not always equal emission order: the unrooted first control reaches the same
counter as observe. Actual function-state samples, rather than requested
position, determine this table. The three original unrooted alone/prefix tests
remain recorded as inconclusive; their rooted replacements emit the target.
Expansion-heavy predecessor controls use existing Save@HuffmanBuilder,
CreateGroupPacket@CNetMgr and Init@CSoundMgr roots, never added functions.

[EVIDENCE] Huffman's valid controls change no payload. Some other PopSmallest
keys do change: observe versus reverse has 173 changed key pairs and three
changed comparison signs among 538 comparisons. However the established
native-SIB profile stays **0x1020017 versus 0x1020010**, with fixed FE terms
nodes=30769, anonymous index=30771, iSmallest=30772 and XOR opcode term 0x15.
The later temporary pair remains keys 0x10104 / 0x10106 (LR IDs 260 / 262).
Thus its negative is byte-inert history on this fixed IL, not a claim that all
its keys or generated symbols stayed constant.

### Inline provenance and the positive discriminator

[EVIDENCE] The audit checks **15,758 renumber groups / 47,936 assignments**:
new IDs are consecutive from the group's start to end, and old-ID buckets
(old_id & 1023) are walked in ascending order. Equal-bucket chain order is
preserved by the trace; no new tie rule is inferred. Assignment is observed
at 0x44ac20 before allocator 0x40d5d8, with the symbol store at 0x44ac28.

| Caller / control | Original FE i / tPtr | Last group's input i / tPtr | Their buckets | Final i / tPtr |
|---|---|---|---|---|
| Sound Update observe | 37170 / 37193 | 38439 / 38456 | 551 / 568 | 38480 / 38497 |
| Sound Update reverse | Same | 37813 / 37830 | 949 / 966 | 37854 / 37871 |
| NetMgr WriteType<word> observe | 35974 / 35997 | 38643 / 38660 | 755 / 772 | 38674 / 38691 |
| NetMgr WriteType<word> reverse | Same | 36967 / 36956 | 103 / 92 | 36997 / 36986 |

[EVIDENCE] The NetMgr word case is a direct inline-order positive. In its
earlier Insert group, observe sees original i at bucket 134 before the
already-generated tPtr at bucket 740. Reverse sees tPtr at bucket 77 before
the same original i at bucket 134. The next group preserves that reversed
order, so final i > tPtr. This changes destination SIB **+0x6d: 05 -> 28**.
Forcing only the measured pair 0x1907a / 0x19085 reverses exactly that byte
(three comparator hits), while every other function and byte retains the
unforced reverse result. This is c2 history with c1 IL/IDs held fixed.

[EVIDENCE] For Sound Update, using the existing codex-dynarray role names
I=i, T=tPtr, X=anonymous index input and P=F(receiver)^0x122:

| Control | I | T | X | P |
|---|---:|---:|---:|---:|
| Observe | 38480 | 38497 | 38433 | 38754 |
| Reverse | 37854 | 37871 | 37807 | 37612 |

The shifted inline IDs reverse I/P and X/P key comparisons, accounting for
the two source-array loads and final indexed store. I < T in both controls;
the destination byte at +0x6c3 stays 05 and remains the single native residue.
The measured consumer uses current inline IDs, not original FE declaration
order. This result does not identify a genuine missing historical source form.

### Individual byte-to-comparison maps

[EVIDENCE] Each row is a separate locked prediction. Keys include the high
cost/shape bits; all keys below are from the changed control. Only that pair's
comparison outcomes are reversed in the compiler child. Offsets are relative
to the named function, and every changed offset returns to its baseline value.
Other functions retain their unforced control payloads. All eleven pass.

| Control / function | Key pair | Hits | Exact offsets restored |
|---|---|---:|---|
| Sound reverse / Update, source loads | 0x192ec / 0x193de | 22 | +0x6bf, +0x6dc |
| Sound reverse / Update, final store | 0x192ec / 0x193af | 6 | +0x755 |
| Net reverse / CreateGroupPacket, loads | 0x18ed5 / 0x18fe9 | 22 | +0xa6, +0xbc |
| Net reverse / CreateGroupPacket, store | 0x18eaf / 0x18fe9 | 6 | +0x103 |
| Net reverse / WriteType<word>, loads | 0x19085 / 0x191b6 | 22 | +0x69, +0x80 |
| Net reverse / WriteType<word>, final store | 0x19075 / 0x191b6 | 6 | +0xd5 |
| Net reverse / WriteType<word>, destination | 0x1907a / 0x19085 | 3 | +0x6d |
| Net reverse / WriteType<dword>, loads | 0x1920f / 0x1930a | 22 | +0x69, +0x80 |
| Net reverse / WriteType<dword>, store | 0x19209 / 0x1930a | 6 | +0xd5 |
| Net last / AddToGroup2, loads | 0x194a6 / 0x1958e | 22 | +0x6a, +0x81 |
| Net last / AddToGroup2, store | 0x194a6 / 0x19565 | 6 | +0xd6 |

[EVIDENCE] Joint comparison restoration additionally checks each comparison's
ordinal, caller, operand topology, LR IDs, FE IDs, literal contents and names
against the baseline. Generated IDs/hash keys are the varying quantities.
Every overridden return agrees with the measured original key comparison.
The exact interventions and complete decoded operand trees remain in each
replay's result.json; pair-map-results.json checks the individual byte maps.

## Strict facts, native differences and limitations

[EVIDENCE] The unchanged engverify implementation was run on the three fresh
capture objects and full-root reverse/last objects. These are local results,
not publication or whole-image acceptance. Only EXACT_MATCH and
FUNCTION_MATCH_STRICT count in the following strict columns.

| Client.exe TU | Capture local strict | Reverse local strict | Last local strict | Published rows owned by TU, untouched |
|---|---:|---:|---:|---:|
| Huffman | 17/18 | 17/18 | 17/18 | 17 |
| NetMgr | 68/75 | 66/75 | 66/75 | 65 |
| SoundMgr | 48/54 | 48/54 | 48/54 | 48 |

[EVIDENCE] NetMgr's two local strict losses are **CreateGroupPacket** and
**WriteType<word>**. No diagnostic order control is a promotable candidate.
The extra local strict results versus published rows are not accepted gains.
Sound's three improved bytes produce no new strict function. Ambiguous
RefObj/deleting-destructor rows and all binding/conflict classifications remain
as reported by the unchanged verifier.

| Function / native RVA | Emitted extent | Native unmasked differences: capture -> reverse -> last | First non-strict difference |
|---|---:|---|---|
| PopSmallest / 0x27bf0 | 272 | 1 -> 1 -> 1 | +0x21: 0b vs native 19 |
| Sound Update / 0x621a0 | 2144 | 4 -> 1 -> 1 | Capture +0x6bf: 02 vs 10; reverse/last +0x6c3: 05 vs 28 |
| Net CreateGroupPacket / 0x41320 | 384 | 0 -> 3 -> 3 | Reverse/last +0xa6: 02 vs native 10 |
| Net WriteType<word> / 0x235e0 | 336 | 0 -> 4 -> 3 | Reverse/last +0x69: 02 vs native 10 |
| Net WriteType<dword> / 0x23f70 | 336 | 1 -> 4 -> 4 | Capture +0x6d: 05 vs native 28; reverse/last +0x69: 02 vs 10 |
| Net AddToGroup2 / 0x414c0 | 352 | 288 -> 288 -> 288 | +0x16: 0f vs native 73; substantial structural residue |

[EVIDENCE] The dword/AddToGroup2 locators above come from the local verifier's
caller bindings and are diagnostic, not new declared ownership. Unmasked byte
counts are explicitly not strict proof. Full results also retain the untouched
larger residues (including Sound's constructor), NOT_LINKED/IGNORED treatment,
relocation checks, binding tables and conflicts.

[EVIDENCE] Reordered full-root objects rename/reposition generated $T literal
symbols. The audit retains raw relocation differences and separately verifies
each referenced literal's actual bytes at the x86 memory operand's width,
plus its relocation offset/type; every full-root semantic target remains equal.
This diagnostic resolution does not alter engverify or normalize bytes into
accepted proof. Pruned-root objects can instead contain relocation indices
resolving to **.file** for omitted callee roots. The audit explicitly lists
those invalid references and checks that each belonged to an omitted function;
it never calls these partial objects relocation-equivalent or buildable.

[EVIDENCE] Images: **Client.exe** had local diagnostics only. **Server.dll,
d3d.ren, soft.ren, d3d.ren@sdk24.2a, soft.ren@sdk24.2a, ima.dll and softsnd.dll**
were not rebuilt. This lane edits no accepted state in any image. Protected
RVAs/sizes, NOT_LINKED/IGNORED, verified vtables, provenance, relocation/linker
checks and conflicts are untouched. Source copies retain original bytes and
line endings; canonical source hashes equal capture snapshots at final audit.

**Winner: none. Search: not run. Gate: not run, as expressly prohibited by the
lane brief. No ordinary-source change, transplant, filler, dummy local, asm,
volatile, pragma or declspec was introduced. No asset/compiler/oracle/sibling
file was edited; no commit/push/reset/stash/promote or sub-agent was used.**

## Handoff and recommended integration

[EVIDENCE] `AUDIT.json` is the machine-readable summary, with all primary root
lists, counters, inline provenance, reset coverage, raw relocation distinctions
and eight causal controls. Detailed evidence is under `work/cap/` and
`replays/`; individual key predictions/results are `pair-map-*.json`.
`EVIDENCE.json` pins the delivered inputs, tools, reports and outputs.

[HYPOTHESIS / recommendation] Amend **VC5-RA-13** to add these Blood II /O2 /MT
workload controls and replace the now-outdated limitation that reset evidence
exists only in Blupi. Preserve the original Blupi byte-inert negative, scoped
to its tested inputs. Explicitly state that fixed-IL c2 history is byte-active
through generated symbols in NetMgr and SoundMgr despite all four resets.

[HYPOTHESIS / recommendation] Extend **VC5-RA-08** with the NetMgr word
counterexample: identical original i/tPtr IDs, preceding-root change, measured
bucket-order reversal and a one-byte causal consumer. Add Sound's I/P and X/P
counterexample, where history changes bytes without reversing I/T.

[HYPOTHESIS / recommendation] In docs/compiler_knowledge.md and relevant
phase-model discussion, distinguish LR IDs / per-function pools from the
TU-wide c2 symbol counter. A function-history negative does not eliminate
inline-ID history, and ID movement alone does not prove a byte effect. Add the
fixed-IL root-emission and omitted-callee relocation cautions. Proposed text is
also provided in `KB-CANDIDATE.json`; no shared document was edited.

Reproduce from repository root, serially, in a fresh copy of this lane (drivers
refuse to overwrite replay directories): `lab.py static`, `lab.py capture TU`,
`lab.py replay NAME MODE`, `lab.py matrix`, the rooted/after controls documented
in result.json, then `pair_map.py`, `audit.py verify`, `audit.py audit`.
`lab.py` wraps the existing capture/key machinery and the identical c2dbg APIs;
all tool writes, TMP/TEMP and snapshots stay inside this lane. Existing global
compile locks are opened without creation/writing, preserving the machine-wide
cap; each owned compiler/debugger invocation completes before the next.
