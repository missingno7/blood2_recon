# Server frame, clocks and client/server replication

This is a static behaviour specification for the Blood II engine and a porting review of OpenBlood2. The unit of comparison is the engine callback or packet boundary. It does not assume the game DLL has no additional movement, correction or message logic.

**Start with F05, F07, F04, P02 and F08.** A running server normally takes one 10–200 ms step per active call. A hosted client gathers commands before that server call and consumes the resulting packets before its game callbacks. The original replication path can change local play even with no physical network. The detailed [OpenBlood2 divergences](#openblood2-divergences) are ranked by likely player impact. The [TSV](divergences.tsv) uses the same IDs and order.

## Evidence and notation

- **S** means Server.dll and **C** means Client.exe. Every source citation below gives its accepted translation unit, function and hexadecimal RVA relative to that image. All cited function rows were checked as **EXACT_MATCH** in `recon/state/Server.dll.tsv` or `recon/state/Client.exe.tsv`. An accepted caller covers inline code at that site only. File names such as engine_avp2 identify reconstruction directories, not a substitute game binary.
- **Writer confidence.** In this checkout the accepted rows specifically include S `S_Net.cpp::FillPacketFromInfo` 0x1dc35, C 0x49ac0, S `s_client.cpp::WriteUnguaranteedInfo` 0x1ca0d and S `s_client.cpp::sm_FlushUpdate` 0x1c788. The last two have no separate Client.exe rows. Their hosted context is C `s_client.cpp::sm_UpdateClientInWorld` 0x48400. The client creation branch called ReadObjectSubPacket is inline within C `shellnet.cpp::OnUpdatePacket` 0x59620. No separate non-strict writer is required for the rules below. **Layout only / unverified** applies to reconstructed member names, uncalled configurations, uncited writer variants and any inferred ABI outside the matched uses. Do not copy native structs by guessed offsets or infer a second image match from a shared file.
- **[Data]** denotes initializers in `recon/engine/DE/Shared/engine_vars.cpp` lines 13–83, distinct from an exact function claim. Configuration and game code can override these. Engine field names and helper names are reconstruction terminology. **[Exact]** resumes function-backed behaviour. Predicted effects, classifications and fixes are engineering judgments, without runtime traces or builds.
- Packet IDs are decimal. Hexadecimal masks and sentinels use 0x or uppercase digits. u8/u16/u32 are unsigned values, f32 is binary32, little-endian. Times are seconds unless stated. A packet starts at byte zero with ID and flags. Field lists generally start at byte one and precede transport trailers. PVS means potentially visible set. SFX here means a special-effect message, separate from sound.
- Read F01–F10 for the [frame](#frame-and-time), I01–I03 for [input](#input), N01–N05 for [delivery](#network-delivery), W01–W06 for [entry](#connection-and-world-entry), O01–O11 for [objects](#object-replication), P01–P04 for [correction](#client-time-and-correction) and M01–M08 for [messages](#game-visible-message-formats).

## Packet reading guide

| Direction | IDs | Payload order and dispatch |
|---|---|---|
| Client → server | 35, 36, 39 | Hello, goodbye, stage reply. See W02–W06. |
| Client → server | 37, 38, 40, 41 | Held commands plus optional sound completions, standalone sound completions, local command string, game message. See I02–I03 and M01. |
| Server → client | 4–7, 12, 16–17, 19–22 | Protocol, unload, load, player object, assigned ID, cvars, sky, portals, fog lights, preload and compression tables. See W01–W05. |
| Server → client | 8 or compressed 9 | N05 group prefix, then O04 header → O05 creation → O06 animation/clipper → O07 flags/render/scale → O08 pose/attachments, each block conditional. Zero header selects O11 sound or O10 removals. |
| Server → client | 10 or compressed 11 | N05 group prefix, repeated O09 records and final timestamp. Read N04 before choosing channel reliability. |
| Server → client | 13–15, 18 | Game message, group, file change, instant SFX. See M01, N05, O05 and M08. |
| NetMgr internal | 1 | ACK, disconnect, pong and transport groups. See N03–N04. |

## Frame and time

### F01 Client wall clock and pacing

**[Data]** Initial MaxFPS and ClientSleepMS are both zero. **[Exact]** At initialization use timeGetTime as a u32 base. Read seconds as float(unsigned millisecond difference) × 0.001. On active client frames take current = timer + demo offset, or read four recorded bytes for playback state 2. State 1 records sync byte 0 then current. Frame time is current minus last, then save current and update FPS. No simulation clamp here. GetTime and GetFrameTime expose this pair. At frame end MaxFPS 0 disables waiting, otherwise clamp the setting to 10–200. If measured ticks / ticksPerSecond &lt; 1 / MaxFPS, sleep 1 ms until elapsed > deficit or 500 sleeps. This changes presentation pacing and the next input sample.

**Player effect** — Frame pacing changes input sampling and animation cadence.

`C recon/engine/DE/win/timemgr.cpp::time_GetTime 0x67ba0` · `C recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::UpdateFrameTime 0x1e250` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update 0xee20` · `C recon/engine/units/managers/ClientMgr.cpp::cm_HandleMaxFPS 0xed30` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetTime 0x9250` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetFrameTime 0x9260` · `C recon/engine/units/managers/ClientMgr.cpp::cm_Init 0xf300`

### F02 Outer client frame and focus

Set globals and reset counters. Active only, sample time. Sleep ClientSleepMS, reconcile music then sound enable/pause, forward queued key messages unless console is up, then process input if active. Run current shell even inactive. With only a game shell run PreUpdate → Update → UpdateObjects → PostUpdate. Current-shell errors go straight to cm_ProcessError. Normal tail updates all sounds using client frame time, processes console keys and clears downs/ups if open, then statistics, optional console draw and frame cap. Inactive frames can therefore run shell callbacks with stale wall time.

**Player effect** — Focus loss changes which game callbacks and sounds continue.

`C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update 0xee20` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::UpdateAllSounds 0xf2a0`

### F03 Connected client frame

Client NetMgr.Update(current, allowTimeout=true) precedes optional hosted server Update when enabled. Inactive sets flag 1 unless alwaysfocused exists and equals 1. Server failure returns server error plus disconnect. Zero game-frame delta, drain client packets, disconnect on error, derive game delta, then active-only pd_Update. Call PreUpdate and Update regardless of activity, active-only UpdateObjects and world surface effects, then unconditional PostUpdate and refresh frame client object if found. UpdateObjects orders UpdateAnimations, model/sprite trackers, particles, polygrids, lines. Trackers advance only for positive integer client milliseconds. This determines what transforms and animation keys the game sees in each callback.

**Player effect** — The camera or renderer can see a pose one phase early or late.

`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update 0x109b0` · `C recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::ProcessPackets 0x5cc20` · `C recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects 0x1970` · `C recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations 0x1ac0`

### F04 Ingress before simulation

Each server call adds m_TimeOffset to curTime, stores trueDelta = adjusted current − last and replaces last. Set globals, update NetMgr with adjusted current and timeouts enabled, reset diagnostics, drain packets even outside a running world. Both endpoints bracket the drain with StartGettingPackets and EndGettingPackets. Dispatch by packet ID in retrieval order, falling back to file transfer for unknown IDs (server needs a known client). On first handler error end the drain and fail the server call before simulation. A packet already available can affect this very frame.

**Player effect** — Queued input misses the current simulation pass.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `S recon/engine/DE/MiniServ/S_Net.cpp::ProcessIncomingPackets 0x1e854` · `S recon/engine/DE/MiniServ/S_Net.cpp::InitServerNetHandlers 0x1e932` · `C recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::ProcessPackets 0x5cc20`

### F05 One active step and the server clock

For a running, active, unpaused world use exactly one ordinary frame. Compute nominal h = 1 / ServerFPS, scaled candidate h × TimeScale and target = steps × h + base. Compute max(0, trunc((current − target) / h)). That count only advances target bookkeeping after simulation. The engine overwrites the scaled candidate with trueDelta clamped to [0.01, 0.2] seconds and increments float GameTime once before callbacks. GetTime and GetFrameTime return GameTime and that clamped step. On FPS change save GameTime as last target base, use previous target as base and reset steps and FrameCode. No accumulating fixed-step debt. Even zero or negative elapsed advances 10 ms. At 144 active calls/s the lower bound alone gives 1.44 game seconds per wall second. **[Data]** ServerFPS starts at 30 and TimeScale at 1.

**Player effect** — High refresh, stalls and multiplayer catch-up change simulation speed and timer expiry.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `C recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x562c0` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetTime 0x23e1e` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetFrameTime 0x23e2a`

### F06 Pause and nonactive frames

Outside RUNNINGWORLD stop after ingress. With update flag bit 0 or server pause bit 0, keep last time current and call sm_UpdateClientStates once immediately. Skip GameTime, sounds update, shell tick, objects and FrameCode increment. Preserve the previous simulation frame time. Still finish the frame and remove sounds, so client states run twice and eligible updates can carry unchanged time. On active steps trueDelta becomes zero before finish. File transfer receives trueDelta on each client-state pass, including twice on the paused path.

**Player effect** — Joins, removals and idle timestamps can stall or simulation can continue during pause.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FinishUpdateFrame 0x26a44` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientState 0x1c655` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientFileTransfer 0x1c695`

### F07 Server callback and object order

After advancing GameTime, record demo frame count. Per simulated frame update sounds, handle ordinary playback if applicable, call server shell Update(dt) if present, then PreUpdateObjects. Increment FrameCode and zero trueDelta. Walk the object list saving next first, break at the first inactive-mask object and skip objects outside the world. With AutoDeactivate enabled, leaf-list data present and positive timer, decrement by dt and on expiry auto-deactivate and skip. For each remaining object update model tracker with truncated dt × 1000 ms and string-key callback, decrement only positive NextUpdate, and when it crosses ≤ 0 call MID_UPDATE once with null and 0. Ignore its return. Recheck in-world after that callback, then run that object’s physics even when no callback was due. Later objects can observe earlier movement. UpdateSounds ticks tracks unless both marked for removal and unreferenced. **[Data]** AutoDeactivate starts at 0.

**Player effect** — Model keys, AI callbacks and collision queries see different same-frame state.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845` · `S recon/engine/DE/MiniServ/S_Object.cpp::FullObjectUpdate 0x1eed5` · `S recon/engine/DE/MiniServ/S_Object.cpp::UpdateServerObjectStuff 0x1f2ab` · `S recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::UpdateSounds 0x26b66`

### F08 Frame finish and accumulated changes

Finish in this order on every running frame, including pause. Advance all client states, OR object and sound dirty masks into each INWORLD client’s per-ID masks, clear both global change lists, repeatedly drain the removal list until empty, then update clients in world. RemoveSounds follows finish in Update. A valid in-world object is linked at the head on its first zero-to-dirty transition when tracking with a world, then flags accumulate by OR. A client skipped by its timer retains pending bits. Dirtiness created while draining removals misses this merge. RemoveSounds unlinks, terminates and frees only tracks marked for removal with zero client references, disconnecting attachment links first. SetObjectChangeFlags is defined inline in recon/engine/include/managers/servermgr_lt1.h lines 1092–1114. The cited TU owns its accepted row.

**Player effect** — Pending changes or deletion side effects can vanish between sends.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FinishUpdateFrame 0x26a44` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_MergeClientChangeLists 0x26ad2` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ClearChangedObjectList 0x267f6` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ClearChangedSoundTrackList 0x26823` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_UpdateClientsInWorld 0x26aa7` · `S recon/engine/DE/MiniServ/S_Object.cpp::SetObjectChangeFlags 0x1f0ad` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::RemoveSounds 0x26ba0` · `S recon/engine/DE/MiniServ/S_Object.cpp::sm_RemoveObjectsThatNeedToGetRemoved 0x1f6d4`

### F09 World start and restored time

DoStartWorld seeds srand(543), calls shell SRand, determines reusable geometry, calls PreStartWorld(switching) before ending the old world, clears sky IDs, game time and change/removal heads, resolves the DAT, loads or reuses geometry, caches and loads objects, creates the world object. On success set target base and last time to curTime, reset target, target steps, FrameCode, last target base, game time, offset and dt to zero. Run immediately only if requested. DoRunWorld requires a world, caches easy items, ends caching, sets RUNNINGWORLD and last FPS, calls PostStartWorld then finishes a frame without a simulation tick. Restore reads steps, base, target, frame code, previous base, game time and offset only into live fields with RESTORETIME. After portal handling it assigns offset = target − (time_GetTime() + existing offset) even when discarding saved clock fields. This affects the first resumed step.

**Player effect** — World transitions and restores can shift the first callback or deadline.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoRunWorld 0x27ae7` · `S recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreObjects 0xd4b2`

### F10 Demo step exception

Timed playback asks sm_UpdateDemoPlayback for nFrames before recording. Ordinary playback updates sounds first and repeatedly requests playback while the remaining count is zero, then decrements it. Playback ending calls OnPlaybackFinish and returns success immediately, bypassing normal finish. Timed counts may repeat shell, object and FrameCode work with the same dt, while GameTime was advanced once outside the loop. This is the exception to F05.

**Player effect** — Demo playback can advance the wrong number of object frames.

`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `S recon/engine/DE/MiniServ/s_record.cpp::sm_UpdateDemoPlayback 0x1fdd2` · `S recon/engine/DE/MiniServ/s_record.cpp::sm_DemoRecordFrame 0x1fb52`

## Input

### I01 Input edges and held set

On each active client frame gather input into the other 255-byte table. Clear it first, skip device read when tracking devices, then clear commands and axes if input disabled, force-clear or console open. Scan 0…254 ascending to produce held IDs and changed IDs, swap slot, call game OnCommandOn/Off on changed IDs using the new state. Only with a current shell and world opened, send the held list after local callbacks. ClearInput forces this path outside demos. Opening the console can therefore release held actions remotely.

**Player effect** — Opening a console or disabling input can leave a held action active.

`C recon/engine/units/demomgr/DemoMgr.cpp::DemoMgr::GatherInput 0x1df60` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ProcessAllInput 0xf0c0` · `C recon/engine/units/managers/C_Util.cpp::CClientMgr::ForwardCommandChanges 0x1f00` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ClearInput 0xf160`

### I02 Input packet and heartbeat

Accumulate client frame time. ID 37 sends u8 rate (cast to byte first, clamp 2…60), u8 held count, then one u8 per held ID. No axes, position, sequence or timestamps. Send if rate changed (initial 10), count > 64, saved count changed, pending sound bytes, or memcmp differs. The comparison and copy use min(count,64) BYTES of the int array, despite writing one byte per ID. Thus [1,2] → [1,3] alone can be missed. Otherwise send only at accumulator > 0.2 s and no trouble (N02, use Count3). Append sound completions if possible, otherwise send ID 38 first. Both sends use flags 0. Save prefix and count and reset elapsed on the send branch even if transport suppresses it. **[Data]** UpdateRate starts at 10.

**Player effect** — Same-count key swaps and lost releases recover at different times.

`C recon/engine/units/managers/C_Util.cpp::CClientMgr::SendUpdateUnGuaranteed 0x1600` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Init 0xe0b0` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnClientUpdatePacket 0x1ea01`

### I03 Server command and completion dispatch

ID 37 from an unknown client is ignored. For a known client record for demo, alternate slots, clear 255 bytes and read the rate. Only a changed rate restarts the timer, with no server clamp. Read count and set each listed ID to one, collapsing duplicates. Diff indices 0…254 ascending against the previous slot and call server OnCommandOn/Off in that order. Do not treat 255 as a command. Remaining bytes, or standalone ID 38, are u16 soundtrack IDs to packet end. Ignore missing, wrong-kind, null or already-done tracks, otherwise Release with that client’s sound flags. Lost input leaves prior state until another snapshot. ID 40 executes a NUL command only for a local client.

**Player effect** — Press/release order and soundtrack lifetime differ on the server.

`S recon/engine/DE/MiniServ/S_Net.cpp::OnClientUpdatePacket 0x1ea01` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::HandleCommandChanges 0x27c90` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnSoundUpdatePacket 0x1e98d` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnCommandStringPacket 0x1eb56`

## Network delivery

### N01 Per-client update rate

A new client starts at 10 Hz. SetUpdateRate stores the rate, clears adjustment and restarts a millisecond counter. Update returns false at rate zero. Otherwise elapsed = CountMS × 0.001 + adjustment. Send only if elapsed > 1 / rate, then store fmod(elapsed, 1 / rate), restart and return true once, even after several missed periods. At world-update time check trouble first, then INWORLD. Local or FORCE_NEXT (0x10) bypasses the timer without advancing it. Clear force only after passing those checks, before testing world pointer. SetClientInfoFlags replaces the supported bits. Rate is independent of clamped GameTime.

**Player effect** — Publication cadence changes perceived responsiveness and motion granularity.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_OnNewConnection 0x1babc` · `S recon/engine/units/engine_avp2/lttimer.cpp::LTTimer::SetUpdateRate 0x1377a` · `S recon/engine/units/engine_avp2/lttimer.cpp::LTTimer::Update 0x13792` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetClientInfoFlags 0x24352` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnClientUpdatePacket 0x1ea01`

### N02 Congestion gates

Skip a world update if either receive-reorder or outgoing queue count > ConnTroubleCount, nonzero SendBandwidth is exceeded by send BPS, or the connection is in trouble. Trouble includes nonlocal ACK wait > AckTimeout. Unchanged-input heartbeat uses Count3 instead. SendPacket independently returns success without sending unguaranteed nonlocal packets when either queue exceeds Count2. With bandwidth limiting and no 0x40 exemption, over-limit ReallySendPacket drops every unguaranteed send and probabilistically drops guaranteed attempts with probability min(0.7,(rate−limit)/limit) after queuing. **[Data]** Initial defaults are counts 50/70/50, bandwidth 0 and ACK timeout 1.5 s. This can temporarily freeze updates without deleting pending state.

**Player effect** — Overload changes which updates pause and when a client disconnects.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea` · `C recon/engine/units/managers/C_Util.cpp::CClientMgr::SendUpdateUnGuaranteed 0x1600` · `S recon/engine/DE/NewNet/NetMgr.cpp::CBaseConn::IsInTrouble 0x18691` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SendPacket 0x18ed1` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::ReallySendPacket 0x1933f`

### N03 Network time and ACKs

Both managers clamp their own current-minus-last to 0.001…0.3 s. Process forced disconnects (three ID 1 subtype 1 sends), simulated lag, rate counters and timers. LatencySim > 0.001 queues copies until elapsed ≥ setting. Nonlocal ACK at timer > 1/3 s, or piggyback when > 0.125 s, outside packet retrieval and ≥ 44 bytes available. Build ACK resets timer. With timeouts enabled disconnect when receive wait exceeds the driver field named m_Bandwidth in this reconstruction, otherwise reset wait when timeouts disabled. No universal timeout value inferred. ACK control ID 1 subtype 0 carries ping-present byte, optional u16 ping ID, u32 last contiguous frame (FFFFFFFF initially), u32 outgoing counter, then up to eight u32 resend requests. Ping when timer &lt; 0, reset to random 0…3 s. ACK receipt resets ACK wait, retires frames through the acknowledged number and services requests. The pong (subtype 2) must match the pending u16 ping ID. Ping seconds = max(0, measured ms / 1000 − 0.75 × network dt). Resends use subtype 3 groups with u16 lengths or direct packets. A queued frame is resent on even pre-increment request counts.

**Player effect** — Loss recovery, reported ping and timeouts differ under jitter.

`S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::Update 0x18941` · `C recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::Update 0x3ef00` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::LagOrSend 0x190f5` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::BuildAckPacket 0x18c8a` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::ReallySendPacket 0x1933f` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::CheckUnguaranteedInternal 0x1995a` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::AddQueueToFreeList 0x19d79`

### N04 Delivery, ordering and the two update streams

Packet byte zero contains low six ID bits and flags 0x80 guaranteed, 0x40 bandwidth exemption. Guaranteed sends append u32 outgoing frame, queue a copy for nonlocal peers and increment that counter. On remote receive account for four frame bytes and optional two CRC bytes. Accept expected frame and advance, discard older, sort and deduplicate future frames, add 2 s to ACK timer for a future frame, and drain queued frames as gaps close. Both ID 8 and ID 10 go through sm_FlushUpdate with MESSAGE_GUARANTEED. The final ID 8 packet is tagged internally 0x08, so a remote queued copy is held. The final ID 10 has 0x10 and gathers held copies when length + 4 &lt; space, otherwise sends those separately first. Local has no saved queue. Earlier capacity flushes precede those final tags. The ID 10 label alone therefore gives no evidence of independent packet loss. Packet 37 genuinely lacks the guarantee. For remote grouped packets, NetMgr control ID 1 subtype 3 embeds u16 length and complete packet per entry. Grouping starts with the current packet before held entries. The receive queue restores guaranteed frame order. Local receipt skips frame reordering and CRC, handles control packets and strips four bytes on guaranteed data. Simulated lag copies data and cursors without the internal grouping flags.

**Player effect** — Motion can overtake creation or disappear under packet loss.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_FlushUpdate 0x1c788` · `S recon/engine/DE/MiniServ/S_Net.cpp::SendToClient 0x1e0f2` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SendPacket 0x18ed1` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::ReallySendPacket 0x1933f` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::HandleReceivedPacket 0x196c6` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::OnRecvGuaranteedPacket 0x19202` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::GetPacket 0x18f37` · `C recon/engine/units/managers/C_Util.cpp::CClientMgr::SendUpdateUnGuaranteed 0x1600` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::CreateGroupPacket 0x19f74` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::AddToGroup2 0x19fc8` · `C recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::HandleReceivedPacket 0x40710` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::LagOrSend 0x190f5`

### N05 Grouping, capacity and compression

Local, neither batching bit set, or packet length > 255 sends directly including attached clients. Otherwise choose buffer by guaranteed bit and fast bit 2. Queue u8 total length then complete inner packet including ID. Flush full buffer as ID 14 and reset, with a second capacity fallback. The four buffers store 5 and 15, but this drain is invoked on eligible world updates. Copy buffered entries if bytes &lt; remaining group room, else send standalone, then append zero to each update’s group prefix. Read lengths until zero or exhaustion, dispatch known IDs in order, fail on overrun or handler error. Capacity flush occurs at available &lt; requested or forced −1. Reset and seed new packet with zero. Only ID 8 attempts table 0 compression for remote clients when enabled, becoming 9 on success. Client accepts 9 and 11 via respective decompressors and errors on missing table or failure. No ID 11 emission seen here. Normal packet capacity is 1024 bytes with cursor and data length starting at 1. Available space = max(0, capacity − cursor − 7). The inner u8 grouping format here is distinct from N04’s u16 transport group. **[Data]** SCompressPackets starts enabled.

**Player effect** — Game messages can reach the shell on the wrong side of an object change.

`S recon/engine/DE/MiniServ/S_Net.cpp::sm_AddOrQueueClientMessage 0x1e15d` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_OnNewConnection 0x1babc` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_ProcessNagledPackets 0x1cb5f` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_FlushUpdate 0x1c788` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnPacketGroupPacket 0x59440` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket_C 0x5b370` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket_C 0x5b6e0` · `S recon/libs/packet/Packet.cpp::packet_Get 0x1afe6` · `S recon/engine/DE/MiniServ/s_client.cpp::CPacket::NumBytesToWrite 0xb204`

## Connection and world entry

### W01 Local transport and initial connection

LocalConnect establishes both ends pending. Driver Update clears pending, marks local unless ForceRemote, then notifies NetMgr. RecvPacket copies bytes to FIFO tail. GetPacket takes the head only once connected and no longer pending. The server zeroes client state, starts the 10 Hz timer, enables own rotation, sets WAITING, creates transfer and object tables, inserts the client and scans candidates 0…29999 for a free ID. The new zero-ID record participates, so zero is skipped. Call OnAddClient before guaranteed ID 4 (u32 version 5) then ID 12 (u16 assigned ID, u8 local). Client rejects a different version and stores the assigned pair. Local play still has packet boundaries. Server state values are connected 0, waiting 1, putting 2 and in-world 3.

**Player effect** — Local effects and callbacks can run synchronously instead of on packet drain.

`C recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::LocalConnect 0x359d0` · `C recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::Update 0x35920` · `C recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::RecvPacket 0x35c20` · `C recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::GetPacket 0x35a90` · `S recon/engine/DE/MiniServ/S_Net.cpp::CServerMgr::NewConnectionNotify 0x1dbd5` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_OnNewConnection 0x1babc` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnNetProtocolVersionPacket 0x5c820` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnYourIDPacket 0x591e0` · `C recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::SendPacket 0x35a50` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoEndWorld 0x27b67`

### W02 Hello, resources and readiness

After the ID pair register all used files with send-wait and flush, then send available compression tables as guaranteed ID 22. Each starts with bytes (0,index), has (1,index,raw ≤ 768) chunks, then (2,index). The chunk count is floor(length/768)+1 even for exact multiples. Independently StartShell calls enter-server logic then sends guaranteed ID 35 with u16 data length and raw client bytes. Store the bytes and set GOT_HELLO. WAITING clients require RUNNINGWORLD. Virtual ID other than FFFF bypasses remaining checks. Others require hello, then local bypasses files, remote requires zero needed files and WANTALL also zero total. Check state before each transfer update. These gates control when the game receives entry data.

**Player effect** — Resource readiness and admission failure timing differ.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_OnNewConnection 0x1babc` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_SendCompressionTables 0x1be9d` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::StartShell 0xe4c0` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnHelloPacket 0x1ec06` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_CanClientEnterWorld 0x1c411` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientState 0x1c655`

### W03 Load and client callback boundary

On eligible entry send guaranteed ID 5 unload, one ID 16 per console variable (two NUL strings in hash order), then ID 6 (f32 GameTime, u16 world file ID). For hosted local set the shared server world pointer. Set PUTTING/LOADING. Client clears player ID to FFFF, unloads, sets game and previous game time from the packet, game delta zero and period 1/30 s. Initialize prediction. Local requires the shared world, remote calls PreLoadWorld and opens by file ID. After binding and adding objects to BSP, call client OnEnterWorld, mark world opened, then on successful load reply guaranteed ID 39 byte 0. Failure sends no success stage. Remote client OnEnterWorld therefore precedes server OnClientEnterWorld.

**Player effect** — World callbacks can observe a player or settings too early.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_ConnectClientToWorld 0x1c481` · `C recon/engine/DE/MiniServ/s_client.cpp::sm_ConnectClientToWorld 0x47120` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUnloadWorldPacket 0x59420` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnConsoleVar 0x5b9f0` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnLoadWorldPacket 0x59300` · `C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld 0x10db0` · `C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::OnEnterWorld 0xe480`

### W04 Preload barrier

ID 39 byte 0 marks LOADED, any nonzero marks PRELOADED. On the LOADED pass send nonzero portal flags (19, u16 index and u8 flags), preload packets (21), fog lights (20, f32 xyz and radius), then sky (17, raw SkyDef, u16 30 and 30 u16 IDs). Enter PRELOADING. Preload type order is 0 start, 2 models, 4 sprites, 3 textures, 5 touched sounds, 1 end. File IDs are u16, split when remaining room &lt; 50. Client start clears cache tags. End removes untagged sounds, retains client-only model references, destroys uncached models and replies guaranteed 39 byte 1. Local enters both server stages immediately in sm_ConnectClientToWorld, without waiting for replies.

**Player effect** — Lighting and resources can become visible in the wrong entry phase.

`S recon/engine/DE/MiniServ/S_Net.cpp::OnConnectStagePacket 0x1ebda` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_TellClientToPreloadStuff 0x1b7ba` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_TellClientAboutFogLights 0x1b6f1` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_TellClientAboutSky 0x1d446` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnPreloadListPacket 0x5c360` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnPortalFlagsPacket 0x5bcb0`

### W05 Bind player and seed first visibility

On PRELOADED or local call server OnClientEnterWorld(client, hello bytes, length). Null returns an error before binding. Bind both ways, consume matching saved client reference, and unless attached to a parent send guaranteed ID 7 with u16 object ID including attached clients. Reset both sent lists, seed every object with O02 and every soundtrack with NEW plus POSITION and sound flags zero. Mark INWORLD last. Client stores ID separately and resolves it by lookup. This ID can precede object creation. The same finish can send initial objects if N01 allows.

**Player effect** — Owner references and first visible objects can appear on different frames.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientState 0x1c655` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FinishUpdateFrame 0x26a44` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnClientObjectID 0x5bc20` · `C recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::GetClientObject 0x5ce20`

### W06 Exit, disconnect and cleanup

Client goodbye is guaranteed ID 36 if a host exists. Server disconnects its sender with reason 5. On broken connection find and remove client. Detach parent and children, release unfinished soundtrack references, record demo exit and clear local-server marker as appropriate. Leaving INWORLD calls OnClientExitWorld before clearing the backpointer and client object, then sends guaranteed unload 5 and handles local world teardown. OnRemoveClient precedes unlink/free. Client unload resets player ID to FFFF. This governs which object handles survive each callback.

**Player effect** — Exit callbacks may see different live handles.

`C recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::SendGoodbye 0x5cd10` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnClientDisconnectPacket 0x1eb36` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_OnBrokenConnection 0x1c04b` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_RemoveClient 0x1c1ea` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_SetClientState 0x1c3ba` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_GetClientOutOfWorld 0x1c5ca` · `C recon/engine/DE/MiniServ/s_client.cpp::sm_GetClientOutOfWorld 0x473c0` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUnloadWorldPacket 0x59420`

## Object replication

### O01 Per-recipient visibility

After N01 and a world check drain grouped messages. Find the last leaf on the view-position BSP walk, choosing side 1 at signed distance ≥ −0.0001 and side 0 otherwise until IN/OUT. Clear SENT (0x1000) for prior IDs and empty alternate list. If a leaf exists visit its potentially visible set with a fresh visit code. A node walk returns on missing server data. Require in-world and unvisited, and either FORCECLIENTUPDATE (bit 24) or visible and (not OT_NORMAL or has SFX). Include eligible direct attached children. Separately force the parent client’s object if attached, else own object, then valid sky objects from 30 slots, then let that object’s MID_GETFORCEUPDATEOBJECTS extend the list. Add nonnull unsent forced IDs without the visibility filter, including when no view leaf exists. Each recipient can see a different lifetime for the same object.

**Player effect** — Players can retain offscreen objects or miss forced visibility changes.

`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetClientViewPos 0x24408` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_IterateVisList 0x284c9` · `S recon/engine/DE/MiniServ/s_client.cpp::AddVisibleObjects 0x1d12d` · `S recon/engine/DE/MiniServ/s_client.cpp::ShouldSendToClients 0x1caf1` · `S recon/engine/DE/MiniServ/s_client.cpp::VisibleObjectCallback 0x1c8a2` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_AddObjectChangeInfo 0x1c914`

### O02 New-object mask

Initial mask = NEW 0x001 + TELEPORT 0x200. Add SNAPROTATION 0x400 for any quaternion other than (0,0,0,1), FLAGS 0x008 for any CLIENT_FLAGMASK bit (low 16) or nonzero user flags, SCALE 0x010 for any component ≠ 1. Add RENDERINFO 0x040 if RGBA differs from opaque white for sprites or opaque black otherwise. Add MODELINFO 0x020 for a model. Add ATTACHMENTS 0x100 if there are attachments or a model hidden-node pointer. The writer normalizes the mask later. A first-visible or returning object therefore need not carry every default field.

**Player effect** — First sight and reappearance can initialize different visual state.

`S recon/engine/DE/MiniServ/S_Object.cpp::sm_GetNewObjectChangeFlags 0x1edbd` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b` · `S recon/engine/DE/MiniServ/s_client.cpp::WriteObjectRemoves 0x1cbfe` · `S recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x1dc35`

### O03 Dirty producers and motion tolerances

When GetPhysicsVector succeeds clear acceleration. Attempt movement only at displacement² > 0.001. After movement the outside-world flag can queue removal on any strict bounds violation. Otherwise mark POSITION 0x002 only if still in world and actual displacement² > 0.001. SetObjectPos requests SETCHANGEFLAG and TELEPORT. MoveObject rejects reentrant motion, directly copies optimized positions and otherwise ignores displacement² &lt; 0.0001 before the normal path sets position and optionally teleport. Rotation changes compare all four components exactly. SetObjectRotation requests ROTATION 0x004 plus SNAP, RotateObject requests only ROTATION. Scale always dirties. FLAGS tracks changed lower 16 object bits or any changed user flags. Color compares bytes after truncating channel × 255. Light radius sets RENDERINFO. Model animation changes, reset and changed looping set MODELINFO. Successful hide calls and attachment edits use ATTACHMENTS.

**Player effect** — Tiny moves, snaps and same-value resets produce different replica changes.

`S recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectPos 0x24f64` · `S recon/engine/DE/Shared/MoveObject.cpp::MoveObject 0x15f5d` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_DoObjectRotation 0x250ee` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectRotation 0x250db` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_RotateObject 0x251ee` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_ScaleObject 0x25201` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFlags 0x24f93` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectUserFlags 0x24d7c` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectColor 0x24cd9` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetLightRadius 0x2551c` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelAnimation 0x25615` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_ResetModelAnimation 0x25696` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelLooping 0x2571b` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelNodeHideStatus 0x255df` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateAttachment 0x24781` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveAttachment 0x2487a`

### O04 Stream selection and record header

For each unsent ID append to current list. Check room for 100 bytes plus new SFX length and 25 per changed attachment. Try ID 8 fields first, then ID 10 fields, replace pending mask by SENT even if ID 8 wrote nothing. For ID 8 suppress ROTATION and SNAP on own object if SENDCOBJROTATION (0x08) off. Object net bits 2,4,1 respectively suppress ordinary position, ordinary rotation and model MODELINFO. SetNetFlags removes animation bit for non-models. TELEPORT and SNAP survive the ordinary suppressions. NEW then removes TELEPORT and forces POSITION. Strip RENDERINFO on normal, world model, container and camera. Omit a zero mask. Otherwise write low byte, setting 0x80 and appending high byte for any 0x700 bit, then u16 object ID. No per-record size. A zero first byte instead introduces a subtype.

**Player effect** — Own rotation and periodic versus dirty fields can overwrite one another.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_AddObjectChangeInfo 0x1c914` · `S recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x1dc35` · `C recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x49ac0` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetNetFlags 0x21b5a` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetClientInfoFlags 0x24352` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket 0x59620`

### O05 Creation, replacement and file changes

On NEW write type low six bits plus 0x40 if SFX stored and 0x80 if that length ≥ 256. If present write u8 or u16 length respectively then exactly those bytes. Next write world-model BSP name as NUL string, container name plus u16 code, model u16 file and u16 skin (FFFF absent), sprite u16 file, otherwise no resource field. Client NEW removes any old object or sound occupying that non-FFFF ID, creates from the record, applies changes and only then calls SpecialEffectNotify(object, message) for nonempty SFX. A missing object on an ordinary ID 8 delta is an invalid-server-packet error. Separately a successful model/sprite filename change sends guaranteed 15 (object,file,skin as u16) only to clients marked SENT. Unknown ID there is ignored.

**Player effect** — Model swaps and attached effects can start against the wrong pose or generation.

`S recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x1dc35` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadNewObjectInfo 0x5a560` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket 0x59620` · `C recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange 0x59a40` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFilenames 0x2580f` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnChangeObjectFilenamesPacket 0x5b7f0`

### O06 Model and sprite state

After optional creation data, MODELINFO on a model writes u8 animation index with loop bit 0x80, then u8 integer (currentTime × 255) / length or zero if absent/zero length. A sprite writes u32 clipper polygon instead. Client rejects an index outside the model. The regular path allows reset, allows transition only on non-NEW with the object’s existing ANIMTRANSITION flag, sets looping, animation and dimensions then time = length × percent / 255 using integer division. This happens before the new flags field. ID 10 uses percent 0, allows transition and disallows reset. An unchanged animation index then returns even if the loop bit differs. That caller ignores the switch result.

**Player effect** — Animation restart, loop changes and key timing can differ.

`S recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x1dc35` · `S recon/engine/DE/MiniServ/s_client.cpp::WriteUnguaranteedInfo 0x1ca0d` · `C recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange 0x59a40` · `C recon/engine/units/engine_avp2/shellnet.cpp::SwitchModelAnim 0x5a320` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket 0x5b410`

### O07 Flags, color, lights and scale

Following MODELINFO, FLAGS writes u16 engine flags then u32 user flags. Receiver preserves its upper 16 engine bits. RENDERINFO writes two bytes, each channel’s high nibble packed R low/G high then B low/A high. Decode each nibble × 17. Lights append u16 radius, negatives become zero, otherwise cast directly. Relocate a changed light immediately if SCALE absent. SCALE sends f32 x,y and for nonsprites z. Sprite z becomes 1. Apply these before choosing position precision. Fades, light bounds and sprite sizing therefore follow the reduced values.

**Player effect** — Fades, lighting and sprite dimensions can differ visibly.

`S recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x1dc35` · `C recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange 0x59a40` · `C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::CClientShell 0x10380`

### O08 Transform and attachment tail

Following SCALE, POSITION or TELEPORT writes one position, then ROTATION or SNAP writes one rotation. Object flag FULLPOSITIONRES 0x100 selects f32 xyz and quaternion xyz,spin. Otherwise use M05 and M06. ATTACHMENTS writes each child u16, socket u32, f32 offset xyz and compressed rotation regardless of full resolution. Skip an entry with &lt; 30 bytes available. End with u16 FFFF. Models then carry u8 hidden-node count and that many u8 indices. Client removes old attachments before rebuilding, replaces hidden-node storage and appends local FF terminator for nonempty lists. Empty lists clear prior state.

**Player effect** — Attachment offsets or hidden nodes can persist across replacement.

`S recon/engine/DE/MiniServ/S_Net.cpp::FillPacketFromInfo 0x1dc35` · `C recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange 0x59a40`

### O09 Repeated motion stream and timestamp

For every selected object with any net bit, reserve 17 bytes in ID 10. Write u16 object ID OR animation 0x1000, full-axis rotation 0x2000, position 0x4000 or yaw-only 0x8000 (rotation bit enabled and YROTATION 0x800). Client uses low 12 bits as ID. In order write compressed position, yaw else compressed rotation, then animation/loop byte. This repeats independent of dirty bits, even for full-resolution objects. The own-rotation filter of O04 is absent here. No world means ignore the whole packet. Unknown object still consumes each field. Existing transforms go to prediction with new and snap both false. End the last ID 10 with u16 FFFF and f32 server GameTime even if no motion was written.

**Player effect** — Idle clock delivery and recovery of repeated motion differ.

`S recon/engine/DE/MiniServ/s_client.cpp::WriteUnguaranteedInfo 0x1ca0d` · `S recon/engine/DE/MiniServ/s_client.cpp::WriteEndUpdateInfo 0x1cb39` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket 0x5b410` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadEndPacket 0x5b640`

### O10 End-of-update ordering and disappearance

After selected objects process queued events in list order, reserving 35 bytes each, then unlink and release even if filtered. Send tracks, check room for 16, then compare prior IDs to SENT. Each removal run starts 00 03 and consumes the remainder as u16 IDs, restarting after a flush. Client removes matching object or sound, ignores unknown ID. Re-seed surviving hidden objects with O02 and sounds with NEW plus POSITION, releasing unfinished sound references. Append O09 time to the other stream. Force-flush ID 8 if payload > 1 byte (prefix zero alone is insufficient), always flush ID 10. Swap lists and, if requested, clear sky-dirty and send sky. Reappearing replicas take the creation path again.

**Player effect** — Leaving and re-entering visibility can preserve effects that should restart.

`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea` · `S recon/engine/DE/MiniServ/s_client.cpp::WriteObjectRemoves 0x1cbfe` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_SendSoundTracks 0x1d170` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_FlushUpdate 0x1c788` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket 0x59620` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadObjectRemoves 0x5b260`

### O11 Sound subrecords and range

00 00 starts a play event with u16 file. For 3D/ambient skip at player distance² > 4 × outer². CLIENTLOCAL applies only to the matching player and omits spatial position. 00 01 starts a track with u8 changes and u16 ID. Skip removed tracks, expired tracks with sound data, and spatial tracks if both player and view distance² ≥ 4 × outer². For attached or client-local owner matches set CLIENTLOCAL and remove position. New tracks add a reference and u16 file. Both file headers then use per-client file cache delta u8 (all 7 when unavailable), bit 1 u16 play flags, bit 2 u8 priority, bit 4 spatial u16 outer capped at 65535 and u8 inner ratio × 255 / encoded outer. Track narrows ratio to byte before min, event uses dword first. Optional CTRL_VOL u8, otherwise default 100. New TIMESYNC track adds rounded elapsed ms, one byte if &lt; 255 else FF and u32. Compressed position last for a spatial nonlocal event or POSITION track. No zero-outer special case in these writers. The equality difference changes audible boundaries. Decode inner as byte × outer / 255. Local override takes the frame player object’s position or zero if absent.

**Player effect** — Sound starts, cutoff distance and late-join offsets differ.

`S recon/engine/DE/MiniServ/S_Net.cpp::WriteEventToPacket 0x1e613` · `S recon/engine/DE/MiniServ/S_Net.cpp::FillInPlaysoundMessage 0x1e62e` · `S recon/engine/DE/MiniServ/s_client.cpp::sm_SendSoundTracks 0x1d170` · `S recon/engine/DE/MiniServ/S_Net.cpp::FillSoundTrackPacketFromInfo 0x1e362` · `S recon/engine/DE/MiniServ/S_Net.cpp::GetSoundFileIDInfoFlags 0x1e5a2` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadPlaySound 0x5a900` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadNewSoundInfo 0x5ae20` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadSoundSubPacket 0x5ace0`

## Client time and correction

### P01 Server time seen by the client

At world load set ClientGameTime to the server time, sync to client CurTime and empty moving and rotating lists. A timestamp advances shell GameTime only if strictly newer. Every timestamp sets ServerPeriod = 1 / client UpdateRate even for equal/old time. This uses the raw setting, with no wire clamp or zero guard at this site. After the entire drain, GameFrameTime = GameTime − LastGameTime, then LastGameTime = GameTime. Both game getters return zero without a current shell. Several packets can yield one large delta. No new timestamp normally yields zero. The separate prediction clock does not drive these getters.

**Player effect** — Client timers can advance between authoritative updates.

`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld 0x10db0` · `C recon/engine/units/engine_avp2/predict.cpp::pd_InitialServerUpdate 0x43d20` · `C recon/engine/units/engine_avp2/shellnet.cpp::ReadEndPacket 0x5b640` · `C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update 0x109b0` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetGameTime 0x9270` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetGameFrameTime 0x9290`

### P02 Immediate correction versus smoothing

**[Data]** Prediction is initialized to 0 in engine_vars. **[Exact]** ID 8 NEW implies TELEPORT on unpack. For movement, if prediction is off, NEW, TELEPORT or period zero, call OnObjectMove(new OR teleport, target) then force cm_MoveObject. For rotation use OnObjectRotate(new OR teleport OR snap, target) then cm_RotateObject. A teleport snaps rotation only when a rotation field exists. With prediction enabled an immediate correction unlinks that channel, clears remaining time and records target. Disabled path calls through directly and does not perform that unlink. Otherwise replace target, move the object link to the corresponding active list and reset duration to 1.1 × ServerPeriod. No distance-based warp or local-player exemption in these handlers. ID 10 passes both booleans false. Prediction may be changed at runtime.

**Player effect** — Remote players can trail their latest received pose and teleports can blend.

`C recon/engine/units/engine_avp2/shellnet.cpp::UnpackObjectChange 0x59a40` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUnguaranteedUpdatePacket 0x5b410` · `C recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove 0x43d50` · `C recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate 0x43ed0`

### P03 Active-frame interpolation

Only with prediction enabled, dt = max(0, CurTime − sync). Advance prediction time and replace sync. Process moving list then rotating list. For each, consume min(remaining,dt), fraction = consumed / remaining. Lerp from current pose toward latest target, callback with false, force apply, subtract consumed. For rotation use quat_Slerp, negate second quaternion for negative dot and use sine weights if 1 − abs(dot) > 0.00001, linear weights otherwise. At remaining ≤ 0 store resulting pose, zero remaining and unlink. Retargeting starts from the displayed value. With no further packet stop at target. No velocity extrapolation or replay in pd_Update. The inline slerp implementation is in recon/libs/lt1quat/quat_lt1.h lines 141–182.

**Player effect** — Retargeting and turns follow different trajectories during jitter.

`C recon/engine/units/engine_avp2/predict.cpp::pd_Update 0x44040` · `C recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove 0x43d50` · `C recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate 0x43ed0` · `C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update 0x109b0`

### P04 Apply pose and refresh spatial state

cm_MoveObject only skips distance² &lt; 0.001 when force is false. Prediction always passes true, including tiny or zero corrections. Copy position, rebuild min/max from dimensions, then with world present retransform backed world models or containers, recompute radius and type-specific center and add to BSP. cm_RotateObject copies quaternion and updates backed world-model/container transforms. A move callback precedes spatial refresh, so callback queries and subsequent effect queries can observe different state.

**Player effect** — Camera and effect queries can observe stale spatial bounds.

`C recon/engine/units/managers/C_Util.cpp::cm_MoveObject 0x26b0` · `C recon/engine/units/managers/C_Util.cpp::cm_RotateObject 0x2860` · `C recon/engine/units/engine_avp2/predict.cpp::pd_Update 0x44040` · `C recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove 0x43d50` · `C recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate 0x43ed0`

## Game-visible message formats

### M01 Game message envelope and routing

StartMessage records a u8 message ID outside the payload. EndMessage defaults to guaranteed. EndMessage2 uses caller flags and releases routed messages. For client → server ID 41 and server → client ID 13 append the game ID AFTER the typed payload, before any NetMgr trailer. Server null destination iterates all clients, otherwise just the target, through N05. PopType removes the final byte, returning 0 if absent. Dispatch OnMessage with the remaining LMessage and, on server, the known sender after demo recording. Client send requires a current shell. Internal server object messages instead rewind to offset 1 and synchronously pass sender, u32 message ID and message to ObjectMessageFn. Server-shell object messages similarly call OnObjectMessage. This separates network ID width from local routing.

**Player effect** — Unadapted shell messages have no generic delivery path.

`C recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::StartMessage 0x64b0` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndMessage 0x6550` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::EndMessage2 0x64e0` · `C recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::SendToServer 0x60e0` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartMessage 0x21fa3` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage 0x22211` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage2 0x22112` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToClient 0x22225` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToObject 0x22298` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToServer 0x2234a` · `S recon/engine/DE/MiniServ/S_Net.cpp::CPacket::PopType 0x1ec44` · `S recon/engine/DE/MiniServ/S_Net.cpp::OnMessagePacket 0x1eb82` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnMessagePacket 0x5b780`

### M02 Primitive payloads

For valid, in-bounds uncompressed fields, append values in call order without tags or alignment. Byte, word and dword use 1, 2 and 4 little-endian bytes. Float uses four IEEE binary32 bytes. Vector is three floats x,y,z. WriteToMessageRotation uses four floats x,y,z,spin, distinct from compressed rotation. Corresponding reads consume the same widths. This equivalence covers the scalar and vector payload bytes only.

**Player effect** — No difference for valid plain primitive payloads.

`S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteByte 0x12de6` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteWord 0x12df7` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteDWord 0x12e08` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteFloat 0x12e19` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteVector 0x12e66` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteRotation 0x12edf` · `S recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageRotation 0x4ab0` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadVectorFL 0x12c2b` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadRotationFL 0x12cc3`

### M03 Plain strings, HSTRING and nested messages

Plain string is bytes through NUL, null pointer writes one zero. HSTRING uses u16 byte count then raw storage, FFFF null, zero empty, ordinary nonempty string count includes NUL. Reader constructs from the string bytes and advances by the transmitted count. Formatted helpers write u16 reported length and those bytes, zero on formatting failure. Nested messages write u16 (DataLen − 1) and the entire child payload excluding packet byte zero regardless of current cursor. FFFF denotes null. A nonnull read copies into a fresh packet and starts at offset 1. An empty child and a null child are distinct. These widths determine the interpretation of every following field.

**Player effect** — A legacy payload misaligns immediately after a string or nested message.

`S recon/libs/packet/Packet.cpp::CPacket::WriteString 0x1b0fd` · `S recon/libs/packet/Packet.cpp::CPacket::ReadString 0x1b064` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteString 0x12e2e` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteHString 0x12fcc` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadHStringFL 0x12b8b` · `S recon/engine/DE/win/stringmgr.cpp::str_CreateString 0x29791` · `S recon/engine/DE/win/stringmgr.cpp::str_GetStringBytes 0x2991b` · `S recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::WriteHStringArgList 0x28b6d` · `C recon/engine/units/managers/clmessagehelper.cpp::CLMessageHelper::WriteHStringArgList 0x11f70` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteMessage 0x12f3c` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadMessageFL 0x12d3a`

### M04 Object references

Outside save mode both helpers write a u16 engine object ID or FFFF null. Server read resolves an in-range object record only, client uses cm_FindObject. Unresolved returns null. In server saving mode substitute serialization IDs and on read search object-type lists by serialization ID. The same bytes must refer to the current replica mapping at the time of dispatch.

**Player effect** — A live object reference cannot round-trip in ordinary messages.

`S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteObject 0x12e54` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadObjectFL 0x12c07` · `S recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::WriteObject 0x28b38` · `S recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::ReadObjectFL 0x28aa8` · `C recon/engine/units/managers/clmessagehelper.cpp::CLMessageHelper::WriteObject 0x11d60` · `C recon/engine/units/managers/clmessagehelper.cpp::CLMessageHelper::ReadObjectFL 0x11cb0`

### M05 Compressed position and vector

World position writes three u16 words. For each axis truncate ((value − min) × inverseExtent × 65536) to the original unsigned integer and take low 16 bits. Combined high bits are computed but not written. Decode min + (max − min) × word / 65536. There is no saturation, so an exact normalized 1 encodes zero. CompVector is nine bytes. Choose signed A with largest absolute value, strict greater comparisons favor x then y then z. B,C are remaining components in xyz order. Quantize abs(component)/abs(A) × 262143 by truncation. Write f32 A, low u16 B, low u16 C and u8 order. Bits 7…6 are axis 0/1/2, bit 5 sign difference B vs A, bits 4…3 B high, bit 2 sign difference C, bits 1…0 C high. Restore each minor component as A × integer / 262144 with relative sign, then permute. No explicit all-zero division guard in the writer. Tiny position and direction errors are visible even on local loopback.

**Player effect** — Position and direction no longer have legacy quantization.

`S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteCompPos 0x12eb4` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteCompVector 0x12ea1` · `S recon/engine/DE/Shared/impl_common.cpp::ic_EncodeCompressWorldPosition 0xfddd` · `S recon/engine/DE/Shared/impl_common.cpp::ic_ReallyWriteCompressWorldPosition 0xfe50` · `S recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressWorldPosition 0xfea7` · `S recon/engine/DE/Shared/impl_common.cpp::ic_WriteCompressVector 0xfb89` · `S recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressVector 0xfd04`

### M06 Compressed rotation and yaw

From quaternion matrix columns forward F and up U truncate to signed bytes [(1+Fy)×63.9, (1+Fx)×63.9, Fz×127.9, Ux×127.9, Uy×127.9, Uz×127.9]. Decode provisional forward as (2b1/127−1, 2b0/127−1, b2/127). Project F + (0,50,0) perpendicular to F. If projected up length² > 0.1 and its normalized dot with original up > 0.999 or &lt; −0.999, negate byte 0 to signal three bytes, also negate byte 1 for the negative case. Use −1 for negated zero. Otherwise write all six. Decode by reversing signs and deriving normalized up/forward with optional up flip, or taking explicit up / 127. Form right = forward × up, remake forward = up × right, normalize both, remake up = right × forward and convert basis to quaternion. Yaw alone is signed byte trunc(atan2(Fx,Fz) × 127/π), reconstructed Euler (0,byte × π/127,0).

**Player effect** — Network orientation and yaw lose legacy rounding and field lengths.

`S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteCompRotation 0x12f29` · `S recon/engine/DE/Shared/impl_common.cpp::ic_EncodeCompressRotation 0xff47` · `S recon/engine/DE/Shared/impl_common.cpp::ic_ReallyWriteCompressRotation 0x10157` · `S recon/engine/DE/Shared/impl_common.cpp::ic_UncompressSuperRotation 0x10095` · `S recon/engine/DE/Shared/impl_common.cpp::ic_UncompressRotation 0x10232` · `C recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressRotation 0x2af60` · `S recon/engine/DE/Shared/impl_common.cpp::ic_WriteYRotation 0x104b7` · `C recon/engine/DE/Shared/impl_common.cpp::ic_ReadYRotation 0x2b9b0`

### M07 Cursor and overflow behaviour

Byte zero is reserved. ResetPos and CSBase::ResetRead set cursor to 1. Successful typed FL reads call CheckAutoReset which rewinds immediately when bytes remaining ≤ 0 unless error-flags bit 0 is set. ReadMessageFL’s null case returns before that check. CSBase::ReadFromMessageString uses ReadStringPointer directly without auto-reset. ReadStringFL instead requires a nonnull buffer and positive capacity, truncates with final NUL and checks reset. Raw lengths narrow to u16. Typed overflows are reported via status bits. ReallySendPacket marks forced disconnect on an overflow flag and returns false. Ordinary field readers returning LT_OK alone do not prove a valid payload. A typed write needs cursor + size strictly below max length. A typed read needs cursor + size below allocation size and at most DataLen. Raw writes instead clip to remaining capacity. CPacket template definitions are in recon/libs/packet/packet.h lines 214–269. Server.dll exact byte instantiations in the lmessage.cpp TU are CPacket::WriteType at 0x10bb5 and CPacket::ReadType at 0x10a79.

**Player effect** — Exact-end rereads, strings and oversized fields return different results.

`S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ResetPos 0x12f99` · `S recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ResetRead 0x50c5` · `S recon/engine/units/engine_avp2/lmessage.cpp::CheckAutoReset 0x12a8e` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadByteFL 0x12a6e` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadMessageFL 0x12d3a` · `S recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageString 0x4da3` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadStringPointer 0x12a5b` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadStringFL 0x12b15` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteRaw 0x12e3f` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadRawFL 0x12be7` · `S recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::GetStatus 0x12fa5` · `S recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::ReallySendPacket 0x1933f` · `S recon/libs/packet/Packet.cpp::CPacket::WriteRaw 0x1b130`

### M08 Persistent and instant special effects

SetObjectSFXMessage stores a copy excluding the packet ID and updates BSP eligibility. It does not itself enqueue a normal changed-field SFX delta. O05 delivers the payload on NEW. Instant SFX uses ID 18 and position to choose recipients, with no game-ID suffix added by SendSFXMessage. A single local client gets a direct queue call, otherwise walk the origin’s PVS for objects with clients. Client invokes SpecialEffectNotify with null object. Thus an effect tied to a newly visible object and a transient world event differ in lifetime and ordering.

**Player effect** — Instant and attached effects can reach different recipients or start out of order.

`S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectSFXMessage 0x22306` · `S recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectSpecialEffectMessage 0x1f79d` · `S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendSFXMessage 0x22324` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendToVisibleClients 0x28536` · `S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendClientInfo 0x28628` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnInstantSpecialEffect 0x5bbe0` · `C recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket 0x59620`

## OpenBlood2 divergences

47 rules give **36 divergent**, **10 missing** and **1 equivalent**. Divergent means an implementation exists with different semantics. Missing means the specific engine contract has no counterpart in the inspected path. Equivalent is limited to the stated scope. Rankings prioritize simulation and presentation over compatibility with old wire bytes. Paths below are relative to `D:/Prog/OpenBlood2/`. The rule ID links to the original evidence.

### High impact

**1. [F05](#f05-one-active-step-and-the-server-clock) · One active step and the server clock** — divergent

`src/app/session_playback.h::app_frame_delta` · `src/server/clock.h::ServerClock::advance` · `src/server/session.cpp::ServerSession::tick` · `src/game/session.cpp::GameSession::step_impl` · `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter`

Local finite nonnegative gameplay deltas cap at 0.1 s without a floor. Multiplayer accumulates 1/60 s, runs 0–6 ticks, discards excess whole ticks and keeps the fractional remainder. Server getters read Objects time, advanced after the shell callback. AI, timers and movement diverge at high FPS and during stalls. Port CServerMgr::Update clock logic to both paths. Advance the shared server clock before shell Update and avoid advancing it again in Objects::advance. Pace dedicated calls independently of the 1 ms polling sleep.

**2. [F07](#f07-server-callback-and-object-order) · Server callback and object order** — divergent

`src/game/session.cpp::GameSession::step_impl` · `src/engine/objects.cpp::Objects::advance` · `src/game/server_physics.cpp::ServerAdapter::advance_physics` · `src/game/server_models.cpp::ServerAdapter::advance_models`

Shell runs before audio. A snapshot of object IDs uses absolute deadlines, checks outside-world removal before dispatch and finishes removals, followed by separate physics, projectile and model passes. A due callback is one-shot here too. Same-frame poses, string keys and collisions can differ. Port PreUpdateObjects and FullObjectUpdate with per-object tracker → callback → physics and defer removal draining to F08.

**3. [F04](#f04-ingress-before-simulation) · Ingress before simulation** — divergent

`src/server/main.cpp::main` · `src/app/network_frontend.cpp::run_network_session` · `src/server/network.cpp::ServerNetwork::pump`

Dedicated and listen loops run all due ticks before pump. Input waiting at loop entry misses those ticks. Pump also handles publication, so simply moving the entire call would publish old state. Split ServerNetwork::pump into ingress and egress. Port ProcessIncomingPackets before shell simulation and send only after F08.

**4. [P02](#p02-immediate-correction-versus-smoothing) · Immediate correction versus smoothing** — divergent

`src/client/network_client.cpp::NetworkClient::update` · `src/client/network_state.cpp::NetworkWorldReceiver::sample` · `src/client/network_world.cpp::NetworkWorldReceiver::reset_history` · `src/client/network_movement.cpp::NetworkMovement::receive`

Network replicas normally use delayed history sampling. The predicted owner and its direct children are excluded. Setup, pose revisions and movement ACKs provide different correction paths. Default remote motion can lag even without packet loss. Port pd_OnObjectMove and pd_OnObjectRotate with an engine Prediction switch initially off. Apply explicit teleports and snaps in the receive phase, and keep game-level movement reconciliation separate.

**5. [F08](#f08-frame-finish-and-accumulated-changes) · Frame finish and accumulated changes** — divergent

`src/engine/objects.cpp::Objects::advance` · `src/engine/objects.cpp::Objects::finish_frame` · `src/game/session.cpp::GameSession::step_impl` · `src/server/network.cpp::ServerNetwork::pump` · `src/net/world_patch.cpp::make_world_patch` · `src/game/server_audio.cpp::ServerAdapter::advance_prepared_audio`

The fork drains during Objects::advance and again after players and damage, then compares snapshots at publish time. Transient changes that return to the last value lose their edge. Finished auto-remove voices retire in the audio pass. Port SetObjectChangeFlags, sm_MergeClientChangeLists and sm_FinishUpdateFrame. Keep independent pending bits for every recipient.

**6. [N04](#n04-delivery-ordering-and-the-two-update-streams) · Delivery, ordering and the two update streams** — divergent

`src/net/transport.cpp::Transport::send` · `src/server/network.cpp::ServerNetwork::pump` · `src/client/network_state.cpp::NetworkWorldReceiver::receive`

State is sent without ENET_PACKET_FLAG_RELIABLE while other channels, including Baseline, are reliable. Membership and state can arrive independently. A missing motion update need not block later server state. Port sm_FlushUpdate and ReallySendPacket ordering or put both logical server streams on one ordered reliable lane with the same dispatch boundary. Keep client ID 37 independently droppable.

**7. [F02](#f02-outer-client-frame-and-focus) · Outer client frame and focus** — divergent

`src/app/frontend.cpp::run_game` · `src/game/session.cpp::GameSession::step_impl`

Focus affects controls and menu pause gates the entire gameplay step. The session mixes simulation, movement, effects and audio without the engine’s two shell paths. Port the CClientMgr::Update phase order, separating focus, simulation pause and console capture. Test background frames with a hosted world.

**8. [F03](#f03-connected-client-frame) · Connected client frame** — divergent

`src/app/network_frontend.cpp::run_network_session` · `src/client/network_client.cpp::NetworkClient::update` · `src/game/session.cpp::GameSession::step_impl`

The host ticks and pumps before the network client update. Local player messages and movement run after server physics/models, followed by separate effect updates. Port CClientShell::Update and CClientMgr::UpdateObjects as ordered stages. Feed input before the local server and apply received transforms before game PreUpdate.

**9. [N01](#n01-per-client-update-rate) · Per-client update rate** — divergent

`src/server/network.cpp::ServerNetwork::receive` · `src/server/network.cpp::ServerNetwork::pump` · `src/server/clock.h::ServerClock::advance` · `src/game/client_replication.cpp::GameSession::publish_client_objects`

After BaselineReady the next publication is at ticks + 3 and each publication schedules another +3, nominally 20 Hz. Local publication is a direct frame capture. No client-selected timer or one-shot bypass. Port LTTimer and sm_UpdateClientInWorld admission checks. Use a per-peer wall counter, preserving overshoot and queued changes.

**10. [P03](#p03-active-frame-interpolation) · Active-frame interpolation** — divergent

`src/client/network_state.cpp::NetworkWorldReceiver::sample` · `src/client/network_state.cpp::mix` · `src/client/network_movement.cpp::NetworkMovement::receive`

Remote history brackets mapped time and holds endpoints. It blends scale, color, alpha and compatible animation time too, and uses sign-adjusted normalized linear quaternion interpolation. MovementAck separately restores accepted body state and replays frames and impulses. Port pd_Update using independent movement and rotation countdowns and the original slerp branch. Do not apply a second presentation delay to these replicas. Preserve shell-specific movement logic until separately verified.

**11. [O01](#o01-per-recipient-visibility) · Per-recipient visibility** — divergent

`src/server/session.cpp::ServerSession::snapshot` · `src/game/client_replication.cpp::capture_client_objects`

Capture walks the living registry and copies every live record. Player identity varies, but the object set lacks the view-leaf, direct-child and game force-list selection. Port the visibility and force passes from sm_UpdateClientInWorld with per-recipient visit and sent marks. Preserve a separate collision view if needed.

**12. [P01](#p01-server-time-seen-by-the-client) · Server time seen by the client** — divergent

`src/game/client_replication.cpp::capture_client_objects` · `src/client/network_clock.h::NetworkClock::sample` · `src/client/network_client.cpp::NetworkClient::update`

The frame contains server.world_time(). Presentation extrapolates a monotone mapped clock using latency plus local elapsed capped at 0.25 s, then samples 0.1 s behind. This does not expose a discrete, post-drain server frame delta. Port ReadEndPacket and CClientShell::Update’s game-clock calculation. Expose wall, received game and presentation time separately.

**13. [F06](#f06-pause-and-nonactive-frames) · Pause and nonactive frames** — divergent

`src/app/frontend.cpp::run_game` · `src/app/session_playback.h::step_app_session` · `src/app/network_frontend.cpp::run_network_session`

Local pause skips stepping, and waiting for a player drains removals only. Hosted menu state gates controls separately from the tick loop. Neither reproduces the engine pause branch. Port both branches of CServerMgr::Update and keep client-state, transfer and send work live while simulation is paused.

**14. [I01](#i01-input-edges-and-held-set) · Input edges and held set** — divergent

`src/client/network_input.h::NetworkInput::advance` · `src/client/network_client.cpp::NetworkClient::update` · `src/app/frontend.cpp::run_game`

MovementInput is sampled at 60 Hz with six-tick catch-up, accumulated mouse deltas divided among ticks and separate actions. Blocked commands yield empty samples without the generic edge stream. Port GatherInput’s slot diff and ForwardCommandChanges around SDL bindings. Keep the 255-entry command table distinct from axes and player-specific payloads.

**15. [I02](#i02-input-packet-and-heartbeat) · Input packet and heartbeat** — divergent

`src/client/replica_movement.cpp::ReplicaMovement::report` · `src/client/network_movement.cpp::NetworkMovement::update` · `src/server/network.cpp::ServerNetwork::receive`

The State channel carries MovementReport with owner, sequence, move, controls, pitch, origin, steps and impulse sequence. Report period is 1/30 s or 12 accumulated steps. No held-list heartbeat or requested update-rate byte. Port SendUpdateUnGuaranteed with explicit little-endian prefix comparison. Test a same-count replacement and the strict 200 ms boundary.

### Medium impact

**16. [I03](#i03-server-command-and-completion-dispatch) · Server command and completion dispatch** — missing

`src/server/network.cpp::ServerNetwork::receive` · `src/server/player_movement.cpp::ServerSession::queue_movement` · `src/server/audio.cpp::ServerSession::take_audio_events`

The fork queues movement reports and typed commands and exports audio events. This receive path has no generic per-slot comparison, completion tail or local engine command handler. Port OnClientUpdatePacket, HandleCommandChanges and OnSoundUpdatePacket before simulation. Limit accepted command IDs to the valid range and retain the local-only command restriction.

**17. [W03](#w03-load-and-client-callback-boundary) · Load and client callback boundary** — divergent

`src/game/session.cpp::GameSession::enter_player` · `src/client/network_client.cpp::NetworkClient::receive` · `src/server/network.cpp::ServerNetwork::receive`

Local entry calls server then client inline. Remote Ready creates the player in join before the baseline reaches the client. No matching unload, cvar and clock packet sequence defines the client callback. Port sm_ConnectClientToWorld and DoLoadWorld callback boundaries separately for remote and local. Keep a client world-open state independent of player creation.

**18. [M01](#m01-game-message-envelope-and-routing) · Game message envelope and routing** — missing

`src/game/server_messages.cpp::ServerAdapter::EndMessage` · `src/game/server_clients.cpp::ServerAdapter::SendToClient` · `src/game/session.cpp::GameSession::pump_player_messages` · `src/client/network_client.cpp::NetworkClient::receive` · `src/engine/objects.cpp::Objects::message`

Local object dispatch exists. Client delivery uses a typed PlayerEvent queue and network-specific codecs without a generic trailing game-ID envelope. Port LTClientDE::SendToServer, LTServerDE::SendToClient and both OnMessagePacket handlers. Keep the synchronous local u32 route.

**19. [W05](#w05-bind-player-and-seed-first-visibility) · Bind player and seed first visibility** — divergent

`src/server/session.cpp::ServerSession::join` · `src/server/network.cpp::ServerNetwork::receive` · `src/client/network_client.cpp::NetworkClient::complete_baseline`

Ready validates profile and capacity, join returns Joined plus a baseline. Only matching world and sequence in BaselineReady start audio/effects and mark Joined, delaying ordinary publication. Port the second half of sm_UpdatePuttingInWorld. Separate assigned client ID, player object ID and actual replica availability. Seed masks before the first eligible send.

**20. [W01](#w01-local-transport-and-initial-connection) · Local transport and initial connection** — divergent

`src/game/session.cpp::GameSession::enter_player` · `src/game/server_clients.cpp::ServerAdapter::connect_client` · `src/server/network.cpp::ServerNetwork::receive`

Local play allocates a token and calls shells directly. Remote admission checks its own protocol, edition, content fingerprint and mode before WorldOffer. Port local FIFO semantics and sm_OnNewConnection initialization. Keep content checks outside the compatibility callback sequence.

**21. [O03](#o03-dirty-producers-and-motion-tolerances) · Dirty producers and motion tolerances** — divergent

`src/game/server_adapter.cpp::ServerAdapter::SetObjectColor` · `src/game/server_clients.cpp::ServerAdapter::SetObjectRotation` · `src/game/server_physics.cpp::ServerAdapter::initialize_physics_services` · `src/net/world_patch.cpp::same_metadata`

Color is stored as floats. SetObjectRotation normalizes and stores the quaternion. Teleport increments pose revision. Snapshot comparison cannot reproduce all dirty causes, especially snap versus ordinary rotation. Port the change-marking parts of UpdateObject, MoveObject and si_DoObjectRotation into setters. Preserve edge flags even when the final value matches the previous snapshot.

**22. [F01](#f01-client-wall-clock-and-pacing) · Client wall clock and pacing** — divergent

`src/app/frontend.cpp::run_game` · `src/app/display_options.cpp::DisplayOptions::pace` · `src/app/session_playback.h::app_frame_delta`

SDL nanosecond timing feeds a capped gameplay delta. The limiter returns at fps ≤ 0 and otherwise sleeps the nanosecond deficit, with 240 among its choices. Port DemoMgr::UpdateFrameTime and cm_HandleMaxFPS over an injectable millisecond clock. Keep the unclamped client delta separate.

**23. [O10](#o10-end-of-update-ordering-and-disappearance) · End-of-update ordering and disappearance** — divergent

`src/server/network.cpp::ServerNetwork::pump` · `src/net/world_patch.cpp::make_world_patch` · `src/client/network_world.cpp::NetworkWorldReceiver::receive`

Audio and effects can be pumped before a scheduled snapshot. Removed generation IDs travel in a membership patch, independent of timestamped State. Mere loss of PVS visibility does not remove a live record from capture. Port WriteObjectRemoves and the tail of sm_UpdateClientInWorld. Test disappearance and re-entry without server destruction.

**24. [O02](#o02-new-object-mask) · New-object mask** — divergent

`src/game/client_replication.cpp::capture_client_objects` · `src/net/world_patch.cpp::make_world_patch`

New members are complete object records. Default and absent fields are not distinguished by the original mask. Port sm_GetNewObjectChangeFlags for initial entry and re-entry. Recreate defaults on the receiver before applying the transmitted subset.

**25. [O09](#o09-repeated-motion-stream-and-timestamp) · Repeated motion stream and timestamp** — missing

`src/net/world_state.cpp::encode_state_packets` · `src/client/network_state.cpp::NetworkWorldReceiver::receive`

The State channel batches full motion with world, membership, sequence and time. No objects yields no state batch. There is no independent compact periodic field selection or mandatory timestamp trailer. Port WriteUnguaranteedInfo and OnUnguaranteedUpdatePacket. Consume unknown IDs without losing alignment and include the timestamp on idle updates.

**26. [N02](#n02-congestion-gates) · Congestion gates** — divergent

`src/server/network.cpp::ServerNetwork::pump` · `src/net/transport.cpp::Transport::send`

State batches can be dropped on a 2 MiB queued-byte budget. Control or baseline failures may disconnect the peer. This is different from the three queue-count thresholds and ACK gate. Port the admission checks around publication and heartbeat. Track reliable backlog and ACK age separately from the memory budget.

**27. [M08](#m08-persistent-and-instant-special-effects) · Persistent and instant special effects** — divergent

`src/server/effects.cpp::ServerSession::capture_effect` · `src/game/client_replication.cpp::capture_client_objects` · `src/client/network_effects.cpp::NetworkEffects::receive`

The fork has typed effect batches and explicit persistent emitter data in snapshots. It lacks a generic stored creation message versus null-owner PVS callback split. Port sm_SetObjectSpecialEffectMessage and sm_SendToVisibleClients. Queue instant effects at their receive position and bind persistent effects in O05.

**28. [W04](#w04-preload-barrier) · Preload barrier** — missing

`src/server/network.cpp::ServerNetwork::receive` · `src/game/client_replication.cpp::capture_client_objects` · `src/client/network_client.cpp::NetworkClient::complete_baseline`

Sky data is part of the frame. BaselineReady confirms a received snapshot after player creation. It does not give portal, resource, lighting and cache callbacks their original pre-entry ordering. Port sm_UpdatePuttingInWorld’s first stage and OnPreloadListPacket with typed resource lists and the explicit local fast path.

**29. [O05](#o05-creation-replacement-and-file-changes) · Creation, replacement and file changes** — divergent

`src/game/server_clients.cpp::ServerAdapter::SetModelFilenames` · `src/net/world_patch.cpp::same_metadata` · `src/client/network_world.cpp::NetworkWorldReceiver::receive` · `src/client/network_effects.cpp::NetworkEffects::receive`

Generation-tagged records carry filenames and skin as metadata. Patches and separately batched effects lack the replace-by-short-ID and post-unpack SFX callback boundary. The adapter’s SetModelFilenames accepts models only and resets animation and hidden nodes on a model swap. Port ReadNewObjectInfo and the creation branch in OnUpdatePacket. Trigger attached SFX only after the new replica has its pose and apply filename changes to known recipients.

**30. [O04](#o04-stream-selection-and-record-header) · Stream selection and record header** — missing

`src/net/world_patch.cpp::same_metadata` · `src/net/world_state.cpp::encode_state_packets` · `src/game/client_replication.cpp::capture_client_objects`

All snapshot objects contribute motion. The protocol has no per-recipient own-rotation suppression, object NetFlags or compact low/high change header. Port sm_AddObjectChangeInfo and FillPacketFromInfo including the order of suppression and NEW override. Test NEW with all three net bits.

**31. [O06](#o06-model-and-sprite-state) · Model and sprite state** — divergent

`src/game/server_models.cpp::ServerAdapter::initialize_model_services` · `src/net/world_state.cpp::encode_world_state` · `src/client/network_state.cpp::NetworkWorldReceiver::sample`

The fork sends u32 animation index, double time, looping, done, first and revision plus sprite tracker state, and interpolates compatible times. This changes restarts, transitions and visible key timing. Port SwitchModelAnim with both call policies and quantize phase before client playback. Keep clipper changes separate from sprite animation.

**32. [N03](#n03-network-time-and-acks) · Network time and ACKs** — divergent

`src/net/transport.cpp::Transport::connect` · `src/net/transport.cpp::Transport::poll` · `src/server/network.cpp::ServerNetwork::pump`

ENet handles packet acknowledgements and uses timeout parameters 32, 5000, 15000. Application heartbeat is scheduled every second with a joined deadline of 15 s. For legacy delivery port CNetMgr::Update, BuildAckPacket and CheckUnguaranteedInternal. Keep an independent network clock even if retaining ENet.

**33. [O08](#o08-transform-and-attachment-tail) · Transform and attachment tail** — divergent

`src/net/world_state.cpp::encode_world_state` · `src/game/client_replication.cpp::capture_client_objects` · `src/game/server_attachments.cpp::ServerAdapter::CreateAttachment` · `src/net/world_patch.cpp::same_metadata`

Motion uses floats. Child metadata holds parent and resolved attachment state, and hidden nodes participate in metadata comparison. Parent-owned complete list replacement is absent. Port the transform and attachment tail of FillPacketFromInfo and UnpackObjectChange. Test an empty list and removal of the final hidden node.

**34. [W02](#w02-hello-resources-and-readiness) · Hello, resources and readiness** — divergent

`src/client/network_client.cpp::NetworkClient::prepare` · `src/client/network_client.cpp::NetworkClient::receive` · `src/server/network.cpp::ServerNetwork::receive` · `src/server/network.cpp::ServerNetwork::pump`

Mounted resources are fingerprinted and the peer responds to WorldOffer with Ready and a typed profile. There is no matching opaque hello payload or per-file readiness gate. The initial peer deadline is 5 s, then 30 s each for Loading and Baseline. Port StartShell’s hello and sm_CanClientEnterWorld. Adapt the resource backend to expose needed and total counts before entering the shell.

### Low impact

**35. [P04](#p04-apply-pose-and-refresh-spatial-state) · Apply pose and refresh spatial state** — divergent

`src/client/network_state.cpp::NetworkWorldReceiver::sample` · `src/client/network_client.cpp::NetworkClient::update` · `src/net/world_state.cpp::apply_motion`

The fork constructs a sampled ClientWorld from motion records and separately passes receiver collision state to the camera. It lacks the per-change game callback followed by a forced BSP relocation. Port cm_MoveObject and cm_RotateObject effects to the client spatial index in callback order. Include stationary corrections in tests.

**36. [M04](#m04-object-references) · Object references** — missing

`src/game/server_messages.cpp::ServerAdapter::WriteToMessageObject` · `src/game/server_messages.cpp::ServerAdapter::ReadFromMessageObject` · `src/game/server_messages.cpp::ServerAdapter::WriteToLoadSaveMessageObject`

Plain object messages are refused outside save/load. In that context the plain field is a four-byte null marker, with a different load/save index API. Port SLMessageHelper and CLMessageHelper object mappings. Maintain a u16 live ID table separate from save IDs and generation handles.

**37. [F09](#f09-world-start-and-restored-time) · World start and restored time** — divergent

`src/game/session.cpp::GameSession::load_request` · `src/game/session.cpp::GameSession::run_world` · `src/game/server_saves.cpp::ServerAdapter::apply_save_clock` · `src/game/server_saves.cpp::ServerAdapter::restore_image_state`

The fork runs its own load/entry phases and restores Objects time, frame time, world origin, gravity and RNG. It lacks the target-clock rebase and immediate engine finish sequence. Port DoStartWorld and DoRunWorld timing boundaries and translate sm_RestoreObjects clock fields into a compatibility clock.

**38. [M03](#m03-plain-strings-hstring-and-nested-messages) · Plain strings, HSTRING and nested messages** — divergent

`src/game/server_messages.cpp::ServerAdapter::WriteToMessageString` · `src/game/server_messages.cpp::ServerAdapter::WriteToMessageHString` · `src/game/server_messages.cpp::ServerAdapter::nest` · `src/game/server_messages.cpp::ServerAdapter::read_text`

String and HSTRING use four-byte lengths excluding terminators and FFFFFFFF for null HSTRING. Nested messages use a four-byte length and 16 KiB limit. Plain string reads expect a length. Port CPacket::WriteString and the LMessageImpl string and nested readers/writers as a separate legacy codec. Preserve existing save-format versioning.

**39. [N05](#n05-grouping-capacity-and-compression) · Grouping, capacity and compression** — missing

`src/server/network.cpp::ServerNetwork::pump` · `src/net/world_state.cpp::encode_state_packets` · `src/client/network_client.cpp::NetworkClient::receive`

Per-type ENet packets, snapshot chunks and effect batches omit the shared prefix, priority buffers and compression-table handlers. Batched messages can run in a different order from object changes. Port sm_AddOrQueueClientMessage, sm_ProcessNagledPackets and OnPacketGroupPacket, with length-bounded decoding. Implement table compression only for a compatible byte stream.

**40. [M05](#m05-compressed-position-and-vector) · Compressed position and vector** — missing

`src/net/world_state.cpp::encode_world_state` · `src/net/movement.cpp::encode_movement` · `src/game/server_messages.cpp::ServerAdapter::WriteToMessageVector`

World and movement codecs use float vectors. The adapted message API supplies an ordinary vector writer without the corresponding CompPosition or CompVector fields. Port the ic_Encode/ReallyWrite/ReadCompressWorldPosition and ic_Write/ReadCompressVector pairs. Test normalized 0, 0.5 and 1 and equal-magnitude ties. Specify a safe zero-vector conversion separately.

**41. [O07](#o07-flags-color-lights-and-scale) · Flags, color, lights and scale** — divergent

`src/game/server_adapter.cpp::ServerAdapter::SetObjectColor` · `src/net/world_state.cpp::encode_world_state` · `src/net/world_patch.cpp::same_metadata` · `src/client/network_state.cpp::NetworkWorldReceiver::sample`

Whole flags are metadata. Color, alpha and three-axis scale travel as floats and are also smoothed. The low-word merge, four-bit staircase and sprite z rule are absent. Port the middle field block of FillPacketFromInfo and UnpackObjectChange, including client light relocation.

**42. [M06](#m06-compressed-rotation-and-yaw) · Compressed rotation and yaw** — missing

`src/net/world_state.cpp::encode_world_state` · `src/game/server_messages.cpp::ServerAdapter::WriteToMessageRotation`

Replica and ordinary message rotations use four floats. There is no signed-byte three/six-byte branch or yaw-only field in these paths. Port ic_EncodeCompressRotation, ic_UncompressRotation and the YRotation helpers for O08/O09 and explicit compressed messages. Keep M02 unchanged.

**43. [O11](#o11-sound-subrecords-and-range) · Sound subrecords and range** — divergent

`src/server/audio.cpp::ServerSession::queue_audio` · `src/server/audio.cpp::ServerSession::take_audio_events` · `src/server/network.cpp::ServerNetwork::pump`

Typed audio events use reliable Control outside the object stream. There is no shared-ID track mask and per-recipient file cache in this publication path. Port the event and track admission rules and FillInPlaysoundMessage and FillSoundTrackPacketFromInfo. Preserve their different boundary tests and I03 release handling.

**44. [M07](#m07-cursor-and-overflow-behaviour) · Cursor and overflow behaviour** — divergent

`src/game/server_messages.cpp::ServerAdapter::readable` · `src/game/server_messages.cpp::ServerAdapter::ResetRead` · `src/game/server_messages.cpp::ServerAdapter::ReadFromMessageStringBuffer` · `src/game/server_messages.cpp::ServerAdapter::MessageFullyRead`

The payload starts at offset zero. Rewind happens on the next read outside loading, leaving exact-end observable to MessageFullyRead. The adapter latches failures and limits messages to 64 KiB. A too-small string destination is rejected. Port CheckAutoReset at field completion for legacy readers and preserve the pointer-string exception. Retain safe bounds checks without emulating undefined overread values.

**45. [W06](#w06-exit-disconnect-and-cleanup) · Exit, disconnect and cleanup** — divergent

`src/server/network.cpp::ServerNetwork::remove` · `src/server/session.cpp::ServerSession::leave` · `src/game/session.cpp::GameSession::leave_player` · `src/game/server_clients.cpp::ServerAdapter::disconnect_client`

The network path calls leave, finishes removals and drops the token. Local leave directly invokes client exit before server exit. The attached-client and queued unload lifecycle is absent. Port sm_RemoveClient and sm_GetClientOutOfWorld and retain player lookup until OnClientExitWorld completes.

**46. [F10](#f10-demo-step-exception) · Demo step exception** — missing

`src/game/session.cpp::GameSession::step_impl` · `src/app/frontend.cpp::run_game`

The gameplay step has no equivalent engine playback-count branch. Frontend demo/smoke timing does not supply these records. If implementing original demo playback, port sm_UpdateDemoPlayback and the enclosing Update loop together.

### Equivalent scope

**[M02](#m02-primitive-payloads) · Primitive payloads** — equivalent

`src/game/server_messages.cpp::put` · `src/game/server_messages.cpp::put_float` · `src/game/server_messages.cpp::ServerAdapter::WriteToMessageVector` · `src/game/server_messages.cpp::ServerAdapter::WriteToMessageRotation`

OpenBlood2 emits matching low-byte-first scalars, bit-cast float bits, xyz and xyz-spin in this scope. Retain these primitive writers. Add a golden payload test before changing framing or cursor handling.

## Suggested regression cases

These cases give expected observations derived from the rules. None was run. Use controlled timestamps, a fake packet queue and callback logs. Check each local and remote path separately.

| Rules | Stimulus | Expected observation |
|---|---|---|
| F04–F08 | Start at game time zero. Active wall deltas 0, 4, 16, 250 ms, pause for one call, then active 16 ms. | Five shell ticks with dt 10, 10, 16, 200, 16 ms. Game time approximately 0.252 s. Paused call drains packets, runs client states twice and finishes. |
| F07–F08 | A due model moves before a later object queries it. Removal of one object queues another. | Tracker before MID_UPDATE, then physics before the later query. Both removals drain before visibility. |
| I02–I03 | Change held [1,2] to [1,3], keep rate and count, no sound, no congestion. | First two memory bytes of int 1 are unchanged. Heartbeat eventually sends. Server calls Off(2) then On(3). A rate change would force the send earlier. |
| N01 | Start a 10 Hz remote timer, poll at 100 and 101 ms with no prior adjustment. | Strict greater-than, one send just beyond the period and about 1 ms carried. Local and force bypass the comparison. |
| N04, O09–O10 | Delay the guaranteed creation frame while delivering the following motion frame. | Remote motion waits for the missing frame. A selected object with no ordinary delta still appears in the sent list. Idle delivery still carries FFFF plus GameTime. |
| W03–W05 | Hold stage 0, then hold stage 1. Repeat as local. | Remote server entry waits across both barriers. Client OnEnterWorld happens before the first reply. Local server can complete both in one call. |
| O02–O09 | NEW model with nonidentity rotation, all three object net bits, own rotation allowed. | ID 8 retains NEW, forced POSITION and SNAP, omits ordinary MODELINFO. ID 10 repeats compressed motion and animation. Test own rotation disabled separately. |
| O10–O11 | Leave PVS and return. Place a spatial event and track exactly at twice outer radius from both view and player. | Removal followed by re-creation. Event passes range equality, track fails. |
| P01–P03 | Rate 10, period 0.1 s, prediction enabled, position 0 → 11, first active delta 0.05 s. | About 5 after 50 ms and 11 after another 60 ms. A teleport snaps immediately. With prediction off the original receipt applies 11 immediately. |
| M01–M04 | Word 0x1234, plain A, game ID 0x2A sent server → client. | Logical data after packet byte and before transport trailer is `34 12 41 00 2A`. Pop leaves the four field bytes. Plain empty string is `00`, empty HSTRING `00 00`, null HSTRING `FF FF`. |
| M05–M07 | World axis normalized to 0, 0.5 and 1, plus exact-end typed and pointer-string reads. | Words 0000, 8000, 0000. Ordinary typed reads can rewind on completion. The pointer-string path does not call CheckAutoReset. |
