# codex-incsplit — ALLOC-17 block-membership probe

## Scope and pre-compile predictions

Inventory source: `analysis/engine_recon_status.json`. Scope is engine rows in
`UNPROVEN` or `CONTENT_EQUIVALENT_AMBIGUOUS` with `N of M unmasked bytes differ`
and `N <= 120`: 69 rows (Server.dll /O1: 19; Client.exe /O2: 50). I mapped each
object stem to its ordinary source TU and scanned loop conditions and adjacent
advances/compares in those TUs. Detailed row inventory and strict controls will
be recorded below.

### Inventory

The scanner covered all 69 eligible status rows (19 Server.dll /O1, 50
Client.exe /O2). It mapped all 69 object stems to a unique source TU; it found
function bodies for 65 rows and no body definition for four rows. Among the 65
bodies, 18 rows contain a relevant loop form: three with a side effect directly
inside `while`/`if`, and 17 with a separate `for` update (two rows occur in both
groups). The other 47 mapped bodies had no such form.

| Image | Function | Status bytes | Source form |
|---|---|---:|---|
| Server.dll | `w_LightLightTable` | 14 | four `for` updates (`i++`, `x++`, `y++`, `z++`) |
| Server.dll | `DoPointCollision` | 93 | `for(i++ )` |
| Server.dll | `FitIntoPushawayPlanes` | 5 | outer `for(i++)`, two inner `for(j++)` |
| Server.dll | `AddAndMoveBack` | 10 | `for(i++)` |
| Server.dll | `StairStepCollide2` | 36 | `for(i++)` |
| Server.dll | `ic_GetFileList` | 4 | `for(i++)` |
| Server.dll | `OnClientUpdatePacket` | 88 | `for(nCommands--)`, then `for(nCommands++)` |
| Client.exe | `CSoundMgr::Update` | 4 | five `for` updates |
| Client.exe | `ClipBoxIntoTree2` | 2 | `for(count++)` |
| Client.exe | `StairStepCollide2` | 9 | `for(i++)` |
| Client.exe | `PopSmallest` | 1 | `for(i++)` |
| Client.exe | `cis_InternalBitmapToSurface` | 117 | `for(y++)` |
| Client.exe | `cis_OpaqueDraw` | 120 | `for(y++)`, then two row-pointer advances |
| Client.exe | `cis_RestoreSurface` | 50 | two `while(x--)` tests; two outer `for(y++)` updates |
| Client.exe | `CheckIntersectOnMovement` | 6 | `while(... && nIterations++ < 10)`; inner `for(i++)` |
| Client.exe | `OnClientUpdatePacket` | 111 | `for(nCommands--)`, then `for(nCommands++)` |
| Client.exe | `obj_AddPolyGridToLeaves` | 49 | `for(i++)` over eight points |
| Client.exe | `ReadMessageFL` | 4 | `while(len--)` |

Four status rows had no matching definition body in the mapped TU scan:
Server `MatVMul` and `Cross`, plus the `OursDPlayService` destructor in each
image. The scan did not claim their header/template or compiler-generated
bodies.

Among the 17 separate `for` updates, the native/scratch assembly screen found
only two rows with allocator/order symptoms worth checking against this lever:
`cis_OpaqueDraw` and `obj_AddPolyGridToLeaves`. The latter's native and
reconstructed loop already both use a pointer step followed by `dec esi`/`jne`;
its residue is outside that loop. The other observed Server loop symptoms are
stack/size, load-order, call, or x87 differences rather than an
increment-boundary register-role mismatch.

Before any candidate compile, the registered hypothesis is
`MoveObject.cpp` / `CheckIntersectOnMovement` (Client.exe, 6 differing bytes):
the existing do/while condition folds `nIterations++ < 10` into the loop-back
test. Move the increment to the tail of the do-body and compare the updated
counter with `nIterations < 10`. Prediction: the counter update will move from
the condition block into the common body-tail block; the `nIterations` range
will gain a body-tail use while the loop-state ranges (`bPushAway`, `bCollide`,
`bStopped`) lose a same-block counter reference. The register role under test
is the loop-trip counter versus those live loop-state values; if c2's per-block
costs show no changed competing-range gap, or the native trace does not place
the counter update at the body tail, the prediction is falsified. This
source-form rewrite is semantics-preserving because the counter is local and
unused after exit; the loop still performs at most ten body iterations.

For the shared Server.dll /O1 compile of the same candidate, the pre-compile
prediction is that the oracle also keeps `nIterations++` in the do/while test.
If the target is strict in Server, moving the update into the body should break
that exact loop schedule; if it is already non-strict, the candidate should
still fail to reduce its residual.

The initial baseline capture of adjacent `DoSolidWMCollision` was diagnostic
only, with no source change: its current target retains 39 differing bytes and
has only reorder/load-order symptoms. The folded counter is in
`CheckIntersectOnMovement`, so the candidate test will target that function.

## Results

### MoveObject: falsified

Baseline `costs.py` capture: `cost-base-checkintersect.json`. The selected
function has 6 differing bytes before the edit; baseline c2 tracing reproduced
the whole object, with 1,223 range checks and 918 operand checks passing. The
captured allocator passes contain many unnamed scalar ranges; the loop counter
is not exposed as a named live range in this pass, so the predicted counter vs
guard-range priority gap could not be supported by this trace before the test.

The native diff itself settled the placement: it loads the old counter, copies
it to `ecx`, increments `eax`, compares the old value with 10, then stores the
incremented value in the condition block. The source split moved `inc ecx` to a
body-tail block and changed its stack slot. `try --peers` therefore grows the
target from 6 to 52 differing bytes, with 31 strict peers retained and no gains
or losses. This falsifies the registered prediction: the oracle keeps the
folded condition form here. No search was justified.

### ReadMessageFL: registered before candidate compile

`lmessage.cpp` / `ReadMessageFL` (Client.exe, status inventory: 4 differing
bytes) contains `while(len--)`. Candidate hypothesis: replace it with
`while(len) { --len; ... }`. Prediction: move the decrement from the loop-test
block into the loop body, changing the counter's loop-carried register role
relative to the packet/source values; if native has the decrement in the test,
or the peer check worsens, the block-membership prediction is falsified. The
counter's final value is unused, so both forms preserve the copied bytes and
calls. The candidate `try --peers` produced 105 differing bytes (from the
status baseline of 4); the seven LMessage read functions retained all 32
strict peers, with no gains or losses. Native disassembly keeps `add eax,
0xffff`, `test cx,cx`, then `inc eax` in the loop-test path. The moved decrement
was therefore counter to the oracle's placement and this prediction is
falsified. The function diff also contains unrelated call/register ordering.
Baseline/candidate costs are `cost-base-readmessage.json` and
`cost-candidate-readmessage.json`: `_pPacket` LR6 stays at 94, while `_len`
LR10 moves 56 to 46. The `_pPacket` minus `_len` gap widens from +38 to +48;
the widened gap did not move the code toward the native loop-test schedule. No
search was justified.

### cis_RestoreSurface: registered before candidate compile

`clientde_impl_sys.cpp` / `cis_RestoreSurface` (Client.exe, status inventory:
50 differing bytes) has two `while(x--)` loops with `pPixel++` advances. The
cached native/ours symptom screen shows no branch, instruction-order, or
register-role difference (only immediate changes), so this is a negative
control rather than a positive allocator prediction. The planned source test
moves each counter decrement from its loop-test block into the pixel body while
leaving `pPixel` after each pixel operation. The roles under review are the `x`
counter and `pPixel` cursor. Prediction: this will not close the immediate
residue; if it changes the loop schedule, it will increase the diff. The
candidate `try --peers` grew the row from 50 to 241 differing bytes, with all
35 strict peers retained and no gains/losses. Native keeps `dec eax` and
`test edx,edx` in the loop-test block. Baseline/candidate costs are
`cost-base-restore-surface.json` and `cost-candidate-restore-surface.json`:
`_pPixel` LR14 vs `_x` LR16 moves from 608 vs 120 (gap +488) to 600 vs 120
(gap +480). The priority gap shifted only slightly while the target grew; the
rewrite did not move code toward the native loop-test schedule. The registered
negative-control prediction was confirmed. No search was justified.

### cis_OpaqueDraw: registered before candidate compile

Candidate snapshot `clientde_opaque.cpp` for mapped source
`clientde_impl_sys.cpp` / `cis_OpaqueDraw` (Client.exe, 120 differing bytes)
has a `for(y=0; y<height; ++y)` row loop followed by source and destination
pointer advances. The cached native listing puts the row counter decrement and
back-edge after those pointer advances; the reconstructed listing also has a
counter decrement/back-edge there but assigns the counter to a different
register. Prediction: moving `++y` from the `for` update into the body tail
after both pointer advances will change the per-block crowding of `_y` versus
`pSrcLine`/`pDestLine`, and should move the counter from the current `ebx` role
toward the native `ecx` role while the two cursor roles follow native `edx` and
`ebx`. If costs show no needed priority-gap change or those roles stay put, the
prediction is falsified. The rewrite preserves the same row count and order.

`try --peers` kept the row at 120 differing bytes, with all 35 strict peers
retained and no gains/losses. Baseline/candidate costs are
`cost-base-opaque.json` and `cost-candidate-opaque.json`: `_pSrcLine` and
`_pDestLine` each stay at priority 127 against `_height` at 112 (gap +15).
The edited source produced identical costs and register roles. The syntax
change did not move the needed gap or close the target; the prediction is
falsified. No search was justified.

### Server.dll /O1 finding

The eligible Server set has no directly folded `while`/`if` side-effect row;
its loop-bearing candidates are separate `for` updates. The symptom screen
found no allocator boundary evidence in the sampled rows: `w_LightLightTable`
is load/order only; `DoPointCollision` and `FitIntoPushawayPlanes` are
size/stack-slot differences; `OnClientUpdatePacket` is stack-slot only;
`ic_GetFileList` has call/stack/order differences; and
`si_RecurseAndFindObjectsInCone` is x87 operand order. I also tested the shared
`MoveObject.cpp` rewrite against Server.dll /O1 after registering the
prediction above: the target was strict before (0 differing bytes) and grew to
37 differing bytes, while strict peers fell from 32 to 31 because the target
was lost, matching the pre-compile prediction for a strict Server target. The
old/candidate diff shows the counter instructions at different
addresses and the candidate sequence `mov eax, [ebp-0x2c]`,
`inc [ebp-0x2c]`, `cmp eax, 10`; this failed to preserve the exact target.
Server therefore supplies a negative result for this lever, not evidence of a
useful additional Server candidate. No remaining Server `for` update had a
justified block-boundary/register-role prediction.

### Strict-corpus control

Static source/status scan found 43 strict image-function rows with a `while` or
`if` condition containing `++`, `--`, or assignment: 21 Server.dll and 22
Client.exe rows, representing 31 distinct decorated symbols across the two
images. Examples include `DStream::ReadString` (`while(len--)`, Server),
`pv_VisitNode` (`while(nObjects--)`, Client), and condition-side-effect
functions in the Client console. This confirms folded forms remain common in
strict code.

### Disposition

No candidate gained strict bytes with all peers retained, so no `search.py`
round or search receipt was warranted. There is no winner TU. The four edited
candidate snapshots are diagnostic negatives only; do not promote them.
