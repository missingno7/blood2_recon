# Model animation and attachments

**46 rules · 29 divergent · 12 missing · 5 equivalent.** The most visible timing change is to advance each server model immediately before its own update and movement. A key on the last frame is still pending when that pose first appears. The original also uses three different transforms for an attached object, depending on whether the caller is moving a server body, drawing a child or asking for a child node.

[Ranked OpenBlood2 findings](#openblood2-divergences) · [Machine-readable comparison](divergences.tsv) · [Boundary examples](#boundary-examples)

## Scope and evidence

This is a static comparison. No builds, gameplay runs or measurements were made. Impact ranks are estimates for authored game content. Rule IDs and descriptive terms are ours. Functions and local labels follow reconstruction names, including inferred names such as `ours_InterpolateAnimNodesRecursive`.

- **S** means Server.dll and **C** means Client.exe. Addresses are image-relative hexadecimal RVAs. Every listed entry point was checked as `EXACT_MATCH` in its `recon/state/<image>.tsv`. The two images share some server code. Server claims here use the standalone S entries unless explicitly stated. A09 additionally uses **D** d3d.ren, **F** soft.ren, **R** d3d.ren@sdk24.2a and **W** soft.ren@sdk24.2a. Sound and input drivers are outside this scope.
- Inline helper citations identify their compiled translation unit. See `recon/libs/lt1quat/quat_lt1.h`, `recon/libs/appheaders/matrix_ops.h`, `DVector.h` and `recon/libs/misc/common/struct_bank.h` for their bodies. Flag, message and parser names come from `recon/libs/appheaders/{basetypes_de,basedefs_de,client_de,serverobj_de,physics_lt}.h`.
- **[M] Non-strict server dependency.** `recon/libs/appheaders/matrix_ops.h::MatMul` S 0x8670. For element [0][0] with row-by-column products X,Y,Z,W, native groups `((Y+Z)+X)+W`. The reconstruction groups `((Y+Z)+W)+X`. The other 15 stores agree. Ordinary affine products here have W=0 for that element. Preserve native grouping. Client MatMul C 0x1d2d0 is exact.
- **[Q] Non-strict client dependency.** `recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform` C 0x28a40 and `::ic_SetupRotationFromMatrix` C 0x28fe0. The audited quaternion tails agree on all five symbolic paths. Preserve trace grouping, the parenthesized diagonal pair and subtraction directions in P07. Swapped inputs to a symmetric sum and scratch indices account for observed tail differences. Only the first helper is required for a named client socket. The S versions are exact. See [semantic audit](../semantic/AUDIT.md) rows 0x8670, 0x28a40 and 0x28fe0.
- Tracker times and deltas are unsigned 32-bit milliseconds unless specified. E is the last key timestamp. L is the separate animation length. Positions and half-extents use engine distance units. Matrix products act on column vectors, rightmost first. `R(q)` denotes the engine quaternion-to-matrix conversion. A and B denote the previous and current frame references.
- For scheduling and object lifetime see [lifecycle](../lifecycle/SPEC.md) C12 and F02–F05. For collision see [movement](../movement/SPEC.md) M10 and B05. For transport and frame timing see [servernet](../servernet/SPEC.md) O02, O06–O09 and M06. The [prior survey](../openblood2-survey/SURVEY.md) locates the two codebases. OpenBlood2 already dispatches server model strings on the paths reviewed.

## Boundary examples

Expected observations deduced from T06 and T09–T16, K01 and A03–A05. These cases are ready for regression tests.

| Setup | Step | Expected observation |
|---|---|---|
| Fresh non-loop, type-0 keys at 0, 100, 200 ms, each with a string | +0, +100, +100, +1 ms | No events, then key 0, then key 100, then key 200. At 200 the pose is terminal and state is 0. At 201 the terminal callback sees MS_PLAYDONE. |
| Same keys, looping | +450 ms from start | Deliver 0, 100, 200 once. Hold frame 2 with time 50, cursor 0. The next +1 delivers key 0 and produces frames 0→1 with fraction 0.51. |
| Transition to that clip at default duration | +200 then +1 ms | First show target key 0 at blend fraction 1 without its string. Then scan 1 ms and deliver it. |
| Fresh non-transition seek | Seek to 60 then +1 ms | Both references take frame 1 at seek. The 61 ms step still holds frame 1 because the cursor has not passed it. No event at either step. |
| Parent at (10,0,0), identity rotation, socket at (12,3,0) turned 90° about Z, offset (1,0,0) | Complete a parent move, then process the client attachment | Server target (11,0,0). Client target (13,3,0) before movement tolerance. A socket-rotated offset would give (12,4,0). Test noncommuting rotations separately. |
| Animated child with local node translation (1,0,0), parent uniform scale 2, child scale 3, identity base and offset rotations | Query the attached child node | The added X displacement is 2. Reading back the child's ordinary node pose would use 3. |

## Animation tracker and frame order

<a id="t01"></a>

### T01 · Initial tracker

Zero 0x44 bytes. With a model, fall back to index 0 for an out-of-range start, point both references at its first key, set PLAYING (1) and interpolation off (0xffff). Always set LOOPING (2), even without a model. Server binding starts at 0, adds DOCALLBACKS (4) and stores the instance as user data. Client ModelExtraInit loads and initializes clip 0 only when not local-from-server. A newly bound ordinary clip repeats without a play request.

- `recon/engine/DE/Shared/animtracker.cpp::trk_Init S 0x1000, C 0x1000`
- `recon/engine/units/managers/server_extradata.cpp::se_InitModel S 0x20058`
- `recon/engine/units/engine_avp2/setupobject.cpp::ModelExtraInit C 0x58d10`

<a id="t02"></a>

### T02 · Clip lookup

GetAnimIndex rejects absent or non-model objects with unsigned −1. Scan clips in file order using stricmp, return first matching index or −1. Duplicate ASCII names consistently select the first authored clip.

- `recon/engine/DE/Shared/impl_common.cpp::ic_GetAnimIndex S 0x1088f, C 0x2c060`
- `recon/engine/DE/Shared/model_ops.cpp::model_FindAnim S 0x151d0, C 0x38a00`

<a id="t03"></a>

### T03 · Server clip selection

On a model, compare the requested index with the current one. Equal means no restart or dirty bit. Otherwise try trk_SetCurAnim using FLAG_ANIMTRANSITION (0x80) then mark CF_MODELINFO (0x20), even on an invalid index. The tracker rejects indices ≥ count before mutation. Non-model getter returns −1. Repeated idle requests preserve phase.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelAnimation S 0x25615`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetModelAnimation S 0x2566f`
- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurAnim S 0x10e1`

<a id="t04"></a>

### T04 · Client clip selection

A local client setter on a valid model always tries the switch with flag 0x80, including the current index, then invokes dims update even on rejection. Missing or non-model handles are ignored and read as −1. Reissuing the same clip can replay its opening keys.

- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelAnimation C 0xae00`
- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetModelAnimation C 0xae40`
- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurAnim C 0x1110`
- `recon/engine/units/managers/C_Util.cpp::cm_UpdateModelDims C 0x25f0`

<a id="t05"></a>

### T05 · Switch endpoints

On every accepted tracker switch copy the entire current reference (animation, frame pointer, time, index) into previous. Set fraction 0, select target, set cursor, index and time to 0 and current pointer to its first key. With transition set elapsed to 0, otherwise set 0xffff and copy current back to previous. Flags survive. A transition starts at the old selected endpoint, even during another blend. It does not snapshot an interpolated skeleton.

- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurAnim S 0x10e1, C 0x1110`

<a id="t06"></a>

### T06 · Transition clock

Before any key-count check add integer delta to the 16-bit elapsed field unless it is 0xffff. Compare its narrowed value as unsigned against ModelTransitionMS (default 200, recon/engine/DE/Shared/engine_vars.cpp). Through equality write elapsed / duration as float and return without advancing target time or keys. When elapsed exceeds the duration, reset, subtract duration, mark interpolation off and scan the remainder. Thus 200 ms gives fraction 1 with no target event, 201 ms gives target time 1. Zero duration with zero elapsed has an unguarded 0/0 path. Large steps can wrap the field.

- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`
- `recon/engine/DE/Shared/animtracker.cpp::trk_Reset S 0x115d`

<a id="t07"></a>

### T07 · Explicit rewind

Reset with an animation makes both references point to its start, clears cursor, both indices, both times and fraction. Flags and interpolation elapsed survive. Without a current clip the helper does nothing. Public reset returns success for a model and error otherwise. Only server reset dirties MODELINFO. A reset during a blend can still delay keys.

- `recon/engine/DE/Shared/animtracker.cpp::trk_Reset S 0x115d, C 0x11b0`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_ResetModelAnimation S 0x25696`
- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ResetModelAnimation C 0xae80`

<a id="t08"></a>

### T08 · Loop bit

Loop setters change only bit 2. Server dirties MODELINFO only on a Boolean edge. Client writes locally. Non-model reads false. No rewind. Re-enabling looping immediately hides completion. If cursor is past the end, the next scan can wrap it without replaying the old keys.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelLooping S 0x2571b`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetModelLooping S 0x2576a`
- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelLooping C 0xaf30`
- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetModelLooping C 0xaf10`
- `recon/engine/DE/Shared/animtracker.cpp::trk_IsStopped S 0x106f`

<a id="t09"></a>

### T09 · Clock and server order

For each eligible in-world active object after deactivation checks, install ServerStringKeyCallback on models and call trk_Update with trunc(frameSeconds × 1000) as unsigned ms, even zero. Only PLAYING scans. No fractional carry. This precedes that object's update countdown, due MID_UPDATE (2) and physics, even when no update is due. Complete this object before the next. Keys see pre-move state and the due script sees the new playback state. See lifecycle F02–F05.

- `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects S 0x26845`
- `recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate S 0x1eed5`
- `recon/engine/DE/MiniServ/S_Object.cpp::UpdateServerObjectStuff S 0x1f2ab`
- `recon/engine/DE/Shared/animtracker.cpp::trk_Update S 0x1055`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b`

<a id="t10"></a>

### T10 · Client clock and order

With a current shell, packets and active prediction precede PreUpdate and Update. When active, UpdateObjects then calls UpdateAnimations, cm_UpdateAnimations, particles, polygrids and lines before PostUpdate. With only a game shell, UpdateObjects still sits between Update and PostUpdate. Use signed trunc(manager frame seconds × 1000), skip ≤0. Walk the model list without a visibility test, set current instance and callback, run PLAYING trackers, then sprites. This is a separate event phase from server ticks.

- `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update C 0x109b0`
- `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update C 0xee20`
- `recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects C 0x1970`
- `recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations C 0x1ac0`
- `recon/engine/DE/Shared/animtracker.cpp::trk_Update C 0x1060`

<a id="t11"></a>

### T11 · Short tracks and end time

After transition handling, count ≤1 forces cursor, fraction and current time to zero and returns without processing any string. A normal one-key non-loop never completes. For count ≥2 use the last key timestamp E, independent of the stored length L used on the wire. Save previous time and add delta as uint32. A held pose can stay indefinitely.

- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`
- `recon/engine/DE/Shared/model_construct.cpp::model_LoadAnimation S 0x1424d, C 0x36d60`

<a id="t12"></a>

### T12 · Strict key boundary

From the saved cursor scan in file order only while key.time < current time. Equality stops, including time zero on an initial zero step. Increment cursor and local key pointer after processing each key. Equal-timestamp keys fire together on the first step past them. A positive first step fires key zero on multi-key tracks. The pose may reach an event frame one tick before its sound.

- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey S 0x12b2`

<a id="t13"></a>

### T13 · Completion

For non-looping clips clamp time to min(time, E+1). IsStopped requires a current animation, looping off and time exactly E+1. Both playback APIs return MS_PLAYDONE (1) only then, otherwise 0. No clearing of PLAYING. At E the last pose can be visible while the last key is pending. At E+1 terminal callbacks already see done. The stopped test assumes a valid last key.

- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`
- `recon/engine/DE/Shared/animtracker.cpp::trk_IsStopped S 0x106f, C 0x1080`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetModelPlaybackState S 0x256fa`
- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetModelPlaybackState C 0xaee0`

<a id="t14"></a>

### T14 · One wrap per scan

Only when cursor == key count and looping, apply time %= E and reset cursor to 0. No second scan or pose repair. At E no wrap. Past E the terminal pose can persist with a small remainder. Prefix events wait for a later scan, even a zero-ms server scan with positive remainder. Skipped whole cycles do not replay. Multi-key E=0 has no modulo guard.

- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey S 0x12b2`

<a id="t15"></a>

### T15 · Frame pair and fraction

After a type-0 callback find the next type-0 frame, skipping others. If absent use this key twice. If time ≤ next.time use this key and next, otherwise use next twice. After scanning, equal pointers give fraction 0, else float(unsigned(time−prevKey.time)) / unsigned(curKey.time−prevKey.time), no clamp. Derive indices by pointer subtraction. No crossed key leaves the old pair in place. Thus after key 0 on [0,100,200], a step landing at 100 can show frame 1 with fraction 1 before key 100 fires.

- `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey S 0x12b2, C 0x1380`
- `recon/engine/DE/Shared/animtracker.cpp::trk_NextPositionFrame S 0x132c, C 0x1410`
- `recon/engine/DE/Shared/animtracker.cpp::trk_UpdatePositionInterpolant S 0x136c`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`

<a id="t16"></a>

### T16 · Silent seek

SetCurTime without transition first zeroes both times and indices and points both frames at the current clip start. Always rewind current time, frame, index and cursor, then scan requested ms with processing disabled. Transition handling still consumes this value first. On an ordinary multi-key scan both frame pointers take the first unpassed key, fraction 0. This can snap forward. Past the end the local pointer can be one-past even after modulo. No historical key dispatch.

- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurTime S 0x1099, C 0x10c0`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b, C 0x11e0`

## Key strings and callbacks

<a id="k01"></a>

### K01 · Key types and inline dispatch

The loader makes each file key type 0. For type 0, call the tracker string function only for nonempty text and a non-null function, independently of DOCALLBACKS. This happens after updating the clock but before choosing the new pair, advancing the cursor, wrapping or calculating the new fraction. Type 1 only invokes its own non-null callback if bit 4 is set. Other types do nothing. A node query in a callback can see the previous pose.

- `recon/engine/DE/Shared/model_construct.cpp::model_LoadAnimation S 0x1424d`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey S 0x12b2, C 0x1380`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b`

<a id="k02"></a>

### K02 · Server message gate

For each delivered string, resolve tracker user data. Require an object and FLAG_MODELKEYS (1<<19). For each parsed nonempty command dispatch MID_MODELSTRINGKEY (5) via the object's engine message function with ArgList and float 0. No flag means silent advancement. This lets two instances play the same file with different gameplay effects.

- `recon/engine/DE/MiniServ/S_Object.cpp::ServerStringKeyCallback S 0x1f2e1`
- `recon/engine/DE/MiniServ/S_Object.cpp::UpdateServerObjectStuff S 0x1f2ab`
- `recon/engine/units/managers/server_extradata.cpp::se_InitModel S 0x20058`

<a id="k03"></a>

### K03 · Callback mutation

The server checks the flag once per key and continues parsing its commands. There is no revision or life test between commands. After a callback the scanner increments the live cursor and its local key pointer. The current scan retains its original end index while next-position lookup uses the tracker's then-current animation. A script resetting playback can affect the rest of that scan. Invalid pointer combinations have no promised outcome.

- `recon/engine/DE/MiniServ/S_Object.cpp::ServerStringKeyCallback S 0x1f2e1`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame S 0x118b`
- `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey S 0x12b2`
- `recon/engine/DE/Shared/animtracker.cpp::trk_NextPositionFrame S 0x132c`

<a id="k04"></a>

### K04 · Command grammar

ConParse runs cp_Parse repeatedly. Skip literal spaces. Unquoted semicolons and control characters end a command. A leading double quote groups through the closing quote or NUL. Empty quoted tokens end token collection. Consume long tokens while truncating at 80 bytes. Stop at 30 arguments, dropping remaining text on that parse-limit return. Skip empty commands and deliver the final nonempty one. Quoted spaces and semicolons stay in one argument.

- `recon/engine/units/engine_avp2/conparse.cpp::ConParse::Parse S 0x4608, C 0x15a50`
- `recon/engine/units/engine_avp2/conparse.cpp::cp_Parse S 0x4691, C 0x15b40`
- `recon/engine/units/engine_avp2/conparse.cpp::cp_GetNextToken S 0x46ed, C 0x15bc0`

<a id="k05"></a>

### K05 · Client notification

The client uses the current model instance set by the list walk. Require CF_NOTIFYMODELKEYS (1<<1) in client flags and a client game shell. Call OnModelKey(instance, ArgList) once per nonempty parsed command. The server flag is irrelevant here. View effects can fire without a server MID_MODELSTRINGKEY.

- `recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations C 0x1ac0`
- `recon/engine/units/managers/C_Util.cpp::ClientStringKeyCallback C 0x1b50`
- `recon/engine/units/engine_avp2/conparse.cpp::ConParse::Parse C 0x15a50`

## Replicated and restored playback

<a id="n01"></a>

### N01 · Reliable animation switch

New models request MODELINFO. When sent, read an index byte with looping in bit 7 and a phase byte, low byte of floor(uint32(time × 255) / L) or 0 for L=0. No clamp. Client strips bit 7 and rejects an out-of-range clip as invalid server packet. Allow reset even for the same clip, set loop bit, switch, refresh dims, then silent-seek to floor(L × phase / 255). Transition requires the current object flag and an existing object. UnpackObjectChange processes this block before any new flags in the same record. A received seek can consume blend time. See servernet O02, O06–O07.

- `recon/engine/DE/MiniServ/S_Object.cpp::sm_GetNewObjectChangeFlags S 0x1edbd`
- `recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo S 0x1dc35`
- `recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange C 0x59a40`
- `recon/engine/units/engine_avp2/shellnet.cpp::SwitchModelAnim C 0x5a320`
- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurTime C 0x10c0`

<a id="n02"></a>

### N02 · Unguaranteed switch

NETFLAG_ANIMUNGUARANTEED suppresses reliable MODELINFO. UUF_ANIMINFO (0x1000) carries only the clip/loop byte. For an existing model call SwitchModelAnim with phase 0, transitions allowed and reset disallowed. Validate before the same-index early return, which even ignores loop-only changes. This caller does not propagate the return. Repeated motion updates preserve local phase. See servernet O09.

- `recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo S 0x1dc35`
- `recon/engine/DE/MiniServ/s_client.cpp::WriteUnguaranteedInfo S 0x1ca0d`
- `recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket C 0x5b410`
- `recon/engine/units/engine_avp2/shellnet.cpp::SwitchModelAnim C 0x5a320`

<a id="n03"></a>

### N03 · Save and restore clock

Save model index, current ms and tracker flags. In sm_CreateNextObject the native restore reads index, calls stream Write for the uninitialized local curTime, selects and seeks without transitions, then reads flags. There is no reliable saved-time restoration guarantee. Cursor, blend and previous reference are not serialized. See lifecycle C12.

- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveObjectData S 0xced6`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_CreateNextObject S 0xd89b`
- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurAnim S 0x10e1`
- `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurTime S 0x1099`

## Model node transforms

<a id="p01"></a>

### P01 · Node discovery

A node query needs a model object and current animation. Search the flat list in index order with UpperStrcmp and use the first matching node. Missing names fail. No hidden-node filter. Duplicate authored names resolve predictably even when hidden.

- `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode S 0xf39c, C 0x289e0`
- `recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeTransform S 0xf7a8, C 0x28e40`

<a id="p02"></a>

### P02 · Node enumeration

GetNextModelNode starts from INVALID_MODEL_NODE (unsigned −1), increments to 0 and returns DE_FINISHED at count. GetModelNodeName paradoxically requires a nonzero in-range index, a model and nonzero maxLen. It copies at most maxLen−1 with strncpy and does not force a final NUL. Index 0 can be found yet fail the public name query.

- `recon/engine/DE/Shared/impl_common.cpp::ic_GetNextModelNode S 0x1059a, C 0x2bcc0`
- `recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeName S 0x10601, C 0x2bd40`

<a id="p03"></a>

### P03 · Local key math

Read each 0x1c position/quaternion record raw. Use a + (b−a) × t componentwise. Compute raw quaternion dot, negate the second quaternion and dot when negative. If 1−dot > 0.00001f use weights sin((1−t)ω)/sin ω and sin(tω)/sin ω with ω=acos(dot), otherwise 1−t and t. Convert the result with the transposed formula using 2 / squared norm. Different input magnitudes affect in-between angles and muzzle arcs.

- `recon/engine/DE/Shared/model_construct.cpp::model_LoadAnimNode_36f60 S 0x14417`
- `recon/engine/DE/Shared/model_ops.cpp::model_GetNodeTransform S 0x14f57, C 0x382f0`
- `recon/engine/DE/Shared/impl_common.cpp::quat_Slerp S 0xf939`
- `recon/engine/DE/Shared/model_ops.cpp::quat_ConvertToMatrixTransposed S 0x14e40`

<a id="p04"></a>

### P04 · Single node hierarchy

Use tracker A and B animation tables for the requested index. Seed identity unless the requested model node has bit 4, then seed diagonal scale and translation from B. Walk leaf toward root while both nodes exist. At each bit-4 node where A and B node pointers differ, use A's frame for both keys. Otherwise use the two selected frames. Premultiply local rotation/translation onto the accumulator. Finally premultiply instance. Flagged sockets can hold old motion during a switch. [M, non-strict S MatMul 0x8670]

- `recon/engine/DE/Shared/model_ops.cpp::model_GetNodeTransform S 0x14f57, C 0x382f0`
- `recon/engine/DE/Shared/model_ops.cpp::quat_ConvertToMatrixTransposed S 0x14e40`

<a id="p05"></a>

### P05 · Bulk transform array

model_MakeTransforms starts at identity and the two embedded roots. Write parent × interpolated local in preorder, recurse children in A order with matching B children, then for bit 4 postmultiply only this node's output by linearly interpolated A/B diagonal scale and shift. Children keep the unadjusted parent. This path uses both frame keys even on flagged cross-clip nodes. [M, non-strict S MatMul 0x8670]

- `recon/engine/DE/Shared/model_ops.cpp::model_MakeTransforms S 0x14b68, C 0x37870`
- `recon/engine/DE/Shared/model_ops.cpp::ours_InterpolateAnimNodesRecursive S 0x14baf, C 0x37940`

<a id="p06"></a>

### P06 · Instance basis and scale

For a named world node form T × R × diagonal object scale. Negate column 2 before the hierarchy and again on the result, i.e. instance × F × chain × F where F flips Z. Extract translation column 3 first. If any scale component differs exactly from 1, normalize right and up independently, rebuild forward via VEC_CROSS(forward,up,right), meaning conventional right × up. No further orthogonalization or zero-length guard. Convert matrix to quaternion. Nonuniform scales affect the socket axis. [M, non-strict S MatMul 0x8670] [Q, non-strict C 0x28a40]

- `recon/engine/DE/Shared/geomroutines_includes.cpp::gr_SetupTransformation S 0xe2c6, C 0x272a0`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform S 0xf3df`
- `recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeTransform S 0xf7a8, C 0x28e40`
- `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix S 0xf670`

<a id="p07"></a>

### P07 · Quaternion extraction

Let d = ((m00+m11)+m22)+1. For d ≥ 1e−5f use w = sqrt(d)/2 and the three antisymmetric differences (m21−m12, m02−m20, m10−m01) × (0.5/sqrt(d)). Else select the largest diagonal i with strict comparisons X then Y then Z, j,k cyclic successors. Set s=sqrt(mii−(mjj+mkk)+1), qi=s/2. Multiply (mkj−mjk, mji+mij, mki+mik) by 0.5/s for w,j,k. No final normalization. Sign and off-axis results matter when reusing scaled bases. [Q, non-strict C 0x28a40 and 0x28fe0]

- `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix S 0xf670, C 0x29970`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupRotationFromMatrix S 0xf8f4`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform S 0xf3df`

<a id="p08"></a>

### P08 · Hidden node state

Resolve by name. Invalid models return DE_INVALIDPARAMS and misses DE_NODENOTFOUND. Unchanged Boolean state returns LT_NOCHANGE. Append a byte index to a 0xff-terminated list when hiding, compact through the terminator when showing. Only LT_OK dirties CF_ATTACHMENTS on the server. Hiding can suppress geometry without breaking node queries.

- `recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeHideStatus S 0x1067b`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetModelNodeHideStatus S 0x10724`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelNodeHideStatus S 0x255df`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_IsModelNodeHidden S 0x1adac`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_GetNumHiddenNodes S 0x1ad8e`

## Attachment sockets and transforms

<a id="a01"></a>

### A01 · Create a relationship

Require parent and child. Default socket = uint32 −1. Only a model with a non-null name performs a lookup, including an empty string. A miss returns DE_NODENOTFOUND. Allocate a 0x28 record, return 1 on allocation failure, prepend to the parent's list, store parent and child IDs and numeric socket. Copy supplied offsets verbatim. Absent rotation becomes (0,0,0,1). Absent position has no explicit store here and sb_Allocate can return reused bytes. Mark CF_ATTACHMENTS (0x100), optionally return the handle. No immediate move, duplicate, chain, physics or cycle check. A successful link can leave the child at its previous position.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateAttachment S 0x24781`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateAttachment S 0x1addb`
- `recon/engine/units/objectmgr/objectmgr.cpp::sb_Allocate S 0x1a1c`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_Init S 0x1a8c9`
- `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode S 0xf39c`

<a id="a02"></a>

### A02 · Find, unlink and free

Find requires two handles and output, clears output, resolves each child ID and returns the first matching relation (newest first) or DE_NOTFOUND. Remove rejects null, errors on missing parent, unlinks by pointer identity and frees just that record, marking the parent dirty on success. An unlink miss becomes DE_NOTFOUND. BaseTerm frees all links on this parent. No child destruction in these helpers. See lifecycle for removal scheduling.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_FindAttachment S 0x24968`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveAttachment S 0x2487a`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_RemoveAttachment S 0x1ae6e`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_RemoveAttachments S 0x1a367`
- `recon/engine/units/objectmgr/objectmgr.cpp::BaseTerm S 0x1a357`

<a id="a03"></a>

### A03 · Server relocation

At the MoveObject tail after clearing MOVING and handling change flags, iterate links and resolve each child. Skip missing IDs. Target parent position + raw world offset. Use child priority and recursively MoveObject with detach, carry standing objects and teleport, without SETCHANGEFLAG. No socket sample, scale or rotation update. The client movement hook is empty. A stationary parent's animated hand alone does not move this server body. See movement B05 for the relocation boundary.

- `recon/engine/DE/Shared/MoveObject.cpp::MoveObject S 0x15f5d`
- `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::MoveAttachments S 0x28ca7`
- `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::MoveAttachments C 0x6ab40`

<a id="a04"></a>

### A04 · Client attachment placement

On r_ProcessAttachment resolve child ID or return null. For model + socket other than −1 use that node's world pose, else parent pose. Add offset X, Y, Z sequentially along the parent object's right, up, forward, never scaled or rotated by the socket. cm_MoveObject(force=false) skips squared displacement <0.001. Convert rotation from R(offset) × R(base), then call cm_RotateObject even if movement was skipped. Return child. A turning wrist changes orientation without rotating the offset vector. Accepted moves refresh position and min/max bounds and, in a world, spatial indexing. [Q, non-strict C 0x28a40] on named sockets.

- `recon/engine/DE/win/render.cpp::r_ProcessAttachment C 0x44450`
- `recon/engine/units/managers/C_Util.cpp::cm_MoveObject C 0x26b0`
- `recon/engine/units/managers/C_Util.cpp::cm_RotateObject C 0x2860`
- `recon/engine/DE/win/render.cpp::MatMul C 0x1d2d0`

<a id="a05"></a>

### A05 · Attached child node query

On demand require a relation, resolvable endpoints, animated model child and matching child node. Failures here return DE_ERROR. A model parent needs a current clip and uses its socket directly, with no −1 fallback in this function. Non-model parent starts at zero position and identity rotation. Add the offset in parent object axes as in A04. Let B=R(offset) × R(base). Extract the child node using ic_SetupModelNodeTransform2 with null position and rotation and the parent's scale, including both Z flips. Extract translation v and quaternion q directly without the named-query scale cleanup. Add v along the axes of the quaternion extracted from B in X,Y,Z order. Return rotation from R(q) × B. No child relocation. [M, non-strict S MatMul 0x8670]

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetAttachedModelNodeTransform S 0x249e6`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform S 0xf3df`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform2 S 0xf7f7`
- `recon/engine/DE/Shared/geomroutines_includes.cpp::gr_SetupTransformation S 0xe2c6`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupTranslationFromMatrix S 0xf8da`
- `recon/engine/DE/Shared/impl_common.cpp::ic_SetupRotationFromMatrix S 0xf8f4`
- `recon/engine/DE/Shared/impl_common.cpp::quat_GetVectors S 0xeb82`

<a id="a06"></a>

### A06 · Client access to links

ProcessAttachments rejects a null parent and calls r_ProcessAttachment for every direct link in list order, ignoring missing children. GetAttachments requires the parent, buffer and both counts. Initialize counts to zero. Count every resolved child, copying up to capacity and returning both copied and total counts. Enumeration alone does not move anything. [Q, non-strict C 0x28a40] only for processing named nodes.

- `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::ProcessAttachments C 0x62b0`
- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetAttachments C 0x96e0`
- `recon/engine/DE/win/render.cpp::r_ProcessAttachment C 0x44450`

<a id="a07"></a>

### A07 · Link replication

For CF_ATTACHMENTS send each link in list order only with ≥30 packet bytes available. Write child word, socket dword, three float offsets and compressed rotation. End with word 0xffff. Client frees the old list and prepends each received record, reversing transmitted order. Models then replace the hidden list from a count byte and that many indices, terminating nonempty data with 0xff. A truncated update can remove previously visible links. See servernet O08 and M06.

- `recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo S 0x1dc35`
- `recon/engine/DE/Shared/impl_common.cpp::ic_WriteCompressRotation S 0x101aa`
- `recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange C 0x59a40`
- `recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressRotation C 0x2af60`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateAttachment C 0x42470`

<a id="a08"></a>

### A08 · Saved relationships

Save a word count of resolvable children with valid serialization IDs, then position offset, rotation offset, child serialization word and socket dword for each. After object creation and load messages, reject IDs ≥ object count, remap IDs and prepend via om_CreateAttachment. This can reverse sibling order and preserves numeric sockets. See lifecycle C12.

- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveAttachments S 0xd35e`
- `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreAttachments S 0xe05f`
- `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateAttachment S 0x1addb`

<a id="a09"></a>

### A09 · Visibility pass and child dispatch

Client render initialization binds r_ProcessAttachment. During visibility traversal the attachment callback processes the parent first. Software first requires parent flag 1, no 0x400 and a handler. Walk direct links in order, calling GetAttachmentObject before the child visibility or frame-code check. Only a resolved child with flag 1 and a different frame code gets its object handler called, then its frame code stamped. D3D's BSP prepass also uses this order for visible untagged parents with a handler, type other than 7 and flag 0x1000 clear. Thus child placement can run even when child rendering is skipped. [Q, non-strict C 0x28a40] for the named-socket calculation only.

- `recon/engine/DE/win/render.cpp::r_InitRenderStruct C 0x44e50`
- `recon/engine/DE/win/render.cpp::r_ProcessAttachment C 0x44450`
- `recon/renderer/common/world_visibility.cpp::r_ProcessObjectAttachments D 0x3f370, F 0x246f0, R 0x34ec0, W 0x20f30`
- `recon/renderer/common/world_visibility.cpp::r_DrawBspPrepass D 0x3f820, R 0x35350`
- `recon/renderer/common/world_visibility.cpp::r_VLTagPolies D 0x40340, F 0x24980, R 0x35f20, W 0x211d0`

## Animation dimensions and collision

<a id="d01"></a>

### D01 · Dimension source

Animation records are zeroed before load. With at least one key set each half-extent to max(−first.min, first.max) on that axis. Optional AnimDims overrides with one 12-byte vector per animation in order. Other key boxes do not resize a running body. Animation radius separately uses the larger length of animation min and max. A clip lacking AnimDims can still supply usable bounds.

- `recon/engine/DE/Shared/model_construct.cpp::model_InternalLoad S 0x13906, C 0x361e0`
- `recon/engine/DE/Shared/model_construct.cpp::model_LoadAnimation S 0x1424d, C 0x36d60`

<a id="d02"></a>

### D02 · User dimensions

For a model and valid clip index copy the stored animation half-extents in model units directly. No object scale, interpolation, current-frame bounds or change to collision. Bad object type or index returns DE_INVALIDPARAMS. Callers may ask about another clip before selecting it.

- `recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::GetModelAnimUserDims S 0xeaba, C 0x27df0`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetModelAnimUserDims S 0x21e54`

<a id="d03"></a>

### D03 · Server clip versus body

Server animation selection, reset and ScaleObject do not apply animation dimensions to the collision body. ScaleObject stores scale and marks CF_SCALE. An explicit SetObjectDims passes 0 and SetObjectDims2 passes SETDIMS_PUSHOBJECTS (1) to the physics service. A visual clip change alone cannot make a body fit under a door.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelAnimation S 0x25615`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_ResetModelAnimation S 0x25696`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::si_ScaleObject S 0x25201`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectDims S 0x21d3e`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectDims2 S 0x21d56`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetObjectDims S 0x217b4`

<a id="d04"></a>

### D04 · Collision on explicit resize

With valid inputs reject containers and world models. If squared dimension change <0.0001, succeed early. Direct resize assigns the requested vector. Push on a solid processes Y,X,Z with partial growth possible. Success requires squared residual <0.001. Failure copies achieved dimensions back to the caller. Changed bodies recompute radius = length(dims)+0.5 and squared length, detach support, update box and BSP. See movement M10 for growth and collision details. A blocked change can leave an intermediate shape.

- `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetObjectDims S 0x217b4`
- `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions S 0x17a10`
- `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectDims2 S 0x21d56`

<a id="d05"></a>

### D05 · Client automatic dimensions

After a local clip request, accepted network switch before seek, or a changed model scale, skip if CF_DONTSETDIMS (1<<2), no current animation, no current shell or no world. Otherwise multiply current clip dims componentwise by object scale, use object priority and ChangeObjectDimensions(push=false, trivialReject=true). The <0.0001 squared threshold and bounds refresh in D04 apply. This follows the target clip immediately even during a blend. No per-key resizing.

- `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelAnimation C 0xae00`
- `recon/engine/units/engine_avp2/shellnet.cpp::SwitchModelAnim C 0x5a320`
- `recon/engine/units/managers/C_Util.cpp::cm_ScaleObject C 0x24b0`
- `recon/engine/units/managers/C_Util.cpp::cm_UpdateModelDims C 0x25f0`
- `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions C 0x3cff0`

## OpenBlood2 divergences

Paths below are relative to `D:/Prog/OpenBlood2`. Each entry names the implementation or, for a missing rule, the closest integration point found. **Divergent** means the corresponding operation exists with a different outcome. **Missing** means a distinct operation or state is absent from the paths inspected. **Equivalent** applies to the stated scope. The first 41 entries are ranked by estimated player impact. Equal behavior follows for reference.

### High impact

**1. [T09 · Clock and server order](#t09) · divergent**

`src/game/session.cpp::GameSession::step_impl` · `src/game/server_models.cpp::ServerAdapter::advance_models` · `src/engine/model.cpp::advance_animation`

All object updates, physics and projectiles precede a separate snapshot pass over active models using double seconds × 1000. Move the tracker into each object visit before the timer, truncate per visit and eliminate the second advance. At 60 equal 1/60 s visits the native clock accrues 960 ms before wrapping.

**2. [T12 · Strict key boundary](#t12) · divergent**

`src/engine/model.cpp::advance_animation` · `src/game/server_models.cpp::ServerAdapter::advance_models` · `src/game/original/ViewWeapon.cpp::CViewWeapon::Update`

collect includes the upper endpoint and includes the initial left edge even at zero delta. Port the persistent cursor and strict comparison in trk_ScanToKeyFrame on both sides. Do not recover the cursor from sampled time.

**3. [T13 · Completion](#t13) · divergent**

`src/engine/model.cpp::advance_animation` · `src/game/server_models.cpp::ServerAdapter::initialize_model_services` · `src/game/original/ViewWeapon.cpp::CViewWeapon::PlayAnimation`

done latches at duration and suppresses further steps. Port trk_IsStopped and the +1 clamp, including the terminal callback ordering. Update consumers and time validation to allow E+1.

**4. [T06 · Transition clock](#t06) · missing**

`src/engine/model.cpp::advance_animation` · `src/engine/model.cpp::pose_interval`

No transition stage. A switch advances the new clip immediately. Port the opening block of trk_ScanToKeyFrame before advancing time. This also postpones attack and sound keys on flagged actors.

**5. [A04 · Client attachment placement](#a04) · divergent**

`src/engine/attachments.cpp::Objects::refresh_attachment` · `src/game/local_presentation.cpp::LocalPresentation::publish` · `src/engine/model.cpp::compose_rotation`

refresh_attachment rotates displacement by the selected socket and computes base × offset, overwriting both components unconditionally. LocalPresentation refreshes server records. Port r_ProcessAttachment on client copies with parent axes, offset-first rotation and the movement threshold.

**6. [K01 · Key types and inline dispatch](#k01) · divergent**

`src/engine/model.cpp::read_model` · `src/engine/model.cpp::advance_animation` · `src/game/server_models.cpp::ServerAdapter::advance_models`

advance_animation commits a whole step and returns text indices before any dispatch. There is no typed callback facility. Port trk_ProcessKey into the scan and invoke the game synchronously before writing the new pose.

**7. [T14 · One wrap per scan](#t14) · divergent**

`src/engine/model.cpp::advance_animation` · `src/engine/model.cpp::pose_interval`

The remaining-time loop replays all crossings, including a new zero key at exact duration, with 4096 loop/event limits and a 60 s input limit. Replace the loop with one forward pass and one modulo. Guard invalid zero divisors separately. This avoids extra shots and footfalls on hitches.

**8. [D04 · Collision on explicit resize](#d04) · divergent**

`src/game/server_adapter.cpp::ServerAdapter::ServerAdapter` · `src/game/server_physics.cpp::ServerAdapter::ResizeObject` · `src/game/original/AIState.cpp::AI_Mgr::SetAnimation` · `src/game/original/PlayerLocomotion.cpp::CPlayerObj::UpdateAnim`

Plain SetObjectDims just assigns. ResizeObject tests the whole shape atomically, shifts Y for gravity/player bodies and keeps the old shape on block. Player and AI react differently to rejection. Route each API through the corresponding Eng_SPhysicsLT::SetObjectDims and ChangeObjectDimensions path and preserve the achieved vector.

**9. [P03 · Local key math](#p03) · divergent**

`src/engine/model.cpp::read_model` · `src/engine/model.cpp::local_pose`

The loader normalizes each quaternion and conditionally conjugates it based on TransformInfo. local_pose uses normalized linear rotation and a(1−t)+bt. Preserve raw components for native interpolation, port quat_Slerp and quat_ConvertToMatrixTransposed and apply the basis change only once. Compare at t=0.25, since the midpoint can mask the error.

**10. [A03 · Server relocation](#a03) · divergent**

`src/game/server_physics.cpp::ServerAdapter::MoveObject` · `src/engine/attachments.cpp::Objects::refresh_attachment` · `src/game/session.cpp::GameSession::step_impl`

MoveObject excludes attached bodies. refresh_attachment instead writes a socket-derived pose during refreshes, including a session pass. Port SMoveAbstract::MoveAttachments at the movement tail. Separate stored server body from client drawing and explicit queries.

**11. [T05 · Switch endpoints](#t05) · missing**

`src/engine/model.h::AnimationTrack::reset` · `src/game/server_models.cpp::ServerAdapter::initialize_model_services`

Only a single clip and clock survive. Store both references and port trk_SetCurAnim. Use the same pair for rendering, gameplay node queries and attachments.

**12. [T15 · Frame pair and fraction](#t15) · divergent**

`src/engine/model.cpp::pose_interval` · `src/engine/model.cpp::sample_node_pose`

upper_bound chooses by continuous time, clamps t and cannot express held wrap or seek frames. Port trk_ProcessKey, trk_NextPositionFrame and trk_UpdatePositionInterpolant and pass stored indices to sampling.

**13. [T10 · Client clock and order](#t10) · missing**

`src/game/session.cpp::GameSession::step_impl` · `src/game/original/ViewWeapon.cpp::CViewWeapon::Update` · `src/client/network_state.cpp::NetworkWorldReceiver::sample`

View clips advance in weapon Update and remote motion is sampled from snapshots. No general client model pass found. Add cm_UpdateAnimations at the shell boundary with a separate local clock and ensure each local tracker advances once.

**14. [K05 · Client notification](#k05) · missing**

`src/game/original/ViewWeapon.cpp::CViewWeapon::Update` · `src/game/session.cpp::GameSession::step_impl`

ViewWeapon directly consumes FIRE_KEY and sound commands from collected indices. No generic opt-in client callback was found. Port ClientStringKeyCallback and route existing handlers through it once, avoiding duplicate delivery.

**15. [A05 · Attached child node query](#a05) · divergent**

`src/game/server_attachments.cpp::ServerAdapter::GetAttachedModelNodeTransform` · `src/game/server_models.cpp::ServerAdapter::GetModelNodeTransform` · `src/engine/object_pose.cpp::object_node_transform`

The fork refreshes and queries the child as an ordinary world model, using child scale, different product order and different error codes. Port si_GetAttachedModelNodeTransform and ic_SetupModelNodeTransform2. Guard unsupported model root sentinels. Do not substitute a mutable child pose for the explicit result.

**16. [P06 · Instance basis and scale](#p06) · divergent**

`src/engine/model.cpp::read_model` · `src/engine/object_pose.cpp::object_node_transform`

The loader already reflects Z and adjusts quaternion signs. object_node_transform scales position then rotates it and composes an unscaled rotation, rejecting nonpositive scale. Port gr_SetupTransformation and ic_SetupModelNodeTransform as a coherent pair. Remove duplicate basis conversion if operating on raw ABC values.

**17. [D05 · Client automatic dimensions](#d05) · missing**

`src/client/network_world.cpp::NetworkWorldReceiver::receive` · `src/client/collision.cpp::ClientCollisionWorld::resize` · `src/client/network_state.cpp::NetworkWorldReceiver::sample`

The receiver binds animation and hidden data. The separate collision resize takes an explicit size. No general clip/scale-to-client-dims hook found. Port cm_UpdateModelDims on switch and cm_ScaleObject on actual scale change, preserving client opt-out and no-push behavior.

**18. [K03 · Callback mutation](#k03) · divergent**

`src/game/server_models.cpp::ServerAdapter::advance_models` · `src/engine/model.h::AnimationTrack::reset`

advance_models breaks on revision or life changes before another key or command. Preserve the active command list and defer reclamation per lifecycle. Implement the native cursor changes with bounded indices. Test a reset in command one of a two-command key.

**19. [P04 · Single node hierarchy](#p04) · divergent**

`src/engine/model.cpp::sample_node_pose` · `src/engine/model.cpp::local_pose`

sample_node_pose walks a chain limited to 64 and evaluates root first from one clip. It omits the affine seed and bit-4 cross-clip rule. Port model_GetNodeTransform separately from bulk skinning, retaining the native multiply order.

**20. [A01 · Create a relationship](#a01) · divergent**

`src/game/server_attachments.cpp::ServerAdapter::CreateAttachment` · `src/engine/attachments.cpp::Objects::attach`

Requires output, offset and rotation, normalizes rotation, limits handle allocation, rejects chains, occupied children, several types and physics states, treats empty name as root and immediately writes the child pose. Port si_CreateAttachment and om_CreateAttachment, store a socket index and permit ordinary multi-link cases. Keep bounded cycle protection and initialize absent position safely.

### Medium impact

**21. [A09 · Visibility pass and child dispatch](#a09) · divergent**

`src/game/client_replication.cpp::capture_client_objects` · `src/client/object_scene.cpp::append_client_models` · `src/game/local_presentation.cpp::LocalPresentation::publish`

LocalPresentation refreshes before publishing. The fork captures an existing pose, parent and resolved bit. append_client_models hides unresolved links and submits stored poses. Add the r_ProcessObjectAttachments ordering to client traversal, with independent pose evaluation and per-pass child submission guards.

**22. [T08 · Loop bit](#t08) · divergent**

`src/game/server_models.cpp::ServerAdapter::initialize_model_services` · `src/engine/model.cpp::advance_animation`

The Boolean setter agrees but done remains latched and blocks the next advance. Derive stopped state on read, preserve cursor and resume via trk_ScanToKeyFrame.

**23. [T11 · Short tracks and end time](#t11) · divergent**

`src/engine/model.cpp::read_model` · `src/engine/model.cpp::advance_animation`

Loader rejects zero frames and keys beyond duration. Playback uses duration, can emit the lone key and marks even a looping zero-duration clip done. Freeze single keys and use E for playback. Retain safe malformed-input validation.

**24. [T07 · Explicit rewind](#t07) · divergent**

`src/game/server_models.cpp::ServerAdapter::initialize_model_services` · `src/engine/model.h::AnimationTrack::reset`

reset clears time and done, sets first and increments revision. It has no blend to preserve and revision affects event delivery. Port trk_Reset separately from selection and keep revision bookkeeping outside playback.

**25. [N01 · Reliable animation switch](#n01) · divergent**

`src/net/world_snapshot.cpp::encode_world_snapshot` · `src/client/network_state.cpp::NetworkWorldReceiver::sample`

Snapshots transmit u32 index, f64 time, looping, done, first and revision. Sampling interpolates nondecreasing times of matching revisions. Implement FillPacketFromInfo and SwitchModelAnim semantics at the presentation boundary, including quantization and same-clip reset.

**26. [T16 · Silent seek](#t16) · missing**

`src/engine/model.cpp::pose_interval` · `src/client/network_state.cpp::NetworkWorldReceiver::sample`

No silent seek cursor. Interpolating a received time does not reproduce this pose. Port trk_SetCurTime, represent one-past safely and never dereference it.

**27. [T04 · Client clip selection](#t04) · missing**

`src/game/original/ViewWeapon.cpp::CViewWeapon::PlayAnimation` · `src/engine/model.h::AnimationTrack::reset`

No general ci_SetModelAnimation counterpart found. The view-model helper resets only different clips and declines a finished repeat. Provide a client setter with ci_SetModelAnimation semantics, keeping game-level play guards in the caller.

**28. [P05 · Bulk transform array](#p05) · divergent**

`src/engine/model.cpp::fill_pose` · `src/engine/model.cpp::sample_vertices` · `src/engine/model.cpp::sample_skin`

fill_pose composes rigid single-clip poses. sample_vertices applies scale and shift to decoded deformations separately. Preserve the child isolation, add both clips and the post-order correction from ours_InterpolateAnimNodesRecursive. Do not apply deformation scale twice.

**29. [K04 · Command grammar](#k04) · divergent**

`src/engine/model_commands.h::model_commands` · `src/game/server_models.cpp::ServerAdapter::advance_models` · `src/game/original/ViewWeapon.cpp::CViewWeapon::Update`

model_commands treats whitespace including tabs as argument separators, rejects unclosed quotes and enforces 64 commands and 64 words instead. Port cp_GetNextToken, cp_Parse and ConParse::Parse specifically for model strings. Avoid changing unrelated script parsers.

**30. [A07 · Link replication](#a07) · missing**

`src/net/world_snapshot.cpp::encode_world_snapshot` · `src/client/network_world.cpp::NetworkWorldReceiver::receive`

Snapshots carry parent identity, attached/resolved indicators and per-node hidden bytes without socket and offsets. Carry the relation data required to reconstruct a client list. Apply full replacement and order rules from UnpackObjectChange, keeping existing transport framing.

**31. [A02 · Find, unlink and free](#a02) · divergent**

`src/engine/attachments.cpp::Objects::find_attachment` · `src/engine/attachments.cpp::Objects::detach` · `src/engine/objects.cpp::Objects::remove`

One back-reference per child replaces list search. Either endpoint's remove erases relations immediately, detach of zero returns DE_NOTFOUND. Port si_FindAttachment, si_RemoveAttachment and om_RemoveAttachments with parent-owned ordering and lifetime.

**32. [N02 · Unguaranteed switch](#n02) · missing**

`src/net/world_snapshot.cpp::encode_world_snapshot` · `src/client/network_state.cpp::NetworkWorldReceiver::receive`

The full motion track has no such switch mode. Add a no-reset branch before assigning the loop bit and start genuinely new clips at 0. The evidence here uses the strict standalone server writer.

**33. [P07 · Quaternion extraction](#p07) · divergent**

`src/engine/model.cpp::compose_rotation` · `src/engine/object_pose.cpp::object_node_transform`

compose_rotation normalizes a Hamilton product, bypassing extraction. Port quat_ConvertFromMatrix where the engine extracts a basis, particularly after scale removal and in attached queries.

**34. [D01 · Dimension source](#d01) · divergent**

`src/engine/model.cpp::read_model`

read_model requires AnimDims and rejects negative dimensions. Implement the model_LoadAnimation fallback before optional override in model_InternalLoad, preserving checks for malformed records.

**35. [A06 · Client access to links](#a06) · missing**

`src/engine/attachments.cpp::Objects::refresh_attachments` · `src/game/local_presentation.cpp::LocalPresentation::publish`

A global refresh processes all relations and reports any unresolved link as failure. No per-parent enumeration with separate counts found. Implement LTClientDE::ProcessAttachments and ci_GetAttachments against the client list.

**36. [T01 · Initial tracker](#t01) · missing**

`src/engine/model.h::AnimationTrack` · `src/game/server_models.cpp::ServerAdapter::advance_models`

Index 0, first=true, time 0 and looping=true agree. No independent playing or type-1 callback state. Port trk_Init and the two binding paths. Do not initialize a shared tracker twice.

### Low impact

**37. [P08 · Hidden node state](#p08) · divergent**

`src/game/server_models.cpp::ServerAdapter::GetModelNodeHideStatus` · `src/game/server_models.cpp::ServerAdapter::SetModelNodeHideStatus`

The fork uses per-index bytes, returns DE_NOTFOUND on a name miss and DE_OK even on idempotent assignments. Match ic_SetModelNodeHideStatus return values and send only changes. Check callers relying on idempotent success.

**38. [T03 · Server clip selection](#t03) · divergent**

`src/game/server_models.cpp::ServerAdapter::initialize_model_services`

Same-index and getter behavior agree. Invalid requests record an object failure, and a change calls reset without the transition decision or native dirty semantics. Keep the equality test, port si_SetModelAnimation and leave rejected clips running.

**39. [A08 · Saved relationships](#a08) · divergent**

`src/game/server_saves.cpp::ServerAdapter::save_objects` · `src/game/server_saves.cpp::ServerAdapter::restore_objects`

The fork stores node names and suppresses existing matching pairs, rejecting alternate parents. Preserve numeric socket and order for legacy saves and restore via a list insertion path that does not move bodies.

**40. [N03 · Save and restore clock](#n03) · divergent**

`src/game/server_saves.cpp::ServerAdapter::capture_save_record` · `src/game/server_saves.cpp::ServerAdapter::apply_save_record`

The fork deliberately persists time, looping, done and first, validates against duration and restores those fields. Keep safe modern saves. For legacy reads isolate the quirk, allow legal E+1 and rebuild state via silent seek. Never reproduce an uninitialized write.

**41. [P02 · Node enumeration](#p02) · missing**

`src/game/server_models.cpp::ServerAdapter::QueryModelNodeTransform` · `src/engine/object_pose.cpp::object_node_transform`

Named lookup exists, no corresponding iterator/name API found. Add ic_GetNextModelNode and ic_GetModelNodeName compatibility behavior with safe destination handling.

### Equivalent behavior

**[T02 · Clip lookup](#t02) · equivalent**

`src/game/server_models.cpp::ServerAdapter::initialize_model_services` · `src/engine/model.cpp::animation_index`

GetAnimIndex and animation_index already use first ASCII case-insensitive match and UINT32_MAX on misses. Keep this for authored ASCII names.

**[K02 · Server message gate](#k02) · equivalent**

`src/game/server_models.cpp::ServerAdapter::advance_models`

For live stable actors and ordinary commands, the same flag, per-command ArgList and engine message are present. Preserve this gate when moving dispatch. Timing, parser and mutation differ separately in T09, K01, K03 and K04.

**[P01 · Node discovery](#p01) · equivalent**

`src/engine/object_pose.cpp::object_node_transform` · `src/game/server_models.cpp::ServerAdapter::GetModelNodeTransform`

For live ordinary models with valid outputs and nonempty ASCII names, object_node_transform also takes the first case-insensitive match. Keep that search. Attached refresh and scale checks are separate differences.

**[D02 · User dimensions](#d02) · equivalent**

`src/game/server_models.cpp::ServerAdapter::GetModelAnimUserDims`

Valid requests and error status agree. Preserve the unscaled copy. The fork additionally zeroes a supplied output before failure. The equivalence concerns successful values and status only.

**[D03 · Server clip versus body](#d03) · equivalent**

`src/game/server_models.cpp::ServerAdapter::initialize_model_services` · `src/game/server_activation.cpp::ServerAdapter::ScaleObject` · `src/game/original/AIState.cpp::AI_Mgr::SetAnimation` · `src/game/original/PlayerLocomotion.cpp::CPlayerObj::UpdateAnim`

For valid ordinary models, the service boundary agrees. AI_Mgr explicitly multiplies authored dimensions by scale and the player requests dimensions separately. Keep this separation. The resize result differs under D04.
