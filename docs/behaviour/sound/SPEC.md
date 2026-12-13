# Blood II sound behaviour

The first porting targets are **server sound duration**, **which voices win**, and **where they sound**. A one-second clip can schedule a game callback at 1.5 seconds, lose its physical channel while its logical timer runs, then return partway through playback. Treat the server track, client instance and mixer sample as three separate lifetimes.

[Game requests](#game-requests-and-server-time) · [Listener and mix](#client-listener-and-audible-mix) · [Voices and WAV](#client-voices-loops-and-streamed-wav) · [Music](#interactive-music) · [DirectSound](#separate-softsnddll-contract) · [OpenBlood2 divergences](#openblood2-divergences)

## Evidence and scope

This is a static comparison against the local OpenBlood2 tree. Every original function cited below has an `EXACT_MATCH` row in the named image's `recon/state/*.tsv`. **No rule depends on a non-strict reconstruction.** Each evidence line gives the TU followed by its functions and hexadecimal RVAs. The TSV expands each to a complete path and symbol. Names use source spelling, including PlaySound and GetObject where the map adds an A suffix. Shared inline bodies use a strict emitting TU. Names, classifications, impact estimates and proposed tests are ours.

* **Client.exe** calls Miles AIL in `recon/engine/units/engine_avp2/SoundMgr.cpp` and `SoundInstance.cpp` (B01, C01–C05). **Server.dll** is the server reference, including `recon/engine/DE/win/SoundData.cpp` (A03). Software in B and C means an AIL software sample.
* **softsnd.dll** has a separate exported listener and slot system (D01–D08). I found no dispatch to it on the traced client path. Its rules have low porting priority unless that backend is selected independently. Do not combine the two allocation or gain curves.
* **ima.dll** handles ActiveMusic sections, instruments and callbacks (M01–M08). Streamed WAV uses the sound manager (C09–C10) or the separate driver (D07). IMA ADPCM is a WAV encoding (C07). A music file sent through FILESTREAM follows the WAV contract.
* Strict evidence stops at external calls. Device transfer curves, actual provider DSP, IAA synthesis, callback latency, thread jitter and the installed provider are unmeasured. Unsupported input guards proposed below are port choices. No execution or listening tests were performed.

For the frame and packet envelope see [servernet](../servernet/SPEC.md), for object scheduling and removal see [lifecycle](../lifecycle/SPEC.md), and for movement see [movement](../movement/SPEC.md). The [rounding audit](../semantic/AUDIT.md) covers separate transform/collision work. In the cited sound bodies preserve native vector grouping `(xTerm + yTerm) + zTerm`, the reciprocal-length multiply and float narrowing before integer conversion. See `recon/libs/appheaders/DVector.h` lines 234–239 and 327–352 and `recon/libs/lt1quat/quat_lt1.h` from line 121. The [survey](../openblood2-survey/SURVEY.md) supplied the initial file leads.

## PlaySoundInfo key

Values follow `recon/libs/appheaders/basedefs_de.h` lines 564–576. A01–A08 and B–C cite the consuming code. Times on the server are seconds, client and DirectSound timers are unsigned milliseconds unless specified. Positions and radii use world units. Here “handled” means GETHANDLE was requested.

| Hex | PLAYSOUND_ suffix | Consequence |
|---|---|---|
| 0000 | LOCAL | Neither spatial bit is set |
| 0001 | AMBIENT | Radial level, no bearing |
| 0002 | 3D | Directional source |
| 0004 | LOOP | Repeating playback and persistent track |
| 0008 | ATTACHED | Follow object and allow recipient override |
| 0010 | GETHANDLE | Retain until explicitly killed |
| 0020 | TIME | Track nonloop lifetime |
| 0040 | CTRL_VOL | Use supplied volume byte |
| 0080 | REVERB | Allow supported reverb path |
| 0100 | CLIENT | Local instance identity and completion policy |
| 0200 | TIMESYNC | Track time and carry start offset |
| 0400 | FILESTREAM | Request disk-backed buffer |
| 0800 | CLIENTLOCAL | Recipient-specific local override |

## Game requests and server time

### A01 Client flags and routing

On client PlaySound clear TIME, ATTACHED and TIMESYNC, set CLIENT, use client file and offset zero. Leave CLIENTLOCAL intact. Missing manager, invalid/disabled sound or unresolved file fails at the public path. Internally PlaySound clears the client result handle, errors if invalid but returns success if merely disabled. FILESTREAM requests a streaming buffer. Select local if CLIENTLOCAL and listener-in-client, or neither space bit. Otherwise AMBIENT wins over 3D. Copy byte priority, use byte volume V only with CTRL_VOL, else 100. No per-request normalization here. Client instances return their own handle even without GETHANDLE. Selection happens once, so changing the listener later does not reclassify the sound.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_PlaySound 0x83c0`
- Client.exe `recon/engine/units/managers/ClientMgr.cpp` — `CClientMgr::PlaySound 0xf1e0`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::PlaySound 0x62bd0`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Init 0x5ed20`, `CLocalSoundInstance::Init 0x5f880`, `CAmbientSoundInstance::Init 0x5fac0`, `C3DSoundInstance::Init 0x600a0`

### A02 Server admission and ownership

On server PlaySound reject null request, absent world, ATTACHED without object or unavailable used file. Independently clamp both spatial/ambient radii to [1,65000] world units. Any of GETHANDLE, LOOP, TIME, TIMESYNC, ATTACHED creates a persistent track, otherwise the server copies a one-shot event. On tracks ATTACHED clears CLIENTLOCAL. Either object mode needs a nonnull object pointer. Only ATTACHED creates an interlink. Only GETHANDLE returns a track handle. Track creation records game time, allocates a mapped ID and marks changes 3. Only nonloops with TIME, TIMESYNC or ATTACHED need sound data and fail if it cannot load. A bare GETHANDLE therefore does not request timing.

**Strict evidence**

- Server.dll `recon/engine/DE/MiniServ/serverde_impl.cpp` — `si_PlaySound 0x2462c`
- Server.dll `recon/engine/DE/MiniServ/ServerMgr.cpp` — `CServerMgr::AddSound 0x27cff`
- Server.dll `recon/engine/DE/MiniServ/SoundTrack.cpp` — `CSoundTrack::Init 0x29038`

### A03 Duration exposed to scripts

For timed tracks compute float D = dataChunkBytes / float(avgBytesPerSec), then add 0.5 seconds. GetSoundDuration returns this padded D. Initialize time left to D + min(0.5, D × 0.5). IsSoundDone is true only with sound data and remaining time ≤ 0. Null track is invalid, an untimed track has invalid duration and never reports done. Client buffers instead truncate (bytes × 1000.0f / avgBytesPerSec + 0.5f) to milliseconds and client duration divides by 1000. Example for one second of PCM, client 1.000 s, server query 1.500 s, initial timeout 2.000 s. A client release can shorten the timeout without changing the query.

**Strict evidence**

- Server.dll `recon/engine/DE/win/SoundData.cpp` — `CSoundData::GetWaveInfo 0x28eda`, `CSoundData::Init 0x28e5f`
- Server.dll `recon/engine/DE/MiniServ/SoundTrack.cpp` — `CSoundTrack::Init 0x29038`
- Server.dll `recon/engine/DE/MiniServ/serverde_impl.cpp` — `si_GetSoundDuration 0x24641`, `si_IsSoundDone 0x2468d`
- Client.exe `recon/engine/units/engine_avp2/SoundBuffer.cpp` — `CSoundBuffer::Init 0x5d930`, `CStreamingSoundBuffer::Init 0x5e170`
- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_GetSoundDuration 0x8590`

### A04 Tick, attachment and removal

Before server shell update and PreUpdateObjects in each simulated frame, update tracks unless already removed with no refs. Subtract frame seconds down to zero, then skip marked tracks. Mark unhandled nonloops for removal only at zero with no refs. Attached spatial/ambient tracks start at object position and flag position changes on any unequal component. A missing object zeros and marks an unhandled track, but leaves a handled one for the game. Kill marks only GETHANDLE tracks and zeros time. Sweep after sm_FinishUpdateFrame only if marked and refcount zero. This governs moving sources and retained silent loops.

**Strict evidence**

- Server.dll `recon/engine/DE/MiniServ/ServerMgr.cpp` — `CServerMgr::Update 0x26c3b`, `CServerMgr::UpdateSounds 0x26b66`, `CServerMgr::RemoveSounds 0x26ba0`
- Server.dll `recon/engine/DE/MiniServ/SoundTrack.cpp` — `CSoundTrack::Update 0x2922d`, `CSoundTrack::Init 0x29038`
- Server.dll `recon/engine/DE/MiniServ/serverde_impl.cpp` — `si_KillSound 0x246eb`

### A05 Recipient range and local override

For a spatial/ambient event skip if object distance² > 4 × outer², including local overrides. For a track skip marked or expired timed tracks and skip spatial/ambient if BOTH object and view distance² ≥ 4 × outer². Boundary equality thus differs. Qualifying tracks enter the sent list, changes are emitted only if not client-done. For events keep CLIENTLOCAL only for the matching object.

For tracks compare attached or client-local object to recipient, set CLIENTLOCAL and suppress position on match, clear the bit otherwise. Override positions use frame client position or initially zero. If still spatial/ambient, refresh from the frame client when available each preupdate. Local mode then follows A01. Other clients can hear the same source spatially.

**Strict evidence**

- Server.dll `recon/engine/DE/MiniServ/S_Net.cpp` — `FillInPlaysoundMessage 0x1e62e`, `FillSoundTrackPacketFromInfo 0x1e362`, `CSoundTrack::GetObject 0x1e573`
- Server.dll `recon/engine/DE/MiniServ/s_client.cpp` — `sm_SendSoundTracks 0x1d170`
- Client.exe `recon/engine/units/engine_avp2/shellnet.cpp` — `ReadPlaySound 0x5a900`, `ReadNewSoundInfo 0x5ae20`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::PlaySound 0x62bd0`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CAmbientSoundInstance::Preupdate 0x5fb10`, `C3DSoundInstance::Preupdate 0x600f0`

### A06 Wire precision and start phase

Events begin with bytes 0,0 and file ID word. Tracks begin with bytes 0,1, change byte and object ID word, followed by file ID word only when new. On event or new track use a per-recipient/file change byte for flags (bit 0, word), priority (bit 1, byte) and radius pair (bit 2, word then byte), in that order. Cache miss sets all three bits. Only ambient/3D consumes radius.

Outer O = truncate(min(outer,65535)). Encode inner × 255 / O truncated and capped at 255 for events, but narrow to byte BEFORE the cap on tracks. Decode as byte × float(O) × (1.0f/255.0f). CTRL_VOL adds a byte, otherwise 100. Positions use compressed world coordinates when present. Events become CLIENT.

For new TIMESYNC tracks send round-half-up milliseconds of game time minus start, as one byte below 255 or FF then DWORD. Read × 0.001f seconds, convert back by truncating seconds × 1000.0f + 0.5f. Others start at zero even on late entry. Position-only updates call SetPosition(false).

**Strict evidence**

- Server.dll `recon/engine/DE/MiniServ/S_Net.cpp` — `GetSoundFileIDInfoFlags 0x1e5a2`, `FillInPlaysoundMessage 0x1e62e`, `FillSoundTrackPacketFromInfo 0x1e362`
- Client.exe `recon/engine/units/engine_avp2/shellnet.cpp` — `ReadPlaySound 0x5a900`, `ReadNewSoundInfo 0x5ae20`, `ReadSoundSubPacket 0x5ace0`
- Client.exe `recon/engine/units/managers/ClientMgr.cpp` — `CClientMgr::PlaySound 0xf1e0`

### A07 Completion feedback

Add a client reference on new timed nonloop delivery (mask 0x228, no LOOP). Sound update resets its outgoing buffer, then writes a word ID on nonclient timed nonloop expiry. Pending words force the next unguaranteed update, appended or sent separately as 0x26 if append fails.

After reading command changes the server passes any remaining bytes to OnSoundUpdatePacket. Ignore unknown/wrong-type or already-done IDs. Release marks this recipient done, decrements positive refs and zeros time left at zero refs. Leaving the sent list also releases if not done and restores NEW + POSITION. Object removes discard mapped client instances. This can finish a line before the padded server timeout.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Update 0x621a0`
- Client.exe `recon/engine/units/managers/C_Util.cpp` — `CClientMgr::SendUpdateUnGuaranteed 0x1600`
- Server.dll `recon/engine/DE/MiniServ/S_Net.cpp` — `CSoundTrack::AddRef 0x1e591`, `OnClientUpdatePacket 0x1ea01`, `OnSoundUpdatePacket 0x1e98d`
- Server.dll `recon/engine/DE/MiniServ/s_client.cpp` — `CSoundTrack::Release 0x1c2a7`, `WriteObjectRemoves 0x1cbfe`
- Client.exe `recon/engine/units/engine_avp2/shellnet.cpp` — `ReadObjectRemoves 0x5b260`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Term 0x5ef00`

### A08 Client handles and queries

Client lookup requires nonzero handle and CLIENT bit. Server-origin instances use word ID and object-map type 2, cleared on termination except sentinel FFFF.

Position access rejects null handle/manager, errors on missing instance, accepts null vector as no-op. Set copies without teleport. Duration returns OK without writing if manager absent/invalid, otherwise requires valid handle, output and buffer. Missing client sound counts as done. Kill removes immediately, swapping last element into the hole, fixing index, terminating and returning to the type bank. Callers can poll a retained silent handle.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::FindSoundInstance 0x62140`, `CSoundMgr::RemoveInstance 0x62010`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Init 0x5ed20`, `CSoundInstance::SetPosition 0x5ecf0`, `CSoundInstance::GetPosition 0x5ecd0`, `C3DSoundInstance::SetPosition 0x60030`, `CSoundInstance::Term 0x5ef00`
- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_SetSoundPosition 0x8410`, `ci_GetSoundPosition 0x84c0`, `ci_GetSoundDuration 0x8590`, `ci_IsDone 0x8690`, `ci_KillSound 0x86c0`

## Client listener and audible mix

### B01 Which clock drives a sound

Check music/sound enable changes before shell update. After the current shell succeeds, or after fallback PreUpdate → Update → UpdateObjects → PostUpdate, call UpdateAllSounds if valid and enabled. Use unsigned AIL_ms_count minus previous sound timestamp, not simulation seconds. Init stores now and zero commit deadline.

If now > deadline set commit and deadline = now + 100 ms. Update listener, zero heard count, then if no instances return without advancing previous timestamp or clearing commit. Otherwise preupdate → sort → allocate → output then timer per instance → service streams → store now and clear commit. Output parameters refresh on first rendering or commit, while range and rank refresh every pass. A 100 ms equality does not trigger a new commit.

**Strict evidence**

- Client.exe `recon/engine/units/managers/ClientMgr.cpp` — `CClientMgr::Update 0xee20`, `CClientMgr::UpdateAllSounds 0xf2a0`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Update 0x621a0`, `CSoundMgr::Init 0x60b30`

### B02 Listener selection and axes

Default listener-in-client uses the frame client object's position and quaternion columns right, up, forward every update. Fall back to origin with +X, +Y, +Z respectively. ci_SetListener flags teleport only when supplied position differs from last listener by squared distance > 1048576 (1024²). Manager stores mode even before validity check. In-client mode ignores explicit pose. External mode updates only supplied components, snapping last position on teleport.

Crucially ci_SetListener extracts R,U,F then passes F,U to parameters named forward,right. Thus stored right = U and VEC_CROSS(up,F,U) computes U × F in conventional notation. Identity external rotation pans on Y. No rotation leaves axes unchanged. This distinction can rotate directional cues in camera views.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::CSoundMgr 0x60760`, `CSoundMgr::SetListener 0x63150`, `CSoundMgr::Update 0x621a0`
- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_SetListener 0x86f0`

### B03 Local sound

Local init sets EARSHOT permanently, copies current listener position and uses radii 5 and 10. Software sample starts at center pan 64. Local output applies no distance or facing gain and starts if idle. This rule compares only the absence of spatial processing. Provider positioning, rank and absolute levels are separate.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CLocalSoundInstance::Init 0x5f880`, `CLocalSoundInstance::Preupdate 0x1ec70`, `CSoundInstance::SetSample 0x5f180`, `CLocalSoundInstance::UpdateOutput 0x5f8d0`

### B04 Ambient and 3D falloff

Set I = inner, R = outer + 0.01f after any wire decoding. For software, q = squared listener-source distance in world units. Test q ≤ I² first for F = 1, then q ≥ R² for F = 0, otherwise F = 1 − (sqrt(q) − I)/(R − I). No inverse-square term, reordering or wall test. First branch wins on overlapping radii. Ambient volume = min(byte(V × F),100) with no directional pan or rear loss. It can occupy a sample beyond nominal silence. Ambient is a space mode independent of LOOP and FILESTREAM.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CAmbientSoundInstance::Init 0x5fac0`, `C3DSoundInstance::Init 0x600a0`, `CAmbientSoundInstance::UpdateOutput 0x5fc20`, `C3DSoundInstance::UpdateOutput 0x60200`

### B05 Directional loudness and stereo

For software 3D normalize N = (listener − source)/length. With u = dot(forward,N), rear multiplier H = 1 if u < 0 else 1 − 0.25 × u. Set AIL volume min(trunc(V × H × F),100). Pan = trunc((clamp(−dot(right,N),−0.75,0.75) + 1) × 64). Send only changed values. At V=100 inside I, front gives (100,64), rear (75,64), hard left/right (100,16/112). VEC_NORM has no zero-distance guard. A finite center fallback there would be a port decision. These are control values, not verified per-ear amplitudes.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `C3DSoundInstance::UpdateOutput 0x60200`, `CSoundInstance::SetSample 0x5f180`

### B06 3D provider motion

Provider listener starts at zero position and velocity. On commit write orientation only if forward or up squared difference > 0.001. Each update listener velocity = displacement × (distanceFactor / frameMs), zero for zero delta. Default factor 1, replace only with positive init value.

New provider sample caches format by buffer identity, sets rounded outer,inner twice, trunc(V × 127 / 100), zero position and velocity.

On start/commit 3D computes source velocity from last output position divided by this frameMs (zero if zero), updates history, submits source − listener and (sourceVelocity − listenerVelocity) × factor. Each write requires squared delta > 0.5, comparing velocity BEFORE final factor. Teleport seeds source history and zeros velocity. Local uses provider forward × 5 and ambient uses manager forward × distance, also with > 0.5 position test. Provider attenuation and Doppler beyond this boundary are external.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::CSoundMgr 0x60760`, `CSoundMgr::Init 0x60b30`, `CSoundMgr::Update 0x621a0`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Set3DSample 0x5f280`, `C3DSoundInstance::SetPosition 0x60030`, `C3DSoundInstance::Init 0x600a0`, `C3DSoundInstance::UpdateOutput 0x60200`, `CAmbientSoundInstance::UpdateOutput 0x5fc20`, `CLocalSoundInstance::UpdateOutput 0x5f8d0`

### B07 Reverb routing and controls

Probe EAX environment selection. A value other than −1 enables provider reverb and reports capability. Software reverb starts false and the inspected Init does not turn it on. Property calls reject null and manager rejects invalid/no capability. Defaults on supported init are generic, volume 0, reflection 0 s, decay 0.1 s, damping 0.99. For selected fields normalize invalid environment to generic, clamp volume [0,1], reflection [0,5], decay [0.001,20], damping [0,2].

Changes except reflection trigger provider environment, volume and decay writes. Unflagged provider sample under EAX gets mix zero. Software assignment zeros reverb unless supported and requested, then output uses volume, reflection and decay on start/commit. The getter copies damping under the DECAYTIME mask too, so DAMPING alone does not read it. This controls room coloration.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::CSoundMgr 0x60760`, `CSoundMgr::Init 0x60b30`, `CSoundMgr::SetReverbProperties 0x63400`, `CSoundMgr::GetReverbProperties 0x63610`
- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_SetReverbProperties 0x8320`, `ci_GetReverbProperties 0x8370`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::SetSample 0x5f180`, `CSoundInstance::Set3DSample 0x5f280`, `CAmbientSoundInstance::UpdateOutput 0x5fc20`, `C3DSoundInstance::UpdateOutput 0x60200`, `CLocalSoundInstance::UpdateOutput 0x5f8d0`

### B08 Master volume and per-voice scale

Init caps volume at 100. API set casts unsigned short to byte first, then manager caps at 100 and writes byte(n × 1.27f) to digital master. Read byte(master × (100.0f/127.0f)). Invalid public getter returns 100, manager without a valid digital driver returns 0. Initial sample and provider gain use integer V × 127 / 100. Software spatial and ambient output instead write 0–100 directly, while local keeps the initial value. At V=100 local starts at 127 versus 100 for full front spatial. Preserve native float conversion order near integer boundaries.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_GetSoundVolume 0x82c0`, `ci_SetSoundVolume 0x82f0`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::SetVolume 0x62a00`, `CSoundMgr::GetVolume 0x62b60`, `CSoundMgr::Init 0x60b30`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::SetSample 0x5f180`, `CSoundInstance::Set3DSample 0x5f280`, `CAmbientSoundInstance::UpdateOutput 0x5fc20`, `C3DSoundInstance::UpdateOutput 0x60200`

### B09 Pause, enable and focus

A SoundEnable edge updates enabled then pauses/resumes existing instances. Explicit PauseSounds also walks current instances. Silence playing samples, save remaining timer only on first pause and increment nesting. Resume rejects unmatched calls per instance, restoring timer only at depth zero. Paused instances cannot acquire or advance. This is separate from music.

On WM_ACTIVATEAPP outside null render/dialog, loss while valid and not closing releases digital handle without provider, otherwise provider mode pauses. Regain after loss reacquires or resumes. Failed reacquire sets retry for valid enabled Update. Disabled play through client manager fails.

**Strict evidence**

- Client.exe `recon/engine/units/managers/ClientMgr.cpp` — `CClientMgr::Update 0xee20`, `CClientMgr::PlaySound 0xf1e0`
- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_PauseSounds 0x8570`, `ci_ResumeSounds 0x8580`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Pause 0x63360`, `CSoundMgr::Resume 0x633b0`, `CSoundMgr::ReleaseDigitalHandle 0x63260`, `CSoundMgr::ReacquireDigitalHandle 0x632e0`, `CSoundMgr::Update 0x621a0`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Pause 0x5f030`, `CSoundInstance::Resume 0x5f060`, `CSoundInstance::CanPlay 0x5f660`, `CSoundInstance::UpdateTimer 0x5f0a0`
- Client.exe `recon/engine/units/engine_jupiter/client.cpp` — `MainWndProc 0x3700`

## Client voices, loops and streamed WAV

### C01 Logical and physical limits

Init opens stereo PCM at requested rate and depth. Cap requested software mixer channels at 128. Enumerate/cache providers, optionally verify opens and EAX. A nonempty requested name must match exactly and open, and provider listener creation must succeed.

Fresh 3D budget = min(reported maximum capped at 255,128,requested), zero without provider. Software budget = min(requested,AIL mixer channels,128 − 3D budget). Allocate handles until first failure per pool, without redistributing shortfall. Independently allow at most 128 logical instances, failing and terminating an excess initialized request. Hardware availability thus changes audible polyphony.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_InitSound 0x8270`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Init 0x60b30`, `CSoundMgr::Get3DProviderLists 0x61610`, `CSoundMgr::Set3DProvider 0x61910`, `CSoundMgr::Create3DSamples 0x619e0`, `CSoundMgr::CreateSWSamples 0x61be0`, `CSoundMgr::PlaySound 0x62bd0`

### C02 Rank and steal

For each live spatial or ambient instance compute distance d. Set priority to byte priority + (V × 0.01f)/max(d,1) and EARSHOT iff d ≤ 1.5 × R. Silence outsiders, releasing samples without killing timers. Locals retain priority + 1.

Sort nonnull first, local first, higher modified priority first, already playing first on ties, then smaller signed duration − timer first. Missing buffers tie, a negative first elapsed sorts later, otherwise negative second sorts later. Exact ties have no stable guarantee. Reindex and truncate at null.

In order skip done, outside, already assigned or CanPlay failures. Try free provider for nonstreams that are 3D or have both 3D reverb support and REVERB. Failed sample info releases it. Next try software.

If neither succeeds scan backward only below requester, taking the first software sample or, for nonstream 3D requesters only, a provider sample. Silence that victim, reassign and stop scanning. Free lists pop head and return at tail. Kept samples do not automatically upgrade. Count assigned voices before timers. A silent but in-range source can still win.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Init 0x5ed20`, `CAmbientSoundInstance::Preupdate 0x5fb10`, `C3DSoundInstance::Preupdate 0x600f0`, `CSoundInstance::Silence 0x5efd0`, `CSoundInstance::Set3DSample 0x5f280`, `CSoundInstance::CanPlay 0x5f660`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Update 0x621a0`, `CSoundMgr::CompareSoundInstances 0x62a70`, `CSoundMgr::GetFreeSWSample 0x62ec0`, `CSoundMgr::GetFree3DSample 0x62f00`, `CSoundMgr::ReleaseSWSample 0x62f40`, `CSoundMgr::Release3DSample 0x62fa0`

### C03 Same-buffer collision

CanPlay returns true without buffer, otherwise rejects paused or timer > duration. Search other instances of this buffer with either sample assigned, including just-assigned ones. One absolute signed remaining-time difference < 5 ms increments collision count and blocks this allocation. No loudness threshold. The ordinary timer decrement is skipped exactly at count 1, though expiry and first-update checks still take precedence. StartRendering resets the count. Bursts at 4 ms and 5 ms separation therefore differ.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::CanPlay 0x5f660`, `CSoundInstance::UpdateTimer 0x5f0a0`, `CSoundInstance::StartRendering 0x5f3e0`
- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Update 0x621a0`

### C04 Initial offset and rendered phase

Initialize T = duration L in ms, mark FIRSTUPDATE. For positive offset a ≤ L subtract a, including exact equality. If a > L, loop sets T = L − ((a − L) mod L), one-shot marks DONE with original timer still set. Nonstream LOOP sets AIL loop count zero.

Start software at L − T ms. Provider starts at trunc(dataLength × (1 − float(T)/L)) rounded down to block alignment. Resume, clear EOS, set PLAYING and WASPLAYING and stamp AIL time. Reacquisition uses timer phase, not the last hardware cursor. Assume L > 0 for modulo.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Init 0x5ed20`, `CSoundInstance::StartRendering 0x5f3e0`, `CSoundInstance::SetSample 0x5f180`, `CSoundInstance::Set3DSample 0x5f280`

### C05 Virtual time and expiry

After output, UpdateTimer returns alive while paused, then on first update clears FIRSTUPDATE without charging time.

Playing instances use fresh AIL now − own last stamp and update it. Others use manager delta Δ even when inaudible. Missing buffer zeros and fails.

If T > L and T − L < Δ snap to L. Else if T ≤ Δ, nonloop sets zero and loop uses L − ((Δ − T) mod L), including full L at exact wraps. Otherwise subtract Δ except C03.

At zero nonloop expire immediately for resident sounds, but streams wait for EOS flag 0x40 from callback. Stop zeros timer, marks done and silences. Auto-remove only without any of GETHANDLE, TIME, TIMESYNC, ATTACHED, LOOP. Others remain addressable until removed. DONE skips preupdate/allocation, not the final timer walk, so acknowledgments can repeat.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::Update 0x621a0`, `CSoundMgr::RemoveInstance 0x62010`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::UpdateTimer 0x5f0a0`, `CSoundInstance::Stop 0x5efb0`, `CSoundInstance::Silence 0x5efd0`, `EOSSampleCallback 0x5ea40`

### C06 Whole-data looping

For an accepted plain WAV with LOOP, repeat the complete data span and preserve cyclic phase over multiple passes. No loop-region endpoints are supplied to AIL here. This compares repeat extent only, excluding admission, interpolation and timer rounding.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundBuffer.cpp` — `soundbuffer_GetWaveInfo 0x5df20`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::StartRendering 0x5f3e0`, `CSoundStream::FillBuffer 0x5ec20`, `CSoundInstance::UpdateTimer 0x5f0a0`

### C07 WAV parsing and ADPCM

Require RIFF/WAVE. Bound walking by min(file length, RIFF size + 8). Read fmt up to WAVEFORMATEX, seek to fmt end, record data offset/size, stop once both found. Word-align current position. There is no general skip by size for unknown chunks or data before fmt, and no cue/smpl loop handling.

Resident PCM tag 1 at 16 bits with buffer bit 4 or CONVERT16TO8 (0x01) halves bytes, byte rate and alignment, sets 8 bits and takes low byte of ((unsignedWord + 32768) >> 8).

For resident and stream, index ((channels+1) × bits) >> 3 must be 2,4,3,6 mapping to sample types 0,1,2,3. Ordinary mono/stereo 4-bit IMA and MS ADPCM both fail this test. No general format-tag decoder is demonstrated. Server duration parser does not perform that type test.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundBuffer.cpp` — `soundbuffer_GetWaveInfo 0x5df20`, `CSoundBuffer::Init 0x5d930`, `CStreamingSoundBuffer::Init 0x5e170`, `CSoundBuffer::Convert16To8 0x5e0e0`
- Server.dll `recon/engine/DE/win/SoundData.cpp` — `CSoundData::GetWaveInfo 0x28eda`

### C08 Cache and world transitions

Cache by file identifier. Existing sound data is touched and returned regardless of new streaming request. Reject conflicting file type. A fresh resident is touched, fresh stream initially takes flags as given.

Preload start untags buffers, sound entries request resident mode, end removes every instance except CLIENT + GETHANDLE then removes untouched buffers with empty lists.

Init with RELOADSOUNDS (0x02) and live instances detaches instances then buffers, reopens audio, reloads buffers then relinks instances and recreates streams, dropping failures. Otherwise rebuild from empty. Thus first use can decide streaming and retained client sounds can survive preload.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::CreateBuffer 0x61de0`, `CSoundMgr::UntagAllSoundBuffers 0x63070`, `CSoundMgr::RemoveAllUntaggedSoundBuffers 0x630b0`, `CSoundMgr::Init 0x60b30`
- Client.exe `recon/engine/units/engine_avp2/SoundBuffer.cpp` — `CSoundBuffer::Init 0x5d930`, `CStreamingSoundBuffer::Init 0x5e170`, `CSoundBuffer::Reload 0x5dcb0`, `CStreamingSoundBuffer::Reload 0x5e4c0`
- Client.exe `recon/engine/units/engine_avp2/shellnet.cpp` — `OnPreloadListPacket 0x5c360`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::Unload 0x5f750`, `CSoundInstance::Reload 0x5f7c0`

### C09 Stream sizing and initial fill

FILESTREAM keeps an open file and data bounds. The constructor seeds 0.5 seconds, then Init copies the caller's minimum stream time after reload. Each half B = max(AIL minimum for rate/type,10240,trunc(avgBytesPerSec × configured minimum stream seconds × 0.5f)), rounded DOWN to block alignment. Fail on zero. Buffer preloads B bytes without explicit shortening, instance allocates two B halves.

At T=L submit preload if AIL has a ready index and set next offset to dataStart+B, else start at dataStart. For resumed playback compute trunc(((L−T) × byteRate) × 0.001) using DWORD product, align down, add dataStart, cap at data end and fill a ready half. A short file's initial read result is not checked here.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `CSoundMgr::CSoundMgr 0x60760`, `CSoundMgr::Init 0x60b30`
- Client.exe `recon/engine/units/engine_avp2/SoundBuffer.cpp` — `CStreamingSoundBuffer::Init 0x5e170`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundStream::Init 0x5ea70`, `CSoundInstance::StartRendering 0x5f3e0`

### C10 Stream servicing and stop

Highest-priority worker services under lock then sleeps 50 ms. Also service under lock after frame timers. Only valid/enabled, playing streaming instances with a software sample qualify. Query one ready index per call, seek logical position and read at most remaining data, advancing by actual position change. For LOOP rewind and read until full or no progress. Submit actual length including zero. EOS sets the instance bit, completion follows C05.

Term sets stop under lock and polls thread exit with 1 ms sleeps up to 60000 iterations before closing handle. A stall need not starve audio immediately.

**Strict evidence**

- Client.exe `recon/engine/units/engine_avp2/SoundMgr.cpp` — `StreamingThreadProc 0x61290`, `CSoundMgr::Init 0x60b30`, `CSoundMgr::Term 0x61350`, `CSoundMgr::Update 0x621a0`, `CSoundMgr::UpdateStreamingSounds 0x63000`
- Client.exe `recon/engine/units/engine_avp2/SoundInstance.cpp` — `CSoundInstance::UpdateStreamingOutput 0x5f6f0`, `CSoundStream::Read 0x5ebb0`, `CSoundStream::FillBuffer 0x5ec20`, `EOSSampleCallback 0x5ea40`, `CSoundInstance::UpdateTimer 0x5f0a0`

## Interactive music

### M01 Driver and instrument lifecycle

AppInitMusic fails while MusicEnable is off. Select requested DLL or cdaudio.dll for null. After parameter validation the load replaces the previous driver via Term, resolves MusicDLLSetup and calls Init. Missing DLL, missing export and init failure are distinct errors. IMA needs window, resets old manager/jukebox, initializes ActiveMusic engine, requests synth and registers end callbacks. Mark valid, enabled, unpaused with instrument, motif and volume capabilities.

Directory and instrument calls first stop immediately. Empty directory means current directory, append backslash and set loader search directory with 0x10000.

Require synth, unload prior bands and DLS, load DLS then style, require first band, play in sequence with argument 0 up to eight, fail on load/play failure.

Term destroys sections and motifs, unloads bands/DLS and releases sink, synth and engine. This determines what can play across world changes.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_InitMusic 0x7df0`, `ci_SetMusicDirectory 0x7e10`, `ci_InitInstruments 0x7e40`
- Client.exe `recon/engine/units/managers/ClientMgr.cpp` — `CClientMgr::AppInitMusic 0xea90`, `CClientMgr::AppTermMusic 0xec00`
- Client.exe `recon/engine/units/engine_jupiter/musicdriver.cpp` — `music_InitDriver 0x3e7e0`, `music_TermDriver 0x3e8a0`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_Init 0x1200`, `ima_Term 0x1180`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::Init 0x1ef0`, `CImaMgr::SetDataDirectory 0x2000`, `CImaMgr::InitInstruments 0x24b0`, `CImaMgr::Term 0x20d0`

### M02 Song and playlist admission

LoadSong reuses or creates a section, matched case-insensitively by directory + filename. First loaded section becomes current. Single-song destruction is empty. AddSongToPlayList looks up a case-sensitive list, creates it if absent, resolves or loads song then appends at end. Delete removes a found list. PlayList requires an existing list and resolves any supplied transition before issuing playback. A missing transition fails before starting the list.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_LoadSong 0x7e80`, `ci_AddSongToPlayList 0x7fa0`, `ci_DeletePlayList 0x8020`, `ci_PlayList 0x8060`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::LoadSection 0x2230`, `CImaMgr::AddSection 0x22f0`, `CImaMgr::GetSection 0x2390`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_CreatePlayList 0x1410`, `ima_GetPlayList 0x1440`, `ima_AddSongToList 0x14c0`, `ima_RemoveList 0x1600`, `ima_DestroySong 0x1370`

### M03 Start and boundary selection

On nonempty list select index 0, save looping flag and current list. With transition set index to count−1 and current section to transition, otherwise current = first song. State changes even if paused or disabled, when playback returns false.

Otherwise play section once with second argument 0. MUSIC values 0 immediate, 1 next measure, 2 next song, 3 queue map to ActiveMusic flags 3,0,4,5 respectively, unknown defaults immediate. No verified wall-clock duration for an external boundary.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_PlayList 0x8060`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_PlayList 0x1640`, `ima_ConvertBoundaryFlags 0x13d0`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::PlaySection 0x2420`
- ima.dll `recon/drivers/ImaMgr/Section.cpp` — `CSection::Play 0x2be0`

### M04 End notifications and transitions

Section-start notification simply succeeds. On end match the section by engine pointer. A section flagged looping replays at SECTION, otherwise notify the jukebox. That callback uses the current list regardless of ended argument, ignores paused/no-list, increments index and queues the next section if enabled. Missing song clears list. Past end, looping restarts index zero via ima_PlayList without transition at QUEUE, nonloop clears list. Hence a transition before a nonlooping list can end without playing song zero. A disabled valid next selection still updates current section.

**Strict evidence**

- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaNotifySink::OnSectionEnded 0x2a70`, `CImaMgr::OnSectionEnded 0x2640`, `CImaMgr::OnSectionStarted 0x26c0`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_OnSectionEnded 0x19c0`, `ima_PlayList 0x1640`

### M05 Looping level sequence

For an uninterrupted enabled looping list [A,B] with transition X the observable section order is X,A,B,A,B,… . Without transition it starts at A. This is solely an ordering claim.

**Strict evidence**

- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_PlayList 0x1640`, `ima_OnSectionEnded 0x19c0`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::OnSectionEnded 0x2640`

### M06 Pause, stop, resume and clear

MusicEnable edges update enabled first and call immediate Pause or Resume for valid music. Pause sets paused and calls engine Stop while retaining selection. Manager Stop fails without current section or engine, maps only NEXTSONG to SECTION, all others to immediate.

Resume needs initialized, enabled and current, clears paused and reissues current section once immediately, without restoring a sample cursor. Stop clears current list, current section and pause even if engine stop fails. DestroyAllSongs stops immediately, terminates jukebox then destroys motifs and sections.

**Strict evidence**

- Client.exe `recon/engine/units/managers/ClientMgr.cpp` — `CClientMgr::Update 0xee20`
- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_StopMusic 0x7f40`, `ci_PauseMusic 0x7f60`, `ci_ResumeMusic 0x7f80`, `ci_DestroyAllSongs 0x7ec0`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_Pause 0x1780`, `ima_Resume 0x17c0`, `ima_Stop 0x1730`, `ima_DestroyAllSongs 0x18c0`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::Stop 0x2460`

### M07 Breaks and motifs

Break resolves a song, returns success without playing if disabled, else replaces current section and plays once at requested boundary without clearing list or testing paused.

Motif play requires capability, name, playing section and no pause. Disabled then returns success without dispatch. Lookup is case-insensitive in cache, else find in current style. Inline play calls Play(1,0) regardless of loop argument and does not set the looping member, though end handler would replay a flagged motif. Named stop can load it and calls Stop(0).

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_PlayBreak 0x7ee0`, `ci_PlayMotif 0x80f0`, `ci_StopMotif 0x8130`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_PlayBreak 0x1380`, `ima_PlayMotif 0x1800`, `ima_StopMotif 0x1890`, `ima_OnMotifEnded 0x1370`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::LoadMotif 0x2780`, `CImaMgr::PlayMotif 0x28d0`, `CImaMgr::StopMotif 0x2940`, `CImaMgr::OnMotifEnded 0x26d0`

### M08 Music volume

Invalid driver or absent volume capability yields 0 and ignores writes. Otherwise the signed short API passes a WORD through IMA directly to SetMasterVolume and reads GetMasterVolume. The manager returns failure for failed writes, the public setter is void. No SFX 1.27 scaling or explicit clamp here. Audible transfer is external.

**Strict evidence**

- Client.exe `recon/engine/units/clientde_impl/clientde_impl.cpp` — `ci_GetMusicVolume 0x8160`, `ci_SetMusicVolume 0x8190`
- ima.dll `recon/drivers/DE/Build/ima/ima.cpp` — `ima_GetVolume 0x1960`, `ima_SetVolume 0x1990`
- ima.dll `recon/drivers/ImaMgr/ImaMgr.cpp` — `CImaMgr::GetVolume 0x2750`, `CImaMgr::SetVolume 0x2760`

## Separate softsnd.dll contract

### D01 DirectSound admission and listener pass

SoundInit requires a window, initializes thread support and voices then exclusive DirectSound, requested primary PCM and 8-bit preference. Driver flags STREAM 0x01, CTRLPAN 0x04 and CTRLFREQ 0x08 are private to this interface. Cap total slots at 64 preserving static first. Static types are configured or zero, dynamic type zero. Default type table has one priority zero. Reject out-of-range voice type. Append logical sound, mark caller playing.

Resident duration truncates bytes × 1000 / byteRate, stream rounds with +0.5. Subtract signed start ms from duration, so negative start delays. Past-end positive start wraps loops as C04 or sets nonloop zero.

Each nonnull listener call with manager passes caller frame ms into Update. First free and stop out-of-range slots. Local always qualifies, others require distance² ≤ outer² without the client's extra margin. Then assign, update slotted outputs, count actually playing devices and time all sounds. SoundTerm tears down voices, DirectSound and then threading.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/softsound.cpp` — `SoundInit 0x1200`, `SoundTerm 0x11e0`, `SoundUpdateListener 0x18f0`, `SoundGetDuration 0x19e0`, `SoundCreateBuffer 0x13a0`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/voicemgr.cpp` — `CVoiceMgr::Init 0x30f0`, `CVoiceMgr::PlayLocal 0x3350`, `CVoiceMgr::PlayAmbient 0x3450`, `CVoiceMgr::Play3D 0x3550`, `CVoiceMgr::Update 0x3780`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_Init 0x1a50`, `si_CheckLocal 0x20c0`, `si_Check3D 0x2730`, `si_CheckAmbient 0x2730`, `si_GetDuration 0x1cc0`
- softsnd.dll `recon/drivers/DSndMgr/DSNDMGR.CPP` — `CDirectSoundMgrBuffer::UpdateTime 0xf250`

### D02 Reserved slots and theft quirks

In list order keep assigned slots, otherwise take first free static slot of matching voice type then first free dynamic. When full, cache a victim starting at first dynamic, replacing only for strictly lower slot-type priority AND greater distance². Steal only for strictly higher incoming type priority. SetSound changes the occupant, not the slot type, so dynamic type normally remains zero. Clear victim cache after dynamic steal.

Static fallback compares matching slots against the first. A lower-priority AND farther candidate is written into the dynamic victim variable, leaving the first static candidate unchanged. Steal that first slot only when incoming per-sound priority is higher. Stop and unslot the victim without deleting its timer. Equal priority alone never wins.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/voicemgr.cpp` — `CVoiceMgr::Init 0x30f0`, `CVoiceMgr::Update 0x3780`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_Stop 0x1c50`

### D03 Driver duplicate and start gates

Skip output while paused, disabled or T > duration. With no device skip a non-new nonloop only if T < frameMs. Resident acquisition blocks on one same-buffer playing instance above 20 percent with absolute remaining-time gap < 5 ms, increments retries and omits ordinary subtraction at retry count 1.

Reuse first free device restored to buffer volume, pan and original rate, moving it to tail, or create one. Streams bypass twin check. Clear NEW on acquisition. Synchronize resident loop flag. When both logical and device playback are idle reset retries, seek resident byte offset trunc((1 − T/deviceTime) × deviceBytes) then play on successful seek.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_GetVoice 0x1cf0`, `si_UpdateLocal 0x20d0`, `si_UpdateAmbient 0x2410`, `si_Update3D 0x27b0`, `si_UpdateTime 0x1fa0`
- softsnd.dll `recon/drivers/DSndMgr/DSNDMGR.CPP` — `CDirectSoundMgrInstBuffer::GetFreeInstance 0xf5c0`

### D04 Driver master, local controls and dB

Start master M=1, set min(unsignedVolume,100)/100, get trunc(M × 100 + 0.5) or zero uninitialized. Local volume trunc(V × M), write if absolute percent change > tolerance τ. CTRLPAN writes requested pan only if floor(abs(change)/2) > τ.

CTRLFREQ requires abs(currentHz − trunc(currentHz × scale)) × 100 / 99900 > τ. Apply trunc(scale × 100 − 100) percent to original frequency and byte rate, clamp frequency to 101–99999 Hz, recompute duration and truncate T/scale.

Table G(p) in hundredths of dB is 0 at 100, −10000 at zero, otherwise trunc(−100 × log2((100/p)^10)). Volume uses G(p), pan uses −G(100−p) for nonnegative p, G(100+p) otherwise. Negative dB readback truncates 100 × 2^(−floor(abs(dB100)/100)/10) with native subtraction order. Center pan reads zero, sides use signed distance from 100 percent. These quantized comparisons create dead bands.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/softsound.cpp` — `SoundGetVolume 0x1340`, `SoundSetVolume 0x1370`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/voicemgr.cpp` — `CVoiceMgr::Init 0x30f0`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_UpdateLocal 0x20d0`
- softsnd.dll `recon/drivers/DSndMgr/DSNDMGR.CPP` — `InitVolumeTable 0xec30`, `PercentToDB 0xeb40`, `DBToPercent 0xeba0`, `CDirectSoundMgrBuffer::SetVolumePercent 0xef50`, `CDirectSoundMgrBuffer::GetVolumePercent 0xefd0`, `CDirectSoundMgrBuffer::SetPanPercent 0xf050`, `CDirectSoundMgrBuffer::GetPanPercent 0xf0f0`, `CDirectSoundMgrBuffer::SetFrequencyPercent 0xf1d0`

### D05 Driver ambient and cone mixing

Use B04 squared tests with original outer, multiplying ONLY the intermediate ramp by rolloff. Ambient uses min(100,trunc(V × ramp × M)), no pan, compare against τ.

For 3D use N and rear factor H from B05. If inner cone < 360°, angle = 2 × (acos(clamp(dot(N,sourceOrientation),−1,1)) × 57.29578). Outside fraction k is zero below inner, one at or above outer, linear between, zero for disabled cone.

Add trunc(V × (1−k)) and trunc(outsideVolume × k), multiply sum by (ramp × H × M), truncate and cap 100. Write on change > trunc(τ × M) for M>0, else > τ. Pan = clamp(trunc(−dot(right,N) × 100),−50,50), same half-difference gate as D04.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_UpdateAmbient 0x2410`, `si_Update3D 0x27b0`, `si_Check3D 0x2730`, `si_CheckAmbient 0x2730`

### D06 Driver Doppler

After volume, before pan, skip if Doppler factor zero. Project s=dot(N,sourceVelocity), l=−dot(N,listenerVelocity). If both strictly between −0.001 and 0.001 restore original frequency when needed.

Otherwise c = 343 m/s × DopplerFactor / distanceFactor. Target = clamp(trunc((c+l)/(c−s) × originalHz),101,99999). Let r = (target−current)/current and h = min(abs(r),2). Only if h > 0.001 and h × 100 > τ set target and truncate clamp(T × r + T,0,deviceTime). The cap applies to the change test only.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_Update3D 0x27b0`
- softsnd.dll `recon/drivers/DSndMgr/DSNDMGR.CPP` — `CDirectSoundMgrBuffer::SetFrequency 0xf130`

### D07 DirectSound stream pump

Ring size B = max(10240,min(dataBytes,trunc(byteRate × minStreamSeconds + 0.5))). Minimum refill B >> 3. Init opens and starts by stamping time, zeroing write cursor, device position and silence count, then filling full ring. Voice start computes aligned elapsed-byte offset capped at end, restarting fill if different from last read start. Play loops device even for a logical one-shot.

Worker sleeps 50 ms between locked list walks. Sound updates also call Update. Use timeGetTime for −1 sentinel. Only while playing and now > lastUpdate + 100 ms, stamp now, compute circular play minus write distance (equal means B), skip below minimum.

Lock up to two spans, remember read start, read to data end, rewinding on LOOP until full or stalled. Pad shortfall with 0 for >8 bits else 0x80. Once any silence accumulates skip subsequent reads, stop at ≥ B silent bytes. Advance write cursor modulo B and unlock.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/softsound.cpp` — `SoundInit 0x1200`, `SoundCreateBuffer 0x13a0`, `ParseWave 0x1600`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_CalcStreamBufSize 0x2fa0`, `si_GetVoice 0x1cf0`, `si_UpdateLocal 0x20d0`, `si_UpdateAmbient 0x2410`, `si_Update3D 0x27b0`
- softsnd.dll `recon/drivers/DSndMgr/DSMStrmThread.cpp` — `CDirectSoundMgrStreamThread::Init 0x10340`, `StreamThreadProc 0x10430`
- softsnd.dll `recon/drivers/DSndMgr/DSMStrm.cpp` — `CDirectSoundMgrStream::Init 0x104f0`, `CDirectSoundMgrStream::Start 0x108a0`, `CDirectSoundMgrStream::Play 0x106a0`, `CDirectSoundMgrStream::Update 0x10600`, `CDirectSoundMgrStream::FillBuffer 0x10700`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/soundbuffer.cpp` — `CSoundStream::ReadFromFile 0x2ff0`, `CSoundStream::ReadLooped 0x3050`, `CSoundStream::ReadData 0x30b0`

### D08 Driver clock and retirement

Pause stops active playback and saves T, resume restores once. Paused timer stays alive. Resident device stopped means immediate expiry, else derive rounded remaining ms from play cursor fraction, treating non-new position zero as zero remaining but still alive while device plays.

Playing stream uses bytes read r, ring position b = r mod B (B at positive exact multiples). Played = min(dataBytes,r−b+playPos−(playPos>b ? B : 0)) using DWORD arithmetic. Round duration × remaining fraction by subtracting played fraction of duration then adding 0.5. A nonloop stream at zero expires.

Without active device timing use delayed snap, loop wrap, nonloop expiry and retry hold as D03/C05, with no first-update exemption. Expiry releases playback, clears slot and removes sound.

**Strict evidence**

- softsnd.dll `recon/drivers/DE/Build/SoftSound/sound.cpp` — `si_CalcTimeLeft 0x1e50`, `si_UpdateTime 0x1fa0`, `si_Pause 0x1ba0`, `si_Resume 0x1bd0`, `si_Release 0x1c00`, `si_Stop 0x1c50`
- softsnd.dll `recon/drivers/DE/Build/SoftSound/voicemgr.cpp` — `CVoiceMgr::Update 0x3780`, `CVoiceMgr::RemoveSound 0x3670`

## Suggested regression cases

These are predictions from the rules above for a port test harness. No shipping assets are needed.

| Rule | Stimulus | Expected observation |
|---|---|---|
| A03, A07 | 22050 data bytes at 22050 B/s, TIME + GETHANDLE, two recipients | Server duration 1.5 s, timer 2 s. Early first release leaves timer running. Duplicate release has no effect. Last release sets zero. Handle remains. |
| A05, A06 | Both view and object exactly 200 units from source, outer 100 | Event eligible, track excluded. For an eligible track a 255 ms offset writes FF and a four-byte 255. |
| B01, B02 | Deadline 1100, active sample, clock 1100 then 1101. External identity listener with a source on +Y | First pass holds controls, second updates with rightward pan 112. In-client identity would give 64. |
| B04, B05 | Direct client request I=10, outer=30, V=100, source 20 units behind | R=30.01, radial factor about 0.50025. Ambient volume 50, 3D volume 37, both centered. |
| C02, C03 | One software slot occupied by a priority-255 spatial sound. Start a different-buffer priority-0 local | Local wins regardless of byte priority. Separately with spare slots try two identical buffers at gaps 4 and 5 ms. Only 4 collides. |
| C04, C05 | L=1000, T=100, Δ=2100 on a later loop update | T returns to 1000. A nonloop stream at zero without EOS stays alive. |
| M03–M06 | Transition X before [A,B], then toggle pause while B plays | Loop order X,A,B,A,B. Resume reissues B. With looping off, X can exhaust the list immediately. |
| D07 | Ring B=10240, elapsed 100 then 101 ms, free bytes 1279 then 1280 on eligible polls | No refill at equality or below B/8. A full ring of accumulated silence stops the device. |

## OpenBlood2 divergences

43 rules compared against paths relative to `D:/Prog/OpenBlood2`. **31 divergent, 9 missing, 3 equivalent.** Divergent means an existing mechanism behaves differently. Missing means the cited nearest integration point lacks the rule. Equivalent applies only to the stated scope. Rankings estimate player impact on the traced client path. The companion [divergences.tsv](divergences.tsv) has the same order.

### High impact

#### 1. A03 Duration exposed to scripts — divergent

`src/game/server_audio.cpp::ServerAdapter::GetSoundDuration`, `src/game/server_audio.cpp::ServerAdapter::IsSoundDone`, `src/game/original/SoundFX.cpp::SoundFX::UpdateSound`, `src/game/original/SoundFX.cpp::SoundFX::EngineMessageFn`, `src/engine/audio.cpp::AudioTimeline::process_voices`

Server uses decoded frames/rate and voice.done. SoundFX uses the returned duration for ramps and nonambient ON scheduling, so scheduled callbacks can be half a second early. The initial StartOn path cancels its own schedule. Port CSoundData::Init, CSoundTrack::Init and the si_ query guards. Keep client cursor and server timeout separate.

#### 2. C02 Rank and steal — missing

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/client/audio.cpp::ClientAudio::receive`, `src/client/network_audio.cpp::NetworkAudio::receive`

Mixer visits all live IDs. Local replica displaces client effects by ID on overflow and network receive favors retiring tails then local voices. Neither uses request.priority for physical assignment. Port both Preupdate methods, CompareSoundInstances and CSoundMgr::Update as one pass sequence with C01 budgets. Keep stolen voices alive.

#### 3. B05 Directional loudness and stereo — divergent

`src/engine/audio.cpp::AudioTimeline::process_voices`

Equal-power square roots use full ±1, so a side sound can disappear from one ear and a rear sound has no extra loss. Port C3DSoundInstance::UpdateOutput through its integer pan and gain writes, then calibrate the SDL transfer separately from spatial math.

#### 4. B01 Which clock drives a sound — divergent

`src/game/session.cpp::GameSession::step_impl`, `src/game/local_audio.cpp::GameSession::advance_audio`, `src/engine/audio.cpp::AudioMixer::advance`, `src/engine/audio.cpp::AudioTimeline::step_frames`

Local step runs audio before objects, physics, movement and client shell Update. Mixer advances floor(seconds × 48000 + remainder + 1e-8) frames, optionally extending to device lead, and recomputes gains every call. Move client control after shell work and implement CSoundMgr::Update with a monotonic millisecond clock independent of SDL queue fill.

#### 5. B02 Listener selection and axes — divergent

`src/client/camera.cpp::ClientCamera::select`, `src/game/session.cpp::GameSession::step_impl`, `src/client/network_client.cpp::NetworkClient::update`, `src/engine/audio.cpp::AudioTimeline::process_voices`

Camera selects a listener position and the game passes camera rotation or pitch/yaw with zero roll. NetworkClient refreshes its camera after sampling the interpolated world, then passes the same rotation choice to audio. Mixer always rotates +X. Port ci_SetListener and CSoundMgr::SetListener with separate in-client and explicit-pose tests. Preserve argument order and the reversed cross macro.

#### 6. A05 Recipient range and local override — divergent

`src/server/audio.cpp::ServerSession::capture_audio`, `src/server/audio.cpp::ServerSession::queue_audio`, `src/server/audio.cpp::ServerSession::begin_audio`, `src/game/local_audio.cpp::GameSession::publish_client_audio`, `src/client/network_audio.cpp::NetworkAudio::advance`

ServerSession filters player-owned Local as private and sends other starts without these range tests. The local replica copies all voices and remote speakers track world objects. Port sm_SendSoundTracks and both S_Net fill functions before publication, including receiver-specific space and re-entry.

#### 7. B09 Pause, enable and focus — divergent

`src/app/frontend.cpp::run_game`, `src/engine/audio.cpp::AudioMixer::pause_output`, `src/engine/audio.cpp::AudioMixer::set_gains`, `src/game/local_audio.cpp::GameSession::advance_audio`

Gain zero still consumes voices, while device pause freezes both music and local audio with one boolean. Implement enable edges, counted instance pauses and focus recovery from CClientMgr::Update, CSoundMgr::Pause/Resume and MainWndProc independently of mute.

#### 8. A07 Completion feedback — missing

`src/server/audio.cpp::ServerSession::queue_audio`, `src/client/network_audio.cpp::NetworkAudio::receive`, `src/client/network_audio.cpp::NetworkAudio::advance`, `src/game/server_audio.cpp::ServerAdapter::IsSoundDone`

Network SoundEnd goes server to client, with completed voices retired after playback. No corresponding timed-track release drives the server. Port the sound branches of CSoundMgr::Update, SendUpdateUnGuaranteed, OnSoundUpdatePacket and WriteObjectRemoves with per-recipient deduplication.

#### 9. A01 Client flags and routing — divergent

`src/game/server_audio.cpp::ServerAdapter::PlayClientSound`, `src/client/audio.cpp::ClientAudio::play_effect`, `src/engine/audio.cpp::AudioTimeline::prepare_voice`

The cosmetic API accepts only buffered, nonlooping spatial shots. The general timeline accepts a resolved enum and normalized volume. Add a shared flag translator following ci_PlaySound, CSoundMgr::PlaySound and CSoundInstance::Init before selecting an adapter.

#### 10. A02 Server admission and ownership — divergent

`src/game/server_audio.cpp::ServerAdapter::PlaySoundAt`, `src/game/server_audio.cpp::ServerAdapter::PlayLocalSound`, `src/game/server_audio.cpp::ServerAdapter::PlayCharacterSound`, `src/game/server_audio.cpp::ServerAdapter::PlayWorldSound`

Specialized calls create timeline voices and depend on decodable client resources even for events. Owner, world_owned and auto_remove conflate track retention with playback. Port CServerMgr::AddSound and CSoundTrack::Init as a distinct server record plus a transient event path. Preserve the independent clamps.

#### 11. A04 Tick, attachment and removal — divergent

`src/game/session.cpp::GameSession::step_impl`, `src/game/server_audio.cpp::ServerAdapter::prepare_audio`, `src/game/server_audio.cpp::ServerAdapter::advance_prepared_audio`, `src/game/server_audio.cpp::ServerAdapter::KillSound`

Audio follows server shell Update. A missing owner retires non-world voices, lost speakers mark done and kill erases immediately. Port UpdateSounds, CSoundTrack::Update and RemoveSounds around the existing simulation step, preserving explicitly held tracks.

#### 12. C05 Virtual time and expiry — divergent

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/client/audio.cpp::ClientAudio::advance`, `src/game/server_audio.cpp::ServerAdapter::advance_prepared_audio`

The mixer advances immediately, clamps or wraps by decoded frames and sets done at the clip end. Removal depends on adapter booleans. Port UpdateTimer and the final CSoundMgr::Update walk including EOS and retention rules. Separate logical time from frames submitted ahead.

### Medium impact

#### 13. B08 Master volume and per-voice scale — divergent

`src/app/frontend.cpp::run_game`, `src/app/network_frontend.cpp::run_network_session`, `src/engine/audio.cpp::AudioMixer::set_gains`, `src/engine/audio.cpp::AudioTimeline::process_voices`

Both frontends divide SFX by 50 and music by 100. Float gain multiplies voices and gain changes clear queued audio. Implement ci_SetSoundVolume and CSoundMgr::SetVolume/GetVolume plus sample-level scaling before SDL output. Treat the menu range as an input mapping.

#### 14. B04 Ambient and 3D falloff — divergent

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/engine/audio.cpp::AudioTimeline::prepare_voice`, `src/game/original/SoundFX.cpp::SoundFX::UpdateSound`, `src/game/original/RandomSoundFX.cpp::RandomSoundFX::Update`

Mixer uses unadjusted outer and a continuous floating ramp. SoundFX already loops ambient ON separately from ramps, and RandomSoundFX schedules independent waits. Keep those policies. Port both Init and UpdateOutput pairs, testing the ordered squared comparisons and byte truncation.

#### 15. A06 Wire precision and start phase — divergent

`src/server/audio.cpp::ServerSession::queue_audio`, `src/client/network_audio.cpp::NetworkAudio::receive`, `src/client/audio.cpp::ClientAudio::receive`

Full parameters and cursor/loop count seed new voices regardless of TIMESYNC. Quantize at the replica boundary with FillSoundTrackPacketFromInfo, FillInPlaysoundMessage, ReadPlaySound and ReadNewSoundInfo. Apply elapsed offset only for synchronized starts.

#### 16. C01 Logical and physical limits — divergent

`src/engine/audio.cpp::AudioMixer::open_output`, `src/engine/audio.cpp::AudioTimeline::play`, `src/client/audio.cpp::ClientAudio::play_effect`

There is a 128 voice admission limit and stereo 48 kHz float output but no independent sample pools. Port CSoundMgr::Init, Create3DSamples and CreateSWSamples as configurable budgets. Keep original pool counts as runtime inputs.

#### 17. B06 3D provider motion — missing

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/engine/audio.cpp::AudioMixer::open_output`

Only software mixing exists. Add a provider abstraction using Set3DSample and the three UpdateOutput branches. Do not apply a second software attenuation pass or assume a particular external Doppler curve.

#### 18. C03 Same-buffer collision — missing

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/engine/audio.cpp::AudioTimeline::play`

All matching resources mix concurrently. Add CSoundInstance::CanPlay before allocation and its collision counter to UpdateTimer. Test against an assigned but not yet started duplicate.

#### 19. B07 Reverb routing and controls — missing

`src/game/original/SoundFX.cpp::SoundFX::UpdateSound`, `src/game/original/SoundFX.cpp::SoundFX::EngineMessageFn`, `src/engine/audio.cpp::AudioTimeline::process_voices`

reverb_requested is carried but ignored in the mixer. Implement SetReverbProperties/GetReverbProperties with capability gating and the SetSample/Set3DSample reset paths. Keep unsupported devices dry.

#### 20. C04 Initial offset and rendered phase — divergent

`src/client/audio.cpp::ClientAudio::receive`, `src/client/network_audio.cpp::NetworkAudio::receive`, `src/engine/audio.cpp::AudioTimeline::process_voices`

A floating source-frame cursor initializes from replicated state and no virtual sample is restarted. Port CSoundInstance::Init and StartRendering including equality and past-end cases. Guard invalid zero-length input.

#### 21. A08 Client handles and queries — divergent

`src/client/audio.cpp::ClientAudio::descriptor`, `src/engine/audio.cpp::AudioTimeline::get`, `src/engine/audio.cpp::AudioTimeline::kill`, `src/client/network_audio.cpp::NetworkAudio::voice_done`

IDs, descriptor lookup, explicit erase and network voice_done have different error and lifetime semantics. Implement ci_GetSoundDuration, ci_IsDone, ci_SetSoundPosition, ci_GetSoundPosition and ci_KillSound contracts over safe IDs, preserving the existing memory checks.

#### 22. C07 WAV parsing and ADPCM — divergent

`src/engine/audio.cpp::read_wave`, `src/engine/audio.cpp::AudioTimeline::prepare_voice`, `src/engine/audio_stream.cpp::PcmStream::header`

Resident SDL loader explicitly decodes tags 2 and 17, stream requires PCM8/16. Both impose modern safety bounds and prepare_voice rejects loops with metadata. Preserve bounds and add a compatibility mode for soundbuffer_GetWaveInfo, the type switch and Convert16To8. Do not equate metadata detection with evidence of a native region loop.

#### 23. C08 Cache and world transitions — divergent

`src/engine/audio.cpp::AudioTimeline::load`, `src/engine/audio.cpp::AudioTimeline::load_stream`, `src/engine/audio.cpp::AudioTimeline::cache_room`, `src/engine/audio.cpp::AudioTimeline::clear`

Separate clips_ and streams_ share a 128-entry/256 MiB budget and evict unused entries. Port CreateBuffer and OnPreloadListPacket semantics over a single identity cache, keeping memory safety limits. Restore surviving handles through Unload/Reload.

#### 24. C09 Stream sizing and initial fill — divergent

`src/engine/audio.cpp::AudioTimeline::load_stream`, `src/engine/audio_stream.cpp::PcmStream::sample`

PcmStream has two 4096-frame windows, staggered by serial, refilled on sample access. Port CStreamingSoundBuffer::Init, CSoundStream::Init and stream branch of StartRendering with bounded reads, including seek alignment.

#### 25. C10 Stream servicing and stop — divergent

`src/engine/audio_stream.cpp::PcmStream::sample`, `src/engine/audio.cpp::AudioTimeline::process_voices`, `src/engine/audio.cpp::AudioMixer::advance`

SDL reads on demand during mixing. Rendering caps at 12000 frames per call, cursor can advance farther, and a stream error can discard the block. Implement UpdateStreamingSounds and FillBuffer with an independent refill worker, EOS latch and safe join.

#### 26. M01 Driver and instrument lifecycle — divergent

`src/game/music_catalog.cpp::MusicCatalog::inspect`, `src/game/music_catalog.cpp::MusicCatalog::prepare_level`, `src/game/original/Music.cpp::CMusic::EnterWorld`, `src/game/original/Music.cpp::CMusic::ExitWorld`

MusicCatalog inspects exact paths and prepares programs requiring selected band, matching bank and style curves. EnterWorld requests silence, ExitWorld stops and resets. Model CImaMgr::InitInstruments, directory state and teardown ordering around the SDL sampler. Keep provider-dependent synthesis explicitly separate.

#### 27. M03 Start and boundary selection — divergent

`src/game/original/Music.cpp::CMusic::SelectLevel`, `src/game/music_catalog.cpp::MusicCatalog::request_level`, `src/engine/ima_transport.cpp::ImaLoopTransport::request`, `src/engine/ima_transport.cpp::ImaLoopTransport::next_song`, `src/engine/ima_transport.cpp::ImaLoopTransport::advance`

The live request is immediate when leaving silence, otherwise targets next computed song end. A pending replacement discards future MIDI and silences the sampler on switch. Implement ima_PlayList and ima_ConvertBoundaryFlags with explicit queue/measure modes and state mutation before the enable gate.

#### 28. M04 End notifications and transitions — divergent

`src/engine/ima_transport.cpp::ImaLoopTransport::prepare`, `src/engine/ima_transport.cpp::ImaLoopTransport::pump`, `src/engine/ima_transport.cpp::ImaLoopTransport::advance`, `src/game/music_catalog.cpp::MusicCatalog::request_level`

Precomputed first sequence and repeating suffix cover the normal loop order but cannot express nonloop transition termination or the same notification races. Port CImaMgr::OnSectionEnded and ima_OnSectionEnded as explicit transitions fed by the sampler.

#### 29. M06 Pause, stop, resume and clear — divergent

`src/engine/audio.cpp::AudioMixer::pause_output`, `src/engine/audio.cpp::AudioMixer::set_gains`, `src/engine/ima_transport.cpp::ImaLoopTransport::stop`, `src/game/original/Music.cpp::CMusic::ExitWorld`

Music gain zero leaves scheduling active, output pause freezes all audio, and transport stop clears pending work. Port ima_Pause, ima_Resume, ima_Stop and ima_DestroyAllSongs separately so toggle restarts the selected section.

### Low impact

#### 30. M02 Song and playlist admission — divergent

`src/game/music_catalog.cpp::MusicCatalog::inspect`, `src/game/music_catalog.cpp::MusicCatalog::prepare_level`, `src/game/original/Music.cpp::CMusic::BuildAssetPlan`

The fork builds plans and precompiles up to 64 combined entries, rejecting unavailable bindings. Port ci_AddSongToPlayList, ci_PlayList and CImaMgr::GetSection as a mutable list/cache layer. Keep bounded resource validation.

#### 31. M07 Breaks and motifs — missing

`src/game/original/Music.cpp::CMusic::HandleMusicMessage`, `src/engine/ima_transport.cpp::ImaLoopTransport::request`

HandleMusicMessage counts these as source no-ops. No corresponding engine operation was found. Implement ima_PlayBreak and CImaMgr::PlayMotif/StopMotif only for actual API callers. Preserve game-level no-ops.

#### 32. M08 Music volume — divergent

`src/app/frontend.cpp::run_game`, `src/app/network_frontend.cpp::run_network_session`, `src/engine/audio.cpp::AudioMixer::set_gains`, `src/engine/audio.cpp::AudioMixer::advance`

Frontends use music_volume / 100.f when enabled and mixer enforces finite [0,1] gains, scaling synth PCM and flushing queued output on changes. Preserve ci_SetMusicVolume and ima_SetVolume semantics at the API boundary and calibrate the synth transfer separately.

#### 33. D01 DirectSound admission and listener pass — divergent

`src/engine/audio.cpp::AudioMixer::open_output`, `src/engine/audio.cpp::AudioTimeline::play`, `src/engine/audio.cpp::AudioTimeline::process_voices`

SDL uses one mixer and no driver-specific listener calls or types. Only for a softsnd profile port SoundInit, CVoiceMgr::Init/Update and PlayLocal/PlayAmbient/Play3D with caller-supplied slot configuration.

#### 34. D02 Reserved slots and theft quirks — missing

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/client/audio.cpp::ClientAudio::receive`

No reserved-slot mechanism. For optional driver parity port CVoiceMgr::Update literally, including the two different victim variables. Keep C02 for the primary client.

#### 35. D03 Driver duplicate and start gates — missing

`src/engine/audio.cpp::AudioTimeline::process_voices`

No driver twin threshold, retry or device pooling. Port si_GetVoice, GetFreeInstance and si_UpdateTime only in this profile. Test 20 versus 21 percent.

#### 36. D04 Driver master, local controls and dB — divergent

`src/engine/audio.cpp::AudioMixer::set_gains`, `src/engine/audio.cpp::AudioTimeline::process_voices`

No DirectSound table, per-local pan/frequency controls or tolerance. Use PercentToDB, DBToPercent, SetPanPercent and si_UpdateLocal only for driver emulation.

#### 37. D05 Driver ambient and cone mixing — divergent

`src/engine/audio.cpp::AudioTimeline::process_voices`

Only radial gain and full-range equal-power panning. Port si_UpdateAmbient and si_Update3D for this alternate driver, including intermediate-only rolloff and separate cone truncations.

#### 38. D06 Driver Doppler — missing

`src/engine/audio.cpp::AudioTimeline::process_voices`

Source increment is fixed clip rate / 48000. Optional driver path should implement si_Update3D priority of tests and its timer adjustment, leaving B06 as a separate provider contract.

#### 39. D07 DirectSound stream pump — divergent

`src/engine/audio_stream.cpp::PcmStream::header`, `src/engine/audio_stream.cpp::PcmStream::sample`, `src/engine/audio.cpp::AudioMixer::advance`

Two on-demand PCM windows have no timed ring or drain. Port CDirectSoundMgrStream::Start/Play/Update/FillBuffer and CSoundStream::ReadLooped only for this driver.

#### 40. D08 Driver clock and retirement — divergent

`src/engine/audio.cpp::AudioTimeline::process_voices`, `src/engine/audio.cpp::AudioMixer::pause_output`

Decoded frames set done, with combined device pause. Port si_CalcTimeLeft, si_UpdateTime and CVoiceMgr::Update retirement for driver emulation.

### Equivalent within scope

#### B03 Local sound — equivalent

`src/engine/audio.cpp::AudioTimeline::process_voices`

Local bypasses distance and pan with equal left/right gain. Retain the bypass when adding CLocalSoundInstance::UpdateOutput semantics.

#### C06 Whole-data looping — equivalent

`src/engine/audio.cpp::AudioTimeline::process_voices`

Modulo clip.frames() and wrap to frame zero implement the same extent on ordinary PCM. Preserve this behavior alongside C04–C05.

#### M05 Looping level sequence — equivalent

`src/game/music_catalog.cpp::MusicCatalog::request_level`, `src/engine/ima_transport.cpp::ImaLoopTransport::prepare`, `src/engine/ima_transport.cpp::ImaLoopTransport::pump`

The transition prefix and loop_begin of 1 or 0 preserve this order. Keep the suffix behavior in the notification implementation.
