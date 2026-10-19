# Recovery lane hc-r2: collision, movement and PVS

OURS: this report, names of experiments and compiler-mechanism interpretations. Source revision `3518dacd96a343d67daf448db9c3296cea7fd1f1`; uncommitted recovery only. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count.

## Result and limits

Partial recovery: **8 of 12 lost canonical rows in the five owned objects recovered; 4 remain**. All three starting lane gains remain strict. The shared header adds a new strict Client si_GetAttachedModelNodeTransform match and recovers Server si_AnyPointsOnFrontside and si_AnyPointsOnBackside. No starting strict row, RVA/extent, verified vtable, NOT_LINKED/IGNORED status or conflict fact is lost.

Across all eight images: 10 canonical rows recovered, 34 gains / 63 losses versus canonical, and 0 protected strict failures versus the starting state. Of the remaining losses, 59 are outside the five owned objects. The combined state remains **not promotable**: 63 canonical strict failures and the inherited 14 verified-vtable failures remain. Promotion was prohibited and was not run. The lane does not claim the requested zero-canonical-loss deliverable is complete.

## All eight images

| image | canonical rows / RVAs / bytes | start rows / RVAs / bytes | final rows / RVAs / bytes | final vs start +gain/-loss | final vs canonical +gain/-loss |
|---|---:|---:|---:|---:|---:|
| Server.dll | 1650 / 1485 / 176554 | 1632 / 1467 / 171735 | 1639 / 1474 / 173706 | +7/-0 | +10/-21 |
| Client.exe | 2239 / 2089 / 333034 | 2215 / 2069 / 317898 | 2219 / 2073 / 322282 | +4/-0 | +22/-42 |
| d3d.ren | 350 / 281 / 169712 | 352 / 282 / 179168 | 352 / 282 / 179168 | +0/-0 | +2/-0 |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 | +0/-0 | +0/-0 |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 | +0/-0 | +0/-0 |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 | +0/-0 | +0/-0 |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 | +0/-0 | +0/-0 |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 | +0/-0 | +0/-0 |

Other six complete statuses equal start under the existing generated-symbol normalization: **True**. Raw hdrimpact retains generated-name churn; it confers no gain or waived loss. Engine images have zero binding conflicts. Existing software-renderer conflicts remain unchanged. Relocation, literal/data/IAT, linker, size and vtable checks were the normal unmodified verifier checks.

Evidence: `candidates/hc-r2/{start,increment01,header-proposal01,increment02,header-proposal02,final}/all-status.json`; final raw hdrimpact and protection reports against canonical and start are in `candidates/hc-r2/final/`.

## Owned objects

| image / object | canonical strict rows | start strict rows | final strict rows | remaining canonical rows |
|---|---:|---:|---:|---:|
| Client.exe / MoveObject.obj | 30 | 26 | 29 | 1 |
| Client.exe / collision.obj | 28 | 27 | 27 | 1 |
| Client.exe / intersect_line.obj | 1 | 1 | 1 | 0 |
| Client.exe / motion.obj | 0 | 0 | 0 | 0 |
| Client.exe / visit_pvs.obj | 6 | 6 | 6 | 0 |
| Server.dll / MoveObject.obj | 32 | 29 | 32 | 0 |
| Server.dll / collision.obj | 29 | 29 | 29 | 1 |
| Server.dll / intersect_line.obj | 2 | 0 | 1 | 1 |
| Server.dll / motion.obj | 0 | 1 | 1 | 0 |
| Server.dll / visit_pvs.obj | 7 | 7 | 8 | 0 |

## Per changed row

Distances are unmasked differing bytes / first difference / emitted size, using the canonical native RVA even when a lost row has no current manifest anchor. Zero distance alone is diagnostic; strict status comes from the full build. Every owned row, including unchanged and non-strict rows and reference checks, is retained in `candidates/hc-r2/per-row.json`.

| image / object / function | canonical status | start status and distance | final status and distance |
|---|---|---|---|
| Client.exe / MoveObject.obj / `?DoSolidBBoxCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2@Z` | EXACT_MATCH | UNPROVEN; 15 / 0x37d / 1232 | EXACT_MATCH; 0 / None / 1232 |
| Client.exe / MoveObject.obj / `?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z` | EXACT_MATCH | UNPROVEN; 4 / 0xf5 / 368 | EXACT_MATCH; 0 / None / 368 |
| Client.exe / MoveObject.obj / `?MaybeCollideWorldModel@@YAXPAUMoveState@@PAVDObject@@@Z` | EXACT_MATCH | UNPROVEN; 1284 / 0x1b / 1680 | UNPROVEN; 216 / 0xa6 / 1696 |
| Client.exe / MoveObject.obj / `?Norm@?$_CVector@M@@QAEXM@Z` | EXACT_MATCH | UNPROVEN; 38 / 0x3f / 112 | EXACT_MATCH; 0 / None / 112 |
| Client.exe / MoveObject.obj / `?RotateWorldModel@@YAXPAUMoveState@@PAUDRotation_t@@@Z` | UNPROVEN | UNPROVEN; 18 / 0x758 / 2288 | UNPROVEN; 584 / 0x1ac / 2304 |
| Client.exe / collision.obj / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | EXACT_MATCH | UNPROVEN; 72 / 0x20 / 640 | UNPROVEN; 72 / 0x20 / 640 |
| Client.exe / intersect_line.obj / `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN | UNPROVEN; 296 / 0x68 / 800 | UNPROVEN; 297 / 0x68 / 800 |
| Client.exe / intersect_line.obj / `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | UNPROVEN | UNPROVEN; 253 / 0x35 / 800 | UNPROVEN; 248 / 0x35 / 800 |
| Server.dll / MoveObject.obj / `?DoSolidBBoxCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2@Z` | EXACT_MATCH | UNPROVEN; 176 / 0x211 / 923 | EXACT_MATCH; 0 / None / 926 |
| Server.dll / MoveObject.obj / `?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z` | EXACT_MATCH | UNPROVEN; 4 / 0xe6 / 314 | EXACT_MATCH; 0 / None / 314 |
| Server.dll / MoveObject.obj / `?Norm@?$_CVector@M@@QAEXM@Z` | EXACT_MATCH | UNPROVEN; 2 / 0x18 / 51 | EXACT_MATCH; 0 / None / 51 |
| Server.dll / collision.obj / `?FitIntoPushawayPlanes@@YAXXZ` | UNPROVEN | EXACT_MATCH; 0 / None / 440 | EXACT_MATCH; 0 / None / 440 |
| Server.dll / collision.obj / `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z` | EXACT_MATCH | UNPROVEN; 4 / 0x34 / 148 | UNPROVEN; 4 / 0x34 / 148 |
| Server.dll / intersect_line.obj / `?InsideConvex@@YAHPAUWorldPoly_t@@PAV?$_CVector@M@@@Z` | EXACT_MATCH | UNPROVEN; 13 / 0xd2 / 270 | UNPROVEN; 13 / 0xd2 / 270 |
| Server.dll / intersect_line.obj / `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN | UNPROVEN; 28 / 0xbf / 577 | UNPROVEN; 42 / 0xa1 / 577 |
| Server.dll / intersect_line.obj / `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | EXACT_MATCH | UNPROVEN; 14 / 0x3c / 403 | EXACT_MATCH; 0 / None / 403 |
| Server.dll / motion.obj / `?Cross@?$_CVector@M@@QBE?AV1@V1@@Z` | UNPROVEN | EXACT_MATCH; 0 / None / 58 | EXACT_MATCH; 0 / None / 58 |
| Server.dll / visit_pvs.obj / `?pv_ClipBack@@YAPAPAVDObject@@PAUDPlane_t@@PAPAV1@HPAHH@Z` | UNPROVEN | EXACT_MATCH; 0 / None / 130 | EXACT_MATCH; 0 / None / 130 |
| Server.dll / visit_pvs.obj / `?pv_ClipFront@@YAPAPAVDObject@@PAUDPlane_t@@PAPAV1@HPAH@Z` | EXACT_MATCH | UNPROVEN; 4 / 0x47 / 131 | EXACT_MATCH; 0 / None / 131 |

Observed non-strict tradeoffs: Client RotateWorldModel remains UNPROVEN and regresses from 18 differing bytes / 2288 emitted bytes to 584 / 2304. Client IntersectLine changes 296 to 297 differing bytes; Server IntersectLine changes 28 to 42. Client IntersectLineNode improves 253 to 248 while remaining UNPROVEN. These exploratory distances are not strict losses or gains, and are not waived or counted as proof. The full changed-row table and JSON retain their first differences and sizes.

## Retained source and header proposal

- TU-local `rec.patch`: remove the unsupported local Norm specialization and unused physics-interface context include; define the genuine box collision helper before the world-model helper under the existing forward declarations; use the NOLF2/Katana public line-walker definition order; defer only the front PVS inline-helper body, leaving the back helper in place. Function bodies are unchanged apart from removing the redundant specialization. Definition placements are hypotheses tested against both native images, not claims that original source spelling has been recovered.
- Shared `header.patch`: restore the seven ancestor movement API declarations with measured LT1 signatures, and define MoveState::Setup in-class as in the ancestor. SetupBP remains out-of-class. All consumers were measured in all eight images twice (API proposal, then in-class Setup proposal), with no new protected losses. The coordinator must reconcile this shared file with other lanes.
- `collision.cpp` and `motion.cpp` are unchanged. Motion retains its Server Cross gain. PVS retains ClipBack while recovering ClipFront. No count probes, filler, dummy locals, new pragmas/asm/volatile/declspec, forced object, manifest edits, provenance edits or accepted-state edits enter the deliverable.

Retained combination: `move-generic-norm` + `move-no-physics` + `move-header-exports` + `move-box-before-wm` + `move-setup-only` + `intersect-node-before-line` + `visit-front-last`. Certification is the combined final full build; individual partial patches are not independently certified. Header API and in-class Setup proposals are separately measured in `header-proposal01` and `header-proposal02`.

## Remaining exact native relations

F(id) = (id XOR (id >> 16)) & 0xffff. Costs retain their high bits; the comparison sorter is unsigned descending. Each fresh capture reproduces the final build and its unperturbed key replay. All recipes below are capture-local. Diagnostic compiler-child intervention is separate from reconstructed builds. Sampled admissible shifts -512..512 per domain, proof paths, missing rules and full distances are in `candidates/hc-r2/remaining-trace.json`.

### Server.dll / collision.obj / `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z`

Capture `r2-final-collision-Server`; before {'present': True, 'size': 148, 'differing_bytes': 4, 'first_diff': '0x34'}; joint intervention {'present': True, 'size': 148, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 2059: `0x2020000 | (0x1e4 XOR F(31530:front_end:_pSphere)) < 0x2020000 | (0x1ec XOR F(31530:front_end:_pSphere))`.

### Server.dll / intersect_line.obj / `?InsideConvex@@YAHPAUWorldPoly_t@@PAV?$_CVector@M@@@Z`

Capture `r2-final-intersect_line-Server`; before {'present': True, 'size': 270, 'differing_bytes': 13, 'first_diff': '0xd2'}; joint intervention {'present': True, 'size': 270, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 940: `0x1020000 | (0x99 XOR F(30952:front_end:_edgePlane)) < 0x1020000 | (0xfe XOR F(30952:front_end:_edgePlane))`.
- event 939: `0x1020000 | (0x99 XOR F(30952:front_end:_edgePlane)) < 0x1020000 | (0xf2 XOR F(30952:front_end:_edgePlane))`.

### Client.exe / MoveObject.obj / `?MaybeCollideWorldModel@@YAXPAUMoveState@@PAVDObject@@@Z`

Capture `r2-final-MoveObject-Client`; before {'present': True, 'size': 1696, 'differing_bytes': 216, 'first_diff': '0xa6'}; joint intervention {'present': True, 'size': 1696, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 16651: `0x1020000 | (0x32 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x3a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16652: `0x1020000 | (0x36 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x3a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16697: `0x1020000 | (0xa XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x61 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16700: `0x1020000 | (0x6 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0xa XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16743: `0x1020000 | (0x12 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x1a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16744: `0x1020000 | (0x16 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x1a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16791: `0x1020000 | (0x22 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x2a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.
- event 16792: `0x1020000 | (0x26 XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>)) < 0x1020000 | (0x2a XOR F(36357:front_end:_pos2) XOR F(37851:back_end:<anonymous>))`.

### Client.exe / collision.obj / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z`

Capture `r2-final-collision-Client`; before {'present': True, 'size': 640, 'differing_bytes': 72, 'first_diff': '0x20'}; joint intervention {'present': True, 'size': 640, 'differing_bytes': 0, 'first_diff': None}; complete native residue removed: **True**.

- event 8271: `0x1020000 | (0x1ef XOR F(31650:front_end:_oppositeStopPlane)) < 0x1020000 | (0x1eb XOR F(31650:front_end:_oppositeStopPlane))`.

The old four-rule matrix transfer was falsified in the final topology (216 to 221 differing bytes). A fresh canonical ordinary-source control was materialized from Git revision da58e338 inside this lane, without accessing another worktree source or using original binary code. Its MaybeCollideWorldModel body has zero native unmasked differences at the canonical size. Twelve uniquely paired changed comparator orders jointly restored the final body; repeated single-rule ablation retained the eight relations above. Each of those eight is necessary within that retained intervention set. This is not a claim of a globally minimal source reconstruction.

### Protected retention conjunctions

Each control starts native and becomes non-native when only its listed recipe order is reversed. Proofs and sampled joint windows are in `candidates/hc-r2/retention-trace.json`.

- Server.dll / `?FitIntoPushawayPlanes@@YAXXZ`, event 5744: retain `0x2030000 | (0x8 XOR F(31365:front_end:_pts) XOR F(31369:front_end:<anonymous>) XOR F(31374:front_end:_pPlane)) > 0x2030000 | (0x4 XOR F(31365:front_end:_pts) XOR F(31369:front_end:<anonymous>) XOR F(31374:front_end:_pPlane))`; reversal gives 5 differing bytes at unchanged extent.
- Server.dll / `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z`, event 39: retain `0x1010000 | (0xc XOR F(30966:front_end:_pRoot)) > 0x1010000 | (0x67 XOR F(30967:front_end:_pRequest))`; reversal gives 10 differing bytes at unchanged extent.
- Client.exe / `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z`, event 2100: retain `0x2020000 | (0x1ec XOR F(31539:front_end:_pSphere)) > 0x2020000 | (0x1e4 XOR F(31539:front_end:_pSphere))`; reversal gives 4 differing bytes at unchanged extent.

- Collision: **no uniform FE/both shift in -512..512** satisfies the two lost rows while retaining the native Client sphere order and the Server FitIntoPushawayPlanes gain. The Server and Client sphere X/Z requirements differ. A genuine relative declaration or inline/source-history change is required; another total-count sweep cannot establish it.
- Line walkers: the listed InsideConvex loss and retained IntersectLineNode relation jointly permit uniform shifts **73..87, 201..215, 329..343, 457..471** in 0..512 (negative windows are retained in JSON). This is conditional algebra, not a declaration proposal, and every other strict peer remains protected by full builds.
- Matrix: with current IDs and fixed topology/internal LR constants, the changed canonical orders plus the retained recognized native Z,X,Y first-row profile require **`(F(36357:FE:_pos2) XOR F(37851:BE:<anonymous>)) & 0x4c == 4`**. The first-row profile also protects its currently correct X/Y relation. All eight changed recipe comparisons and other strict peers must be retained.

The remaining boundary is genuine declaration/inline history satisfying all protected peers in both images. A numeric shift is only a diagnostic relation and is not a source proposal. No additional source family is retained without ancestry or a new discriminator.

## Tested hypotheses and falsifiers

| trial | hypothesis / prediction / falsifier | Server / Client result (vs start; incremental losses noted) |
|---|---|---|
| collision-control | Unchanged source is the standalone verification control; prediction: All starting strict rows retained; falsifier: Any starting strict loss | +0/-0; canonical remaining 1 / +0/-0; canonical remaining 1 |
| collision-exports | Recover collision.h exported API from the ancestor with native LT1 signatures; prediction: Public prototype context restores sphere and object response orders in both images; falsifier: Any protected strict loss or no lost canonical row recovered | +1/-1; canonical remaining 0 / +0/-3; canonical remaining 4 |
| collision-impl | Restore impl_common.h in collision.cpp from the ancestor include list; prediction: Genuine declarations change the two image sort relations while preserving peers; falsifier: A protected strict row is lost or no target relation improves | +0/-3; canonical remaining 3 / +0/-3; canonical remaining 4 |
| collision-simple-after-user | Define the private BSP helper after its public DoesBoxIntersectBSP caller under a normal forward declaration; prediction: The Server sphere and Client response rows recover while Fit and other peers stay strict; falsifier: Any protected strict loss or both lost targets remain non-strict | +1/-0; canonical remaining 0 / +0/-1; canonical remaining 2 |
| collision-simple-stack-statements | Use staged stack push and prefix-pop statement forms consistent with the debug body; prediction: Source lowering changes the deciding recipe without a Client sphere regression; falsifier: No target recovery or any protected strict loss | +0/-0; canonical remaining 1 / +0/-0; canonical remaining 1 |
| collision-simple-while | Use the unconditional while loop visible in the Shogo debug BSP helper; prediction: Original statement lowering restores Server sphere order without losing Client; falsifier: No target recovery or any protected strict loss | +0/-0; canonical remaining 1 / +0/-0; canonical remaining 1 |
| collision-stdlith | Restore the StdLith umbrella included transitively by the genuine bdefs ancestry; prediction: The genuine shared include closure restores both per-image collision relations; falsifier: Compile failure, a protected strict loss, or a lost canonical row remains | +1/-0; canonical remaining 0 / +1/-4; canonical remaining 5; checkpoint loss ?DoObjectCollisionResponse@@YAXPAVCollisionInfo@@PAUCollideInfo@@PAVDObject@@2PAUNode_t@@@Z, ?FitIntoPushawayPlanes@@YAXXZ, ?ReallyClassifyPointsGeneric@@YAHPAUClassifyPoints@@@Z, ?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z |
| intersect-helper-last | Inline definition placement can explain relative FE and BE context without changing line-walker arithmetic; prediction: Server lost rows recover and Client peers stay strict; falsifier: A protected row is lost or either Server target remains | +0/-0; canonical remaining 2 / +0/-0; canonical remaining 0 |
| intersect-local-scope | InsideConvex uses the descendant declaration order and a loop-local vector; prediction: Local and inline history restores Server x87 order while preserving Client; falsifier: Target stays non-strict or a protected peer regresses | +0/-0; canonical remaining 2 / +0/-0; canonical remaining 0 |
| intersect-node-before-line | Use the public walker definition order of the NOLF2 and Katana descendants; prediction: Server IntersectLineNode recovers without changing bodies or losing Client peers; falsifier: The target remains non-strict or any protected peer regresses | +1/-0; canonical remaining 1 / +0/-0; canonical remaining 0 |
| intersect-prototypes | Recover the exported prototypes of the descendant intersect_line.h; prediction: Prototype context changes the lost Server sort relations without changing bodies; falsifier: Server target residues persist or a protected peer regresses | +0/-0; canonical remaining 2 / +0/-0; canonical remaining 0 |
| intersect-state-near-use | The traversal stack record is local to its owning walker source context; prediction: InsideConvex relation improves without changed semantics or peer regressions; falsifier: No target recovery or any protected peer loss | +0/-0; canonical remaining 2 / +0/-0; canonical remaining 0 |
| intersect-stdlith | Restore the StdLith umbrella included transitively by the genuine bdefs ancestry; prediction: The complete standard-library context restores the Server InsideConvex relation with strict peers retained; falsifier: Compile failure, a protected strict loss, or no target recovery | +1/-0; canonical remaining 1 / +0/-0; canonical remaining 0 |
| move-all-wrappers | Use the Mac-attested ToWorldModel family throughout the movement TU; prediction: Coherent accessor use restores MaybeCollideWorldModel and retains all strict peers; falsifier: Any protected strict peer is lost or the native caller residue persists | compile refused / compile refused |
| move-all-wrappers-fixed | Use the Mac-attested ToWorldModel family coherently throughout movement, with identity helper unchanged; prediction: Coherent accessor use restores MaybeCollideWorldModel and retains all strict peers; falsifier: Any protected strict peer is lost or the native caller residue persists | +2/-1; canonical remaining 2; checkpoint loss ?ChangeObjectDimensions@@YAKPAUMoveState@@AAV?$_CVector@M@@HH@Z, ?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z / +4/-1; canonical remaining 2; checkpoint loss ?ChangeObjectDimensions@@YAKPAUMoveState@@AAV?$_CVector@M@@HH@Z |
| move-box-before-wm | Define the box collision helper before the world-model helper under the existing forward interface; prediction: Both native BBox recipes recover with protected movement peers unchanged; falsifier: Any protected strict loss or either native BBox stays non-strict | +3/-0; canonical remaining 0 / +2/-0; canonical remaining 2 |
| move-generic-norm | The TU should use the generic released vector Norm rather than an uncertain explicit specialization; prediction: Both native Norm copies and the callers improve without new losses; falsifier: Any starting strict row regresses or canonical Norm stays non-strict | +1/-0; canonical remaining 2 / +1/-0; canonical remaining 3 |
| move-header-exports | Restore the movement headers missing ancestral exported API with measured LT1 signatures; prediction: The genuine interface declarations repair remaining movement sort relations; falsifier: Any protected row lost or no remaining target recovered | +2/-0; canonical remaining 1 / +2/-0; canonical remaining 2 |
| move-inclass | MoveState Setup and SetupBP are defined in-class as in the movement-header ancestry; prediction: Removing duplicate parameter declarations satisfies Client BBox while keeping Server and all protected peers; falsifier: Client BBox remains non-strict or a protected strict peer regresses | +2/-0; canonical remaining 1 / +3/-0; canonical remaining 1 |
| move-maybe-wrapper | Use both identity accessor calls attested in the Shogo Mac MaybeCollideWorldModel body; prediction: Original inline history restores the four matrix x87 sorts and keeps all movement recoveries; falsifier: Any checkpoint loss or the Client caller remains non-strict | +3/-1; canonical remaining 1; checkpoint loss ?ChangeObjectDimensions@@YAKPAUMoveState@@AAV?$_CVector@M@@HH@Z / +3/-1; canonical remaining 2; checkpoint loss ?ChangeObjectDimensions@@YAKPAUMoveState@@AAV?$_CVector@M@@HH@Z |
| move-no-duplicate-declaration | Remove the duplicate DoNonsolidCollision forward declaration now supplied by the genuine movement header; prediction: The complete header permits ancestor-like source declarations while preserving recovered peers and improving the matrix conjunction; falsifier: Any recovered canonical row is lost or the remaining native row is not recovered | +2/-0; canonical remaining 1; checkpoint loss ?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z / +3/-0; canonical remaining 1 |
| move-no-physics | Remove the documented unproven physics interface include unused by movement; prediction: Natural movement header context restores lost relations without sacrificing peers; falsifier: Any protected row lost or no target recovery | +1/-0; canonical remaining 2 / +2/-0; canonical remaining 2 |
| move-no-string | Use the descendant movement include list without an unused string header; prediction: Genuine include reduction restores the FindObjects FE relation; falsifier: Any protected strict row lost or no FindObjects recovery | +1/-0; canonical remaining 2 / +1/-0; canonical remaining 3 |
| move-setup-only | Only Setup is defined in-class, as directly attested by the descendant header; prediction: Client BBox context improves while keeping current Server recoveries; falsifier: Any checkpoint strict row is lost or no lost canonical row recovers | +3/-0; canonical remaining 0 / +3/-0; canonical remaining 1 |
| move-setupbp-only | The LT1-specific SetupBP wrapper is defined in-class; prediction: Client BBox context improves while keeping current Server recoveries; falsifier: Any checkpoint strict row is lost or no lost canonical row recovers | +3/-0; canonical remaining 0 / +2/-0; canonical remaining 2 |
| visit-callbacks-before-front | Exported object callback definitions preceded the front clip helper; prediction: A genuine definition-order change satisfies both front and back relations; falsifier: Any strict loss or ClipFront remains non-strict | +0/-0; canonical remaining 1 / +0/-0; canonical remaining 0 |
| visit-front-last | Only the front clipping helper definition was deferred after callers; prediction: ClipFront recovers and ClipBack retains its FE recipe; falsifier: Any protected strict loss or no ClipFront recovery | +1/-0; canonical remaining 0 / +0/-0; canonical remaining 0 |
| visit-helpers-last | PVS inline helpers were defined after the exported entry and callbacks; prediction: ClipFront recovers while retaining ClipBack and all Client rows; falsifier: ClipBack or another protected peer regresses or ClipFront remains non-strict | +1/-1; canonical remaining 0 / +0/-0; canonical remaining 0 |

The partial identity-wrapper control had an accidental broad text replacement in its first whole-TU variant; compilation rejected it. The corrected candidate is recorded separately and was rejected for real protected regressions. No failed compile confers a match. The no-string include control still used memset through transitive declarations; its initial candidate comment claiming no string-function use was incorrect. That control was not selected.

## Build and workflow diagnostics

- Starting engine and renderer builds succeeded. The first driver build lacked the historical AppHeaders include trees. Exact read-only historical dependency copies were materialized under this worktree build tree; dependency copies are listed in `dependency-copies.json`. The driver rebuild then succeeded.
- The first increment02 renderer invocation failed in the historical compiler with an illegal-read crash compiling d3d_model_core.cpp for the SDK image. No source changed for the retry; the full renderer retry and driver build succeeded. The first final-build renderer attempt similarly crashed in d3d_world_cached.cpp; that failed log is retained as final-renderer-failed01.log. The final unchanged all-eight rerun succeeded independently. No compiler binaries, flags or verification rules were modified.
- `context.py next` failed on missing local `analysis/leverage.json`; assigned scope and fresh build evidence were used. HOT context, claims and resume packets for all five TUs were obtained and retained under `candidates/hc-r2/`. No receipt/verifier rule was bypassed.
- Full builds used explicit `--root D:/Prog/blood2_recon_wt_r2`, ran serially and did not publish accepted rows. No promotion, commit, push, reset, checkout, journal deletion, other-worktree write or asset modification occurred.

## Handoff

`candidates/hc-r2/rec.patch` is the TU-local Git diff against 3518dacd; `candidates/hc-r2/header.patch` is the separate shared-header proposal. Both are UTF-8 Git patches written as raw bytes. Final ordinary sources and objects are snapshotted in `candidates/hc-r2/final/`; winner file hashes are in `winner-hashes.json`. Diagnostic scripts are `scripts/header_chain_r2{,_try,_trace,_pair,_retention,_report}.py`. To regenerate the diagnostic handoff, run `_trace.py`, `_pair.py`, `_retention.py`, then `_report.py` in that order. They never publish accepted state.

Apply/reconcile both source patches before measuring; individual partial patches are not independently certified. The final lane is strict-safe relative to its combined starting state, but canonical protection still refuses publication. Resume with the four precise relations above and preserve all final strict rows, including the new Client si_GetAttachedModelNodeTransform and the two recovered shared-header consumers. Earlier conversational updates misidentified that new Client match as RotateWorldModel; the retained full statuses and this report establish the corrected identity.
