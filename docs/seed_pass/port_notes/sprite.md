# Port note: sprites (d3d.ren 2.1)

**Native:**
- `r_DrawSprite` 0x307b8 (9,378 B: the billboard path inline, and it calls the rotatable body for FLAG_ROTATEABLESPRITE)
  and `r_DrawRotatableSprite` 0x2e7f0 (7,565 B: object matrix via `d3d_SetupTransformation`, colour helper
  0x2e4c0). An earlier version of this note had the two swapped;
- strict helpers: `d3d_TransformSpriteVerts`, `r_ProjectSpriteVerts` (0x2e7b0), `d3d_ProcessSprite`,
  `d3d_SpritePreFrame`;
- the bias projector 0x2e6d0 (**strict**).

**Source:** `recon/renderer/common/drawsprite.cpp` (D3D: two units, helpers + rotatable / `r_DrawSprite` + list pass). Its big bodies are **provisional and partly AVP2/Jupiter-derived**
(see "Discrepancies"). Layouts: `docs/seed_pass/renderer_port_abi.md` 4.5.

**Confidence labels:** strict / candidate / guess.

## Inputs
- **SpriteInstance:**
  - flags +0x28: FLAG_ROTATEABLESPRITE 0x8, FLAG_GLOWSPRITE 0x20, FLAG_SPRITEBIAS 0x40, FLAG_SPRITE_NOZ 0x80,
    FLAG_NOLIGHT 0x200;
  - colour/alpha +0x30..+0x33 = **R, G, B, A** (engine `m_ColorR..m_ColorA`; +0x30 pairs with GlobalLightScale.x and
    the vertex red channel in both renderers);
  - pos +0x38;
  - rot +0x44 (rotatable only);
  - scale +0x54 (x, y);
  - animation +0x12c;
  - frame +0x130 → `{SharedTexture*}`;
  - clipper poly +0x13c.
- **Light:** the MainWorld light grid (+0x2c) and dynamic lights (`d3d_CalcLightAdd`).
- **Scene:** `g_GlobalLightScale` (SceneDesc +0x50, copied raw to 0x10052a34 each frame by `r_InitFrame`, native-read at 0x13ba4; that body is not strict)
  and the fog table (CoolFog sampler 0x12e60, which both bodies call).

## Queueing / order (strict)
- `d3d_ProcessSprite` puts FLAG_SPRITE_NOZ sprites on a separate list.
- `d3d_DrawSprites` draws the normal list, then sets **ZENABLE FALSE**, draws the no-Z list, and restores ZENABLE.
- Sprites are the **last** object group of the frame (after translucent world models).
- No depth sort (candidate for the draw function, strict for the queues).

## Geometry (candidate)
**Billboard (not rotatable):**
- The centre is transformed to camera space (view matrix). The sprite is culled if camera z ≤ 7.0.
- Half extents = texture width/height (texels) × FOV scale (ViewParams +0x94/+0x98) × object scale.x / scale.y.
  At scale 1 the sprite is one texel per screen pixel at the projection plane.
- FLAG_GLOWSPRITE multiplies the extents by 1.9 × clamp((z - 10) / 490, 0, 1) + 0.1.
- The quad is built in camera space and clipped to the frustum (six planes inline). Then:
  - FLAG_SPRITEBIAS: vertices are projected with a z-bias of -20 (limited so that z + bias ≥ near Z);
    the bias projector (strict) uses the full projection matrix (ViewParams +0x15c) twice: x and y are
    projected with the unbiased 1/w; z and rhw come from the biased point (z + bias), so only depth moves;
  - otherwise they are projected plainly.
- Drawn as a triangle fan.
- UVs are half-texel inset: u from 0.5/w to (w - 0.5)/w, the same for v.

**Rotatable:** a world-space quad from the object rotation. If m_ClipperPoly ≠ 0, the quad is clipped against the
edges of that world poly (HPOLY → world poly lookup).

## Colour / lighting (native-read: helper 0x2e4c0; the billboard path inlines the same form at 0x30bf4..0x316b2)
- **alpha** = object alpha (+0x33).
- **Without FLAG_NOLIGHT (0x200):**
  - grid = the MainWorld light-grid sample at the sprite position (call 0xfde0 with MainWorld +0x2c), bytes b, g, r;
  - add = `d3d_CalcLightAdd` (strict): dynamic lights, (2c − 255) × 0.7 × falloff;
  - per channel: `c = clamp(obj.c × GlobalLightScale.c + grid.c + add.c, 0, 255)`, rounded.
  - **The light is additive:** the object colour is not modulated by the grid.
- **With FLAG_NOLIGHT:** `c = round(obj.c × GlobalLightScale.c)`, not clamped.
- GlobalLightScale is the raw SceneDesc +0x50 copy (d3d 0x10052a34; soft.ren 0x1003b8d4 and the SDK images do the
  same).
- **Fog:** the CoolFog sampler 0x12e60 writes the vertex **specular** (fog alpha) of every sprite vertex. It is 0xff
  unless CoolFog.
- The canonical `drawsprite.cpp` uses this form since 2026-10-08 (d3d.ren and soft.ren branches). It formerly used
  SceneDesc +0x38 multiplicatively.

## Render state (candidate)
- Blend SRCALPHA / INVSRCALPHA; the states are saved and restored around each sprite.
- FOGENABLE stays as set by the frame.

## Discrepancies in the current source (do not port blindly)
1. **(Fixed 2026-10-08.)** `r_SpriteColor` used SceneDesc +0x38 as a colour multiplier. In Blood II that vector is zero (engine CClientMgr+0x26c
   is only ever zeroed), so this would make lit sprites black. More decisively, **d3d.ren never reads its copy of
   +0x38** (global 0x10052a4c, referenced once, by the frame-setup store at 0x13b4d). The native sprite body uses
   `g_GlobalLightScale` (0x10052a34 = SceneDesc +0x50).
2. `FLAG2_ADDITIVE` / `FLAG2_MULTIPLY` read DObject +0x2c, which in LT1 is m_UserFlags; LT1 has no FLAG2 word. No
   +0x2c sprite test exists in either native body (the only +0x2c access is the light grid's data pointer).
   **Treat additive/multiply sprite blending as absent in Blood II** until shown otherwise.
3. `FLAG_FOGDISABLE` (1<<7) is FLAG_SPRITE_NOZ in LT1's released flags. The source's fog-disable test on that bit is
   suspect.
4. **(Fixed 2026-10-09.)** The object colour was typed as a TLRGB (b, g, r, a), so the source's `.r` read +0x32 and
   swapped the object's red and blue in both the lit and FLAG_NOLIGHT paths (d3d.ren and soft.ren branches). Native
   (0x2e4c0 and soft.ren 0x1ff4d) scales +0x30 by GlobalLightScale.x into vertex red. The canonical source now uses an
   R, G, B, A view.

## Uncertainties
- The exact handling of the sprite animation (frame selection is engine-side; the renderer uses the current frame
  only).
- The texture-binding failure policy.
- Whether chromakey or alpha test is used.
- The HPOLY encoding.
