# sol-x87: operand order, source forms and shared context

STATUS: partial. No requested Server row became strict. A debug-attested object
alias produces a useful Client `si_TiltToPlane` frontier: 296 -> 118 diagnostic
bytes and emitted extent 480 -> 448, matching the native 448-byte span. Server
remains 6 bytes. The paired object screens retain all 219 Server and 202 Client
strict rows. **These are exploratory facts, not accepted matching claims.**

Proposed frontier source: `serverde-tilt-obj.cpp`; search metadata:
`serverde-round.json`. Whole-module search result: **safe=true**,
`recon/results/20261101T133111937653Z-sol-x87-6cca0a335469.json` (decoded as
`search-decoded.json` here). Server: 219 retained strict, no improvements/losses;
Client: 202 retained strict, one improved non-strict, zero regressions/reference
failures. The Client structural mismatch reported for `_RecurseAndFindContainers`
is pre-existing and unchanged, not a new loss. Retry input hashes stayed stable.
The first invocation refused `Canonical inputs changed during region search`;
see `search-first-refusal.txt` and `input-drift.json`. No promotion was run.

## Mechanism and limits

The mechanism is already recorded in VC5-X87-04, not newly discovered here:
commutative operands are sorted by expression keys (cost/shape in the high half,
opcode XOR hashed symbol IDs in the low half). Scalar term spelling does not
control that sort. Then c2 0x462ba7 lowers the ordered arithmetic inputs according
to virtual-stack residence; 0x45f3df selects ordinary/reversed/popping opcodes.
When both inputs are resident, the comparison is **current stack-top alias versus
right-input alias**, not left alias versus right alias. A resident right input
alone takes reversal plus swap. Physical exchanges are a separate later pass.
Consequently `fsubr`/`fdivr` or ST indices do not by themselves identify a different
source subtraction/division expression.

Fresh captures `sol-x87-{impl_common,serverde_impl,motion,collision}` reproduce
all captured function bytes. The seven JSON traces in this lane validate **193
arithmetic lowering decisions, zero disagreements**: rotation 25, Tilt 45,
attached transform 36, cone 32, Cross 9, Add 17, Stair 29. This confirms lowering
on supplied compiler inputs, not the source property missing from the native
build. The Client alias's physical replay additionally passes 124 stack checks;
the Server Tilt physical pass is not invoked, and no checks are claimed for it.
Prior complete/partial key sweeps in luna-sweep and the pinned collision
report were consulted; their lack of single-event closure is not a proof that
joint key decisions or real changed topology cannot solve a row.

One concrete constraint rules out a tempting local shuffle. Attached transform's
final events 11384/11395/11406 compare `F(right=37293)` against
`F(hAttachment=37280)^0x122`: 0x91ad versus 0x9082, cost half 0x0001 on both.
Native needs the opposite order. Permuting existing locals within their present
nearby ID range cannot cross that 0x100 separation. FE+96 is the first positive
uniform shift satisfying this *one fixed pair*, not a whole-function solution
or permission for filler. Earlier body/inline/header context or actual operand
identity must change. `keys-attached.json` preserves the full inputs.

The pinned RTM front-end study (VC5-CTX-12) independently warns that template
body allocation timing and intermediate inline bucket walks can change these
IDs nonuniformly. Its +286/+704 observations are not counts of missing genuine
declarations. No compiler switch or altered compiler binary was used here.

## Original evidence

Shogo `/Od` bodies support the existing macro arithmetic, not a replacement
common operator that closes this family:

- Rotation: link-order/content candidate 0x26c21 has the existing three byte
  conversions, fake-up construction, one dot/magnitude division scalar, and
  three scaled additions. Pairing is our content inference, not a named debug map.
- `AddAndMoveBack`: content candidate 0x99e6 scales all three destination
  components, then adds the start position. The ordinary split-macro trial is
  codegen-inert here, consistent with CSE recovering the combined expression.
- `Cross`: actual body is **0x35180**, immediately before the mapped MagSqr
  region. It computes three constructor arguments and returns through the hidden
  result pointer (`ret 0x10`); the released constructor-return form is supported.
  Named-result/copy alternatives fail the native extent, rather than solving order.
- Tilt: mapped 0x55c2f constructs right then forward and stores an object alias
  at 0x55c45..4b before the two macro crosses, normalization and repeated magnitude
  expressions. The alias name `pObj` is OURS; its existence/use is debug-attested.
- Attached transform: mapped 0x54d55 has nodePos/nodeRot then right/up/forward
  construction and repeated `ToModel` calls. Restoring those actual call boundaries
  alone leaves both image distances unchanged.
- Cone: 0x52009 supports a staged plane distance and a call through thunk 0x12b2.
  The latter resolves to 0x1fa60, returning `pObj->sd != NULL`; Linux names the
  weak inline `IsServerObject__FP7DObject`. A real helper restoration was tested,
  with all three TU consumers converted, and rejected for strict peer losses.
- Stair: mapped/content-supported 0x9e2c has a fourth used velocity vector and
  root-plane reads. Those forms and the complete joint native-order controls are
  already covered by the pinned collision report; they were not repeated here.

ShogoSource.zip's DVector expressions/macros agree with the released header.
The AVP2 SDK's real `Cross(const _CVector<T> v)` variant supplies a further
source-backed discriminator; it is inert in both images of all four target TUs.
Sibling source remains guidance; Blood II native bytes remain authoritative.

## Requested rows and protections

The following native locators and Server extents are unchanged. Distances are
diagnostics, not strict proof; the first offset excludes relocation bytes.

| Server row | RVA / extent | Before -> retained frontier | First difference |
|---|---|---:|---|
| ic_UncompressSuperRotation | 0x10095 / 194 | 4 -> 4 | +0x7c |
| si_TiltToPlane | 0x25322 / 387 | 6 -> 6 | +0xb8 |
| si_GetAttachedModelNodeTransform | 0x249e6 / 645 | 12 -> 12 | +0xe3 |
| si_RecurseAndFindObjectsInCone | 0x23581 / 469 | 34 -> 34 | +0xc2 |
| _CVector<float>::Cross | 0x15ac9 / 58 | 8 -> 8 | +0xa |
| AddAndMoveBack | 0x36bb / 245 | 10 -> 10 | +0x3f |
| StairStepCollide2 | 0x37b0 / 716 | 36 -> 36 | +0x70 |

Every requested Server row remains UNPROVEN. Client Stair stays 9 bytes at
0x14780 / 880, first +0x83. Client Tilt at 0x54080 has native span 448; its source
payload decreases 480 -> 448, first difference stays +0x2, frame changes
0x10 -> 0x24 against native 0x18. `tilt-capture-byte-diffs.json` retains exact
payload hashes and diagnostic comparisons. The baseline's 296-byte tool distance
includes its extra 32 emitted bytes; no native extent was changed or truncated.

Paired accepted object-local counts before -> after the retained frontier are:
impl_common Server 72 -> 72 / Client 52 -> 52; serverde_impl 219 -> 219 / 202 -> 202;
collision 29 -> 29 / 28 -> 28; motion 0 -> 0 / 0 -> 0. Motion's IGNORED and
non-emitted copies remain protected; zero accepted rows is not TU closure.
Client Cross and Add have no separately emitted target row, so Client peer
screens use CalcMotion and StairStepCollide2 respectively; rotation uses Encode.

No renderer or driver source was edited. No new all-eight reproducibility,
vtables, relocation/linker binding or conflict claim is made without the
publication gate. No accepted rows, locators, NOT_LINKED/IGNORED classifications,
provenance, verifier, oracle, compiler executable or Git history were edited by
this lane. The census was 14/15 validation controls (zero replay drift): the SDK
d3d_CopyNoExtra ambiguity control was absent in that snapshot; that
unrelated failure was not weakened or repaired here.

| Other image | Outcome for retained TU-only frontier |
|---|---|
| d3d.ren | No changed consumer; no candidate publication-gate claim. |
| soft.ren | No changed consumer; no candidate publication-gate claim. |
| d3d.ren@sdk24.2a | No changed consumer; outside ledger drift recorded separately. |
| soft.ren@sdk24.2a | No changed consumer; no candidate publication-gate claim. |
| softsnd.dll | No changed consumer; no candidate publication-gate claim. |
| ima.dll | No changed consumer; no candidate publication-gate claim. |

## Tested source families

All completed source candidates were compiled sequentially with the pinned VC5
SP3 flags and `compiler_kb.py try --src ... --peers` in both images. Full output
is in the matching `*.txt` files; `lane.py` preserves the generator/commands.
Candidates are copied and edited as bytes, preserving unchanged line endings.

| Family | Prediction / falsifier | Result |
|---|---|---|
| Debug Add scale-then-add | Real macro lifetime may change CSE; unchanged target falsifies | Server 10, Client Stair 9; 29/28 parents held, inert. |
| Add named fraction scalar | Consumed scalar changes fraction identity; worse target/any strict loss rejects | Server 93; response gains but SimpleBox loses; Client loses three parents. Rejected. |
| Add reuses dot1 for fraction | Same identity discriminator with no new local | Server 93, Client Stair 9; parents held, target worse. |
| Cross named constructor result / explicit result fields | Real result lifetime changes receiver/argument ordering without extra copy | Both Server 62 vs 8, added stack/copy structure; Client CalcMotion 2082/2186 vs 2073. Rejected. |
| AVP2 const-by-value Cross | Real qualifier could change operand identity/template timing | Motion 8/2073, impl 4/19, collision Stair 36/9, attached 12/903; every measured parent held, inert. |
| Rotation dot staging / negative-numerator staging | Consumed scalar staging changes the two isolated products | Server 72 in both vs 4; Client Encode 19/296 vs 19; negative staging loses Client UncompressRotation. |
| Rotation released member Dot/MagSqr | Genuine by-value helper boundary changes CSE inputs | Server 159, Client Encode 288; Client UncompressRotation lost. Extra emitted MagSqr is not accepted proof. |
| Rotation vector scaled-add operators | Real operator boundary changes scaled-product identity | Server 173, Client Encode 344; Client UncompressRotation lost. |
| Tilt vector constructor order only | Debug order changes vector IDs; no byte reduction falsifies | Server 6 / Client 296, parents held, inert. |
| Tilt consumed object alias | Debug-attested alias changes repeated object accesses; no gain or peer loss rejects | Server 6 / Client 118, parents 219/202 held. Alias-only and alias-first controls give the same distances; ctor order alone is inert. Retained frontier. |
| Attached ToModel calls | Restore all four debug-attested conversion boundaries in this function | 12/903, parents held, inert. |
| Cone staged plane distance | Debug-attested existing dist local changes CSE identity | Server 34 / Client 343 unchanged; parents held, inert. |
| IsServerObject inline + all three consumers | Actual sibling helper changes use/inline context | Server cone 34; loses AnyPointsOnBackside and Frontside (219 -> 217); Client cone 343 -> 342 with 202 parents held, rejected. Header declaration location explicitly uncertain. |
| Shared scalar constructor initializer list | Changes real member initialization shape without new declarations | Inert in both images of all four TUs; Cross 8, rotation 4, Server Stair 36, Server Tilt 6. No strict gains/losses. Spelling is a hypothesis, not recovered text. |
| Shared VEC_NORM scalar direct initialization | Changes consumed temporary declaration/assignment shape | Inert in both images of all four TUs, same distances and parent sets. No new missing macro form identified. |

The named/assigned-result Cross and scalar/operator alternatives are source-form
hypotheses, not recovered original text. None is a source donor. Source-backed
negative evidence does not prove the entire context family impossible.

## Handoff and promotion

The Server x87 family still needs genuine earlier type/header/body context or
new source evidence that changes the required operand identities while preserving
the paired images. Do not supply count donors or replay scalar term permutations.
The pinned collision report already has complete joint controls explaining its
old displacement residues; the remaining task is source recovery.

Only `serverde-tilt-obj.cpp` qualified for a whole-module search. Other TUs had no
zero-loss useful source gain, so no full searches were spent on their losers.
The sole candidate was retried only after an input-drift refusal, with complete
input dictionaries saved for that retry. Search receipts are exploratory evidence.

Final resume confirms `source_current=true`, `status=returned`. It reports
`baseline_current=false` because **after the successful stable search** outside
work changed `recon/renderer/d3d/d3d_lightmap_pages.cpp` and the SDK d3d ledger;
`post-search-drift.json` preserves that comparison. The earlier proof witness is
kept intact. The integrator's fresh all-eight gate must use the then-current
baseline; this lane does not refresh or extrapolate accepted proof across drift.

Immutable ownership returns:

- collision: `recon/results/20261101T133934345514Z-sol-x87-681c574beeb7.json`
- motion: `recon/results/20261101T133934479377Z-sol-x87-a02c43f58c53.json`
- impl_common: `recon/results/20261101T133934619304Z-sol-x87-4bb673a0d7f6.json`
- serverde_impl: `recon/results/20261101T133934770612Z-sol-x87-993d88ad5c7a.json`

If the coordinator elects to retain this non-strict frontier as maintenance,
the concrete command is:

```powershell
python scripts/agent/promote.py --tu serverde_impl.cpp candidates/sol-x87/serverde-tilt-obj.cpp --allow-neutral
```

Without `--allow-neutral`, promotion must refuse because no row gains strictness.
All three clean all-eight builds and protections still belong to that command;
it has **not** been executed by this worker. `KB-DRAFT.json` is id-less and
bounded to the measured alias discriminator, not a new universal x87 theory.
