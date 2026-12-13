# World loading, BSP and visibility in Blood II 2.1

A map contains two different spatial queries. **Point status** asks which terminal a point reaches. **Potential visibility** remembers a leaf on the way to either terminal. That leaf selects a bit stream over a smaller tree. The distinction affects water boundaries, what a door reveals and which actors keep updating.

## How to use this audit

Read L01–L07 for the entry sequence. The geometry details are B01–B07, object records O01–O04, moving models M01–M04 and volumes K01–K02. V01–V09 describe visibility consumers, R01–R05 rendering and sky, and T01–T08 world lighting and effects. [OpenBlood2 divergences](#openblood2-divergences) ranks the fixes. [The TSV](divergences.tsv) includes matches for comparison.

This is a static comparison against the local OpenBlood2 source. No game, test binary or build was run. Player impact is an estimate based on reach and severity. No frequency of affected maps is assumed. The [prior survey](../openblood2-survey/SURVEY.md) supplies context. See [lifecycle C05–C06](../lifecycle/SPEC.md) for dispatch, [movement M07 and W01–W03](../movement/SPEC.md) for contact and volume physics, [servernet W03–W06](../servernet/SPEC.md) for transport and timing, and [the semantic audit](../semantic/AUDIT.md) for native arithmetic.

Each evidence line names a reconstruction file, function and hexadecimal RVA. S means Server.dll, C Client.exe, D d3d.ren and R soft.ren. All evidence lines were checked for EXACT_MATCH in the corresponding `recon/state/<image>.tsv`. Inline code is cited at its enclosing function. Non-strict dependencies are called out separately. Renderer rules target the shipping 2.1 images. Names and interpretations of anonymous fields are ours. u8, u16 and u32 are little-endian unsigned fields, signed indices are 32-bit, spatial values use engine units and time uses seconds. Strings read through DStream use length-prefixed data unless marked NUL-terminated. Unsafe malformed-input behavior is evidence for compatibility boundaries, never a recommendation to copy unchecked access.

### Load sequence at a glance

1. **Start or switch** through L01. On a fresh load, read the header and seek to geometry before instantiating anything. On reuse, preserve geometry and reopen the stream.
2. **Decode each BSP** in order. Bounds and texture names precede polygon sizes, leaves, planes, surfaces, polygon payloads, nodes, leaf fixups, portals, points, blocks and root. Precalculate spheres, UVs and surface chains. Read submodels twice, then the footer.
3. **Prepare the main world** through B05 and T03. The lighting scan T06 seeks back to the object section independently of server class creation.
4. **Create server objects** through O01–O04 and M01–M03. Publish the stream and loaded bit, create the world object, then run when requested. A no-reload restart skips geometry precalculation but still reads the object rows.
5. **Enter on the client** through L06, T01 and L07. At the preload barrier the server sends nonzero portal state, preload data, fog lights, then sky. See V04, T08 and R04.

### Which visibility test applies

| Consumer | Origin | No remembered leaf | Real leaf with zero lists | Additional gate |
|---|---|---|---|---|
| PingObjects V05–V06 | Observer position | Skip | All linked server candidates | AutoDeactivate enabled |
| Ordinary replica pass V07 | Client view | Skip PVS, still force | All eligible linked server candidates | Type, flags, attachments and force pass |
| Instant SFX V08 | Effect position | All linked client-bearing candidates | Same | Sole local client bypasses walk |
| Sound tracks V09 | Client object and view | Independent | Independent | Either position strictly within twice outer radius for ambient/3D |
| Drawing R01–R03 | Scene eye or locked leaf | Global bypass | Object-only walk if global list bytes exist | Open portal also needs frustum acceptance |
| Point containers K01 | Query point | Independent | Independent | Main fast path, then inverse-space brush test |

### Evidence boundaries and naming

- **Offsets settle the BSP names.** `recon/engine/include/engine_avp2/de_world_lt1.h` lines 216–221 calls WorldData +0 the working BSP and +4 the original. `recon/engine/include/managers/servermgr_lt1.h` lines 438–444 and the SI/CI views in serverde_impl.cpp and clientde_impl.cpp use the name m_pOriginalBsp for +0. Follow offsets. M03 writes +0 from +4. M02 and M04 associate owners with +0. K01 reads the root radius through +0 and tests the inverse point through +4. T01 reads lightmaps into +4. This also resolves the word “original” in movement W03.
- **Non-strict M02–M04 and downstream K01.** The server transform body itself is strict. The matrix helper `S recon/libs/appheaders/matrix_ops.h::MatMul 0x8670` is non-strict. Native [0][0] sums ((Y+Z)+X)+W, reconstructed ((Y+Z)+W)+X, with letters denoting row/column products. For these affine matrices W can be zero. `C recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel 0x1c100` is non-strict. Native plane-point Y combines live Z+Y then reloaded X, Z combines live X+Y then reloaded Z, followed by translation and float store. Final distance groups (X+Z)+Y. The reconstructed Y and Z groups are exchanged and distance uses (X+Y)+Z. Preserve these distinctions in boundary tests.
- **Non-strict V04 embedded peer.** `C recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SetPortalFlags 0x582a0` differs at the writer call. The semantic audit found the same index, masked flag and change test. The rule uses the strict S implementation.
- **Non-strict T05 rotation.** `C recon/engine/units/engine_avp2/effects.cpp::Rotate_Update 0x22dc0` reloads the float angle for native cosine and sine and keeps extended sine for the Y product. Reconstructed cosine uses a register copy and sine is spilled. Pan and Warble have strict witnesses.
- **Data and units.** Initial AutoDeactivate 0 and LightTableRes 350 come from `recon/engine/DE/Shared/engine_vars.cpp` lines 53, 70, 141 and 158. These are source initializers, not claims about a running configuration. Flags and tags use `recon/libs/appheaders/server_de.h` lines 20–22 and `serverobj_de.h` lines 26–74. Creation defaults and force-array size use `basedefs_de.h` lines 188–193 and 229–234. List order follows `dlink.h` lines 67–72 and 107–110. The cited function bodies establish their use.

## Server and client entry

### L01 · Server entry and geometry reuse

LoadWorld passes last server time to DoStartWorld. Seed CRT with 543, call shell SRand. Reuse requires flag 4 and a previous used file whose uppercased name cut at the first .DAT equals the requested stem ignoring case. Call PreStartWorld(running) before ending a running world. End drops objects and releases the stream even on reuse, retaining geometry only when requested. Reset sky slots to FFFF, game time and change/removal heads. Open and register stem.dat even on reuse. Either failure means MISSINGWORLDFILE. The embedded server calls client PreLoadWorld here. This determines what survives a restart and when the old map disappears.

**Strict evidence**  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_LoadWorld 0x2266c`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoEndWorld 0x27b67`  
`C recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x57250`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::clienthack_PreLoadWorld 0x11670`

### L02 · DAT header and stream contract

Fresh load destroys prior geometry, seeks zero, clears output. Read u32 version 0x38, absolute object and BSP offsets, info byte length, then info bytes plus runtime NUL. Wrong version returns 1. Seek geometry before reading objects. Propagate BSP failure, destroy partial world, return 2 on final stream error. Server maps failure to INVALIDWORLDFILE. Separate info-only read checks version and copies at most capacity minus one, reporting copied length. Zero capacity still writes a terminator and reports original length. Map metadata can be queried without loading geometry.

**Strict evidence**  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::LoadWorld 0x26fcc`  
`C recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::LoadWorld 0x56700`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x5bab`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x195c0`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_GetInfoString 0x1bd80`

### L03 · Geometry record framing

At BSP offset read absolute next u32 then main BSP. Seek next, read u32 model count, then each next-prefixed submodel in file order. Seek each next before continuing to footer min and max vectors. Within each record skip eight u32s, read flags, string name, absolute client data position and eleven u32s for points, planes, surfaces, portals, polygons, leaves, unused, list bytes, lists, nodes and leaf polygon references. Then read min, max and translation. Main progress pings follow bounds, names, allocation, leaves, planes, surfaces, polygons, nodes, points, blocks and successful precalculation. Submodels ping once per completed pair. Absolute seeks keep each brush associated with its pivot.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x5bab`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x195c0`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x19a20`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::_CShellLoadWorldPing 0x10d40`

### L04 · Three coordinate ranges

Each BSP keeps raw min/max and a position box expanded by 100 per face. GetWorldBox returns the main position box or NOTINITIALIZED without it. In UpdateObject after physics yields displacement squared greater than 0.001 and a move, REMOVEIFOUTSIDE queues removal only strictly beyond that box. Separately expand footer bounds by 200 per face, precompute inverse spans and use those for compressed positions. Confusing the boxes can remove edge objects early or shift network positions.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x5bab`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetWorldBox 0x21bb4`  
`S recon/engine/DE/MiniServ/S_Object.cpp::UpdateObject 0x1ef47`  
`S recon/engine/DE/Shared/impl_common.cpp::ic_EncodeCompressWorldPosition 0xfddd`

### L05 · Publication and run boundary

After fresh load register main texture names as used, enable change tracking. Reuse enables tracking directly. Reset cache list, sound touches and model cached bits, build the list only for fresh geometry. LoadObjects runs before assigning the stream and loaded bit. Its return is ignored. Then create the special world-class OT_NORMAL object at zero, no flags, identity rotation, invalid-ID allocation request and reason 0. Failure ends the world. Reset clocks and frame code. Flag 2 runs now, otherwise RunWorld later caches model/skin/sprite files, ends caching, sets running, calls PostStartWorld then finishes the frame. Scripts see ordinary map rows before the world object.

**Strict evidence**  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::LoadWorld 0x26fcc`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_StartCachingFiles 0x27690`  
`S recon/engine/DE/MiniServ/S_Object.cpp::LoadObjects 0x1f35a`  
`S recon/engine/DE/MiniServ/S_Object.cpp::CreateTheWorldObject 0x1ec6f`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoRunWorld 0x27ae7`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CacheEasyStuff 0x2779e`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_RunWorld 0x2268a`

### L06 · Client load and ownership

On load message close old world in exit notification, object removal, close order. Exit requires a listed, opened world. Read game time into both clocks, clear delta and initialize server period to 1/30 s. Resolve u16 server file ID, compare identifier identity with last world and start prediction. Local shell requires and shares server world. Remote calls PreLoadWorld, opens, loads with effect registry and retains stream. Set main client object, head-link world, bind, finish textures, reinsert every type by object center/radius, remember identifier, call OnEnterWorld then mark opened. Close detaches and unbinds, releases and destroys only worlds without loaded bit 0 set. This prevents double ownership on local play.

**Strict evidence**  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld 0x10db0`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::cs_UnloadWorld 0x11430`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::NotifyWorldClosing 0x11450`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::CloseWorlds 0x11480`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::AddAllObjectsToBSP 0x113c0`  
`C recon/engine/units/managers/ClientMgr.cpp::CClientMgr::OnEnterWorld 0xe480`

### L07 · Client texture binding

Changed file identity deletes palettes before load and untags, retags and frees unused textures after bind. Same identity skips both. MasterPaletteMode 2 sets null master, otherwise try world palette. Bind main then submodel original surfaces. Flag 0x4000 uses a sprite tracker and current frame when present. Ordinary texture failure retries textures/default_texture.dtx. Bind outstanding textures before object insertion. Missing surfaces and animated walls can therefore differ.

**Strict evidence**  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld 0x10db0`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::SetPolyTexturePointers 0x11250`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::SetWorldBspTexturePointers 0x11290`

## BSP records, leaves and spatial tests

### B01 · Base vertex and surface streams

After bounds read texture blob byte count and texture count then NUL-terminated names. Read base and extra vertex counts as two bytes per polygon before leaves. After leaves read planes as normal and distance, then surfaces as O,P,Q, three lightmap vectors, u16 texture, u32 plane and flags, skip-tree byte, three discarded color bytes, effect indicator and optional strings, u16 texture flags. Polygons skip two words and two dwords then reference a u32 surface. Every base and extra vertex reads u16 point plus RGB into BGR storage with alpha 255. Texture coordinates are dot(point minus O,P) and dot(point minus O,Q). This fixes base texture orientation and vertex color.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_GenerateTextureCoordinates 0x7d5e`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_GenerateTextureCoordinates 0x1c410`

### B02 · Leaf polygon ownership and bounds

After each leaf list descriptor read u16 polygon count, u32 node indices, then four bytes at leaf +0x28. Reject indices at or above node count with error 2. Once nodes exist, resolve each reference via node.poly. Compute leaf center as mean of all referenced base vertices including repetitions, radius as greatest distance plus 5. Polygon uses its own base mean and greatest distance plus 0.2. No zero-count mean guard. Build each surface chain by prepending polygon indices from low to high, ending at FFFF. Leaf and polygon spheres decide culling, including shared faces.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_CalcBoundingSpheres 0x6d3b`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_BuildSurfacePolyLists 0x6f92`

### B03 · Node and block records

Each node gets flags 8 and BSP owner. Read u32 plane, u32 polygon, u16 leaf (FFFF means none), two signed child indices, center and radius. Main-only plane types are +X,-X,+Y,-Y,+Z,-Z numbered 0..5 for the first corresponding component strictly beyond +/-0.99999f, else 6. Models always use 6. After portals read XYZ points, then block counts XYZ, min and block size vectors, then each block's two words and six bytes per first-word entry. Finally read signed root. Child/root -1 is IN, -2 OUT, index at or above node count fails. No general negative guard. Surface plane, polygon surface and vertex point references have explicit checks. Stored node spheres matter to software clipping and containers.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_NodeForIndex 0x6d0e`

### B04 · Leaf list storage

Before planes read each leaf's u16 list count. FFFF instead reads another u16 leaf index and copies that leaf's current pointer and count, with no deferred resolution. A forward reference thus sees zero count on the zeroed array. Otherwise read u16 portal ID, u16 byte count and that many bytes for each list in order. Only lists are shared. Leaf polygon references remain separate. This determines which rooms share potential visibility.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x19a20`

### B05 · Fast tree topology

After all geometry build only the main fast tree. Count and emit preorder, back 0 then front 1. A nonzero surface no-fast byte discards the subtree in favor of caller default OUT at root/back or IN at front. Collapse a leafless node with back OUT and front other than IN to its front using inherited default. Retained nodes get empty object links and original-node backpointers. Normalize back IN to OUT and front OUT to IN. Only real children consume PVS bits. One extra node desynchronizes the walk.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_SetupFastNodes 0x78d4`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_CountFastNodes 0x79fe`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_RecurseAndSetupFastNodes 0x7951`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_FixNode 0x791c`

### B06 · Point status versus leaf

GetPointStatus without world returns NOTINWORLD. Otherwise traverse full root to terminal. Distance is dot(normal,point) minus plane distance. Choose side 1 only for distance strictly positive, so zero goes to 0. OUT flag 2 returns false, IN flag 1 true. Translate to OUTSIDE or INSIDE. This solid-space decision is independent of remembered visibility leaves and is inverted for volume queries.

**Strict evidence**  
`S recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0xf351`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::ServerCommonLT::GetPointStatus 0x21926`  
`C recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0x28980`  
`C recon/engine/units/clientde_impl/clientde_impl.cpp::ClientCommonLT::GetPointStatus 0x5530`

### B07 · Visibility leaf selection

FindPointInTree is inline. Start null at full BSP root, remember the last non-null leaf before descending each internal node. Use side 1 when signed distance >= -0.0001f, else 0. Return remembered leaf at either terminal, even OUT. No remembered leaf means null. Renderer recomputes from scene position each frame unless LockPVS retains the previous leaf. Missing world clears it. At zero this chooses the opposite side to B06.

**Strict evidence**  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_PingObjectsFromObject 0x2830a`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendToVisibleClients 0x28536`  
`D recon/renderer/common/common_draw.cpp::r_InitFrame 0x135c0`

## Object list and map properties

### O01 · Which classes run

Rewind to header, seek object offset, read u32 count. For each file-order row read u16 payload length and class string. First exact strcmp in module order wins. Missing class logs and skips creation. Direct class flag 2 (NORUNTIME) excludes even on full load. With load flag 1 clear, require flag 8 (ALWAYSLOAD) on class or ancestor. Still consume skipped properties. Thus editor records can influence lighting without runtime objects, and restore retains always-load rows.

**Strict evidence**  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`  
`S recon/engine/DE/MiniServ/S_Object.cpp::LoadObjects 0x1f35a`  
`S recon/engine/units/engine_jupiter/classbind.cpp::cb_FindClass 0x1571`  
`S recon/engine/units/engine_jupiter/classbind.cpp::cb_IsClassFlagSet 0x15a8`

### O02 · Object record parsing and scope

Allocate eligible script before properties. Fresh creation struct zeroed except unit scale and identity spin, OT_NORMAL, empty paths. Strings have u16 byte lengths excluding terminators. ReadString copies at most capacity minus one and consumes excess. Read u32 property count, then string name, u8 type, u32 flags (ignored), u16 payload length. Type 0 reads nested string via 600-byte temporary, copies at most length minus one. Otherwise consume raw bytes. Name copy limit 79. Prepend to current list. Exact strcmp returns last duplicate. Keep through add then free and null. Object length does not skip unknown classes or realign this pass. Stream errors checked after class string and after loop. The raw list controls which authored values scripts see.

**Strict evidence**  
`S recon/engine/DE/MiniServ/S_Object.cpp::LoadObjects 0x1f35a`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`  
`S recon/engine/DE/Shared/dstream.cpp::DStream::ReadString 0xa7bc`

### O03 · Typed and generic properties

Typed lookup returns NOTFOUND on missing or incompatible tag. String 0, vector 1 or color 2, real 3, flags 4 and long 6 cast stored float on request, bool 5 reads DBOOL, rotation 7 uses first three floats as Euler angles or calls ic_SetupEuler. Generic initializes identity/zero fields. String uses atof and three-float scanf, true/false ignoring case override numeric value, then restores text. Vector/color copies channels and formats three %f values. Scalar and bool populate %f, float, long and byte by cast. Rotation returns vector and quaternion. Unknown tag fails. Fractional values can therefore be usable even for integer reads.

**Strict evidence**  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropString 0x237e8`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropVector 0x23848`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropReal 0x2387e`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropFlags 0x238a1`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropBool 0x238c9`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropLongInt 0x238ec`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropRotation 0x23914`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropRotationEuler 0x2394f`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropGeneric 0x2397e`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::_SetNumProp 0x23b2f`  
`S recon/engine/DE/Shared/impl_common.cpp::ic_SetupEuler 0xfa37`

### O04 · Map object callback boundary

For each eligible row invoke MID_PRECREATE with creation struct and 1.0, ignore the return, then attempt add with invalid requested ID and reason 1.0. Successful add initializes extra data, assigns ID, sets up world-model transform and BSP membership, then sends MID_INITIALUPDATE with the same struct pointer and reason. A failed add does not abort subsequent rows. The next row can observe earlier successful objects. See lifecycle C05 for nested scope.

**Strict evidence**  
`S recon/engine/DE/MiniServ/S_Object.cpp::LoadObjects 0x1f35a`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`  
`S recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject 0x1aaab`

## Doors, lifts and other world models

### M01 · Which moving brush binds

Main index FFFF. Each submodel is read twice by rewinding to the same payload. WorldData +0 is mutable, +4 original. Both receive zero-based file index. Array stays file ordered but dl_AddHead prepends every submodel. w_FindWorldModel walks next from the head with strcmp on creation filename. Last exact duplicate wins. Main is excluded. Container delegates to the same setup. Missing name returns MISSINGWORLDMODEL before initial update. A door or lift can bind the wrong collision and visual geometry if order changes.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x5bab`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_FindWorldModel 0x7b28`  
`S recon/engine/units/managers/server_extradata.cpp::se_InitWorldModel 0x2022a`  
`S recon/engine/units/managers/server_extradata.cpp::se_InitContainer 0x20342`

### M02 · Initial pose, bounds and radius

On successful bind store world data and set the server owner on +0. The translation on +0 overrides authored Pos. Request half (max minus min) from +0 with push false and trivial reject true. Squared size change <0.0001 returns immediately. Otherwise compute length(dims)+0.5, set the box, retransform and relink. After ID assignment InitialWorldModelRotate sets transform, transforms all eight corners at position +/- original half-size, takes half the resulting AABB span, radius length(dims)+0.1 and its square, then box position +/- dims and retransform. These are conservative door, platform and volume bounds even when actual geometry is asymmetric. Non-strict matrix arithmetic in M03 applies.

**Strict evidence**  
`S recon/engine/units/managers/server_extradata.cpp::se_InitWorldModel 0x2022a`  
`S recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`  
`S recon/engine/DE/Shared/MoveObject.cpp::InitialWorldModelRotate 0x15eb3`  
`S recon/engine/DE/Shared/MoveObject.cpp::SetupWorldModelDims 0x15c6f`

### M03 · Regenerating moving geometry

For authored pivot T and current position P compute F=T+(P-T). Forward matrix is (translate(F) times R) times translate(-T). Back matrix is (translate(T) times transpose(R)) times translate(-F). No scale. Refresh matrices even with BOXPHYSICS, which skips geometry rewrite. Otherwise always transform from +4 into +0 in node center, point, plane, polygon center order. For each plane transform n*d as a point, n by 3x3, then dot to recompute distance. No cumulative vertex rotation. Non-strict arithmetic dependencies are detailed below. See movement for carrying and push resolution.

**Strict evidence**  
`S recon/engine/units/engine_avp2/de_objects.cpp::obj_SetupWorldModelTransform 0x838a`  
`S recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel 0x15c43`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel 0x7b5d`  
`C recon/engine/units/engine_avp2/de_objects.cpp::obj_SetupWorldModelTransform 0x1ce10`  
`C recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel 0x39940`

### M04 · Client model association

WorldModelExtraInit and ContainerExtraInit immediately succeed for local-from-server. Otherwise require current world and filename match, with MISSINGWORLDMODEL on failure. Container copies creation code after successful lookup. Client add handles pose and scale, computes radius, assigns client owner on +0 then initializes world rotation. Rendering and point queries must agree about the bound brush. See M03 for the non-strict client transform.

**Strict evidence**  
`C recon/engine/units/engine_avp2/setupobject.cpp::WorldModelExtraInit 0x58d70`  
`C recon/engine/units/engine_avp2/setupobject.cpp::ContainerExtraInit 0x58eb0`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_FindWorldModel 0x1c090`  
`C recon/engine/units/managers/ClientMgr.cpp::cm_AddObjectToClientWorld 0xfeb0`  
`C recon/engine/DE/Shared/MoveObject.cpp::InitialWorldModelRotate 0x39d50`

## Containers

### K01 · Point containers

For each point descend one main fast path, using side 1 only at distance >0. At each internal node scan server links forward until client or client links backward until server. For OT_CONTAINER with data require squared distance to object position strictly less than squared root radius from WorldData +0. Inverse-transform point and accept when ci_IsPointInsideBSP on +4 returns false. Append, set FLAG_INTERNAL2 and stop at capacity. Client guards missing world, null arguments and zero capacity, server loop checks capacity after writing. Use safe caller bounds. Ordering matters when water and other volumes overlap. See movement W03 and the offset note. Transformed boundaries inherit the non-strict M03 arithmetic.

**Strict evidence**  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPointContainers 0x25b5f`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::_RecurseAndFindContainers 0x25b85`  
`C recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPointContainers 0xab40`  
`C recon/engine/units/clientde_impl/clientde_impl.cpp::_RecurseAndFindContainers 0xab90`  
`S recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0xf351`  
`C recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0x28980`

### K02 · Container code and membership

At create copy the u16 container code. GetContainerCode fails on null or wrong type. Body and reverse membership queries enumerate existing container links in link order with zero output flags up to maximum. Member returns owner, owner returns other. Null returns zero. This is separate from point tests and PVS. Use movement W01-W02 and M07 for when movement creates or breaks links and applies volume physics.

**Strict evidence**  
`S recon/engine/units/objectmgr/objectmgr.cpp::ContainerInit 0x1a8ae`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetContainerCode 0x25a84`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectContainers 0x25aa6`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetContainedObjects 0x25b01`  
`S recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::PutObjectInContainer 0x28c79`  
`S recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::BreakContainerLinks 0x28c91`

## PVS traversal and server consumers

### V01 · Which objects enter the tree

On server status refresh remove if no world or optimizable. Optimization requires no SFX and either FORCEOPTIMIZEOBJECT or none of VISIBLE, SOLID, TOUCH_NOTIFY, RAYHIT, FORCECLIENTUPDATE, GOTHRUWORLD. Otherwise insert if unlinked. Reinsertion first unlinks old node. Descend front if d>radius, retaining current node at front IN. Go back if d< -radius, rejecting at back OUT. Straddling or touching remains here. Insert server just after head and client just before. This determines candidate membership, tie order and the server/client boundary.

**Strict evidence**  
`S recon/engine/DE/MiniServ/S_Object.cpp::sm_UpdateInBspStatus 0x1ed47`  
`S recon/engine/units/engine_avp2/de_objects.cpp::obj_AddNodeObjToBsp 0x8287`  
`S recon/engine/units/engine_avp2/de_objects.cpp::obj_FindMinimumNode 0x82fc`  
`S recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10`  
`C recon/engine/units/engine_avp2/de_objects.cpp::obj_AddNodeObjToBsp 0x1ccd0`  
`C recon/engine/units/engine_avp2/de_objects.cpp::obj_FindMinimumNode 0x1cd50`

### V02 · Unconditional bit walk

For a listed leaf start fast root with no candidates and bit index zero. Bits are LSB first. At a node collect local objects before reading any bits. Only a node carrying a leaf consumes its leaf bit. On set invoke leaf callback, then stamp and deliver unstamped candidates, clear the carried count. Next, only for real children (flag 8), read back bit, traverse that subtree if set, then read front bit and traverse if set. Carry unvisited spheres with d<radius to back and d> -radius to front. Tangency excluded here. Preserve parent candidates for front. The back subtree can consume many bits before the next front decision.

**Strict evidence**  
`S recon/engine/DE/Common/World/visit_pvs.cpp::VisitPVS 0x2b91f`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_VisitNode 0x2ba06`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_ReadVisBit 0x2bb31`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_ClipBack 0x2bb57`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_ClipFront 0x2bbd9`  
`D recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks 0x40860`  
`D recon/renderer/common/visit_pvs.cpp::r_WalkVisibleFastNode 0x40d20`

### V03 · Visit identity and limits

Server iteration requires world, increments shared u16 visit code once and binds main BSP. Wrap to zero becomes 1 after clearing object stamps across managers and types. Server collector walks next until no server data, client walks prev until server data. Stamps suppress duplicates across lists. Scratch is 5000 pointers. Clip returns zero candidates if destination plus input count reaches or exceeds end, including appended back copy when front exists. No safe general overflow promise. This can drop candidates in dense scenes.

**Strict evidence**  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_IterateVisList 0x284c9`  
`S recon/engine/units/objectmgr/objectmgr.cpp::om_IncFrameCode 0x1aed3`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::AddServerObjects 0x2b8cf`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::AddClientObjects 0x2b881`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_ClipBack 0x2bb57`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_ClipFront 0x2bbd9`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::pv_VisitNode 0x2ba06`

### V04 · Portal state and conditional PVS

Read portals in order with name, discarded dword, separate word at +4, center and half-dims. Runtime flags at +6 start zero, index at +8 is ordinal. First exact name wins. No world or unknown name errors. Mask set to bit 0, send ID 19 with u16 index and u8 flag only on change, then store. Entry sends nonzero states before preload. Client ignores absent world, rejects invalid index, else stores byte. Always walk list 0 regardless of portal ID. For each later list require portal bit 0 and callback approval, restart bit cursor with same visit code. Server default approves. Renderer requires at least one of eight center +/- dims corners strictly positive against each of six clip planes. Opening a portal can admit another room to simulation, replication and drawing. Embedded setter caveat below.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_FindPortal 0x7dcd`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPortalFlags 0x22ee0`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetPortalFlags 0x22f72`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SetPortalFlags 0x283b6`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b`  
`C recon/engine/units/engine_avp2/shellnet.cpp::OnPortalFlagsPacket 0x5bcb0`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::VisitPVS 0x2b91f`  
`S recon/engine/DE/Common/World/visit_pvs.cpp::DummyPortalTest 0x28de5`  
`D recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks 0x40860`  
`D recon/renderer/common/common_draw.cpp::r_IsPortalVisible 0x13310`

### V05 · No leaf versus no lists

VisitPVS itself on null leaf or zero lists iterates all fast nodes in array order with fresh candidate counts and object callbacks only, no leaf callback or normal stamping step. Ping and ordinary client replication skip the visit entirely for null leaf. Positional effects still pass null. A real leaf with no lists triggers the object fallback even when other leaves have lists. Renderer has its own global bypass in R01. Confusing empty with invisible can leave actors asleep in open space.

**Strict evidence**  
`S recon/engine/DE/Common/World/visit_pvs.cpp::VisitPVS 0x2b91f`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_PingObjectsFromObject 0x2830a`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendToVisibleClients 0x28536`  
`D recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks 0x40860`  
`D recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves 0x40720`  
`R recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves 0x24c00`

### V06 · When simulation sleeps and wakes

At active-object update, stop at inactive mask 0x38, skip out-of-world entries. Count down a positive timer (initialized from the creation period) by frame seconds only with AutoDeactivate enabled and main list byte size >0. At <=0 keep inactive-tick bits 0x18, set auto-inactive 0x20, relink and skip this full update. Otherwise PVS is no direct MID_UPDATE test. Setting period copies to timer, wakes auto-inactive and inserts missing BSP link if enabled. Explicit non-null PingObjects requires enabled switch, world and remembered observer-position leaf. Visit server objects with no observer exclusion. Positive period refreshes to period + current frame seconds, otherwise copy verbatim. Clear auto-inactive preserving inactive-tick bits. State change moves inactive to tail or active to head. ClearAutoDeactivate resets timers and wakes across server objects. Compiled switch starts at 0, configuration may change it. This governs AI and other timed actors out of view.

**Strict evidence**  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects 0x26845`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetDeactivationTime 0x24ea3`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_PingObjects 0x24f1a`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_PingObjectsFromObject 0x2830a`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ActivateObject 0x28367`  
`S recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectStateFlags 0x1f832`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ClearAutoDeactivate 0x2828c`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`

### V07 · Per-client object interest

At an eligible in-world client send process queued packets, find leaf at view position, clear prior sent-info bits, start empty sent list. PVS collector scans server prefix. Require in-world and unstamped, plus VISIBLE and (non-normal type or SFX), unless FORCECLIENTUPDATE bypasses these last visibility/type tests. That flag alone does not bypass PVS. Add each hit and eligible immediate attachment children, dedup by SENTINFO. Then force attachment parent or own object, valid sky IDs, and MID_GETFORCEUPDATEOBJECTS entries from that object (200 slots). Add unsent entries directly even without a view leaf. Then events, sound tracks, remove previously sent IDs now absent and rearm new-object flags for later reentry. A replica can vanish while its server object lives.

**Strict evidence**  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea`  
`S recon/engine/DE/MiniServ/s_client.cpp::AddVisibleObjects 0x1d12d`  
`S recon/engine/DE/MiniServ/s_client.cpp::VisibleObjectCallback 0x1c8a2`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_AddObjectChangeInfo 0x1c914`  
`S recon/engine/DE/MiniServ/s_client.cpp::WriteObjectRemoves 0x1cbfe`

### V08 · Positioned instant effects

SendSFXMessage sends message 18 via sm_SendToVisibleClients with false. No clients means no work. A sole local client is queued directly. Otherwise use effect position leaf, collect unstamped server objects with a client and queue for those clients. The stored only-if-visible boolean is unused by the send callback. V05 applies to a null source leaf. A flash across a sealed portal need not reach remote observers.

**Strict evidence**  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendSFXMessage 0x22324`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendToVisibleClients 0x28536`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectsWithClients 0x285db`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendClientInfo 0x28628`

### V09 · Sound is a separate pass

On each eligible send after events, iterate tracks independently of PVS. Skip removed tracks and those with sound data and time left <=0. For 3D or ambient reject only when BOTH client object and view distances squared are >= 4 times outerRadius squared. Equality at both fails. Other tracks bypass distance. Include surviving IDs in sent list, write changes only if changed and client not done. This controls replication range separately from mixer gain.

**Strict evidence**  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_SendSoundTracks 0x1d170`  
`S recon/engine/DE/MiniServ/s_client.cpp::WriteObjectRemoves 0x1cbfe`

## Rendering, grids and sky

### R01 · Frame visibility and bypass

Per view use PVS only with remembered leaf, main list byte size >0 and DrawWorld override clear. D3D otherwise traverses full draw BSP, collecting node objects and testing side 0 if any of five view points have d<=0, node polygon if eye d>0.001 and sphere passes, side 1 if any d>=0. Scan all leaf grid lists too. Software bypass visits all fast objects and explicitly tags all leaves. In PVS mode a selected leaf with zero lists gets V05 object-only behavior. Geometry outside the selected set can disappear even inside the frustum.

**Strict evidence**  
`D recon/renderer/common/common_draw.cpp::r_InitFrame 0x135c0`  
`D recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves 0x40720`  
`D recon/renderer/common/world_visibility.cpp::r_VLTagPolies 0x40340`  
`D recon/renderer/common/world_visibility.cpp::r_DrawBspPrepass 0x3f820`  
`D recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks 0x40860`  
`R recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves 0x24c00`  
`R recon/renderer/common/world_visibility.cpp::r_VLTagPolies 0x24980`  
`R recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks 0x27c20`

### R02 · Leaf tags and final surface tests

Leaf callback stamps before six-plane sphere test. Start mask 0x3F, reject d< -r, clear plane bit for d>r. On accepted leaves, repeated polygons OR masks, first visit stamps and routes flag 0x10 to sky unless DrawFlat. D3D draws sky before its ordinary queue. Ordinary queue skips eye distance <=0.01 to surface, retests masked sphere planes, skips flag 4 and dispatches textured 0x80 lightmap before 0x8000 panning sky before Gouraud, else flat. Alternate root pass uses >0.001 and excludes 0x14. Software sets far clip plane using leaf +0x28 as float distance or 65000 when zero, walks nearer side first, draws stamped face only for eye d>0.001, then far side. These strict thresholds control grazing faces and sky edges.

**Strict evidence**  
`D recon/renderer/common/world_visibility.cpp::r_TagLeafObjects 0x3f490`  
`D recon/renderer/common/world_visibility.cpp::r_VLTagPolies 0x40340`  
`D recon/renderer/common/world_visibility.cpp::r_DrawWorldRoot 0x3fdd0`  
`R recon/renderer/common/world_visibility.cpp::r_TagLeafObjects 0x24840`  
`R recon/renderer/common/world_visibility.cpp::r_VLTagPolies 0x24980`  
`R recon/renderer/common/world_visibility.cpp::r_DrawBSP 0x24aa0`

### R03 · Object callbacks and grids

Walk client suffix backwards. Require visible bit 1, fresh frame, handler and no SKYOBJECT 0x1000. Software also rejects HARDWAREONLY 0x400. D3D excludes type 7 here. Successful object callback processes object then visible fresh immediate children and stamps them. Leaf sphere rejection alone does not cancel the walk's object callbacks. D3D collects visible grids from accepted leaf links once. Client grid insertion transforms eight corners at half width, Y +/-127, half height. Descend full tree by strict positive sides, split both back then front if mixed, link and stop at first leaf on each path. This controls water sheets and attached visuals at room boundaries.

**Strict evidence**  
`D recon/renderer/common/world_visibility.cpp::r_CollectLeafObjects 0x3f3f0`  
`D recon/renderer/common/world_visibility.cpp::r_ProcessObjectAttachments 0x3f370`  
`D recon/renderer/common/world_visibility.cpp::r_TagLeafObjects 0x3f490`  
`R recon/renderer/common/world_visibility.cpp::r_CollectLeafObjects 0x24790`  
`D recon/renderer/common/visit_pvs.cpp::r_WalkVisibleFastNode 0x40d20`  
`C recon/engine/units/engine_avp2/de_objects.cpp::obj_AddNodeObjToBsp 0x1ccd0`  
`C recon/engine/units/engine_avp2/de_objects.cpp::obj_AddPolyGridToLeaves 0x1c9d0`  
`C recon/engine/units/engine_avp2/de_objects.cpp::obj_RecurseAndAddObjectToLeaves 0x1c840`

### R04 · Sky slot state

Sky definition copies and marks clients dirty. Add rejects null and slots >=30. Already INSKY succeeds without moving. Otherwise set membership and overwrite slot without clearing displaced object's bit. Removal clears membership and first matching ID. Send reliable 17 on entry after fog and after dirty updates, raw definition plus u16 count 30 and u16 IDs. Client rejects counts above 30, fills IDs with FFFF then reads slots. Each frame resolve and compact existing objects in slot order. Registration controls sky order and force updates.

**Strict evidence**  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetSkyDef 0x24018`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_AddObjectToSky 0x24040`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_SetSendSkyDef 0x1d422`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_TellClientAboutSky 0x1d446`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_RemoveObjectFromSky 0x1d4d1`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld 0x1ccea`  
`C recon/engine/units/engine_avp2/shellnet.cpp::OnSkyDef 0x5ba30`  
`C recon/engine/units/managers/ClientMgr.cpp::cm_Render 0xfb40`

### R05 · Sky view and visible window

Draw mode 1 maps eye fractions in main BSP raw bounds at +0xE0 into SkyDef view min/max without clamping. Other modes use midpoint. D3D requires DrawSky, positive scene sky count and clipped sky polygon extent greater than 0.9 pixels on both axes. Transform base vertices to view, clip mask 0x3F, project, union screen bounds. Map viewport fractions back into view window, invert Y, use subwindow midpoint, half-sizes, COP.z 1, near 0.01, scene far, scene rotation and uniform SkyScale. This sky opening is distinct from a named PVS portal.

**Strict evidence**  
`D recon/renderer/common/common_draw.cpp::r_SetupSkyStuff 0x13240`  
`D recon/renderer/d3d/d3d_sky.cpp::r_AddSkyPoly 0x2cd60`  
`D recon/renderer/d3d/d3d_sky.cpp::r_CalcSkyExtents 0x2ce30`  
`D recon/renderer/d3d/d3d_sky.cpp::r_DrawSky 0x2e280`  
`D recon/renderer/common/world_visibility.cpp::r_VLTagPolies 0x40340`

## Lightmaps, lighting data and surface effects

### T01 · Client lightmap ownership and decode

Bind only when renderer initialized and context absent. With a stream read main then each submodel +4 in file order. Seek stored absolute client position, read one u32, one XYZ lightmap origin per polygon, then u32 allocation size. Only surfaces with bit 0x80 consume u8 width, u8 height and 2*w*h bytes in polygon order. Keep both header bytes. BSP lightmapped if either dimension nonzero anywhere. Stream error calls free and returns error. Bind still attempts context creation, whose failure fails binding. Unbind frees before context delete. Free helper clears main and submodel +0 pointers, an observed asymmetry with +4 reads. Missing or misplaced data changes baked lighting.

**Strict evidence**  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::BindWorlds 0x115a0`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_ReadLightmapData 0x1be20`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_ReadClientData 0x1be90`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::UnbindWorlds 0x11620`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_FreeLightmapData 0x1c010`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_FreeWorldLightmapData 0x1bfd0`

### T02 · Lightmap placement and coordinates

At D3D page-in clear paging tags. If main total list count >0, visit from every leaf using the PVS walker and assign each visited leaf's polygons until assignment failure returns from that callback. Otherwise iterate all main polygons directly. Then process original submodels in linked order. Direct-loop failures free pages and fail. In the world UV helpers compute each axis as (dot(point minus stored polygon origin, surface LM vector 0 or 1)*0.05+0.5) times UV scale. This half-texel origin matters at seams.

**Strict evidence**  
`D recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_PageInLightmaps 0x36c30`  
`D recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignLeafLightmaps 0x36be0`  
`D recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignWorldPolyLightmap 0x37050`  
`D recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks 0x40860`  
`D recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::d3d_BuildWorldLightmapVertex 0x37760`  
`D recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::d3d_UpdateWorldLightmapUVs 0x37830`

### T03 · Light and fog initialization order

After footer parse first case-insensitive AmbientLight command with at least four tokens. Default black, atof three components and clamp 0..255. Build main fast nodes, then RGB light table, scan light records, then fog. Both grids use main box expanded 300 each face. Light samples start at expanded min, spacing LightTableRes (compiled 350), dimensions trunc(span * reciprocal)+1, replace zero by one. Fill ambient bytes. Index x+y*nx+z*nx*ny. Fog uses trunc(span/400)+1 and bytes initialized to 255. Final progress callback and stream check precede publishing world. This initial state exists even without creating runtime map objects.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld 0x5bab`  
`S recon/engine/units/parse_world_info/parse_world_info.cpp::ParseAmbientLight 0x1b322`  
`S recon/engine/units/engine_avp2/conparse.cpp::ConParse::ParseFind 0x4640`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_SetupFastNodes 0x78d4`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_CreateLightTable 0x723c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_InitLightTableFromLightObjects 0x73b1`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_InitFogTable 0x7152`

### T04 · Surface effect lifetime

During each BSP surface read, indicator exactly 1 consumes name and parameter string. Look up registered name ignoring case, parse arguments and run init. Prepend only non-null instances. Dedicated server request has no registry. In active client update after object update and before PostUpdate, walk instances and on result exactly 1 regenerate UVs along the surface index chain through FFFF. Destroy calls TermEffect for each instance. Offscreen surfaces still advance. Main and both submodel reads can initialize effects.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x5f3c`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_FindEffect 0x7129`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp 0x19a20`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_FindEffect 0x1b040`  
`C recon/engine/units/engine_avp2/effects.cpp::ee_InitSurfaceEffects 0x23120`  
`C recon/engine/units/managers/C_Util.cpp::cm_AddSurfaceEffect 0x1d20`  
`S recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::LoadWorld 0x26fcc`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::cs_UpdateSurfaceEffects 0x10c10`  
`C recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update 0x109b0`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_GenerateTextureCoordinates 0x1c410`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_TermSurfaceEffects 0x1c050`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_DestroyWorld 0x1bcc0`

### T05 · Pan, Warble and Rotate

Cache original axes. Pan reads up to two speeds with atof, offsets += frame seconds times speeds, O=original O + (P*u + Q*v). Warble and Rotate optionally choose origin if bounds lookup succeeds, C for center or B per axis for min and otherwise max, ignoring case. Warble uses arguments 1 and 2 as rates, phases begin 0 and 0.5. Scale original P by cos(phase0)+1.2 and Q by sin(phase1)+1.3. Rotate takes argument 1 and axis P cross Q. Non-strict Rotate_Update accumulates angle by frame seconds times rate and rotates original axes. Visible motion depends on active client time.

**Strict evidence**  
`C recon/engine/units/engine_avp2/effects.cpp::se_CreateData 0x22af0`  
`C recon/engine/units/engine_avp2/effects.cpp::InitPan 0x22aa0`  
`C recon/engine/units/engine_avp2/effects.cpp::Pan_Update 0x22c50`  
`C recon/engine/units/engine_avp2/effects.cpp::Warble_Init 0x23000`  
`C recon/engine/units/engine_avp2/effects.cpp::Warble_Update 0x23060`  
`C recon/engine/units/engine_avp2/effects.cpp::Rotate_Init 0x22d40`  
`C recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetSurfaceBounds 0x6670`

### T06 · Static light records and falloff

On fresh geometry rewind to object section. Exact Light, DirLight and ObjectLight only, skip others by declared row length. Reset color black, radius 0 and LightObjects true per light. Read case-sensitive real LightRadius, color LightColor or InnerColor (last wins), vector Pos and bool LightObjects. Pos is not reset for malformed rows. Payload >100 seeks row end without terminating the property loop. After properties, enabled lights affect clamped inclusive cell ranges from trunc((position +/- radius - min)*inverse spacing). For d squared strictly below radius squared add color*(1-sqrt(d squared)/radius), clamp each channel 0..255 and truncate to byte after each light. No directional cone, BrightScale or occlusion in this table. This changes brightness across walls and near spotlights.

**Strict evidence**  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_InitLightTableFromLightObjects 0x73b1`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_LightLightTable 0x763f`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_InitLightTableFromLightObjects 0x1b380`  
`C recon/engine/DE/Common/World/de_mainworld.cpp::w_LightLightTable 0x1b780`

### T07 · Gameplay point shade

On GetPointShade use (point minus lookup start)*inverse spacing. Truncate and clamp base indices to [0,dim-1] but derive fractions from original coordinates minus floor. Fetch eight adjacent cells by flat offsets. Interpolate Y then X then Z and cast channels to bytes before returning RGB floats in 0..255. No additional neighbor clamp is visible. Server helper returns false without world. Client invalid pointers fail and absent world returns NOTINWORLD. This is a queryable shade independent of rendered model lighting.

**Strict evidence**  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPointShade 0x211c6`  
`S recon/engine/DE/MiniServ/serverde_impl.cpp::w_DoLightLookup 0x2121d`  
`C recon/engine/units/clientde_impl/clientde_impl.cpp::ClientCommonLT::GetPointShade 0x5570`  
`C recon/engine/units/clientde_impl/clientde_impl.cpp::w_DoLightLookup 0x5650`

### T08 · Fog light messages

At client preload, after portal and preload data but before sky, send reliable ID 20 for each OT_LIGHT carrying FLAG_FOGLIGHT, XYZ and radius as floats. Client consumes values even without world. For each fog sample strictly inside radius subtract byte(distance/radius*255), saturating at zero. Center subtracts zero. Contributions accumulate. After every message resample every main polygon base vertex trilinearly Y then X then Z at spacing 400 and store byte. This modifies vertex fog independently of ordinary dynamic lights.

**Strict evidence**  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_UpdatePuttingInWorld 0x1b46b`  
`S recon/engine/DE/MiniServ/s_client.cpp::sm_TellClientAboutFogLights 0x1b6f1`  
`C recon/engine/units/engine_avp2/shellnet.cpp::OnFogLightPacket 0x5be40`  
`C recon/engine/units/engine_avp2/shellnet.cpp::RelightWorldPoints 0x5c0d0`  
`S recon/engine/DE/Common/World/de_mainworld.cpp::w_InitFogTable 0x7152`

## OpenBlood2 divergences

46 rules cover 32 divergent implementations, 8 missing behaviors and 6 equivalent behaviors. Ranks estimate player-visible impact across single-player and multiplayer. High ranks affect simulation, brush identity or entire visible sets. Medium ranks affect particular scenes, transitions or consumers. Low ranks primarily concern compatibility edges. A missing behavior can have related code at the listed site. Equivalent applies to the stated scope on supported inputs. All paths here are relative to D:/Prog/OpenBlood2.

### High impact

**#1 · V06 · When simulation sleeps and wakes · divergent**  
`src/game/server_activation.cpp::ServerAdapter::SetDeactivationTime` · `src/game/server_activation.cpp::ServerAdapter::PingObjects` · `src/engine/objects.cpp::Objects::advance`  
Positive period enables expiry by absolute deadline regardless of global switch or list bytes. Ping excludes observer, restricts candidates and resets to now plus period. Port PreUpdateObjects, sm_PingObjectsFromObject and sm_ActivateObject with remaining seconds, proper masks and frame compensation. Avoid expiring actors on maps without visibility data.

**#2 · V04 · Portal state and conditional PVS · missing**  
`src/engine/world.cpp::bsp` · `src/engine/visibility.cpp::WorldVisibility::build` · `src/engine/visibility.cpp::WorldVisibility::query` · `src/game/original/Door.cpp::Door::Move` · `src/game/original/Door.cpp::Door::SetClosed`  
Discards portal records, retains only first list for query. Door tracks portal_open locally on opening movement and closing completion. Store named portal state, call sm_SetPortalFlags equivalent at those transitions, replicate by ordinal and union eligible lists through VisitPVS with renderer-only r_IsPortalVisible.

**#3 · M01 · Which moving brush binds · divergent**  
`src/engine/objects.cpp::Objects::create_object` · `src/game/original/Door.cpp::Door::ReadProp` · `src/engine/sky.cpp::SkyState::add`  
Door copies name into filename. Binding scans from models[0] including root, accepts case variants and keeps first. Search submodels in reverse by exact bytes as w_FindWorldModel does. Translate native index i to vector i+1, and use that single identity for presentation, collision and save.

**#4 · R01 · Frame visibility and bypass · missing**  
`src/engine/world_renderer.cpp::WorldRenderer::validate` · `src/engine/world_view.cpp::WorldMesh::build` · `src/client/world_view.cpp::world_draws`  
Frustum tests whole draw ranges, with static polygons grouped by material. No retained PVS leaf-to-face pass. Implement B02 then port r_TagVisibleLeaves, r_VLTagPolies and r_DrawBspPrepass before batching. Keep an explicit bypass for absent global data and locked-view diagnostics.

**#5 · K01 · Point containers · divergent**  
`src/game/server_containers.cpp::ServerAdapter::GetPointContainerCode` · `src/game/server_containers.cpp::ServerAdapter::GetContainers` · `src/engine/container.cpp::ContainerShape::contains`  
Object-slot scan and convex planes with 0.001 tolerance or triangle boundary/solid-angle test can choose a different first volume. Port _RecurseAndFindContainers with the B06 split, root-radius rejection and matching traversal order. Apply hidden/visible policy after selecting the volume.

**#6 · V07 · Per-client object interest · missing**  
`src/game/client_replication.cpp::capture_client_objects` · `src/server/session.cpp::ServerSession::snapshot` · `src/net/world_snapshot.cpp::snapshot_values`  
Captures all alive records and copies the frame for each recipient. Port AddVisibleObjects and VisibleObjectCallback before per-recipient snapshotting, then the separate force pass and WriteObjectRemoves semantics. Preserve authoritative simulation and collision data. See servernet for transport.

**#7 · M02 · Initial pose, bounds and radius · divergent**  
`src/engine/objects.cpp::Objects::create_object` · `src/engine/container.cpp::ContainerShape::build` · `src/game/server_activation.cpp::ServerAdapter::PingObjects`  
Uses translation but takes bounds of rotated mesh points and uniformly adds 0.5 to activation radii. Port SetupWorldModelDims on the authored box, retain distinct object sphere and brush root sphere. Verify a tilted, off-center elevator.

**#8 · V05 · No leaf versus no lists · divergent**  
`src/engine/visibility.cpp::WorldVisibility::build` · `src/engine/visibility.cpp::WorldVisibility::query` · `src/game/server_activation.cpp::ServerAdapter::PingObjects`  
Leaf with zero lists returns success and all false. With no global lists build exits early and PingObjects tries four center/top rays. Implement the object-only fallback for an actual visit, retain the null guards per caller and remove replacement rays from native activation.

**#9 · T01 · Client lightmap ownership and decode · divergent**  
`src/engine/world.cpp::bsp` · `src/engine/world.cpp::read_lightmaps` · `src/engine/world_view.cpp::WorldMesh::build`  
Scans the tail for a unique exact-size suffix, checks extents in steps of 20 and can silently omit pages. Port w_ReadClientData offset parsing with checked size and per-polygon origins, retain lifetime explicitly and avoid reproducing leaks.

**#10 · B02 · Leaf polygon ownership and bounds · missing**  
`src/engine/world.cpp::bsp` · `src/engine/world_view.cpp::WorldMesh::build`  
Skips count times four plus four, losing polygon membership and leaf range. Mesh batches cannot recover shared membership reliably. Retain the indices, resolve after nodes and port w_CalcBoundingSpheres and w_BuildSurfacePolyLists with guards for empty input.

### Medium impact

**#11 · T06 · Static light records and falloff · divergent**  
`src/engine/world_lights.cpp::world_static_lights` · `src/engine/world_lights.cpp::static_light_at` · `src/app/model_lighting.cpp::ModelLighting::sample`  
Uses class-specific color, BrightScale, cone and optional occlusion at sample time. Port w_InitLightTableFromLightObjects and w_LightLightTable for the compatibility grid in file order. Reject malformed payloads safely.

**#12 · M03 · Regenerating moving geometry · divergent**  
`src/engine/container.cpp::ContainerShape::transform` · `src/game/server_rotation.cpp::ServerAdapter::RotateWorldModel` · `src/engine/objects.cpp::Objects::create_object`  
Builds rotated triangle shapes and poses relative to stored basis. Preserve original BSP and update a mutable instance from it via obj_SetupWorldModelTransform and w_TransformWorldModel, including the box-only branch and native arithmetic.

**#13 · K02 · Container code and membership · divergent**  
`src/game/server_containers.cpp::ServerAdapter::GetContainers` · `src/game/server_containers.cpp::ServerAdapter::affect_containers` · `src/engine/container.cpp::ContainerShape::overlaps`  
Recomputes overlaps by center or stationary sweep for each scan. Maintain ordered links using PutObjectInContainer and BreakContainerLinks, expose the stored code and both native enumeration directions.

**#14 · O04 · Map object callback boundary · divergent**  
`src/game/session.cpp::GameSession::load_request` · `src/engine/objects.cpp::Objects::create_object`  
Preserves row order but rejects false PRECREATE, passes nullptr to initial update and adds per-resource and invalid-position exceptions. Implement the LoadObjects-specific path, retaining state validation and per-row failure isolation.

**#15 · R03 · Object callbacks and grids · missing**  
`src/game/client_replication.cpp::capture_client_objects` · `src/client/world_view.cpp::world_draws` · `src/engine/world_renderer.cpp::WorldRenderer::validate`  
Publishes active grids and builds draw ranges without these links. Port obj_AddPolyGridToLeaves, r_CollectLeafObjects and r_ProcessObjectAttachments. Keep leaf acceptance distinct from object acceptance.

**#16 · T07 · Gameplay point shade · missing**  
`src/client/flashlight.cpp::CFlashlightFX::Update` · `src/app/model_lighting.cpp::ModelLighting::sample`  
Flashlight uses a missing-shade minimum of 132/255. Direct model lighting supplies no equivalent gameplay query. Port w_DoLightLookup on T06 with safe padding for edge neighbors and expose both GetPointShade paths.

**#17 · V01 · Which objects enter the tree · divergent**  
`src/engine/visibility.cpp::WorldVisibility::attach` · `src/game/server_activation.cpp::ServerAdapter::PingObjects`  
Sphere comparisons agree, but rebuilds lists from filtered activation snapshots with no persistent server/client partition or optimization predicate. Port sm_UpdateInBspStatus and obj_AddNodeObjToBsp at creation and relink events.

**#18 · T02 · Lightmap placement and coordinates · divergent**  
`src/engine/world_view.cpp::lightmap_origin` · `src/engine/world_view.cpp::WorldMesh::build`  
Fits origin from projected extrema and polygon dimensions, then adds atlas gutter and half texel. Keep atlas backend, use the stored vector and d3d_UpdateWorldLightmapUVs formula. Compare page membership with d3d_PageInLightmaps.

**#19 · V09 · Sound is a separate pass · divergent**  
`src/server/audio.cpp::ServerSession::capture_audio` · `src/server/audio.cpp::ServerSession::queue_audio` · `src/game/local_audio.cpp::GameSession::publish_client_audio`  
Likewise no PVS, but network starts and ends are queued by audio readiness and private owner, with no recurring two-position range selection. Port sm_SendSoundTracks membership on each eligible update, handling range exit and reentry independently of source visibility.

**#20 · R05 · Sky view and visible window · divergent**  
`src/engine/sky_projection.cpp::sky_view_position` · `src/client/world_view.cpp::client_sky_draws` · `src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/world_renderer.cpp::WorldRenderer::encode`  
Uses raw footer bounds for the fraction, then draws sky objects with dedicated projection and suppresses sky faces when sky exists. Port r_SetupSkyStuff using main model bounds and r_CalcSkyExtents/r_DrawSky for the projected window.

**#21 · L04 · Three coordinate ranges · divergent**  
`src/engine/objects.cpp::Objects::advance` · `src/game/server_physics.cpp::ServerAdapter::outside_world` · `src/engine/world.cpp::read_world`  
advance checks raw footer bounds every step. outside_world uses footer plus 100. Keep main raw, main padded and footer padded separately. Port the UpdateObject check at the movement boundary. See movement and servernet for the rest.

**#22 · V08 · Positioned instant effects · divergent**  
`src/server/effects.cpp::ServerSession::capture_effect`  
Queues to all players with effects started subject to budgets. Port sm_SendToVisibleClients with effect origin and client-bearing objects before recipient sequencing. Keep single-local shortcut.

**#23 · R02 · Leaf tags and final surface tests · divergent**  
`src/engine/world_view.cpp::WorldMesh::build` · `src/engine/world_renderer.cpp::WorldPipelines::prepare` · `src/engine/world_renderer.cpp::WorldRenderer::encode`  
Skips flag 4 but ordinary pipelines use no face culling and draw batched ranges. Port r_TagLeafObjects and queue-side r_VLTagPolies mask merging and plane tests. Preserve software differences only for that target.

**#24 · T08 · Fog light messages · missing**  
`src/game/local_effects.cpp::LocalEffects::publish` · `src/client/effect_snapshot.cpp::append_runtime_effects`  
Counts unsupported fog lights. Port sm_TellClientAboutFogLights, OnFogLightPacket and RelightWorldPoints with explicit sample bounds. Test center, just inside radius and overlapping lights.

**#25 · O02 · Object record parsing and scope · divergent**  
`src/engine/world.cpp::read_world` · `src/engine/world.cpp::property` · `src/engine/formats/reader.h::Reader::string` · `src/engine/objects.cpp::Objects::validate_properties` · `src/engine/objects.cpp::Objects::property`  
Bounded rows and strict schemas reject duplicate names ignoring case, unknown tags and extra bytes. Defaults and case-insensitive property maps can expose absent values. Retain the safe reader, add an ordered raw view and port _FindProp lookup through the world callbacks. See lifecycle C05.

**#26 · O01 · Which classes run · divergent**  
`src/game/session.cpp::GameSession::load_request` · `src/game/world_preparation.cpp::editor_only_world_class` · `src/engine/objects.cpp::Objects::find_class`  
Hardcoded editor and absent class lists, CaseLess class registry and SaveSupport-based restore filtering approximate this. Carry direct class flags, use exact lookup and walk parents for ALWAYSLOAD via cb_IsClassFlagSet.

**#27 · L01 · Server entry and geometry reuse · divergent**  
`src/game/session.cpp::GameSession::load_request` · `src/game/world_preparation.cpp::prepare_world`  
Prepares normalized worlds/ or expansion worlds_ao/ paths and builds collision and visibility before unload, then installs the world before PreStartWorld. No matching same-name reuse switch. Port DoStartWorld and DoEndWorld ordering with an explicit geometry owner. Keep safe file validation. See servernet W03 and W06.

**#28 · M04 · Client model association · divergent**  
`src/game/client_replication.cpp::capture_collision_values` · `src/game/client_replication.cpp::capture_client_objects` · `src/client/world_view.cpp::world_draws`  
Publishes shape state and model index without an equivalent BSP owner link. Carry the M01 index and pivot through both paths and initialize client ownership and inverse matrix as in WorldModelExtraInit and cm_AddObjectToClientWorld.

**#29 · O03 · Typed and generic properties · divergent**  
`src/engine/world.cpp::property` · `src/engine/objects.cpp::generic_property` · `src/engine/objects.cpp::Objects::create_object`  
Decoder demands integral in-range floats for flags/long and byte 0 or 1 for bool. Schema variants merge tags and convert before use. Preserve raw tag and float, convert only at si_GetProp* call sites. Keep finite and size guards.

**#30 · L05 · Publication and run boundary · divergent**  
`src/game/session.cpp::GameSession::load_request` · `src/game/world_preparation.cpp::prepare_world`  
Staged world is already installed while rows are created. Finishes removals, handles NPC overlap and optional restore before PostStartWorld. No equivalent special object and independent run boundary in this path. Port CreateTheWorldObject and DoRunWorld around existing shell calls. See lifecycle C06.

### Low impact

**#31 · L06 · Client load and ownership · divergent**  
`src/client/network_client.cpp::NetworkClient::receive` · `src/game/session.cpp::GameSession::load_request`  
Remote offer clears state, reads geometry, begins receiver and signals ready before baseline. Local session publishes values from prepared geometry. Preserve shared vs owned lifetimes and put the binding and enter barrier from DoLoadWorld before presentation. See servernet W03.

**#32 · B06 · Point status versus leaf · missing**  
`src/engine/visibility.cpp::WorldVisibility::find_leaf` · `src/engine/container.cpp::ContainerShape::contains`  
No matching general point-status walk in these paths. Port ci_IsPointInsideBSP as a separate strict-positive query and reuse for container local points.

**#33 · T05 · Pan, Warble and Rotate · divergent**  
`src/engine/world_view.cpp::world_surface_effect` · `src/engine/world_view.cpp::world_texture_offset`  
Supports Pan, rejects extra parameters and unsupported effects. Port InitPan, Pan_Update, Warble_Init and Warble_Update. Reproduce Rotate_Update with the precision caveat below.

**#34 · T04 · Surface effect lifetime · divergent**  
`src/engine/world.cpp::bsp` · `src/engine/world_view.cpp::world_surface_effect` · `src/engine/world_view.cpp::world_texture_offset`  
Stores descriptors and computes Pan rates from time without general instance callbacks. Port w_FindEffect and cs_UpdateSurfaceEffects with per-surface state and cleanup on world destruction.

**#35 · L07 · Client texture binding · divergent**  
`src/engine/world_view.cpp::WorldMesh::build` · `src/engine/world_view.cpp::world_material_frame`  
Uses extension-based sprite selection, frame tables and magenta on material error. Port SetWorldBspTexturePointers flag selection and fallback and retain identifier-sensitive cache behavior.

**#36 · T03 · Light and fog initialization order · divergent**  
`src/app/model_lighting.cpp::world_info_ambient` · `src/app/model_lighting.cpp::ModelLighting::build` · `src/engine/light_grid.cpp::build_light_grid`  
Requires exact AmbientLight case in semicolon records, rejects out-of-range values and builds a light-candidate grid over light extents. Port ParseAmbientLight, w_CreateLightTable and w_InitFogTable with separate fixed origins and spacings. Keep the candidate grid for independent effects.

**#37 · B03 · Node and block records · divergent**  
`src/engine/world.cpp::bsp`  
Keeps split indices but skips node sphere, block payload and axial classification, and skips block/root reading with zero nodes. Preserve sphere and type, consume valid block/root records, keep stronger index validation. Block payload use beyond loading is unproven here.

**#38 · L02 · DAT header and stream contract · divergent**  
`src/engine/world.cpp::read_world` · `src/engine/world.cpp::read_world_info`  
Same v56 header, but caps file at 128 MiB and info at 65536, enforces ordered offsets, parses the entire object section first and requires an exact 24-byte footer. Match seek order and bounded info semantics on valid data. Keep allocation limits and safe zero-capacity handling.

**#39 · R04 · Sky slot state · divergent**  
`src/engine/sky.cpp::SkyState::add` · `src/engine/sky.cpp::SkyState::validate` · `src/game/client_replication.cpp::capture_client_objects` · `src/client/world_view.cpp::client_sky_draws`  
Matches 30 slots, displaced membership and duplicate handling. Restricts registration to bound world models and sprites and snapshots slot state. Port si_AddObjectToSky acceptance separately from renderer support and propagate dirty changes to the force pass.

**#40 · V03 · Visit identity and limits · divergent**  
`src/engine/visibility.cpp::WorldVisibility::walk` · `src/engine/visibility.cpp::WorldVisibility::query`  
Fresh bool vector and pool limit 2^22 instead of native clipping threshold. Share one seen set across lists and simulate the clip budget with checked storage. Avoid copying unchecked writes.

### Equivalent within scope

**L03 · Geometry record framing · equivalent**  
`src/engine/world.cpp::read_world` · `src/engine/world.cpp::bsp`  
Equivalent framing on supported files. Bounded subreaders consume the next offsets and retain raw bounds and translation. Preserve these offsets when implementing B02 and T01. Client position is currently read and discarded.

**B01 · Base vertex and surface streams · equivalent**  
`src/engine/world.cpp::bsp` · `src/engine/world_view.cpp::WorldMesh::build`  
Same ordinary UV projection normalized by image size and equivalent logical RGB. Preserve the base/extra distinction. The unused third lightmap vector is skipped and effect handling is covered in T04.

**B04 · Leaf list storage · equivalent**  
`src/engine/world.cpp::bsp`  
Equivalent for valid references including copying prior descriptors and leaving forward counts zero. Preserve list order and the full count in the consumer.

**B05 · Fast tree topology · equivalent**  
`src/engine/visibility.cpp::WorldVisibility::build`  
Equivalent real-node topology for valid trees with lists. Pending stack visits back first, treating absent children according to side. Keep cycle and bounds checks. Lack of a tree without lists is covered by V05.

**B07 · Visibility leaf selection · equivalent**  
`src/engine/visibility.cpp::WorldVisibility::find_leaf`  
Equivalent selection for finite ordinary points with an available tree, using UINT32_MAX for null. Double distance and a step bound differ at precision or malformed edges. Preserve native comparison and float rounding in boundary tests. Renderer wiring is R01.

**V02 · Unconditional bit walk · equivalent**  
`src/engine/visibility.cpp::WorldVisibility::walk` · `src/engine/visibility.cpp::WorldVisibility::attach`  
Equivalent base-list sphere set for ordinary finite inputs within both budgets. Seen bits suppress repeated delivery, including inherited entries. Reuse this walk with explicit leaf and object callbacks.

## Suggested regression cases

These are proposed checks for the port. No fixture was executed.

| Fixture | Expected original result | Rules |
|---|---|---|
| A node with different leaves on each side, d = -0.0001, 0 and a small positive value | Visibility chooses side 1 at all three. Point status chooses 0, 0, 1. A deeper null leaf keeps the earlier leaf. | B06–B07 |
| A valid leaf with zero lists, another with lists, and a point with no leaf | First visits linked objects only. Null skips ping and ordinary replication but still permits the forced set. | V05–V07 |
| Portal list 0 and list 1 share one object. Portal box lies entirely on or behind a clip plane. | Flag 2 closes, 3 opens. Open list 1 runs on the server and fails the renderer portal test. Shared object receives one callback per stamped visit. | V02–V04 |
| Timer 1.0, frame 0.1, ping before countdown | Enabled and mapped gives 1.1 at ping and approximately 1.0 after countdown. Switch off or zero global list bytes prevents expiry. | V06 |
| Root, DoorA, doora, DoorA with visibly different pivots | Exact DoorA binds native model 2, vector element 3. DOORA misses. No main-world fallback. | M01–M02 |
| Point exactly on container sphere, then slightly inside with local terminal OUT | Equality fails broad phase. Second point qualifies if container is linked on path. | K01 |
| Both listener positions exactly two outer radii away, then only view closer | Ambient/3D track excluded first, included second even through a closed portal. | V09 |
| A 2 by 3 lightmap with non-fitted stored origin | Consume two dimension bytes then twelve payload bytes. At stored origin both unscaled UVs are 0.5. | T01–T02 |
| Fog sample at source and halfway to radius, initially 255 | One message leaves center at 255 and halfway at 128. Second leaves halfway at 1. | T08 |
