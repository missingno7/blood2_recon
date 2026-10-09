# Port note: particle systems (d3d.ren 2.1)

**Native:**
- queue unit 0x29e70..0x2a17c (**strict**): `d3d_ParticleSystemPreFrame`, `d3d_ProcessParticleSystem` (queue test,
  strict since 2026-10-09), `d3d_DrawParticleSystems`, the index-table constructor/destructor;
- the sphere clip test `d3d_GetSphereClipFlags` is an inline expanded in `d3d_ProcessParticleSystem`; the image's
  out-of-line copy (0x2a1c0, **strict**) belongs to the polygrid unit, which calls it from `r_DrawPolyGrid`;
- driver `d3d_DrawParticleSystem` 0x0aef0 (3,597 B) and batch 0x0bd00 (register-argument helper, ~1.7 KB).

**Source:** `recon/renderer/d3d/d3d_particles.cpp` (strict part), `d3d_particle_driver.cpp` and
`d3d_particle_batch.cpp` (written-unproven candidates). Every claim below about the driver and batch was checked
against the native instructions (addresses cited). Layouts: `docs/seed_pass/renderer_port_abi.md` 4.6.

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

## Inputs
- **ParticleSystem object:**
  - colour/alpha +0x30..+0x33;
  - pos +0x38, rotation +0x44, scale +0x54;
  - particle list: head next at +0x140;
  - texture +0x15c;
  - count +0x19c;
  - system centre +0x17c (world) and radius +0x188 (queue cull only);
  - particle radius +0x1c0;
  - PS flags +0x1c4.
- **PSParticle (0x30):**
  - +0x0c colour (floats, 0..255);
  - +0x18 next;
  - +0x1c position.
  - Velocity and lifetime are not read by the renderer.
- **Scene:**
  - The per-frame colour scale is **GlobalLightScale / 255** (SceneDesc +0x50).
    - **native-read:** r_InitFrame 0x13b97..0x13be8 stores `scale × (1/255)` at 0x10052a1c..24 and `scale × 255` at
      0x10052a28..30.
    - The driver copies 0x10052a1c..24 into the batch's colour globals (0xb361..0xb39d).
    - `common_draw.cpp` formerly computed `(scale × 255) / 255`. It was corrected to the native /255 form on
      2026-10-08.
  - Console variable `DrawParticles` (0x1004e17c): 0 means no particle system is queued (strict).

## Queueing / order
- **strict:**
  - `d3d_ProcessParticleSystem` queues a system when DrawParticles != 0 and the 768-entry index table exists.
  - It computes radius = max(scale.x, scale.y, scale.z) × system radius (+0x188), centred on +0x17c.
  - It keeps the system unless that sphere is fully outside one of the six view clip planes.
- **strict:** particle systems are drawn as group 5 of `d3d_FlushObjectQueues`: after the translucent models and
  before the translucent polygrids.
  - They are always drawn under `d3d_SetTranslucentObjectStates`, even when the object alpha is 255.
  - No sorting, either between systems or between the particles of one system.
- **strict:** the index table is 128 quads, six indices per quad, built once:
  `0,1,2, 0,2,3` + 4k (`d3d_ParticleSystemPreFrame`).

## Transform space (native-read; answers "particle positions")
- The driver builds the object matrix from pos/rot/scale with the strict `d3d_SetupTransformation` (call 0xb055,
  args +0x38 / +0x44 / +0x54).
- It then forms `ParticlesToView = m_mView × Object` (ViewParams +0x11c).
- **Particle positions are therefore system-local:** relative to the object's position, rotated by its rotation and
  scaled by its scale.
- Matrix convention: row-major DMatrix with column vectors, p' = M·p, translation in m[i][3] (batch 0xbe34..).
- The camera-space point is divided by its own w (row 3), which is 1 for affine matrices.

## Geometry (native-read)
- **Camera-space accept test:** keep the particle iff near < z < far (ViewParams +0x88 / +0x8c) and |x| < z and
  |y| < z.
  - Particles touching the edge of the frustum are not partially clipped in 3D: either the whole particle is kept, or
    it is dropped.
- **Projection:** the centre is projected with `m_DeviceTimesProjection` (ViewParams +0x15c), giving screen x/y, z
  and rhw = 1/w.
- **Screen-space square:** half size = particle radius (+0x1c0) × FovXScale (ViewParams +0x94) ×
  (rect.right − rect.left) × rhw.
  - The X FOV scale is used for **both** axes, so particles are square in pixels.
  - Particle radius is a world-unit radius at the projection plane.
- **2D clip:** the square is clipped to the screen bounds, ViewParams +0x2c..+0x38 (minX, maxX, minY, maxY).
  - The order is left, top, right, bottom.
  - Each clipped edge interpolates only its own texture coordinate.
- **Vertex:** a 32-byte TLVertex, D3DFVF_TLVERTEX 0x1c4 (x, y, z, rhw, diffuse BGRA, specular, u, v).
  - All four corners share z and rhw.
  - Corner order (x, y): (L,T) (R,T) (R,B) (L,B).
- **UVs:** inset two texels on each side: u from 2/w to (w − 2)/w, and the same for v.
  - The scale comes from the bound RTexture (driver 0xafab..0xb033: `(dim − 2) × uScale`, `2 × uScale`).
  - Without a texture, all UVs are 0 and the texture is unbound.
- **Draw call:** at most 128 particles per call:
  `DrawIndexedPrimitive(TRIANGLELIST, 0x1c4, verts, 4n, indices, 6n, DONOTCLIP|DONOTLIGHT|DONOTUPDATEEXTENTS)`
  (0xc309..0xc363).
  - Winding: (L,T)(R,T)(R,B) and (L,T)(R,B)(L,B), which is clockwise on screen.
  - Culling: the device cull mode is D3DCULL_NONE (strict `d3d_SetDefaultRenderStates`). Only the far-model
    path in the model unit switches it temporarily, so particle quads are never back-face culled.

## Colour (native-read; 0xbd30..0xbdd0, 0xc05c..0xc0fe)
- Per particle, with p.rgb the particle's 0..255 floats, obj the object colour bytes and s = GlobalLightScale:
  - `r = round(p.r × objR × s.r / 255)`, and likewise g and b;
  - `a = objA` (object alpha +0x33).
  - With s ≤ 1 the result is 0..255, i.e. particle colour modulated by object colour.
- **No clamp:** the FISTP results are shifted and ORed straight into the diffuse DWORD.
  - A GlobalLightScale above 1 would bleed into the neighbouring channel's bits.
  - A port should clamp; that is the only intended difference from native.
- There is **no per-particle alpha** (all particles take the object alpha).
- There is no light-grid or dynamic-light term.

## Render state per pass
- **strict** (set by `d3d_FlushObjectQueues` before group 4, still active):
  - ALPHABLENDENABLE TRUE;
  - ZWRITEENABLE FALSE (Z test unchanged, so it stays on);
  - SRCBLEND SRCALPHA, DESTBLEND INVSRCALPHA.
- **native-read:** texture via `d3d_BindWorldTexture` on the normal stage (0xaf42). On failure, `SetTexture(0, NULL)`.
- **Stage ops:** no particle code sets them.
  - **native-read (whole-image scan of SetTextureStageState call sites):** ALPHAOP is set in exactly one place in d3d.ren, `d3d_SetTextureStates2D` (MODULATE
    TEXTURE × DIFFUSE). This comes from a scan of every SetTextureStageState call site.
  - **candidate:** COLOROP is stage 0 MODULATE after the world pass (`r_UnsetSinglePassLMStates` /
    default states).
  - The model unit's legacy TEXTUREMAPBLEND writes can leave MODULATEALPHA active.
  - **So colour = texture × diffuse and alpha = texture alpha × diffuse alpha.** See `world.md`
    "Texture conversion" for what texture alpha holds.
- Fog: unchanged (frame setting).
- No colour key or alpha test is set here.

## "Shadow" pass (native-read: it draws nothing)
- If PS flags & 2, the driver:
  - casts a ray 200 units down from the system position through the world BSP (0xb4b3, call 0xc390);
  - builds a projection onto the hit plane along world Y;
  - zeroes the colour scale (0xb4f7..0xb503);
  - calls the batch again with mode 2.
- The batch tests `mode == 1` at entry (0xbe1e) and **returns immediately for any other mode** (0xbe21 → 0xc365).
- So **particle shadows are a no-op in Blood II 2.1**: d_ren should not implement them.

## Uncertainties
- Channel overflow when GlobalLightScale > 1 (whether the game ever sets it): needs a trace.
- Stage ops are inherited, not set: confirm with a D3D trace of the original.
- `d3d_BindWorldTexture`'s texture-format choice for particle textures (the alpha-mask format or not) is covered by
  the texture-conversion answer in `world.md` §6 (§6.6 is the open alpha-source question).
