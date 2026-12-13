# Server object lifecycle and message dispatch

**47 rules · 36 divergent · 7 missing · 4 equivalent within scope**

The highest-impact change is to run one object through animation, its update and physics before visiting the next object. Keep a pending object allocated until the client-state and change-list work is complete. These two boundaries determine which scripts see a move, which messages still arrive and when references become invalid. See F02–F05 and R01–R03.

## Reading the evidence

This is a static comparison of the supplied checkouts. Each rule lists the defining source and hexadecimal image-relative address from `recon/state/Server.dll.tsv`. Each listed server body is `EXACT_MATCH`. Inline definitions use their header paths, even when several compilation units emit the same symbol. The proof is of the engine’s call and arguments up to the callback boundary. The game DLL is outside this ledger. **NON-STRICT** marks the released game code in C02, M07, M09 and R07, and the client-only evidence in M04. Those parts are unverified on the server. No behavior was inferred from a missing return-value check in an unrelated version.

OCS means ObjectCreateStruct. Time and delays are in seconds unless marked ms. Message notation gives the numeric ID, data pointer and float argument after the receiving script. See `recon/libs/appheaders/serverobj_de.h` lines 54–133 for IDs, reasons and class flags, `basedefs_de.h` lines 188–234 in that directory for the force list and OCS, and `dlink.h` lines 67–114 for insertion after the supplied node. Names and impact rankings are analytical descriptions. The results describe code paths, not measured frequencies. In particular the runtime AutoDeactivate setting is an input. No live configuration was assumed.

| Entry | PRECREATE | INITIALUPDATE | Property visibility |
| --- | --- | --- | --- |
| Runtime C03 | caller OCS, 0 | same pointer, 0 | No new list |
| World C05 | local OCS, 1 | same pointer, 1 | Through add unless a nested call replaces it |
| String C04 | caller OCS, 2 | same pointer, 2 | Cleared before add |
| Restore C12 | local OCS, 3 | same pointer, 3 | Saved fields, then a later LOADOBJECT pass |
| Static and World C06 | skipped | initialized OCS, 0 on successful add | No new list |

### Normal frame at a glance

1. Receive packets and advance clamped game time. Run sounds and the server shell (F01).
2. Walk active nodes, caching next. Check expiry, keys, due update, then motion and contacts for that object (F02–F11, M01–M05).
3. Update client states and merge changes. Drain removal batches to empty. Update eligible clients, including the force-list callback, then remove sounds (R02, N01–N03).

## Creation, class dispatch and restoration

### C01 · Class dispatch and construction

ServerDE binds the lifecycle services below. Class load requires BaseClass and World. Before making the shell, fill each missing constructor, destructor, engine and object callback independently from the nearest ancestor. Allocate from the class bank, clear handle and first aggregate, then call the constructor. Dispatch selects one class callback. A derived class controls whether the base chain runs.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetupServerDE 0x2276e`
- `recon/engine/DE/MiniServ/ClassMgr.cpp::LoadServerBinaries 0x1695`
- `recon/engine/DE/MiniServ/ClassMgr.cpp::SetupClassFunctions 0x18bc`
- `recon/engine/DE/MiniServ/ClassMgr.cpp::SetupClassNullFunctions 0x190f`
- `recon/engine/DE/MiniServ/s_Object.h::sm_AllocateObjectOfClass 0x19ea`

### C02 · Base and aggregate forwarding

**NON-STRICT beyond the class callback.** Released recon/libs/appheaders/cpp_engineobjects_de.h::BaseClass::_EngineMsgFn and _ObjectMsgFn invoke the virtual handler. BaseClass::EngineMessageFn fills an OT_NORMAL type from m_nType during PRECREATE with data. engineobjects.c::bc_EngineMessageFn reads for reasons 1 and 2 in order Name, Pos, Rotation, Flags, Visible, Shadow, RotateableSprite, Chromakey, Solid, Gravity, TouchNotify, Rayhit, Filename, Skin. Successful booleans set or clear individual bits. bc_AddAggregate prepends. Both bc_*MessageFn loops walk the live list newest first, passing owner, aggregate and unchanged arguments including the same read handle. Read next after each call, ignore returns and return 1. Skipping base skips this forwarding. Re-entry can therefore be deliberate.

- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToObject 0x22298`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObject 0x23bb4`

### C03 · Runtime PRECREATE and publication

CreateObject constructs, calls MID_PRECREATE(0, caller OCS pointer, 0.0f) before assigning an engine handle, ignores its return, then tries to add with ID request 0xffff and reason 0. Success returns the script pointer. Failure destructs and frees the class instance and returns null. A zero return alone cannot suppress a spawn. Mutations are visible to the caller.

- `recon/engine/DE/MiniServ/s_Object.h::sm_AllocateObjectOfClass 0x19ea`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObject 0x23bb4`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`
- `recon/engine/include/managers/servermgr_lt1.h::sm_DeleteObjectOfClass 0x23c27`

### C04 · String properties and scope

CreateObjectProps constructs first, replaces global current props with an empty list, then ConParse yields commands. Skip empty commands. Store token zero as name up to 79 bytes and join later tokens by single spaces, stopping before cumulative token length exceeds 100 excluding separators. Prepend PT_STRING entries. Exact strcmp finds the last duplicate. Generic reads retain text, try atof and three floats, and recognize true/false. PRECREATE gets reason 2 even for null text. Ignore return, free and clear the list before adding with reason 2. Plain CreateObject leaves the current list alone. No stack restores an outer list. This affects nested property reads.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObjectProps 0x23c4f`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropGeneric 0x2397e`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObject 0x23bb4`

### C05 · World rows and properties

During world load process rows in stream order. Skip missing classes and direct CF_NORUNTIME. Without LOADWORLD_LOADWORLDOBJECTS require inherited CF_ALWAYSLOAD. Construct eligible instances before reading properties. INIT_OBJECTCREATESTRUCT zeroes the OCS, sets scale (1,1,1) and quaternion spin 1, OT_NORMAL and flags 0. Read typed properties into a prepended list even for skipped rows. PRECREATE and add use reason 1. Release current props after add, so ordinary INITIALUPDATE can still query them. Neither PRECREATE nor add return gates the next row here. Stream error returns DE_INVALIDWORLDFILE from LoadObjects. DoStartWorld does not branch on that result.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`
- `recon/engine/DE/MiniServ/S_Object.cpp::LoadObjects 0x1f35a`
- `recon/engine/units/engine_jupiter/classbind.cpp::cb_IsClassFlagSet 0x15a8`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`

### C06 · Static and world special cases

After shell creation, CreateStaticObjects attempts each CF_STATIC with initialized OCS and reason 0, bypassing PRECREATE. Add still requires change tracking. DoStartWorld loads ordinary rows before CreateTheWorldObject, which constructs World as OT_NORMAL at origin, identity, flags 0, reason 0, also without PRECREATE. Failure ends the world. Reset frame code, game time, frame time and offset after this add. DoRunWorld finishes caching, sets running, calls PostStartWorld and immediately finishes a frame, so startup removals can survive until after PostStartWorld.

- `recon/engine/DE/MiniServ/ClassMgr.cpp::LoadServerBinaries 0x1695`
- `recon/engine/DE/MiniServ/ClassMgr.cpp::CreateStaticObjects 0x193f`
- `recon/engine/DE/MiniServ/S_Object.cpp::CreateTheWorldObject 0x1ec6f`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoRunWorld 0x27ae7`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`

### C07 · Object defaults and final OCS consumption

Consume post-PRECREATE type, reject unsigned types >=10. Copy flags, position, rotation and scale. Initialize user flags 0, RGB 0, alpha 255, no attachments or support, zero velocity and acceleration, friction 5, mass 30, half-dimensions (1,1,1), blocking priority 0, squared force limit 1,000,000 and ID 0xffff. Insert at type-list head before type init. Sprite and particle-system init set white. Container init copies the OCS container-code word. OCS user data is not copied into the generic object user-data pointer here. Server data seeds radius 1, next delay and both deactivation fields from the OCS. These are the starting values before type-specific setup and game edits.

- `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject 0x1aaab`
- `recon/engine/units/objectmgr/objectmgr.cpp::SpriteInit 0x1a482`
- `recon/engine/units/objectmgr/objectmgr.cpp::PSInit 0x1a53e`
- `recon/engine/units/objectmgr/objectmgr.cpp::ContainerInit 0x1a8ae`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`

### C08 · Add sequence and resource failure

Require tracking. Create engine object, bind script handle, make server data, index nonempty name, tie links and prepend to server list. Initialize extra data before ID allocation. Missing registered files try models/default.abc, skins/default.dtx for a nonempty skin, or sprites/default.spr. Failed model or sprite fallback or model decode aborts add. Skin fallback failure alone does not. Model tracker starts at animation 0 with callbacks and instance user data. World models and containers require named geometry, use BSP world translation and half the bounds span. On server-data failure destroy the object. On extra-data or ID failure destroy server data then object. No INITIALUPDATE on failure.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`
- `recon/engine/units/managers/server_extradata.cpp::sm_InitExtraData 0x20357`
- `recon/engine/units/managers/server_extradata.cpp::se_InitModel 0x20058`
- `recon/engine/units/managers/server_extradata.cpp::se_InitSprite 0x20187`
- `recon/engine/units/managers/server_extradata.cpp::se_InitWorldModel 0x2022a`
- `recon/engine/units/managers/server_extradata.cpp::se_InitContainer 0x20342`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_DestroyObject 0x1acd2`

### C09 · Identity allocation and reuse

For 0xffff take the first unblocked free ID or create one if none is available. For a requested ID grow if necessary and require it on the free list. Blocked is bit 30. The matched growth check rejects allocated count + 1 >= 0xffff0fff. Do not infer the effective capacity from that check alone. Clear blocked bit, move to allocated head, grow client info and clear per-client change and sound flags. Publish INWORLD and APPLYPHYSICS, a 16-bit object ID and typed map record, then bind the script to server data. Free pushes the ID to the free-list head. Old ID-based relationships can therefore resolve differently after reuse.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AllocateID 0x25d71`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FreeID 0x25eb6`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateNewID 0x27ff8`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`

### C10 · BSP insertion and INITIALUPDATE

Rotate a world model initially and update BSP membership before MID_INITIALUPDATE(1, same OCS pointer, same float reason 0/1/2/3). A world and a non-optimizable object are needed to insert. Without SFX, either FORCEOPTIMIZEOBJECT or absence of all VISIBLE, SOLID, TOUCH_NOTIFY, RAYHIT, FORCECLIENTUPDATE and GOTHRUWORLD permits omission. Ignore callback return. Compute initial change bits only afterwards and publish the output even after a queued self-removal. Edits to OCS here do not recopy engine state.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`
- `recon/engine/DE/Shared/MoveObject.cpp::InitialWorldModelRotate 0x15eb3`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_UpdateInBspStatus 0x1ed47`
- `recon/engine/DE/MiniServ/s_Object.h::CanOptimizeObject 0x1ed95`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObject 0x23bb4`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObjectProps 0x23c4f`
- `recon/engine/DE/MiniServ/S_Object.cpp::LoadObjects 0x1f35a`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_CreateNextObject 0xd89b`

### C11 · Initial change flags

Begin with NEWOBJECT and TELEPORT. Add SNAPROTATION for nonidentity, FLAGS for client-mask flags or user flags, SCALE for nonunit scale, RENDERINFO for color differing from white opaque on sprites or black opaque otherwise, MODELINFO for models, ATTACHMENTS for a nonempty list or hidden model nodes. SetObjectChangeFlags requires INWORLD and a mapped object. On first change with tracking and world, prepend once, then OR the mask. Initialization edits therefore affect first client state.

- `recon/engine/DE/MiniServ/S_Object.cpp::sm_GetNewObjectChangeFlags 0x1edbd`
- `recon/engine/include/managers/servermgr_lt1.h::SetObjectChangeFlags 0x1f0ad`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`

### C12 · Restore messages and relationship pass

Read saved next delay into OCS. Construct, PRECREATE and add with reason 3 and fresh ID. INITIALUPDATE precedes application of remaining saved fields, including restoring the inactive mask after dimensions. Create all records before replaying MID_LOADOBJECT(7, message, float(dwParam)) in order. Only then restore attachments followed by typed interlinks for each object in sequence. Invalid serialized endpoint index aborts that pass. Load callbacks cannot assume saved relations already exist.

- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreObjects 0xd4b2`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_CreateNextObject 0xd89b`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreNextObject 0xdedc`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreAttachments 0xe05f`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreInterlinks 0xe128`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`

## Frame clock, scheduling and physics

### F01 · Server clock and shell phase

Add time offset to curTime, compute true seconds since last call and store last time. Update networking and process incoming packets first. Packet error returns false. In a running, active, unpaused world the server computes FPS target steps but overwrites the scaled delta with true delta clamped to [0.01, 0.2] seconds. Advance game time once before simulation. Normally run one iteration of sounds, demo handling, shell Update(dt), PreUpdateObjects, increment frame code and clear true delta. Timed demo playback can supply another iteration count. Playback exhaustion may return early. GetTime and GetFrameTime expose game time and frame delta. Paused/nonactive calls skip simulation, update client states and still finish the frame and remove sounds.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b`
- `recon/engine/DE/MiniServ/S_Net.cpp::ProcessIncomingPackets 0x1e854`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetTime 0x23e1e`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetFrameTime 0x23e2a`

### F02 · Live active list and insertion order

On every simulation iteration, start at list head, cache next before work, break at the first inactive-mask record, skip non-INWORLD records. Fresh objects and reactivated objects prepend. Changing to any nonzero inactive state moves to tail. Equal mask is a no-op. Shell-created objects can run immediately. Objects created during the walk normally wait until next walk. Relinking the cached next inactive can terminate the walk early, so order affects which actors act.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectStateFlags 0x1f832`

### F03 · One object completes before the next

After the deactivation test, update this object’s model, then countdown and possible MID_UPDATE, then physics even with no update due. Only the due-message path checks INWORLD again before physics. Removal during a key alone does not impose that guard. No activity re-test follows an update that manually sleeps itself. Later objects can see earlier moves and callbacks.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`
- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`
- `recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47`

### F04 · One-shot update callback

A null setter does nothing. A zero delay disables the next callback. On positive countdown crossing to <=0 send one MID_UPDATE(2, null, 0.0f). Never interpret return as a delay or loop to catch up. A callback can rearm itself for a later visit.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetNextUpdate 0x24e8d`
- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`

### F05 · Relative update timer

SetNextUpdate directly overwrites the float seconds field, including negatives. Only a value >0 at this object’s visit loses dt. Leave the nonpositive remainder unless rewritten. Sleeping freezes the count. Setting a short delay on a later unvisited actor can fire it this frame. Writing it on an already visited actor cannot. No automatic wake or catch-up.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetNextUpdate 0x24e8d`
- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`

### F06 · Model-key delivery

For OT_MODEL install ServerStringKeyCallback and advance a playing tracker by integer truncation of dt × 1000 ms per visit. A nonempty type-0 string key with callback reaches the server independently of AT_DOCALLBACKS. If tracker user object exists and FLAG_MODELKEYS is set, parse the string with ConParse and synchronously send MID_MODELSTRINGKEY(5, ArgList pointer, 0) per nonempty command before countdown. The flag is tested before the parse loop. A key may change this visit’s update delay.

- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`
- `recon/engine/DE/Shared/animtracker.cpp::trk_Update 0x1055`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame 0x118b`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey 0x12b2`
- `recon/engine/DE/MiniServ/S_Object.cpp::ServerStringKeyCallback 0x1f2e1`

### F07 · Manual and automatic state

SetObjectState(null) does nothing. 1 selects INACTIVE, 2 INACTIVE_TOUCH, 3 AUTODEACTIVATED only if global AutoDeactivate is enabled, with no positive-period condition. Other values select active. Replace the inactive mask (0x38) and relink on change. GetObjectState(null) returns 1. Manual inactive takes precedence over touch-inactive. All others including auto-only read as 0. Thus a skipped actor can report active.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectState 0x2500c`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectState 0x2504c`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectStateFlags 0x1f832`

### F08 · Deactivation countdown and resets

Before any model or update work, subtract dt only when global AutoDeactivate is enabled, BSP leaf-list data size >0 and timer >0. At <=0 keep manual bits (0x18), add auto bit (0x20), move to inactive tail and skip the entire visit. SetDeactivationTime on non-null writes duration and timer even for nonpositive values, clears auto sleep preserving manual bits and ensures BSP insertion if enabled. A bound AutoDeactivate console callback resets all timers to configured durations, clears auto sleep and reinserts absent objects if enabled. This determines when distant actors stop simulating.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetDeactivationTime 0x24ea3`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ActivateObject 0x28367`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ClearAutoDeactivate 0x2828c`
- `recon/engine/units/managers/s_concommand.cpp::sm_NewVar 0x1da66`

### F09 · Ping and visibility

PingObjects needs a non-null source, global enable, world and source leaf. Visit server BSP nodes using a fresh visit code and a 5,000-pointer scratch buffer. First leaf list is unconditional. Later lists require portal bit 1 and portal predicate. A leaf with zero lists uses all fast nodes. AddServerObjects scans forward, breaking at missing server data or buffer end. No explicit self, manual-state, range or positive-period filter. Every selected record resets to duration + current dt if positive, otherwise duration. Clear only auto sleep, preserving manual bits. The extra frame protects a later visit from consuming the ping immediately.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_PingObjects 0x24f1a`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_PingObjectsFromObject 0x2830a`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_IterateVisList 0x284c9`
- `recon/engine/DE/Common/World/visit_pvs.cpp::VisitPVS 0x2b91f`
- `recon/engine/DE/Common/World/visit_pvs.cpp::AddServerObjects 0x2b8cf`
- `recon/engine/DE/Common/World/visit_pvs.cpp::pv_VisitNode 0x2ba06`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ActivateObject 0x28367`

### F10 · Motion and out-of-bounds removal

Without APPLYPHYSICS return. CalcMotion treats squared speed and acceleration below 0.1 as zero. At rest without gravity or standing under gravity it can clear APPLYPHYSICS. On successful motion clear acceleration. Only if squared displacement >0.001 call FullMoveObject with DETACHSTANDING and MOVESTANDINGONS. Then FLAG_REMOVEIFOUTSIDE compares final origin strictly below any world minimum or above any maximum. Queue removal and return if outside. Otherwise flag position only if still INWORLD and actual squared movement >0.001. Standing still outside is insufficient here.

- `recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47`
- `recon/engine/DE/MiniServ/S_Object.cpp::GetPhysicsVector 0x1f18c`
- `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`
- `recon/engine/units/managers/SMoveAbstract.cpp::FullMoveObject 0x28e08`
- `recon/engine/DE/MiniServ/S_Object.cpp::AddObjectToRemoveList 0x1f677`

### F11 · Container messages

An actual MoveObject breaks old container links before collision. Nonsolid contacts create links from container to occupant after touch. During enabled physics a non-container with any links copies acceleration, velocity, flags and handle into one ContainerPhysics. Cache next link before each call. Every container-type link with OT_CONTAINER owner sends the owner MID_AFFECTPHYSICS(9, same mutable block, 0). CalcMotion uses the resulting fields. Any actual container forces APPLYPHYSICS back on. Overlapping volumes can accumulate effects in link order.

- `recon/engine/DE/MiniServ/S_Object.cpp::GetPhysicsVector 0x1f18c`
- `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::PutObjectInContainer 0x28c79`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::BreakContainerLinks 0x28c91`
- `recon/engine/DE/Shared/MoveObject.cpp::DoNonsolidCollision 0x16ac5`
- `recon/engine/units/engine_avp2/motion.cpp::CalcMotion 0x15373`

## Contact and object messages

### M01 · Touch dispatch and collision context

MoveObject saves the prior collision pointer, installs a zeroed stack record and restores the prior pointer after attachment motion. Rotation also stacks collision context. DoTouchNotify requires a current record, sets stop velocity and touched handle, then sends the main script MID_TOUCHNOTIFY(3, other handle, signed force). It does not reset the polygon or check activity here. GetLastCollision copies plane, other, polygon and stop velocity, returning invalid parameters for null output and error without context. Nested moves must restore the outer hit.

- `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel 0x17dfd`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetLastCollision 0x244f0`

### M02 · Nonsolid contact order

MaybeCollide skips an already moving test object. If any absolute delta exceeds that mover half-dimension, use the swept path. For a qualifying intersection without two SOLID flags, normal translation passes test object first, mover second. Rotating world-model contact passes mover first. Clear plane and polygon, then send zero stop and zero force to each in argument order if its current TOUCH_NOTIFY bit is set. No force threshold or intervening INWORLD test. Create container links afterwards. The first handler can affect the second.

- `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollide 0x16984`
- `recon/engine/DE/Shared/MoveObject.cpp::CheckIntersectOnMovement 0x173b0`
- `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollideWorldModel 0x18120`
- `recon/engine/DE/Shared/MoveObject.cpp::DoNonsolidCollision 0x16ac5`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::PutObjectInContainer 0x28c79`

### M03 · BSP touch threshold and force

SetForceIgnoreLimit stores the square and Get returns its square root. Default limit is 1000. For an inward plane component d = dot(velocity + prior offset, normal) <0, stop = −d × normal. Accumulate force for TOUCH_NOTIFY as stop × 0.01 × mass. Add stop − 0.05 × normal to velocity offset. Last hit plane, object and polygon supply context. In the notifying path with hits, compare squared accumulated force >= squared limit. Send its positive magnitude and total stop offset before applying the offset to velocity. The final threshold test has no second flag check, so limit zero admits even zero force.

- `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject 0x1aaab`
- `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetForceIgnoreLimit 0xece9`
- `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetForceIgnoreLimit 0xec91`
- `recon/engine/units/engine_avp2/collision.cpp::CalculateCollisionResponse 0x3b55`
- `recon/engine/units/engine_avp2/collision.cpp::DoObjectCollisionResponse 0x3a7c`
- `recon/engine/DE/Shared/MoveObject.cpp::CollideAgainstWorld 0x16454`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`

### M04 · Solid box force and sign

The pushed branch calls DoInterObjectCollisionResponse(test,mover), the blocking branch (mover,test). **NON-STRICT on Server.dll for the helper body.** Client.exe EXACT_MATCH recon/engine/units/engine_avp2/collision.cpp::DoInterObjectCollisionResponse 0x14cb0 suggests normal n for first and −n for second, stop_i = −dot(v_i,n_i) × n_i. Force length is magnitude of (stop1 − stop2) × 0.01 × (mass1 + mass2). Each flagged recipient independently compares squared force >= its squared limit. First receives positive, second negative. Then apply inward stop only to each side whose priority <= the other’s. The sign identifies callback side, not always the mover.

- `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoTouchNotify 0x28c05`

### M05 · Crush delivery

Translation pushes only when move-state priority > test priority. After a push, remaining box overlap strictly >0.1 on every axis triggers crush. The world-model translation branches inset the test bounds by 0.1 per face and retest DoObjectsIntersect with tolerance 0.1. Rotating solid world models require initial box overlap >0.01 and BSP contact. Ignore squared rotational shift <0.001. After a successful collision response and move, residual BSP intersection crushes. DoCrush synchronously sends the test object MID_CRUSH(6, crusher handle, 0), independent of TOUCH_NOTIFY. The game decides the consequence.

- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::ShouldPushObject 0x28d5a`
- `recon/engine/DE/Shared/MoveObject.cpp::DoSolidBBoxCollision 0x16f1a`
- `recon/engine/DE/Shared/MoveObject.cpp::DoSolidWMCollision 0x16b65`
- `recon/engine/DE/Shared/MoveObject.cpp::DoBoxesIntersect 0x165b4`
- `recon/engine/DE/Shared/MoveObject.cpp::DoObjectsIntersect 0x16626`
- `recon/engine/DE/Shared/MoveObject.cpp::MaybeCollideWorldModel 0x18120`
- `recon/engine/units/engine_avp2/collision.cpp::DoesBoxIntersectBSP 0x2393`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::DoCrush 0x28c54`

### M06 · Synchronous object transport

StartMessageToObject requires both a script sender and destination. Capture sender handle, receiver and 32-bit ID. EndMessage defaults to guaranteed. EndMessage2 dispatches the object route synchronously then releases the message. SendToObject rejects null destination, resets packet cursor to 1, stores ID and calls exactly one ObjectMessageFn(receiver script, sender handle, ID, same message). Return success independent of callback result. No INWORLD or activity check on this route. A still-allocated pending target can receive a nested message.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartMessageToObject 0x21f38`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage 0x22211`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage2 0x22112`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToObject 0x22298`

### M07 · Trigger payload and REMOVE

**NON-STRICT game convention.** Released assets/blood2src/ObjectDLL/Trigger.cpp::SendTriggerMsgToObject and SendTriggerMsgToObjects plus recon/libs/appheaders/generic_msg_de.h define MID_TRIGGER 1000. For a valid name and message, iterate named results. Case-insensitive REMOVE clears user flags then requests removal instead of sending. Otherwise write one HSTRING and end the object message inline. Relinquish the named list. The engine provides generic transport and removal, with no special trigger queue.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartMessageToObject 0x21f38`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToObject 0x22298`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectUserFlags 0x24d7c`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveObject 0x23e05`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RelinquishList 0x2241b`

### M08 · Named recipient order

Only nonempty names enter the raw 500-bucket name table. Compare bytes including terminator. Hash insertion prepends, find and find-next walk forward, and FindNamedObjects prepends matches again. Thus equal names are delivered oldest insertion first. Exclude GOINGAWAY while building the list, include inactive. Even no matches yield an allocated empty list. This determines multi-target trigger order.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Init 0x25ee3`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_FindNamedObjects 0x22ffc`
- `recon/libs/dhashtable/dhashtable.cpp::hs_CompareKey_Raw 0x8b2d`
- `recon/libs/dhashtable/dhashtable.cpp::hs_AddElement 0x8c05`
- `recon/libs/dhashtable/dhashtable.cpp::hs_FindElement 0x8cf7`
- `recon/libs/dhashtable/dhashtable.cpp::hs_FindNextElement 0x8d61`

### M09 · Class broadcast and enumeration

GetNextObject(null) starts at head, advances forward and stops at inactive or sentinel. GetNextInactiveObject(null) starts at tail, moves backward and stops at active or sentinel. Neither tests INWORLD. **NON-STRICT game convention.** Released Trigger.cpp::SendTriggerMsgToClass walks active then inactive with IsKindOf and sends before obtaining each next handle. State changes during sends can change traversal.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetNextObject 0x24dd6`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetNextInactiveObject 0x24e1d`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectStateFlags 0x1f832`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectClass 0x22e61`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_IsKindOf 0x22eb3`

## Removal, destruction and inter-object links

### R01 · Removal request and pending lifetime

Null is a no-op. Unless removing all or already GOINGAWAY, prepend one queue node, mark GOINGAWAY, remove BSP links and clear INWORLD immediately. No destructor, unlink, child notification, timer reset or ID release yet. Later object visits skip it, named queries exclude it, changes fail. Current callback returns normally. Self-removal in MID_UPDATE skips that visit’s physics. The map, script, list node and direct message route still exist. HandleToObject reads the script from server data and ObjectToHandle reads the script handle. They return null on null input. A key, touch or physics callback has no universal cancellation rule.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveObject 0x23e05`
- `recon/engine/DE/MiniServ/S_Object.cpp::AddObjectToRemoveList 0x1f677`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_HandleToObject 0x23ba1`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_ObjectToHandle 0x23b94`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`
- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_FindNamedObjects 0x22ffc`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`
- `recon/engine/include/managers/servermgr_lt1.h::SetObjectChangeFlags 0x1f0ad`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToObject 0x22298`

### R02 · Frame finish and cascade order

After the simulation loop update client states, merge object and sound changes into in-world clients, clear changed lists, drain removals to empty, then update clients in world. RemoveSounds follows. Drain newest request first. For each node call sm_RemoveObjectFromWorld before reading its next link, then unlink and free the queue node. New head insertions from callbacks wait for the next sweep after older nodes in this sweep. Repeat until empty. A request during subsequent client updates waits for a later drain.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FinishUpdateFrame 0x26a44`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_UpdateClientStates 0x26a7c`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_MergeClientChangeLists 0x26ad2`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_RemoveObjectsThatNeedToGetRemoved 0x1f6d4`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_UpdateClientsInWorld 0x26aa7`

### R03 · Destruction order and client refusal

At drain a null script handle fails. Mark going away, notify attached children unless bulk removal, remove sky membership and request sky refresh, then refuse a still-client-owned object with DE_TRIEDTOREMOVECLIENTOBJECT. The queue drain discards that node even on refusal. Otherwise free ID and clear map, detach from support and detach riders, remove BSP links, destroy server data, clear sd, terminate extra data and destroy typed object. Server data frees the script first, removes name and client reference, breaks links, removes the server-list node and frees data. A destructor therefore sees different state than a pending callback.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_RemoveObjectFromWorld 0x27517`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FreeID 0x25eb6`
- `recon/engine/DE/Shared/MoveObject.cpp::DetachObjectStanding 0x15b99`
- `recon/engine/DE/Shared/MoveObject.cpp::DetachObjectsStandingOn 0x15bcd`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_DestroyServerData 0x2726c`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FreeObjectScript 0x27338`
- `recon/engine/include/managers/servermgr_lt1.h::sm_DeleteObjectOfClass 0x23c27`
- `recon/engine/units/managers/server_extradata.cpp::sm_TermExtraData 0x2037c`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_DestroyObject 0x1acd2`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_RemoveObjectsThatNeedToGetRemoved 0x1f6d4`

### R04 · Bulk teardown

Set REMOVINGALLOBJECTS before draining existing requests. Further queue requests and parent-detach notifications are suppressed. Repeatedly inspect the list head including inactive records. Remove all if requested, otherwise remove nonstatic classes. Clear the global flag afterwards. The matched loop reloads head unconditionally, so a retained static head or persistent refusal gives no evident progress. Do not infer a safe skip or a guaranteed hang in normal play.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_RemoveAllObjectsFromWorld 0x265d2`
- `recon/engine/DE/MiniServ/S_Object.cpp::AddObjectToRemoveList 0x1f677`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_RemoveObjectFromWorld 0x27517`

### R05 · Ordinary interlink identity

For non-null live endpoints the key is (type, owner, other). A duplicate succeeds without adding or reordering. Self-link fails. Reverse links are distinct. Store one directed record referenced by list nodes on both endpoints, prepended to each list. This prevents duplicate future break messages for repeated registration.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateInterObjectLink 0x24704`
- `recon/engine/units/managers/interlink.cpp::CreateInterLink 0x11269`
- `recon/engine/units/managers/interlink.cpp::DoesLinkExist 0x11312`

### R06 · Link edge cases and explicit break

CreateInterObjectLink returns DE_INVALIDPARAMS on null and otherwise delegates with no pending-state guard. BreakInterObjectLink ignores null. DisconnectLinks matches outgoing owner and other for interlink or sound, removes both object nodes or clears the sound backlink, then frees the record. It sends no MID_LINKBROKEN and leaves reverse and container links intact. A destructor can explicitly unlink before the notification pass.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateInterObjectLink 0x24704`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_BreakInterObjectLink 0x2475c`
- `recon/engine/units/managers/interlink.cpp::DisconnectLinks 0x110ed`
- `recon/engine/units/managers/interlink.cpp::CreateInterLink 0x11269`

### R07 · Implicit break notifications

After freeing the script and nulling its pointer, destroy ordinary links with notify true, then container and sound links silently. For each matching link cache next, notify the stored owner with MID_LINKBROKEN(4, stored other handle, 0) before unlinking either endpoint, newest first. There is no test that dying endpoint is the target. For an outgoing link left by a dying owner, the class thunk can receive a null script. **NON-STRICT game detail.** Released BaseClass::_EngineMsgFn returns 0 for null. A surviving owner can react while the link still exists. Sounds without PLAYSOUND_GETHANDLE get zero remaining time and remove set. Clear sound backlink either way.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_DestroyServerData 0x2726c`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FreeObjectScript 0x27338`
- `recon/engine/units/managers/interlink.cpp::BreakInterLinks 0x11197`
- `recon/engine/units/managers/interlink.cpp::CreateInterLink 0x11269`

## Attachments

### A01 · Attachment creation

Require parent and child. Default socket −1. Only a model parent with a non-null name performs node lookup, including empty text. Failure gives DE_NODENOTFOUND. Allocate and prepend a parent-owned record containing parent and child IDs and socket. Copy offset only if supplied, with no explicit zero write otherwise. Null rotation becomes identity, supplied rotation is copied. Mark parent CF_ATTACHMENTS and optionally return handle. No immediate movement, uniqueness, cycle, visual-only or single-parent test in these bodies.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateAttachment 0x24781`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateAttachment 0x1addb`
- `recon/engine/include/managers/servermgr_lt1.h::SetObjectChangeFlags 0x1f0ad`

### A02 · Find and manual detach

Find requires both endpoints and output, clears valid output and returns first parent-list entry whose mapped child equals the requested object. Not found returns DE_NOTFOUND. Remove requires a non-null handle and resolvable parent, otherwise DE_INVALIDPARAMS or DE_ERROR respectively. Unlink by pointer, free and dirty parent on success, otherwise DE_NOTFOUND. No child message or destruction on explicit detach.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_FindAttachment 0x24968`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveAttachment 0x2487a`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_RemoveAttachment 0x1ae6e`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`

### A03 · Attachment motion versus display pose

MoveObject returns early if already moving, directly sets position for optimizable objects or skips squared displacement <0.0001. On the full path after clearing MOVING and setting requested changes, before restoring collision context, resolve attached child IDs in list order. Move each found child to parent position + unrotated offset with child priority, DETACHSTANDING, MOVESTANDINGONS and TELEPORT. No parent socket, scale, rotation or SETCHANGEFLAG here. This determines server hit and trigger positions.

- `recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::MoveAttachments 0x28ca7`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::CanOptimizeObject 0x28de9`
- `recon/engine/DE/MiniServ/s_Object.h::CanOptimizeObject 0x1ed95`

### A04 · Attached model node query

GetAttachedModelNodeTransform requires attachment, mapped endpoints, current child animation and named child node. Model parents also require current animation. Start with parent socket transform for models, otherwise zero position and identity. Add offset in parent object rotation axes. Compose offset matrix × socket matrix. Obtain child node using parent scale, add node translation in composed axes, then compose child node matrix × previous result. Failure checks above return DE_ERROR. The query need not match stored child position.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetAttachedModelNodeTransform 0x249e6`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`

### A05 · Parent removed notification

At actual parent teardown before sky or client checks, walk current attachments newest first unless removing all. For each ID still resolving send child MID_PARENTATTACHMENTREMOVED(10, null, 0). No INWORLD test, implicit child destruction or reverse-parent unlink in this path. Parent type termination releases its outgoing attachment records. Child-first destruction can leave an unresolved ID in the parent list. A queued child can still be notified until its map entry clears.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_RemoveObjectFromWorld 0x27517`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`
- `recon/engine/units/objectmgr/objectmgr.cpp::BaseTerm 0x1a357`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_RemoveAttachments 0x1a367`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_DestroyObject 0x1acd2`

## Client-facing lifecycle

### N01 · Client ownership boundary

Client-state updates try waiting clients, advance clients entering the world and process file transfer. Loaded-world or local entry sends preloads, fog and sky information. Preloaded or local entry calls OnClientEnterWorld(client,data,length). Null fails. Bind the returned script handle both ways, remove a matching client reference, send object ID unless attached to another client, reset both sent lists, mark all objects and sounds new and enter CLIENT_INWORLD. On exit call OnClientExitWorld before clearing both pointers and sending unload. This allows removal requested in exit to drain after ownership clears.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_UpdateClientStates 0x26a7c`
- `recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientState 0x1c655`
- `recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b`
- `recon/engine/DE/MiniServ/s_client.cpp::sm_GetClientOutOfWorld 0x1c5ca`
- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_RemoveObjectFromWorld 0x27517`

### N02 · Client force-update callback

After removal, per eligible client skip backed-up or non-world clients. Local or forced bypasses timer, otherwise timer must pass. Clear force-next flag. With a world, process visible objects first. Build the 200-handle force array with attachment-parent client’s object or own object if present, then resolved sky objects from 30 slots. If there is a client object, send it MID_GETFORCEUPDATEOBJECTS(11, mutable list, 0). For the resulting count skip nulls and already SENTINFO entries, add the rest, then process events. This controls replication, never MID_UPDATE scheduling.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_UpdateClientsInWorld 0x26aa7`
- `recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea`
- `recon/engine/DE/MiniServ/s_client.cpp::sm_AddObjectChangeInfo 0x1c914`

### N03 · Visibility of attached children

VisibleObjectCallback adds the parent and then direct mapped children in attachment order, without recursively invoking itself. A child needs INWORLD and a different visit code. Unless FORCECLIENTUPDATE it also needs VISIBLE and, for OT_NORMAL, an SFX message. sm_AddObjectChangeInfo suppresses duplicates with SENTINFO. This can send a child outside its own visible leaf.

- `recon/engine/DE/MiniServ/s_client.cpp::VisibleObjectCallback 0x1c8a2`
- `recon/engine/DE/MiniServ/s_client.cpp::ShouldSendToClients 0x1caf1`
- `recon/engine/DE/MiniServ/s_client.cpp::sm_AddObjectChangeInfo 0x1c914`
- `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`

## OpenBlood2 divergences

The 43 differences below are ordered by likely player impact. High covers recurring simulation, spawn, contact or lifetime changes. Medium covers narrower object classes or replication cases. Low covers unusual inputs and teardown or restoration edges. The last four entries identify behavior to preserve. Function-table names under ServerAdapter refer to the lambdas assigned in its constructor. All src paths are relative to D:/Prog/OpenBlood2.

### High impact

#### 1. F03 · One object completes before the next · divergent

`src/game/session.cpp::GameSession::step_impl` · `src/engine/objects.cpp::Objects::advance` · `src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/server_models.cpp::ServerAdapter::advance_models`

All due updates run first and drain. Separate physics, projectile and model passes follow with new snapshots. Animation keys arrive after decisions. Later passes can process a newly spawned object in the same step. Port FullObjectUpdate as the per-record unit of PreUpdateObjects. Give model, projectile and motion services single-record entry points and keep destruction outside.

#### 2. R02 · Frame finish and cascade order · divergent

`src/engine/objects.cpp::Objects::advance` · `src/engine/objects.cpp::Objects::finish_frame` · `src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/server_models.cpp::ServerAdapter::advance_models` · `src/game/session.cpp::GameSession::step_impl`

finish_frame walks a growing FIFO vector. It runs after object updates, again from physics and models, and at session tail. Destructors and link callbacks can precede same-frame contact, animation and player work. Use sm_FinishUpdateFrame and sm_RemoveObjectsThatNeedToGetRemoved. Remove intermediate drains. Process newest-first batches to a fixed point before client output.

#### 3. F05 · Relative update timer · divergent

`src/engine/objects.cpp::Objects::set_next_update` · `src/engine/objects.cpp::Objects::advance` · `src/engine/objects.cpp::Objects::create_object`

An absolute double deadline ages while inactive. Negative writes are refused, leaving earlier schedules armed. The OCS validator also rejects negatives. A later actor rearmed from a callback waits. Use si_SetNextUpdate and FullObjectUpdate’s float subtraction. Save remaining time and freeze it outside active visits.

#### 4. C03 · Runtime PRECREATE and publication · divergent

`src/game/server_adapter.cpp::ServerAdapter::CreateObject` · `src/engine/objects.cpp::Objects::create` · `src/engine/objects.cpp::Objects::create_object`

The adapter dereferences into a by-value copy. A slot, handle and identity exist before PRECREATE and m_hObject is already set. Zero return or invalid state queues removal. Edits feed the record but never reach the caller. Port si_CreateObject and sm_AllocateObjectOfClass. Stage the script with a null handle, share the caller OCS, ignore callback status and roll back failed adds immediately.

#### 5. F08 · Deactivation countdown and resets · divergent

`src/game/server_activation.cpp::ServerAdapter::SetDeactivationTime` · `src/engine/objects.cpp::Objects::create_object` · `src/engine/objects.cpp::Objects::advance`

An explicit setter requires an alive record and 0 to 1,000,000 seconds and uses absolute time. No global or leaf-data gate in advance, no bulk console reset and no OCS seeding. An actor can sleep on a map without visibility data. Port si_SetDeactivationTime, sm_ClearAutoDeactivate and the PreUpdateObjects test. Bind the console change hook and seed both fields.

#### 6. F02 · Live active list and insertion order · divergent

`src/engine/objects.cpp::Objects::create_object` · `src/engine/objects.cpp::Objects::advance` · `src/game/server_adapter.cpp::ServerAdapter::SetObjectState`

An ascending slot snapshot with per-entry activity checks replaces the live list. Creation order, slot reuse and activation do not reproduce the head and tail transitions. Port PreUpdateObjects and sm_SetObjectStateFlags with stable list nodes and a saved next cursor.

#### 7. F01 · Server clock and shell phase · divergent

`src/game/session.cpp::GameSession::step_impl` · `src/server/session.cpp::ServerSession::tick` · `src/game/server_adapter.cpp::ServerAdapter::GetTime` · `src/game/server_adapter.cpp::ServerAdapter::GetFrameTime`

Dedicated tick supplies 1/60 s. step_impl accepts 0 to 60 s and calls the shell before audio and before Objects::advance publishes the new time. No matching clamp or paused finish path there. Port CServerMgr::Update timing around the existing transport. Publish both clocks before the shell and separate paused client work from simulation.

#### 8. M02 · Nonsolid contact order · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_movers.cpp::ServerAdapter::MoveWorldModel` · `src/game/server_rotation.cpp::ServerAdapter::RotateWorldModel` · `src/engine/objects.cpp::Objects::engine_message`

Ordinary motion collects contacts by slot and calls the mover first. A removal can suppress the other callback. Movers commit planned motion before notifications. Port MaybeCollide, CheckIntersectOnMovement and DoNonsolidCollision. Preserve the two argument orders and reevaluate the second flag after callback one.

#### 9. F09 · Ping and visibility · divergent

`src/game/server_activation.cpp::ServerAdapter::PingObjects` · `src/engine/visibility.cpp::WorldVisibility::query`

The adapter has leaf visibility, but requires collision readiness, excludes self, manual sleepers and non-auto candidates, falls back to up to four rays without lists and resets to now + duration without frame padding. Port sm_PingObjectsFromObject, VisitPVS, AddServerObjects and sm_ActivateObject. Reuse decoded lists with original fallback and remaining-time reset.

#### 10. R01 · Removal request and pending lifetime · divergent

`src/game/server_adapter.cpp::ServerAdapter::RemoveObject` · `src/game/server_adapter.cpp::ServerAdapter::HandleToObject` · `src/game/server_adapter.cpp::ServerAdapter::ObjectToHandle` · `src/engine/objects.cpp::Objects::remove` · `src/engine/objects.cpp::Objects::get` · `src/engine/objects.cpp::Objects::message` · `src/engine/objects.cpp::Objects::advance`

Pending is idempotent and skips later due updates. The fork also cancels scheduling, erases both endpoints’ attachments immediately and rejects pending callbacks through most routes. Port AddObjectToRemoveList. Distinguish mapped, in-world, going-away and destroyed states. Keep relationships and direct sendability until the drain.

#### 11. F06 · Model-key delivery · divergent

`src/game/server_models.cpp::ServerAdapter::advance_models` · `src/game/session.cpp::GameSession::step_impl`

Key delivery exists, contrary to a blanket missing-feature diagnosis. The adapter advances in a later seconds-based batch and breaks the event or command sequence on pending life or animation revision change. Port trk_Update, trk_ProcessKey and ServerStringKeyCallback into the first phase of FullObjectUpdate. Test a multi-command key that reschedules its owner.

#### 12. R07 · Implicit break notifications · divergent

`src/engine/objects.cpp::Objects::finish_frame` · `src/engine/objects.cpp::Objects::link` · `src/engine/objects.cpp::Objects::unlink`

All touching pairs are erased first, then owners including a still-live dying script are called in insertion order, before its destructor. A destructor cannot silence an outgoing link in time. Port sm_FreeObjectScript, sm_DestroyServerData and BreakInterLinks. Preserve notify-before-unlink with stable nodes and guard null script thunks.

#### 13. C10 · BSP insertion and INITIALUPDATE · divergent

`src/engine/objects.cpp::Objects::create_object` · `src/game/server_activation.cpp::ServerAdapter::PingObjects`

The record becomes alive and scheduling starts, but INITIALUPDATE gets nullptr. There is no matching BSP membership phase. Pending PRECREATE records skip initialization. Pass the same OCS through sm_AddObjectToWorld semantics. Apply InitialWorldModelRotate and sm_UpdateInBspStatus before INITIALUPDATE.

#### 14. M03 · BSP touch threshold and force · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/original/WorldModelDebris.cpp::WorldModelDebris::Start`

The swept contact estimate uses 0.01 × mass but sends flagged hits without the per-object squared limit and omits the 0.05 inward adjustment. Low-force impacts can produce extra game events. Port CalculateCollisionResponse, DoObjectCollisionResponse and CollideAgainstWorld with PhysicsLT::SetForceIgnoreLimit and GetForceIgnoreLimit.

#### 15. M05 · Crush delivery · missing

`src/game/server_movers.cpp::ServerAdapter::MoveWorldModel` · `src/game/server_rotation.cpp::ServerAdapter::RotateWorldModel` · `src/game/server_world_bodies.cpp::ServerAdapter::plan_world_body`

Blocked plans return Blocked or retry. The legacy constant exists but no game-side engine producer sends MID_CRUSH. Port ShouldPushObject, DoSolidWMCollision, DoSolidBBoxCollision, MaybeCollideWorldModel and DoCrush. Test residual overlap separately from ordinary blockage.

#### 16. F10 · Motion and out-of-bounds removal · divergent

`src/engine/objects.cpp::Objects::advance` · `src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/server_physics.cpp::ServerAdapter::resolve_object_motion`

advance checks outside before activity and MID_UPDATE even for stationary actors. Physics separately subdivides into ceil(seconds × 120) steps, rejects some steps above 0.5 s and tests outside again. Port UpdateObject, GetPhysicsVector and CalcMotion. Move the automatic bounds test after significant motion only.

#### 17. F11 · Container messages · divergent

`src/game/server_containers.cpp::ServerAdapter::affect_containers` · `src/game/server_containers.cpp::ServerAdapter::damage_containers` · `src/game/server_physics.cpp::ServerAdapter::advance_physics`

The fork rescans overlapping volumes by slot on substeps, then performs an extra damage-only pass. It can dispatch a different number and order of callbacks even without movement. Port BreakContainerLinks, PutObjectInContainer and GetPhysicsVector. Update membership with movement and dispatch once at the native physics point.

#### 18. M06 · Synchronous object transport · divergent

`src/game/server_messages.cpp::ServerAdapter::StartMessageToObject` · `src/game/server_messages.cpp::ServerAdapter::EndMessage` · `src/engine/objects.cpp::Objects::message`

The synchronous borrowed handle and release agree. Null sender is accepted, pending receiver is rejected at both stages and recursion is capped at 128. A first target can prevent delivery to a later pending target. Match StartMessageToObject and SendToObject lifetime checks. Keep stale-generation protection after actual destruction.

#### 19. C04 · String properties and scope · divergent

`src/game/server_adapter.cpp::ServerAdapter::CreateObjectProps` · `src/engine/objects.cpp::Objects::parse_properties` · `src/engine/objects.cpp::Objects::create_props` · `src/engine/objects.cpp::Objects::property` · `src/engine/objects.cpp::Objects::create_object`

Schema validation and typed conversion reject unknown or duplicate names. Defaults and nested contexts persist through INITIALUPDATE. Inner creates restore the outer map. Port si_CreateObjectProps, _FindProp and si_GetPropGeneric with bounded storage. Separate current property lifetime from stored metadata.

#### 20. R03 · Destruction order and client refusal · divergent

`src/engine/objects.cpp::Objects::finish_frame` · `src/game/session.cpp::GameSession::leave_player` · `src/server/session.cpp::ServerSession::leave`

finish_frame breaks links before the destructor, has no late client-owner refusal, and retains the registry binding until after destruction. Leave paths drain before disconnect. Port sm_RemoveObjectFromWorld and sm_DestroyServerData ordering. Unbind client ownership at the native exit point. Preserve checked handles without exposing retired map IDs.

#### 21. M01 · Touch dispatch and collision context · missing

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion` · `src/game/server_physics.cpp::ServerAdapter::GetContactNormal` · `src/engine/objects.cpp::Objects::engine_message`

The adapter stores movement and impact history but has no corresponding scoped GetLastCollision service. engine_message also filters pending and inactive recipients except INACTIVE_TOUCH. Implement the MoveObject context stack, DoTouchNotify and si_GetLastCollision. Keep contact eligibility separate from the dispatcher.

#### 22. A03 · Attachment motion versus display pose · divergent

`src/engine/attachments.cpp::Objects::attach` · `src/engine/attachments.cpp::Objects::refresh_attachment` · `src/engine/attachments.cpp::Objects::refresh_attachments` · `src/game/session.cpp::GameSession::step_impl`

The adapter immediately and repeatedly writes socket or parent-rotated translation and composed orientation into the child state. Attached records are excluded from normal physics. Port SMoveAbstract::MoveAttachments at the MoveObject tail. Keep simulation translation separate from render and node-query transforms.

#### 23. C08 · Add sequence and resource failure · divergent

`src/engine/objects.cpp::Objects::create_object` · `src/game/session.cpp::GameSession::load_world`

Missing models can survive as records with no animation and still receive INITIALUPDATE. Sprite and world geometry failures queue removal. Some known resources are excluded later by load_world. Port sm_AddObjectToWorld and se_InitModel, se_InitSprite, se_InitWorldModel. Defer publication until the corresponding stage and unwind immediately.

#### 24. A05 · Parent removed notification · missing

`src/engine/objects.cpp::Objects::remove` · `src/engine/objects.cpp::Objects::finish_frame` · `src/engine/attachments.cpp::Objects::detach`

Removal erases both endpoint relations immediately. The legacy message list ends at 9 and the parent-removal callback is absent. Child cleanup logic cannot react. Implement MID_PARENTATTACHMENTREMOVED and port the sm_RemoveObjectFromWorld notification loop before BaseTerm and om_RemoveAttachments. Avoid dangling native pointers.

### Medium impact

#### 25. M08 · Named recipient order · divergent

`src/game/server_adapter.cpp::ServerAdapter::FindNamedObjects` · `src/game/server_adapter.cpp::ServerAdapter::add_to_list` · `src/engine/objects.cpp::Objects::snapshot`

Case-sensitive comparison and pending exclusion agree. Ascending slot traversal followed by prepend gives descending slot order and may match unnamed records for an empty query. Port si_FindNamedObjects ordering with an insertion serial assigned at sm_CreateServerData time. Exclude empty stored names.

#### 26. M09 · Class broadcast and enumeration · divergent

`src/game/server_adapter.cpp::ServerAdapter::GetNextObject` · `src/game/server_adapter.cpp::ServerAdapter::GetNextInactiveObject` · `src/engine/objects.cpp::Objects::next_alive` · `src/game/original/trigger_helpers.cpp::SendTriggerMsgToClass`

Both enumerators filter alive records in ascending slots. Class broadcasts first collect both groups, then recheck IsObjectAlive, changing mutation-sensitive trigger results. Port si_GetNextObject and si_GetNextInactiveObject over the live list. Advance after each send as in the released helper.

#### 27. F07 · Manual and automatic state · divergent

`src/game/server_adapter.cpp::ServerAdapter::SetObjectState` · `src/game/server_adapter.cpp::ServerAdapter::GetObjectState`

The fork rejects out-of-range values and auto-now without a positive period, reports stored auto state 3 and lacks the global gate. Port si_SetObjectState, si_GetObjectState and sm_SetObjectStateFlags. Keep an internal auto bit separate from the reported state.

#### 28. C05 · World rows and properties · divergent

`src/game/session.cpp::GameSession::load_world` · `src/engine/objects.cpp::Objects::create_object`

World reason and restore filtering exist. Explicit class lists, save_support, invalid-position handling, defaults and object-specific exclusions alter which rows reach callbacks. Port LoadObjects filtering and property lifetime. Distinguish invalid inputs in diagnostics from game callback decisions.

#### 29. A01 · Attachment creation · divergent

`src/game/server_attachments.cpp::ServerAdapter::CreateAttachment` · `src/engine/attachments.cpp::Objects::attach`

The fork requires output, translation and rotation, normalizes rotation, restricts child types and flags, rejects chains and duplicates and immediately resolves pose. Port si_CreateAttachment and om_CreateAttachment as relationship operations. Keep safe storage for unspecified offsets and guard traversal cycles separately.

#### 30. C07 · Object defaults and final OCS consumption · divergent

`src/engine/objects.cpp::Objects::create_object` · `src/engine/objects.h::ObjectRecord` · `src/game/legacy/basedefs_de.h::ObjectCreateStruct`

Post-callback copy and white sprites agree. The record starts with zero dimensions, has no matching default force gate and ignores OCS deactivation time in scheduling. Apply om_CreateObject defaults before type overrides and sm_CreateServerData timer initialization.

#### 31. A04 · Attached model node query · divergent

`src/game/server_attachments.cpp::ServerAdapter::GetAttachedModelNodeTransform` · `src/game/server_models.cpp::ServerAdapter::GetModelNodeTransform` · `src/engine/attachments.cpp::Objects::refresh_attachment`

The adapter asks for the ordinary child-node transform after refreshing the child pose and reports different error codes. Parent object axes, parent scale and matrix order can differ. Port si_GetAttachedModelNodeTransform separately. Test a rotated socket, nonunit parent scale and non-model parent.

#### 32. M04 · Solid box force and sign · divergent

`src/game/server_physics.cpp::ServerAdapter::resolve_object_motion`

The fork estimates relative normal speed, aggregates by target and gives the mover positive force first with negative reciprocal for boxes. It lacks individual limits. Port DoSolidBBoxCollision call order now. Confirm the helper against Server.dll before relying on the client-derived thresholds or velocity response.

#### 33. C06 · Static and world special cases · missing

`src/game/session.cpp::GameSession::load_world` · `src/engine/objects.cpp::Objects::create_object`

The general factory always sends PRECREATE. No corresponding two special construction passes appear here. load_world drains before restore and PostStartWorld. Implement CreateStaticObjects and CreateTheWorldObject as dedicated routes. Use DoRunWorld ordering for the startup drain.

#### 34. N01 · Client ownership boundary · divergent

`src/game/session.cpp::GameSession::enter_player` · `src/game/session.cpp::GameSession::leave_player` · `src/server/session.cpp::ServerSession::join` · `src/server/session.cpp::ServerSession::leave`

Entry and exit shell hooks exist but are driven by explicit session operations. Leave drains after the hook and before client disconnect. No matching staged object-ID binding and sent-list phase. Port sm_UpdatePuttingInWorld and sm_GetClientOutOfWorld ownership ordering. Pair the late removal guard with explicit unbinding.

#### 35. A02 · Find and manual detach · divergent

`src/engine/attachments.cpp::Objects::find_attachment` · `src/engine/attachments.cpp::Objects::detach` · `src/game/server_attachments.cpp::ServerAdapter::RemoveAttachment`

The fork searches a single child backlink and requires alive endpoints. Unknown IDs return DE_NOTFOUND. Silent detach agrees, but no parent change flag is emitted. Use si_FindAttachment, si_RemoveAttachment and om_RemoveAttachment over the parent list. Keep manual detach silent.

#### 36. C11 · Initial change flags · missing

`src/engine/objects.cpp::Objects::create_object` · `src/server/network.cpp::ServerNetwork::pump`

The fork publishes snapshots and patches without this per-object first-change computation or list. Implement sm_GetNewObjectChangeFlags and SetObjectChangeFlags at the initialization boundary before producing replication snapshots.

#### 37. N02 · Client force-update callback · missing

`src/server/network.cpp::ServerNetwork::pump` · `src/server/session.cpp::ServerSession::snapshot` · `src/game/legacy/serverobj_de.h::MID_AFFECTPHYSICS`

Per-player world snapshots do not expose this callback. The legacy message constants stop at 9. Implement sm_UpdateClientInWorld’s force-list phase after the drain and feed resulting identities into the existing per-client snapshot filter.

#### 38. N03 · Visibility of attached children · missing

`src/server/network.cpp::ServerNetwork::pump` · `src/server/session.cpp::ServerSession::snapshot` · `src/engine/attachments.cpp::Objects::refresh_attachments`

Pose refresh and snapshot construction do not implement this parent PVS callback with native eligibility and duplicate rules. Port VisibleObjectCallback and ShouldSendToClients at the snapshot inclusion boundary.

#### 39. C01 · Class dispatch and construction · divergent

`src/game/server_adapter.cpp::ServerAdapter::ServerAdapter` · `src/engine/objects.cpp::Objects::register_class` · `src/engine/objects.cpp::Objects::dispatch` · `src/engine/objects.cpp::Objects::message`

Registered factories and common BaseClass virtual thunks cover C++ overrides. There is no independent four-slot ClassDef inheritance pass for data-driven classes. Mirror SetupClassFunctions and SetupClassNullFunctions for imported class definitions. Keep a single dispatch entry.

### Low impact

#### 40. C12 · Restore messages and relationship pass · divergent

`src/game/server_saves.cpp::ServerAdapter::restore_objects` · `src/engine/objects.cpp::Objects::create_restored` · `src/game/server_messages.cpp::ServerAdapter::load_object_payload`

The two message passes agree in outline. The fork preserves double deadlines and restores all interlinks before all attachments, with extra endpoint checks. Use sm_RestoreObjects pass order and sm_CreateNextObject countdown handling. Preserve callback-created duplicate-link semantics.

#### 41. R06 · Link edge cases and explicit break · divergent

`src/game/server_adapter.cpp::ServerAdapter::CreateInterObjectLink` · `src/game/server_adapter.cpp::ServerAdapter::BreakInterObjectLink` · `src/engine/objects.cpp::Objects::link` · `src/engine/objects.cpp::Objects::unlink`

Explicit pair removal is silent and directional. Null create maps to generic DE_ERROR, pending links are refused and this collection has no sound route. Port si_CreateInterObjectLink validation and DisconnectLinks type handling around the existing pair removal.

#### 42. C09 · Identity allocation and reuse · divergent

`src/engine/objects.cpp::Objects::create_object` · `src/engine/objects.cpp::Objects::finish_frame` · `src/engine/objects.cpp::Objects::get`

The fork takes the first free slot and uses generation checks and append-only handles with a 65,536 creation limit. Keep safe handles. Add a compatibility ID map with sm_AllocateID and sm_FreeID ordering for ID-visible behavior.

#### 43. R04 · Bulk teardown · divergent

`src/engine/objects.cpp::Objects::clear` · `src/engine/objects.cpp::Objects::remove` · `src/game/session.cpp::GameSession::unload_world`

The fork queues every occupied slot and drains FIFO with a clearing guard. It lacks conditional static retention. Model sm_RemoveAllObjectsFromWorld bulk mode, suppress ordinary callbacks as specified and report a non-progress condition safely.

### Equivalent within the stated scope

#### C02 · Base and aggregate forwarding · equivalent

`src/game/legacy/cpp_engineobjects_de.h::BaseClass::EngineMessageFn` · `src/game/original/engineobjects.cpp::bc_AddAggregate` · `src/game/original/engineobjects.cpp::bc_EngineMessageFn` · `src/game/original/engineobjects.cpp::bc_ObjectMessageFn` · `src/game/legacy/cpp_aggregate_de.h::Aggregate::_EngineMessageFn`

Current wrappers dispatch to the aggregate virtual methods. The generic loop matches the released chain. The earlier survey’s recursion warning is not established by this checkout. Keep the current chain. Test one base call with two aggregates and a nested send. Do not add a second engine-side walk.

#### F04 · One-shot update callback · equivalent

`src/game/server_adapter.cpp::ServerAdapter::SetNextUpdate` · `src/engine/objects.cpp::Objects::set_next_update` · `src/engine/objects.cpp::Objects::advance`

Zero cancels, due work is consumed before dispatch and callback return is ignored. This equivalence covers the one-shot contract only. Preserve these semantics when changing timer representation.

#### M07 · Trigger payload and REMOVE · equivalent

`src/game/original/trigger_helpers.cpp::SendTriggerMsgToObject` · `src/game/original/trigger_helpers.cpp::SendTriggerMsgToObjects`

The same message ID, HSTRING payload and REMOVE shortcut are present for ordinary valid inputs. Recipient ordering and lifetime are separate rules. Retain these helpers and correct the underlying lookup and transport.

#### R05 · Ordinary interlink identity · equivalent

`src/game/server_adapter.cpp::ServerAdapter::CreateInterObjectLink` · `src/engine/objects.cpp::Objects::link`

For ordinary live endpoints the fork stores one directed pair, treats duplicate as success and rejects self. List representation and teardown order are covered separately. Retain directed idempotence. Test reverse pairs independently.

## Suggested comparison traces

These are predicted callback sequences for a future trace harness. No game code was run.

| Setup | Expected observation | Rules |
| --- | --- | --- |
| Return zero from runtime PRECREATE with a valid edited OCS | Null engine handle during PRECREATE. INITIALUPDATE gets a bound handle and the identical OCS address. Caller observes edits. | C03, C10 |
| Create with duplicate string property X and read X during both messages | Last exact-name value during PRECREATE. No current list during INITIALUPDATE. Compare a world row where X persists. | C04, C05 |
| Create B then A. With dt 0.02, A schedules B for 0.01 during A’s update | A finishes physics, then B can fire in that same walk. Reverse the order and B waits. A newly created C in A’s update waits too. | F02–F05 |
| Set delay 0.04, run 0.02, sleep manually for a second, reactivate and run 0.01 | No update yet. One further 0.01 visit reaches expiry. A negative write before expiry cancels. | F04, F05 |
| Positive timer 0.01 with visible actor and dt 0.02, ping before its visit | Reset to 0.03 and retain about 0.01 after the visit. Without ping, expiry skips even model keys. Check global enable and leaf data separately. | F07–F09 |
| Key script queues its own removal with a due update | Countdown can still fire. After that due callback the INWORLD test skips motion. With no due callback the motion call remains reachable. | F03, F06, R01 |
| Queue A then B. Destruction of B queues C | First sweep destroys B then A. Second destroys C. Direct messages to mapped pending A remain possible, while a new named search omits A. | M06, M08, R01, R02 |
| Owner links T twice then explicitly breaks once. Repeat without breaking and destroy T | Explicit break is silent. Implicit break calls owner once with T before unlink, after T’s script was freed. | R05–R07 |
| Remove parent with two mapped children. Compare explicit detach first | Newest attachment receives message 10 first. A manually detached child gets none. A mapped pending child is distinct from a destroyed child. | A02, A05 |
| Compare a flagged nonsolid contact, a low-force BSP impact and residual box penetration above 0.1 | Zero-force contact can notify, subthreshold world impact cannot, residual penetration after push can crush without a touch flag. | M02, M03, M05 |
