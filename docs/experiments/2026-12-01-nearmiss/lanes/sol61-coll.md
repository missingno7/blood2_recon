# sol61-coll — collision.obj declaration placement

STATUS: done — the requested diagnosis is pinned; **no source winner**.

Canonical collision.cpp remains SHA-256
`487c770ddc82529563e8158df6ca772a61815cd45dcaa08969b9882aa8f7ad8b`.
Client retains **28 -> 28** strict functions, Server **29 -> 29**. No new strict
claim was accepted. No candidate qualified for `search.py`: both include-order
trials are inert, and the used-type relocation worsens the primary Client rows.
Search receipt / `safe`: none. Promotion / all-eight gate: not run, as required
by the lane contract. No verify-only, commit, asset edit or canonical edit.

The useful new result is a bounded declaration conflict: putting the genuine
`PushPlane` definition beside its storage fixes Client Clip's sphere sort but
changes `g_Pos` as well, creating two later sort residues. Both engine images
were compiled and verified for every tested source form.

## First discriminator: the pblock increment already exists

The current TU already declares and uses `int indices[3]` in CollideWithWorld,
including all three casts, clamps and the final block index. Its provenance
comment also already describes the contiguous coordinate region. The previous
three possible gains are now protected baseline rows:

| Image / function | Current strict result | RVA / emitted extent |
|---|---|---|
| Client CollideWithWorld | EXACT_MATCH | 0x132d0 / 1072 |
| Server CollideWithWorld | EXACT_MATCH | 0x294f / 966 |
| Client DoInterObjectCollisionResponse | EXACT_MATCH | 0x14cb0 / 640 |

They were rechecked with the unchanged verifier. Reapplying the archived
pblock candidate would therefore supply no fresh coordinate increment.

## Current targets and measured alternative

The proposed final source is unchanged canonical source. The alternative column
below describes **rejected** `collision.pushplane-at-storage.cpp`, not an accepted
after-state. Counts are the verifier's unmasked-byte differences; first offsets
come from `scratch.compare`. All listed non-strict rows remain UNPROVEN.

| Image / function | RVA / emitted extent | Baseline -> rejected alternative | First difference, baseline -> alternative |
|---|---|---:|---|
| Client ClipBoxIntoTree2 | 0x13c00 / 2304 | 2 -> 4 | +0x1f7 -> +0x487 |
| Client StairStepCollide2 | 0x14780 / 880 | 9 -> 13 | +0x83 -> +0x90 |
| Client DoPointCollision | 0x130c0 / 512 | 191 -> 191 | +0x4d -> +0x4d |
| Server DoInterObjectCollisionResponse | 0x3c19 / 463 | 2 -> 2 | +0xae -> +0xae |
| Server FitIntoPushawayPlanes | 0x3503 / 440 | 5 -> 5 | +0xf6 -> +0xf6 |
| Server AddAndMoveBack | 0x36bb / 245 | 10 -> 10 | +0x3f -> +0x3f |
| Server StairStepCollide2 | 0x37b0 / 716 | 36 -> 35 | +0x70 -> +0x78 |
| Server ClipBoxIntoTree2 | 0x2ee8 / 1159 | 611 -> 611 | +0x132 -> +0x132 |
| Server DoPointCollision | 0x279a / 433 | 93 -> 93 | +0x49 -> +0x49 |

The brief's 191/93/611 counts are correct verifier counts. The separate
`compiler_kb` / scratch distances for those three rows are 198/97/613, and stay
unchanged. These metrics have different extent/masking treatment; neither is
used to replace strict proof. Client FitIntoPushawayPlanes and response remain
EXACT_MATCH at 640 bytes each. Client AddAndMoveBack has no separate emitted row.

Full row results, initialized-data/call checks and exact source/object identities
are in `measurements/<label>/<image>/verification.json`; `trials.json` indexes
the comparisons. NOT_LINKED counts remain Client 1 and Server 2; no IGNORED
classification changed. All object-local conflict dictionaries are empty.

The binding inventories contain 54 Client and 59 Server entries. In the
PushPlane alternative five file-static symbols acquire new compiler `$S` ID
suffixes; their native address values remain unchanged. Other entries are
identical. This explains the raw binding-dictionary inequality in `trials.json`;
no binding was normalized for verification. No separate whole-image vtable or
linker closure is claimed.

## Tested families, predictions and falsifiers

Metadata files contain the hypotheses recorded before compilation.

| Family / candidate | Evidence and prediction | Result / falsifier |
|---|---|---|
| World before counter / `collision.world-before-counter-v2.cpp` | AVP2 collision.cpp includes world declarations before profiling counters. Restore only that relative include order; changed declaration timing may affect the residues. | All emitted function bytes equal baseline in both images; strict sets and binding dictionaries identical. Falsified as a gain. |
| Base definitions before math / `collision.bdefs-first.cpp` | NOLF2/Jupiter collision.cpp starts with bdefs; released basetypes_de.h already includes math.h. Remove the redundant early math include to test the genuine provider order. | All emitted function bytes equal baseline in both images; strict sets and bindings identical. Falsified as a gain. |
| PushPlane beside storage / `collision.pushplane-at-storage.cpp` | AVP2 defines PushPlane immediately before its push-plane globals, after its box/sphere globals. Moving this actually used type should shift early global IDs while restoring later context, with no fields, operations or storage added. | All 57 parents retained, but Client Clip 2 -> 4 and Stair 9 -> 13. Server Stair 36 -> 35; other requested rows unchanged. Falsified as the requested source solution. |

The initial world/counter trial inadvertently changed an unchanged include
line's terminator. Local line-ending validation caught this; the v2 candidate
restores each original terminator and was independently rerun through both-image
`try --peers` and full object inventories. The initial file/results are retained
as a rejected diagnostic, never a handoff winner. All three final trial sources
pass `agentlib.preserve_line_endings` against the byte-copied baseline.

No uniform count family, full common/object-header package, scalar term
permutation, constructor-order family or previous causal control was replayed
as a new source hypothesis. No filler declarations or dummy locals were added.

## New diagnosis: sphere and position require different key profiles

The surviving AVP2 type placement motivated the trial; the exact LT1 placement
is **unrecovered**. Its relocation removes seven front-end IDs before the early
globals and restores them before pushaway storage. Captures confirm the same
changes in both images:

| Symbol/context | Baseline | PushPlane beside storage |
|---|---:|---:|
| g_pRequest | 30504 | 30497 |
| g_pCollideInfo | 30505 | 30498 |
| g_WholeSphere | 30510 | 30503 |
| g_Pos | 30521 | 30514 |
| g_Offset | 30525 | 30518 |
| g_MovePoints | 30550 | 30550 |
| Clip pRoot | 30815 | 30815 |
| Fit pts / anonymous index / pPlane | 30738 / 30742 / 30747 | unchanged |
| Stair pRoot / pPlane | 30867 / 30868 | unchanged |
| Response pObj1 / pObj2 | 31004 / 31005 | unchanged |
| Back-end start seed | 31050 | 31050 |

Let `F(n) = (n ^ (n >> 16)) & 0xffff`. With the captured operand recipes:

* Client Clip's quick-sphere Y/Z order requires
  `(F(sphere) ^ 0x392) < (F(sphere) ^ 0x39e)`, hence `F(sphere) & 8 == 0`.
  The relocation changes 30510 -> 30503 and removes the original +0x1f7 island.
* Two later `DIST_TO_PLANE(g_Pos[0], ...)` regions require the opposite Y/Z
  profile: `(F(pos) ^ 0x392) > (F(pos) ^ 0x39e)`, hence `F(pos) & 8 != 0`.
  The relocation changes 30521 -> 30514, flips this bit and creates the four
  remaining differences, first at +0x487 and +0x7db.

The final comparisons on the new capture are events **5452** and **5809**,
caller `0x409324`. Each compares `F(30514)^0x39e` with `F(30514)^0x392`.
The baseline result is -1; the native order needs +1 on this candidate.
Recipe-checked compiler-child controls give:

| Diagnostic intervention | Clip differing bytes | First difference |
|---|---:|---|
| None, ordinary relocated-type source | 4 | +0x487 |
| 5452 -> +1 only | 2 | +0x7db |
| 5809 -> +1 only | 2 | +0x487 |
| Both -> +1 | 0; unchanged verifier EXACT_MATCH, raw_equal true | none |

Only Clip's function bytes change in these controls. The complete control's
2304-byte extent, unique native hit and all call/data bindings pass the ordinary
verifier; eight raw operand/addend bytes change, four of which are counted by
the masked-distance comparator. No extent or padding was altered.

**These are diagnostic objects, never reconstructed builds or source proof.**
Their individual and combined results are under `controls/force-pos-*/`.
`diagnosis.json` preserves the exact recipes; `clip-recipes.json` preserves the
broader comparison context. Incomplete unrelated expression snapshots were
excluded from recipe extraction and are explicitly listed there.

Captures use scratch trees at canonical source/include paths. An independent
unperturbed replay and the normal gate-layout object have identical function
bytes: all 32 Client and 37 Server emitted functions. `capture-audit.json` pins
this check and compiler c2 SHA-256
`e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae`.
These are bounded causal results; this lane does not claim exhaustive context
closure and did not substitute a partial key screen for an all-comparison sweep.

The Server Fit and response decisions retain their old recipes and residues;
the new source arrangement does not change their deciding local/parameter IDs.
The previously pinned opposite-image Fit/response and Stair constraints remain
relevant; this trial does not solve or invalidate them.

## Resumable handoff

Winner TU: **none**. Search receipt: **none**. Promotion gate: **not run**.
The six other images — d3d.ren, soft.ren, both SDK renderers, softsnd.dll and
ima.dll — were not built or modified. Their all-eight protections are unchanged;
no new verification claim is made for them.

A useful re-entry needs authentic LT1 header/type/declaration placement or
actual operand-identity evidence that makes the sphere profile native while
retaining the position profile, later protected function context, and both
Stair images. The zero-net-cost PushPlane-at-storage form shifts both early
IDs by -7 and fails. Do not repair it with filler or put the type in an
unevidenced slot merely to restore a counter value. The two genuine include
order alternatives tested here are fully inert and should not be repeated.

`handoff.json`, `trials.json`, `diagnosis.json`, `source-identity.json` and the
three `round-*.json` files are the lane-local handoff. No new ownership or
insight receipt was written through context.record/claim because this task
explicitly permits recon/results writes only from search.py. `resume.txt`
retains the read-only resume packet. Source/provenance/manifests/accepted-state
publication remains with the coordinator.
