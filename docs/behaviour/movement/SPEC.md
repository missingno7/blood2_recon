# Blood II 2.1 movement, physics and collision

This specification follows the engine from a frame or API request through placement, contact callbacks and client presentation. The [OpenBlood2 divergences](#openblood2-divergences) section ranks 47 differences and records one bounded equivalence. Rule IDs also key [divergences.tsv](divergences.tsv).

The most useful first comparison is a free fall onto a step. F01 fixes the time interval, F05 computes the intended destination, M03 orders object and world contacts, K02 selects the stair geometry and B01 retains the support used by the next frame. Changing any one of these can change the next input state.

## Reading the evidence

- **S** means Server.dll and **C** means Client.exe. Each citation gives the reconstruction path, function and hexadecimal RVA in that image from `recon/state/Server.dll.tsv` or `recon/state/Client.exe.tsv`. All listed RVA witnesses are **EXACT_MATCH**. Inline code is cited through its exact enclosing body or emitted translation unit. Names and record layouts follow the reconstruction and may be inferred. The descriptions, rankings and tests are ours.
- **Non-strict** calls out individual unproven helpers. The opposite image supplies evidence for the proposed behavior, never a strict claim for the other binary. A strict entry point proves the actions at that level. For any call through M03, apply M06's client caveat on long object moves, K01–K06's server caveats on the relevant world path and K08's server caveat for two-body response. This includes recursive pushes, riding, resizing, teleport overlaps and client placement. Q03's server caveat follows every ordinary non-HPOLY line walk, including deferred models and point movement. No unverified helper is assigned a guessed RVA.
- The accepted tables and the unproven residues in `analysis/engine_recon_status.json` distinguish C CheckIntersectOnMovement from S ClipBoxIntoTree2, StairStepCollide2, FitIntoPushawayPlanes, AddAndMoveBack, DoPointCollision, DoInterObjectCollisionResponse and IntersectLine. This distinction applies even though MoveObject itself is exact at S 0x15f5d and C 0x39e00. For AddAndMoveBack the client comparison is the inline path in ClipBoxIntoTree2. C04 separates console data from function evidence.
- The comparison is static. No builds, runtime traces or OpenBlood2 executions were used. The prior survey's direct-write description does not describe this checkout's ordinary ServerAdapter::MoveObject. Its TeleportObject lambda does directly assign position. Player-visible effects are predictions from the code. Game-specific damage, swim tuning and network transport are outside the verified engine claims.

## Conventions

Positions and half-dimensions use engine world units, Y up. Times are seconds, velocity is units/s and acceleration is units/s². Squared tests are literal. A dot denotes the dot product, × between vectors is a cross product, and × with a scalar is scaling. Use the original expression order for float-sensitive comparisons. AABB means axis-aligned bounding box, BSP means binary space partition, and PBlock is a physics block containing a smaller BSP. The movement paths use a center and half-extents, so a body with dims.y = 36 has full height 72.

| Domain | Values used by the rules | Definition and behavioral witnesses |
|---|---|---|
| Internal move mask | DETACHSTANDING 1, SETCHANGEFLAG 2, MOVESTANDINGONS (carry) 4, TELEPORT 8, GOTHRUWORLD 16 | `recon/engine/DE/Shared/moveobject.h` and `MoveObject.cpp`, M01–M03, C01–C02 |
| Object flags (bit numbers) | SOLID 13, BOXPHYSICS 14, CLIENTNONSOLID 15, TOUCH_NOTIFY 16, GRAVITY 17, STAIRSTEP 18, GOTHRUWORLD 21, RAYHIT 22, DONTFOLLOWSTANDING 23, NOSLIDING 25, POINTCOLLIDE 26, REMOVEIFOUTSIDE 27, FORCEOPTIMIZEOBJECT 28 | `recon/libs/appheaders/basetypes_de.h`, F04–F09, M02–M07, K01–K08, B02 |
| Segment flags (values) | INTERSECT_OBJECTS 1, IGNORE_NONSOLID 2, INTERSECT_HPOLY 4 | `recon/libs/appheaders/de_codes.h`, Q02–Q06 |
| Public physics flags | MOVEOBJECT_TELEPORT 1, SETDIMS_PUSHOBJECTS 1 in separate APIs | `recon/libs/appheaders/physics_lt.h`, M01, M10, C01 |

## Server frame and integration

### F01 · Server time and object order

On a running, active, unpaused server use curTime plus time offset minus last time, clamped to [0.01, 0.2] s. The earlier (1/FPS) × time-scale calculation is overwritten. Normally run one frame even when target-time accounting counts several steps. Timed demo playback can change the count. Paused/nonactive updates refresh time and client states without this loop.

In each pass update sounds, run the server shell, then walk objects to the first inactive entry. Skip objects lacking INWORLD and those just auto-deactivated (enabled, leaf data present, positive timer expires). For each remaining object update server object state, decrement a positive next-update timer, issue MID_UPDATE once on crossing zero, abort that object if removed, then run its physics even when no message was due.

Later objects can see earlier moves in the same frame.

- S `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`
- S `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`

### F02 · Global gravity vector

At initialization each motion state starts with force (0,−2000,0) in units/s². SetGlobalForce replaces the vector. The accessors expose the actual vector, including a zero override. SetForce caches its magnitude and a direction normalized only above 0.00001, zero otherwise. The inline constructor and force code are in recon/engine/include/managers/servermgr_lt1.h and the client constructor also appears in ClientMgr.cpp.

This sets the baseline fall direction and rate before game overrides.

- S `recon/engine/DE/win/server_interface.cpp::CServerMgr::CServerMgr 0x20f30` · `recon/engine/DE/win/server_interface.cpp::MotionInfo_t::SetForce 0x20fef`
- S `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetGlobalForce 0x2190f` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::GetGlobalForce 0x218f6`
- C `recon/engine/units/managers/ClientMgr.cpp::cm_Init 0xf300` · `recon/engine/units/managers/ClientMgr.cpp::MotionInfo_t::SetForce 0xf620`
- C `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetGlobalForce 0x5130`

### F03 · Initial physical properties and wake-up

Creation sets v and a to zero, half-dimensions (1,1,1), no support, friction 5 s⁻¹, mass 30, blocking priority 0 and squared ignore limit 1000². The limit setter squares the input and the getter takes the square root. Server insertion sets INWORLD and APPLYPHYSICS. Server velocity and acceleration writes ignore squared differences <0.001, otherwise wake and copy.

Client writes always copy and wake. Changed server flags wake, mark CF_FLAGS if low 16 bits changed, retransform a world model leaving BOXPHYSICS, then update BSP membership. This controls first motion, small corrections and quiet impacts.

- S `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject 0x1aaab`
- C `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject 0x420e0`
- S `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`
- S `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetForceIgnoreLimit 0xece9` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetFrictionCoefficient 0xec47` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetForceIgnoreLimit 0xec91`
- S `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetVelocity 0x2162e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetAcceleration 0x216c0` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFlags 0x24f93`
- C `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetVelocity 0x4cd0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetAcceleration 0x4d40`
- S `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel 0x15c43`

### F04 · Sleep and input cleanup

GetPhysicsVector returns false immediately if APPLYPHYSICS is clear. Otherwise CalcMotion zeros each input independently when its squared magnitude is <0.1 and initializes displacement to zero. With both inputs quiet, sleep only without gravity or with gravity and a support. Sleep zeros object v and a, clears APPLYPHYSICS and returns false.

An unsupported gravity object accelerates from rest. A container can rearm the bit as in W02. This decides whether idle objects settle or start falling.

- S `recon/engine/DE/MiniServ/S_Object.cpp::GetPhysicsVector 0x1f18c`
- S `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- C `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x38c20`

### F05 · Displacement and velocity without drag

For each successful non-friction integration, add the force contribution to working a. Form h = dt × dt × 0.5, Δv = a × dt and dr = v × dt + a × (h × 0.5). Add Δv to the stored object velocity, then copy that result into the working velocity. This is a quarter coefficient. With separate container inputs the displacement uses working v but the velocity addition starts from stored v.

From rest at default gravity, dt = 0.05 gives dr.y = −1.25 and v.y = −100 before collision. Jump arcs, falls and contact frames depend on both results.

- S `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- C `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x38c20`
- S `recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47`

### F06 · Tangent steering and normal speed

With gravity and support choose n from the supporting node or minus the global force direction for a box. For |a|² >0.001 and |n×a|² >0.1 replace a by (normalize(n×a)×n) × |a|. Otherwise leave it. For |v|² >0.001 build tangent t = normalize(n×v)×n only if |n×v|² >0.001, else zero. When v·n <0.001, zero v if |t|² <0.001.

With a valid tangent, if v·n ≤−10 subtract n × (v·n + 10) and recompute speed². Enable friction only if |(t·v)t|² >1, else zero v. Here multiplication by a scalar is scaling. Outward motion at or above 0.001 bypasses that cancellation and drag. This preserves uphill thrust and controls slope starts and stops.

- S `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- C `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x38c20`

### F07 · Gravity on slopes

Without GRAVITY add no force. Unsupported gravity adds all of F. On support add nothing unless post-adjustment |v|² ≥0.1 and |F| >0.001. Then if F·n < −0.7071 × |F| add n × (F·n), else all F. The ratio comes from MotionInfo construction. Under downward gravity a sufficiently flat support suppresses downhill gravity, while steeper faces can accelerate the body downhill.

A stationary supported start is different from a moving one.

- S `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- C `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x38c20`
- S `recon/engine/DE/win/server_interface.cpp::CServerMgr::CServerMgr 0x20f30`
- C `recon/engine/units/managers/ClientMgr.cpp::cm_Init 0xf300`

### F08 · Analytic ground friction

Only when F06 enabled friction and k >0 compute E = exp(−k × dt), b = a/k, vNew = (v−b) × E + b and dr = b × dt + (v × k−a) × ((1−E)/k/k). Store vNew directly on the object. Otherwise use F05. There is no separate unconditional airborne damping in this function. This changes coast distance and how quickly a player or prop comes to rest.

- S `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- C `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x38c20`

### F09 · Per-frame commit and removal

After a true physics result clear object acceleration even if the offset is tiny. Only if |dr|² >0.001 call FullMoveObject at current position + dr with detach and carry. If REMOVEIFOUTSIDE and the resulting center lies strictly beyond any world min/max queue removal and return. Otherwise mark CF_POSITION only if still INWORLD and squared actual displacement >0.001.

The finish-frame pass updates client states and merges changes before draining queued removals. A blocked or tiny move can change velocity without publishing position.

- S `recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47` · `recon/engine/DE/MiniServ/S_Object.cpp::GetPhysicsVector 0x1f18c`
- S `recon/engine/units/managers/SMoveAbstract.cpp::FullMoveObject 0x28e08`
- S `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- S `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FinishUpdateFrame 0x26a44`

## Placement, flags and object collisions

### M01 · Server placement and teleport

Eng_SPhysicsLT::MoveObject rejects a null handle, ignores caller flags, requests detach + change + carry and returns OK even on blockage. FullMoveObject only enters movement with a world, seeding priority from the object. si_SetObjectPos adds TELEPORT. Teleport uses the target as start, still tests eligible object overlaps there, skips the final main-world collision, omits old support restoration and propagates teleport to riders.

On the normal completion path with change requested, mark position and additionally teleport. A destination inside an object can therefore cause a touch or displacement.

- S `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::MoveObject 0x21760` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectPos 0x24f64`
- S `recon/engine/units/managers/SMoveAbstract.cpp::FullMoveObject 0x28e08`
- S `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d` · `recon/engine/DE/Shared/MoveObject.cpp::SetupCall 0x1641c`

### M02 · Fast paths and nesting

After SetupCall return on the same object's MOVING bit. The server then copies only position and returns when no SFX message exists and either FORCEOPTIMIZEOBJECT is set or none of VISIBLE, SOLID, TOUCH_NOTIFY, RAYHIT, FORCECLIENTUPDATE, GOTHRUWORLD are set. See recon/engine/DE/MiniServ/s_Object.h. Client optimization is false.

Next ignore |requested−old|² <0.0001, including teleports. Otherwise save the current collision context, install a zeroed local one, break container links, set MOVING and APPLYPHYSICS. Clear MOVING before change flags and attachments, restore context after them. Nested moves of different bodies are possible during a callback.

- S `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::CanOptimizeObject 0x28de9`
- S `recon/engine/DE/MiniServ/S_Object.cpp::CanOptimizeObject 0x1ed95`
- C `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x39e00`
- C `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::CanOptimizeObject 0x6ab30`

### M03 · Order of object and world placement

For a SOLID, TOUCH_NOTIFY or OT_CONTAINER mover on a non-teleport move zero each component with absolute delta <0.001 and rebuild the target. For that group only, detach own support if requested, assign destination, update bounds P±dims and model transform, then resolve objects. Other movers just assign destination at this stage.

Next test from start to corrected end against the main world even for non-solids without gravity, except on TELEPORT, MO_GOTHRUWORLD or FLAG_GOTHRUWORLD. The object flag also gates CollideAgainstWorld for model tests. Slide unless NOSLIDING. Rebuild bounds and reinsert into BSP before riders. For a model with data set up its transform and transform geometry unless BOXPHYSICS.

Object triggers can fire before a wall corrects the move.

- S `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d` · `recon/engine/DE/Shared/MoveObject.cpp::SetObjectBoundingBox 0x15eda` · `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel 0x15c43` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454`
- C `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x39e00` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x3b730`

### M04 · Object candidate order and limits

Build the union of start/end boxes, midpoint and radius |dims| + |delta|/2. Traverse the fast BSP using that sphere, back side first when straddling. Stop a node list at the opposite side's ownership boundary, skip self and anything neither SOLID nor TOUCH_NOTIFY unless it is a container. Client additionally requires SOLID without CLIENTNONSOLID.

Admit only if both directional overlaps on every axis exceed −1. Collect up to 100, or use the supplied custom list directly. Test in reverse, skipping MOVING targets. On a stop break if either of the last two blockers recurs, else refresh bounds, destination and delta, restart on the same list, at most 10 stops.

This fixes ordering in crowded rooms.

- S `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstObjects 0x166e0` · `recon/engine/DE/Shared/MoveObject.cpp::GetMovementBox 0x168e2` · `recon/engine/DE/Shared/MoveObject.cpp::FindObjectsInMovement 0x178d6` · `recon/engine/DE/Shared/MoveObject.cpp::DoBoxesIntersect 0x165b4` · `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollide 0x16984`
- C `recon/engine/DE/Shared/MoveObject.cpp::FindObjectsInMovement 0x3ce80`

### M05 · Short moves and model overlap

When no |delta axis| exceeds its mover half-dimension, test the destination. For tolerance τ require max1−min2 > τ and max2−min1 > τ on all axes. Use τ=0 here, so touching faces alone fail. For a non-box world model or container, preferring the first if both qualify, test the other box against the original BSP.

A failed ci_IsPointInsideBSP at center, min or max counts as overlap. Else query a sphere of half-diagonal +0.1. Status 1 rejects, 0 accepts, otherwise walk front first and require a clipped polygon. Only two SOLID flags select blocking. This decides whether an edge brush blocks or merely signals.

- S `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollide 0x16984` · `recon/engine/DE/Shared/MoveObject.cpp::DoObjectsIntersect 0x16626` · `recon/engine/DE/Shared/MoveObject.cpp::DoBoxesIntersect 0x165b4`
- S `recon/engine/units/engine_avp2/collision.cpp::DoesBoxIntersectBSP 0x2393` · `recon/engine/units/engine_avp2/collision.cpp::SimpleBoxBSPIntersect 0x2706`
- S `recon/engine/DE/Common/World/clippoly.cpp::ClipPolyIntoBox 0x1a43`
- S `recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0xf351` · `recon/engine/DE/Shared/impl_common.cpp::ci_GetSphereBSPStatus 0xf2ca`

### M06 · Long moves through thin objects

**Non-strict dependency** — C CheckIntersectOnMovement. See the opposite-image evidence below.

If any |delta axis| exceeds its half-dimension, sample X then Y then Z until overlap. Compute center crossings of target min and max, clamped to [0,1], both zero for zero delta. Try nearer then farther (equal times put max first). Require time >0 unless a non-box model participates. For solids use only the entering face according to travel sign.

Non-solids allow either. Rebuild bounds at lerped positions and require τ=0.01. Restore destination on a miss. Resolve solid boxes at the sample and solid models against the full path. Confirm non-solid models with a non-sliding, non-notifying world test before M07. Restore the endpoint when not stopped. Repeat while both solid, still colliding and unstopped, with a post-increment <10 allowing 11 passes.

Fast movers can signal volumes even if they end beyond them.

- S `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollide 0x16984` · `recon/engine/DE/Shared/MoveObject.cpp::CheckIntersectOnMovement 0x173b0` · `recon/engine/DE/Shared/MoveObject.cpp::IsWorldModel 0x17889` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidWMCollision 0x16b65`
- C `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstObjects 0x3a7e0` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x3b970` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidWMCollision 0x3aed0`

### M07 · Nonblocking contacts and container links

For the server path, on overlap where either participant lacks SOLID clear collision plane and polygon. For each TOUCH_NOTIFY participant send a zero stop vector and force 0, tested object first then mover, regardless of force cutoff. Do not block. Then for each container create a LINKTYPE_CONTAINER link from it to the other.

The next substantive move breaks existing container links before retesting. Rotation has its own argument order in B04. Pickups, trigger order and later water effects depend on this.

- S `recon/engine/DE/Shared/MoveObject.cpp::DoNonsolidCollision 0x16ac5` · `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollide 0x16984` · `recon/engine/DE/Shared/MoveObject.cpp::CheckIntersectOnMovement 0x173b0`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05` · `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::PutObjectInContainer 0x28c79` · `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::BreakContainerLinks 0x28c91`
- C `recon/engine/DE/Shared/MoveObject.cpp::DoNonsolidCollision 0x3ae30`

### M08 · Smallest box separation and sliding

**Non-strict dependency** — S DoInterObjectCollisionResponse. This caveat concerns the impulse and touch response. See the opposite-image evidence below.

Choose the smallest absolute separation from blocker.max−mover.min then blocker.min−mover.max for X,Y,Z, starting at 1e37. Strict comparisons preserve +X,−X,+Y,−Y,+Z,−Z tie order. For a blocker the mover cannot push add separation p to destination. With mover NOSLIDING let d = destination−start, m = −|p|, n = p/|p| and t = m−n·d.

Set destination = start + d × (−t/(m−t)). On a Y separation set the higher mover standing on the other only when moving down, or the other standing on a lower/equal mover when moving up. This determines box-top landings and corner escape.

- S `recon/engine/DE/Shared/MoveObject.cpp::GetSmallestPushaway 0x172b8` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::ShouldPushObject 0x28d5a`
- C `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x3b970`
- C `recon/engine/units/engine_avp2/collision.cpp::DoInterObjectCollisionResponse 0x14cb0`

### M09 · Recursive box pushes and crushing

**Non-strict dependency** — S DoInterObjectCollisionResponse. This caveat concerns the impulse and touch response. See the opposite-image evidence below.

Push only when inherited move priority strictly exceeds target priority. Recompute M08 with target as displaced body and use the same vertical standing test. Use the M08 definitions of d, m, n and p for the displaced target. Normally add p to target position. With target NOSLIDING use t = n·d + m and add d × (1−(−t/(m−t))).

Recursively move with inherited priority, detach, change and carry. Respond with target first. If the boxes no longer overlap at τ=0.1 keep the mover destination. Otherwise send MID_CRUSH to the target with crusher and float 0, then resolve the mover against the remaining blocker and respond again. Equal priorities do not initiate pushes.

- S `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a` · `recon/engine/DE/Shared/MoveObject.cpp::Inherit 0x1642c`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::ShouldPushObject 0x28d5a` · `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoCrush 0x28c54`
- C `recon/engine/units/engine_avp2/collision.cpp::DoInterObjectCollisionResponse 0x14cb0`

### M10 · Changing dimensions under obstruction

Both APIs reject model-brush and container types. Ignore a squared size difference <0.0001. With PUSHOBJECTS and SOLID process Y,X,Z. Shrink directly. To grow by g move −g then +2g from the reached low position with detach. If high falls short of old+g but low reached old−g, reprobe −2g from high. Move to the achieved midpoint with detach/change/carry and increase the half-size by half the achieved span.

Return achieved dimensions even on partial failure, success if squared shortfall <0.001. Without the push path assign directly. Set radius |dims|+0.5, cached squared field dims·dims, detach support, refresh bounds and BSP. This affects crouch clearance and recovery.

- S `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetObjectDims 0x217b4`
- S `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10` · `recon/engine/DE/Shared/MoveObject.cpp::GrowDim 0x17bf9`
- C `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetObjectDims 0x4f90`
- C `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x3cff0`

## World clipping, stairs and impulse response

### K01 · World solver entry and termination

**Non-strict dependency** — S ClipBoxIntoTree2. See the opposite-image evidence below.

Per world or model request clear support, force, velocity offset and hits. POINTCOLLIDE takes K06 immediately. Otherwise clear saved planes, select one PBlock from the original start using truncation of (start−origin)/blockSize, clamped per axis to [0,size−1], X fastest. The reconstructed table member names are reversed per collision.cpp lines 1214–1225.

Negative index exits without assigning a normal final position. After optional K02, radius = |working dims|+0.01. Rebuild both corner sets and swept bounds unless all absolute deltas are <0.0001. Whole sphere uses midpoint and radius + full travel length. Run up to 40 passes on this same block, stop on unchanged hit count, revert end to start on exhaustion.

This controls tile-edge movement and stuck behavior.

- S `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x294f` · `recon/engine/units/engine_avp2/collision.cpp::SetupBox 0x200b`
- C `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x132d0` · `recon/engine/units/engine_avp2/collision.cpp::SetupBox 0x127e0` · `recon/engine/units/engine_avp2/collision.cpp::ClipBoxIntoTree2 0x13c00`

### K02 · Stair height and climb

**Non-strict dependency** — S StairStepCollide2. See the opposite-image evidence below.

STAIRSTEP on a non-point world request runs before ordinary clipping. For half-height H, offset Y by −0.75H and use half-height 0.25H. The swept lower band spans 0.5H vertically at rest, one quarter of full height. The solver imposes no separate post-climb cap. Use its enclosing box and sphere of half-diagonal +1.

Traverse front first. For a polygon require n.y >0.3, (v+offsetVelocity)·n ≤0 and K03 clipping. Count the hit and record plane, object and polygon even before checking depth. Take minimum distance over the four swept bottom corners, initialized at 500. If negative, invoke response only when n.y >0.9, shift both endpoints by −minDistance × n, rebuild the band and set this support.

Continue on the front side for an accepted polygon. Restore original start, retain adjusted end, switch to offset +0.25H and half-height 0.75H for wall clipping. A slope can move the body sideways. NOSLIDING alone does not disable this pass.

- S `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454`
- S `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x294f` · `recon/engine/units/engine_avp2/collision.cpp::SetupAxisAlignedBox 0x2d15` · `recon/engine/units/engine_avp2/collision.cpp::SetupBoxMinMax 0x24e0`
- C `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x132d0` · `recon/engine/units/engine_avp2/collision.cpp::StairStepCollide2 0x14780`
- C `recon/engine/DE/Common/World/clippoly.cpp::ClipPolyIntoBox 0x11990`

### K03 · Plane classification and polygon acceptance

For each endpoint box generic classification first accepts a single side if sphere center distance is strictly beyond ±radius. Otherwise compute min/max signed corner distances (X, Z, Y sum order). Generic straddling requires min <−0.001 and max >−0.001. Axis classifiers use min ≤−0.001 instead. Outside that case front requires min >−0.001.

For ClipPolyIntoBox require surface bit 1 and center distance² ≤(whole radius + polygon radius)². Clip successively against the six swept box planes, inside distance >0.001, inserting crossings at prev/(prev−cur). An empty stage rejects. Edges close to the skin can be missed intentionally.

- S `recon/engine/units/engine_avp2/collision.cpp::ClassifyPointsGeneric 0x1ddd` · `recon/engine/units/engine_avp2/collision.cpp::ReallyClassifyPointsGeneric 0x1d5c` · `recon/engine/units/engine_avp2/collision.cpp::ClassifyHighX 0x1e37` · `recon/engine/units/engine_avp2/collision.cpp::ClassifyLowX 0x1e83` · `recon/engine/units/engine_avp2/collision.cpp::ClassifyHighY 0x1ed3` · `recon/engine/units/engine_avp2/collision.cpp::ClassifyLowY 0x1f1f` · `recon/engine/units/engine_avp2/collision.cpp::ClassifyHighZ 0x1f6f` · `recon/engine/units/engine_avp2/collision.cpp::ClassifyLowZ 0x1fbb`
- S `recon/engine/DE/Common/World/clippoly.cpp::ClipPolyIntoBox 0x1a43`
- C `recon/engine/DE/Common/World/clippoly.cpp::ClipPolyIntoBox 0x11990`

### K04 · Penetration recovery and side order

**Non-strict dependency** — S ClipBoxIntoTree2. See the opposite-image evidence below.

At each PBlock node prune by whole sphere, classify both endpoints and follow their common side if unambiguous. For two straddlers with a clipped polygon, pass zero records collision metadata and increments hits only. On later passes respond, increment hits and add n−normalize(end−start) repeatedly to end, rebuilding the box after each push until the polygon no longer clips.

Stop on failed setup, revert to start on 50 iterations. For differing states only a front start and clipped polygon take K05 then front. For other splits, including straddlers, visit the side selected by signed distance of unoffset start >−0.001 first and stack the opposite. This governs escape from walls and wedged corners.

- C `recon/engine/units/engine_avp2/collision.cpp::ClipBoxIntoTree2 0x13c00` · `recon/engine/units/engine_avp2/collision.cpp::SetupBox 0x127e0`
- C `recon/engine/DE/Common/World/clippoly.cpp::ClipPolyIntoBox 0x11990`
- S `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x294f`

### K05 · Wall sliding and corners

**Non-strict dependency** — S ClipBoxIntoTree2, FitIntoPushawayPlanes, AddAndMoveBack. See the opposite-image evidence below.

On front contact prefer a support with strictly greater n.y above 0.01, issue K07, increment hits and recompute endpoint minimum signed distance m if needed. Slide by adding n × (0.1−m) to end. Without sliding use d=end−start, b=m−d·n and replace end by start+d × (−b/(m−b)). After correction remember at most 20 planes, deduplicating non-null plane identities.

On adding a second or later plane, fit all eight working endpoint corners. If any minimum is <0.09 push to 0.1, restart from the first plane and cap at 10 pushes. Rebuild the swept box. This retains a small wall gap and affects diagonal speed.

- S `recon/engine/units/engine_avp2/collision.cpp::MoveToFrontside 0x3371` · `recon/engine/units/engine_avp2/collision.cpp::AddAndPushAway 0x341b`
- C `recon/engine/units/engine_avp2/collision.cpp::ClipBoxIntoTree2 0x13c00` · `recon/engine/units/engine_avp2/collision.cpp::FitIntoPushawayPlanes 0x14500`

### K06 · Point collision mode

**Non-strict dependency** — S DoPointCollision, IntersectLine. See the opposite-image evidence below.

POINTCOLLIDE bypasses stairs and box clipping. Start with requested end. Up to 40 times require IntersectLine from original start, endpoint signed distance <0.01 against its oriented plane and a second IntersectLineNode hit. Respond on that node, then slide end by its normal × (0.1−first distance) or intersect the original travel line with the second plane displaced by +0.1.

Count a hit, retry, return on any miss. Exhaustion leaves the last end. No standing node is assigned here. Thin or fast point movers can follow a different path than boxes.

- S `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x294f`
- C `recon/engine/units/engine_avp2/collision.cpp::DoPointCollision 0x130c0` · `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld 0x132d0`
- C `recon/engine/DE/Common/World/intersect_line.cpp::IntersectLine 0x31440` · `recon/engine/DE/Common/World/intersect_line.cpp::IntersectLineNode 0x31760`

### K07 · World impulse, force cutoff and timing

On each response set the plane, world object and polygon (BSP index shifted 16 OR node index). Let q=(object v + accumulated velocity offset)·n. Only q <0 adds cancellation c=−q × n. When TOUCH_NOTIFY is set accumulate force vector (c × 0.01) × mass. Wake and accumulate velocity offset c−0.05 × n regardless of notify.

At the end always copy final position. With notification enabled install support, then on any hits refresh bounds, compare squared magnitude of summed force ≥ ignore limit², send its square root with the total stop offset and last collision object, then add offset to current velocity. The outer threshold has no additional flag check, so a zero limit matters even for zero force.

An isolated inward hit without a callback velocity change leaves −0.05 inward normal speed.

- S `recon/engine/units/engine_avp2/collision.cpp::CalculateCollisionResponse 0x3b55` · `recon/engine/units/engine_avp2/collision.cpp::DoObjectCollisionResponse 0x3a7c`
- S `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`
- C `recon/engine/units/engine_avp2/collision.cpp::DoObjectCollisionResponse 0x14af0`
- C `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x3b730`

### K08 · Two-body impulse and message payload

**Non-strict dependency** — S DoInterObjectCollisionResponse. See the opposite-image evidence below.

For bodies 1 and 2 use n and −n. Compute ci=−(vi·ni) × ni even for separating speeds. Set plane, distance and polygon 0. In the mover correction of M08 the positive plane distance is blocker.max and negative is −blocker.min. In the initial push response positive uses target.max and negative uses −pusher.min. Let f=|(c1−c2) × (0.01 × (mass1+mass2))|.

Notify 1 with +f then 2 with −f if individually flagged and f² meets each stored limit (compare the squared vector before square root). Each gets its own ci. Only afterward wake and add ci for inward motion with own priority ≤ other priority. Server sets stop velocity and other handle in active CollisionInfo before MID_TOUCHNOTIFY.

Client calls shell OnTouchNotify with that context if present. This controls reciprocal impacts and what game code reads during them.

- C `recon/engine/units/engine_avp2/collision.cpp::DoInterObjectCollisionResponse 0x14cb0`
- S `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`
- C `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::DoTouchNotify 0x12210`

## Support, moving brushes and attachments

### B01 · Standing state and ground queries

**Non-strict dependency** — S StairStepCollide2. This caveat concerns how stair support is selected. See the opposite-image evidence below.

Support comes from box Y contacts, world clipping or stairs (M08, K02, K05). SetObjectStanding unlinks the old support, inserts the reverse link on the new base, stores base and optional node. Detaching clears both. Detaching all riders also wakes them. GetStandingOn clears stop velocity. Node support returns its plane, side-specific world object and BSP index shifted 16 OR the node offset (base named m_Polies in impl_common.cpp).

Object-only support reports up (0,1,0), distance base.y+base.dims.y and polygon 0. No support sets the handle null and returns OK without clearing plane or polygon. No downward sweep occurs during this query. This drives jump eligibility, slope forces and moving-platform behavior.

- S `recon/engine/DE/Shared/MoveObject.cpp::SetObjectStanding 0x15c02` · `recon/engine/DE/Shared/MoveObject.cpp::DetachObjectStanding 0x15b99` · `recon/engine/DE/Shared/MoveObject.cpp::DetachObjectsStandingOn 0x15bcd` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454`
- S `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetStandingOn 0xee88`
- C `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetStandingOn 0x28390`
- S `recon/engine/units/engine_avp2/collision.cpp::MoveToFrontside 0x3371`
- C `recon/engine/units/engine_avp2/collision.cpp::StairStepCollide2 0x14780`
- C `recon/engine/DE/Shared/MoveObject.cpp::SetObjectStanding 0x398f0`

### B02 · Rider translation and support restoration

Before moving, save the mover’s old object-only support unless teleporting. If carrying, detach DONTFOLLOWSTANDING riders and save remaining offsets from the old base. Otherwise detach and wake all riders. After resolution and BSP insertion process saved riders in reverse at final base + old offset, inheriting move priority with detach/change/carry plus parent teleport.

Reattach as node-less when box overlaps exceed −0.01. Recheck old non-model support separately with DoObjectsIntersect at −0.01. The translation and rotation scratch arrays have 32 slots but the code starts at −1 and tests <32 before incrementing. Only the first 32 fit. Behavior beyond that is uncertain. This preserves riders through small gaps and blocked platform moves.

- S `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d` · `recon/engine/DE/Shared/MoveObject.cpp::DoBoxesIntersect 0x165b4` · `recon/engine/DE/Shared/MoveObject.cpp::DoObjectsIntersect 0x16626` · `recon/engine/DE/Shared/MoveObject.cpp::Inherit 0x1642c` · `recon/engine/DE/Shared/MoveObject.cpp::SetObjectStanding 0x15c02` · `recon/engine/DE/Shared/MoveObject.cpp::DetachObjectStanding 0x15b99` · `recon/engine/DE/Shared/MoveObject.cpp::DetachObjectsStandingOn 0x15bcd`

### B03 · Brush translation and crush callback

For a solid moving brush, let d be requested motion. Sweep the other body against the moving brush BSP from other.pos+d+0.5 × normalize(d) to other.pos. Use the mover's sliding policy. On hit, if priority permits, recursively move the other to the corrected end with detach/change/carry. Test residual overlap with its box inset by 0.1 on every face and τ=0.1.

Clear means continue without stopping the brush. Persistent overlap sends MID_CRUSH to the victim with the brush handle and 0. For a failed or forbidden push adjust brush destination by actual other position minus corrected end. In the converse case clip the mover against the target model, stop at corrected end if unable to push, else request model.pos + requested−corrected.

On residual overlap crush the model and add actual minus requested model position to mover destination. A door can push, crush and partly back off.

- S `recon/engine/DE/Shared/MoveObject.cpp::DoSolidWMCollision 0x16b65` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454` · `recon/engine/DE/Shared/MoveObject.cpp::DoObjectsIntersect 0x16626` · `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::ShouldPushObject 0x28d5a` · `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoCrush 0x28c54`

### B04 · Rotating doors and platforms

On rotation compute T(center) × newRotation × transpose(oldRotation) × T(−center). The rotation path does not set MOVING. Commit rotation and transform, bound eight transformed corners, halve the span, radius = |dims|+0.1, refresh box and BSP. BOXPHYSICS returns here. Otherwise save riders as absolute positions and scan the supplied list forward or up to 32 neighbors per visited node (front first when the model sphere straddles a plane).

MaybeCollideWorldModel rejects targets lacking server data, requires τ=0.01 box overlap and BSP overlap. Non-solids use M07 with brush first. Use the same DONTFOLLOWSTANDING exclusion as translation. For two solids transform the victim point, skip displacement² <0.001, step the transformed point radially outward in unit increments until clear.

Temporarily use original minus clear position as velocity, clip from clear to original using victim slide policy, restore velocity, then on hit move using victim priority and crush if still intersecting BSP. Finally move saved riders in reverse to transformed positions minus 0.5 Y. A swinging door can displace an actor without imparting its synthetic velocity.

- S `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel 0x17dfd` · `recon/engine/DE/Shared/MoveObject.cpp::SetupWorldModelDims 0x15c6f` · `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollideWorldModel 0x18120` · `recon/engine/DE/Shared/MoveObject.cpp::RecurseAndCollideWorldModel 0x183f7` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoCrush 0x28c54`
- C `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel 0x3d570` · `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollideWorldModel 0x3de60`

### B05 · Attachment relocation

At the end of a server move, after clearing MOVING and publishing requested change flags, find each attached child by ID. With the child's own priority call MoveObject at parent position + stored positional offset, detach/carry/teleport, without SETCHANGEFLAG. The movement hook itself does not rotate this offset.

The client hook is empty. This can cause endpoint contacts when the parent moves.

- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::MoveAttachments 0x28ca7`
- S `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- C `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::MoveAttachments 0x6ab40`

### B06 · Delivery of crushing and collision context

On the failed separation branches of M09, B03 or B04 the server calls the victim class message function synchronously with MID_CRUSH, crusher pointer and 0. It has no TOUCH_NOTIFY or force threshold gate. No damage amount is computed by this hook. During a move si_GetLastCollision accepts a non-null output and copies active plane, other object, polygon and stop velocity.

It returns DE_ERROR without an active context and invalid parameters for null output. Game code can distinguish crushing from an ordinary touch.

- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoCrush 0x28c54` · `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`
- S `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetLastCollision 0x244f0`
- S `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a` · `recon/engine/DE/Shared/MoveObject.cpp::DoSolidWMCollision 0x16b65` · `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollideWorldModel 0x18120` · `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`

## Containers and water

### W01 · Membership and link queries

On server M07 create a two-sided container link. An existing same link succeeds without duplication, self-link fails. A new qualifying move breaks all matching links on both sides without MID_LINKBROKEN. Client link hooks are empty. Object queries iterate links in list order, returning owner for incoming links, other for owned links, zero per-entry flags and a count capped before each write.

Null input returns zero. Membership can therefore reflect a prior contact rather than current center inclusion.

- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::PutObjectInContainer 0x28c79` · `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::BreakContainerLinks 0x28c91`
- S `recon/engine/units/managers/interlink.cpp::CreateInterLink 0x11269` · `recon/engine/units/managers/interlink.cpp::BreakInterLinks 0x11197` · `recon/engine/units/managers/interlink.cpp::DoesLinkExist 0x11312`
- S `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectContainers 0x25aa6` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetContainedObjects 0x25b01`
- C `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::PutObjectInContainer 0x121f0` · `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::BreakContainerLinks 0x6ab40`

### W02 · Water and overlapping volume physics

On an awake server non-container with any links, copy acceleration, velocity, flags and object handle once. Walk forward, advancing the iterator before dispatch. For every container-type link whose owner is OT_CONTAINER send MID_AFFECTPHYSICS to that owner with the same mutable payload and float 0. Each callback sees the preceding changes.

Integrate once with the final temporary values and flags, copy dr and reassert APPLYPHYSICS if at least one actual container ran, even after sleep. With no links or for a container use live fields. F05 and F08 have different writeback paths. The engine supplies no built-in water viscosity, swim speed or buoyancy constant here.

Those are game decisions. Currents can change this frame's displacement without committing temporary flags.

- S `recon/engine/DE/MiniServ/S_Object.cpp::GetPhysicsVector 0x1f18c` · `recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47`
- S `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- S `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::PutObjectInContainer 0x28c79`
- S `recon/engine/DE/Shared/MoveObject.cpp::DoNonsolidCollision 0x16ac5`

### W03 · Point-in-container queries

On request follow one fast BSP branch per node, side 1 only for distance >0. Scan server links forward or client links backward to the ownership boundary. For containers with world data require distance² to position strictly below original root radius². Back-transform the point, accept when ci_IsPointInsideBSP on the world BSP returns false (NF_OUT), append, mark INTERNAL2 and stop after reaching capacity.

Client validates world, pointers and positive capacity. Server assumes valid inputs and checks capacity after appending. This determines overlapping head-volume order independently of body contact.

- S `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPointContainers 0x25b5f` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_RecurseAndFindContainers 0x25b85`
- C `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPointContainers 0xab40` · `recon/engine/units/clientde_impl/clientde_impl.cpp::_RecurseAndFindContainers 0xab90`
- S `recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0xf351`

## CastRay and IntersectSegment

### Q01 · CastRay reach and minimum direction

On either API reject |direction| <0.00001. Otherwise overwrite query.To with From + direction × (10000/|direction|) and delegate to the segment API. Server requires a manager and world. Client also checks current shell and world BSP. A direction of length 2 still reaches exactly 10000 world units in ideal arithmetic.

This limits distant visibility and effect placement.

- S `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CastRay 0x22f89`
- S `recon/engine/units/managers/s_concommand.cpp::ServerIntersectSegment 0x1dba9`
- C `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_CastRay 0x8ac0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IntersectSegment 0x49c0`

### Q02 · Segment object eligibility and filtering

For each segment normalize To−From, then reject normalized length² <0.5 or >2. The source divides first, so zero-length NaN behavior is not a guaranteed miss. Always test primary world. Only INTERSECT_OBJECTS enables object callbacks there. Traverse visited node lists server forward or client backward, stopping at opposite ownership.

IGNORE_NONSOLID still admits SOLID or RAYHIT, otherwise admit all. Project object center onto the infinite line (t = direction·(center−From)/|direction|²). Reject t outside [−radius,length+radius] or perpendicular distance² ≥ cached radius². Then invoke optional game filter(handle,userData) before Q04. A tangent sphere misses and the filter can see candidates that fail the box test.

- S `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment 0xb7bb` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_CheckNodeObjectsServer 0xbb83` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_HandlePossibleIntersection 0xbc0b` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_QuickSphereTest 0xc4ce`
- C `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_CheckNodeObjectsClient 0x24f49` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment 0x240fc`

### Q03 · Two BSP line walks

**Non-strict dependency** — S IntersectLine. See the opposite-image evidence below.

Without INTERSECT_HPOLY use IntersectLine. For both walks invoke the node callback before sidedness. If both signed distances >−0.1 take front, else if both <0.1 take back, else consider a crossing at −d0/(d1−d0), visiting the side selected by d0 >0 first. The ordinary walk clips subsegments, stores up to 400 stack entries, pops on leaf bit 1 and returns the last popped split at entry to leaf bit 2 (no prior split means miss).

Its helper plane faces the start. With HPOLY, IntersectLineNode rejects either leaf, recurses near first with original endpoints, tests a split polygon only from the front, then visits far. InsideConvex requires surface bit 1 and no negative distance against normalized plane-normal cross (previous−current) edge planes.

Exact edges pass. Requesting a polygon can change the hit itself.

- S `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersections 0xc740` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersectionsHPoly 0xc648`
- S `recon/engine/DE/Common/World/intersect_line.cpp::IntersectLineNode 0x1158e` · `recon/engine/DE/Common/World/intersect_line.cpp::InsideConvex 0x11721`
- C `recon/engine/DE/Common/World/intersect_line.cpp::IntersectLine 0x31440` · `recon/engine/DE/Common/World/intersect_line.cpp::IntersectLineNode 0x31760`

### Q04 · Ray entry into ordinary boxes

Try X,Y,Z in order. Only test faces strictly outside the start on that axis. Reject if the end remains outside on the same side, else interpolate to that face and require both other coordinates strictly interior. First accepted face wins. A start inside the closed box has no entry and edge/corner grazing fails.

The returned point uses the correct face, but the plane normal is always (sign,0,0), sign −1 for min and +1 for max, distance sign × min.x even on Y, Z and max faces. This can change game-visible impact normals.

- S `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_BoundingBoxTest 0xbdf0`
- C `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_BoundingBoxTest 0x24777`

### Q05 · Deferred world-model rays

After a successful Q04 entry, prepend OT_WORLDMODEL and OT_CONTAINER to a deferred list regardless of BOXPHYSICS. Process after primary traversal, last queued first. Transform both endpoints by the inverse model matrix, test original BSP with the chosen walk and no object callbacks, transform hit to world space and recompute distance².

Rotate the local normal with the forward 3×3. Report distance as rotatedNormal·(localNormal × localDistance), without translating the plane point. This matters on doors and liquid boundaries.

- S `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_HandlePossibleIntersection 0xbc0b` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_TestWorldModels 0xc7f5` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersections 0xc740` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersectionsHPoly 0xc648`
- C `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_TestWorldModels 0x2517c`

### Q06 · Tie-breaking and returned fields

Replace the current object only on strictly smaller squared distance. Primary world wins only when no object hit or world distance² is strictly smaller. Exact ties favor objects. World returns point, raw node plane, side-specific world object and node flags. Object returns its saved point, plane, handle and zero surface flags, including model hits.

HPOLY packs BSP index shifted 16 OR node index for polygon hits, otherwise INVALID_HPOLY (0xFFFFFFFF). Miss returns false without populating a hit. Equal-distance selections affect material and identity seen by callers.

- S `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment 0xb7bb` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersectionsHPoly 0xc648` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_HandlePossibleIntersection 0xbc0b` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_TestWorldModels 0xc7f5`
- C `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment 0x240fc`

## Client physics, scene placement and prediction

### C01 · Client physics entry points

**Non-strict dependency** — C CheckIntersectOnMovement. Only the long-move branch is affected here. See the opposite-image evidence below.

For a valid handle and loaded shell/world Eng_CPhysicsLT::MoveObject calls shared movement with own priority, DETACHSTANDING and optional TELEPORT only. Missing world returns LT_NOTINITIALIZED. UpdateMovement is a separate caller-dt operation. It takes live object v,a,flags. If physics sleeps, zero the internal offset and return OK without copying it to the caller.

Otherwise call CalcMotion, copy out dr and return OK without moving or doing the server's acceleration clear. A caller can receive unchanged output when asleep. The velocity and acceleration setters always wake. M06 remains uncertain if placement takes the client long-move branch.

- C `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::MoveObject 0x4dc0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::UpdateMovement 0x4ed0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetVelocity 0x4cd0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetAcceleration 0x4d40`
- C `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x39e00` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstObjects 0x3a7e0` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x3b730`
- C `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x38c20`

### C02 · Client custom push lists

**Non-strict dependency** — C CheckIntersectOnMovement. Only the long-move branch is affected here. See the opposite-image evidence below.

MovePushObjects requires mover, list and world, supplies only the explicit target set and runs detach/carry/GOTHRUWORLD. RotatePushObjects requires a world model or container and passes the custom list to rotation. The rotation helper still rejects a target without sd. Client ShouldPushObject requires a custom list and the current mover as pusher.

Normal moves cannot initiate that push. Inherited Setup clears the custom list. Client crush, change-flag and attachment hooks do nothing. This distinguishes scripted pushes from walking into props.

- C `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::MovePushObjects 0x51e0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::RotatePushObjects 0x52f0`
- C `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::ShouldPushObject 0x12270` · `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::DoCrush 0x121f0` · `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::SetObjectChangeFlags 0x121f0` · `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::MoveAttachments 0x6ab40`
- C `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x39e00` · `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel 0x3d570` · `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollideWorldModel 0x3de60` · `recon/engine/DE/Shared/MoveObject.cpp::Inherit 0x3ce50` · `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstObjects 0x3a7e0`

### C03 · Client pose relocation

ci_SetObjectPos requires object, position and shell. cm_MoveObject skips squared delta <0.001 unless forced. Otherwise copy position and bounds P±dims. With world present retransform model/container data, recompute type radius, diagnose radius >3000 and reinsert at type center. No physics sweep, touch or rider logic here. cm_RotateObject copies rotation and updates the model transform when possible.

On an active frame after shell Update and before PostUpdate, CClientMgr::UpdateObjects runs animation updates, particles, polygrids and lines. Changed particles or lines can force relocation. The prediction queues run separately in C06. This keeps scene queries current after snaps or visual changes.

- C `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectPos 0x9b00`
- C `recon/engine/units/managers/C_Util.cpp::cm_MoveObject 0x26b0` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject 0x2860` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects 0x1970` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems 0x19b0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateLineSystems 0x1cd0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations 0x1ac0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdatePolyGrids 0x1c50`
- C `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel 0x39940`
- C `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update 0x109b0`

### C04 · Prediction clock and dispatch

**Data caveat** — The configured defaults are source evidence only.

At world load set game and last game time from the packet, frame time zero and server period 1/30 s. pd_InitialServerUpdate synchronizes the prediction game clock to this time and manager current time and empties both lists. ReadEndPacket advances game time only on a greater value, then sets period to 1/UpdateRate.

After ProcessPackets, compute game time difference and call pd_Update only when active, before shell PreUpdate and Update. Reconstructed data defaults are Prediction=0 and UpdateRate=10 (engine_vars.cpp lines 22,33,110,121). The strict GetEngineVars row covers the accessor only. These data initializers and any game overrides need separate verification.

With rate 10 and prediction enabled the window is 0.11 s after a timing packet.

- C `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld 0x10db0` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update 0x109b0`
- C `recon/engine/units/engine_avp2/predict.cpp::pd_InitialServerUpdate 0x43d20`
- C `recon/engine/units/engine_avp2/shellnet.cpp::ReadEndPacket 0x5b640`
- C `recon/engine/DE/Shared/engine_vars.cpp::GetEngineVars 0x231e0`

### C05 · Incoming movement and snap policy

UnpackObjectChange adds TELEPORT for NEWOBJECT. On position or teleport updates read three floats with FULLPOSITIONRES, else compressed position. Rotation or snap updates read four floats or compressed rotation. Pass NEWOBJECT and TELEPORT for position, NEWOBJECT and (TELEPORT or SNAPROTATION) for rotation. Unguaranteed position and yaw/full rotation use false/false for existing objects, with yaw taking precedence.

With prediction enabled, an existing object, no relevant snap flag and period ≠0, remove and reinsert that channel's link, replace its target and reset remaining time to 1.1 × period. No immediate callback. Otherwise with prediction enabled unlink, tie off, zero timer and save target. Immediate branches call shell OnObjectMove or OnObjectRotate with new OR snap, then force relocation or rotate.

Disabled prediction also saves the new position after placement. No distance cutoff controls snapping here. This sets whether a remote door or actor jumps or blends.

- C `recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange 0x59a40` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket 0x5b410` · `recon/engine/units/engine_avp2/shellnet.cpp::ReadEndPacket 0x5b640`
- C `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove 0x43d50` · `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate 0x43ed0`
- C `recon/engine/units/managers/C_Util.cpp::cm_MoveObject 0x26b0` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject 0x2860`

### C06 · Interpolation, retargeting and packet gaps

When prediction is enabled use Δ=max(0,manager current time−sync), advance client game time by Δ and reset sync. Visit position links before rotations, saving next before callbacks. For each channel let used=min(remaining,Δ) and t=used/remaining. Lerp from current pose to saved position or call quat_Slerp toward saved rotation.

The inline helper in recon/libs/lt1quat/quat_lt1.h negates the target if the quaternion dot is negative. With c = absolute dot, if 1−c >0.00001 use sine weights sin((1−t)ω)/sin(ω) and sin(tω)/sin(ω), ω=acos(c). Otherwise blend with weights 1−t and t, without renormalizing. Invoke the shell callback with false, then force move or rotate.

Subtract used. On expiry copy actual pose back, zero time and unlink. A new packet restarts from current pose. In a gap this path holds after completion without extrapolation, error-distance threshold or local input replay. The named quaternion helper has a separate strict server body. Client evidence is the pd_Update call site.

- C `recon/engine/units/engine_avp2/predict.cpp::pd_Update 0x44040`
- C `recon/engine/units/managers/C_Util.cpp::cm_MoveObject 0x26b0` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject 0x2860`
- S `recon/engine/DE/Shared/impl_common.cpp::quat_Slerp 0xf939`

## OpenBlood2 divergences

Paths below are relative to `D:/Prog/OpenBlood2`. Rank reflects expected frequency and severity during play. **Divergent** means a corresponding implementation differs. **Missing** means the specific behavior has no counterpart on the inspected path, even if related features exist. **Equivalent** applies only to the stated scope. Each entry points back to its original rule and evidence. The TSV uses the same order.

### Critical impact

#### 01 · F01 · Server time and object order · divergent

`src/game/session.cpp::GameSession::step_impl` · `src/engine/objects.cpp::Objects::advance` · `src/game/server_physics.cpp::ServerAdapter::advance_physics`

The session advances objects as a group before physics, then projectiles and models. Physics skips zero time, rejects catch-up over 0.5 s for eligible moving bodies and uses ceil(seconds × 120) equal steps. It excludes client movers, projectiles, containers and several other types. This changes contact order and game speed at extreme frame rates.

**Suggested fix** — Port the clock section of CServerMgr::Update and interleave PreUpdateObjects and FullObjectUpdate per object. Feed the resulting dt once to F04–F09 and preserve separate game-owned updates where appropriate.

#### 02 · F05 · Displacement and velocity without drag · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject` · `src/game/original/MoveMgr.cpp::CMoveMgr::Update`

Body and local-player paths use 0.5 × a × dt². Other server objects update velocity first and use the new velocity × dt. The server also commits container velocity before integration. Player Update caps elapsed time at 0.1 s and subdivides at 120 Hz. Both choices alter distance even with the same final free-fall speed.

**Suggested fix** — Share CalcMotion between server and client. Preserve its temporary order and object-versus-working references. Apply F01 on the server and caller dt on the client.

#### 03 · M03 · Order of object and world placement · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_physics.cpp::ServerAdapter::sweep_scene` · `src/client/collision.cpp::ClientCollisionWorld::predict`

Solid motion takes the nearest combined world/object sweep, with the primary world always queried by sweep_scene. Non-solids only query the primary world with GRAVITY and without GOTHRUWORLD. Separate sensor sweeps end at the reached point. This changes wall passage and which triggers see a move.

**Suggested fix** — Port MoveObject and CollideAgainstWorld as two ordered stages shared with client physics. Apply the distinct per-call and per-object world bypasses.

#### 04 · K02 · Stair height and climb · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/client/collision.cpp::ClientCollisionWorld::predict`

Both solvers gate on SOLID, STAIRSTEP, sliding enabled, v.y ≤0.01 and target.y ≤start.y+0.001. After a wall-like hit with |n.y| <0.5 and horizontal travel >0.0001 they lift 0.5H+0.002, sweep across and down to start.y−0.02, requiring landing n.y ≥0.5 and rise in (0.001,0.5H+0.001]. On the server head_skin lowers the center and reduces the half-height by 0.005 each for solid stair bodies with H >0.01.

**Suggested fix** — Port the client StairStepCollide2, SetupAxisAlignedBox and both CollideWithWorld slices. Check n.y exactly 0.3 and 0.9, diagonal steps and low ceilings.

#### 05 · B01 · Standing state and ground queries · divergent

`src/game/server_physics.cpp::ServerAdapter::movement_state` · `src/client/collision.cpp::ClientCollisionWorld::support` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject`

Server and client probe down 0.02 with a shortened box, require a non-interior hit, normal.y >0 and v·n ≤0.01. Ordinary server motion records grounded at >0.7, player motion uses ≥0.5. Probes can lose a rider or discover support that the previous move never established.

**Suggested fix** — Port SetObjectStanding, both detach helpers and GetStandingOn. Use the resulting node or box for CalcMotion. Leave gameplay-specific slope thresholds to callers.

### High impact

#### 06 · M07 · Nonblocking contacts and container links · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_containers.cpp::ServerAdapter::affect_containers` · `src/engine/objects.cpp::Objects::engine_message`

Reached-path contacts are deduplicated by slot and dispatched after committing position, mover first. Containers are skipped by the sensor loop and found independently. Objects::engine_message also gates touch by activity.

**Suggested fix** — Port DoNonsolidCollision and the server link hooks. Dispatch immediately with the correct participant order before adding links.

#### 07 · K05 · Wall sliding and corners · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/client/collision.cpp::ClientCollisionWorld::predict`

The sweep solver separates at impact by 0.001 plus allowed overlap and projects the remaining fraction onto the plane. NOSLIDING breaks at that separated point. It lacks a persistent plane set with repeated corner fitting.

**Suggested fix** — Port MoveToFrontside, AddAndPushAway and FitIntoPushawayPlanes. Use the no-slide expression in the client ClipBoxIntoTree2 context, retaining the server uncertainty.

#### 08 · K07 · World impulse, force cutoff and timing · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/engine/objects.cpp::Objects::engine_message`

The adapter has a related 0.01 mass scale, drops negative normal velocity to zero and batches contacts by object slot. It requires the notify flag and omits the per-body ignore-limit test and residual. Callback changes are folded into the result later.

**Suggested fix** — Port CalculateCollisionResponse, DoObjectCollisionResponse and the CollideAgainstWorld epilogue. Test the default cutoff, zero override and a callback that writes velocity.

#### 09 · B03 · Brush translation and crush callback · divergent

`src/game/server_movers.cpp::ServerAdapter::MoveWorldModel` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_world_bodies.cpp::ServerAdapter::plan_world_body`

MoveWorldModel uses reverse sweeps, displaces non-riders by remaining travel plus 0.002 along contact normal and rejects obstructions before committing the group. A blocked plan sends no movement contact. This differs even when the unobstructed door path is correct.

**Suggested fix** — Port DoSolidWMCollision in both orientations, preserving recursive moves, overlap tolerances and the MID_CRUSH hook. See B06 for the missing event.

#### 10 · W02 · Water and overlapping volume physics · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/server_containers.cpp::ServerAdapter::affect_containers` · `src/game/original/VolumeBrush.cpp::VolumeBrush::UpdatePhysics` · `src/game/original/MoveMgr.cpp::CMoveMgr::UpdateInLiquid`

Every server substep rescans overlaps, calls handlers and commits working velocity. VolumeBrush::UpdatePhysics for visible non-player physics scales v and a by 1−viscosity when positive, can replace gravity and adds current × seconds. Repeating this changes drag. Player swimming has a separate UpdateInLiquid path.

**Suggested fix** — Port GetPhysicsVector around the existing game handler. Pass the full mutable flags and one frame payload in link order. Test two overlapping volumes, one canceling gravity and one changing velocity.

#### 11 · C01 · Client physics entry points · divergent

`src/game/original/MoveMgr.cpp::CMoveMgr::Update` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject` · `src/game/local_movement.cpp::LocalMovement::advance` · `src/game/local_movement.cpp::LocalMovement::predict` · `src/client/replica_movement.cpp::ReplicaMovement::advance` · `src/client/collision.cpp::ClientCollisionWorld::predict`

CMoveMgr computes displacement itself and submits position and velocity through LocalMovement or ReplicaMovement. The local path can verify via prediction and the replica calls ClientCollisionWorld::predict. There is no equivalent independent sleeping offset API.

**Suggested fix** — Expose Eng_CPhysicsLT::UpdateMovement and MoveObject as separate operations. Share F04–F08 and keep any gameplay input stepping outside them.

#### 12 · F06 · Tangent steering and normal speed · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject`

The server uses a support probe with n.y ≥0.5 and removes inward acceleration, with no equal-magnitude tangent steering, −10 clamp or unit-speed cutoff. Local motion projects gravity but lacks these engine velocity gates.

**Suggested fix** — Port the supported branch of CalcMotion including the cross-product order, then use its friction decision in F08.

#### 13 · F07 · Gravity on slopes · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject`

Server body code removes inward components of combined acceleration on qualifying supports. The local mover projects inward gravity when grounded, without the original speed and slope tests.

**Suggested fix** — Use CalcMotion with F02 and F06. Test slopes on either side of n.y = 0.7071 and a zero-speed start.

#### 14 · F08 · Analytic ground friction · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject`

The body path has algebraically similar exponential terms but different activation, input acceleration, defaults, substeps and a final threshold. The local integrator has no corresponding analytic branch.

**Suggested fix** — Port the friction branch with its gate and arithmetic order. Keep game-side drag separate.

#### 15 · K08 · Two-body impulse and message payload · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/engine/objects.cpp::Objects::engine_message` · `src/client/collision.cpp::ClientCollisionWorld::predict`

Server contacts can use a negative reciprocal force but are batched by slot, computed only for inward non-start-solid hits and lack independent force gates, both stop vectors and priority-conditioned velocity changes on both participants. Client prediction computes a pose without that shell callback.

**Suggested fix** — Port the client DoInterObjectCollisionResponse and both DoTouchNotify implementations. Test reversed priorities and callbacks reading the active collision.

#### 16 · M06 · Long moves through thin objects · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/engine/collision.cpp::sweep_box` · `src/client/collision.cpp::ClientCollisionWorld::predict`

Continuous expanded-shape sweeps, including separate sensor sweeps over reached legs, do not use center-plane samples or that retry loop.

**Suggested fix** — Port the server CheckIntersectOnMovement. Keep client attribution provisional until the client body matches.

#### 17 · Q03 · Two BSP line walks · divergent

`src/game/server_weapons.cpp::ServerAdapter::IntersectSegment` · `src/client/segment.cpp::ClientCollisionWorld::intersect` · `src/engine/collision.cpp::CollisionWorld::sweep`

Both APIs use a zero-extent collision sweep over triangles. They do not switch BSP algorithms based on the polygon request. Coplanar rays and reverse crossings therefore need separate parity tests.

**Suggested fix** — Port both line routines, InsideConvex and the two i_FindIntersections variants. Keep the helper-oriented plane distinct from the final node plane.

#### 18 · B02 · Rider translation and support restoration · divergent

`src/game/server_movers.cpp::ServerAdapter::MoveWorldModel` · `src/game/server_world_bodies.cpp::ServerAdapter::plan_world_body` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion`

The mover infers riders from GetMovementState and plans up to 64 displaced bodies before commit. Ordinary movement lacks reverse standing lists and the old-support retest.

**Suggested fix** — Port the rider phases of MoveObject with explicit links and safe scratch storage. Check elevators moving down and teleports with a passenger.

#### 19 · B06 · Delivery of crushing and collision context · missing

`src/game/server_movers.cpp::ServerAdapter::MoveWorldModel` · `src/game/server_rotation.cpp::ServerAdapter::RotateWorldModel` · `src/game/server_physics.cpp::ServerAdapter::GetContactNormal` · `src/engine/objects.cpp::Objects::engine_message`

MID_CRUSH exists as a constant but the examined adapter movement and rotation paths have no corresponding dispatch. A retained contact normal is insufficient for the scoped collision query.

**Suggested fix** — Wire DoCrush into residual-overlap paths and expose si_GetLastCollision over the nested context. Do not invent damage in the solver.

#### 20 · M01 · Server placement and teleport · divergent

`src/game/server_physics.cpp::ServerAdapter::MoveObject` · `src/game/server_physics.cpp::ServerAdapter::initialize_physics_services`

MoveObject rejects missing collision data, attached objects, recursion and unsupported types. It routes world models and dynamic bodies separately. The TeleportObject lambda writes the position, clears contact data, can change pose revision and rejects world models and containers. It misses destination contact and rider work.

**Suggested fix** — Port FullMoveObject and the two server entry policies into the adapter, using M02–M04 for both calls.

#### 21 · M09 · Recursive box pushes and crushing · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_world_bodies.cpp::ServerAdapter::plan_world_body` · `src/game/server_world_bodies.cpp::ServerAdapter::commit_world_body`

Ordinary actors can plan a push on selected pushable world/model bodies for almost horizontal contact (|normal.y| <0.01) with higher priority and clearance. It commits a plan or treats the obstacle as blocking. No equivalent general recursive crush branch exists.

**Suggested fix** — Port ShouldPushObject, MoveState::Inherit, DoSolidBBoxCollision and DoCrush. Keep the second response if penetration persists.

#### 22 · M08 · Smallest box separation and sliding · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_world_bodies.cpp::ServerAdapter::plan_world_body`

The adapter separates along the earliest sweep normal by 0.001 plus allowed penetration, projects remaining travel and breaks on NOSLIDING. It derives ground via a probe.

**Suggested fix** — Port GetSmallestPushaway and both branches of DoSolidBBoxCollision. Preserve axis ties and explicit support creation.

#### 23 · F09 · Per-frame commit and removal · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/server_physics.cpp::ServerAdapter::outside_world`

The adapter skips exactly unchanged destinations, retains ordinary acceleration across substeps and frames, tests outside at bounds expanded by 100 and can hold a non-returning body there. Some penetration failures disable gravity. These change persistent thrust and despawn times.

**Suggested fix** — Port UpdateObject after CalcMotion. Clear one-frame acceleration, compare actual movement and use unpadded removal bounds.

#### 24 · M10 · Changing dimensions under obstruction · divergent

`src/game/server_physics.cpp::ServerAdapter::ResizeObject` · `src/client/collision.cpp::ClientCollisionWorld::resize`

ResizeObject shifts gravity/player centers to preserve feet and tests a stationary skinned box, rejecting the entire change if blocked. The client also has its own resize query.

**Suggested fix** — Port ChangeObjectDimensions and GrowDim with partial growth and the original movement callbacks.

#### 25 · K04 · Penetration recovery and side order · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/engine/collision.cpp::CollisionWorld::sweep`

The adapter tolerates penetration up to 0.01, uses Leave or LeaveOrSlide policies, can pass a starting brush and has actor-specific escape code. Unresolved starting penetration can be an error.

**Suggested fix** — Port ClipBoxIntoTree2, including delayed response for already-straddling endpoints. Reproduce start-solid cases before removing adapter exceptions.

#### 26 · C05 · Incoming movement and snap policy · divergent

`src/client/network_state.cpp::NetworkWorldReceiver::receive` · `src/client/network_state.cpp::NetworkWorldReceiver::sample` · `src/client/replica_movement.cpp::ReplicaMovement::force_position` · `src/client/network_movement.cpp::NetworkMovement::receive`

World states use generation, revision, sequence and sample history. Local force-position resets prediction separately. These do not implement two independently replaceable position and rotation queues with those snap flags and callbacks.

**Suggested fix** — Map incoming flags to pd_OnObjectMove and pd_OnObjectRotate. Keep local acknowledgment replay separate from remote pose smoothing.

#### 27 · C06 · Interpolation, retargeting and packet gaps · divergent

`src/client/network_state.cpp::NetworkWorldReceiver::receive` · `src/client/network_state.cpp::NetworkWorldReceiver::sample` · `src/client/network_client.cpp::NetworkClient::update` · `src/client/network_movement.cpp::NetworkMovement::receive`

Receiver keeps up to eight samples, replaces equal timestamps, brackets presentation time or holds an endpoint, uses normalized sign-adjusted linear quaternion mixing and skips the predicted owner and its children. The local acknowledgment path restores accepted state and replays frames and impulses. The remote presentation trajectory differs even on perfect delivery.

**Suggested fix** — Port pd_Update with independent remaining times and original quaternion interpolation. Test half-window retarget, a missing packet, a snap and a backward clock.

#### 28 · Q02 · Segment object eligibility and filtering · divergent

`src/game/server_weapons.cpp::ServerAdapter::IntersectSegment` · `src/game/server_weapons.cpp::segment_excludes` · `src/client/segment.cpp::ClientCollisionWorld::intersect` · `src/client/effect_queries.cpp::ClientEffectQueries::effect_world_segment`

Both sides scan snapshot/frame objects. SolidOnly is the server default, SolidOrRayHit and All are selectable. Named filters and ignored IDs replace the ordered arbitrary callback. The client also offers a primary-only helper. Invalid tiny segments are rejected before normalization.

**Suggested fix** — Port i_IntersectSegment, node callbacks, i_QuickSphereTest and i_HandlePossibleIntersection. Express existing named filters through the query callback and preserve the world-only option.

### Medium impact

#### 29 · Q04 · Ray entry into ordinary boxes · divergent

`src/engine/collision.cpp::sweep_box` · `src/game/server_weapons.cpp::ServerAdapter::IntersectSegment` · `src/client/segment.cpp::ClientCollisionWorld::intersect`

The slab sweep supplies its actual separating axis. IncludeInterior can retain start-solid hits. All or SkipInterior suppresses them. It does not reproduce the fixed-X plane.

**Suggested fix** — Use i_BoundingBoxTest specifically for segment queries. Add a downward center hit and an exact edge hit as regression cases.

#### 30 · F04 · Sleep and input cleanup · divergent

`src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject`

The server skips an exact all-zero non-gravity state outside containers and has a post-decay small-speed check for selected bodies. The player path zeros horizontal speed below 0.1 with zero horizontal input. Neither reproduces these independent squared thresholds or sleep state.

**Suggested fix** — Port GetPhysicsVector and the CalcMotion entry tests. Exercise an idle unsupported object and a supported object with speed 0.3.

#### 31 · B04 · Rotating doors and platforms · divergent

`src/game/server_rotation.cpp::ServerAdapter::RotateWorldModel`

Rotation subdivides estimated travel into ceil(travel/0.5) steps with padding, limits travel to 256 and triangle steps to 262144. Planned paths can block the transaction, with a special single-player rotating door push. No final-transform radial search or equivalent crush follows.

**Suggested fix** — Port RotateWorldModel, SetupWorldModelDims and MaybeCollideWorldModel. Reproduce the temporary velocity window and rider bias. Guard malformed geometry without treating a numerical limit as an original rule.

#### 32 · K06 · Point collision mode · missing

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/engine/collision.cpp::CollisionWorld::sweep`

The flag is declared in src/game/legacy/basedefs_de.h but this movement path uses dimensions and lacks that double line test. Special projectile handling is separate.

**Suggested fix** — Add the client DoPointCollision branch before box setup and implement both Q03 walks.

#### 33 · M02 · Fast paths and nesting · divergent

`src/game/server_physics.cpp::ServerAdapter::MoveObject` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion`

The global moving_ guard rejects nested moves, including other bodies. No matching optimization mask, contextual collision stack or small-distance gate precedes ordinary sweeps.

**Suggested fix** — Port MoveObject entry and unwind with a per-body moving bit and a scoped collision context. Restore it across nested callbacks.

#### 34 · C02 · Client custom push lists · missing

`src/client/collision.cpp::ClientCollisionWorld::predict` · `src/client/collision.cpp::ClientCollisionWorld::push` · `src/client/replica_movement.cpp::ReplicaMovement::advance`

Prediction chooses priority 50 standing or 40 otherwise and may push a dynamic pushable blocker on a near-horizontal impact. No matching include-only list pair or main-world bypass is exposed.

**Suggested fix** — Port the two Eng_CPhysicsLT push methods and CMoveAbstract policies. Restrict explicit push scope to that call.

#### 35 · W01 · Membership and link queries · missing

`src/game/server_containers.cpp::ServerAdapter::GetContainers` · `src/engine/objects.cpp::Objects::container_snapshot` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion`

GetContainers enumerates live shapes, tests bounds overlap and separately checks the head. It reports a total and a bounded info array. It has no movement-owned bidirectional membership or equivalent inverse list on this path.

**Suggested fix** — Port the interlink operations and both enumeration routines. Test overlap followed by a sub-threshold move and a teleport out.

#### 36 · Q01 · CastRay reach and minimum direction · divergent

`src/game/server_sprites.cpp::ServerAdapter::CastRay` · `src/client/effect_queries.cpp::bound_collision_ray` · `src/client/effect_queries.cpp::ClientEffectQueries::effect_world_ray`

The shared helper rejects lengths <1e−8 and extends to the first ±10⁷ coordinate boundary. The server and client world-ray helper therefore reach well past the original cutoff in ordinary scenes.

**Suggested fix** — Port si_CastRay and ci_CastRay endpoint calculation before calling the appropriate segment routine. Test directions of lengths 0.000009 and 0.00001.

#### 37 · M04 · Object candidate order and limits · divergent

`src/game/server_physics.cpp::ServerAdapter::sweep_scene` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/client/collision.cpp::ClientCollisionWorld::sweep`

Snapshot or frame iteration selects earliest sweep fraction and uses attachment, owner and extra exclusions. The four-pass server loop lacks the original candidate cap, reverse restart and repeat rule. Client filtering checks SOLID but lacks the explicit CLIENTNONSOLID test here.

**Suggested fix** — Port FindObjectsInMovement, GetMovementBox and CollideAgainstObjects with deterministic per-side ordering.

#### 38 · M05 · Short moves and model overlap · divergent

`src/game/server_physics.cpp::ServerAdapter::sweep_scene` · `src/engine/world_model.cpp::sweep_object` · `src/engine/shape_collision.cpp::sweep_shape`

sweep_shape chooses a box or local shape sweep and sweep_scene compares fractional hits. No destination-only branch with those BSP samples and sphere status gates exists.

**Suggested fix** — Port MaybeCollide, DoObjectsIntersect and DoesBoxIntersectBSP. Test face equality, an enclosed box and a thin brush.

#### 39 · K01 · World solver entry and termination · divergent

`src/engine/collision.cpp::CollisionWorld::sweep` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/client/collision.cpp::ClientCollisionWorld::predict`

Triangle hierarchy sweeps query the path, with four response iterations on the server and four plus model passes on the client. A blocked start can return an error. No matching PBlock pass or 40-hit rollback exists.

**Suggested fix** — Port CollideWithWorld and SetupBox with the original physics block representation, retaining explicit handling for malformed data.

#### 40 · K03 · Plane classification and polygon acceptance · divergent

`src/engine/collision.cpp::CollisionWorld::build` · `src/engine/collision.cpp::CollisionWorld::sweep`

CollisionWorld::build checks the same surface bit but triangulates polygon fans. Swept triangle tests have different edge and seam behavior from ordered six-plane polygon clipping.

**Suggested fix** — Port the Classify functions and ClipPolyIntoBox. Keep source polygons and planes available alongside render triangles.

#### 41 · F03 · Initial physical properties and wake-up · divergent

`src/game/server_physics.cpp::ServerAdapter::SetVelocity` · `src/game/server_physics.cpp::ServerAdapter::SetAcceleration` · `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter` · `src/game/server_world_bodies.cpp::ServerAdapter::ConfigureWorldBody` · `src/game/server_world_bodies.cpp::ServerAdapter::SetBlockingPriority` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion`

ObjectRecord in src/engine/objects.h starts with priority 0 but WorldBodyProperties in src/game/mover_messages.h defaults to mass 100 and friction 7. The contact code uses mass 1 outside character, world and model bodies. Valid vector setters overwrite even tiny changes. Flag setters restrict physical children, containers and dynamic bodies. No equivalent per-object force cutoff appears on the contact path.

**Suggested fix** — Initialize the compatibility record from om_CreateObject before class overrides, port the setters and keep the wake bit independent of activity.

#### 42 · Q05 · Deferred world-model rays · divergent

`src/engine/world_model.cpp::sweep_object` · `src/engine/shape_collision.cpp::sweep_shape` · `src/game/server_weapons.cpp::ServerAdapter::IntersectSegment` · `src/client/segment.cpp::ClientCollisionWorld::intersect`

sweep_shape can substitute a box for BOXPHYSICS, otherwise subtracts shape offset and sweeps local geometry. Objects compete immediately. There is no deferred BSP queue or equivalent plane distance in SegmentHit.

**Suggested fix** — Port i_TestWorldModels after primary traversal with the exact plane calculation and a fresh deferred list per query.

#### 43 · Q06 · Tie-breaking and returned fields · divergent

`src/game/server_weapons.cpp::ServerAdapter::IntersectSegment` · `src/client/segment.cpp::ClientCollisionWorld::intersect`

Both start with world and replace only on strictly smaller fraction, so ties favor world. Results include triangle polygon and texture flags, a fraction and an empty primary object ID. Output is cleared up front.

**Suggested fix** — Port the selection and result packing at the end of i_IntersectSegment. Keep adapter-only fraction separate from legacy fields.

### Low impact

#### 44 · C04 · Prediction clock and dispatch · divergent

`src/client/network_client.cpp::NetworkClient::update` · `src/client/network_state.cpp::NetworkWorldReceiver::receive` · `src/client/network_movement.cpp::NetworkMovement::receive`

NetworkClient::update uses mapped time minus a fixed 0.1 s delay from src/client/network_clock.h for remote presentation. NetworkMovement handles local acknowledgments and replay independently. These clocks do not follow the original per-object period.

**Suggested fix** — Port the timing parts of DoLoadWorld, ReadEndPacket and pd_InitialServerUpdate. Expose the prediction toggle and use the actual configured rate.

#### 45 · C03 · Client pose relocation · divergent

`src/client/world.cpp::ClientWorld::apply` · `src/client/network_state.cpp::NetworkWorldReceiver::sample` · `src/client/collision.cpp::ClientCollisionWorld::apply`

ClientWorld::apply installs validated frames. NetworkWorldReceiver::sample builds presentation frames and ClientCollisionWorld::apply manages separate collision frames. There is no matching per-object force/threshold/type-center BSP path.

**Suggested fix** — Implement cm_MoveObject and cm_RotateObject as pose updates separate from physical placement and call them after prediction callbacks.

#### 46 · W03 · Point-in-container queries · divergent

`src/game/server_containers.cpp::ServerAdapter::GetPointContainerCode` · `src/game/server_containers.cpp::ServerAdapter::GetContainers`

The adapter scans container_snapshot with shape contains and returns a first code or head record with visibility handling. It lacks the original branch order, result list and flag side effect.

**Suggested fix** — Port both _RecurseAndFindContainers walks with validated buffers. Keep visibility and liquid selection in callers.

#### 47 · B05 · Attachment relocation · divergent

`src/engine/attachments.cpp::Objects::refresh_attachment` · `src/engine/attachments.cpp::Objects::refresh_attachments` · `src/game/server_physics.cpp::ServerAdapter::MoveObject`

Attachment refresh resolves optional model nodes, rotates offsets and writes position and composed rotation directly. The ordinary adapter rejects movement on attached children.

**Suggested fix** — Implement SMoveAbstract::MoveAttachments as a separate server placement hook. Preserve node transforms for presentation where separately required.

### Equivalent within scope

#### F02 · Global gravity vector · equivalent

`src/game/server_adapter.cpp::ServerAdapter::SetGlobalForce` · `src/game/server_adapter.cpp::ServerAdapter::GetGlobalForce`

The gravity field in src/game/server_adapter.h starts at (0,−2000,0) and the adapter stores and returns finite vectors unchanged. Equivalence here covers the server default and valid-value round trip only.

**Keep** — Keep the public value. Use the original derived direction and ratio when implementing F06–F07.

## Suggested parity checks

These expectations are derived from the rules above. They have not been run. Keep game-side tuning fixed, capture state before and after each call, and log callback order and active collision fields. Evaluate the marked non-strict branches separately by image.

| Rules | Controlled input | Expected observation |
|---|---|---|
| F01, F05 | Normal active server frame. Start a fresh unsupported gravity body at rest with default force. Supply 5 ms, 50 ms and 300 ms in independent trials. | Effective dt is 0.01, 0.05 and 0.2. Before contact, ΔY is −0.05, −1.25 and −20. Final vertical velocity is −20, −100 and −400. |
| F04, F08 | Flat support, zero input, gravity enabled, horizontal speeds 1 and 2, k=5, dt=0.1. | Speed 1 reaches the tangent cutoff. At 2 the drag branch gives horizontal speed 2 exp(−0.5) and travel 2(1−exp(−0.5))/5 before contact. |
| M01, M03, M07 | Teleport a solid to overlap a non-solid sensor. Both request touches. Put a second sensor only along the path. | The endpoint sensor receives zero-force touch before the mover. No swept-path touch on the intervening sensor. |
| K02, B01 | H=36, horizontal travel over a flat top with zero upward speed. Compare a top 17 units above the feet with one at 19. | The lower band is 18 units high. With no other intersections, only the 17-unit top enters that band. Check support node immediately after placement. |
| K07 | Single horizontal floor, no stairs, incoming vertical speed −100, mass 30, notify enabled. | Force magnitude 30 is below the default 1000 threshold. A limit of 30 admits the callback, with stop Y of 99.95 and post-response Y near −0.05 if velocity is untouched. |
| B02, B03, B06 | Raise a solid model under a rider and separately push a lower-priority solid into an immovable wall. | Log rider travel in the first case. In the second, check residual inset overlap before expecting MID_CRUSH and record the actual brush endpoint. |
| W01, W02 | Two linked volumes modify the same awake non-container during a 50 ms server frame. | One dispatch per qualifying link. The second sees the first's edits. A sleep result still leaves physics armed. |
| Q01, Q04, Q06 | Cast vertically down through the center of an ordinary box with min.x=3. Place a coincident primary hit. | A valid object hit from above returns normal (+1,0,0) and distance 3. The object wins an exact squared-distance tie. |
| C04–C06 | Enable prediction, use a 0.1 s server period, then move from X=0 to X=10 without teleport. | After 0.055 s X is approximately 5. Retarget to 15 at that point and advance another 0.055 s for X near 10. Let the timer expire and verify hold at 15. |
