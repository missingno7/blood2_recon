# Blood II client engine contract

This is a static porting reference for the released ClientShellDLL source and the OpenBlood2 client. There are **248 rules**. Of these, 220 cover engine calls found in project sources, two cover inline interface accessors and 23 cover dispatch through 22 shell callbacks (OnEvent has separate renderer and disconnect rules). Three more entries are isolated in the source-only appendix. The comparison and TSV use identical rule names. Start with [the five regression cases](#five-regression-cases), [the callback schedule](#callback-schedule), or [OpenBlood2 divergences](#openblood2-divergences).

## Scope and evidence

I matched table assignments and virtual declarations against member uses in `assets/blood2src/ClientShellDLL`, including project-shared code, and checked receivers against `ClientShellDLL.dsp`. The caller following each signature is a released-source witness relative to that directory. This is a conservative source inventory, including conditional paths. It does not establish which options shipped or that every call ran. `Menu.cpp` is absent from the project. Its three unique matching API calls are listed separately. It also mentions PlaySoundLocal, absent from the released interface. The other GetPos calls refer to game objects such as the player camera. No direct SpriteControl, DStream or LMessage method use was found. The game uses CSBase readers and writers. Common()->GetPointShade calls the common interface directly, while GetPointStatus goes through the client virtual.

The factory creates LTClientDE, fills the table, installs the manager, then allocates common and physics services. The chain is **196 ci_Init assignments → 31 cis_Init assignments → 5 tmgr_Init assignments**. The assignment count describes initialization. It does not specify byte offsets. The 220 project calls comprise 161 main/system slots, 5 text slots, 14 other client virtuals, 25 CSBase calls including StartHMessageWrite, 13 physics methods and 2 common methods. Public types, including default arguments where declared, come from `assets/blood2src/AppHeaders/{client_de,CSBase,common_de,physics_lt,clientshell_de}.h`. Inline accessors are witnessed by the factory and header lines 115–116, without inventing standalone RVAs.

`recon/engine/units/clientde_impl/clientde_impl.cpp::CreateLTClientDE @ 0x4c40` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_Init @ 0x6e00` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_Init @ 0xb7e0` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_Init @ 0x670d0`

Addresses are **Client.exe RVAs** except for the explicitly labelled d3d.ren witnesses from `recon/state/d3d.ren.tsv`. Every unqualified recon citation resolves to an EXACT_MATCH row of `recon/state/Client.exe.tsv`, including shared or embedded-server code when cited. The first witness on each API rule is the implementation to port. Following references support delegated steps. Inline operations are covered by their containing function. C++ names, reconstructed fields and flag names are source interpretations. Exactness applies to that function, never automatically to callees or driver implementations. An explicit NON-STRICT label marks a dependent body outside accepted rows. See [the semantic audit](../semantic/AUDIT.md) for the residuals. The named source locations in OpenBlood2 are inspection targets, without build or runtime claims.

### Reading a rule

* Unless a rule gives a later phase, it executes synchronously on the calling thread. Only the indicated callback paths dispatch to the script. In particular a direct pose setter does not synthesize a packet callback. Delegation to a selected driver preserves its return unless a mapping is stated. The API boundary ends at that driver.
* **Null, wrong kind and stale are distinct.** A required pointer is dereferenced or forwarded without a protective check at this boundary. Do not infer a defined result for dangling pointers, invalid nonzero addresses, undersized buffers or unguarded nulls. A checked early exit leaves outputs/state unchanged except where writes precede it. In sound handle lookups the client path treats a non-null pointer as an instance and tests PLAYSOUND_CLIENT directly. “Unresolved” means a null handle or failed client-bit test, never a promise that a freed pointer is safe. `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::FindSoundInstance @ 0x62140` A void no-op has no failure result. Borrowed outputs remain owned by the originating object or packet. Use safe storage when reproducing observable behavior.
* OK is DRESULT 0, generic error 1. DBOOL true indicates success only where specified. Codes from `de_codes.h` include 21 not in world, 26 cannot remove server object, 35 sound init failure, 42 invalid world file, 44 invalid server packet, 48 unable to restore video, 49 server error, 59 node missing, 60 invalid parameters, 61 not found, 62 already exists, 63 disconnected, 64 inside, 65 outside, 70 unchanged, 72 kept same mode, 73 uninitialized, 74 already in 3D, 75 outside 3D and 83 no 3D provider. “Require renderer” fails with 73 first. “Require 3D” fails with 75 after renderer check. Colors, pointers, floats, status masks and booleans are distinct return domains.
* Use 32-bit Windows widths. Byte, word and DWORD are 8, 16 and 32 bits. Bit values are masks unless marked as bit indices. Time is in seconds unless noted. Positions use world units, rotations use radians and quaternion components, 2D coordinates use pixels. Collision internals and server object lifetime are in [movement](../movement/SPEC.md) and [lifecycle](../lifecycle/SPEC.md). [Server networking](../servernet/SPEC.md) covers transport, clocks and prediction beyond the client call boundaries.

## Five regression cases

These proposed checks are ranked by likely player impact. The named entries below supply the witnesses and fork locations.

1. **UpdateMovement and MoveObject.** Seed a nonzero caller offset on a sleeping body. It survives the API call. On an active body separate velocity integration from collision. The released `MoveMgr.cpp#L1196` moves only for offset squared **> .01**, captures velocity before the move and passes flags zero. Its own frame cap is .1 s at lines 1315–1316. OpenBlood2's CMoveMgr::Update splits the capped interval into ceil(duration × 120) steps and MoveLocalSolidObject resolves even tiny displacement. Port Eng_CPhysicsLT::UpdateMovement and CalcMotion first, then match the shell threshold. See movement F04–F08.
2. **Moving and rotating platforms.** Set an existing solid world model moving and turning under a local rider. The callback sees the old pose, a one-entry push list and false teleport. New, teleported or snapped rotation must suppress the respective ordinary push. In `BloodClientShell.cpp#L2783` the callbacks delegate to `MoveMgr.cpp#L1460` and line 1488. Both exclude the client object and the movement proxy and require a live proxy, API, OT_WORLDMODEL and FLAG_SOLID. Port pd_OnObjectMove, pd_OnObjectRotate and both push methods together.
3. **Message and frame order.** Place a grouped message before a new object's state and attached effect. Expect OnMessage, immediate initial pose callbacks for fields present, then SpecialEffectNotify, then the update phases. Verify the inactive branch separately. Preserve the synchronous dispatch boundaries of CClientShell::Update and ProcessPackets in GameSession::step_impl.
4. **Fire and reload animation.** Test at the last authored key, then one millisecond later, with and without looping. A selected clip can be restarted even if its index is unchanged. Check that FIRE_KEY arrives during key scan, before the next position-frame selection. `BloodClientShell.cpp#L5655` routes independently to matching right and left weapons. Port trk_SetCurAnim, trk_IsStopped, trk_ProcessKey and ClientStringKeyCallback.
5. **Flashlight and effect rays.** Test a direction length of 0.000009 and a hit 10,001 units away. Neither qualifies. Check the caller-visible endpoint after a miss. Port ci_CastRay and i_IntersectSegment. The shell casts with INTERSECT_OBJECTS, uses max(10,distance) and sets radius to .4 times that length. In `FlashlightFX.cpp#L119`, successful GetPointShade returns **zero** so the branch using the color is skipped. The normal minimum is (100+32)/255, compared against (1000−distance/2)/1000. An error takes the branch without a guaranteed output. OpenBlood2's fixed minimum agrees on ordinary success despite its comment describing failure. Adding shade must preserve this inversion.

## Callback schedule

1. **Manager frame.** Reset counters and optionally force light scale white. Only active clients sample time. Sleep follows sampling, then synchronize music and sound enable changes. Unless the demo console is up, forward downs then ups. Only active clients gather commands. Normal gather clears the other 255-byte bank, polls unless tracking, applies clear/disable, scans 0..254 and swaps before callbacks. Tracking alone can retain old axes. Playback instead reads three floats and byte changes, rejects count or index 255, toggles bank zero and rebuilds held IDs. The manager forwards changes before sending held commands for an open world. In recording mode store tag 1, three floats, byte change count then byte indices. Frame time records use tag 0 and client float seconds. Stop records tag 2. `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::StopDemo @ 0x1dee0`

   `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::UpdateFrameTime @ 0x1e250` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput @ 0x1df60` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardMessagesToScript @ 0x1e60` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ProcessAllInput @ 0xf0c0` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardCommandChanges @ 0x1f00`

2. **Connected path.** Network update, optional embedded server update, zero game delta, drain packets, derive game delta from last game time, active prediction, PreUpdate then Update. Only active clients advance engine objects and then world surface effects when loaded. Call PostUpdate even when inactive. Refresh frame client object if present. Server or packet failure returns with disconnect before normal callbacks and the manager returns via cm_ProcessError. With a script but **no session** the sequence is PreUpdate → Update → UpdateObjects → PostUpdate with no activity test. The manager then updates enabled valid sound, handles console keys and performs diagnostics/pacing. Client GetFrameTime is separate from packet game delta.

   `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update @ 0x109b0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/managers/C_Util.cpp::cm_ProcessError @ 0x1dc0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::UpdateAllSounds @ 0xf2a0` · `recon/engine/units/engine_avp2/ClientShell.cpp::cs_UpdateSurfaceEffects @ 0x10c10`

3. **Packet callback order.** Drain in retrieval order, stopping on first handler error and ending retrieval even on failure. Unknown top-level IDs go to file handling. A group uses one-byte lengths including the inner packet ID, zero terminates, oversized length gives 44, unknown grouped IDs are skipped. Reliable updates process this group before object, sound and removal records. Within an object change scale precedes position, rotation and attachments. New-object SFX is delivered after unpack. A deferred pose may still be pending when the script sees another message. OnMessage is the client handler at 0x5b780, distinct from the embedded server handler.

   `recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::ProcessPackets @ 0x5cc20` · `recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::InitHandlers @ 0x59110` · `recon/engine/units/engine_avp2/shellnet.cpp::OnPacketGroupPacket @ 0x59440` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket @ 0x59620` · `recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange @ 0x59a40` · `recon/engine/units/engine_avp2/shellnet.cpp::OnMessagePacket @ 0x5b780`

4. **Pose schedule.** Prediction queues only when enabled, existing, no teleport (also no snap for rotation) and server period nonzero. Replace its list link, save target and set remaining time to period × multiplier. Otherwise dispatch immediately. In the enabled immediate path unlink and zero remaining before callback. In the disabled move path cache target after applying it. During pd_Update clamp negative elapsed time to zero, visit moving list then rotating list. Fraction = min(remaining,elapsed)/remaining, including a zero elapsed step. Lerp positions, slerp rotations. Call with false, commit, subtract consumed time, then on completion cache actual pose and unlink. Unguaranteed pose updates pass false for both input booleans. OpenBlood2 receiver interpolation mixes and normalizes quaternion components in `src/client/network_state.cpp::mix` and lacks these mutation points.

   `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove @ 0x43d50` · `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate @ 0x43ed0` · `recon/engine/units/engine_avp2/predict.cpp::pd_Update @ 0x44040` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket @ 0x5b410`

5. **Engine objects.** Surface sprites use unsigned game milliseconds. Models then sprites use positive truncated client milliseconds. Particles use positive client ms to gate work, advance sprite by ms and integrate positions using frame seconds. Grids test nonzero ms. Both clear 0x20000000 and 0x10, skip unless prior flags included 8 or 0x20000000, except changed particles also run. Processed systems set 0x10. Changed count or movement forces particle relocation before resetting count. Dirty lines relocate then clear dirty. This all happens between Update and PostUpdate when the object pass runs. The released PostUpdate draws a loading screen and flips immediately in loading/waiting states (`BloodClientShell.cpp#L2936`). A model key can therefore affect the same displayed frame. The released CBloodClientShell inherits empty PreUpdate and DemoSerialize, OnTouchNotify returning LT_OK and SRand calling srand(123) from AppHeaders/cpp_clientshell_de.h lines 55–70. The engine still dispatches these callbacks.

   `recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects @ 0x1970` · `recon/engine/units/cobject/cobject_wave.cpp::UpdateAnimations @ 0x1bf0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations @ 0x1ac0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems @ 0x19b0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdatePolyGrids @ 0x1c50` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateLineSystems @ 0x1cd0`

### Removal and weapon ownership

The released movement proxy sets CF_DONTSETDIMS plus CF_NOTIFYREMOVE (`MoveMgr.cpp#L1392`). The weapon view sets CF_NOTIFYMODELKEYS (`ViewWeapon.cpp#L1356`). When notified of removal, `BloodClientShell.cpp#L5622` clears the first matching right hand, left hand, seeing eye or orb reference. Otherwise an existing creature gets the chance to detach for an enemy or server-object match. Only the no-creature branch invokes RemoveSpecialFX. Replicating only a final absent owner can lose this distinction. The callback is synchronous between detach and removal from the object map.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectClientFlags @ 0x9a90` · `recon/engine/units/managers/ClientMgr.cpp::cm_RemoveObjectFromClientWorld @ 0x10050` · `recon/engine/units/managers/C_Util.cpp::ClientStringKeyCallback @ 0x1b50` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateModelDims @ 0x25f0`

## Startup sequence

StartGame calls StartShell. Stop the demo and delete old session first, create and initialize replacement, store request type and lower console. Type 2 uses main driver, bit 1 lobby join else require session pointer (60). Type 3 looks up internet and connects to TCP address. Missing required driver gives 73. Both remote paths install driver after join success. Type 0 hosts via selected driver with lobby bit or normal host call. Lobby failure maps to 1. Other join, host and connect errors propagate. Other types follow local path. Recording takes priority over playback, clears the request world name after successful start, as does playback. Local startup creates server, passes nonempty game info, adds resources, listens locally, transfers host driver when present, connects local drivers and pumps network. Add/listen failure gives 49. Start a nonempty world with load objects and run world at current client time. World-start failure stores error, deletes candidate and returns 49. Playback copies back the saved world name. Publish shell only after success, initialize server console state and file connection, then send guaranteed HELLO with narrowed client-data word length and bytes. Return OK without checking delivery.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::StartShell @ 0xe4c0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::EndShell @ 0xea60` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Init @ 0x104a0` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::StartupClient @ 0x10620` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::StartupLocal @ 0x10630` · `recon/engine/units/managers/ClientMgr.cpp::cm_OnEnterServer @ 0xf990`

## Shared call details

### Model callback and player visibility

On the D3D path, model setup adds scene light and, unless object flag 0x200 is set, dynamic light. Apply global scale then clamp each channel to 0..255. Before inverse light is calculated, copy the object flags and pointer, set hook flags to 1, and invoke the current scene hook with the user pointer if registered. Its light pointer aliases the current frame light. This ordering is specifically verified for d3d.ren.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelHook @ 0x6af0` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render @ 0xfb40` · `d3d.ren recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState @ 0x10840` · `d3d.ren recon/renderer/d3d/d3d_model_core.cpp::ours_InvokeModelHook_010630 @ 0x10630`

The released `BloodClientShell.cpp#L296` default hook, installed at line 1230, reads user flags. The first matching branch wins. Night goggles with bit 10 clear texture use and replace RGB with (0,255,0). Bit 7 makes all channels clamp(128+128 sin(πt),0,255). Bits 8 then 9 use g=clamp(192+64 sin(12πt),0,255), with red or green respectively set to g and both other channels 255−g. Time t is client seconds. These are shell-source effects using `Shared/ClientServerShared.h` masks. OpenBlood2's `src/app/model_lighting.cpp::ModelLighting::apply` lines 190–199 reproduce the green override. Test all three pulse cases with goggles disabled, including objects marked unlit.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectUserFlags @ 0x9990` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetTime @ 0x9250`

### Particle update flags

The client particle pass gates by object flags and changed count as in the schedule. Within the selected update, PS_DUMB (8) returns before simulation. PS_NEVERDIE (4) skips lifetime aging. Otherwise subtract frame seconds first and remove only if lifetime <0. Integrate local position with old velocity, expand bounds, then add gravity × dt to vertical velocity. PS_BOUNCE (1) makes one vertical segment from system origin down 400 units. On hit the local floor is plane.normal.y × plane.distance minus origin.y. For negative vertical velocity and position strictly below that floor, clamp Y and multiply vertical velocity by −.5. PS_SHADOWS (2) has no branch in this integrator. `src/engine/particles.cpp::advance_particles` agrees on ordinary lifetime and integration order. Add the flag branches and system-wide bounce test around it.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetupParticleSystem @ 0xa1b0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems @ 0x19b0` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_UpdateParticles @ 0x43590` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IntersectSegment @ 0x49c0`

### Intersection sequence

The client segment path normalizes To−From, rejects normalized squared length below .5 or above 2, and selects polygon-reporting traversal for mask 4. There is no separate pre-division zero test here. Mask 1 enables object traversal on the main BSP. Search the fast-node list backward to the server partition. Mask 2 requires RAYHIT or SOLID on candidate objects. Quick sphere precedes optional user filter and then bounding box. Defer world models for further testing. World wins only at strictly smaller squared distance or when there is no object hit. Ties go to object. Both write hit point, plane, object and polygon. World supplies surface flags, object branch clears them. The filter can run synchronously inside both ray and segment calls.

`recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment @ 0x240fc` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersections @ 0x250c7` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersectionsHPoly @ 0x24fcf` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_CheckNodeObjectsClient @ 0x24f49` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_HandlePossibleIntersection @ 0x2454c` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_TestWorldModels @ 0x2517c`

### Message cursor and encoding

A writer requires a non-null message or returns 60. Scalar writes return OK after invoking the underlying write even if an overflow bit was set. Scalar null reads diagnose invalid parameters and use the explicit fallback on each entry. Normal packet limit is 1024, cursor and length start at 1. Byte zero is reserved. Typed writes require cursor+width **strictly below** maximum, append in little-endian order and increase both counters, else set error bit 4. Raw writes clip to remaining capacity and can reach the limit. Typed reads require end strictly below allocation size and at most logical length. On failure mark bit 2, no normal advance, no defined zero fallback for the uninitialized local. Auto-reset means when no bytes remain and flag bit 1 is clear, return cursor to 1. Raw string-pointer read is an exception. See each reader for non-strict dispatch. The separate out-of-line CPacket::WriteType(unsigned long) 0x23f70 and float 0x491d0 are NON-STRICT per the semantic audit. The scalar writer rows rely on the strict inlined LMessage bodies.

`recon/libs/packet/Packet.cpp::packet_Get @ 0x42700` · `recon/libs/packet/Packet.cpp::CPacket::Init @ 0x42820` · `recon/libs/packet/Packet.cpp::CPacket::WriteRaw @ 0x42ab0` · `recon/engine/units/managers/C_Util.cpp::CPacket::WriteType @ 0x1820` · `recon/engine/DE/NewNet/NetMgr.cpp::CPacket::ReadType @ 0x2c300` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadDWordFL @ 0x33aa0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadStringPointer @ 0x33920`

Compressed vectors pick largest absolute component A with strict replacement in X,Y,Z order. Remaining B,C are YZ, XZ or XY. Store A float then low words of trunc(abs(B or C)/abs(A) × 262143), then tag. Bits 7..6 encode dominant 0/1/2, bits 4..3 and 1..0 the two high pairs, bits 5 and 2 differing signs relative to A. No explicit zero-vector guard. Decode using signed A × reconstructed integer / **262144** and negate per tag. Selector 3 uses default X. This asymmetry affects repeated encoding of hit effects.

`recon/engine/DE/Shared/impl_common.cpp::ic_WriteCompressVector @ 0x29d80` · `recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressVector @ 0x2a160`

Sending retains only masks 0x80 and 0x40. Null recipient fails internally. An unguaranteed nonlocal send can return internal success without queuing when either queue exceeds ConnTroubleCount2. Otherwise clear send wait and OR retained flags with low six ID bits before lag/send. The EndMessage2 status does not expose that distinction.

`recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SendPacket @ 0x3f910` · `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::SendToServer @ 0x60e0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndMessage2 @ 0x64e0`

### Shared blit rules

When the renderer arrives, reset screen width/height and select RGB565 for buffer format zero, RGB555 otherwise. Red and blue drop three low bits. Green drops two in 565, three in 555. Pack red at bit 11 or 10, green at 5 and blue at 0. Restore the list in order, failing at the first failed surface. The per-surface conversion helper is non-strict.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RendererIsHere @ 0xdb40` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RestoreSurfaces @ 0xdbc0` · `NON-STRICT recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RestoreSurface @ 0xdc10`

Unscaled blits reject missing source or destination with 60. Shift destination when clipping a negative source origin and vice versa. Trim right/bottom to destination capacity and source extent. Empty/outside gives OK. For screen destination with a renderer blit callback, submit buffer, rectangles, low 16-bit key and transparent option as appropriate and return OK. Else lock source then destination, copy WORD rows, unlock in reverse order. A lock/draw failure gives 1. Pixel rectangles are half-open.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DoDrawSurfaceToSurface @ 0xc190` · `recon/engine/units/engine_avp2/interface_helpers.cpp::cis_ClipRectsNonScaled @ 0x2ffd0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_OpaqueDraw @ 0xc480` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_TransparentDraw @ 0xc510`

Scaling rejects null surfaces with 60. Missing rectangles mean full respective surfaces. For screen destination clip source first, divide clipped source extents by requested destination extents, truncate scaled destination overflow to adjust source. Visible and supported goes to BlitToScreen. Otherwise fall through to four-corner warp. Clamp source coordinates to [0,size−1], clip destination polygon to [0,size−1], invisible returns OK. Build scanline endpoints and return selected warp draw status. GDI text uses independently transparent fore/background, so two transparent colors leave pixels unchanged.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalScaleSurfaceToSurface @ 0xcae0` · `recon/engine/units/engine_avp2/interface_helpers.cpp::cis_ClipRectsScaled @ 0x2fe10` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalWarpSurfaceToSurface @ 0xcf80` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_DrawTextToSurface @ 0x67630`

### Transform precision boundary

For backed world models the forced or ordinary move path rebuilds transform and, unless FLAG_BOXPHYSICS, transforms BSP geometry. Rotation alone and the combined setter set up matrices without that extra call at this boundary. Where geometry is transformed, [the audit](../semantic/AUDIT.md) records native transformed Y summation (Z+Y)+X, Z (X+Y)+Z and plane dot (X+Z)+Y. Preserve that order near boundaries. Collision internals inherit the separate qualifications in movement/SPEC.md. Do not promote a non-strict helper based on its caller's result.

`recon/engine/units/managers/C_Util.cpp::cm_MoveObject @ 0x26b0` · `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel @ 0x39940` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject @ 0x2860` · `recon/engine/units/managers/C_Util.cpp::cm_MoveAndRotateObject @ 0x28c0`


## Per-function rules

[Session identity and shutdown](#session-identity-and-shutdown) / [Presentation and mode changes](#presentation-and-mode-changes) / [Resources and configuration](#resources-and-configuration) / [Input axes](#input-axes) / [Music and playlists](#music-and-playlists)

[Sound and listener](#sound-and-listener) / [Movie playback](#movie-playback) / [Resource strings](#resource-strings) / [Traces and hit selection](#traces-and-hit-selection) / [Commands and local variables](#commands-and-local-variables)

[Global texture pan](#global-texture-pan) / [Device capture and bindings](#device-capture-and-bindings) / [Clock, console and client identity](#clock-console-and-client-identity) / [Orientation and scene lighting](#orientation-and-scene-lighting) / [Client object handles and pose](#client-object-handles-and-pose)

[Camera state](#camera-state) / [Particles and line systems](#particles-and-line-systems) / [Polygrids, lights, containers and sprites](#polygrids-lights-containers-and-sprites) / [Model visibility and animation](#model-visibility-and-animation) / [Parsing, materials and hooks](#parsing-materials-and-hooks)

[Network services and lobby](#network-services-and-lobby) / [Surfaces and engine hooks](#surfaces-and-engine-hooks) / [World and replicated variables](#world-and-replicated-variables) / [Virtual rotation helpers](#virtual-rotation-helpers) / [Server sends, attachments and single particles](#server-sends-attachments-and-single-particles)

[Session discovery](#session-discovery) / [Message writers and readers](#message-writers-and-readers) / [Common model data and client physics](#common-model-data-and-client-physics) / [Text services](#text-services) / [Borrowed sub-interfaces](#borrowed-sub-interfaces)

[Shell callbacks in dispatch context](#shell-callbacks-in-dispatch-context) / [Source-only appendix](#source-only-appendix)

### Session identity and shutdown

#### StartGame

ClientDE · `DRESULT StartGame(StartGameRequest *pRequest)` · `BloodClientShell.cpp#L3952`

Replace the session synchronously. See startup sequence below for branches, request mutations and hello.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_StartGame @ 0x7560` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::StartShell @ 0xe4c0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::EndShell @ 0xea60` · `recon/engine/units/managers/ClientMgr.cpp::cm_OnEnterServer @ 0xf990`

#### GetGameMode

ClientDE · `DRESULT GetGameMode(int *mode)` · `BloodClientShell.cpp#L1614`

Write shell mode or 5 when absent. Always OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetGameMode @ 0x7580`

#### GetLocalClientID

ClientDE · `DRESULT GetLocalClientID(DDWORD *pID)` · `BloodClientShell.cpp#L4564`

Zero output first. No shell or ID 0xffff gives 63. Otherwise widen the word to DWORD and return OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetLocalClientID @ 0x75b0`

#### IsConnected

ClientDE · `DBOOL IsConnected()` · `BloodClientShell.cpp#L2516`

True exactly while a current session shell exists, even before an ID arrives.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IsConnected @ 0x75f0`

#### Shutdown

ClientDE · `void Shutdown()` · `BloodClientShell.cpp#L1022`

ShutdownWithMessage with empty format clears the exit message. Request quit only while processing window messages.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_Shutdown @ 0x7680` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ShutdownWithMessage @ 0x7640` · `recon/engine/DE/win/dsys_interface.cpp::dsi_OnClientShutdown @ 0x22410`

#### ShutdownWithMessage

ClientDE · `void ShutdownWithMessage( char *pMsg, ... )` · `BloodClientShell.cpp#L8078`

Format varargs in 500 bytes without a size check. Copy nonempty text into bounded exit storage with terminator or clear it. PostQuitMessage(0) only if processing window messages.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ShutdownWithMessage @ 0x7640` · `recon/engine/DE/win/dsys_interface.cpp::dsi_OnClientShutdown @ 0x22410`

### Presentation and mode changes

#### FlipScreen

ClientDE · `DRESULT FlipScreen(DDWORD flags)` · `BloodClientShell.cpp#L1109`

Require renderer. Bit 1 permits full console if up, else small console if line count positive. Then swap if still initialized. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FlipScreen @ 0x7690` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ShowDrawSurface @ 0xf190`

#### ClearScreen

ClientDE · `DRESULT ClearScreen(DRect *pClearRect, DDWORD flags)` · `BloodClientShell.cpp#L2744`

Require renderer. Copy and independently clamp edges to [0,width] or [0,height], or use whole screen. ForceClear ORs screen bit 1. Pass flags including render bit 2 to Clear. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ClearScreen @ 0x76f0`

#### Start3D

ClientDE · `DRESULT Start3D()` · `BloodClientShell.cpp#L2747`

Require renderer. Already in 3D gives 74, else begin and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_Start3D @ 0x7800`

#### RenderCamera

ClientDE · `DRESULT RenderCamera(HLOCALOBJ hCamera)` · `BloodClientShell.cpp#L2750`

Require renderer then 3D then live camera type or 60. Submit normal mode 1 with no object list. Ignore cm_Render refusal even for reentry. OK. Use current world context or zero, camera pose, both FOVs, full target or stored rect, light add and global scale.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RenderCamera @ 0x7890` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render @ 0xfb40`

#### StartOptimized2D

ClientDE · `DRESULT StartOptimized2D()` · `NetStart.cpp#L1217`

Require renderer and 3D. Call renderer start-2D and return OK, no additional nesting test.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_StartOptimized2D @ 0x7aa0`

#### EndOptimized2D

ClientDE · `DRESULT EndOptimized2D()` · `NetStart.cpp#L1219`

Require renderer and 3D. End optimized mode and return OK even without a paired wrapper test.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_EndOptimized2D @ 0x7b30`

#### End3D

ClientDE · `DRESULT End3D()` · `BloodClientShell.cpp#L2752`

Require renderer and 3D. End scene and return OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_End3D @ 0x7bc0`

#### GetRenderModes

ClientDE · `RMode* GetRenderModes()` · `MenuDisplay.cpp#L186`

Enumerate *.ren in find order excluding directories, accumulating DLL modes into a nullable list.

`recon/engine/DE/win/dsys_interface.cpp::dsi_GetRenderModes @ 0x21b60`

#### RelinquishRenderModes

ClientDE · `void RelinquishRenderModes(RMode *pModes)` · `MenuDisplay.cpp#L222`

Free nodes from head using saved next. Null is safe.

`recon/engine/DE/win/dsys_interface.cpp::dsi_RelinquishRenderModes @ 0x21c90`

#### SetRenderMode

ClientDE · `DRESULT SetRenderMode(RMode *pMode)` · `BloodClientShell.cpp#L1071` · **Non-strict dependency**

Terminate with backup. Failure requests shutdown with restoration error and returns 48. Save current mode, try new mode, then old on failure. Both fail gives 48, restored gives 72. Only new success clears shutdown and returns OK. See render events.

`recon/engine/DE/win/dsys_interface.cpp::dsi_SetRenderMode @ 0x21cd0` · `recon/engine/DE/win/render.cpp::r_TermRender @ 0x45650` · `recon/engine/DE/win/render.cpp::r_InitRender @ 0x45230` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RendererIsHere @ 0xdb40` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RestoreSurfaces @ 0xdbc0` · `NON-STRICT recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RestoreSurface @ 0xdc10`

#### GetRenderMode

ClientDE · `DRESULT GetRenderMode(RMode *pMode)` · `MainMenus.cpp#L134`

Copy entire global RMode including linkage into required output. OK.

`recon/engine/DE/win/dsys_interface.cpp::dsi_GetRenderMode @ 0x21cb0`

#### ShutdownRender

ClientDE · `DRESULT ShutdownRender(DDWORD flags)` · `NetStart.cpp#L1263`

Terminate with backup ignoring status, minimize for bit 1 then hide for bit 2, set shutdown true. OK.

`recon/engine/DE/win/dsys_interface.cpp::dsi_ShutdownRender @ 0x21e40` · `recon/engine/DE/win/render.cpp::r_TermRender @ 0x45650`

### Resources and configuration

#### GetFileList

ClientDE · `FileEntry* GetFileList(char *pDirName)` · `MenuCustomLevel.cpp#L86`

Null file manager yields null. Traverse mounted trees in list order up to 40. Keep first case-insensitive basename, prepend base/full path and directory/file type. Caller owns nodes.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetFileList @ 0x7c50` · `recon/engine/units/client_filemgr/client_filemgr.cpp::cf_GetFileList @ 0x4620` · `recon/engine/DE/Shared/impl_common.cpp::ic_GetFileList @ 0x2c0d0` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindFileInList @ 0x2c270`

#### FreeFileList

ClientDE · `void FreeFileList(FileEntry *pHead)` · `MenuBase.cpp#L709`

Free each linked entry in order. Null is safe.

`recon/engine/DE/Shared/impl_common.cpp::ic_FreeFileList @ 0x2c2b0`

#### GetWorldInfoString

ClientDE · `DRESULT GetWorldInfoString(char *pFilename, char *pInfoString, DDWORD maxLen, DDWORD *pActualLen)` · `BloodClientShell.cpp#L7146`

Open any-file ref or 61. Require version 0x38, skip two offsets, read length. Positive capacity copies at most capacity minus one plus NUL and reports truncated count. Zero capacity still writes NUL at index zero and reports stored length. Release stream, map parse failure to 42, else OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetWorldInfoString @ 0x7c70` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_GetInfoString @ 0x1bd80`

#### ReadConfigFile

ClientDE · `DRESULT ReadConfigFile(char *pFilename)` · `BloodClientShell.cpp#L8532`

Open text mode or 1. Dispatch each fgets chunk (500-byte buffer) immediately with flags 0 and SAVE variables. Close and OK regardless of command result.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ReadConfigFile @ 0x7d50` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_RunConfigFile @ 0x158e0`

### Input axes

#### GetAxisOffsets

ClientDE · `void GetAxisOffsets(DFLOAT *offsets)` · `BloodClientShell.cpp#L6867`

Copy exactly three floats from the last input gather without consuming them. Repeated reads within frame agree.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetAxisOffsets @ 0x7d90` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput @ 0x1df60`

### Music and playlists

#### InitMusic

ClientDE · `DBOOL InitMusic( char *szMusicDLL )` · `Music.cpp#L72`

Disabled music fails. Use supplied DLL or cdaudio.dll. Return whether the DBOOL-cast manager result equals zero.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_InitMusic @ 0x7df0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::AppInitMusic @ 0xea90`

#### SetMusicDirectory

ClientDE · `DBOOL SetMusicDirectory( char *szMusicDirectory )` · `Music.cpp#L128`

Invalid music false. Stop immediately before returning driver SetDataDirectory result.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetMusicDirectory @ 0x7e10`

#### InitInstruments

ClientDE · `DBOOL InitInstruments( char *szDLSFile, char *szStyleFile )` · `Music.cpp#L137`

Invalid false. Stop immediately even before testing instrument-set capability. If supported return driver DLS/style result else false.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_InitInstruments @ 0x7e40`

#### LoadSong

ClientDE · `DBOOL LoadSong(char *szSong)` · `Music.cpp#L173`

Invalid false. Lookup first, create only on miss. True iff found or created.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_LoadSong @ 0x7e80`

#### DestroyAllSongs

ClientDE · `void DestroyAllSongs()` · `Music.cpp#L213`

Invalid no-op. Else destroy all songs through manager.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_DestroyAllSongs @ 0x7ec0`

#### StopMusic

ClientDE · `void StopMusic( DDWORD dwBoundaryFlags )` · `BloodClientShell.cpp#L1657`

Invalid no-op. Forward boundary flags unchanged to Stop.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_StopMusic @ 0x7f40`

#### PauseMusic

ClientDE · `DBOOL PauseMusic()` · `BloodClientShell.cpp#L5691`

Invalid false. Return driver Pause with immediate boundary.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_PauseMusic @ 0x7f60`

#### ResumeMusic

ClientDE · `DBOOL ResumeMusic()` · `BloodClientShell.cpp#L5693`

Invalid false. Return driver Resume result.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ResumeMusic @ 0x7f80`

#### AddSongToPlayList

ClientDE · `DBOOL AddSongToPlayList(char *szPlayList, char *szSong)` · `Music.cpp#L147`

Invalid manager or either name null gives false. Lookup or create list, then song. Stop on failure leaving earlier creations. Return AddSongToList.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_AddSongToPlayList @ 0x7fa0`

#### PlayList

ClientDE · `DBOOL PlayList( char *szPlayList, char *szTransition, DBOOL bLoop, DDWORD dwBoundaryFlags )` · `Music.cpp#L306`

Invalid or null name or unknown list gives false. Optional transition is looked up then created if absent, failure false. Return driver result with transition, loop and boundary unchanged.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_PlayList @ 0x8060`

#### SetMusicVolume

ClientDE · `void SetMusicVolume( short wVolume )` · `BloodClientShell.cpp#L1162`

Invalid or no capability no-op. Forward signed volume without wrapper clamp.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetMusicVolume @ 0x8190`

### Sound and listener

#### InitSound

ClientDE · `DRESULT InitSound( InitSoundInfo *pSoundInfo )` · `BloodClientShell.cpp#L744`

Null descriptor gives 1. Copy request then clear results. RELOADSOUNDS preserves existing instances when present. Cap software request at 128, constrain 3D and software to shared 128 budget, set reverb result if supported, cap volume at 100. Propagate 35 for init failure, 83 for no 3D provider or OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_InitSound @ 0x8270` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Init @ 0x60b30`

#### GetSound3DProviderLists

ClientDE · `DRESULT GetSound3DProviderLists( Sound3DProvider *&pSound3DProviderList, DBOOL bVerify )` · `BloodClientShell.cpp#L665`

Clear output. Forward verify flag. Manager failure gives 1. Prepend independent nodes with bounded terminated names, capabilities and IDs, reversing provider order. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetSound3DProviderLists @ 0x81c0` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Get3DProviderLists @ 0x61610`

#### ReleaseSound3DProviderList

ClientDE · `void ReleaseSound3DProviderList( Sound3DProvider *pSound3DProviderList )` · `BloodClientShell.cpp#L702`

Delete linked nodes in order through next-provider field. Null safe.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ReleaseSound3DProviderList @ 0x8250`

#### SetSoundVolume

ClientDE · `void SetSoundVolume( unsigned short nVolume )` · `BloodClientShell.cpp#L1151`

Invalid manager or absent driver no-op. Narrow to byte before capping at 100. Set byte master from volume times 1.27 under lock.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetSoundVolume @ 0x82f0` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::SetVolume @ 0x62a00`

#### SetReverbProperties

ClientDE · `DRESULT SetReverbProperties( ReverbProperties *pReverbProperties )` · `BloodClientShell.cpp#L761`

Null 60, invalid or neither software nor 3D reverb 1. Apply selected fields only. Out-of-range acoustics becomes generic. Clamp volume 0..1, reflect 0..5 s, decay .001..20 s and damping 0..2. Mutate inputs except reflect. Changes except reflect trigger 3D environment, volume and decay updates. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetReverbProperties @ 0x8320` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::SetReverbProperties @ 0x63400`

#### PlaySound

ClientDE · `DRESULT PlaySound( PlaySoundInfo *pPlaySoundInfo )` · `BloodClientShell.cpp#L5979`

Absent client gives 1. Mutate required descriptor first, clearing TIME 0x20, ATTACHED 8 and TIMESYNC 0x200 and setting CLIENT 0x100. Resolve client sound at offset 0 ms. Invalid/disabled audio or unresolved file gives 1. Then clear output handle on manager entry. FILESTREAM 0x400 requests stream. CLIENTLOCAL 0x800 with bound listener or neither spatial bit selects local. Else ambient 1 wins over 3D 2. Local uses listener, radii 5/10. Spatial uses requested position and inner radius, outer plus .01. Volume 100 unless control 0x40. Init sets client handle to instance and starts duration timer even without GETHANDLE. Append only if count <128, else terminate instance and return 1. Buffer/allocation failures give 1. Otherwise return init result.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_PlaySound @ 0x83c0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::PlaySound @ 0xf1e0` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::PlaySound @ 0x62bd0` · `recon/engine/units/engine_avp2/SoundInstance.cpp::CSoundInstance::Init @ 0x5ed20` · `recon/engine/units/engine_avp2/SoundInstance.cpp::CLocalSoundInstance::Init @ 0x5f880` · `recon/engine/units/engine_avp2/SoundInstance.cpp::CAmbientSoundInstance::Init @ 0x5fac0` · `recon/engine/units/engine_avp2/SoundInstance.cpp::C3DSoundInstance::Init @ 0x600a0`

#### PauseSounds

ClientDE · `void PauseSounds( )` · `BloodClientShell.cpp#L1662`

Invalid manager no-op. Pause each non-null instance in ascending slot order. Silence if playing. First pause stores remaining timer and sets flag 0x20. Increment nesting count.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_PauseSounds @ 0x8570` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Pause @ 0x63360` · `recon/engine/units/engine_avp2/SoundInstance.cpp::CSoundInstance::Pause @ 0x5f030`

#### ResumeSounds

ClientDE · `void ResumeSounds( )` · `BloodClientShell.cpp#L7597`

Invalid manager no-op. Resume non-null instances in ascending slot order. Ignore per-instance error for absent pause. Decrement count and only at zero clear 0x20, restore timer, zero saved time.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ResumeSounds @ 0x8580` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Resume @ 0x633b0` · `recon/engine/units/engine_avp2/SoundInstance.cpp::CSoundInstance::Resume @ 0x5f060`

#### GetSoundDuration

ClientDE · `DRESULT GetSoundDuration( HSOUNDDE hSound, DFLOAT *fDuration )` · `CommLink.cpp#L315`

Missing client or invalid sound manager returns OK without writing. Else null handle/output or missing client instance/buffer gives 60. Write buffer ms divided by 1000 and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetSoundDuration @ 0x8590` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::FindSoundInstance @ 0x62140`

#### IsDone

ClientDE · `DBOOL IsDone( HSOUNDDE pSoundHandle )` · `StatusBar.cpp#L1668`

No client or unresolved client sound means true. Otherwise test DONE flag.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IsDone @ 0x8690` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::FindSoundInstance @ 0x62140`

#### KillSound

ClientDE · `void KillSound( HSOUNDDE pSoundHandle )` · `BloodClientShell.cpp#L577`

No client or unresolved client handle no-op. Else remove that instance now, moving the final entry into its vacated slot and updating the index.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_KillSound @ 0x86c0` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::FindSoundInstance @ 0x62140` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::RemoveInstance @ 0x62010`

#### SetListener

ClientDE · `void SetListener( DBOOL bListenerInClient, DVector *pPos, DRotation *pRot )` · `BloodClientShell.cpp#L6777`

Compare position to last listener. Teleport only for squared distance >1048576. Pass null axes if client-bound or no rotation, else quaternion forward and up into manager forward and right slots. Store binding first. Invalid/disabled or client-bound stops explicit update. Copy supplied position, also last if teleport. Copy axes and cross for third. Ignore result.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetListener @ 0x86f0` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::SetListener @ 0x63150`

### Movie playback

#### StartVideo

ClientDE · `DRESULT StartVideo(char *pFilename, DDWORD flags)` · `BloodClientShell.cpp#L7775`

One movie. Require renderer, DirectDraw/backbuffer, Smack API, successful open, display and system surface. Failure 11. Open flags 0xfe000 OR ((flags AND 2) shifted 19), clear and center native-size surface, retain flags, OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_StartVideo @ 0x8940` · `recon/engine/DE/win/de_video.cpp::vid_StartVideo @ 0x1d5f0`

#### StopVideo

ClientDE · `DRESULT StopVideo()` · `BloodClientShell.cpp#L7857`

Close live movie, release surface, unload module, clear backbuffer. OK even idle.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_StopVideo @ 0x8960` · `recon/engine/DE/win/de_video.cpp::vid_StopVideo @ 0x1d910`

#### UpdateVideo

ClientDE · `DRESULT UpdateVideo()` · `BloodClientShell.cpp#L7962`

Always OK. Missing state no-op. If due, lock, decode if lock succeeds and unlock. Blit even while waiting, bit 1 stretches otherwise centered/clipped. If due, stop on frame count minus one else advance one.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_UpdateVideo @ 0x8970` · `recon/engine/DE/win/de_video.cpp::vid_UpdateVideo @ 0x1d970`

#### IsVideoPlaying

ClientDE · `DRESULT IsVideoPlaying()` · `BloodClientShell.cpp#L7964`

Live Smack handle gives 12, absent 13 regardless of presented frame.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IsVideoPlaying @ 0x8980` · `recon/engine/DE/win/de_video.cpp::vid_IsVideoPlaying @ 0x1d960`

### Resource strings

#### FormatString

ClientDE · `HSTRING FormatString(int messageCode, ...)` · `BloodClientShell.cpp#L799`

Need client resource module. Load ID into 5000-byte temp then FormatMessage with varargs. Failure null. Wrap result, free temporary, return owned HSTRING.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FormatString @ 0x8990` · `recon/engine/DE/win/stringmgr.cpp::str_FormatString @ 0x643d0` · `recon/engine/DE/win/stringmgr.cpp::str_CreateString @ 0x644a0` · `recon/engine/DE/win/stringmgr.cpp::str_FreeStringBuffer @ 0x64490`

#### CopyString

ClientDE · `HSTRING CopyString(HSTRING hString)` · `BloodSplatFX.cpp#L49`

Null returns null. Increment wrapper count and return identical handle.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_CopyString @ 0x8a00` · `recon/engine/DE/win/stringmgr.cpp::str_CopyString @ 0x645d0`

#### CreateString

ClientDE · `HSTRING CreateString(char *pString)` · `BloodClientShell.cpp#L1952`

Null returns null. Empty uses shared singleton. Otherwise allocate ANSI length+1, copy including terminator and link with count one.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_CreateString @ 0x8a20` · `recon/engine/DE/win/stringmgr.cpp::str_CreateStringAnsi @ 0x64530`

#### FreeString

ClientDE · `void FreeString(HSTRING hString)` · `BloodClientShell.cpp#L565`

Null and empty singleton no-op. Decrement ordinary count and unlink/free at zero.

`recon/engine/DE/Shared/impl_common.cpp::ic_FreeString @ 0x2c0b0` · `recon/engine/DE/win/stringmgr.cpp::str_FreeString @ 0x645e0`

#### GetStringData

ClientDE · `char* GetStringData(HSTRING hString)` · `BloodClientShell.cpp#L802`

Null returns global empty string. Else borrow wrapper bytes without retaining.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetStringData @ 0x8aa0` · `recon/engine/DE/win/stringmgr.cpp::str_GetStringData @ 0x64680`

### Traces and hit selection

#### IntersectSegment

ClientDE · `DBOOL IntersectSegment(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo)` · `BloodClientShell.cpp#L2129`

No client, session, world or BSP gives false. Else client BSP query. See intersection sequence. Miss leaves hit record alone.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IntersectSegment @ 0x49c0` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment @ 0x240fc` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersections @ 0x250c7` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_FindIntersectionsHPoly @ 0x24fcf` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_CheckNodeObjectsClient @ 0x24f49` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_HandlePossibleIntersection @ 0x2454c`

#### CastRay

ClientDE · `DBOOL CastRay(ClientIntersectQuery *pQuery, ClientIntersectInfo *pInfo)` · `CastLineFX.cpp#L96`

Length below 0.00001 gives false unchanged. Otherwise overwrite query To with From plus Direction times (10000/length) before world checks. Delegate to IntersectSegment.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_CastRay @ 0x8ac0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IntersectSegment @ 0x49c0`

### Commands and local variables

#### RegisterConsoleProgram

ClientDE · `DRESULT RegisterConsoleProgram(char *pName, ConsoleProgramFn fn)` · `BloodClientShell.cpp#L1114`

Existing command gives 62. Else store borrowed name pointer and callback as user command. Return OK even if command allocation fails. Remove user commands on shell teardown.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RegisterConsoleProgram @ 0x8db0` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindCommand @ 0x15830` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_AddCommand @ 0x157b0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::TermClientShellDE @ 0xe3c0`

#### GetConsoleVar

ClientDE · `HCONSOLEVAR GetConsoleVar(char *pName)` · `BloodClientShell.cpp#L154`

Look up NUL-inclusive name in client variable hash. Borrow variable or null. No creation.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetConsoleVar @ 0x451f0` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindConsoleVar @ 0x158a0`

#### GetVarValueFloat

ClientDE · `float GetVarValueFloat(HCONSOLEVAR hVar)` · `BloodClientShell.cpp#L645`

Null 0.0, else read current cached float.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetVarValueFloat @ 0x8ea0`

#### GetVarValueString

ClientDE · `char* GetVarValueString(HCONSOLEVAR hVar)` · `BloodClientShell.cpp#L157`

Null returns null. Else borrow current string.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetVarValueString @ 0x8ec0`

### Global texture pan

#### SetGlobalPanTexture

ClientDE · `DRESULT SetGlobalPanTexture(DDWORD index, char *pFilename)` · `BloodClientShell.cpp#L2381`

Index >=2 gives 60. Null clears. Else resolve client shared texture into slot before checking failure. Missing gives 61 with slot cleared, else OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetGlobalPanTexture @ 0x8ed0` · `recon/engine/units/managers/C_Util.cpp::cm_AddSharedTexture @ 0x1f90`

#### SetGlobalPanInfo

ClientDE · `DRESULT SetGlobalPanInfo(DDWORD index, float xOffset, float zOffset, float xScale, float zScale)` · `BloodClientShell.cpp#L2552`

Index >=2 gives 60. Store X and Z offsets then X and Z scales unchanged. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetGlobalPanInfo @ 0x8fa0`

### Device capture and bindings

#### SetInputState

ClientDE · `void SetInputState(DBOOL bOn)` · `BloodClientShell.cpp#L1584`

Only store enable state. Next live gather still polls unless tracking, then clears axes and commands when disabled. Releases are normal edges.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetInputState @ 0x9030` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput @ 0x1df60`

#### GetDeviceBindings

ClientDE · `DeviceBinding* GetDeviceBindings(DDWORD nDevice)` · `MenuControls.cpp#L353`

No input manager/device gives null. Keyboard exact, else mouse, joystick, unknown bits in precedence order. Prepend trigger snapshots and nested actions, including signed ranges, codes and names up to 29 bytes. Allocation failure returns null.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetDeviceBindings @ 0x9060` · `recon/engine/units/input_win/input.cpp::input_GetDeviceBindings @ 0x2eeb0`

#### FreeDeviceBindings

ClientDE · `void FreeDeviceBindings(DeviceBinding* pBindings)` · `MenuControls.cpp#L380`

Without manager no-op. Otherwise dispose nested actions and binding list.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FreeDeviceBindings @ 0x9080` · `recon/engine/units/input_win/input.cpp::input_FreeDeviceBindings @ 0x2ee70`

#### StartDeviceTrack

ClientDE · `DRESULT StartDeviceTrack(DDWORD nDevices, DDWORD nBufferSize)` · `MainMenus.cpp#L983`

No manager gives 1. Set tracking before calling device code, even on failure. Buffer request >32 fails. Process requested device classes in keyboard, mouse, joystick, unknown order. Four-byte offsets, absolute joystick else relative, buffer property 8. Success OK, failure 1.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_StartDeviceTrack @ 0x90a0` · `recon/engine/units/input_win/input.cpp::input_StartDeviceTrack @ 0x2f090`

#### TrackDevice

ClientDE · `DRESULT TrackDevice(DeviceInput* pInputArray, DDWORD* pnInOut)` · `MainMenus.cpp#L1083`

Require manager and tracking else 1. Save capacity then zero count. Walk tracking devices, poll joysticks, read up to 32, allow overflow, reacquire/retry other errors. Map offset shifted right 2 to control, emit raw value/names until full. OK even on truncation.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_TrackDevice @ 0x90f0` · `recon/engine/units/input_win/input.cpp::input_TrackDevice @ 0x2f3b0`

#### EndDeviceTrack

ClientDE · `DRESULT EndDeviceTrack()` · `MainMenus.cpp#L1092`

No manager gives 1. Clear tracking first, release tracking-only devices and restore normal formats on others. True becomes OK, false 1.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_EndDeviceTrack @ 0x9130` · `recon/engine/units/input_win/input.cpp::input_EndDeviceTrack @ 0x2f810`

#### GetDeviceObjects

ClientDE · `DeviceObject* GetDeviceObjects(DDWORD nDeviceFlags)` · `BloodClientShell.cpp#L8729`

Absent manager null. Consume device mask keyboard, mouse, joysticks, unknown. Enumerate all objects on open devices, stamp type/name, return accumulated list even at missing device.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetDeviceObjects @ 0x9170` · `recon/engine/units/input_win/input.cpp::input_GetDeviceObjects @ 0x2f890`

#### FreeDeviceObjects

ClientDE · `void FreeDeviceObjects(DeviceObject* pList)` · `BloodClientShell.cpp#L8747`

No manager no-op. Else release returned device object list.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FreeDeviceObjects @ 0x9190` · `recon/engine/units/input_win/input.cpp::input_FreeDeviceObjects @ 0x2fbf0`

#### GetDeviceName

ClientDE · `DRESULT GetDeviceName(DDWORD nDeviceType, char* pStrBuffer, DDWORD nBufferSize)` · `BloodClientShell.cpp#L8726`

No manager 1. Same precedence as bindings. Missing device or null buffer 61. Copy instance name using size minus one with no forced final NUL. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetDeviceName @ 0x91b0` · `recon/engine/units/input_win/input.cpp::input_GetDeviceName @ 0x2fc10`

### Clock, console and client identity

#### GetTime

ClientDE · `float GetTime()` · `BloodClientShell.cpp#L316`

Return cached client seconds, sampled on active frame before sleep and input, independent of server game time.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetTime @ 0x9250` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::UpdateFrameTime @ 0x1e250`

#### GetFrameTime

ClientDE · `float GetFrameTime()` · `BaseParticleSystemFX.cpp#L121`

Return cached current minus previous client seconds. No clamp here. Inactive manager skips refresh.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetFrameTime @ 0x9260` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::UpdateFrameTime @ 0x1e250`

#### CPrint

ClientDE · `void CPrint(char *pMsg, ...)` · `BloodClientShell.cpp#L175`

Format varargs in 500-byte local buffer with no bounds check. Print white (255,255,255), flags zero.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_CPrint @ 0x92b0` · `recon/engine/DE/Client/console.cpp::con_PrintString @ 0x16bb0`

#### IsCommandOn

ClientDE · `DBOOL IsCommandOn(int commandNum)` · `BloodClientShell.cpp#L1806`

Index >=255 returns false. Otherwise nonzero current command byte. Signed negative index has no guard.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IsCommandOn @ 0x92f0` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput @ 0x1df60`

#### RunConsoleString

ClientDE · `void RunConsoleString(char *pString)` · `BloodClientShell.cpp#L904`

Dispatch immediately with flags zero. Leading # bypasses LASM mode, $ toggles it. First matching extra command gets argc minus one and argv past name. Else two tokens set variable, + forces save, - clears save, ! toggles numeric integer truth. Cache float via atof, update engine var, fire new/change callback only on change. Single name prints known value.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RunConsoleString @ 0x9330` · `recon/engine/units/engine_avp2/consolecommands.cpp::c_CommandHandler @ 0x17c90` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_HandleCommand @ 0x14f90` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_HandleCommand3 @ 0x14fd0`

#### GetClientShell

ClientDE · `LPCLIENTSHELLDE GetClientShell()` · `BloodTrailFX.cpp#L54`

Borrow current client script pointer, independent of a session.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetClientShell @ 0x9340`

#### GetClientObject

ClientDE · `HLOCALOBJ GetClientObject()` · `BloodClientShell.cpp#L2076`

No session or client object ID 0xffff gives null. Otherwise look up the current mapped object on every call.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetClientObject @ 0x9350` · `recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::GetClientObject @ 0x5ce20` · `recon/engine/units/managers/C_Util.cpp::cm_FindObject @ 0x2450`

### Orientation and scene lighting

#### EulerRotateX

ClientDE · `void EulerRotateX(DRotation *pRotation, float amount)` · `BaseParticleSystemFX.cpp#L130`

Extract current quaternion basis. Rotate in place about current right by supplied radians.

`recon/engine/DE/Shared/impl_common.cpp::ic_EulerRotateX @ 0x29ad0` · `recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis @ 0x295c0`

#### EulerRotateY

ClientDE · `void EulerRotateY(DRotation *pRotation, float amount)` · `BaseParticleSystemFX.cpp#L131`

Extract fresh basis then rotate about current up in radians.

`recon/engine/DE/Shared/impl_common.cpp::ic_EulerRotateY @ 0x29ba0` · `recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis @ 0x295c0`

#### EulerRotateZ

ClientDE · `void EulerRotateZ(DRotation *pRotation, float amount)` · `BaseParticleSystemFX.cpp#L132`

Extract fresh basis then rotate about current forward in radians.

`recon/engine/DE/Shared/impl_common.cpp::ic_EulerRotateZ @ 0x29c80` · `recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis @ 0x295c0`

#### RotateAroundAxis

ClientDE · `void RotateAroundAxis(DRotation *pRotation, DVector *pAxis, float amount)` · `BloodClientShell.cpp#L6139`

Convert quaternion to matrix. Build axis rotation from supplied vector and radians, left-multiply old matrix and convert back. No wrapper normalization.

`recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis @ 0x295c0`

#### AlignRotation

ClientDE · `void AlignRotation(DRotation *pRotation, DVector *pVector, DVector *pUp)` · `BloodTrailSegmentFX.cpp#L193`

Normalize forward, normalize supplied up or use +Y. For absolute dot >.99 add (5,5,5) and normalize, if still over add (5,-2,-5) and normalize. Remove forward projection and normalize. LT cross of forward and up gives right. Convert basis columns right/up/forward to quaternion.

`recon/engine/DE/Shared/impl_common.cpp::ic_AlignRotation @ 0x2ba60` · `recon/engine/DE/Shared/impl_common.cpp::ic_BuildFrameOfReference @ 0x287b0` · `recon/engine/DE/Shared/impl_common.cpp::ic_GetPerpendicularVector @ 0x28540`

#### SetGlobalLightScale

ClientDE · `void SetGlobalLightScale(DVector *pScale)` · `BloodClientShell.cpp#L2679`

Copy RGB then clamp each to [0,1]. FullLightScale resets to white at frame start. Renderer takes current values.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetGlobalLightScale @ 0x93a0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render @ 0xfb40`

### Client object handles and pose

#### CreateObject

ClientDE · `HLOCALOBJ CreateObject(ObjectCreateStruct *pStruct)` · `BaseLineSystemFX.cpp#L76`

Required descriptor. Resolve both filename and skin as client files. Allocate then extra-init, destroying on failure. Use local ID 0xffff outside map, combined move/rotate, scale only if nonunit, recompute radius, link and initially rotate world models. Return handle or null.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_CreateObject @ 0x95f0` · `recon/engine/units/managers/ClientMgr.cpp::cm_AddObjectToClientWorld @ 0xfeb0` · `recon/engine/units/managers/C_Util.cpp::cm_MoveAndRotateObject @ 0x28c0` · `recon/engine/units/managers/C_Util.cpp::cm_ScaleObject @ 0x24b0`

#### DeleteObject

ClientDE · `DRESULT DeleteObject(HLOCALOBJ hObj)` · `BloodClientShell.cpp#L1669`

Null 60, any ID other than 0xffff gives 26. Otherwise synchronous detach, optional removal callback, destroy, OK. See OnObjectRemove.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_DeleteObject @ 0x9650` · `recon/engine/units/managers/ClientMgr.cpp::cm_RemoveObjectFromClientWorld @ 0x10050`

#### SetObjectScale

ClientDE · `DRESULT SetObjectScale(HLOCALOBJ hObj, DVector *pScale)` · `BloodSplatFX.cpp#L162`

Null object 60. Store vector. If world, reinsert at computed center/radius even unchanged. Changed model also updates scaled animation dimensions unless suppressed. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectScale @ 0x9830` · `recon/engine/units/managers/C_Util.cpp::cm_ScaleObject @ 0x24b0` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateModelDims @ 0x25f0`

#### GetObjectPos

ClientDE · `void GetObjectPos(HLOCALOBJ hObj, DVector *pPos)` · `BaseLineSystemFX.cpp#L51`

Copy current position only when both pointers present. Else output untouched.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectPos @ 0x9ad0`

#### SetObjectPos

ClientDE · `void SetObjectPos(HLOCALOBJ hObj, DVector *pPos)` · `BloodClientShell.cpp#L5742` · **Non-strict dependency**

Need object, input and session. Nonforced move skips squared delta <.001. Store pos, update min/max as pos ± dims. In world retransform backed world model/container, recompute radius and reinsert. No OnObjectMove here.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectPos @ 0x9b00` · `recon/engine/units/managers/C_Util.cpp::cm_MoveObject @ 0x26b0` · `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel @ 0x39940` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100`

#### GetObjectRotation

ClientDE · `void GetObjectRotation(HLOCALOBJ hObj, DRotation *pRotation)` · `BaseLineSystemFX.cpp#L62`

Copy quaternion only with both pointers. Else preserve output.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectRotation @ 0x9b30`

#### SetObjectRotation

ClientDE · `void SetObjectRotation(HLOCALOBJ hObj, DRotation *pRotation)` · `BaseParticleSystemFX.cpp#L134`

Need both pointers. Copy quaternion even without session. In world set up transform for backed world model/container. No OnObjectRotate.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectRotation @ 0x9b60` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject @ 0x2860` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_SetupWorldModelTransform @ 0x1ce10`

#### SetObjectPosAndRotation

ClientDE · `void SetObjectPosAndRotation(HLOCALOBJ hObj, DVector *pPos, DRotation *pRotation)` · `IKChainFX.cpp#L180`

All three required or no-op. Store pose without deadband or min/max refresh. If world update backed transforms, center, radius and BSP membership once.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectPosAndRotation @ 0x97a0` · `recon/engine/units/managers/C_Util.cpp::cm_MoveAndRotateObject @ 0x28c0` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_SetupWorldModelTransform @ 0x1ce10`

#### GetObjectColor

ClientDE · `void GetObjectColor(HLOCALOBJ hObject, float *r, float *g, float *b, float *a)` · `BloodSplatFX.cpp#L212`

Null object no-op. Each non-null output gets its stored byte MULTIPLIED by 255.0, including alpha. Byte 255 returns 65025.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectColor @ 0x9890`

#### SetObjectColor

ClientDE · `void SetObjectColor(HLOCALOBJ hObject, float r, float g, float b, float a)` · `BloodSplatFX.cpp#L163`

Null no-op. Write each RGBA component as unsigned byte of float times 255, without saturation step.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectColor @ 0x9910`

#### GetObjectFlags

ClientDE · `DDWORD GetObjectFlags(HLOCALOBJ hObj)` · `BloodClientShell.cpp#L5550`

Null returns 0. Otherwise raw object flags including internal bits.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectFlags @ 0x9970`

#### SetObjectFlags

ClientDE · `void SetObjectFlags(HLOCALOBJ hObj, DDWORD flags)` · `BloodClientShell.cpp#L5554`

Null no-op. Replace entire flags DWORD immediately without merging or reindexing.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectFlags @ 0x9980`

#### GetObjectUserFlags

ClientDE · `DRESULT GetObjectUserFlags(HLOCALOBJ hObj, DDWORD *pFlags)` · `BloodClientShell.cpp#L301`

Null object or output gives 60. Copy user word unchanged then OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectUserFlags @ 0x9990`

#### GetObjectClientFlags

ClientDE · `DDWORD GetObjectClientFlags(HLOCALOBJ hObj)` · `BloodClientShell.cpp#L5596`

Null zero, else widen client-only flags.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectClientFlags @ 0x9a70`

#### SetObjectClientFlags

ClientDE · `void SetObjectClientFlags(HLOCALOBJ hObj, DDWORD flags)` · `BloodClientShell.cpp#L5009`

Null no-op. Replace low 16-bit client field with narrowed input. Bits 1, 2 and 4 select removal notification, model-key notification and suppression of automatic dimensions respectively.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectClientFlags @ 0x9a90` · `recon/engine/units/managers/ClientMgr.cpp::cm_RemoveObjectFromClientWorld @ 0x10050` · `recon/engine/units/managers/C_Util.cpp::ClientStringKeyCallback @ 0x1b50` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateModelDims @ 0x25f0`

#### GetObjectType

ClientDE · `DDWORD GetObjectType(HLOCALOBJ hObj)` · `MoveMgr.cpp#L1474`

Null returns 0, indistinguishable from normal type. Else raw type.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectType @ 0x9b90`

### Camera state

#### GetCameraFOV

ClientDE · `void GetCameraFOV(HLOCALOBJ hObj, float *pX, float *pY)` · `BloodClientShell.cpp#L6021`

Only camera with both outputs writes both stored angles in radians.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetCameraFOV @ 0x9f90`

#### SetCameraFOV

ClientDE · `void SetCameraFOV(HLOCALOBJ hObj, float fovX, float fovY)` · `BloodClientShell.cpp#L1530`

Noncamera/null no-op. Clamp each axis independently to [pi/100,199*(pi/100)] radians before storing.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraFOV @ 0x9fd0`

#### GetCameraRect

ClientDE · `void GetCameraRect(HLOCALOBJ hObj, DBOOL *bFullscreen, int *left, int *top, int *right, int *bottom)` · `BloodClientShell.cpp#L3004`

Require camera and all five outputs. Return fullscreen then left, top, right, bottom even in fullscreen.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetCameraRect @ 0xa070`

#### SetCameraRect

ClientDE · `void SetCameraRect(HLOCALOBJ hObj, DBOOL bFullscreen, int left, int top, int right, int bottom)` · `BloodClientShell.cpp#L3351`

Camera only. Store fullscreen and four raw pixel edges without clipping. Fullscreen overrides them at submit time.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraRect @ 0xa0e0` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render @ 0xfb40`

#### SetCameraLightAdd

ClientDE · `DBOOL SetCameraLightAdd(HLOCALOBJ hCamera, DVector *pAdd)` · `BloodClientShell.cpp#L2680`

Null/wrong type false. Copy required RGB vector without clamp, true. Pass as global light add for that view.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraLightAdd @ 0xa170` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render @ 0xfb40`

### Particles and line systems

#### SetupParticleSystem

ClientDE · `DRESULT SetupParticleSystem(HLOCALOBJ hObj, char *pTextureName, float gravityAccel, DDWORD flags, float particleRadius)` · `BaseParticleSystemFX.cpp#L89`

Require particle system and name else 60. Store gravity, flags and radius before clearing texture/sprite. Last three letters DTX select shared texture, SPR loads and starts tracker. Sprite load failure maps to 61. Unknown extension or null DTX result can still give OK. Update flags and thresholds below.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetupParticleSystem @ 0xa1b0` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_SetTexture @ 0x43180` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_UpdateParticles @ 0x43590` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems @ 0x19b0`

#### SetSoftwarePSColor

ClientDE · `DRESULT SetSoftwarePSColor(HLOCALOBJ hObj, float r, float g, float b)` · `BaseParticleSystemFX.cpp#L158`

Require particle system else 60. Store software RGB as bytes from components times 255 without saturation. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetSoftwarePSColor @ 0xa270`

#### AddParticles

ClientDE · `void AddParticles(HLOCALOBJ hObj, DDWORD nParticles, DVector *pMinOffset, DVector *pMaxOffset, DVector *pMinVelocity, DVector *pMaxVelocity, DVector *pMinColor, DVector *pMaxColor, float minLifetime, float maxLifetime)` · `ExplosionFX.cpp#L647`

Wrong type/null no-op. Six rand()/RAND_MAX values t0..5 per particle. Interpolate offset with 012, velocity 345, color 053, lifetime 3. Continue after allocation miss.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_AddParticles @ 0xa300` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_AddParticles @ 0x43280`

#### GetParticles

ClientDE · `DBOOL GetParticles(HLOCALOBJ hObj, DEParticle **pHead, DEParticle **pTail)` · `BloodTrailSegmentFX.cpp#L152`

Wrong type/null false. Write first link and sentinel address to required outputs. Equal when empty. True.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetParticles @ 0xa350`

#### GetParticlePos

ClientDE · `void GetParticlePos(HLOCALOBJ hSystem, DEParticle *pParticle, DVector *pPos)` · `BloodTrailSegmentFX.cpp#L162`

Ignore system handle. Copy stored particle position only if particle and output given.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetParticlePos @ 0xa380`

#### GetNextLine

ClientDE · `HDELINE GetNextLine(HLOCALOBJ hObj, HDELINE hPrev)` · `LaserFX.cpp#L186`

Null/wrong line system returns null. Start at first if previous null else follow previous next without ownership check. Sentinel maps to null.

`recon/engine/units/engine_avp2/linesystem.cpp::linesystem_GetNextLine @ 0x33210`

#### GetLineInfo

ClientDE · `void GetLineInfo(HDELINE hLine, DELine *pLine)` · `LaserFX.cpp#L192`

Null line or output no-op. Copy two endpoint records to caller.

`recon/engine/units/engine_avp2/linesystem.cpp::linesystem_GetLineInfo @ 0x33250`

#### SetLineInfo

ClientDE · `void SetLineInfo(HDELINE hLine, DELine *pLine)` · `LaserFX.cpp#L224`

Null line/input no-op. Copy endpoints, expand bounds by both, recalculate midpoint and half-diagonal length +1, mark changed. Relocate in line update.

`recon/engine/units/engine_avp2/linesystem.cpp::linesystem_SetLineInfo @ 0x332b0` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_CalcExtents @ 0x33820` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateLineSystems @ 0x1cd0`

#### AddLine

ClientDE · `HDELINE AddLine(HLOCALOBJ hObj, DELine *pLine)` · `BloodClientShell.cpp#L7259`

Wrong system or null input returns null. Allocate without null test, append before sentinel, set owner, copy endpoints, expand bounds, recalc extents and dirty system. Return line.

`recon/engine/units/engine_avp2/linesystem.cpp::linesystem_AddLine @ 0x33590` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_CalcExtents @ 0x33820` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateLineSystems @ 0x1cd0`

### Polygrids, lights, containers and sprites

#### SetupPolyGrid

ClientDE · `DBOOL SetupPolyGrid(HLOCALOBJ hObj, DDWORD width, DDWORD height, DBOOL bHalfTrianges)` · `PolyGridFX.cpp#L129`

Invalid object false. Tear down prior grid first. Reject side <2 or DWORD product >65000. Zero one byte/sample. For each upper-left i emit i+w+1,i+1,i and unless half also i+w,i+w+1,i. Store sizes and return true.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetupPolyGrid @ 0xa550` · `recon/engine/units/clientde_impl/polygrid.cpp::pg_Init @ 0x43b80`

#### SetPolyGridTexture

ClientDE · `DRESULT SetPolyGridTexture(HLOCALOBJ hObj, char *pFilename)` · `PolyGridFX.cpp#L149`

Invalid grid 1. Load client-file sprite, propagate error, initialize tracker on success and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetPolyGridTexture @ 0xa580` · `recon/engine/units/engine_avp2/setupobject.cpp::LoadSprite @ 0x58970` · `recon/engine/units/sprite/sprite.cpp::spr_InitTracker @ 0x63c60`

#### GetPolyGridTextureInfo

ClientDE · `DRESULT GetPolyGridTextureInfo(HLOCALOBJ hObj, float *xPan, float *yPan, float *xScale, float *yScale)` · `PolyGridFX.cpp#L255`

Invalid grid 1. Any output absent 60. Return pan X/Y then scale X/Y and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPolyGridTextureInfo @ 0xa700`

#### SetPolyGridTextureInfo

ClientDE · `DRESULT SetPolyGridTextureInfo(HLOCALOBJ hObj, float xPan, float yPan, float xScale, float yScale)` · `PolyGridFX.cpp#L150`

Invalid grid 1. Store pan X/Y and scales X/Y verbatim. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetPolyGridTextureInfo @ 0xa7e0`

#### GetPolyGridInfo

ClientDE · `DRESULT GetPolyGridInfo(HLOCALOBJ hObj, char **pBytes, DDWORD *pWidth, DDWORD *pHeight, PGColor **pColorTable)` · `PolyGridFX.cpp#L341`

Require grid and all four outputs else 60. Borrow mutable data and color table with width/height. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPolyGridInfo @ 0xa850`

#### FitPolyGrid

ClientDE · `DRESULT FitPolyGrid(HLOCALOBJ hObj, DVector *pMin, DVector *pMax, DVector *pPos, DVector *pScale)` · `PolyGridFX.cpp#L142`

Invalid grid or either corner null 60. Center=min+(max-min)*.5. Optional pos=center. Optional scale=(max-center) divided componentwise by (width*.5,127,height*.5), no zero check. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FitPolyGrid @ 0xa8e0`

#### SetLightColor

ClientDE · `void SetLightColor(HLOCALOBJ hObj, float r, float g, float b)` · `ExplosionFX.cpp#L859`

Null no-op. No type check. Call SetObjectColor with RGB and old alpha byte times reciprocal 255.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetLightColor @ 0xaa70` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectColor @ 0x9910`

#### SetLightRadius

ClientDE · `void SetLightRadius(HLOCALOBJ hObj, float radius)` · `ExplosionFX.cpp#L862`

Dereference before type test. Nonlight no-op. Store radius unchanged. Only strict growth triggers immediate forced relocation.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetLightRadius @ 0xaad0` · `recon/engine/units/managers/C_Util.cpp::cm_RelocateObject @ 0x25d0`

#### GetContainerCode

ClientDE · `DBOOL GetContainerCode(HLOCALOBJ hObj, D_WORD *pCode)` · `BloodClientShell.cpp#L1776`

Null/noncontainer or no output false. Else copy stored code and true.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetContainerCode @ 0xab10`

#### GetPointContainers

ClientDE · `DDWORD GetPointContainers(DVector *pPoint, HLOCALOBJ *pList, DDWORD maxListSize)` · `BloodClientShell.cpp#L1771`

No session/world, null point/list or zero capacity gives 0. Follow one fast BSP branch, scanning each nonleaf backward to first server object. Require backed container, distance² strictly below original root radius², back-transform point, accept outside its BSP. Append and OR FLAG_INTERNAL2 (bit 30), stop at capacity. Side 1 only for positive plane distance. Return count.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPointContainers @ 0xab40` · `recon/engine/units/clientde_impl/clientde_impl.cpp::_RecurseAndFindContainers @ 0xab90` · `recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP @ 0x28980`

#### ClipSprite

ClientDE · `DRESULT ClipSprite(HLOCALOBJ hObj, HPOLY hPoly)` · `MarkSFX.cpp#L147`

Invalid sprite 1. Store polygon handle verbatim without resolving, OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ClipSprite @ 0xadd0`

### Model visibility and animation

#### GetModelNodeHideStatus

ClientDE · `DRESULT GetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL *bHidden)` · `ViewWeapon.cpp#L1490`

Null/nonmodel 60, first case-insensitive flat node missing 59. Required output receives membership in hidden-node list. OK.

`recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeHideStatus @ 0x2bde0` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode @ 0x289e0` · `recon/engine/units/objectmgr/objectmgr.cpp::om_IsModelNodeHidden @ 0x42430`

#### SetModelNodeHideStatus

ClientDE · `DRESULT SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden)` · `ViewWeapon.cpp#L1493`

Same 60/59 gates. Same boolean gives 70. Hide allocates count+2 bytes, failure 1 after assigning pointer. Copy old, append index byte and 0xff then free old. Show shifts remainder including terminator. OK.

`recon/engine/DE/Shared/impl_common.cpp::ic_SetModelNodeHideStatus @ 0x2bea0` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode @ 0x289e0` · `recon/engine/units/objectmgr/objectmgr.cpp::om_IsModelNodeHidden @ 0x42430`

#### GetModelNodeTransform

ClientDE · `DBOOL GetModelNodeTransform(HOBJECT hObj, char *pNodeName, DVector *pPos, DRotation *pRot)` · `ViewWeapon.cpp#L397` · **Non-strict dependency**

Null/nonmodel, no current animation or missing name false. Sample previous/current frames at tracker percent in scaled instance space with matrix column 2 negated before and after node evaluation. Write translation, normalize right/up and rebuild forward by LT cross(up,right) if scale nonunit, write quaternion and return true.

`recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeTransform @ 0x28e40` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode @ 0x289e0` · `NON-STRICT recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform @ 0x28a40` · `recon/engine/DE/Shared/model_ops.cpp::model_GetNodeTransform @ 0x382f0`

#### GetModelAnimation

ClientDE · `DDWORD GetModelAnimation(HLOCALOBJ hObj)` · `MoveMgr.cpp#L1129`

Nonmodel/null gives 0xffffffff. Else read current tracker index.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetModelAnimation @ 0xae40`

#### SetModelAnimation

ClientDE · `void SetModelAnimation(HLOCALOBJ hObj, DDWORD iAnim)` · `MoveMgr.cpp#L1140`

Only models. Reject out-of-range inside tracker but still call dimension update. Valid selection even same index saves previous, zeros percent/key/frame/time. FLAG_ANIMTRANSITION 0x80 starts interpolation at zero, else disable and mirror current. Then scaled dimensions unless CF bit 4.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelAnimation @ 0xae00` · `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurAnim @ 0x1110` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateModelDims @ 0x25f0`

#### GetAnimIndex

ClientDE · `HMODELANIM GetAnimIndex(HOBJECT hObj, char *pAnimName)` · `GameWeapons.cpp#L38`

Null/nonmodel or absent clip returns all ones. First case-insensitive name match returns zero-based index.

`recon/engine/DE/Shared/impl_common.cpp::ic_GetAnimIndex @ 0x2c060` · `recon/engine/DE/Shared/model_ops.cpp::model_FindAnim @ 0x38a00`

#### ResetModelAnimation

ClientDE · `DRESULT ResetModelAnimation(HLOCALOBJ hObj)` · `ViewWeapon.cpp#L1189`

Invalid model 1. Existing animation becomes previous too. Reset key, both frames, both times and percent to zero. No clip still OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ResetModelAnimation @ 0xae80` · `recon/engine/DE/Shared/animtracker.cpp::trk_Reset @ 0x11b0`

#### GetModelPlaybackState

ClientDE · `DDWORD GetModelPlaybackState(HLOCALOBJ hObj)` · `ViewWeapon.cpp#L1409`

Only valid, nonlooping current animation with time exactly last key ms +1 returns MS_PLAYDONE=1. All other cases zero.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetModelPlaybackState @ 0xaee0` · `recon/engine/DE/Shared/animtracker.cpp::trk_IsStopped @ 0x1080`

#### SetModelLooping

ClientDE · `void SetModelLooping(HLOCALOBJ hObj, DBOOL bLoop)` · `GameWeapons.cpp#L178`

For model only set tracker looping state. No wrapper rewind or return value.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelLooping @ 0xaf30`

### Parsing, materials and hooks

#### Parse

ClientDE · `int Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)` · `BloodClientShell.cpp#L7158`

Reset count. Skip literal spaces, honor opening quotes, terminate unquoted command at semicolon/control. Return 1 and set next only on consumed separator. End or 30 args returns 0 even with tokens. Use 80-byte token limit.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_Parse @ 0xaf60` · `recon/engine/units/engine_avp2/conparse.cpp::cp_Parse @ 0x15b40` · `recon/engine/units/engine_avp2/conparse.cpp::cp_GetNextToken @ 0x15bc0`

#### GetPolyTextureFlags

ClientDE · `DRESULT GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags)` · `ClientUtilities.cpp#L233`

Zero polygon or null output 60. Clear output first, require world and resolvable polygon or 1. High word 0xffff selects main BSP, else checked world model original BSP. Low word indexes checked polygon ref. Return surface texture flags and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPolyTextureFlags @ 0x69f0`

#### SetModelHook

ClientDE · `DRESULT SetModelHook(ModelHookFn fn, void *pUser)` · `BloodClientShell.cpp#L1230`

Store callback and user pointer, including null. OK. Scene submission copies both. Term clears function. D3D invokes after clamping light and before computing inverse light. See model callback below.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetModelHook @ 0x6af0` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render @ 0xfb40` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::TermClientShellDE @ 0xe3c0` · `d3d.ren recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState @ 0x10840` · `d3d.ren recon/renderer/d3d/d3d_model_core.cpp::ours_InvokeModelHook_010630 @ 0x10630`

### Network services and lobby

#### InitNetworking

ClientDE · `DRESULT InitNetworking(char *pDriver, DDWORD dwFlags)` · `NetStart.cpp#L476`

Delete current shell then clear pointer. Ignore both arguments. Terminate drivers, add dplay2 then internet, return OK unconditionally.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_InitNetworking @ 0x6b20` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::InitDrivers @ 0x3ece0` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Term @ 0x104e0`

#### GetServiceList

ClientDE · `DRESULT GetServiceList(NetService* &pListHead)` · `NetStart.cpp#L1352`

Clear list, call every driver in order on same head ignoring results. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetServiceList @ 0x6b60` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::GetServiceList @ 0x3ed40`

#### FreeServiceList

ClientDE · `DRESULT FreeServiceList(NetService *pListHead)` · `NetStart.cpp#L1393`

Null 60. Else delete list head to tail and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FreeServiceList @ 0x6b80` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::FreeServiceList @ 0x3ed80`

#### SelectService

ClientDE · `DRESULT SelectService(HNETSERVICE hNetService)` · `NetStart.cpp#L1517`

Null 60. Driver absent from manager 73. Driver selection failure 1. Only success replaces main driver and returns OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SelectService @ 0x6bd0` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SelectService @ 0x3edb0`

#### GetSessionList

ClientDE · `DRESULT GetSessionList(NetSession* &pListHead, char *pInfo)` · `NetStart.cpp#L3688`

No selected driver 73. Otherwise return driver result with output reference and info unchanged on entry.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetSessionList @ 0x6c20` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::GetSessionList @ 0x3ee20`

#### FreeSessionList

ClientDE · `DRESULT FreeSessionList(NetSession *pListHead)` · `NetStart.cpp#L3659`

Delete nodes in order. Even null returns OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FreeSessionList @ 0x6c40` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::FreeSessionList @ 0x3ee50`

#### GetLobbyLaunchInfo

ClientDE · `DRESULT GetLobbyLaunchInfo(char* sDriver, void** ppLobbyLaunchData)` · `NetStart.cpp#L1042`

Null output 60. Default null driver to dplay2. Get or add. Missing driver or failed launch lookup 1, else OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetLobbyLaunchInfo @ 0x6d40`

#### IsLobbyLaunched

ClientDE · `DRESULT IsLobbyLaunched(char* sDriver)` · `BloodClientShell.cpp#L1011`

Null driver defaults dplay2. Lookup then add if absent. Missing or false gives 1, true gives OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IsLobbyLaunched @ 0x6cc0`

### Surfaces and engine hooks

#### DeleteColor

ClientDE · `void DeleteColor(HDECOLOR hColor)` · `Credits.cpp#L28`

No operation for any packed color value.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DeleteColor @ 0x4480`

#### SetupColor1

ClientDE · `HDECOLOR SetupColor1(float r, float g, float b, DBOOL bTransparent)` · `BloodClientShell.cpp#L7509`

Truncate channels times 255 to DWORDs, combine R shifted 16, G shifted 8 and B by OR. No clamp. Transparent sets bit 31. No allocation.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_SetupColor1 @ 0xba00` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_CreateColor @ 0xb9b0`

#### SetupColor2

ClientDE · `HDECOLOR SetupColor2(float r, float g, float b, DBOOL bTransparent)` · `BloodClientShell.cpp#L6663`

Identical packing to SetupColor1. Both return independent values with no shared scratch lifetime.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_SetupColor2 @ 0xba20` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_CreateColor @ 0xb9b0`

#### GetScreenSurface

ClientDE · `HSURFACE GetScreenSurface()` · `BloodClientShell.cpp#L1526`

Null without active surface renderer. Otherwise borrow address of single screen surface.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_GetScreenSurface @ 0xbe70`

#### CreateSurfaceFromBitmap

ClientDE · `HSURFACE CreateSurfaceFromBitmap(char *pBitmapName)` · `BloodClientShell.cpp#L2995`

Load PCX or null. Allocate independent surface at image size, palette convert, destroy temporary bitmap even on creation failure. Return surface or null.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_CreateSurfaceFromBitmap @ 0xbe80` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_LoadPcx @ 0xbeb0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_CreateSurfaceFromPcx @ 0xb1b0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalBitmapToSurface @ 0xb1f0`

#### CreateSurface

ClientDE · `HSURFACE CreateSurface(DDWORD width, DDWORD height)` · `BloodClientShell.cpp#L6519`

Both sides must be 1..5000. Absent renderer or failed buffer gives null. Query actual dimensions, halve byte pitch, clear flags, user and backup, prepend to surface list. No explicit pixel clear.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_CreateSurface @ 0xbf10` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalCreateSurface @ 0xb080`

#### DeleteSurface

ClientDE · `DRESULT DeleteSurface(HSURFACE hSurface)` · `BloodClientShell.cpp#L1413`

Null or no renderer gives 1. Screen is protected and returns OK. Else unlink, release backup then buffer then bank slot, OK.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DeleteSurface @ 0xb410`

#### GetSurfaceDims

ClientDE · `void GetSurfaceDims(HSURFACE hSurf, DDWORD *pWidth, DDWORD *pHeight)` · `BloodClientShell.cpp#L1526`

Valid handle writes each requested dimension independently. Null handle zeros BOTH unconditionally.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_GetSurfaceDims @ 0xbf50`

#### DrawBitmapToSurface

ClientDE · `DBOOL DrawBitmapToSurface(HSURFACE hDest, char *pSourceBitmapName, DRect *pSrcRect, int destX, int destY)` · `BloodClientShell.cpp#L6526`

Null destination or PCX load failure false. Clip non-scaled, convert indexed palette via renderer channel shifts into locked WORD rows. Dispose bitmap. True even on lock failure.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DrawBitmapToSurface @ 0xbf90` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalBitmapToSurface @ 0xb1f0` · `recon/engine/units/engine_avp2/interface_helpers.cpp::cis_ClipRectsNonScaled @ 0x2ffd0`

#### DrawSurfaceToSurface

ClientDE · `DRESULT DrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY)` · `BloodClientShell.cpp#L6581`

Require surface renderer. Opaque unscaled blit, default full source. Apply shared blit rules below.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DrawSurfaceToSurface @ 0xc940` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DoDrawSurfaceToSurface @ 0xc190` · `recon/engine/units/engine_avp2/interface_helpers.cpp::cis_ClipRectsNonScaled @ 0x2ffd0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_OpaqueDraw @ 0xc480`

#### DrawSurfaceToSurfaceTransparent

ClientDE · `DRESULT DrawSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, HDECOLOR hColor)` · `BloodClientShell.cpp#L3015`

Require surface renderer. Convert key to global WORD before handle checks. Apply shared blit, leaving destination unchanged on equal WORD.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DrawSurfaceToSurfaceTransparent @ 0xc9b0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_DoDrawSurfaceToSurface @ 0xc190` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_TransparentDraw @ 0xc510`

#### ScaleSurfaceToSurface

ClientDE · `DRESULT ScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect)` · `BloodClientShell.cpp#L6530`

Require surface renderer. Scale type 1, no key. Use screen clip/warp sequence below.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_ScaleSurfaceToSurface @ 0xca70` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalScaleSurfaceToSurface @ 0xcae0` · `recon/engine/units/engine_avp2/interface_helpers.cpp::cis_ClipRectsScaled @ 0x2fe10` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalWarpSurfaceToSurface @ 0xcf80`

#### ScaleSurfaceToSurfaceTransparent

ClientDE · `DRESULT ScaleSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, HDECOLOR hColor)` · `NewStatusBar.cpp#L1478`

Require surface renderer. Set transparent key before validation. Scale type 0 using keyed screen clip or transparent warp.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_ScaleSurfaceToSurfaceTransparent @ 0xcde0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalScaleSurfaceToSurface @ 0xcae0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_WarpSurfaceToSurfaceTransparent @ 0xd190` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalWarpSurfaceToSurface @ 0xcf80`

#### FillRect

ClientDE · `DRESULT FillRect(HSURFACE hDest, DRect *pRect, HDECOLOR hColor)` · `CommLink.cpp#L135`

Require renderer. Convert WORD before destination test. Null dest 60. Intersect rect with full bounds or use full. Empty OK. Lock failure 1, else fill half-open rows using WORD pitch, unlock and OK.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_FillRect @ 0xd7c0` · `recon/engine/units/engine_avp2/interface_helpers.cpp::cis_RectIntersection @ 0x2fda0`

#### GetEngineHook

ClientDE · `DRESULT GetEngineHook(char *pName, void **pData)` · `Credits.cpp#L933`

Case-insensitive hwnd writes main HWND and OK. cres_hinstance forwards client resource instance lookup. Other names 1. Required name/output.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_GetEngineHook @ 0xda50` · `recon/engine/DE/win/bindmgr.cpp::bm_GetInstanceHandle @ 0x1590`

### World and replicated variables

#### GetPointStatus

ClientDE · `DRESULT GetPointStatus(DVector *pPoint)` · `gibfx.cpp#L469`

Common delegation. Absent session/world 21. Main BSP OUT first gives 65, IN gives 64. Follow side 1 only when dot(normal,point) minus distance >0, exact plane side 0.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetPointStatus @ 0x6380` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ClientCommonLT::GetPointStatus @ 0x5530` · `recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP @ 0x28980`

#### GetPointShade

CommonLT · `DRESULT GetPointShade(DVector *pPoint, DVector *pColor)` · `FlashlightFX.cpp#L121`

Common only. Null point/color 60, absent world 21. Lookup (point-start) times inverse block size. Clamp truncated grid to [0,dims-1], use original fractional parts minus floor, interpolate eight samples Y then X then Z. Truncate RGB to bytes and widen to floats 0..255. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ClientCommonLT::GetPointShade @ 0x5570` · `recon/engine/units/clientde_impl/clientde_impl.cpp::w_DoLightLookup @ 0x5650`

#### GetServerConVarValueFloat

ClientDE · `float GetServerConVarValueFloat(char *pName)` · `BloodClientShell.cpp#L2342`

Read session console populated by OnConsoleVar. Missing name or variable gives 0.0, else cached float.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetServerConVarValueFloat @ 0x6080` · `recon/engine/units/engine_avp2/shellnet.cpp::OnConsoleVar @ 0x5b9f0` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindConsoleVar @ 0x158a0`

#### GetServerConVarValueString

ClientDE · `char* GetServerConVarValueString(char *pName)` · `BloodClientShell.cpp#L2354`

Same session table. Missing name or variable null, else borrow string.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetServerConVarValueString @ 0x60b0` · `recon/engine/units/engine_avp2/shellnet.cpp::OnConsoleVar @ 0x5b9f0` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindConsoleVar @ 0x158a0`

### Virtual rotation helpers

#### SetupEuler

ClientDE · `DRESULT SetupEuler(DRotation *pRotation, float pitch, float yaw, float roll)` · `BloodClientShell.cpp#L3221` · **Non-strict dependency**

Null destination 60. Common receives pitch/yaw/roll radians. Convert orientation to matrix then quaternion. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::SetupEuler @ 0x6440` · `recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::SetupEuler @ 0x28050` · `NON-STRICT recon/engine/DE/Shared/impl_common.cpp::ic_SetupEuler @ 0x29290`

#### GetRotationVectors

ClientDE · `DRESULT GetRotationVectors(DRotation *pRotation, DVector *pUp, DVector *pRight, DVector *pForward)` · `BloodClientShell.cpp#L6071`

Any null 60. Extract quaternion basis in right, up, forward order but public outputs are up, right, forward. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetRotationVectors @ 0x63c0` · `recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::GetRotationVectors @ 0x27ee0`

### Server sends, attachments and single particles

#### StartMessage

ClientDE · `HMESSAGEWRITE StartMessage(DBYTE messageID)` · `BloodClientShell.cpp#L208`

Acquire retained packet with client helper, store byte message ID in metadata, return embedded writer. Wrapper tests for null after manager already accesses packet. No send yet.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::StartMessage @ 0x64b0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::GetPacket @ 0xf930` · `recon/libs/packet/Packet.cpp::packet_Get @ 0x42700`

#### EndMessage

ClientDE · `DRESULT EndMessage(HMESSAGEWRITE hMessage)` · `BloodClientShell.cpp#L209`

Call EndMessage2 with guaranteed flag 128. Return its status and consume writer.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndMessage @ 0x6550` · `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndMessage2 @ 0x64e0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::SendToServer @ 0x60e0`

#### EndMessage2

ClientDE · `DRESULT EndMessage2(HMESSAGEWRITE hMessage, DDWORD flags)` · `BloodClientShell.cpp#L1905`

Null 60. Set packet byte 0 to 41 then append saved ID byte after payload. No shell gives 73 even after mutation. Else send to current host with supplied flags, ignore send result and report OK. Release on both paths.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndMessage2 @ 0x64e0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::SendToServer @ 0x60e0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::Release @ 0x33930` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SendPacket @ 0x3f910`

#### ProcessAttachments

ClientDE · `DRESULT ProcessAttachments(HOBJECT hObj)` · `BloodClientShell.cpp#L2749` · **Non-strict dependency**

Null 60. Walk parent chain in order. Skip missing mapped child. Use model socket if index not all ones, else parent. Translate from that origin along PARENT basis by offset xyz. Nonforced move, then rotate via offset matrix times socket/parent matrix. Ignore each result and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::ProcessAttachments @ 0x62b0` · `recon/engine/DE/win/render.cpp::r_ProcessAttachment @ 0x44450` · `recon/engine/units/managers/C_Util.cpp::cm_MoveObject @ 0x26b0` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject @ 0x2860` · `NON-STRICT recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform @ 0x28a40` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100`

#### AddParticle

ClientDE · `DEParticle* AddParticle(HLOCALOBJ hObj, DVector *pPos, DVector *pVelocity, DVector *pColor, float lifeTime)` · `BloodTrailSegmentFX.cpp#L261`

Wrong type or allocation miss null. Allocate, expand local extents, copy position, color, velocity and lifetime seconds, tail-insert, increment live and changed counts. Return live particle pointer.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::AddParticle @ 0x5c40`

### Session discovery

#### StartQuery

ClientDE · `DRESULT StartQuery(char *pInfo)` · `NetStart.cpp#L4030`

No main driver 73. Base driver 1. TCP ends previous, binds ephemeral address or 1, parses destinations including * broadcast default 0x6cf0 or :port, enables broadcast, backdates by 2 s, updates immediately ignoring result, OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::StartQuery @ 0x5da0` · `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::StartQuery @ 0x64ca0` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CBaseDriver::StartQuery @ 0x1ec80`

#### UpdateQuery

ClientDE · `DRESULT UpdateQuery()` · `NetStart.cpp#L4116`

No driver/socket 73. Base 1. TCP sends at elapsed >=1 s, app GUID and 32-slot ping index or 255 broadcast. Drain replies, match/add address, replace name, compute ping, clear names when age > IPQueryTimeout. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::UpdateQuery @ 0x5e00` · `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::UpdateQuery @ 0x651a0` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CBaseDriver::UpdateQuery @ 0x1ec40`

#### GetQueryResults

ClientDE · `DRESULT GetQueryResults(NetSession* &pListHead)` · `NetStart.cpp#L4142`

Clear head before driver check. Missing 73, base 1. TCP prepends allocated named entries with name capped 4095, address, host port, truncated ping ms and query identity. Skip allocation misses. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetQueryResults @ 0x5e50` · `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::GetQueryResults @ 0x65670` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CBaseDriver::GetQueryResults @ 0x1ec80`

#### EndQuery

ClientDE · `DRESULT EndQuery()` · `NetStart.cpp#L4095`

Missing driver 73. Base 1. TCP closes and zeros live socket then terminates queries and OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndQuery @ 0x5eb0` · `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::EndQuery @ 0x65800` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CBaseDriver::EndQuery @ 0x1ec40`

### Message writers and readers

#### StartHMessageWrite

CSBase · `HMESSAGEWRITE StartHMessageWrite()` · `BloodClientShell.cpp#L6355`

Acquire packet, reinitialize with max 8192 and cache 1024, return embedded writer without null check. No send.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::StartHMessageWrite @ 0x6570` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::GetPacket @ 0xf930` · `recon/libs/packet/Packet.cpp::packet_Get @ 0x42700` · `recon/libs/packet/Packet.cpp::CPacket::Init @ 0x42820`

#### WriteToMessageFloat

CSBase · `DRESULT WriteToMessageFloat(HMESSAGEWRITE hMessage, float val)` · `BloodClientShell.cpp#L1855`

Writer required. Append float32, OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageFloat @ 0x17dc0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteFloat @ 0x34780`

#### WriteToMessageByte

CSBase · `DRESULT WriteToMessageByte(HMESSAGEWRITE hMessage, DBYTE val)` · `BloodClientShell.cpp#L1849`

Writer required. Append one byte, OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageByte @ 0x17e10` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteByte @ 0x34380`

#### WriteToMessageWord

CSBase · `DRESULT WriteToMessageWord(HMESSAGEWRITE hMessage, D_WORD val)` · `MoveMgr.cpp#L1615`

Writer required. Append unsigned 16-bit value, OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageWord @ 0x17e60` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteWord @ 0x344d0`

#### WriteToMessageDWord

CSBase · `DRESULT WriteToMessageDWord(HMESSAGEWRITE hMessage, DDWORD val)` · `GameWeapons.cpp#L114`

Writer required. Append unsigned 32-bit value, OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageDWord @ 0x17eb0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteDWord @ 0x34630`

#### WriteToMessageString

CSBase · `DRESULT WriteToMessageString(HMESSAGEWRITE hMessage, char *pStr)` · `BloodClientShell.cpp#L3731`

Writer required. Raw bytes through NUL, null emits one zero byte. OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageString @ 0x17f00` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteString @ 0x348d0` · `recon/libs/packet/Packet.cpp::CPacket::WriteString @ 0x42a70` · `recon/libs/packet/Packet.cpp::CPacket::WriteRaw @ 0x42ab0`

#### WriteToMessageVector

CSBase · `DRESULT WriteToMessageVector(HMESSAGEWRITE hMessage, DVector *pVal)` · `MoveMgr.cpp#L1610`

Writer and vector required else 60. Append float32 X then Y then Z, OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageVector @ 0x17f50` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteVector @ 0x34930`

#### WriteToMessageCompVector

CSBase · `DRESULT WriteToMessageCompVector(HMESSAGEWRITE hMessage, DVector *pVal)` · `BloodClientShell.cpp#L1861`

Writer and vector required else 60. Append nine-byte dominant-axis encoding below, OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageCompVector @ 0x17fb0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteCompVector @ 0x34b60` · `recon/engine/DE/Shared/impl_common.cpp::ic_WriteCompressVector @ 0x29d80`

#### WriteToMessageHString

CSBase · `DRESULT WriteToMessageHString(HMESSAGEWRITE hMessage, HSTRING hString)` · `BloodClientShell.cpp#L2023`

Writer required. Null string writes word 0xffff. Otherwise write narrowed byte count then that many raw bytes including stored terminator. OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageHString @ 0x180d0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteHString @ 0x35140` · `recon/engine/DE/win/stringmgr.cpp::str_GetStringBytes @ 0x646b0`

#### WriteToMessageHMessageWrite

CSBase · `DRESULT WriteToMessageHMessageWrite(HMESSAGEWRITE hMessage, HMESSAGEWRITE hDataMessage)` · `BloodClientShell.cpp#L6379`

Outer writer required. Pass dereferenced inner. Helper checks null address for word 0xffff, otherwise writes word length excluding packet byte 0 then copies bytes from 1 individually. No inner release. OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageHMessageWrite @ 0x18120` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteMessage @ 0x34ea0`

#### WriteToMessageObject

CSBase · `DRESULT WriteToMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObj)` · `BloodClientShell.cpp#L1891`

Writer required. Emit object ID word, null or client-only 0xffff. OK.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageObject @ 0x18220` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteObject @ 0x34910` · `recon/engine/units/managers/clmessagehelper.cpp::CLMessageHelper::WriteObject @ 0x11d60`

#### ReadFromMessageFloat

CSBase · `float ReadFromMessageFloat(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4120`

Null logs and yields 0.0. Read float32 then auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageFloat @ 0x18270` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadFloatFL @ 0x33b50`

#### ReadFromMessageByte

CSBase · `DBYTE ReadFromMessageByte(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4050` · **Non-strict dependency**

Null logs and yields 0. Read byte then auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageByte @ 0x182d0` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadByteFL @ 0x33940`

#### ReadFromMessageWord

CSBase · `D_WORD ReadFromMessageWord(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4024` · **Non-strict dependency**

Null logs and yields 0. Read unsigned 16-bit then auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageWord @ 0x18320` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadWordFL @ 0x339f0`

#### ReadFromMessageDWord

CSBase · `DDWORD ReadFromMessageDWord(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4483`

Null logs and yields 0. Read unsigned 32-bit then auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageDWord @ 0x18380` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadDWordFL @ 0x33aa0`

#### ReadFromMessageString

CSBase · `char* ReadFromMessageString(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4200`

Null logs and returns null. Borrow bytes at cursor, scan until NUL, maximum or allocation bound, then increment once. No logical-length check or auto-reset here.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageString @ 0x183d0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadStringPointer @ 0x33920` · `recon/libs/packet/Packet.cpp::CPacket::ReadString @ 0x429a0`

#### ReadFromMessageVector

CSBase · `void ReadFromMessageVector(HMESSAGEREAD hMessage, DVector *pVal)` · `MoveMgr.cpp#L1406` · **Non-strict dependency**

Missing message or output logs, leaves output. Read XYZ float32 then auto-reset once.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageVector @ 0x18420` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadVectorFL @ 0x33e10`

#### ReadFromMessageCompVector

CSBase · `void ReadFromMessageCompVector(HMESSAGEREAD hMessage, DVector *pVal)` · `BloodClientShell.cpp#L5600` · **Non-strict dependency**

Missing message/output logs and returns. Decode dominant-axis vector, auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageCompVector @ 0x18470` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadCompVectorFL @ 0x33fb0` · `recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressVector @ 0x2a160`

#### ReadFromMessageCompPosition

CSBase · `void ReadFromMessageCompPosition(HMESSAGEREAD hMessage, DVector *pVal)` · `SFXMgr.cpp#L163` · **Non-strict dependency**

Missing message/output logs and returns. Fetch client world, read three unsigned words. Each result min+(max-min)*(word/65536.0). Auto-reset. No world guard in reader.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageCompPosition @ 0x184c0` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadCompPosFL @ 0x33ff0` · `recon/engine/units/managers/clmessagehelper.cpp::CLMessageHelper::GetWorld @ 0x121c0` · `recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressWorldPosition @ 0x2a6c0`

#### ReadFromMessageRotation

CSBase · `void ReadFromMessageRotation(HMESSAGEREAD hMessage, DRotation *pVal)` · `SFXMgr.cpp#L164`

Missing message/output logs and returns. Read four floats X,Y,Z,spin with no normalization, auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageRotation @ 0x18510` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadRotationFL @ 0x34050`

#### ReadFromMessageObject

CSBase · `HOBJECT ReadFromMessageObject(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4997` · **Non-strict dependency**

Null logs and returns null. Read word. 0xffff or missing mapped object gives null. Successful helper triggers auto-reset.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageObject @ 0x18560` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadObjectFL @ 0x33dd0` · `recon/engine/units/managers/clmessagehelper.cpp::CLMessageHelper::ReadObjectFL @ 0x11cb0` · `recon/engine/units/managers/C_Util.cpp::cm_FindObject @ 0x2450`

#### ReadFromMessageHString

CSBase · `HSTRING ReadFromMessageHString(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L4429`

Null logs and returns null. Read word, 0xffff null, zero creates empty wrapper. Else create from bytes in place and advance by declared length. Auto-reset. Caller owns returned handle.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageHString @ 0x185b0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadHStringFL @ 0x33ca0` · `recon/engine/DE/win/stringmgr.cpp::str_CreateString @ 0x644a0`

#### ReadFromMessageHMessageRead

CSBase · `HMESSAGEREAD ReadFromMessageHMessageRead(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L6407` · **Non-strict dependency**

Null logs and returns null. Acquire fresh packet. Word 0xffff returns null early without outer auto-reset. Else copy length bytes individually, retain child, child cursor 1, auto-reset parent.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageHMessageRead @ 0x18660` · `NON-STRICT recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadMessageFL @ 0x342a0` · `recon/libs/packet/Packet.cpp::packet_Get @ 0x42700`

#### EndHMessageRead

CSBase · `void EndHMessageRead(HMESSAGEREAD hMessage)` · `BloodClientShell.cpp#L6428`

Null logs then returns. Otherwise release one packet reference. No transmission.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::EndHMessageRead @ 0x186c0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::Release @ 0x33930`

#### EndHMessageWrite

CSBase · `void EndHMessageWrite(HMESSAGEWRITE hMessage)` · `BloodClientShell.cpp#L6380`

Null logs then returns. Otherwise release one reference without sending.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::EndHMessageWrite @ 0x18710` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::Release @ 0x33930`

### Common model data and client physics

#### GetModelAnimUserDims

CommonLT · `DRESULT GetModelAnimUserDims(HOBJECT hObject, DVector *pDims, HMODELANIM hAnim)` · `MoveMgr.cpp#L1145`

Common only. Null/nonmodel or index >= model count gives 60. Copy raw unscaled clip dimensions to required output, OK.

`recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::GetModelAnimUserDims @ 0x27df0`

#### SetFrictionCoefficient

CPhysicsLT · `DRESULT SetFrictionCoefficient(HOBJECT hObj, float coeff)` · `MoveMgr.cpp#L1393`

Null object 60. Assign coefficient verbatim, no wake or clamp. OK.

`recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetFrictionCoefficient @ 0x28100`

#### GetVelocity

CPhysicsLT · `DRESULT GetVelocity(HOBJECT hObj, DVector *pVel)` · `MoveMgr.cpp#L229`

Require object and output else 60. Copy current velocity in world units/s and OK.

`recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetVelocity @ 0x28210`

#### SetVelocity

CPhysicsLT · `DRESULT SetVelocity(HOBJECT hObj, DVector *pVel)` · `MoveMgr.cpp#L290`

Null object 60. Copy required velocity even zero, OR apply-physics bit, OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetVelocity @ 0x4cd0`

#### GetAcceleration

CPhysicsLT · `DRESULT GetAcceleration(HOBJECT hObj, DVector *pAccel)` · `MoveMgr.cpp#L257`

Null object or output 60. Copy current acceleration in units/s² and OK.

`recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetAcceleration @ 0x28270`

#### SetAcceleration

CPhysicsLT · `DRESULT SetAcceleration(HOBJECT hObj, DVector *pAccel)` · `MoveMgr.cpp#L291`

Null object 60. Copy required acceleration and OR apply-physics bit even for zero. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetAcceleration @ 0x4d40`

#### GetObjectDims

CPhysicsLT · `DRESULT GetObjectDims(HOBJECT hObj, DVector *pNewDims)` · `BloodClientShell.cpp#L1789`

Require object and output else 60. Copy stored half-extents, OK.

`recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetObjectDims @ 0x284d0`

#### SetObjectDims

CPhysicsLT · `DRESULT SetObjectDims(HOBJECT hObj, DVector *pNewDims, DDWORD flags)` · `BloodClientShell.cpp#L5602`

Require object, vector, world and neither container nor world model else 60. Copy input, use object priority and bit 1 for push. ChangeObjectDimensions last arg true. Success OK. Failure writes adjusted dimensions back to caller and returns 1.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetObjectDims @ 0x4f90` · `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions @ 0x3cff0`

#### MoveObject

CPhysicsLT · `DRESULT MoveObject(HOBJECT hObj, DVector *pPos, DDWORD flags)` · `MoveMgr.cpp#L1189` · **Non-strict dependency**

Null object 60, missing world 73. Required position. Set up BSP with object priority. Always detach standing, add teleport for bit 1. Run solver, OK regardless of obstruction. Touch callbacks may run during move.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::MoveObject @ 0x4dc0` · `recon/engine/DE/Shared/MoveObject.cpp::MoveObject @ 0x39e00` · `recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::DoTouchNotify @ 0x12210` · `NON-STRICT recon/engine/DE/Shared/MoveObject.cpp::CheckIntersectOnMovement @ 0x3bef0` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100`

#### GetStandingOn

CPhysicsLT · `DRESULT GetStandingOn(HOBJECT hObj, CollisionInfo *pInfo)` · `MoveMgr.cpp#L399`

Null object/output 60. Zero stop velocity. No support clears only object, leaving plane and polygon unchanged. BSP support copies plane, client world object and polygon index OR BSP index shifted 16. Object support reports +Y plane at top and polygon 0. OK.

`recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetStandingOn @ 0x28390`

#### SetGlobalForce

CPhysicsLT · `DRESULT SetGlobalForce(DVector &vec)` · `MoveMgr.cpp#L1415`

Copy vector into shared client motion info and calculate magnitude. Only >.00001 sets normalized direction, else zero direction. OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::SetGlobalForce @ 0x5130`

#### UpdateMovement

CPhysicsLT · `DRESULT UpdateMovement(MoveInfo *pInfo)` · `MoveMgr.cpp#L1203`

Missing info/object 60. Bind shared state to object, dt seconds, velocity and acceleration references and flags. Asleep clears internal offset only, leaves caller offset untouched and returns OK. Else CalcMotion mutates referenced state, copy offset and OK. Does not move object.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::UpdateMovement @ 0x4ed0` · `recon/engine/units/engine_avp2/motion.cpp::CalcMotion @ 0x38c20`

#### MovePushObjects

CPhysicsLT · `DRESULT MovePushObjects(HOBJECT hToMove, DVector &newPos, HOBJECT *hPushObjects, DDWORD nPushObjects)` · `MoveMgr.cpp#L1479` · **Non-strict dependency**

Null mover/list 60 even count zero. No world 73. Bind custom list and count, detach standing, move riders and go through world. Run MoveObject then OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::MovePushObjects @ 0x51e0` · `recon/engine/DE/Shared/MoveObject.cpp::MoveObject @ 0x39e00` · `NON-STRICT recon/engine/DE/Shared/MoveObject.cpp::CheckIntersectOnMovement @ 0x3bef0` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100`

#### RotatePushObjects

CPhysicsLT · `DRESULT RotatePushObjects(HOBJECT hToMove, DRotation &newRot, HOBJECT *hPushObjects, DDWORD nPushObjects)` · `MoveMgr.cpp#L1507` · **Non-strict dependency**

Null mover/list 60. No world 73. Only world model or container else 60. Install custom list/count and call RotateWorldModel, OK.

`recon/engine/units/clientde_impl/clientde_impl.cpp::Eng_CPhysicsLT::RotatePushObjects @ 0x52f0` · `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel @ 0x3d570` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100`

### Text services

#### CreateFont

ClientDE · `HDEFONT CreateFont(char *pFontName, int width, int height, DBOOL bItalic, DBOOL bUnderline, DBOOL bBold)` · `BloodClientShell.cpp#L7512`

Request GDI height then width, bold/normal, italic, underline, no strike, default charset/quality/pitch. Failure null. Allocate wrapper and prepend to font list.

`recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_CreateFont @ 0x67190`

#### CreateSurfaceFromString

ClientDE · `HSURFACE CreateSurfaceFromString(HDEFONT hFont, HSTRING hString, HDECOLOR hForeColor, HDECOLOR hBackColor, int extraPixelsX, int extraPixelsY)` · `BloodClientShell.cpp#L7513`

Missing font/DC null. Measure selected font or use 1x1 for null string. Add extra pixels to axes, create surface or null. Draw with expanded size, null text skips drawing. Return new surface.

`recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_CreateSurfaceFromString @ 0x67a00` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_InternalDrawStringToSurface @ 0x67400` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalCreateSurface @ 0xb080` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_DrawTextToSurface @ 0x67630`

#### DeleteFont

ClientDE · `void DeleteFont(HDEFONT hFont)` · `BloodClientShell.cpp#L7516`

Null no-op. Remove font wrapper and release GDI object and storage.

`recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_DeleteFont @ 0x67240` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_DeleteFont @ 0x67260`

#### DrawStringToSurface

ClientDE · `void DrawStringToSurface(HSURFACE hDest, HDEFONT hFont, HSTRING hString, DRect *pRect, HDECOLOR hForeColor, HDECOLOR hBackColor)` · `Credits.cpp#L337`

Missing font, text, destination or DC no-op. Measure and restore font, rasterize into scratch bitmap. Destination origin uses rect left/top or zero. Clip against surface, lock, skip each transparent color class independently, unlock.

`recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_DrawStringToSurface @ 0x67360` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_InternalDrawStringToSurface @ 0x67400` · `recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_DrawTextToSurface @ 0x67630`

#### GetStringDimensions

ClientDE · `void GetStringDimensions(HDEFONT hFont, HSTRING hString, int *sizeX, int *sizeY)` · `Credits.cpp#L237`

Missing font or string writes both required outputs zero. Else select font, measure character count via GetTextExtentPoint32, restore font and write pixel width/height.

`recon/engine/units/engine_avp2/text_mgr.cpp::tmgr_GetStringDimensions @ 0x672c0`

### Borrowed sub-interfaces

#### Common

ClientDE · `CommonLT* Common()` · `FlashlightFX.cpp#L121`

Inline accessor returns stored CommonLT pointer. Factory constructs one ClientCommonLT for this manager after installing table. No per-call allocation or status.

`recon/engine/units/clientde_impl/clientde_impl.cpp::CreateLTClientDE @ 0x4c40` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_Init @ 0x6e00`

#### Physics

ClientDE · `CPhysicsLT* Physics()` · `BloodClientShell.cpp#L1789`

Inline accessor returns stored CPhysicsLT pointer. Factory constructs Eng_CPhysicsLT after common object with same manager. MoveMgr caches it.

`recon/engine/units/clientde_impl/clientde_impl.cpp::CreateLTClientDE @ 0x4c40`

### Shell callbacks in dispatch context

#### OnEngineInitialized

ClientShellDE · `DRESULT OnEngineInitialized(LPCLIENTSHELLDE pShell, struct RMode_t *pMode, DGUID *pAppGuid)`

Create API first, zero axes and command banks, enable input and disable tracking. After mounting resources create script, initialize console and optional input. Apply config then command line variables, initialize video, run command passes in same order. Pass default mode and live app GUID. Return callback result directly.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Init @ 0xe0b0` · `recon/engine/DE/win/dsys_interface.cpp::dsi_InitClientShellDE @ 0x21fb0` · `recon/engine/units/clientde_impl/clientde_impl.cpp::CreateLTClientDE @ 0x4c40`

#### OnEngineTerm

ClientShellDE · `void OnEngineTerm(LPCLIENTSHELLDE pShell)`

During manager destruction clear notify setting, terminate sprite surfaces, call live script before EndShell. Then remove hooks/user commands, delete script and unload modules, save autoexec and shut input down.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::~CClientMgr @ 0xf6d0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::EndShell @ 0xea60` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::TermClientShellDE @ 0xe3c0`

#### OnKeyDown

ClientShellDE · `void OnKeyDown(LPCLIENTSHELLDE pShell, int key, int rep)`

With script and demo-console down, iterate all queued downs in index order with key and repeat count before any ups. No active gate here.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardMessagesToScript @ 0x1e60`

#### OnKeyUp

ClientShellDE · `void OnKeyUp(LPCLIENTSHELLDE pShell, int key)`

After downs deliver all ups then clear both queues. Console up instead consumes down characters after sound and clears both queues.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardMessagesToScript @ 0x1e60`

#### OnCommandOn

ClientShellDE · `void OnCommandOn(LPCLIENTSHELLDE pShell, int command)`

Active gather before session update. After input bank swap visit changed command indices ascending, call for nonzero current byte. Then send held list if world opened.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ProcessAllInput @ 0xf0c0` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput @ 0x1df60` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardCommandChanges @ 0x1f00`

#### OnCommandOff

ClientShellDE · `void OnCommandOff(LPCLIENTSHELLDE pShell, int command)`

Same changed-index walk, zero byte emits off interleaved by index with on. Forced clear or console clears new bank and axes before compare. Explicit manager clear outside demo invokes this synchronously.

`recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardCommandChanges @ 0x1f00` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput @ 0x1df60` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ClearInput @ 0xf160`

#### PreLoadWorld

ClientShellDE · `void PreLoadWorld(LPCLIENTSHELLDE pShell, char *pWorldName)`

Remote loader calls before opening world stream after old world unload. Embedded server invokes client hook after registering used world file before geometry decision. Local client reuses server world without second callback.

`recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld @ 0x10db0` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld @ 0x57250` · `recon/engine/units/engine_avp2/ClientShell.cpp::clienthack_PreLoadWorld @ 0x11670`

#### OnEnterWorld

ClientShellDE · `void OnEnterWorld(LPCLIENTSHELLDE pShell)`

Load packet resets client object ID to 0xffff. Bind world, handle textures/palette, insert objects, set last-world identity, then call script BEFORE setting world-open true. Success sends guaranteed connect-stage byte 0.

`recon/engine/units/engine_avp2/shellnet.cpp::OnLoadWorldPacket @ 0x59300` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld @ 0x10db0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::OnEnterWorld @ 0xe480` · `recon/engine/units/engine_avp2/shellnet.cpp::OnClientObjectID @ 0x5bc20`

#### OnExitWorld

ClientShellDE · `void OnExitWorld(LPCLIENTSHELLDE pShell)`

Only for nonempty world list with opened bit. Call before clearing bit. Unload packet resets client ID then notifies before removing mapped objects and closing. Session Term removes mapped objects before notifying.

`recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::NotifyWorldClosing @ 0x11450` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::OnExitWorld @ 0xe4a0` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUnloadWorldPacket @ 0x59420` · `recon/engine/units/engine_avp2/ClientShell.cpp::cs_UnloadWorld @ 0x11430` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Term @ 0x104e0` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::RemoveAllObjects @ 0x10d10` · `recon/engine/units/managers/ClientMgr.cpp::cm_RemoveObjectsInList @ 0x100e0`

#### OnMessage

ClientShellDE · `void OnMessage(LPCLIENTSHELLDE pShell, DBYTE messageID, HMESSAGEREAD hMessage)`

During packet drain, process grouped messages before update records. Pop last byte as ID or 0 if insufficient. Install client helper and call synchronously with embedded reader. No script null check here. Return OK to drain.

`recon/engine/units/engine_avp2/shellnet.cpp::OnMessagePacket @ 0x5b780` · `recon/engine/units/engine_avp2/shellnet.cpp::OnPacketGroupPacket @ 0x59440` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket @ 0x59620` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::SetupPacket @ 0xf980` · `recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::ProcessPackets @ 0x5cc20`

#### OnObjectMove

ClientShellDE · `DRESULT OnObjectMove(LPCLIENTSHELLDE pShell, HLOCALOBJ hObj, DBOOL bTeleport, DVector *pNewPos)` · **Non-strict dependency**

Guaranteed position or teleport processes before rotation. Immediate branch calls with new OR teleport, ignores result then force-moves using mutable vector. Predicted branch queues, then calls with false before each forced interpolated move. See callback schedule.

`recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange @ 0x59a40` · `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove @ 0x43d50` · `recon/engine/units/engine_avp2/predict.cpp::pd_Update @ 0x44040` · `recon/engine/units/managers/C_Util.cpp::cm_MoveObject @ 0x26b0` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket @ 0x5b410` · `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel @ 0x39940` · `NON-STRICT recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel @ 0x1c100`

#### OnObjectRotate

ClientShellDE · `DRESULT OnObjectRotate(LPCLIENTSHELLDE pShell, HLOCALOBJ hObj, DBOOL bTeleport, DRotation *pNewRot)`

Rotation or snap update follows position. Immediate flag is new OR teleport OR snap. Ignore callback result then apply possibly edited rotation. Deferred slerp invokes false before commit after all interpolated moves.

`recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange @ 0x59a40` · `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate @ 0x43ed0` · `recon/engine/units/engine_avp2/predict.cpp::pd_Update @ 0x44040` · `recon/engine/units/managers/C_Util.cpp::cm_RotateObject @ 0x2860` · `recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket @ 0x5b410`

#### SpecialEffectNotify

ClientShellDE · `void SpecialEffectNotify(LPCLIENTSHELLDE pShell, HLOCALOBJ hObj, HMESSAGEREAD hMessage)`

New object only after successful change unpack and nonempty SFX data. Set reader cursor 1 and helper, pass object. Instant packet installs helper and passes null object. Both require script and borrow message.

`recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket @ 0x59620` · `recon/engine/units/engine_avp2/shellnet.cpp::ReadNewObjectInfo @ 0x5a560` · `recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange @ 0x59a40` · `recon/engine/units/engine_avp2/shellnet.cpp::OnInstantSpecialEffect @ 0x5bbe0` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::SetupPacket @ 0xf980`

#### OnObjectRemove

ClientShellDE · `void OnObjectRemove(LPCLIENTSHELLDE pShell, HLOCALOBJ hObj)`

Detach own support and riders. Clear original BSP client-world link if applicable. If CF_NOTIFYREMOVE and script, notify while mapped handle is still live. Then clear map for nonlocal object and destroy.

`recon/engine/units/managers/ClientMgr.cpp::cm_RemoveObjectFromClientWorld @ 0x10050`

#### OnTouchNotify

ClientShellDE · `DRESULT OnTouchNotify(LPCLIENTSHELLDE pShell, HOBJECT hMain, CollisionInfo *pInfo, float forceMag)` · **Non-strict dependency**

During collision only with current collision record. Store stop velocity and touched object into it. If script present pass main object, borrowed record and force magnitude. Discard DRESULT.

`recon/engine/units/managers/cmoveabstract.cpp::CMoveAbstract::DoTouchNotify @ 0x12210` · `recon/engine/DE/Shared/MoveObject.cpp::MoveObject @ 0x39e00` · `NON-STRICT recon/engine/DE/Shared/MoveObject.cpp::CheckIntersectOnMovement @ 0x3bef0`

#### PreUpdate

ClientShellDE · `void PreUpdate(LPCLIENTSHELLDE pShell)`

Connected success after packet drain and active prediction, even when inactive. Without session but script present, call directly after input stage. No arguments beyond script.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update @ 0x109b0`

#### Update

ClientShellDE · `void Update(LPCLIENTSHELLDE pShell)`

Immediately after PreUpdate regardless of focus. Client model and effect stepping follows callback. No automatic render call at this boundary.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update @ 0x109b0`

#### OnModelKey

ClientShellDE · `void OnModelKey(LPCLIENTSHELLDE pShell, HLOCALOBJ hObj, ArgList *pArgList)`

During positive integer-ms client model update. A type-zero key with text invokes installed handler before next position frame selection. Require CF_NOTIFYMODELKEYS and script. Parse successive commands and pass each nonempty argv with current model synchronously.

`recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations @ 0x1ac0` · `recon/engine/DE/Shared/animtracker.cpp::trk_ProcessKey @ 0x1380` · `recon/engine/units/managers/C_Util.cpp::ClientStringKeyCallback @ 0x1b50`

#### PostUpdate

ClientShellDE · `void PostUpdate(LPCLIENTSHELLDE pShell)`

After Update and eligible object/surface passes even when inactive. Connected path checks latest client object afterward. Manager updates sound later. Without session, object step still occurs before post.

`recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update @ 0xee20` · `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update @ 0x109b0` · `recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects @ 0x1970` · `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::UpdateAllSounds @ 0xf2a0`

#### DemoSerialize

ClientShellDE · `void DemoSerialize(LPCLIENTSHELLDE pShell, DStream *pStream, DBOOL bLoad)`

When recording after header and clocks, call with load=false. Playback saves current state to memory false then loads demo true. On stopping playback seek saved stream to zero and restore true before release.

`recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::StartRecord @ 0x1dc90` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::StartPlayback @ 0x1dd70` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::StopDemo @ 0x1dee0` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::DemoSerialize @ 0x1dc60`

#### SRand

ClientShellDE · `void SRand(LPCLIENTSHELLDE pShell)`

After initial record or playback serialization call srand(123), then script SRand if manager and script exist.

`recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::StartRecord @ 0x1dc90` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::StartPlayback @ 0x1dd70` · `recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::SRand @ 0x1dc30`

#### OnEvent

ClientShellDE · `void OnEvent(LPCLIENTSHELLDE pShell, DDWORD dwEventID, DDWORD dwParam)` · **Non-strict dependency**

Renderer term emits (4,0) before video stop and surface backup. Init emits (5,0) after surface restore and initialized bit, before binding worlds. Emit (3,0) after rebinding, mode cvars and background. Disconnect paths below.

`recon/engine/DE/win/render.cpp::r_TermRender @ 0x45650` · `recon/engine/DE/win/render.cpp::r_InitRender @ 0x45230` · `NON-STRICT recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_RestoreSurface @ 0xdc10`

#### DisconnectEvent

ClientShellDE · `void OnEvent(LPCLIENTSHELLDE pShell, DDWORD dwEventID, DDWORD dwParam)`

Driver clears host then emits (1,0). Error path with disconnect flag emits (1,raw error) before deleting current shell and showing error, returns OK. Else shutdown flag emits (1,error stripped of both flags), tears renderer down with mode 2, requests quit, returns 1.

`recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::DisconnectNotify @ 0x590c0` · `recon/engine/units/managers/C_Util.cpp::cm_ProcessError @ 0x1dc0`

### Source-only appendix

These three entries were found only in Menu.cpp, outside the released project. Their impact rating reflects that limitation.

#### GetMusicVolume

ClientDE · `short GetMusicVolume()` · `Menu.cpp#L391`

Invalid or no volume capability gives zero. Otherwise return driver volume cast to short.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetMusicVolume @ 0x8160`

#### GetSoundVolume

ClientDE · `unsigned short GetSoundVolume()` · `Menu.cpp#L390`

Invalid manager gives 100. Valid without driver gives 0. Else truncate master times 100/127 to byte.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetSoundVolume @ 0x82c0` · `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::GetVolume @ 0x62b60`

#### TransformSurfaceToSurfaceTransparent

ClientDE · `DRESULT TransformSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DFloatPt *pOrigin, int destX, int destY, float angle, float scaleX, float scaleY, HDECOLOR hColor)` · `Menu.cpp#L1444`

Require renderer then set key. Missing surface 60. Pivot defaults to destination plus half source extent. Translate corners relative to pivot, scale XY, rotate by radians, translate back. UVs end at width/height minus one. Return transparent warp result.

`recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_TransformSurfaceToSurfaceTransparent @ 0xd6f0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalTransformSurfaceToSurface @ 0xd3e0` · `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp::cis_InternalWarpSurfaceToSurface @ 0xcf80`

## OpenBlood2 divergences

Across 248 rows, 183 diverge, 63 are missing and 2 agree within the stated scope. Excluding the three source-only rows gives 181 divergent, 62 missing and 2 equivalent. Of the 246 differences, 44 rate high, 130 medium and 72 low. These counts describe callable contracts and dispatch points. Several rows can share one underlying fix.

Ranked by likely effect on play. High covers controls, collision, presentation order and gameplay events. Medium covers visible or audible fidelity and conditional gameplay paths. Low covers setup, tooling, unusual failures and source-only calls. Each row compares the nearest implementation or, for a missing feature, the integration point. A missing contract can coexist with a working approximation. Equivalent is scoped to the stated effect and valid caller domain. These are source judgments, not test results.

The first five rows correspond to the regression cases above. Within each remaining impact band entries follow the contract order. Each rule links to the original functions to port. The TSV repeats the rule, witnesses, fork path and action so it can be filtered independently.

### High impact

| Rule | Class | OpenBlood2 path and function | Finding and action |
|---|---|---|---|
| [UpdateMovement](#updatemovement) | divergent | `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject` | Zeros small horizontal speed and integrates explicit constant acceleration in substeps. Use one CalcMotion per supplied dt, preserve sleep output and move only for squared offset >.01 in the released shell. |
| [OnObjectMove](#onobjectmove) | missing | `src/client/network_state.cpp::NetworkWorldReceiver::sample` | Snapshot interpolation writes pose directly. Call shell before commit so pushed players see the prior platform pose. |
| [OnMessage](#onmessage) | divergent | `src/game/session.cpp::GameSession::pump_player_messages` | Queued typed events pumped before and again after local updates. Dispatch at packet position, preserving ID and borrowed reader lifetime. |
| [GetModelPlaybackState](#getmodelplaybackstate) | divergent | `src/engine/model.cpp::advance_animation` | Done derives from animation duration. Use last key plus one and test exact boundary before advancing weapon state. |
| [CastRay](#castray) | divergent | `src/client/effect_queries.cpp::bound_collision_ray` | Uses double length below 1e-8 and bounds at ±1e7. Restore float cutoff and finite endpoint for flashlight and effect traces. |
| [RenderCamera](#rendercamera) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::record_view` | Presenter consumes a prepared scene. Snapshot camera and model-hook state at each shell submission, including separate views. |
| [GetAxisOffsets](#getaxisoffsets) | divergent | `src/app/movement_controls.h::MovementControls::look` | Look consumes device deltas through controls. Cache the three axes before command callbacks. |
| [IntersectSegment](#intersectsegment) | divergent | `src/client/segment.cpp::ClientCollisionWorld::intersect` | Replica collider traversal uses separate scene data. Restore flag/filter order, client list order and tie resolution. |
| [SetInputState](#setinputstate) | divergent | `src/app/movement_controls.h::MovementControls::sample` | Sampling gates depend on app state. Keep a latched enable and generate releases on next gather. |
| [GetTime](#gettime) | divergent | `src/app/session_playback.h::app_frame_delta` | Interactive delta and game time are separate from this clock. Cache original active-frame timestamp. |
| [GetFrameTime](#getframetime) | divergent | `src/app/session_playback.h::app_frame_delta` | Ordinary positive wall delta capped at .1 s. Preserve uncapped shell dt separately from simulation policy. |
| [IsCommandOn](#iscommandon) | divergent | `src/app/movement_controls.h::MovementControls::held` | Held sources queried by action. Freeze command byte table before forwarding changes. |
| [GetClientObject](#getclientobject) | divergent | `src/client/world.cpp::ClientWorld::get` | Generation-qualified replica IDs replace host mapping. Resolve current client assignment at query time. |
| [CreateObject](#createobject) | divergent | `src/client/effects.cpp::ClientEffects::receive` | Typed effect creation bypasses local DObject lifecycle. Create a separate local registry with ordered initialization. |
| [DeleteObject](#deleteobject) | divergent | `src/client/network_effects.cpp::NetworkEffects::advance` | Effect expiry and replica deletion are separate. Enforce local ownership and notify before freeing. |
| [SetObjectPos](#setobjectpos) | divergent | `src/client/world.cpp::ClientWorld::apply` | Snapshot replacement lacks setter deadband and immediate reindex. Apply this path separately from forced packet motion. |
| [SetObjectPosAndRotation](#setobjectposandrotation) | divergent | `src/client/world.cpp::ClientWorld::apply` | Frame replacement does not distinguish combined from single writes. Keep one combined reindex path. |
| [SetObjectFlags](#setobjectflags) | divergent | `src/game/client_replication.cpp::capture_client_objects` | Capture derives replica state. Keep writable client flags separate from server data. |
| [SetObjectClientFlags](#setobjectclientflags) | missing | `src/client/world.cpp::ClientWorld::apply` | No independently mutable CF field. Apply bits at removal, key and dimension consumers. |
| [GetPointContainers](#getpointcontainers) | divergent | `src/client/effect_queries.cpp::ClientEffectQueries::effect_container` | Single effect query lacks ordered live handle list and flag mutation. Preserve traversal for overlapping liquid, ladder and fog. |
| [GetModelNodeTransform](#getmodelnodetransform) | divergent | `src/engine/model.cpp::sample_node_pose` | Pose sampling uses fork animation state. Preserve native basis changes and tracker timing for weapon sockets. |
| [SetModelAnimation](#setmodelanimation) | divergent | `src/game/original/ViewWeapon.cpp::CViewWeapon::PlayAnimation` | PlayAnimation correctly skips same-clip reselect like ViewWeapon.cpp lines 1409–1417. Its reset lacks general transition/dimension semantics. Restore those below caller policy. |
| [EndMessage2](#endmessage2) | divergent | `src/net/transport.cpp::Transport::send` | Typed packets use different framing and result policy. Preserve payload-first ID placement, release and flag semantics in adapter. |
| [ProcessAttachments](#processattachments) | divergent | `src/engine/attachments.cpp::Objects::refresh_attachment` | Uses node rotation to rotate translation offset. Use parent axes for translation even at a socket and preserve move-before-rotate. |
| [GetModelAnimUserDims](#getmodelanimuserdims) | divergent | `src/client/replica_movement.cpp::ReplicaMovement::stance` | Stance follows player state. Use selected model clip dimensions before requesting collision resize. |
| [SetFrictionCoefficient](#setfrictioncoefficient) | missing | `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject` | Mover applies its own drag and gravity. Store per-body coefficient for CalcMotion. |
| [SetVelocity](#setvelocity) | divergent | `src/game/original/MoveMgr.cpp::CMoveMgr::MoveLocalSolidObject` | Direct velocity replacement lacks wake bit. Wake on every setter including zero. |
| [SetAcceleration](#setacceleration) | divergent | `src/game/original/MoveMgr.cpp::CMoveMgr::UpdateMotion` | Direct acceleration state lacks explicit wake. Wake before next offset query. |
| [SetObjectDims](#setobjectdims) | divergent | `src/client/collision.cpp::ClientCollisionWorld::resize` | Collision resize uses state and a success boolean. Return attempted extents on failure and respect push bit. |
| [MoveObject](#moveobject) | divergent | `src/client/collision.cpp::ClientCollisionWorld::predict` | Predict returns movement outcome. Separate API status from final displacement and detach support on entry. |
| [GetStandingOn](#getstandingon) | divergent | `src/client/collision.cpp::ClientCollisionWorld::support` | Re-sweeps and clears all ground metadata. Read stored support and preserve untouched fields. |
| [SetGlobalForce](#setglobalforce) | divergent | `src/game/original/MoveMgr.cpp::CMoveMgr::OnPhysicsUpdate` | Gravity held in player settings. Cache client-wide magnitude and thresholded direction. |
| [MovePushObjects](#movepushobjects) | divergent | `src/client/collision.cpp::ClientCollisionWorld::push` | Push planning selects colliders itself. Restrict to supplied handles and carry riders via original flags. |
| [RotatePushObjects](#rotatepushobjects) | missing | `src/client/collision.cpp::ClientCollisionWorld::push` | Translation push lacks list-scoped rotational displacement. Transform selected riders on rotation callbacks. |
| [OnCommandOn](#oncommandon) | divergent | `src/app/movement_controls.h::MovementControls::command_edges` | Command edges built per event. Compare full command banks once and emit in ID order. |
| [OnCommandOff](#oncommandoff) | divergent | `src/app/movement_controls.h::MovementControls::command_edges` | Focus/release handling is source based. Emit off from prior bank including console and forced clears. |
| [OnEnterWorld](#onenterworld) | divergent | `src/game/session.cpp::GameSession::enter_player` | Player entry chains server and client callbacks directly. Restore bind-before-notify, pending client ID and world-open transition. |
| [OnExitWorld](#onexitworld) | divergent | `src/game/session.cpp::GameSession::leave_player` | Player exit owns callback. Separate unload and teardown ordering, keep mapped objects live for unload callback. |
| [OnObjectRotate](#onobjectrotate) | missing | `src/client/network_state.cpp::NetworkWorldReceiver::sample` | Rotation mixing lacks precommit notification. Invoke before transform and route rotating platform pushes. |
| [SpecialEffectNotify](#specialeffectnotify) | divergent | `src/client/network_effects.cpp::NetworkEffects::receive` | Typed effects consumed independently. Dispatch attached effects after initial state and preserve null instant owner. |
| [OnObjectRemove](#onobjectremove) | divergent | `src/client/network_effects.cpp::NetworkEffects::advance` | Owner expiry checks happen after disappearance. Deliver once before erasure with old mapping intact. |
| [Update](#update) | divergent | `src/game/session.cpp::GameSession::step_impl` | Movement, HUD, weapon and effect work split across app/session. Keep script work together before engine object advancement. |
| [OnModelKey](#onmodelkey) | divergent | `src/game/original/ViewWeapon.cpp::CViewWeapon::Update` | Weapon iterates returned key events and handles specific commands. Deliver per-model callback during scan before tracker changes, with flag gate. |
| [PostUpdate](#postupdate) | divergent | `src/app/frontend.cpp::run_game` | HUD drawing is explicitly separated from step. Add post phase after object/key dispatch and before sound. |

### Medium impact

| Rule | Class | OpenBlood2 path and function | Finding and action |
|---|---|---|---|
| [StartGame](#startgame) | divergent | `src/game/session.cpp::GameSession::load_request` | Loads a game request separately from NetworkClient::connect. Restore replacement order, shared mode and hello data. |
| [GetLocalClientID](#getlocalclientid) | divergent | `src/client/network_client.cpp::NetworkClient::receive` | Admission and roster identity replace the pending word. Distinguish connecting from assigned. |
| [FlipScreen](#flipscreen) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::finish_frame` | Presenter finishes command recording without the conditional console pass. Order overlays before presentation. |
| [ClearScreen](#clearscreen) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::record_view` | View passes choose clears, no caller rectangle or ForceClear. Restore per-rectangle masks. |
| [Start3D](#start3d) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::prepare_frame` | Frame preparation has no client nesting result. Track scene phase and reject re-entry. |
| [End3D](#end3d) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::finish_frame` | Frame completion conflates pass and scene. Close scene independently of flip. |
| [SetRenderMode](#setrendermode) | divergent | `src/app/display_options.cpp::DisplayOptions::apply` | Window settings replace renderer fallback. Preserve old mode, restore surfaces and distinguish rollback success. |
| [GetFileList](#getfilelist) | divergent | `src/engine/resources.cpp::Resources::mount` | Mount indexes resources. Reproduce ordered directory enumeration and duplicate handling for menus. |
| [ReadConfigFile](#readconfigfile) | divergent | `src/engine/config.cpp::read_config` | Configuration parsing does not execute the live command stream. Apply in file order with persistence. |
| [PlayList](#playlist) | divergent | `src/engine/ima_transport.cpp::ImaLoopTransport::request` | Level requests specialize transitions. Allow named lists, explicit transition and boundary independently. |
| [InitSound](#initsound) | divergent | `src/engine/audio.cpp::AudioMixer::open_output` | SDL output open lacks descriptor negotiation. Translate device, voice and provider requests and results. |
| [SetSoundVolume](#setsoundvolume) | divergent | `src/engine/audio.cpp::AudioMixer::set_gains` | Linear normalized gain lacks both truncations. Apply byte conversion and cap first. |
| [SetReverbProperties](#setreverbproperties) | missing | `src/engine/audio.cpp::AudioTimeline::process_voices` | Voice mixer lacks this environment state. Add masked updates and reflect-only exception. |
| [PlaySound](#playsound) | divergent | `src/client/network_audio.cpp::NetworkAudio::play_effect` | Separate effect and local voice paths enforce space and voice budgets. Normalize the original caller flags before routing and preserve handle policy. |
| [PauseSounds](#pausesounds) | divergent | `src/engine/audio.cpp::AudioMixer::pause_output` | Output pause is device level. Freeze existing voices individually. |
| [ResumeSounds](#resumesounds) | divergent | `src/engine/audio.cpp::AudioMixer::pause_output` | Output resume lacks per-instance walk. Resume at preserved positions. |
| [GetSoundDuration](#getsoundduration) | divergent | `src/client/network_audio.cpp::NetworkAudio::voice_duration` | Local ID duration cached from clip. Restore untouched success case and ms precision. |
| [IsDone](#isdone) | divergent | `src/client/network_audio.cpp::NetworkAudio::voice_done` | Unknown local voice can fail lookup. Treat absent as complete for dialogue advance. |
| [KillSound](#killsound) | divergent | `src/client/network_audio.cpp::NetworkAudio::stop_voice` | Stops tracked local voice IDs. Apply same immediate cleanup to all held client sounds. |
| [SetListener](#setlistener) | divergent | `src/game/session.cpp::GameSession::step_impl` | Session captures pose before simulation. Reproduce the binding switch, axis order and strict 1024-unit discontinuity. |
| [FormatString](#formatstring) | divergent | `src/engine/localization.cpp::Localization::format` | Catalog substitution differs from Win32 inserts. Match numbered insert formats and missing-ID null. |
| [RegisterConsoleProgram](#registerconsoleprogram) | missing | `src/engine/config.cpp::read_config` | No runtime shell command registry. Add duplicate check and teardown ownership. |
| [GetConsoleVar](#getconsolevar) | missing | `src/engine/config.cpp::read_config` | Startup options lack stable runtime handles. Retain live records separate from server values. |
| [GetVarValueFloat](#getvarvaluefloat) | missing | `src/engine/config.cpp::read_config` | Typed settings lack handle reads. Keep parsed number with each live variable. |
| [GetVarValueString](#getvarvaluestring) | missing | `src/engine/config.cpp::read_config` | No variable-backed string lifetime. Retain exact text until replacement. |
| [SetGlobalPanTexture](#setglobalpantexture) | missing | `src/engine/sky.cpp::SkyState::draws` | Sky draws lack two mutable pan textures. Add independent slots and clear on failure. |
| [SetGlobalPanInfo](#setglobalpaninfo) | missing | `src/engine/sky.cpp::SkyState::draws` | No per-slot UV transform. Sample latest offsets/scales per render. |
| [StartDeviceTrack](#startdevicetrack) | divergent | `src/app/movement_controls.h::MovementControls::event` | SDL events replace acquisition. Latch tracking, suppress gameplay and preserve failure state. |
| [TrackDevice](#trackdevice) | divergent | `src/app/movement_controls.h::MovementControls::event` | Per-event handling lacks bounded batch reads. Preserve device order and raw capture values. |
| [EndDeviceTrack](#enddevicetrack) | divergent | `src/app/movement_controls.h::MovementControls::event` | Capture ends in app UI. Restore polling state before gameplay resumes. |
| [RunConsoleString](#runconsolestring) | missing | `src/engine/config.cpp::read_config` | Static config lacks live command execution. Add ordered parse, variable change and callback dispatch. |
| [EulerRotateX](#eulerrotatex) | divergent | `src/game/original/ExplosionModelFX.cpp::CExplosionModelFX::Update` | Effect composes a turn quaternion. Use matrix round trip about the current right. |
| [EulerRotateY](#eulerrotatey) | divergent | `src/game/original/ExplosionModelFX.cpp::CExplosionModelFX::Update` | Effect quaternion path omits matrix conversion. Re-extract up after every preceding turn. |
| [EulerRotateZ](#eulerrotatez) | divergent | `src/game/original/ExplosionModelFX.cpp::CExplosionModelFX::Update` | Forward turn uses quaternion composition. Preserve matrix conversion sequence. |
| [RotateAroundAxis](#rotatearoundaxis) | divergent | `src/game/original/ExplosionModelFX.cpp::around` | Composes quaternions directly. Match left multiplication and conversion rounding for repeated turns. |
| [AlignRotation](#alignrotation) | divergent | `src/engine/rotation_math.cpp::alignment_axes` | First fallback adds 5 only to Z before further tests. Use the original first perturbation for steep aim. |
| [SetGlobalLightScale](#setgloballightscale) | divergent | `src/game/original/InventoryClient.cpp::CBloodClientShell::SceneLightScale` | Inventory/container branches derive scale. Keep a last-writer RGB state and per-frame reset. |
| [SetObjectScale](#setobjectscale) | divergent | `src/client/effect_scene.cpp::append_effect_models` | Scale used for drawing. Reindex and request model dimensions when changed. |
| [GetObjectPos](#getobjectpos) | divergent | `src/client/world.cpp::ClientWorld::get` | Returns snapshot by ID. Expose live pose including writes since last snapshot. |
| [GetObjectRotation](#getobjectrotation) | divergent | `src/client/world.cpp::ClientWorld::get` | Snapshot rotation may precede local edits. Read live rotation. |
| [SetObjectRotation](#setobjectrotation) | divergent | `src/client/world.cpp::ClientWorld::apply` | Replica updates lack separate local transform mutation. Update transform at setter time. |
| [GetObjectColor](#getobjectcolor) | divergent | `src/game/original/BloodSplatFX.cpp::CBloodSplatFX::Update` | Effect alpha is a normalized scalar. Preserve unusual readback at shell calls, never globally rescale drawing. |
| [SetObjectColor](#setobjectcolor) | divergent | `src/game/original/BloodSplatFX.cpp::CBloodSplatFX::Update` | Continuous effect alpha lacks byte round trip. Quantize at the setter. |
| [GetObjectFlags](#getobjectflags) | divergent | `src/client/world.cpp::ClientWorld::get` | Snapshot lacks live mutation. Read the full client word. |
| [GetObjectUserFlags](#getobjectuserflags) | divergent | `src/client/world.cpp::ClientWorld::get` | User flags in replica values lack checked output contract. Preserve failure result and untouched storage. |
| [GetObjectClientFlags](#getobjectclientflags) | missing | `src/client/world.cpp::ClientWorld::get` | No independent CF notification word. Add client-local storage. |
| [GetObjectType](#getobjecttype) | divergent | `src/client/world.cpp::ClientWorld::get` | Typed replicas use validity separately. Map kinds to original numeric object type and null sentinel. |
| [GetCameraFOV](#getcamerafov) | divergent | `src/game/original/BloodShells.cpp::CBloodClientShell::ViewFovX` | Exposes a computed horizontal FOV. Retain independent vertical angle too. |
| [SetCameraFOV](#setcamerafov) | divergent | `src/game/original/BloodShells.cpp::CBloodClientShell::UpdateZoom` | Zoom moves horizontal value between authored targets. Apply wide per-axis limits on camera writes. |
| [GetCameraRect](#getcamerarect) | missing | `src/app/scene_presenter.cpp::ScenePresenter::camera` | No shell rectangle readback. Persist all edges with mode. |
| [SetCameraRect](#setcamerarect) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::record_view` | Pass viewports are derived. Honor camera-specific saved rect on submission. |
| [SetCameraLightAdd](#setcameralightadd) | missing | `src/app/scene_presenter.cpp::ScenePresenter::camera` | Scene light scale alone cannot supply additive camera tint. Add separate RGB per camera. |
| [SetupParticleSystem](#setupparticlesystem) | divergent | `src/game/original/ObjectParticleFX.cpp::CObjectParticleFX::CreateObject` | Effect setup uses typed settings. Restore partial writes, extension-specific success and particle flag branches. |
| [AddParticles](#addparticles) | divergent | `src/game/original/ObjectParticleFX.cpp::CObjectParticleFX::AddParticles` | Per-effect generators replace correlated draws. Preserve six draws, channel reuse and insertion order. |
| [GetParticles](#getparticles) | missing | `src/engine/particles.cpp::advance_particles` | Vector iteration lacks stable sentinel and handles. Supply ordered live iteration. |
| [SetLineInfo](#setlineinfo) | divergent | `src/game/original/LegacyLines.cpp::CClientCastLineSFX::Geometry` | Recomputed geometry lacks persistent expanding bounds. Track dirty extents and deferred relocation. |
| [AddLine](#addline) | divergent | `src/engine/line_renderer.cpp::add_line` | Draw geometry lacks persistent client line identity. Append to owned list and defer relocation. |
| [SetupPolyGrid](#setuppolygrid) | divergent | `src/game/original/PolyGridFX.cpp::CPolyGridFX::Init` | Effect chooses square widths 2/4/8/16. Support arbitrary legal rectangles, half triangles and destructive failure. |
| [SetPolyGridTexture](#setpolygridtexture) | divergent | `src/app/polygrid_scene.cpp::update_polygrid_scene` | Scene resource resolution bypasses mutable sprite tracker. Bind and reset on each successful change. |
| [SetPolyGridTextureInfo](#setpolygridtextureinfo) | divergent | `src/game/original/PolyGridFX.cpp::CPolyGridFX::Update` | Effect evolves validated settings. Preserve direct unrestricted runtime updates. |
| [GetPolyGridInfo](#getpolygridinfo) | divergent | `src/game/original/PolyGridFX.cpp::CPolyGridFX::Init` | Owned heights and packed colors lack caller access. Share storage through grid lifetime. |
| [FitPolyGrid](#fitpolygrid) | divergent | `src/game/original/PolyGridFX.cpp::CPolyGridFX::Init` | Square effect synthesis constrains dimensions. Preserve exact midpoint and height divisor. |
| [SetLightColor](#setlightcolor) | divergent | `src/game/original/ExplosionLightFX.cpp::CExplosionLightFX::Update` | Floating light color lacks shared RGBA byte storage. Quantize with alpha preservation. |
| [SetLightRadius](#setlightradius) | divergent | `src/game/original/ExplosionLightFX.cpp::CExplosionLightFX::Update` | Frame light values lack growth-only relocation. Update spatial bounds on growth. |
| [GetContainerCode](#getcontainercode) | divergent | `src/client/effect_queries.cpp::ClientEffectQueries::effect_container` | Point query combines selection and classification. Permit separate code read from selected handle. |
| [ClipSprite](#clipsprite) | divergent | `src/engine/mark_clip.cpp::clip_mark` | Mark geometry clipping replaces persistent clipper field. Store handle and resolve when drawing. |
| [GetModelNodeHideStatus](#getmodelnodehidestatus) | missing | `src/app/model_scene.cpp::update_model_scene` | No per-instance shell query. Add byte-index visibility set. |
| [SetModelNodeHideStatus](#setmodelnodehidestatus) | missing | `src/app/model_scene.cpp::update_model_scene` | No mutable shell hide list. Mask affected nodes and retain no-change response. |
| [GetModelAnimation](#getmodelanimation) | divergent | `src/game/original/ViewWeapon.cpp::CViewWeapon::PlayAnimation` | Weapon keeps its own selected clip. Read live per-model tracker and sentinel. |
| [ResetModelAnimation](#resetmodelanimation) | divergent | `src/game/original/ViewWeapon.cpp::CViewWeapon::CancelFiringState` | Weapon reset tied to firing state. Provide independent rewind of both tracker endpoints. |
| [SetModelLooping](#setmodellooping) | divergent | `src/game/original/ViewWeapon.cpp::CViewWeapon::Create` | Weapon initializes looping false. Expose independent toggle without reset. |
| [Parse](#parse) | divergent | `src/engine/model_commands.h::model_commands` | Model-specific command parsing lacks caller cursor and final-command result. Port token scanner for console and music. |
| [GetPolyTextureFlags](#getpolytextureflags) | divergent | `src/client/segment.cpp::ClientCollisionWorld::intersect` | Hit metadata replaces later polygon lookup. Retain polygon identity and query texture flags independently. |
| [SetModelHook](#setmodelhook) | divergent | `src/app/model_lighting.cpp::ModelLighting::apply` | Hardcodes green untextured bit 10 for goggles. Missing user bits 7/8/9 pulsation and replaceable hook. Dispatch after clamp with client time. |
| [InitNetworking](#initnetworking) | divergent | `src/net/transport.cpp::Transport::open_client` | ENet transport creation can fail independently of session teardown. Restore replacement semantics and ordered service reset. |
| [GetScreenSurface](#getscreensurface) | divergent | `src/app/hud.cpp::HudRenderer::draw` | HUD render target is app-owned. Expose one distinguished screen surface across calls. |
| [CreateSurfaceFromBitmap](#createsurfacefrombitmap) | divergent | `src/engine/hud_surface.cpp::HudCanvas::CreateSurfaceFromBitmap` | Caches by resource key so repeat loads alias. Cache decoded asset only and return separate mutable surfaces. |
| [CreateSurface](#createsurface) | divergent | `src/engine/hud_surface.cpp::HudCanvas::CreateSurface` | Rejects above 4096 and zero-initializes RGBA. Support original bounds and renderer format. |
| [DeleteSurface](#deletesurface) | missing | `src/engine/hud_surface.cpp::HudCanvas::CreateSurface` | Canvas retains allocations. Implement explicit release with screen exemption. |
| [DrawBitmapToSurface](#drawbitmaptosurface) | divergent | `src/engine/hud_surface.cpp::read_pcx` | Decodes RGBA before composition. Add direct clipped conversion and preserve load-based success. |
| [DrawSurfaceToSurface](#drawsurfacetosurface) | divergent | `src/engine/hud_surface.cpp::HudCanvas::DrawSurfaceToSurface` | Void RGBA copy skips lock/error and screen dispatch. Support WORD pitch and status. |
| [DrawSurfaceToSurfaceTransparent](#drawsurfacetosurfacetransparent) | divergent | `src/engine/hud_surface.cpp::HudCanvas::DrawSurfaceToSurfaceTransparent` | Compares full RGB. Quantize both key and source before test. |
| [ScaleSurfaceToSurface](#scalesurfacetosurface) | divergent | `src/engine/hud_surface.cpp::hud_scale` | Full-surface integer nearest sampling lacks rectangle and warp fallback. Match coordinate rules. |
| [ScaleSurfaceToSurfaceTransparent](#scalesurfacetosurfacetransparent) | missing | `src/engine/hud_surface.cpp::hud_scale` | Whole-surface scaler has no key. Add keyed path with destination preservation. |
| [FillRect](#fillrect) | divergent | `src/engine/hud_surface.cpp::HudCanvas::FillRect` | Clipped RGBA fill forces alpha 255 and returns void. Match packed output and errors. |
| [GetPointStatus](#getpointstatus) | missing | `src/engine/container.cpp::ContainerShape::contains` | Container membership cannot answer world BSP status. Add main-world classification for gib bounds. |
| [GetPointShade](#getpointshade) | missing | `src/client/flashlight.cpp::CFlashlightFX::Update` | Uses fixed 132/255 minimum. Implement lookup but retain the shell zero-success branch described below. |
| [GetServerConVarValueFloat](#getserverconvarvaluefloat) | missing | `src/engine/config.cpp::read_config` | No session cvar table. Apply incoming name/value pairs before reads. |
| [GetServerConVarValueString](#getserverconvarvaluestring) | missing | `src/engine/config.cpp::read_config` | Config text lacks session scope. Keep latest server string separately. |
| [SetupEuler](#setupeuler) | divergent | `src/engine/properties.cpp::rotation_from_euler` | Direct half-angle quaternion formula changes evaluation. Match matrix path and verify cardinal rotations. |
| [GetRotationVectors](#getrotationvectors) | divergent | `src/engine/model.cpp::rotate_vector` | Individual vector rotations lack ordered three-output API. Match basis and checked output order. |
| [StartMessage](#startmessage) | divergent | `src/net/player_commands.cpp::encode_command` | Typed command construction has no writable cursor. Defer framing until EndMessage. |
| [EndMessage](#endmessage) | divergent | `src/net/transport.cpp::Transport::send` | Reliability chosen by transport call. Default shell sends to guaranteed and consume once. |
| [AddParticle](#addparticle) | divergent | `src/game/original/ObjectParticleFX.cpp::CObjectParticleFX::AddParticles` | Effect-owned arrays lack pending count and stable handles. Preserve append and dirty timing. |
| [StartHMessageWrite](#starthmessagewrite) | missing | `src/engine/save_file.cpp::encode_save` | Save sections use explicit schema. Provide standalone message builder and separate release. |
| [WriteToMessageFloat](#writetomessagefloat) | divergent | `src/net/player_commands.cpp::encode_command` | Typed fields lack incremental writes. Preserve single precision and cursor. |
| [WriteToMessageByte](#writetomessagebyte) | divergent | `src/net/player_commands.cpp::encode_command` | Typed encoding selects field widths. Preserve explicit byte and cursor. |
| [WriteToMessageWord](#writetomessageword) | divergent | `src/net/player_commands.cpp::encode_command` | Typed protocol has no shell cursor. Preserve little-endian word. |
| [WriteToMessageDWord](#writetomessagedword) | divergent | `src/net/player_commands.cpp::encode_command` | Typed commands use schema-defined integers. Preserve four bytes at current cursor. |
| [WriteToMessageString](#writetomessagestring) | divergent | `src/net/player_commands.cpp::encode_command` | Text fields lack sequential NUL semantics. Include terminator and raw-write truncation. |
| [WriteToMessageVector](#writetomessagevector) | divergent | `src/net/player_commands.cpp::encode_command` | Schema values replace ordered component writes. Preserve sequential partial overflow. |
| [WriteToMessageCompVector](#writetomessagecompvector) | missing | `src/net/player_commands.cpp::encode_command` | No LT compressed-vector writer. Implement original ratio packing. |
| [WriteToMessageHString](#writetomessagehstring) | missing | `src/net/player_commands.cpp::encode_command` | No HSTRING wire type. Preserve null versus empty and original bytes. |
| [WriteToMessageHMessageWrite](#writetomessagehmessagewrite) | missing | `src/engine/save_file.cpp::encode_save` | Save sections replace nested writers. Preserve child lifetime and omit header byte. |
| [WriteToMessageObject](#writetomessageobject) | divergent | `src/net/player_commands.cpp::encode_command` | Object IDs have generation semantics. Translate to current 16-bit mapped ID. |
| [ReadFromMessageFloat](#readfrommessagefloat) | divergent | `src/net/player_events.cpp::decode_private` | Typed event decoder lacks rewind. Preserve float and exact end behavior. |
| [ReadFromMessageByte](#readfrommessagebyte) | divergent | `src/net/player_events.cpp::decode_private` | Schema decoder has no reusable reader. Advance one and apply rewind test. |
| [ReadFromMessageWord](#readfrommessageword) | divergent | `src/net/player_events.cpp::decode_private` | Decoded field lacks cursor lifetime. Read two little-endian bytes and test end. |
| [ReadFromMessageDWord](#readfrommessagedword) | divergent | `src/net/player_events.cpp::decode_private` | Schema decoder lacks reusable cursor. Advance four then test end. |
| [ReadFromMessageString](#readfrommessagestring) | divergent | `src/net/player_events.cpp::decode_private` | Text decoded into values. Preserve borrowed lifetime and exceptional cursor behavior safely. |
| [ReadFromMessageVector](#readfrommessagevector) | divergent | `src/net/player_events.cpp::decode_private` | Event vectors lack incremental read behavior. Reset after the third component only. |
| [ReadFromMessageCompVector](#readfrommessagecompvector) | missing | `src/net/player_events.cpp::decode_private` | No LT compact reader. Implement signed ratio expansion. |
| [ReadFromMessageCompPosition](#readfrommessagecompposition) | missing | `src/net/effect_events.cpp::decode_effect` | Effect events lack this world-relative representation. Use world extents and denominator 65536. |
| [ReadFromMessageRotation](#readfrommessagerotation) | divergent | `src/net/effect_events.cpp::decode_effect` | Typed effects validate poses. Preserve four raw values at reader boundary. |
| [ReadFromMessageObject](#readfrommessageobject) | divergent | `src/net/player_events.cpp::decode_private` | Replica generation lookup replaces word map. Resolve against current mapping during dispatch. |
| [ReadFromMessageHString](#readfrommessagehstring) | missing | `src/net/player_events.cpp::decode_private` | Value strings lack null sentinel and ownership. Recreate wrapper and exact skip. |
| [ReadFromMessageHMessageRead](#readfrommessagehmessageread) | missing | `src/engine/save_file.cpp::decode_save` | Section decoder lacks independent nested cursor. Return retained submessage preserving early-null path. |
| [GetVelocity](#getvelocity) | divergent | `src/game/original/MoveMgr.cpp::CMoveMgr::WritePositionInfo` | Body value accessed directly. Read the same live velocity used by integration. |
| [GetAcceleration](#getacceleration) | divergent | `src/game/original/MoveMgr.cpp::CMoveMgr::UpdateMotion` | Movement-local values lack object-backed readback. Expose live acceleration. |
| [GetObjectDims](#getobjectdims) | divergent | `src/client/collision.cpp::ClientCollisionWorld::support` | Collider dimensions used internally. Keep shell-visible unadjusted half-extents separate from sweep skin. |
| [CreateSurfaceFromString](#createsurfacefromstring) | divergent | `src/engine/hud_surface.cpp::HudFont::draw` | Glyph drawing targets existing canvas. Recreate measured allocation and padding. |
| [DrawStringToSurface](#drawstringtosurface) | divergent | `src/engine/hud_surface.cpp::HudFont::draw_glyphs` | Bitmap glyphs use magenta keys. Match measured monochrome coverage and independent foreground/background transparency. |
| [GetStringDimensions](#getstringdimensions) | divergent | `src/engine/hud_surface.cpp::HudFont::text_width` | Bitmap widths and fixed glyph height differ from GDI. Reproduce face-specific extents. |
| [OnEngineInitialized](#onengineinitialized) | divergent | `src/app/frontend.cpp::run_game` | App initializes systems directly. Add a shell initialization boundary with mode and GUID in/out. |
| [OnEngineTerm](#onengineterm) | divergent | `src/game/session.cpp::GameSession::unload_world` | World unload is distinct from app lifetime. Provide final script callback while engine services exist. |
| [OnKeyDown](#onkeydown) | divergent | `src/app/movement_controls.h::MovementControls::event` | SDL order interleaves downs and ups. Batch downs first, retain repeat counts. |
| [OnKeyUp](#onkeyup) | divergent | `src/app/movement_controls.h::MovementControls::event` | Immediate SDL releases can precede later presses in frame. Defer shell key ups and route console separately. |
| [PreLoadWorld](#preloadworld) | divergent | `src/game/session.cpp::GameSession::load_request` | Unified load path lacks separate remote and embedded timing. Issue exactly once before geometry load. |
| [OnEvent](#onevent) | divergent | `src/app/display_options.cpp::DisplayOptions::apply` | Window apply lacks intermediate shell events. Preserve the three boundaries, including partial failure after event 5. |
| [DisconnectEvent](#disconnectevent) | divergent | `src/client/network_client.cpp::NetworkClient::disconnect` | Session disconnect/fail channels lack original event parameters. Preserve host clearing and error-before-delete order. |

### Low impact

| Rule | Class | OpenBlood2 path and function | Finding and action |
|---|---|---|---|
| [GetGameMode](#getgamemode) | divergent | `src/game/session.cpp::GameSession::enter_player` | Entry rules use session state. Expose the start type including disconnected 5. |
| [IsConnected](#isconnected) | divergent | `src/client/network_client.cpp::NetworkClient::connect` | Connection/admission states are separate from local play. Test session presence for both. |
| [Shutdown](#shutdown) | divergent | `src/app/frontend.cpp::run_game` | App owns loop exit. Route an empty shell quit through the same deferred exit queue. |
| [ShutdownWithMessage](#shutdownwithmessage) | divergent | `src/app/frontend.cpp::run_game` | Return paths and logging replace deferred text. Preserve exit text and defer exit safely. |
| [StartOptimized2D](#startoptimized2d) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::record` | Overlay recording lacks the mode gate. Add explicit begin inside 3D. |
| [EndOptimized2D](#endoptimized2d) | divergent | `src/app/scene_presenter.cpp::ScenePresenter::record` | Overlay pass lifetime replaces the transition. Flush and restore at this boundary. |
| [GetRenderModes](#getrendermodes) | divergent | `src/app/display_options.cpp::DisplayOptions::refresh` | Display modes come from SDL. Expose a snapshot with renderer and mode identity. |
| [RelinquishRenderModes](#relinquishrendermodes) | missing | `src/app/display_options.cpp::DisplayOptions::refresh` | No caller-owned mode chain. Provide snapshot disposal. |
| [GetRenderMode](#getrendermode) | divergent | `src/app/display_options.cpp::window_settings` | Settings expose window data only. Return full active renderer record. |
| [ShutdownRender](#shutdownrender) | divergent | `src/app/display_options.cpp::DisplayOptions::set_window` | No independent renderer shutdown state. Keep window flags separate from backup and release. |
| [FreeFileList](#freefilelist) | missing | `src/engine/resources.cpp::Resources::mount` | Resource index owns entries. Supply releasable listing snapshots. |
| [GetWorldInfoString](#getworldinfostring) | divergent | `src/engine/world.cpp::read_world_info` | Checks version 56 but reads text with a 65536 limit. Add caller capacity, count and error translation. |
| [InitMusic](#initmusic) | divergent | `src/game/music_catalog.cpp::MusicCatalog::prepare_level` | Catalog preparation is content-driven. Expose driver capability and failure state. |
| [SetMusicDirectory](#setmusicdirectory) | missing | `src/game/music_catalog.cpp::MusicCatalog::prepare_level` | No stop-and-switch contract. Invalidate playback before changing data root. |
| [InitInstruments](#initinstruments) | divergent | `src/game/music_catalog.cpp::MusicCatalog::prepare_level` | Preparation resolves assets without this capability gate. Stop and initialize the requested pair. |
| [LoadSong](#loadsong) | divergent | `src/game/music_catalog.cpp::MusicCatalog::prepare_level` | Prepared levels replace name lookup. Cache individual song identities. |
| [DestroyAllSongs](#destroyallsongs) | missing | `src/engine/ima_transport.cpp::ImaLoopTransport::stop` | Stopping transport lacks global song destruction. Clear driver cache too. |
| [StopMusic](#stopmusic) | divergent | `src/engine/ima_transport.cpp::ImaLoopTransport::stop` | Transport stop lacks the shell boundary mask. Schedule stop on selected boundary. |
| [PauseMusic](#pausemusic) | divergent | `src/engine/audio.cpp::AudioMixer::pause_output` | Output pause affects the mixer. Suspend music cursor independently. |
| [ResumeMusic](#resumemusic) | divergent | `src/engine/audio.cpp::AudioMixer::pause_output` | Output resume lacks independent driver result. Resume preserved music state. |
| [AddSongToPlayList](#addsongtoplaylist) | divergent | `src/engine/ima_playlist.cpp::prepare_ima_playlist` | Batch preparation skips incremental mutation. Preserve insertion order and partial state. |
| [SetMusicVolume](#setmusicvolume) | divergent | `src/engine/audio.cpp::AudioMixer::set_gains` | Mixer uses normalized gain. Map signed driver units before mixing. |
| [GetSound3DProviderLists](#getsound3dproviderlists) | missing | `src/engine/audio.cpp::AudioMixer::open_output` | No provider snapshots. Supply verified capability list or explicit absence. |
| [ReleaseSound3DProviderList](#releasesound3dproviderlist) | missing | `src/engine/audio.cpp::AudioMixer::open_output` | No list lifetime. Pair with provider enumeration. |
| [StartVideo](#startvideo) | divergent | `src/app/startup_movies.cpp::StartupMovies::start` | Playlist decoder owns clip setup. Honor single active clip, flag 2 and error 11. |
| [StopVideo](#stopvideo) | divergent | `src/app/startup_movies.cpp::StartupMovies::stop_clip` | Clip/audio cleanup has playlist state. Make explicit stop idempotent and clear presentation. |
| [UpdateVideo](#updatevideo) | divergent | `src/app/startup_movies.cpp::StartupMovies::advance` | Wall delta, focus and skip drive playlist. Split presentation from one due decode and retain last-frame blit. |
| [IsVideoPlaying](#isvideoplaying) | divergent | `src/app/startup_movies.cpp::StartupMovies::surface` | Surface availability is separate. Query clip lifetime and translate codes. |
| [CopyString](#copystring) | missing | `src/engine/localization.cpp::Localization::text` | No HSTRING retain. Add shared lifetime with identity. |
| [CreateString](#createstring) | divergent | `src/engine/localization.cpp::Localization::text` | Text values lack ANSI handle identity. Keep original bytes and singleton. |
| [FreeString](#freestring) | missing | `src/engine/localization.cpp::Localization::text` | Automatic text storage lacks release semantics. Implement paired release. |
| [GetStringData](#getstringdata) | divergent | `src/engine/localization.cpp::Localization::text` | Catalog lookup replaces direct byte borrow. Guarantee empty fallback and stable pointer until release. |
| [GetDeviceBindings](#getdevicebindings) | divergent | `src/app/control_bindings.h::control_menu_rows` | Menu rows flatten controls. Rebuild nested action snapshots with original order. |
| [FreeDeviceBindings](#freedevicebindings) | missing | `src/app/control_bindings.h::control_menu_rows` | No detached binding ownership. Add paired snapshot release. |
| [GetDeviceObjects](#getdeviceobjects) | divergent | `src/app/control_bindings.h::control_menu_rows` | Rows enumerate bound actions. Enumerate physical controls separately including unbound ones. |
| [FreeDeviceObjects](#freedeviceobjects) | missing | `src/app/control_bindings.h::control_menu_rows` | No enumeration snapshot. Pair allocation with release. |
| [GetDeviceName](#getdevicename) | divergent | `src/app/control_bindings.h::control_name` | Control labels differ from device instance. Expose instance name and bounded copy behavior. |
| [CPrint](#cprint) | divergent | `src/app/frontend.cpp::run_game` | App logs lack in-game console lines. Queue safely formatted text with color. |
| [GetClientShell](#getclientshell) | divergent | `src/game/session.cpp::GameSession::enter_player` | Embedded shell has value lifetime. Distinguish script from connection. |
| [SetSoftwarePSColor](#setsoftwarepscolor) | missing | `src/engine/sprite_view.cpp::SpriteView::add_particle_system` | No independent software tint slot. Retain separate fallback color. |
| [GetParticlePos](#getparticlepos) | divergent | `src/engine/particles.cpp::advance_particles` | Direct value access lacks handle contract. Expose stored coordinates without system transform. |
| [GetNextLine](#getnextline) | missing | `src/game/original/LegacyLines.cpp::CClientCastLineSFX::Geometry` | Geometry is a value. Provide ordered line handles and end sentinel. |
| [GetLineInfo](#getlineinfo) | missing | `src/game/original/LegacyLines.cpp::CClientCastLineSFX::Geometry` | No mutable line handle readback. Expose endpoint state. |
| [GetPolyGridTextureInfo](#getpolygridtextureinfo) | divergent | `src/game/original/PolyGridFX.cpp::CPolyGridFX::Update` | Animated settings lack checked readback. Expose all four current values. |
| [GetAnimIndex](#getanimindex) | equivalent | `src/engine/model.cpp::animation_index` | First ASCII case-insensitive match and UINT32_MAX miss agree for loaded authored clips. Keep first-match behavior and guard invalid object at boundary. |
| [GetServiceList](#getservicelist) | missing | `src/app/multiplayer_setup.cpp::MultiplayerSetup::request` | Host/join options lack provider list. Supply ordered service capabilities. |
| [FreeServiceList](#freeservicelist) | missing | `src/app/multiplayer_setup.cpp::MultiplayerSetup::request` | No list API. Pair with service enumeration and null error. |
| [SelectService](#selectservice) | missing | `src/net/transport.cpp::Transport::open_client` | No selectable main service. Store validated choice only after success. |
| [GetSessionList](#getsessionlist) | divergent | `src/net/discovery.cpp::LanDiscovery::pump` | Discovery maintains rows asynchronously. Offer main-driver snapshot query and status. |
| [FreeSessionList](#freesessionlist) | missing | `src/net/discovery.cpp::LanDiscovery::close` | Internal discovery cache lacks independent snapshots. Free results without closing query. |
| [GetLobbyLaunchInfo](#getlobbylaunchinfo) | missing | `src/app/multiplayer_setup.cpp::MultiplayerSetup::request` | No legacy lobby launch payload. Provide optional launch state and explicit absence. |
| [IsLobbyLaunched](#islobbylaunched) | missing | `src/app/multiplayer_setup.cpp::MultiplayerSetup::request` | No external lobby-state test. Map absent integration to error. |
| [DeleteColor](#deletecolor) | equivalent | `src/engine/hud_surface.cpp::HudCanvas::FillRect` | Packed RGB values have no disposal. Retain value lifetime. |
| [SetupColor1](#setupcolor1) | divergent | `src/engine/hud_surface.cpp::HudCanvas::FillRect` | Canvas takes packed RGB directly. Preserve high transparency bit for text paths. |
| [SetupColor2](#setupcolor2) | divergent | `src/engine/hud_surface.cpp::HudCanvas::FillRect` | No second constructor. Use same packing function for both. |
| [GetSurfaceDims](#getsurfacedims) | divergent | `src/engine/hud_surface.cpp::HudCanvas::GetSurfaceDims` | Dereferences both even for valid surface. Permit width-only or height-only calls. |
| [GetEngineHook](#getenginehook) | missing | `src/engine/runtime.cpp::Runtime::initialize_window` | SDL window and asset system lack these hook names. Bridge window/resource operations where platform supports them. |
| [StartQuery](#startquery) | divergent | `src/net/discovery.cpp::LanDiscovery::query` | Discovery opens separately and sends nonce-based requests. Reset prior results and send immediately. |
| [UpdateQuery](#updatequery) | divergent | `src/net/discovery.cpp::LanDiscovery::pump` | Offers keyed by instance/port expire after 6 s. Use original cadence and timeout semantics. |
| [GetQueryResults](#getqueryresults) | divergent | `src/net/discovery.cpp::LanDiscovery::pump` | Live vector replaces owned reverse snapshot. Reproduce ordering and identity. |
| [EndQuery](#endquery) | divergent | `src/net/discovery.cpp::LanDiscovery::close` | LAN discovery lifetime replaces driver state. Preserve status distinction and clear results. |
| [EndHMessageRead](#endhmessageread) | missing | `src/engine/save_file.cpp::decode_save` | Decoded values have automatic lifetime. Pair with explicit nested read disposal. |
| [EndHMessageWrite](#endhmessagewrite) | missing | `src/engine/save_file.cpp::encode_save` | No detached message disposal. Pair builder release with nested serialization. |
| [CreateFont](#createfont) | divergent | `src/engine/hud_surface.cpp::HudCanvas::load_font` | Bitmap and width tables replace requested typeface. Emulate metrics and style selection. |
| [DeleteFont](#deletefont) | missing | `src/engine/hud_surface.cpp::HudCanvas::load_font` | Canvas fonts lack explicit handle disposal. Release resources on last use. |
| [Common](#common) | missing | `src/game/session.cpp::GameSession::enter_player` | Game session uses separate services. Expose one borrowed common context per client. |
| [Physics](#physics) | missing | `src/game/session.cpp::GameSession::enter_player` | Physics services split by local and network paths. Bind both to the same client motion contract. |
| [OnTouchNotify](#ontouchnotify) | missing | `src/client/collision.cpp::ClientCollisionWorld::predict` | Collision result has no synchronous shell touch dispatch. Invoke from movement while collision record is current. Released default simply returns OK. |
| [PreUpdate](#preupdate) | missing | `src/game/session.cpp::GameSession::step_impl` | Session pumps events then calls movement/update directly. Add explicit pre phase after ingress for API fidelity. Released default is empty. |
| [DemoSerialize](#demoserialize) | missing | `src/app/demo_flow.h::DemoFlow::reset` | App demo flow lacks client DStream snapshot callbacks. Preserve and restore shell state around playback. |
| [SRand](#srand) | missing | `src/app/demo_flow.h::DemoFlow::reset` | No matching shell reseed point. Synchronize random state after serialization. |
| [GetMusicVolume](#getmusicvolume) | divergent | `src/app/frontend.cpp::run_game` | Reads preference percentage. Report effective driver quantity. |
| [GetSoundVolume](#getsoundvolume) | divergent | `src/engine/audio.cpp::AudioMixer::set_gains` | Preferences lack device readback. Quantize effective gain. |
| [TransformSurfaceToSurfaceTransparent](#transformsurfacetosurfacetransparent) | missing | `src/engine/hud_surface.cpp::hud_scale` | No pivoted keyed scaler. Add four-point warp. |

