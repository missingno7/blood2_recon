<!-- Copy of candidates/c1201-collsolve/REPORT.md (private lane folder; relative links point there). -->
# Collision TU constraint solve

## Result

Status is partial. The source pair passes normal object verification. I
stopped the single `search.py` run at 19:47 local time, within the campaign
time box. It had spent about 76 minutes in the new-header dependency scan
after staging the patch, and had produced no candidate engine build or
immutable search receipt. `safe` is unassessed. The integrator owns the
all-eight promotion gate.

The shared sphere declaration and the named `ClassifyPoints` form pass both
engine object checks. Client `ClipBoxIntoTree2` at 0x13c00 / 2304 B goes
from two differing bytes to EXACT_MATCH. Client collision.obj goes from
28 to 29 strict functions, Server from 29 to 29, and the clippoly consumer
retains its strict Server copy. The source-level change also raises the
Client Stair residue from 9 to 13 bytes and lowers the Server Stair
residue from 36 to 35.

The candidate is [winner.patch.json](winner.patch.json). Its three files are
[collision.cpp](collision.shared-sphere-classify.cpp),
[clippoly.cpp](clippoly.shared-sphere.cpp) and
[collision_sphere_lt1.h](collision_sphere_lt1.h). The original LT1 header
name and declaration placement are inferred. Canonical collision.cpp is
pinned to `487c770ddc82529563e8158df6ca772a61815cd45dcaa08969b9882aa8f7ad8b`.

## Solver and coverage

[solve.py](solve.py) re-evaluates the repository's `counter.recipe` expressions
and checks their baseline signs against the trace. Each image supplies its
verified function inventory and accepted object/symbol/RVA/extent/status
facts. [constraints.json](constraints.json) has each function and event, its
operand recipes and baseline sign, all per-ID and declaration-band
admissible/forbidden intervals by function, and event witnesses for each
forbidden interval. Omitted function entries in an axis's forbid map admit
the entire sampled window. [profiles.json](profiles.json) locks the native
directions and exact recipe identities used for the targets.

| Image | Emitted rows | Different-cost comparisons | Equal-cost FE recipes | BE-only recipes | Constant or identical recipes | Unresolved snapshots |
|---|---:|---:|---:|---:|---:|---:|
| Client /O2 | 32 | 6,184 | 1,372 | 147 | 609 | 0 |
| Server /O1 | 37 | 6,192 | 1,466 | 64 | 567 | 0 |

[resolve_depth.py](resolve_depth.py) recovered the original four truncated
rows per image in strict DoesBoxIntersectBSP and CollideWithWorld. Both
unperturbed compiler-child COFFs reproduced apart from their timestamps.
Client's four deep rows are constant. Server's four contribute one
additional FE ID. The solver covers all 110 front-end IDs in these recipes.

The comparison result is +1 for `A < B`. The cost half decides comparisons
with different high halves. For equal-cost keys, write each low half as a
constant XOR the folded IDs in the recipe. When the two term sets match,
the highest differing constant bit gives one exact test on their folded
XOR. For other rows, let `m = msb(A xor B)`. Then `A < B` requires a
nonzero difference and `A & m == 0`. The script uses unsigned key order
including equality. `F(id) = (id ^ (id >> 16)) & 0xffff`.

The single-ID and band sweeps cover every integer in `[-64,64]`. A single-ID
axis changes one front-end ID and keeps all others and the back-end seed fixed.
A declaration band models equal deltas for the front-end IDs in the band.
An unbounded band also shifts the back end. The stronger strict-data guard
keeps every recorded baseline comparison of a strict function. Actual
source changes can alter topology, LR values or the significance of a
comparison. This explains why preserving every comparison can overconstrain
a source trial. The native profiles are from pinned complete compiler-child
controls, with the direct-fit and response windows independently measured
by ordinary unmodified compiles. Those controls are diagnostic.

The archived direct-shift holdouts confirm exact retention windows for
`ReallyClassifyPointsGeneric` in both images and Client Fit at all 65
top-of-file samples. SimpleBox's modeled admissible set is conservative
at 18 of those samples in each image. Both holdouts give exact agreement
at all five measured pre-sphere shifts. The modeled -7 PushPlane move
also predicts both Client position locks fail and the strict guard set
stays intact, as observed. The existing c2trace offline suite passes 35 tests.

## Single-ID and declaration constraints

For the listed low IDs in this window `F(i+d)=i+d`. The per-function maps
for these and all other IDs are in the solver output.

| FE symbol | Strict-guard shifts, both images | Target condition or excluding functions |
|---|---|---|
| `g_WholeSphere` 30510 | `[-64,64]` | Client Clip 5155 requires `F(30510+d)&8 == 0`, so `d mod 16 ∈ 2..9`. Both Client position guards remain satisfied. |
| `g_Pos` 30521 | `[-64,3]` | Client Fit and both SetupBox copies exclude 4..64 when Offset is fixed. Client Clip 5452/5809 additionally require `F(30521+d)&8 == 8`, so `d mod 16 ∈ {15,0..6}`. |
| `g_Offset` 30525 | `[-3,64]` | Client Fit and both SetupBox copies exclude -64..-4 with Pos fixed. Their key guard is `F(Pos) < F(Offset)`, for example Fit 6292 and SetupBox 993. |
| `g_pRequest` 30504 | `[-8,23] ∪ [56,64]` | Server MoveToFrontside admits that set. Both SetupBox copies admit `[-40,64]`. |
| `g_pCollideInfo` 30505 | `[-64,64]` | Server Stair velocity rank also depends on this ID. |
| `g_StartSphere` 30506, `g_Radius` 30539, pushaway planes/count 30540/30549 | `[-64,64]` | These IDs occur in recipes. No resolved strict decision forbids a shift in the tested window. `g_EndSphere` did not appear as a noncancelled leaf. |
| `g_MovePoints` 30550, Stair root/plane/index 30867/30868/30874 | `[-64,64]` each | The Stair corner XOR and sphere rank still constrain them. |
| `PushPlane` | No key leaf | Moving the definition changes declaration context over a band. The archived move gives -7 before sphere and position, and zero net change after the push-plane storage boundary. |
| Fit `pts` 30738, index 30742, `pPlane` 30747 | For a single shift, respectively `d mod 16 ∈ 14..15,0..5`, `10..15,0..1`, or `13..15,0..4` (last also requires `d ≥ -19`) | Strict Client Fit imposes the guards. The final Server comparison requires the opposite folded-XOR bit for the same three leaves. |
| Response `pObj1` 31004 | `[-20,-13] ∪ {0} ∪ [2,3] ∪ [12,19] ∪ [28,35]` | Strict Client response. Server 8234 admits `[-12,-1] ∪ [36,64]`, disjoint. |
| Response `pObj2` 31005 | `{0} ∪ [47,50] ∪ [63,64]` | Strict Client response. Server 8234 admits `[-64,-14] ∪ [1,34]`, disjoint. |
| Add `pPlane` 30777 and vector/index leaf 30782 | `[-64,64]` each | Server 6226 needs `F(pPlane)^0x122 < F(vector)` and 6227 needs `F(vector)&8 == 0`. No sampled single shift satisfies both. With the plane fixed, the lowest nonnegative vector shift allowed by both recipes is +226. |

For a common insertion before the spheres, the resolved strict-decision
intersection is `{0}`. At the measured top-of-file shifts 0..64 the
ordinary strict intersection is also `{0}`. Client Clip's three frozen
conditions under either uniform suffix move allow `d mod 16 ∈ 2..6`.
Ordinary positive top probes close the full function at 2..4 only.
`ReallyClassifyPointsGeneric` and `SimpleBoxBSPIntersect` forbid that
entire positive range in both images, among other peers. A compact move
confined to the sphere group admits the full `2..9 mod 16` window.
The archived PushPlane move gives `d=-7` to sphere and position. It
selects the native sphere order and fails both position locks. Moving
the compensation boundary ahead of the position group instead admits
`-8..-7, 2..9, 18..23, 56..57` in the sampled window.

## Cross-image conflicts

- **Fit.** Server event 5769 needs `T&8 == 0`, where
  `T=F(pts)^F(index)^F(pPlane)`. Strict Client event 6166 has identical
  recipes and requires `T&8 == 8`. Shared folded leaf changes cannot
  satisfy both frozen requirements.
- **Inter-object response.** Server 8234 needs
  `F(pObj1)^0x1d1 < F(pObj2)^0x1d1`. Strict Client 8326 records the
  reverse on the same recipe. The measured uniform-shift sets through
  64 are `{1,7,9,31,33}` for Server and `{0,8,32}` for Client.
- **Stair.** Let `S=F(g_WholeSphere)`, `P=F(pPlane)` and
  `C=F(g_pCollideInfo)`. The shared quick sphere recipes rank
  `X=S^P^0x61`, `Y=S^0x11d` and `Z=S^0x1e0`. Server needs
  `Y>X>Z`, while Client needs `Y>Z>X`. Both need `P^0x122 < S`
  and the corner test `(F(g_MovePoints)^F(pRoot)^F(index))&8 == 0`.
  Server also needs the velocity rank
  `(C^P^0x1d0) > (C^0x51) > (C^0xa4)`.

These are inconsistencies of the common frozen input profiles. Fit,
response and Stair need different leaf context or lowering between the
two images to close together. The Client sphere residue has an independent
compatible solution. For the two Point functions and the substantially
different Server Clip, all traced comparisons are inventoried and no
native key-order profile has been established.

## Source evidence and trials

Shogo Linux ELF symbols place the Start, End and Whole sphere objects
at 0xdce20, 0xdce30 and 0xdce40 and `g_Pos` next at 0xdce50. This
corroborates the storage group; it does not identify the original header.
The Mac call lists locate Clip at 0x5854c and its polygon clipping callee
at 0x56a1c. The Shogo 2.2 debug search has no named Clip mapping.
Candidate 0x8c6c has consistent classifier and vector workspace setup.
No exact original header placement follows from those bodies. The
AVP2 collision interface groups the sphere type with sphere externs,
and both AVP2 and Jupiter use a named ClassifyPoints struct. The genuine
LT1 whole-sphere declaration is already required by clippoly.cpp's
read of the object in the same source package.

[experiments.md](experiments.md) contains the hypotheses, predictions and
falsifiers recorded before each compile. All source edits were applied
byte-wise, and the repository's line-ending checker accepted all three
candidate files. Candidate provenance and header spelling are marked OURS.

| Candidate file | SHA-256 |
|---|---|
| collision.shared-sphere-classify.cpp | `93577944b3b9c23e77802a1828490f12ebdbbce09b118e29a01b7ff1d5dbd67d` |
| clippoly.shared-sphere.cpp | `54b477c8198f03fddd9992d131d78b850e03f64cef28418150be99f45dfa01a1` |
| collision_sphere_lt1.h | `9856ea9c05568c4b7eb38568f7cbb5545283b8d2b1b96b79907f80ddce0d9591` |

| Trial | Client | Server |
|---|---|---|
| Archived PushPlane beside its storage | Clip 2→4, first remaining +0x487. Stair 9→13. Strict 28→28. | Stair 36→35. Strict 29→29. |
| Shared sphere declaration alone | Clip 2→0, SimpleBox 0→4 at +0x35 and inter-object response 0→2 at +0xfe. Strict 28→27. | Inter-object response 2→0, SimpleBox 0→4 at +0x34. Strict 29→29. |
| Shared sphere declaration and named ClassifyPoints | Clip 2→0, all 28 parents retained, strict 28→29. | All 29 parents retained. |

The header alone changes the sphere ID **30510→30498**, request
**30504→30506**, position **30521→30522**, SimpleBox parameter
**30902→30903**, response parameter **31004→31005** and back-end seed
**31050→31051**, in both images. Position bit 3 remains set. The late
delta explains why the first attempt could close both near misses and
still lose previously strict functions. The second trial uses the named
classifier type to cancel that delta, with the fields and global storage
definitions preserved. Both candidate captures measure `g_WholeSphere=30498`,
`g_Pos=30522`, SimpleBox root `30902`, response parameters `31004/31005`,
and back-end seed `31050`. Both Client position locks still return -1
with their baseline operand orientations. The recaptured sphere comparison
has its operands exchanged by the earlier sort and returns -1 in that
orientation, consistent with the baseline recipe predicting +1.

## Object verification details

These are ordinary verifier unmasked-byte counts and `scratch.compare`
first-difference offsets. The larger scratch distances for the two Point
rows and Server Clip are respectively 198, 97 and 613, unchanged in the pair.

| Image / function | Native RVA / emitted B | Baseline → source pair | First difference |
|---|---|---:|---|
| Client ClipBoxIntoTree2 | 0x13c00 / 2304 | 2→0, EXACT_MATCH, raw equal | +0x1f7 → none |
| Client StairStepCollide2 | 0x14780 / 880 | 9→13 | +0x83 → +0x90 |
| Client DoPointCollision | 0x130c0 / 512 | 191→191 | +0x4d |
| Server DoInterObjectCollisionResponse | 0x3c19 / 463 | 2→2 | +0xae |
| Server FitIntoPushawayPlanes | 0x3503 / 440 | 5→5 | +0xf6 |
| Server AddAndMoveBack | 0x36bb / 245 | 10→10 | +0x3f |
| Server StairStepCollide2 | 0x37b0 / 716 | 36→35 | +0x70 → +0x78 |
| Server ClipBoxIntoTree2 | 0x2ee8 / 1159 | 611→611 | +0x132 |
| Server DoPointCollision | 0x279a / 433 | 93→93 | +0x49 |
| Client ClipPolyIntoBox | 0x11990 / 784 | 595→595 | +0x4e |
| Server ClipPolyIntoBox | 0x1a43 / 571 | EXACT_MATCH → EXACT_MATCH | — |

Both clippoly objects have identical function bytes to their fresh
baselines, including the Client strict vector-constructor helper. No
collision NOT_LINKED or IGNORED status changed. The Client collision
binding count is 54→58 and the Server count is 59→59. All measured
object conflict maps are empty. These measurements do not establish
whole-image vtable, linker, or relocation stability outside the verified
function bindings. Retail d3d.ren, soft.ren, both SDK renderers, softsnd.dll
and ima.dll were outside the build scope. The accepted state remains the
baseline.

Full details are in [Client verification](measurements/source-pair/Client.exe/verification.json)
and [Server verification](measurements/source-pair/Server.dll/verification.json).
The one search attempt's scratch output and preflight are in [search.txt](search.txt).
The returned region handoff is recorded in
[20261201T184908016570Z-c1201-collsolve-9b93f85651bf.json](../../recon/results/20261201T184908016570Z-c1201-collsolve-9b93f85651bf.json).

## Reproduction

```powershell
$lane = 'candidates/c1201-collsolve'
$base = 'candidates/sol61-coll/measurements/baseline'
$header = "recon/engine/DE/Shared/collision_sphere_lt1.h=$lane/collision_sphere_lt1.h"
python -B scripts/c2trace/c2trace.py predict eqcost-client-collision ClipBoxIntoTree2 --module Client.exe --choice 5155 --target b-first --domain front_end --max-shift 32
python -B "$lane/resolve_depth.py" eqcost-client-collision eqcost-server-collision --out "$lane/recheck"
python -B "$lane/solve.py" "$lane/recheck/eqcost-client-collision" "$lane/recheck/eqcost-server-collision" --inventory "$base/Client.exe/verification.json" --inventory "$base/Server.dll/verification.json" --profiles "$lane/profiles.json" --out "$lane/recheck/constraints.json"
python -B scripts/compiler_kb.py try ClipBoxIntoTree2 --src "$lane/collision.shared-sphere-classify.cpp" --overlay $header --peers
python -B scripts/compiler_kb.py try ClipPolyIntoBox --src "$lane/clippoly.shared-sphere.cpp" --overlay $header --peers
python -B scripts/agent/search.py --tu collision.cpp,clippoly.cpp --patch "$lane/winner.patch.json" --meta "$lane/round-winner.json"
```

Inherited evidence is pinned in the
[transfer report](../../docs/experiments/2026-12-01-campaign/lanes/c1201-xfer.md),
[previous collision report](../../docs/experiments/2026-12-01-nearmiss/lanes/sol61-coll.md),
[uniform-shift receipt](../../recon/results/20261018T114322397927Z-worker-2dd2d9da3c69.json),
and [coupled-controls receipt](../../recon/results/20261018T124126588617Z-worker-9102108b3b37.json).
