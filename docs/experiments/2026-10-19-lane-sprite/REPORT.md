# lane-sprite handoff

STATUS: partial. No new strict row and no improvement over the previously returned 816-byte checkpoint. Nineteen new source discriminators were tested and rejected. The inherited checkpoint was replayed from its immutable patch, rebuilt, and passed a fresh four-image whole-module search.

Winner/checkpoint: `candidates/lane-sprite/winner.cpp`

- Source SHA-256: `041dd97f4a2654d69bd26f39c6b5bcf223b4b218ad8af5e7f1e12584d8519458`.
- Canonical base: `0d20a4a6c403f4cc94a2a8264e2bf39fe01b14e3babaf37961c8664b9fa183dd`.
- Ancestry: replay of `recon/experiments/patches/d49ce3bdd71eb6bb3b2b4ff62bc325ff07fac541632e97eaaaf52d9ec96b2f86.json`, previously returned by `recon/results/20261018T164513189575Z-codex-d3d3-217fb0e32c03.json`. This lane does not claim its 60-byte reduction as new work.
- Fresh search: `recon/results/20261019T012504381768Z-lane-sprite-609aa2b3a18c.json`, `whole-module/regression-checked`, **safe: true**, no protected failures.
- Promotion gate: not run, as instructed. No canonical source, manifest, ledger, provenance, or verification rule was edited; no commit/push/promotion.

## Strict facts in all four images

Only EXACT_MATCH and FUNCTION_MATCH_STRICT are counted. Counts below belong to main `drawsprite.obj`; the whole-module search also checks its outside-region peers.

| Image | Strict before | Strict after | Newly strict | Regressions | Reference failures |
|---|---:|---:|---:|---:|---:|
| d3d.ren | 14 | 14 | 0 | 0 | 0 |
| soft.ren | 3 | 3 | 0 | 0 | 0 |
| d3d.ren@sdk24.2a | 2 | 2 | 0 | 0 | 0 |
| soft.ren@sdk24.2a | 2 | 2 | 0 | 0 | 0 |

All 21 accepted main-object functions have identical raw code and relocation names/addends between the private baseline and winner. See `strict-peer-identities.json`. The second source key, `drawsprite_xform.obj`, receives no active-branch source change; the search found no whole-image strict loss. No locator, RVA, size, NOT_LINKED/IGNORED, vtable, linker, relocation or conflict protection was relaxed.

The inherited billboard-only color helper adds an emitted UNPROVEN helper. The search reports one structural mismatch; `safe: true` is exploratory protection of existing claims, not proof of that helper or closure of the billboard body.

## Anchored non-strict bodies and first differences

Differences are unmasked bytes, not strict proof. Offsets are relative to the manifest entry. The retail billboard entry is the stack stub at RVA 0x307b0, followed by the register entry at 0x307b8. Its inventory stub size of eight bytes must not be interpreted as the size of the reconstructed combined body.

| Image/body | Oracle RVA | Candidate emitted size | Before differing bytes | Winner differing bytes | First difference, before/after |
|---|---:|---:|---:|---:|---|
| d3d.ren billboard r_DrawSprite | 0x307b0 | 9392 | 876 | 816 | +0x43d / +0x43d |
| soft.ren r_DrawSprite | 0x1f540 | 1456 | 8771 | 8771 | +0 / +0 |
| soft.ren rotatable | 0x1de80 | 1488 | 5725 | 5725 | +0 / +0 |
| SDK D3D r_DrawSprite | 0x2c590 | 2816 | 2497 | 2497 | +8 / +8 |
| SDK D3D rotatable | 0x2a9d0 | 3168 | 2887 | 2887 | +0 / +0 |
| SDK software r_DrawSprite | 0x1d7b0 | 1360 | 1150 | 1150 | +0 / +0 |
| SDK software rotatable | 0x1c1a0 | 1376 | 1239 | 1239 | +0 / +0 |

Retail D3D's first mismatch is the color alpha home: native `mov byte ptr [ebp-0x391],al`, winner `[ebp-0x519]`. Frame allocation remains 0x920. Rotatable remains strict in the whole-image search; its emitted 7568-byte body, color helper, bias helper, projection helper and list pass have zero unmasked differences locally.

Four retail clippers remain CONTENT_EQUIVALENT_AMBIGUOUS in whole-image context: Left (RVA 0x4350, emitted704), Top (0x4610,688), Right (0x48c0,688), Bottom (0x4b70,704). Their unmasked code has no first difference; binding ambiguity remains protected. Other unanchored non-strict rows have no proven native locator, so no first-difference number is invented for them. Detailed rows are in `baseline.json` and `inherited.json`.

## New tests and falsifiers

Every test has its own `<name>-round.json` containing hypothesis, prediction, falsifier and KB rules. `tested-families.json` collects final observations. Only the winner was sent to search; rejected private probes are not all-image proofs.

| Family / candidate stems | Retail billboard result | Falsifier observed |
|---|---|---|
| Complete vertex interface: vertex-scalar, vertex-value, vertex-ref | sizes9840/10064/9872; differences5883/6227/8798 | Added copying/lowering changes the required native shape; no gain. |
| Small interfaces: uv-helper, rgba-helper, position-helper | size9392; differences838/898/816 | No improvement over816. |
| Billboard dispatch: local-dispatch, reference-dispatch, split-dispatch | size9392; differences816/816/854 | Same or worse packet/displacement outcome. |
| Color representation: fog-record | size9392; differences898 | Nested fog record did not improve the early-reference order. |
| Live scalar color leaves: rgba-leaves, fog-leaves, both-leaves | sizes9488/9536/9600; differences5479/5485/5580 | Stores did not coalesce to native code. |
| Existing helper extern declarations: pool-transform, pool-worldclip, pool-project, pool-bias | target stays9392/816 | Transform copy shifts constants before strict rotatable; worldclip adds the wrong packet group; project/bias have no useful packet change. |
| Copy after owner/list: pool-transform-after-owner, pool-transform-after-list | target stays9392/816 | After-owner loses the strict color copy and changes rotatable to5888 bytes; after-list retains old output without the missing copy. |

Two initial small-interface probes had newline-sensitive replacement patterns that left their intended rewrites unapplied. Those preliminary no-op observations were discarded. All 19 candidates were regenerated with the source's LF endings and rerun; the table records the corrected runs. Winner and baseline retain LF endings, with no CRLF lines.

## Useful compiler evidence and remaining diagnoses

`probe.py` invokes the pinned renderer compile path (`build_renderer.compile_module`) with actual ICL3.0/2.4 flags and defines in a tool-created scratch tree. It does not use a substitute compiler or write accepted state. Local isolated retail verification gives11 strict instead of14 because it lacks whole-image binding context; its `.data1` conflict is not an accepted regression. The fresh search resolves the full context and retains all14.

`trace.py` captures the driver expansion using `icl -#`, then runs the actual mcpcom command with `-mIPOPT_trace=3` and8 **before the final source argument**. Appending the trace option after the input produces EDG's "too many arguments" error. Successful traces are under `objects/inherited/trace/ip3.txt` and `ip8.txt`.

The required sampler and all six plane clippers are expanded into the billboard. Bias/projection are refused at the exhausted caller total (trace reports stmt3312, inlined3223 at those sites). This rules out a missing required expansion as the present cause.

`phase.py` successfully captures `P2OPT_show_graph_pre_phase2`; pre/post-phase1 and post-phase2 spellings are unsupported. Together with the normal pre-phase3 graph this directly shows:

- Pre-phase2 VOGEN IDs208/211/214 describe the three scalar x/y/z vertex-array fields. Pre-phase3 reuses those exact IDs for near/left/top bInside addresses.
- Right/bottom first references remain1648/1938, after color610. A valid source discriminator still needs two more early **live** references without changing storage or emitted semantics.
- Winner light packet order remains Y -> XY -> samples -> finalColor -> fSamplePt -> vInv -> gridCoords. Native requires the previously identified Y -> gridCoords -> XY -> samples ordering. Grid coordinates' later numeric operation IDs remain unresolved.
- `.data1` equals the prior checkpoint, not the native pool: native has another1.0 at pool+0x54 (VA0x10058f9c), while ours starts the following zero there. The neighboring+0x50 (VA0x10058f98) already contains1.0. No invented filler constant was added. Retaining a genuine TransformClipProject copy can emit another1.0, but tested placements do not preserve all protected peer materialization.
- Native quad fill still groups UV stores before forward x/y and subsequent z/color/specular stores. The new interfaces did not recover that schedule.

Graphs and native/ours disassembly are retained in the lane. `analyze.py inherited` regenerates the packet summary. A resumable next task should target an evidence-supported vertex/UV representation that changes the two missing VOGEN lifetimes, or identify the actual discarded helper owning the adjacent1.0 packet. Do not retry the rejected interfaces or copy placements without new evidence.

Tool limitations: source-path TU lookup is ambiguous because of the xform key; use `--tu drawsprite.obj`. TU `--more --diff --asm --seed` also fails internally on that ambiguity, so function-qualified context was used. `compiler_kb.py try` routes through the VC5 command builder here and fails on D3D declarations; its failed result was not treated as an ICL probe. No tool or manifest was patched to bypass these limitations.

## Round 2 — mechanism study

STATUS: partial. The frame allocation mechanism and the exact392-byte discrepancy are accounted for. No new source winner reaches native alpha while preserving peers. `winner.cpp` remains the unchanged Round1 checkpoint (SHA-256 `041dd97f4a2654d69bd26f39c6b5bcf223b4b218ad8af5e7f1e12584d8519458`,816 differing bytes). No new source-form sweep, full search, promotion or canonical edit was performed in this round.

### Frame assignment and allocation stages

The winner was freshly compiled with the native ICL command and both requested pre-phase3 graph/symbol-table options. Complete output is `objects/winner/d3d.ren/graph.txt`; the printed assignment is `r2-frame-assignment.txt`, with machine-readable packets in `winner-r2-packets.json`. `r2-native-packet-map.json` retains individual same-offset, same-shaped native instruction pairs for native homes. Ambiguous pairs in the differently scheduled vertex-fill region remain listed as alternatives rather than silently selected.

Two additional print-only diagnostics were found in the unmodified compiler:

```
-Qoption,2,-mP2OPT_show_major_states=TRUE
-Qoption,2,-mP3OPT_show_debug_trace=TRUE
-Qoption,2,-mP3OPT_pcg_debug_level=255
```

`r2-traces/major.txt` reports `PACK_alloc_auto_offset: 1968` (0x7b0) for the billboard. `r2-traces/pcg-full.txt` supplies six code-generator snapshots; the billboard-only extract is `r2-traces/billboard-pcg.txt`:

| Stage | Reported frame size |
|---|---:|
| translation | 1988 |
| optimization | 1988 |
| disambiguation | 1988 |
| register allocation | 2272 |
| unrolling | 2272 |
| scheduling | 2320 (0x910) |
| emitted machine stack reservation | 2336 (0x920) |

The initial20 bytes beyond the fixed automatic cursor and the final16-byte difference between reported frame size and machine reservation are kept separate; their precise ABI bookkeeping roles are not established here. Later growth is284 bytes at allocation and48 at scheduling. The emitted EBP-relative fixed packet origin is `EBP-0x910`, verified against the symbol-table offsets and instructions. Print-only diagnostic objects have identical target code and relocation identities to the ordinary winner compile.

The alpha is **not an independently spilled byte**. The source's address-taken4-byte color packet has automatic offset0x3f4; the TLRGB alpha member is at byte3, giving:

```
alpha = -0x910 + 0x3f4 + 3 = -0x519
```

The low fixed-frame prefix is an outgoing argument packet of24 bytes followed by30 inline-argument input-copy packets of4 bytes, each aligned to8 bytes. They end at0x104. They are a distinct leading allocation group; applying the normal operation-ID sort blindly to them would be wrong. The existing RoundFloatToInt input copies account for this group; its output integers are separate address-taken scalar packets. No new asm or intrinsic was introduced.

### Exact rule and native discrepancy

For the remaining fixed-home automatic packets, visit surviving references in increasing **numeric IR operation ID**, allocate an unallocated containing packet at the current cursor with its required alignment, then advance by its size. A member inherits that packet base plus its field offset. The relevant minimum is after lowering/CSE; source declaration order, lexical first use, and the first machine store are not substitutes for it. Later register homes/spills are allocated separately.

`r2_model.py` implements this aligned prefix sum, with no source/object manipulation. It predicts **55/55 packet offsets** in the winner and in each of the three bounded controls:220/220 observations across four related contexts. See `r2-model-validation.json`. This is mechanistic evidence, not four independent corpus routines or a strict-match claim.

| Packet/group | Size | Winner automatic offset | Winner first IR ID | Native EBP home |
|---|---:|---:|---:|---:|
| vertex array |128|0x104|1|−0x80c (entry LEA) |
| fog aggregate |4|0x184|77|−0x78c |
| camera vector |12|0x188|79|−0x788 |
| near classification array |200|0x194|208|−0x77c |
| left classification array |200|0x25c|211|−0x6b4 |
| top classification array |200|0x324|214|−0x5ec |
| billboard count |4|0x3ec|270|−0x38c |
| billboard cursor |4|0x3f0|340|−0x390 |
| color container |4|0x3f4|610|−0x394; alpha−0x391 |
| right classification array |200|0x4f8|1648|−0x524 |
| bottom classification array |200|0x5d0|1938|−0x45c |
| far classification array |200|0x6a8|2241|−0x288 |

Native has the same prefix through the first three plane arrays. It puts right and bottom immediately after them, then color, then cursor and count. Winner puts count/cursor/color first and the other two arrays later. The exact arithmetic is:

```
winner color base = 0x104+128+4+12+3*200+4+4 = 0x3f4
native color base = 0x104+128+4+12+5*200     = 0x57c
native alpha      = -0x910+0x57c+3          = -0x391
required move     = 2*200-2*4               = 392 = 0x188
```

This explains the discrepancy without attributing it to a larger frame or an unexplained spill. Reaching the native alpha requires both additional live arrays to rank before color and the cursor/count to rank after it. The native cursor/count immediately follow color, so moving them arbitrarily late does not recover the rest of the layout.

### What lies between the two alpha addresses

In the winner, the half-open address interval `[EBP-0x519, EBP-0x391)` has392 bytes. It contains the following **fixed** packets, not later spills. Sizes below are full packet sizes; the first and last packets intersect only partly.

| Winner packet | EBP start | Size | First IR reference |
|---|---:|---:|---:|
| color (alpha byte only in interval) |−0x51c|4|610 |
| conversion result `.54` |−0x518|4|623 |
| conversion result `.55` |−0x514|4|632 |
| conversion result `.56` |−0x510|4|640 |
| conversion result `.67` |−0x50c|4|643 |
| conversion result `.66` |−0x508|4|646 |
| lit-color vector `c` |−0x504|12|649 |
| conversion result `.65` |−0x4f8|4|651 |
| light RGB aggregate |−0x4f4|4|666 |
| dynamic-light addition vector |−0x4f0|12|669 |
| Y samples |−0x4e4|24|746 |
| XY samples |−0x4cc|24|958 |
| eight samples |−0x4b4|96|992 |
| final sample color |−0x454|12|1182 |
| fractional sample point |−0x448|12|1237 |
| inverse interpolation weights |−0x43c|12|1258 |
| integer grid coordinates |−0x430|12|1261 |
| dispatcher output cursor |−0x424|4|1546 |
| dispatcher vertex cursor |−0x420|4|1548 |
| dispatcher vertex count |−0x41c|4|1550 |
| right classification array (first135 bytes in interval) |−0x418|200|1648 |

Thus the interval is1 color byte +24 result bytes +232 other fixed bytes +135 array bytes =392. In the **native** layout the same coordinate interval instead intersects the last189 bytes of right's array, all200 bytes of bottom's array, and the first3 bytes of color. This is packet reordering, not392 bytes of newly introduced storage. Later non-packet/register/spill accesses lie above the fixed packet region, starting at EBP−0x160; see `r2-spill-accesses.json` and the PCG stage trace.

### Preregistered source predictions and falsifiers

Only three bounded controls were compiled. They preserve LF line bytes and use live existing computations. Each has a preceding `r2-*-round.json`.

1. **Declaration-order control.** Prediction: reversing genuine declarations leaves surviving IDs and color offset unchanged. Observed ID610, offset0x3f4, alpha−0x519,9392 bytes/816 differing, and identical raw target code/relocations. All14 local accepted retail-peer identities retained. Prediction confirmed; declaration order cannot supply the native displacement.
2. **Output-write ownership.** Prediction: moving cursor/count initialization into the existing color helper would move their first surviving references after color and isolate an8-byte color shift. Falsifier observed: caller address-taking uses survive at IDs334/343, before color611; color stays0x3f4/alpha−0x519. The source-to-rank prediction is falsified, while the packet allocation model still predicts every offset. Target9392/842; all14 local accepted retail-peer identities retained. Rejected.
3. **Complete ownership of cursor/count.** New discriminator: remove the early caller references by moving their declaration **and every use**, including clipping address-taking, into the actual clipping/draw tail helper. Prediction: with the prefix and three early arrays unchanged, color moves down exactly8 bytes to offset0x3ec, alpha−0x521. **Observed exactly that**, color ID562; cursor/count references now1500/1520. Target9392/frame0x920,834 differing bytes. This validates the8-byte mechanism but fails as a winner: only12/14 local accepted-peer raw identities remain (bias helper and rotatable materialization change). It also places cursor/count later than their native positions. No search/promotion was attempted for this rejected control.

The positive **IR-order** prediction for alpha−0x391 is exact: remove those two scalars from the prefix and add the two existing200-byte arrays before color, with other sizes/alignment unchanged. However, no evidence-backed ordinary source property was found that supplies those two additional early array references **and** the native cursor/count rank while preserving the rest. It would be misleading to name declaration order or an arbitrary helper wrapper as that recovered property. No padding, enlarged object, fake reference, dummy computation or manual layout was used to force it.

As a read-only check, retained graphs from ten Round1 variants were inspected (`r2-retrospective.json`); every one still has only three plane arrays before color. Those source families were not recompiled or swept in Round2. The original three early references still come from the eliminated vertex x/y/z VOGENs. A valid next source experiment needs evidence for **two more genuine reference lifetimes**, not another spelling permutation.

### KB candidate and gate state

`KB-CANDIDATE.json` proposes portable wording for fixed packet member homes, the distinction from later spills, and complete ownership versus moving only definitions. Game addresses/identifiers are confined to its evidence. It is an INDICATED extension of ICL-LOC-04, not a published compiler rule.

The Round1 winner and its four-image receipt remain unchanged: strict main-TU facts14/3/2/2, no strict gain. Round2 adds mechanism evidence and rejected controls, not a new all-image gate result. The known local peer change prevents the tail control from advancing. Promotion remains coordinator-only and was not run.
