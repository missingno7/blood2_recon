# Client visual objects in Blood II

**45 rules · 30 divergent · 11 missing · 4 equivalent within their stated scope**

For the first compatibility pass, restore the original transparency queues (V04), flagged sprite draws (S05), view projection (C02), lightmapped falloff (L04) and particle update eligibility (P04). Each changes whether an effect appears, where it appears or what covers it. The [comparison](#openblood2-divergences) ranks all 45 rules and names the port targets. The companion [TSV](divergences.tsv) uses the same IDs and order.

## Evidence notes

- The baseline is the shipping client and D3D renderer. C, D and S denote `Client.exe`, `d3d.ren` and `soft.ren`. Addresses are hexadecimal RVAs within those images. Every inline evidence entry below has an `EXACT_MATCH` row in the corresponding `recon/state/<image>.tsv`. V07 covers the software queue differences only. SDK variants are outside this comparison.
- A citation gives the translation unit and the enclosing matched function. For example, the billboard helper belongs to `r_DrawSprite`. Names including `ours_`, internal field names and explanations of visible impact are reconstruction labels or interpretations. Inline definitions also appear in `recon/libs/appheaders/{basetypes_de,client_de,dlink}.h` and `recon/renderer/include/{r_common,lt1_object_transform,d3d_clipper,d3d_line_clipper}.h`.
- **Conditional non-strict dependency for S06 and P07.** The visual operations are strict. If an input plane was transformed by `recon/engine/DE/Common/World/de_mainworld.cpp::w_TransformWorldModel` (C 0x1c100, non-strict), preserve native sums for transformed Y as (Z+Y)+X, Z as (X+Y)+Z and the final plane dot as (X+Z)+Y. Sidedness can change near a threshold. See [semantic audit](../semantic/AUDIT.md). No server collision approximation is assumed here.
- Positions and radii use world units unless a projection or local coordinate is specified. Times are seconds except explicit ms. W and H denote texture dimensions or grid sample counts. Fx and Fy are the view scales in C02. Channel operations are independent. “Round” means the renderer's x87 FISTP using the active rounding mode. A byte cast truncates in the ordinary representable domain. Keep arithmetic grouping at boundaries. Invalid arithmetic and malformed resource behavior are diagnostic observations, never a request to reproduce unsafe memory access.
- This is a static comparison against `D:/Prog/OpenBlood2/src`, principally the flat-screen Original shading path. Impact is estimated from what the code draws, without runtime frequency measurements, builds or game execution. The [prior survey](../openblood2-survey/SURVEY.md) provides the broader renderer context. The [lifecycle](../lifecycle/SPEC.md), [movement](../movement/SPEC.md) and [server/network](../servernet/SPEC.md) specifications own object messages, collision and cadence respectively. The [lighting lane](../lighting/) covers broader scene lighting.

## Original behavior

### Visibility and draw order

#### V01 · Object colors and flags

Creation copies flags, position, quaternion and scale, clears user flags, starts black with A=255, then sprite and particle init override RGB to white. Client flag writes replace the whole word including feedback bits. Null flag read gives zero. Client color writes cast each float times 255 to byte without clamping. The matched getter multiplies each requested byte by 255 again. Thus setting 0.5 stores 127 and reading gives 32385. Null object is ignored, individual null outputs skipped. This affects scripted readback separately from draw color.

`recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject (C 0x420e0)` · `recon/engine/units/objectmgr/objectmgr.cpp::SpriteInit (C 0x41a20)` · `recon/engine/units/objectmgr/objectmgr.cpp::PSInit (C 0x41b00)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectColor (C 0x9890)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectColor (C 0x9910)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetObjectFlags (C 0x9970)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectFlags (C 0x9980)`

#### V02 · Scale and spatial membership

A non-null scale call copies XYZ verbatim, even unchanged, then in a world recomputes type radius and center for BSP insertion. Ordinary moves skip squared displacement below 0.001 unless forced. Reinsertion removes old links, descends positive for plane distance > radius (keep current at IN), negative for &lt; -radius (drop at OUT), stops on overlap including equality. Insert at head for a nonzero sd field, otherwise tail. This affects which effects enter view and their order.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetObjectScale (C 0x9830)` · `recon/engine/units/managers/C_Util.cpp::cm_ScaleObject (C 0x24b0)` · `recon/engine/units/managers/C_Util.cpp::cm_MoveObject (C 0x26b0)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_AddNodeObjToBsp (C 0x1ccd0)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_FindMinimumNode (C 0x1cd50)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_RemoveNodeObjFromBsp (C 0x1cdd0)`

#### V03 · Visible objects and attachments

Per world draw use the visibility traversal when world bounds exist, leaf-list data is present and DrawWorld is off, otherwise the BSP prepass. Ordinary roots need mask 0x01, a handler, a fresh frame tag, type other than 7 and no sky bit 0x1000. Both scan ordinary object links backwards until the stop marker. Dispatch the parent then resolved visible untagged children once, without reapplying root sky/type filters. Grids come separately through sphere-visible leaves or all leaves in the full pass. Their type 7, visible and fresh tests omit the sky check. This prevents most duplicate drawing across leaves.

`recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves (D 0x40720)` · `recon/renderer/common/world_visibility.cpp::r_VLTagPolies (D 0x40340)` · `recon/renderer/common/world_visibility.cpp::r_DrawBspPrepass (D 0x3f820)` · `recon/renderer/common/world_visibility.cpp::r_CollectLeafObjects (D 0x3f3f0)` · `recon/renderer/common/world_visibility.cpp::r_ProcessObjectAttachments (D 0x3f370)` · `recon/renderer/common/world_visibility.cpp::r_TagLeafObjects (D 0x3f490)` · `recon/renderer/common/visit_pvs.cpp::r_RenderWorldBlocks (D 0x40860)`

#### V04 · Transparency pass order

D3D flushes solid models, solid world models and solid grids. Next come translucent models, particles, translucent grids, lines, translucent world models and sprites. DrawSprites, DrawParticles, DrawPolyGrids and DrawLineSystems gate their respective submissions. Each of these four queues inserts just after the head and drains next first, reversing submission within a list. No common depth sort. Smoke, water, streaks and flashes therefore cover one another in a fixed sequence.

`recon/renderer/common/drawobjects.cpp::d3d_FlushObjectQueues (D 0x29d80)` · `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessSprite (D 0x305b0)` · `recon/renderer/d3d/d3d_particles.cpp::d3d_ProcessParticleSystem (D 0x29f70)` · `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessPolyGrid (D 0x2a270)` · `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessLineSystem (D 0x247c0)` · `recon/renderer/common/drawsprite.cpp::d3d_DrawSprites (D 0x30630)` · `recon/renderer/d3d/d3d_particles.cpp::d3d_DrawParticleSystems (D 0x2a0b0)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::d3d_DrawSolidPolyGrids (D 0x2a2f0)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::d3d_DrawTranslucentPolyGrids (D 0x2cc90)` · `recon/renderer/d3d/d3d_line_systems.cpp::d3d_DrawLineSystems (D 0x24830)`

#### V05 · Ordinary translucent blending

The shared translucent state enables blending, disables Z writes and uses source alpha and one minus source alpha for RGB. Unset disables blending and restores writes when requested, as at flush end. Both sprite routes use object alpha. No SPR keyed/translucent metadata or object additive switch changes those blend factors here. Glow is geometric. Bright overlays use a separate pass.

`recon/renderer/d3d/d3d_drawstate.cpp::d3d_SetTranslucentObjectStates (D 0x16880)` · `recon/renderer/d3d/d3d_drawstate.cpp::d3d_UnsetTranslucentObjectStates (D 0x16910)` · `recon/renderer/common/drawobjects.cpp::d3d_FlushObjectQueues (D 0x29d80)` · `recon/renderer/common/drawsprite.cpp::r_DrawSprite (D 0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_SpriteColor (D 0x2e4c0)`

#### V06 · Sky objects

Build the sky list in slot order, omitting unresolved handles. The sky handler skips hidden objects, switches translucency for world models by material and grids by A!=255, calls r_DrawPolyGrid with forced clipping and submits sprites directly with translucent state and sky view. Their normal no-Z queue is bypassed. Sky water or distant sprites can therefore differ from ordinary objects.

`recon/engine/units/managers/ClientMgr.cpp::cm_Render (C 0xfb40)` · `recon/renderer/d3d/d3d_sky_objects.cpp::ours_DrawSkyObjects (D 0x1b9c0)` · `recon/renderer/d3d/d3d_sky.cpp::r_DrawSky (D 0x2e280)`

#### V07 · Software pass variant

Only for soft.ren, bit 0x10 selects the chroma-key sprite list. Flush solid sprites (pass mode 1), models, solid grids, ordinary sprites (mode 0), particles, then translucent grids. Grid split is still A==255. There is no line pass in this flush. The software particle color setter stores byte(RGB×255) on a valid system. The software raster helpers in drawsprite.cpp have no standalone strict rows. Their stipple and texel cutoff behavior remains unverified.

`recon/renderer/soft/soft_objectqueues.cpp::d3d_ProcessSprite (S 0x21880)` · `recon/renderer/soft/soft_objectqueues.cpp::d3d_ProcessPolyGrid (S 0x1b150)` · `recon/renderer/common/drawobjects.cpp::d3d_FlushObjectQueues (S 0x199f0)` · `recon/renderer/common/drawsprite.cpp::d3d_DrawSolidSprites (S 0x21900)` · `recon/renderer/common/drawsprite.cpp::d3d_DrawTranslucentSprites (S 0x21990)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetSoftwarePSColor (C 0xa270)`

#### V08 · Canvas inventory

The type table covers 0 through 9, ending in line system 8 and container 9. Creation rejects values >=10 and explicit D3D submission range-checks the type before dispatch. There is no independent canvas object type or canvas phase in this build. UI drawing is outside this object model.

`recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject (C 0x420e0)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (D 0x19970)`

#### V09 · Rotated effect transforms

For rotated sprites, systems, lines and grids, replace each quaternion component outside ±100000 in place with zero for XYZ or one for W. Form the quaternion rotation using 2/(((x²+y²)+z²)+w²), scale its columns by XYZ, then install translation. Thus finite nonzero scaled quaternions can produce the same orientation. The zero quaternion has no protective divide check. Frame setup clears x87 precision bits with 0xfcff, leaving rounding mode unchanged.

`recon/renderer/common/transform.cpp::d3d_SetupTransformation (D 0xad10)` · `recon/renderer/common/transform.cpp::quat_ConvertToMatrix (D 0xac10)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (D 0x135c0)`

### Sprites

#### S01 · SPR loading and control

At client setup reuse the file identifier's cached sprite or open and decode it. One animation, named Untitled, reads five 32-bit words in order (count, FPS, keyed, translucent, key), retaining the two flags as bytes. Each frame has a 16-bit length and a shared texture name. Length >1000 destroys the partial sprite and fails. Start on animation zero, first frame or null if empty, time 0 and flags 3. The clip handle defaults to 0xffffffff. GetSpriteControl exposes the instance control only for a sprite. Missing frames can leave a valid but invisible object.

`recon/engine/units/engine_avp2/setupobject.cpp::LoadSprite (C 0x58970)` · `recon/engine/units/engine_avp2/setupobject.cpp::SpriteExtraInit (C 0x58e60)` · `recon/engine/units/sprite/sprite.cpp::spr_Create (C 0x63a10)` · `recon/engine/units/sprite/sprite.cpp::spr_InitTracker (C 0x63c60)` · `recon/engine/units/objectmgr/objectmgr.cpp::SpriteInit (C 0x41a20)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetSpriteControl (C 0x6320)`

#### S02 · Client sprite clock

Each client object update runs the animation work before particles, grids, then lines. For ordinary sprites truncate frame seconds times 1000 once per update, skip nonpositive results and update every sprite after models regardless of visibility. Period is integer 1000/FPS ms and length is period times count. With a current animation and positive length add unsigned ms only for mask 0x01, clamp at length-1 on overrun without mask 0x02, otherwise modulo length. Select (time/period)%count. No animation leaves state alone, zero length clears the frame, including FPS>1000 on update. Zero FPS has no safe native divide. Fractional time is lost each frame.

`recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects (C 0x1970)` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateAnimations (C 0x1ac0)` · `recon/engine/units/sprite/sprite.cpp::spr_InitTracker (C 0x63c60)` · `recon/engine/units/sprite/sprite.cpp::spr_Create (C 0x63a10)` · `recon/engine/units/sprite/sprite.cpp::spr_UpdateTracker (C 0x63ca0)`

#### S03 · Orientation and basic size

For ordinary positive scales the unmodified billboard faces the camera, with camera-space half extents W×sx×Fx and H×sy×Fy using the bound texture dimensions and FOV scales. Bit 0x08 instead builds local corners (±W,±H,0), applies scale, quaternion and translation and reverses the order 0123 to 3210 when transformed local -Z dot (eye-position) &lt; 0. Keep UVs on their own corners. This gives a two-sided world-oriented card of full width 2W×sx.

`recon/renderer/common/drawsprite.cpp::r_DrawSprite (D 0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (D 0x2e7f0)` · `recon/renderer/common/drawsprite.cpp::d3d_TransformSpriteVerts (D 0x2cbd0)` · `recon/renderer/common/transform.cpp::d3d_SetupTransformation (D 0xad10)`

#### S04 · Bounds, near test and UV inset

Require animation, frame and texture. Radius is max(sx,sy)×362.038666 (client sqrt(256²+256²)), independent of frame dimensions and glow. Start mask 0x3f, reject any distance &lt; -radius and clear that plane only above +radius. Billboard center Z&lt;=7 rejects the entire card. Rotatable cards use polygon clipping. Process active planes in near, left, top, right, bottom, far order. Polygon clipping includes the Z limits but excludes side equality. A bind failure skips either. Both use UV endpoints 2 and dimension-2 times the texture UV scale on each axis, even for tiny frames. The inset changes halos and decal borders.

`recon/engine/units/objectmgr/objectmgr.cpp::SpriteGetRadius (C 0x41a60)` · `recon/renderer/common/drawsprite.cpp::r_DrawSprite (D 0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (D 0x2e7f0)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::d3d_GetSphereClipFlags (D 0x2a1c0)` · `recon/renderer/d3d/d3d_clippoly.cpp::d3d_ClipPolygon (D 0x9290)`

#### S05 · Glow, bias and no-Z

Only billboards apply glow 0x20 before clipping. Multiply both half extents by 0.1+1.9×clamp((Z-10)×0.0020408162,0,1). After clipping, bias 0x40 uses Z'=max(7,Z-20) for projected depth and reciprocal W while XY retain the original projection. Rotatable cards ignore both. For either orientation 0x80 puts the sprite after ordinary sprites with Z testing off, then restores the configured Z enable. Flags combine. This controls near flashes and flares through walls.

`recon/renderer/common/drawsprite.cpp::r_DrawSprite (D 0x307b0)` · `recon/renderer/common/drawsprite.cpp::OURS_D3D_BiasProjectSpriteVertex (D 0x2e6d0)` · `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessSprite (D 0x305b0)` · `recon/renderer/common/drawsprite.cpp::d3d_DrawSprites (D 0x30630)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (D 0x2e7f0)`

#### S06 · Polygon-clipped marks

ClipSprite stores a handle on a valid sprite. Only the rotated path uses it after world transformation and before view clipping. Except for the disabled sentinel, high 16 bits select a world model (ffff means main BSP), low 16 a node. Missing world, bad index, null polygon or eye-plane distance &lt;=0.01 suppresses the mark. Clip successively against normalized cross(current-previous, surface normal) through current, keeping strictly positive distances and interpolating crossings. Marks terminate at wall edges and vanish from behind. Moving surfaces can supply non-strict input (see evidence notes).

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ClipSprite (C 0xadd0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (D 0x2e7f0)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::TransformClipProject (D 0xc840)`

#### S07 · Sprite light and fog

Once per sprite at its world center, start with byte RGB times global scale. Bit 0x200 NOLIGHT rounds this directly. Otherwise add light-table RGB then the signed dynamic term in L03, clamp 0–255 and RoundFloatToInt. For the table use (pos-start)×inverseBlockSize, truncate and clamp indices, use fract from floor, interpolate eight samples Y then X then Z and truncate to bytes. Alpha stays the object byte. CoolFog supplies separate specular alpha from an eight-sample Y,X,Z interpolation at (pos-min)×0.0025 with truncated indices and floor fractions, else 255. This gives uniform card lighting and fog input.

`recon/renderer/common/drawsprite.cpp::r_SpriteColor (D 0x2e4c0)` · `recon/renderer/d3d/d3d_model_core.cpp::w_GetLightVal (D 0xfde0)` · `recon/renderer/common/3d_ops.cpp::d3d_CalcLightAdd (D 0x12d40)` · `recon/renderer/common/3d_ops.cpp::ours_SampleModelFogAlpha (D 0x12e60)` · `recon/renderer/common/drawsprite.cpp::r_DrawSprite (D 0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (D 0x2e7f0)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (D 0x135c0)`

### Particle systems

#### P01 · System setup and texture

Initialize an empty list with no texture, white software RGB, zero bounds/centers, old and current radius 1, particle radius 300, gravity -500 units/s² and PS flags zero. Setup requires a system and texture name. Store gravity, PS flags and radius first, clear both texture pointers, then inspect the last three characters case-insensitively when length>3. DTX uses a shared texture, SPR loads a tracker and initial frame. A sprite load error maps to NOTFOUND. Unknown suffix or null shared texture can still succeed. All particles share one advancing frame.

`recon/engine/units/objectmgr/objectmgr.cpp::PSInit (C 0x41b00)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetupParticleSystem (C 0xa1b0)` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_SetTexture (C 0x43180)` · `recon/engine/units/sprite/sprite.cpp::spr_InitTracker (C 0x63c60)` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems (C 0x19b0)` · `recon/engine/units/dutil/dutil.cpp::du_UpperStrcmp (C 0x22a50)`

#### P02 · Single spawn and edit API

On single add require a particle system, allocate or return null, extend local min/max, copy position, RGB, velocity and lifetime, append before the sentinel and increment live and changed counts. Enumeration gives first and exclusive sentinel, equal when empty. Get copies local position. Set copies, extends bounds and increments changed even if equal. Removal unlinks and frees, decrements live only, and leaves bounds. This makes recently edited emitters eligible for another update.

`recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::AddParticle (C 0x5c40)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetParticles (C 0xa350)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetParticlePos (C 0xa380)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetParticlePos (C 0xa3b0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RemoveParticle (C 0xa490)`

#### P03 · Bulk random correlations

A valid bulk call attempts count spawns. Per attempt draw six float rand()/RAND_MAX values t0…t5, including endpoints, before allocation. Interpolate lo+(hi-lo)×t independently with XYZ offsets 012, velocities 345, RGB 053 and lifetime 3. Thus red tracks X offset and blue tracks both X velocity and lifetime. Even a failed allocation consumes the six draws. No independent color-ramp timer is created.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_AddParticles (C 0xa300)` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_AddParticles (C 0x43280)`

#### P04 · Visibility gates simulation

For integer ms>0 snapshot object flags, clear 0x20000000 and 0x10, and skip unless UPDATEUNSEEN (8) or the prior queue bit 0x20000000 was set, or the changed count is nonzero. On acceptance set 0x10, advance any SPR by ms and refresh the texture, snapshot changes, save bounds, integrate using full frame seconds, finalize bounds, force relocation on changes>0 or bounds change, then zero changes. Skipped time is lost. During draw, with DrawParticles and 0x300 indices available, sphere-test the stored center and radius times max XYZ scale. Set the queue bit on acceptance even if no individual quad survives. Leaving view can freeze smoke.

`recon/engine/units/managers/C_Util.cpp::CClientMgr::UpdateObjects (C 0x1970)` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems (C 0x19b0)` · `recon/renderer/d3d/d3d_particles.cpp::d3d_ParticleSystemPreFrame (D 0x29e70)` · `recon/renderer/d3d/d3d_particles.cpp::d3d_ProcessParticleSystem (D 0x29f70)` · `recon/engine/units/sprite/sprite.cpp::spr_UpdateTracker (C 0x63ca0)`

#### P05 · Ordinary motion and expiry

On a scheduled ordinary update subtract float seconds from remaining lifetime first. Remove only when &lt;0. A particle at zero still moves. Add old velocity times dt to each position, extend bounds, then add dt×gravityAccel to local Y velocity only. RGB is unchanged and no lifetime alpha ramp is applied. These operations set arc shape and final-frame visibility.

`recon/engine/units/engine_avp2/particlesystem.cpp::ps_UpdateParticles (C 0x43590)`

#### P06 · Manual and immortal modes

PS flags are distinct from object flags. PS_DUMB=8 returns immediately from the integrator before gravity, lifetime and bounce. The outer texture and bounds work can still run. PS_NEVERDIE=4 skips decrement and death only, retaining the full motion step and optional bounce. Stationary manually driven and permanent effects rely on this distinction.

`recon/engine/units/engine_avp2/particlesystem.cpp::ps_UpdateParticles (C 0x43590)` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateParticleSystems (C 0x19b0)`

#### P07 · System floor bounce

PS_BOUNCE=1 runs after the motion loop. Cast once from system position straight down 400 units. No world or hit gives no response. Set local floor Y to hit plane normal.y×plane distance minus system Y. For each survivor with post-gravity vy&lt;0 and local y strictly below that floor, set y=floor and vy=vy×(-0.5). Bounds already include the pre-bounce position. All particles share this plane even over stairs. Moving surfaces can supply non-strict input (see evidence notes).

`recon/engine/units/engine_avp2/particlesystem.cpp::ps_UpdateParticles (C 0x43590)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_IntersectSegment (C 0x49c0)` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment (C 0x240fc)`

#### P08 · Growing bounds and optimization

Ordinary local min/max start at zero and grow without resetting. Save center and radius, then recompute half=(max-min)×0.5, center=(min+half)+system position, radius=length(half) without sprite extent. Signal any center component change or strictly larger radius. Optimize explicitly rescans from min=+100000, max=-100000 per axis, or clears bounds and center to zero with radius 1 when empty, then forces relocation. Old trails can keep a system updating.

`recon/engine/units/objectmgr/objectmgr.cpp::PSInit (C 0x41b00)` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_StartUpdatingPositions (C 0x43990)` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_UpdateParticleBoundingBox (C 0x438c0)` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_EndUpdatingPositions (C 0x439d0)` · `recon/engine/units/engine_avp2/particlesystem.cpp::ps_OptimizeParticles (C 0x43a40)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_OptimizeParticles (C 0xa4e0)` · `recon/engine/units/objectmgr/objectmgr.cpp::PSGetCenter (C 0x41c60)` · `recon/engine/units/objectmgr/objectmgr.cpp::PSGetRadius (C 0x41c70)`

#### P09 · Projected particle size and edge clipping

Transform each local center by view×object including scale and rotation. Require near&lt;Z&lt;far and -Z&lt;X,Y&lt;Z in FOV-scaled view space, all strict. Project the center then use the same pixel half-size on X and Y, reciprocal W times (stored particleRadius×Fx×integer viewport width). Scale moves centers without multiplying that size. Clip left, top, right, bottom to inclusive screen bounds, remapping UV linearly from the remaining interval. A center beyond an edge disappears even if the square overlaps.

`recon/renderer/d3d/d3d_particle_driver.cpp::d3d_DrawParticleSystem (D 0xaef0)` · `recon/renderer/d3d/d3d_particle_driver.cpp::ours_DrawParticleBatch (D 0xbd00)` · `recon/renderer/common/common_draw.cpp::r_InitFrustrum2 (D 0x13e00)` · `recon/renderer/common/transform.cpp::d3d_SetupTransformation (D 0xad10)`

#### P10 · Particle order, tint and untextured draws

Walk first to next in spawn order, 128 at a time then remainder. Emit two triangles 012,023 per survivor. Use the same two-texel inset as sprites. Failed binding clears texture and uses zero UVs but still submits. Each RGB field is RoundFloatToInt((systemByte×(globalScale/255))×particleChannel), packed without a clamp, using byte-range particle floats. Alpha is system byte for every quad. No per-particle depth sort, fade or lighting lookup. Overlapping colored smoke depends on spawn order.

`recon/renderer/d3d/d3d_particles.cpp::d3d_ParticleSystemPreFrame (D 0x29e70)` · `recon/renderer/d3d/d3d_particle_driver.cpp::d3d_DrawParticleSystem (D 0xaef0)` · `recon/renderer/d3d/d3d_particle_driver.cpp::ours_DrawParticleBatch (D 0xbd00)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (D 0x135c0)`

#### P11 · Shadow flag output

PS_SHADOWS=2 triggers a second query down 200 units from the system after the normal pass. On a hit it forms a plane projection, zeros RGB scales and requests mode 2 with radius 1. The matched batch emits vertices only for mode 1, so mode 2 produces no indexed shadow draw. The normal system remains visible.

`recon/renderer/d3d/d3d_particle_driver.cpp::d3d_DrawParticleSystem (D 0xaef0)` · `recon/renderer/d3d/d3d_particle_driver.cpp::ours_DrawParticleBatch (D 0xbd00)` · `recon/renderer/d3d/d3d_bsp_segment_query.cpp::ours_QueryWorldNode_00c390 (D 0xc390)`

### Poly grids

#### G01 · Grid allocation and topology

Start empty. Setup frees old data and indices before rejecting width or height &lt;2 or product >65000. Allocate W×H zero bytes and 16-bit indices. For each row-major cell with upper-left i emit (i+W+1,i+1,i), then (i+W,i+W+1,i) unless half-triangles. GetInfo returns live bytes, dimensions and palette, requiring all outputs. Unclipped draw uses the stored index count. Forced/partial clipping assumes two triangles per cell, draws clipped fans immediately and batches inside indices afterward. That loop exceeds the half-grid count, so its excess output is unspecified.

`recon/engine/units/objectmgr/objectmgr.cpp::PGInit (C 0x41c80)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetupPolyGrid (C 0xa550)` · `recon/engine/units/clientde_impl/polygrid.cpp::pg_Init (C 0x43b80)` · `recon/engine/units/clientde_impl/polygrid.cpp::pg_Term (C 0x43cd0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPolyGridInfo (C 0xa850)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::r_DrawPolyGrid (D 0x2a360)` · `recon/renderer/d3d/d3d_model_shadow_no_clip.cpp::ours_ClassifyShadowTriangle_08610 (D 0x8610)` · `recon/renderer/d3d/d3d_clippoly.cpp::d3d_ClipPolygon (D 0x9290)`

#### G02 · Fit and vertex positions

Fit requires a grid and min/max. Center=min+(max-min)×0.5. The optional scale components are (max-center) divided by (W×0.5,127,H×0.5). At draw center X,Z at (W-1)/2,(H-1)/2 and use scales sx×(W+1)/W and sz×(H+1)/H before object rotation and translation. Signed byte Y uses sy. Unsigned mask 0x02 subtracts 128 before scaling. A fitted square spans only 1-1/W² of its target width. Small water patches show the largest difference.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_FitPolyGrid (C 0xa8e0)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::r_DrawPolyGrid (D 0x2a360)` · `recon/renderer/common/transform.cpp::d3d_SetupTransformation (D 0xad10)`

#### G03 · Grid membership and feedback

Client radius is 1+length((W>>1)×sx,128×sy,(H>>1)×sz). Leaf links use all eight transformed corners at ±(W×0.5,127,H×0.5), positive plane distance to side 1, equality to 0, straddlers to both. D3D requires data and tests a sphere with floating half counts and 128 Y, plus 1. After texture setup it sets bit 29. At nonzero integer ms, snapshot and clear bits 29 and 4. If old bit 29 or UPDATEUNSEEN (0x08) was set, set WASDRAWN (0x10) and advance any SPR. A culled grid can pause without changing its game-owned heights.

`recon/engine/units/objectmgr/objectmgr.cpp::PGGetRadius (C 0x41d30)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_AddPolyGridToLeaves (C 0x1c9d0)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_RecurseAndAddObjectToLeaves (C 0x1c840)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_RemovePolyGridFromLeaves (C 0x1cc70)` · `recon/engine/DE/Shared/geomroutines_includes.cpp::gr_SetupTransformation (C 0x272a0)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::r_DrawPolyGrid (D 0x2a360)` · `recon/engine/units/managers/C_Util.cpp::cm_UpdatePolyGrids (C 0x1c50)` · `recon/engine/units/engine_avp2/de_objects.cpp::obj_AddNodeObjToBsp (C 0x1ccd0)` · `recon/engine/units/sprite/sprite.cpp::spr_UpdateTracker (C 0x63ca0)`

#### G04 · Grid texture coordinates

Texture assignment loads an SPR and initializes its tracker. Pan defaults to 0 and scale to 1. Set stores floats verbatim, get requires four outputs. Missing frame or bind disables texture without suppressing geometry. Given per-texel U scale T, U=(column+T×xPan)×((T/xScale)×sx×(W/(W-1))). Use row, V scale, yPan, yScale, sz and H for V. No modulo or zero-scale guard. Panning and stretching change with texture size.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetPolyGridTexture (C 0xa580)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetPolyGridTextureInfo (C 0xa7e0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetPolyGridTextureInfo (C 0xa700)` · `recon/engine/units/objectmgr/objectmgr.cpp::PGInit (C 0x41c80)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::r_DrawPolyGrid (D 0x2a360)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::PolyGrid_SetupVertexUnsigned (D 0x2c850)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::PolyGrid_SetupVertexSigned (D 0x2c990)`

#### G05 · Grid palette and opacity

Choose the solid list exactly at object A=255, regardless of palette opacity. Use palette index signed height+128 or raw unsigned byte. Map each RGB byte through its channel table, ignoring object RGB. Cast (object A×(1/255))×palette A to byte. When any global scale changes by >0.001 from the saved scale, rebuild all three tables from accumulator 0, storing accumulator>>16 before each addition of uint(scale×65536). The saved scale is then updated. This controls opaque water depth and the height gradient.

`recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessPolyGrid (D 0x2a270)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::r_DrawPolyGrid (D 0x2a360)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::PolyGrid_SetupVertexUnsigned (D 0x2c850)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::PolyGrid_SetupVertexSigned (D 0x2c990)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (D 0x19970)`

#### G06 · Grid environment map

Set a separate shared texture or clear it on null. Missing named map returns NOTFOUND. Skip the base draw for ENVIRONMENTMAPONLY (0x20). On successful environment bind run one additional pass, even if the base was suppressed. Interior vertices alone replace UVs with (0.5,0.5)+(a,b)/sqrt(a²+b²), a=current+left, b=current+above, using signed bytes even in unsigned mode. Border keeps base UVs. No zero-vector guard. Map-only with no map draws nothing.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetPolyGridEnvMap (C 0xa620)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::r_DrawPolyGrid (D 0x2a360)` · `recon/renderer/d3d/d3d_polygrid_queues.cpp::PolyGrid_SetupEnvMapUVs (D 0x2cad0)`

### Line systems

#### N01 · Mutable line systems

An empty circular list starts with zero min/max, center, radius and dirty bit. Add appends both local endpoints and independent float RGBA. Null previous begins enumeration, sentinel returns null. Get copies both points. Add/set extend both bounds including origin, set half=(max-min)×0.5, center=min+half without object translation, radius=length(half)+1 and dirty=true. Remove unlinks and frees without shrink or marking. Each update, even at zero ms, force-move dirty systems once then clear dirty. Lines persist until edited or removed.

`recon/engine/units/objectmgr/objectmgr.cpp::LSInit (C 0x41db0)` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_AddLine (C 0x33590)` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_GetNextLine (C 0x33210)` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_GetLineInfo (C 0x33250)` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_SetLineInfo (C 0x332b0)` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_RemoveLine (C 0x338e0)` · `recon/engine/units/engine_avp2/linesystem.cpp::linesystem_CalcExtents (C 0x33820)` · `recon/engine/units/managers/C_Util.cpp::cm_UpdateLineSystems (C 0x1cd0)` · `recon/engine/units/objectmgr/objectmgr.cpp::LSGetCenter (C 0x41e80)` · `recon/engine/units/objectmgr/objectmgr.cpp::LSGetRadius (C 0x41e90)` · `recon/engine/units/managers/C_Util.cpp::cm_MoveObject (C 0x26b0)`

#### N02 · Line color, clipping and draw

Unbind stage 0 if bound and turn configured fog off for the line pass, restoring fog afterward. In list order transform endpoints by view×object. Round each endpoint RGB×255 and endpoint A×object alpha byte. Neither object RGB nor global scale enters this calculation. Clip near, left, top, right, bottom, far (inclusive Z bounds, strict -Z&lt;X,Y&lt;Z), rejecting two outside and replacing a crossing endpoint with interpolated attributes. Project both and emit an untextured line list pair. Color gradients survive clipping.

`recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessLineSystem (D 0x247c0)` · `recon/renderer/d3d/d3d_line_systems.cpp::d3d_DrawLineSystems (D 0x24830)` · `recon/renderer/d3d/d3d_line_systems.cpp::ours_DrawLineSystem_24930 (D 0x24930)` · `recon/renderer/d3d/d3d_model_debug_bounds.cpp::ours_ClipLineSegment (D 0x26120)` · `recon/renderer/d3d/d3d_line_systems.cpp::TLVertex::ClipExtra (D 0x246a0)` · `recon/renderer/common/project_screen.cpp::ProjectVertexToScreen (D 0xaaf0)` · `recon/renderer/common/transform.cpp::d3d_SetupTransformation (D 0xad10)`

### Lights and global color

#### L01 · Light object parameters

A new light starts black, opaque, radius 100 world units. The RGB setter delegates to V01 with old A times 1/255 and the getter uses V01 with no A output. Radius getter returns 1 for another object type. Setter ignores another type, stores an unclamped float for a light, and only on strict growth forces relocation at the existing position. Shrinking can leave broad membership until a later move.

`recon/engine/units/objectmgr/objectmgr.cpp::om_CreateObject (C 0x420e0)` · `recon/engine/units/objectmgr/objectmgr.cpp::LightInit (C 0x41aa0)` · `recon/engine/units/objectmgr/objectmgr.cpp::LightGetRadius (C 0x41ab0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetLightColor (C 0xaa50)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetLightColor (C 0xaa70)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetLightRadius (C 0xaab0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetLightRadius (C 0xaad0)` · `recon/engine/units/managers/C_Util.cpp::cm_RelocateObject (C 0x25d0)`

#### L02 · Dynamic light admission

Reset the object light count each D3D frame. DynamicLightWorld off or FOGLIGHT 0x80 returns before both paths. Unless ONLYLIGHTWORLD 0x20, append to the object array while count&lt;40. Still traverse the world BSP when full or world-only. Outside ±radius visit just the corresponding side. Within, reject polygon AABB gaps >radius or, with bit 0x40, plane distance &lt;0.01. Prepend the light link on success and visit side 0 before 1. This governs crowded light scenes and backfaces.

`recon/renderer/common/common_draw.cpp::r_InitFrame (D 0x135c0)` · `recon/renderer/d3d/d3d_world_light_add.cpp::ours_AddDynamicLightToWorldBsp (D 0x241d0)`

#### L03 · Signed object falloff

Start at zero. With DynamicLight enabled, for each admitted light test squared distance between object and light positions strictly below radius². Compute p=1-sqrt(d²)/radius, then p=p×0.7. Add (channel-(255-channel))×p per byte channel in list order. No surface cosine or per-light clamp here. At center a red light (255,0,0) contributes (+178.5,-178.5,-178.5). The receiver clamps later. Dark and saturated lights can remove other colors.

`recon/renderer/common/3d_ops.cpp::d3d_CalcLightAdd (D 0x12d40)` · `recon/renderer/common/drawsprite.cpp::r_SpriteColor (D 0x2e4c0)`

#### L04 · Lightmapped surface falloff

For each linked light start at lightmap origin minus light position. U,V steps are axis×(inverse length×20×inverse length). Advance squared distances by first and second differences, resetting the column step per row. For d²>=r² copy the source. Inside, FastLight or bit 0x10 overwrites with light RGB565. Otherwise index trunc((1-d²×(1/r²))×63) into a 64-entry table of int(min(1,LightSaturate×(i/63))×65536). Add the signed high 32 bits of table value times ((2×C-255)×65536) to each unpacked 565 channel (R,B shifted left 3, G left 2). Lookup at 255+sum in the bank of 256 zeros, 0…255, then 256 whites. Repack 565 before the next light. This shapes hard pools and colored shadows.

`recon/renderer/d3d/d3d_world_light_add.cpp::ours_AddDynamicLightToWorldBsp (D 0x241d0)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_BuildLightmap (D 0x361f0)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_InitLightmapStuff (D 0x36970)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::r_InitSaturateTable (D 0x369d0)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (D 0x19970)`

#### L05 · Global modulation

Client set copies then clamps each component to [0,1]. Offset adds first and clamps immediately. Get copies the stored value. Each render captures the result and derives both 255×scale and scale×(1/255). Receiver-specific use matters, particularly sprites, particles, grids and lines. Repeated saturation affects later fades.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetGlobalLightScale (C 0x9370)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetGlobalLightScale (C 0x93a0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_OffsetGlobalLightScale (C 0x94c0)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (C 0xfb40)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (D 0x135c0)`

### Camera objects

#### C01 · Camera FOV and viewport state

New camera defaults to fullscreen with both angles 1.57079637 radians and zero light add. Clamp X and Y independently to [π/100,199×(π/100)] on set, even above π. Store fullscreen plus all four rectangle edges without sorting or clipping. Getters require the correct type and all outputs and return stored values, even in fullscreen. At render substitute (0,0,render width,render height) only for fullscreen. Subviews and zoom can use unrelated axes.

`recon/engine/units/objectmgr/objectmgr.cpp::CameraInit (C 0x41ac0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraFOV (C 0x9fd0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetCameraFOV (C 0x9f90)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraRect (C 0xa0e0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetCameraRect (C 0xa070)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (C 0xfb40)`

#### C02 · Projection and depth range

Per scene pass position, quaternion, both FOVs and FarZ. Near=7. Clamp far to [3,50000], with no guarantee of far>near. For each axis a=π/2-FOV×0.5, window=1/(sin(a)/cos(a)), F=1/window. Feed left,top,right-0.1,bottom-0.1 to setup. Round edges for integer bounds and subtract 1 from rounded maxima for inclusive clipping. Use unrounded spans for centers and halves. Device scales are halfWidth-0.0001 and negative (halfHeight-0.0001). Depth coefficients are far/(far-near), -far×near/(far-near), W=Z. These affect framing, near pops and edge pixels.

`recon/engine/units/managers/ClientMgr.cpp::cm_Render (C 0xfb40)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (D 0x135c0)` · `recon/renderer/common/common_draw.cpp::r_InitFrustrum (D 0x158b0)` · `recon/renderer/common/common_draw.cpp::r_InitFrustrum2 (D 0x13e00)` · `recon/renderer/common/common_draw.cpp::r_SetupPerspectiveMatrix (D 0x131a0)`

#### C03 · Screen pixel to world point

On query check camera and output, select fullscreen dimensions or stored edges, reject outside [left,right)×[top,bottom). Half sizes are integer spans shifted right one. Centers are origin plus these halves. For each axis compute coord=1/tan(π/2-FOV/2), scale=1/coord. Divide centered pixel by half then scale, negating Y. Accumulate right×wx, up×wy, forward, then camera position in that order. Return the world point one forward unit away, without normalization or half-pixel offset. Width or height one has no zero-half guard.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_Get3DCameraPt (C 0x9ba0)`

#### C04 · Camera additive wash

Copy the per-camera vector on set/get, returning false for invalid cameras. After queue flush draw only if LightAddPoly and additive support are enabled and at least one channel reaches 0.001. Cast each channel×255 to byte. Draw two untextured triangles over the camera rectangle with fog, depth test and writes off and ONE,ONE blending. Disable blend, restore configured Z, enable writes and restore fog. This permits bright flashes independent of scene albedo.

`recon/engine/units/objectmgr/objectmgr.cpp::CameraInit (C 0x41ac0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetCameraLightAdd (C 0xa130)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraLightAdd (C 0xa170)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (C 0xfb40)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (D 0x19970)` · `recon/renderer/d3d/d3d_draw.cpp::r_DrawLightAddPoly (D 0x192b0)`

#### C05 · Explicit render lists

Both calls check renderer initialized, in 3D, then camera type. Normal rendering calls cm_Render and returns OK even if the manager declines. A null list or nonpositive count returns OK. Otherwise list mode reports failure if the manager refuses, including reentry. The manager brackets RenderScene with a rendering flag and ignores its return. With drawing enabled, list mode walks input order, skips nulls, out-of-range types and missing handlers, bypassing normal visibility and attachment traversal before the same queue flush. This lets a caller show a selected subset.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RenderCamera (C 0x7890)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RenderObjects (C 0x7970)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (C 0xfb40)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (D 0x19970)`

## OpenBlood2 divergences

Ranked by expected visual impact. High covers broad changes to rendering or complete loss of a visible effect. Medium covers recurring but conditional differences. Low covers narrower configurations, exceptional inputs and interface details. Missing means the relevant behavior is absent at the cited integration point. Equivalent applies only to the rule as scoped. All paths in this section are relative to the OpenBlood2 root.

### High impact

**1. V04 · Transparency pass order** — divergent

The presenter stable-sorts world faces, grids, models, explosions and sprite slices together by decreasing depth and draws ballistic lines later. Split queues as in d3d_FlushObjectQueues and preserve the original insertion direction. Batch only consecutive compatible draws.

`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/transparency.h::sort_transparency` · `src/engine/sprite_view.cpp::SpriteView::sort`

**2. S05 · Glow, bias and no-Z** — missing

add_frame records an error and returns without geometry for any of the three bits. The flash workaround when placement.arms is absent moves and shrinks a card using world_near=1. Replace the rejection with r_DrawSprite and OURS_D3D_BiasProjectSpriteVertex behavior and add d3d_DrawSprites' final no-Z list. Retire the flash workaround when flags reach this path.

`src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/app/sprite_scene.cpp::update_sprite_scene`

**3. C02 · Projection and depth range** — divergent

Flat view uses near 1, scene far or 65536, horizontal aspect factor min(1,(4/3)/aspect) times view scale and Y=X×aspect. Port r_InitFrustrum and r_InitFrustrum2 for both culling and projection in a flat compatibility mode. Keep explicit XR eye projections independent.

`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/world_view.h::horizontal_projection_scale` · `src/engine/world_view.cpp::world_view_uniform` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

**4. L04 · Lightmapped surface falloff** — divergent

The Original surface shader adds a positive linear distance term per fragment. Port r_InitSaturateTable, d3d_InitLightmapStuff and d3d_BuildLightmap in light-link order for the compatibility path. Preserve the 255 lookup offset and intermediate quantization. See the lighting lane for broader renderer work.

`src/engine/shaders/world.frag.hlsl::effectLight` · `src/engine/shaders/world.frag.hlsl::illumination` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

**5. P04 · Visibility gates simulation** — divergent

Update calls advance_particles before the stream visibility logic, with no renderer feedback. Port cm_UpdateParticleSystems and return queue acceptance from d3d_ProcessParticleSystem by system ID. Avoid integrating the skipped interval on reentry.

`src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::Update` · `src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::SystemUpdate` · `src/client/effect_scene.cpp::append_effect_sprites`

**6. S07 · Sprite light and fog** — divergent

The SpriteAlpha path skips the opaque light selection. The shader multiplies face color by scene color and applies depth fog per fragment. Port r_SpriteColor, w_GetLightVal, d3d_CalcLightAdd and ours_SampleModelFogAlpha before batching. Preserve NOLIGHT and avoid scaling the added colors twice.

`src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/sprite.frag.hlsl::illumination` · `src/engine/shaders/sprite.frag.hlsl::fogged`

**7. L03 · Signed object falloff** — divergent

Effect lights use positive normalized RGB times linear attenuation on world receivers and SpriteAlpha bypasses that selection. Port d3d_CalcLightAdd with the L02 list into the sprite light calculation. Do not reuse the world shader's positive-only sum.

`src/engine/scene_effects.cpp::select_effect_lights` · `src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/world.frag.hlsl::effectLight`

**8. P09 · Projected particle size and edge clipping** — divergent

Many effect snapshots pass a recipe radius/640 as a world half extent and CPU-transform selected systems. Camera-axis world quads can straddle the screen when the center is outside. Port ours_DrawParticleBatch's center tests and pixel sizing. Trace each caller's conversion to the stored radius first. The recipe and engine radius are different inputs, so no universal size ratio is established.

`src/client/effect_snapshot.cpp::append_runtime_effects` · `src/engine/sprite_view.cpp::SpriteView::add_particle_system` · `src/engine/sprite_view.cpp::SpriteView::add_particle`

### Medium impact

**9. P06 · Manual and immortal modes** — missing

ParticleSystem rejects nonzero ParticleFlags at precreation. The shared integrator always ages and moves particles and has no PS flag input. Pass flags through creation and use the two branches in ps_UpdateParticles.

`src/engine/particles.cpp::advance_particles` · `src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::Update` · `src/game/original/ParticleSystem.cpp::ParticleSystem::EngineMessageFn`

**10. P07 · System floor bounce** — missing

Allow bounce through precreation. The common step performs no floor query. Port the final ps_UpdateParticles loop with the client segment service. Keep the one-query and strict comparison behavior.

`src/engine/particles.cpp::advance_particles` · `src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::Update` · `src/game/original/ParticleSystem.cpp::ParticleSystem::EngineMessageFn`

**11. S02 · Client sprite clock** — divergent

advance_sprite retains double fractional milliseconds and always loops. Explosion effects pass elapsed time. ServerAdapter advances only active live records. Move visual playback to the client cadence and port spr_UpdateTracker with play/loop bits and integer deltas. Keep the integer period already present.

`src/engine/sprite.cpp::advance_sprite` · `src/game/server_models.cpp::ServerAdapter::advance_models` · `src/game/original/PolyGridFX.cpp::CPolyGridFX::Update` · `src/game/original/ExplosionSpriteFX.cpp::CExplosionSpriteFX::Update`

**12. P10 · Particle order, tint and untextured draws** — divergent

Batched particles stable-sort by decreasing depth and individual draws join the sprite sort. The fork uses normalized floats, full UVs and requires a material path. Port the batch loop, carry system tint and alpha, keep list order, allow untextured rendering and quantize only after modulation.

`src/engine/sprite_view.cpp::SpriteView::add_particle_system` · `src/engine/sprite_view.cpp::SpriteView::add_particle` · `src/engine/sprite_view.cpp::SpriteView::sort` · `src/engine/shaders/sprite.frag.hlsl::main`

**13. V03 · Visible objects and attachments** — divergent

The replica loop filters type and sky, with visibility checked in SpriteView. Effects arrive separately and mesh culling cannot reproduce leaf discovery or attachment ordering. Port r_TagVisibleLeaves, r_VLTagPolies and r_ProcessObjectAttachments together.

`src/client/object_scene.cpp::append_client_sprites` · `src/app/scene_presenter.cpp::ScenePresenter::update` · `src/engine/world_renderer.cpp::WorldRenderer::validate` · `src/engine/sprite_view.cpp::SpriteView::add_frame`

**14. G04 · Grid texture coordinates** — divergent

The fork adds fmod(pan,1) to a normalized coordinate multiplied by scale and rejects nonpositive scales. Use the offsets and reciprocals from r_DrawPolyGrid with the actual texture scales. Allow the untextured fallback and define a safe zero-scale policy.

`src/game/original/PolyGridFX.cpp::CPolyGridFX::Update` · `src/client/effect_snapshot.cpp::append_runtime_effects` · `src/engine/polygrid_view.cpp::PolyGridView::add`

**15. G05 · Grid palette and opacity** — divergent

The palette is RGB only, draw alpha is uniform and the batch always enters transparency. Carry palette A, reproduce the fixed-point scale maps in the vertex builder and split opaque grids before transparency as d3d_ProcessPolyGrid does.

`src/engine/polygrid_view.cpp::PolyGridView::add` · `src/app/scene_presenter.cpp::ScenePresenter::record_view`

**16. G02 · Fit and vertex positions** — divergent

The view spans ±dims.x and ±dims.z exactly and uses signed height×dims.y/127. Apply ci_FitPolyGrid and the r_DrawPolyGrid center and scale correction. Retain the signed Y behavior and add unsigned interpretation.

`src/client/effect_snapshot.cpp::append_runtime_effects` · `src/engine/polygrid_view.cpp::PolyGridView::add`

**17. L02 · Dynamic light admission** — divergent

The fork filters fog lights and world-only model lights but ranks per receiver by brightness times linear attenuation, limited to 32 desktop or 12 mobile. The shader tests backfaces at &lt;=0. Port ours_AddDynamicLightToWorldBsp for the first 40 lights, polygon eligibility and link order.

`src/client/effect_snapshot.cpp::append_runtime_effects` · `src/engine/scene_effects.cpp::select_effect_lights` · `src/engine/shaders/world.frag.hlsl::effectLight`

**18. C04 · Camera additive wash** — missing

The presenter has multiplicative scene color and post-processing but no equivalent per-camera additive rectangle. Port r_DrawLightAddPoly after all object passes and before unrelated overlays. Keep the 0.001 threshold separate from byte quantization.

`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/app/scene_presenter.cpp::ScenePresenter::record`

**19. G06 · Grid environment map** — missing

Only a single frame path and UV set are supplied. Add the map handle, pass selection and PolyGrid_SetupEnvMapUVs. Explicitly document any chosen fallback for a flat zero vector.

`src/client/effect_scene.cpp::append_effect_polygrids` · `src/engine/polygrid_view.cpp::PolyGridView::add`

**20. G03 · Grid membership and feedback** — missing

CPolyGridFX advances by elapsed time when shown and the snapshot tests owner user mask 0x01. No previous draw acceptance reaches the tracker. Separate the game's deformation clock from the grid texture clock and port cm_UpdatePolyGrids plus the draw feedback and leaf links.

`src/game/original/PolyGridFX.cpp::CPolyGridFX::Update` · `src/client/effect_snapshot.cpp::append_runtime_effects` · `src/engine/world_renderer.cpp::WorldRenderer::validate`

**21. P01 · System setup and texture** — divergent

The stream creation path reads a single texture and fails on a bad resource. The view looks up a path, with no system tracker. Add ps_SetTexture with the SPR route, passing the selected frame or an explicit untextured marker to the view.

`src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::CreateObject` · `src/client/effect_scene.cpp::append_effect_sprites` · `src/engine/sprite_view.cpp::SpriteView::material`

**22. N02 · Line color, clipping and draw** — divergent

The SDL line list already blends with depth test and no depth write. The presenter pre-multiplies world-space endpoint RGB by light scale and fade and draws after transparency. Use ours_DrawLineSystem_24930 for local transforms, endpoint quantization and clipping. Remove the extra light scale and schedule as V04.

`src/app/scene_presenter.cpp::ScenePresenter::update` · `src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/line_renderer.cpp::LineRenderer::prepare` · `src/engine/line_renderer.cpp::LineRenderer::draw`

**23. N01 · Mutable line systems** — missing

Snapshots contain tracers and expiring detached geometry. There is no shared mutable line object with this enumeration and spatial history. Port linesystem_AddLine, linesystem_SetLineInfo, their enumeration and removal functions and cm_UpdateLineSystems behind the effect adapters.

`src/client/effect_snapshot.cpp::append_runtime_effects` · `src/app/scene_presenter.cpp::ScenePresenter::update`

**24. S04 · Bounds, near test and UV inset** — divergent

The fork uses geometry bounds, ordinary GPU clipping and full 0–1 UVs. Add the r_DrawSprite sphere and billboard center tests, then inset both sprite routes by two source texels before batching.

`src/engine/sprite_view.cpp::SpriteView::add` · `src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/engine/world_renderer.cpp::WorldRenderer::validate`

**25. S06 · Polygon-clipped marks** — divergent

Ballistic marks forward a clip polygon. clip_mark uses the supplied convex polygon in local 2D with inclusive edges, polygon validation and no camera argument. Resolve the surface and add the native facing and edge tests from r_DrawRotatableSprite before clip_last.

`src/client/effect_scene.cpp::append_effect_sprites` · `src/engine/sprite_view.cpp::SpriteView::clip_last` · `src/engine/mark_clip.cpp::clip_mark` · `src/client/effect_snapshot.cpp::append_runtime_effects`

**26. C01 · Camera FOV and viewport state** — divergent

ClientCamera selects a pose. The presenter remaps horizontal FOV by preference, original_fov_scale falls back to 1 outside (0,3.1) and the viewport is full or letterboxed by height/6 each end. Add per-camera XY radians and stored edges using CameraInit and ci_SetCameraRect. Keep user FOV overrides optional.

`src/client/camera.cpp::ClientCamera::select` · `src/game/original/ClientCrosshair.cpp::presented_fov_x` · `src/game/original/ClientCrosshair.cpp::original_fov_scale` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

**27. P03 · Bulk random correlations** — divergent

SystemUpdate already shares the six samples in the correct spatial and color pattern, normalizing by 255. It uses minstd_rand, a 2048 ceiling and fixed min_life. ParticleSystem sets both endpoints equal, so this lifetime is correct for that producer. Port ps_AddParticles for generic ranges with a compatible random stream. Leave single-particle emitters on their own random schedules.

`src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::SystemUpdate` · `src/game/original/ParticleStreamFX.cpp::draw` · `src/game/original/ParticleSystem.cpp::ParticleSystem::EngineMessageFn`

**28. P08 · Growing bounds and optimization** — missing

The batch uses the mean of current positions and bounds of current geometry. Store persistent bounds and previous center/radius, port ps_EndUpdatingPositions and expose ci_OptimizeParticles. Keep the draw mesh bounds separate.

`src/engine/sprite_view.cpp::SpriteView::add_particle_system` · `src/engine/world_renderer.cpp::WorldRenderer::validate`

**29. L01 · Light object parameters** — divergent

The runtime snapshot excludes nonpositive or >1e7 radii and black or out-of-range colors. Selection uses current bounds. Implement LightInit and ci_SetLightRadius on a persistent proxy. Preserve black lights since their native signed contribution can darken.

`src/client/effect_snapshot.cpp::append_runtime_effects` · `src/engine/scene_effects.cpp::select_effect_lights`

**30. V02 · Scale and spatial membership** — divergent

Sprites reject negative components and the renderer tests mesh bounds against its frustum. Add cm_ScaleObject and obj_FindMinimumNode semantics to visual proxies, keeping signed scales and separate type bounds.

`src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/engine/world_renderer.cpp::WorldRenderer::validate`

### Low impact

**31. P11 · Shadow flag output** — divergent

No shadow geometry appears here either, but ParticleSystem rejects all nonzero ParticleFlags at precreation, losing the main effect too. Accept flag 2 and draw the normal system. Preserve the empty mode-2 output.

`src/engine/sprite_view.cpp::SpriteView::add_particle_system` · `src/client/effect_scene.cpp::append_effect_sprites` · `src/game/original/ParticleSystem.cpp::ParticleSystem::EngineMessageFn`

**32. V01 · Object colors and flags** — divergent

The presentation records carry normalized float RGB and alpha. Invalid values can suppress the draw. Keep normalized shader inputs but quantize on client writes and isolate the unusual ci_GetObjectColor behavior in the client API. Do not apply it to network or server colors.

`src/client/object_scene.cpp::append_client_sprites` · `src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/client/effect_snapshot.cpp::append_runtime_effects`

**33. V07 · Software pass variant** — missing

SDL has one sprite path and no software-specific color/pass mode. For a software profile port soft d3d_ProcessSprite and d3d_FlushObjectQueues. Keep it separate from D3D.

`src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/app/scene_presenter.cpp::ScenePresenter::record_view`

**34. V06 · Sky objects** — divergent

The presenter preserves sky order and strips the sky bit for sprite draws but groups every other entry with sky world draws. Add a sky-grid route beside sky sprites using ours_DrawSkyObjects. Preserve the existing order.

`src/app/scene_presenter.cpp::ScenePresenter::update` · `src/app/scene_presenter.cpp::ScenePresenter::record_view`

**35. C05 · Explicit render lists** — missing

The presenter constructs passes from a scene and typed draw spans. Add an explicit handle-list entry based on ci_RenderObjects and d3d_RenderScene, using the same queue code and preserving duplicates.

`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/world_renderer.cpp::WorldRenderer::record`

**36. C03 · Screen pixel to world point** — missing

The selected-pose and forward projection code provide no corresponding pixel query. Add ci_Get3DCameraPt for picking and off-center aiming. Use its integer center even when drawing uses fractional centers.

`src/client/camera.cpp::ClientCamera::select` · `src/engine/world_view.cpp::world_view_uniform`

**37. G01 · Grid allocation and topology** — divergent

The fork makes square signed grids up to width 128, always two triangles on the same diagonal with opposite winding. Support rectangular dimensions and half topology via pg_Init and limit clipped traversal to the actual index count. Do not reproduce an out-of-range read.

`src/game/original/PolyGridFX.cpp::CPolyGridFX::Init` · `src/engine/polygrid_view.cpp::PolyGridView::add`

**38. V09 · Rotated effect transforms** — divergent

valid_rotation requires finite squared norm within a strict 0.001 of 1. For a compatibility transform port d3d_SetupTransformation and quat_ConvertToMatrix before passing a unit rotation downstream. Keep a safe invalid-input fallback for zero norm.

`src/engine/world_view.cpp::valid_rotation` · `src/engine/world_view.cpp::world_view_uniform`

**39. S01 · SPR loading and control** — divergent

The store caches by archive slice, requires mounted .dtx frames and validates size, count 1–4096, flags and trailing data, with a special non-SPR empty case. Allow empty animations and missing-frame placeholders where safe, following spr_Create and spr_InitTracker. Keep malformed input guards including zero FPS.

`src/engine/sprite.cpp::read_sprite` · `src/engine/sprite.cpp::SpriteStore::load`

**40. P02 · Single spawn and edit API** — divergent

Effect vectors preserve append order but expose no equivalent edit notifications and erasure can relocate elements. Add stable handles and a changed counter around vector storage using AddParticle and ci_SetParticlePos semantics.

`src/engine/particles.cpp::advance_particles` · `src/game/original/ParticleStreamFX.cpp::CParticleStreamFX::AddParticles`

**41. L05 · Global modulation** — divergent

record_view multiplies the provided light scale by scene_fade and passes scene_color through to the shader. This final multiplication alone lacks the per-operation saturation and receiver distinctions. Retain the source scale separately and port ci_SetGlobalLightScale and ci_OffsetGlobalLightScale at the API boundary.

`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

### Equivalent behavior

**S03 · Orientation and basic size** — equivalent

SpriteView uses camera or pose rotation on that same bit and W×sx,H×sy half extents. Culling is disabled for ordinary sprites so both sides appear. Retain the geometry for this domain. S04 covers edge sampling and visibility.

`src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/engine/world_renderer.cpp::WorldPipelines::prepare`

**P05 · Ordinary motion and expiry** — equivalent

advance_particles uses the same expiry comparison and explicit Euler order and leaves color unchanged for valid inputs within its limits. Preserve this arithmetic, adding P04 around it. Bounds and special flags are separate.

`src/engine/particles.cpp::advance_particles`

**V05 · Ordinary translucent blending** — equivalent

The ordinary SpriteAlpha color target uses the same RGB blend factors and disables depth writes, with texture alpha times draw alpha. Keep this blend state. Equivalence is limited to that state, independent of lighting, alpha precision and ordering.

`src/engine/world_renderer.cpp::WorldPipelines::prepare` · `src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/sprite.frag.hlsl::main`

**V08 · Canvas inventory** — equivalent

The scene presenter likewise has no separate 3D canvas object phase. Leave menu drawing separate.

`src/app/scene_presenter.cpp::ScenePresenter::update`

## Boundary checks for a port

These are predictions from the rules above. They were not run against either game.

| Rule | Input | Expected observation |
| --- | --- | --- |
| V04, S05 | Submit ordinary sprites A then B, a no-Z sprite C and a line | The line precedes B, A, C. Only C bypasses the sprite depth test. |
| S02 | 10 FPS, at least two frames, six updates of 0.0168 s | Time is 96 ms, frame 0. Keeping fractions gives 100.8 ms and frame 1. |
| S04, S05 | Billboard at Z=7, 10, 500 with glow and bias | First rejected. Others have approximately 0.1× and 2× extent with depth from 7 and 480. |
| P04, P05 | Fresh particle, lifetime 0.25, vy=2, gravity=-8, dt=0.25 | Survives with zero lifetime, local Y advanced by 0.5 and vy=0. Without feedback, edits or UPDATEUNSEEN the next step skips it. |
| P09 | Stored radius 0.25, Fx=1, 640-pixel width, Z=20 | Pixel half-size 8 on both axes. At the side plane the entire quad disappears. |
| G02, G05 | W=2, fitted X range [-10,10], object A=255, palette A=64 | Endpoints ±7.5. Queue is solid even though the vertex alpha is 64. |
| L03 | At half radius, light RGB=(255,0,128) | Before receiver clamp the contribution is approximately (+89.25,-89.25,+0.35). |
| C03 | Rect (10,20,15,27), identity camera at origin | Pixel (12,23) gives (0,0,1). X=15 is outside. |
