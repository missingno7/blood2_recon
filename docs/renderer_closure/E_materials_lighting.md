## E. Materials, lighting, special effects, path-tracing readiness

> Published 2026-10-12 from the renderer knowledge-closure pass. The coordinator adjudications X1..X4 in
> [../renderer_closure.md](../renderer_closure.md) take precedence over this section where they differ; corrected
> statements are marked "[X#]". Paths under `build/` name local scratch scanners and are not tracked.

Scope: Blood II 2.1 `d3d.ren` (DX6, IDirect3DDevice3), its engine side (`Client.exe`), and the level data they consume.
Evidence classes as in the closure brief. "B2.0=" means the same bytes exist at the same RVA in `assets/b2.0/d3d.ren`
(and in `assets/b2.1_nightmares/d3d.ren`); this was checked for BuildLightmap 0x361f0, GetPaletteData 0x1ff40,
SetupModelFrameState 0x10840, CalcLightAdd 0x12d40, ApplyGouraudPolyLights 0x9000, ModelPreFrame 0x12840 and
InitSaturateTable 0x369d0 (all identical; B1.0 is a different layout and was not compared).
Scratch disassembly: `build/claude-1012/rclose/scratch_E_materials_lighting/d3d.asm` (all manifest functions).

**Headline facts a new renderer must not get wrong**

1. All shading is 8-bit display-referred arithmetic (0..255, clamped). There is no linearisation step anywhere. Gamma is a
   hardware `IDirectDrawColorControl` setting only (cvar `Gamma`, clamped 40..100). STRICT 0x1bcf0.
   Fog is D3D table fog only; there is no alpha test anywhere; CULLMODE is NONE. STRICT 0x1c9e0 / 0x1bcf0.
2. Light colours are **signed**: each channel contributes `c - (255 - c) = 2c - 255`. A light colour below 128 *darkens*
   (dark lights). This holds for dynamic lightmaps, Gouraud world lights and object/model lights. STRICT + NATIVE.
3. Lightmaps combine as `texture x lightmap x lightScale`, at 1x by default. The **default is two-pass** (`Force1Pass` 0).
   Pass 1 draws the lightmap modulated by the light-scale diffuse. Pass 2 multiplies the base texture into the frame buffer
   (SRCBLEND ZERO, DESTBLEND SRCCOLOR). The `Saturate` cvar (default 0) switches pass 2 to DESTCOLOR/SRCCOLOR, which is 2x.
   The optional one-pass multitexture path is 1x only. STRICT (0xe2b0, 0x3e0a0, 0x1d210).
4. Lightmap texels are 20 world units; per-poly lightmaps are at most 16x16 texels and are packed into 64x64 RGB565 pages. STRICT.
5. Models are not lit by the static lights' positions: they get one ambient term and one *directional* term whose colour is
   the static light-grid sample and whose direction is a **fixed world-space vector** `normalize(0,2,1)` (the negated PreFrame constant) [X1],
   quantised to 16 half-Lambert steps. STRICT + NATIVE.
6. The model light grid is built at level load by the engine from the `Light`/`DirLight`/`ObjectLight` objects in the
   .dat (linear falloff, no occlusion). It is not stored in the level file. STRICT.
7. `SURF_PANNINGSKY` (0x8000) is a **cloud-shadow overlay on ordinary geometry**, not a sky. It is drawn with the
   GLOBALPAN_SKYSHADOW texture in the lightmap stage instead of a lightmap. STRICT.
8. Fullbright is a texture property (DTX_FULLBRITE plus palette indices 246..255), not a surface flag. d3d.ren never
   tests a surface "bright" bit. STRICT + NATIVE.

### E.1 Materials

#### E.1.1 Surface flags (Surface+0x50) actually consumed by d3d.ren

The released Blood II headers (`assets/blood2src/AppHeaders`) define **no** `SURF_*` and no `DTX_*` constants. The
names below come from sibling sources (AVP2/Jupiter `de_world.h`). Only the bits that the Blood II code tests are given
semantics. The values are LT1/B2 values; where AVP2 differs it is said.

| bit | sibling name (AVP2) | B2 renderer/engine behaviour | evidence |
|---|---|---|---|
| 0x4 | SURF_INVISIBLE | poly is not drawn (main world, world models, sky world) | STRICT d3d.ren 0x40340 `r_VLTagPolies` (`test eax,4` at 0x405f2); STRICT 0x3fdd0 `r_DrawWorldRoot` (`flags & 0x14`); NATIVE 0x35d38, 0x3383c, 0x1bc1c |
| 0x8 | SURF_TRANSPARENT | a **world model** whose `m_Polies[0]` surface has it goes to the translucent world-model list; the main-world draw path does not test it | STRICT d3d.ren 0x32c90 `d3d_ProcessWorldModel` (`test ebx,8` at 0x32cf5); NATIVE soft.ren 0x22503 |
| 0x10 | SURF_SKY | poly is queued as a sky-portal poly (`r_AddSkyPoly`) unless `DrawFlat`; not drawn as geometry | STRICT 0x3f490/0x3f820 (`world_visibility.cpp:376,421,533`) |
| 0x20 | SURF_BRIGHT | **never tested by d3d.ren** (whole-image scan of `[poly+0x10]->+0x50` tests: masks 0x4, 0x8, 0x10, 0x14, 0x80, 0x8000 only). Fullbright is resolved at preprocess time (vertex colours / lightmap) or via DTX_FULLBRITE | NATIVE (scan) + INFERENCE |
| 0x80 | SURF_LIGHTMAP | poly has a lightmap: routed to the lightmap queue; the engine reads its lightmap block only when set | STRICT `r_VLTagPolies` routing; STRICT Client 0x1be90 `w_ReadClientData` |
| 0x1000 | SURF_GOURAUDSHADE | set by d3d.ren itself (and 0x80 cleared) when a SURF_LIGHTMAP poly has no lightmap data; nothing in d3d.ren tests it afterwards | NATIVE 0x37628..0x37640 (`and 0xffffff7f`, `or 0x1000`) |
| 0x4000 | (B2 engine name SURF_SPRITEANIMATE) | engine: the surface texture is a .spr (animated texture), frame texture swapped into Surface+0x48 | WRITTEN_UNPROVEN `recon/engine/units/engine_avp2/ClientShell.cpp:256`; AVP2 has no such bit |
| 0x8000 | SURF_PANNINGSKY | cloud-shadow overlay pass (E.1.8); also the model CloudMapLight probe target | STRICT `r_VLTagPolies`, STRICT 0x3da30 `r_DrawSinglePassLMPolies`, STRICT 0x10680 |

Routing of every visible main-world poly (STRICT `r_VLTagPolies`, `world_visibility.cpp:841-852`):
`flags&4` -> skip; no texture -> flat; `flags&0x80` -> lightmap fn; else `flags&0x8000` -> panning-sky fn; else Gouraud fn.
In one-pass mode `g_PanningSkyFn = g_LightmapFn = r_QueueLMSinglePass` (STRICT 0x19110 `r_SetPolyFunctions`).

Surface layout corrections (STRICT Client 0x19a20 `w_LoadWorldBsp`, STRICT d3d 0x37760): Surface+0x24 = lightmap U axis,
+0x30 = lightmap V axis, +0x3c = third LM vector (read from file, not used by d3d.ren as far as checked); the lightmap
**origin is per poly** at WorldPoly+0x20 (read in `w_ReadClientData`). The world file also stores a per-surface RGB
(3 bytes) that `w_LoadWorldBsp` reads and discards, and per-vertex B,G,R baked colours (SPolyVertex+0x14..0x16).

#### E.1.2 DTX flags and texture formats (TextureData+0x14)

| bit | B2 meaning (from d3d.ren) | evidence |
|---|---|---|
| 0x1 | DTX_FULLBRITE: texture uses FORMAT_NORMAL (1555) if it has an alpha bit, else FORMAT_ALPHA; RTexture.m_bFullbrite=1 | STRICT 0x20fb0 `d3d_CreateAndLoadTexture` (`test eax,1` 0x20fe2) |
| 0x2 | **alpha masks** (4-bit per texel mask present): FORMAT_ALPHA (4444 first); the mask nibble is ORed into the top 4 bits | STRICT 0x20fb0 (`test edx,2` 0x20fc0); NATIVE 0x2087c `shl ecx,0xc`, 0x2088f `and ebx,0xf0` in `d3d_TransferTexture` |
| 0x20 | keep the 8-bit/32-bit system copy (no palette conversion path); FORMAT_NORMAL | STRICT 0x20fb0 (`test eax,0x20` 0x20ff0) |

AVP2/Jupiter `dtxmgr.h` uses bit 1 for DTX_PREFER16BIT and has DTX_PREFER4444/5551 at bits 7/8: **those meanings do not
apply to Blood II**. TextureData+0x1c `m_TextureGroup` (clamped to 9) selects `GroupOffsetN`; first mip used =
clamp(`MipmapOffset` + `GroupOffset[group]`, 0, 3) further clamped to nMipmaps-1; `m_nMipmapsToUse` (0 = 4). STRICT 0x20fb0.

Device formats (STRICT `d3d_Get*TextureFormat`, first enumerated 16-bit match wins):

| role | preference order |
|---|---|
| FORMAT_ALPHA | 4444, 1555, 8332 |
| FORMAT_NORMAL | 1555, 565, 4444, 8332; with `g_bNoFullbrites` (PowerVR) 555, 4441 |
| FORMAT_PALETTIZED | 8-bit palettised, only for textures using the master palette (or `MasterPaletteMode 1` nearest-colour remap, squared RGB distance) |
| FORMAT_INTERFACE | 1555, 4444, 8332 (2D surfaces) |
| FORMAT_LIGHTMAP | 565, 1555, 4444, 8332 |

Small mips are tiled across the whole surface; SQUAREONLY devices get square surfaces. STRICT 0x20bf0 / NATIVE 0x20460.

#### E.1.3 Palette to 16-bit conversion (STRICT d3d.ren 0x1ff40 `d3d_GetPaletteData`; B2.0=)

Per channel, for each of the two formats (ALPHA and NORMAL):
`v = min(255, round((c + (1 << (bits-1))) * ColorScale))`, then `((v >> rshift) << lshift) & mask`, where `bits` is the
channel width of the target format (5 or 6 for 565). NATIVE 0x20026..0x20088: `mov ecx,[fmt+0x2c]; dec ecx; shl eax,cl`
(round = 16 for a 5-bit channel), `add eax,edx; fild; fmul [ColorScale]`. The bias is **+16/+32 on an 8-bit value** (not a
half-LSB), so palette black becomes 2/31 in 555: classic parity needs this lift. Then entries 246..255 of each table get
the format's alpha mask ORed in (NATIVE 0x201da `lea eax,[eax+edx*2+0x1ec]` .. `+0x200`). `ColorScale` default 1.0.

#### E.1.4 Fullbright

- Texture side: DTX_FULLBRITE textures keep alpha=1 exactly on palette indices 246..255 (1555). STRICT (above).
- On a fullbrite texture the texture alpha is a fullbright mask, not transparency. It is applied three different ways
  (E.1.13):
  - two-pass world (the default): `tex*a + dst*tex` (STRICT 0xe2b0);
  - Gouraud world: additive `tex*a` (0x22ae0);
  - models: lerp(lit, tex, a) via DECAL.
- One-pass world: the queue is kept and redrawn with stage 1 disabled and ALPHABLEND 1, but the blend factors are
  inherited (STRICT 0x3da30; WRITTEN_UNPROVEN 0x3b0a0 body).
- All fullbright passes turn fog off.
- Models: when `ModelFullbrite` (default 1) and the bound skin is fullbrite and the model is not alpha-blended, the mesh
  is submitted with a fullbright pass hint; `ShowFullbriteModels` debug. NATIVE 0x2940e..0x29482.
- `g_bNoFullbrites` (set for PowerVR-class devices, `d3d_init.cpp:283`) disables the alpha bit formats.
- Surface "bright" bit: see E.1.1 (not a runtime concept in d3d.ren).

#### E.1.5 Transparency, alpha masks, chroma key

- Object translucency = object colour alpha byte (DObject+0x33) < 255: models and polygrids go to translucent lists;
  world models use the first-poly 0x8 surface flag. STRICT `d3d_ProcessWorldModel`, see renderer.md A10.
- 4-bit alpha masks (DTX bit 0x2): low nibble = even texel, high nibble = odd texel, expanded into a 4444 alpha nibble.
  NATIVE `d3d_TransferTexture`. Palette entries 246..255 already carry alpha 0xF in the ALPHA table, so they are opaque
  regardless of the mask (side effect of E.1.3; INFERENCE from the two STRICT/NATIVE steps).
- TextureData+0x1e/0x1f (alpha cut-off/average) are read only by soft.ren. **d3d.ren never enables alpha test** (no
  ALPHATESTENABLE/ALPHAREF write anywhere; COLORKEYENABLE 0): alpha masks work only through blending in translucent or
  fullbright passes; opaque passes ignore alpha. NATIVE whole-image call-site survey.
- `FLAG_SPRITECHROMAKEY` is "disabled.. doesn't do anything anymore" (RELEASED `basetypes_de.h:296`).

#### E.1.6 Additive blending / light add

- Camera light add (SceneDesc+0x5c, screen flash): after the scene, a full-viewport TL quad with colour
  `(uint8)(add*255)` (no clamp), Z off, fog off, ONE/ONE; skipped if every channel < 0.001 or `LightAddPoly`=0 or the
  device lacks ONE/ONE (`g_bAdditiveBlend`). WRITTEN_UNPROVEN `d3d_draw.cpp:479` called from STRICT 0x19970 `d3d_RenderScene`.
- Light-add polygon pass states: SRCBLEND SRCALPHA, DESTBLEND ONE (unless kept); `InvertHack` swaps stage-0 COLOROP to
  MODULATEALPHA_ADDCOLOR. STRICT 0x240e0 `d3d_SetLightAddStates`, 0x24130.
- There is no per-surface additive flag in the B2 renderer (AVP2's SURF_ADDITIVE 1<<19 is never tested). NATIVE scan.

#### E.1.7 Environment mapping / chrome

| item | behaviour | evidence |
|---|---|---|
| env texture | RenderStruct+0xdc, set by console `EnvMap <tex>`; Blood II sets it from WorldProperties `EnvironmentMap` and turns `EnvMapEnable 1` only at DETAIL_HIGH | NATIVE Client 0x17926; RELEASED `ClientShellDLL/BloodClientShell.cpp:2353-2363`, `ObjectDLL/WorldProperties.cpp:61` |
| model chrome enable | `(objFlags & 0x20 FLAG_ENVIRONMENTMAP) && EnvMapEnable && RenderStruct+0xdc` | NATIVE d3d.ren 0x11266..0x11294 |
| chrome pass | env map drawn first, then the skin with ALPHABLEND SRCALPHA/INVSRCALPHA over it (skin alpha = mask); `EnvMapAll` forces env-only on all models | WRITTEN_UNPROVEN `d3d_model_backend.cpp:262-290` (native call sites 0x29615, 0x2996c, 0x29af6) |
| env UVs | `u = (n . row0(view-model 3x3)) * (1/254)/EnvScale + EnvPanSpeed*camPos.x + 0.5`, `v` likewise with row1 and camPos.z; n = byte vertex normal | STRICT 0x19970 (`EnvUAdd/EnvUScale` set-up); WRITTEN_UNPROVEN `d3d_model_core.cpp:528` |
| polygrid | base pass unless FLAG_ENVIRONMENTMAPONLY (0x20); second pass with the grid's own env map (PolyGrid+0x148) | WRITTEN_UNPROVEN `d3d_polygrid_queues.cpp:485-500`; RELEASED `basetypes_de.h:306` |

#### E.1.8 Panning textures: GLOBALPAN_SKYSHADOW (cloud shadows) and GLOBALPAN_FOGLAYER

- RenderStruct+0xe0 GlobalPan[2] {texture, xOffset, zOffset, xScale, zScale}; index 0 SKYSHADOW, 1 FOGLAYER (RELEASED
  `de_codes.h:37-39`). Blood II sets only SKYSHADOW from WorldProperties PanSky/PanSkyTexture/Offset/Scale (defaults 10)
  (RELEASED `BloodClientShell.cpp:2370-2381`, `WorldProperties.cpp:53-58`). **No d3d.ren code reads GlobalPan[1]**
  (INFERENCE: only `g_pPanningSkyInfo = RenderStruct+0xe0` and fields +4..+0x10 of entry 0 are referenced).
- SURF_PANNINGSKY polys: lightmap stage bound to the cloud texture, `lmUV = uvScale(stage1) / scale + offset` in world
  x/z; the base texture is in stage 0 (MODULATE). STRICT 0xabc0 `r_UpdatePanningSkyUV`, 0x3da30; WRITTEN_UNPROVEN 0x3c3f0.
  In two-pass mode (the default) the separate `r_QueuePanningSkyPoly`/`r_DrawPanningSkyPolies` path is used (STRICT 0xab60,
  0x9430): the cloud map is drawn in place of the lightmap in pass 1, and the texture pass then multiplies over it.
- CloudMapLight (default 1): a model standing on a SURF_PANNINGSKY floor (vertical 200-unit probe) has its directional
  term scaled by `clamp((objY - hitY)*0.0025 + cloudIntensity[x,z]/255, 0.2, 1)`. STRICT 0x10680.

#### E.1.9 Animated surfaces: texture effects and sprite textures (engine side)

Per-surface effect record in the .dat (`bHasEffect`, effect name, parameter string; STRICT Client `w_LoadWorldBsp`).
Effects edit the surface texture vectors O/P/Q each frame and the engine regenerates SPolyVertex U/V
(STRICT Client 0x10c10 `cs_UpdateSurfaceEffects`; the renderer sees only new UVs):

| effect | params | update (per frame, dt = frame time) | evidence |
|---|---|---|---|
| Pan | uSpeed, vSpeed | off += dt*speed; O = O0 + P0*offU + Q0*offV | STRICT Client 0x22aa0 InitPan; WRITTEN_UNPROVEN 0x22c50 Pan_Update |
| Rotate | (origin flag), speed | angle += dt*speed; P,Q = Rot(normal=P0xQ0, angle)*(P0,Q0) | WRITTEN_UNPROVEN 0x22d40/0x22dc0 |
| Warble | speedP, speedQ | P = P0*(cos(a)+1.2), Q = Q0*(sin(b)+1.3), b starts 0.5 | STRICT 0x23000 Warble_Init; WRITTEN_UNPROVEN 0x23060 |

Animated textures (surface flag 0x4000) are sprite files whose current frame texture is swapped into Surface+0x48.
Model "warble" (`ModelWarble`, Blood II forces it 0; WarbleScale/Speed) scales model vertices by a 32-entry sine table
(STRICT 0x12a60 `r_SetupWarbleTable`, 0x10d10). No texture-matrix or shader effects exist.

#### E.1.10 Sky

SURF_SKY polys only define the sky portal (clip extents); the sky is the `FLAG_SKYOBJECT` objects (SceneDesc+0xa0)
drawn in a separate pass inside SkyDef (SceneDesc+0x70) scaled by `SkyScale`; sky fog uses `SkyFogNearZ/FarZ`.
STRICT 0x2e280 `r_DrawSky`, 0x2cd60. No sky material/HDR data exists. (Details belong to the sky section.)

#### E.1.11 Water / PolyGrids / containers

PolyGrid: per-vertex heights (signed/unsigned via FLAG_UNSIGNED) indexed into a 256-entry colour table, pan
(xPan/yPan), texture scale, alpha = object alpha, optional env pass (E.1.7). Water volumes are VolumeBrush containers
(OT_CONTAINER 9): Viscosity, Current, Damage, FogEnable/FogColor/FogNearZ(-100)/FogFarZ(300) applied by the game when the
camera is inside, and a generated PolyGrid surface (SurfaceColor1/2, SurfaceAlpha 0.7, NumSurfacePolies).
RELEASED `ObjectDLL/VolumeBrush.cpp:32-58`; WRITTEN_UNPROVEN `d3d_polygrid_queues.cpp`. No refraction, IOR, absorption.

#### E.1.12 Model skins and object render flags (RELEASED `basetypes_de.h:269-326`, consumption as cited)

| flag | value | renderer use |
|---|---|---|
| FLAG_SHADOW | 1<<1 | model casts the projected shadow (E.2.9) |
| FLAG_MODELTINT | 1<<2 | 2-pass tint with power-of-two colour scale (header comment); `TintModels` cvar 0x4e190 read at NATIVE 0x11343 |
| FLAG_MODELGOURAUDSHADE / FLAG_ROTATEABLESPRITE | 1<<3 | type-dependent |
| FLAG_GLOWSPRITE | 1<<5 | sprite shrinks near the viewer |
| FLAG_ENVIRONMENTMAP / FLAG_ENVIRONMENTMAPONLY | 1<<5 | model chrome / polygrid env-only (E.1.7) NATIVE 0x11269 |
| FLAG_SPRITEBIAS / FLAG_REALLYCLOSE | 1<<6 | Z bias / PV-weapon clip planes (`ReallyClose` planes, NearZ) |
| FLAG_SPRITE_NOZ | 1<<7 | no Z for sprites (lens flares) |
| FLAG_NOLIGHT | 1<<9 | model/sprite colour = object colour x light scale (+ModelAdd for models), no grid/dynamic light. STRICT 0x10840; NATIVE 0x2e4e1 |
| FLAG_SKYOBJECT | 1<<12 | excluded from the normal pass (STRICT `r_CollectLeafObjects` `!(flags & 0x1000)`) |
| FLAG_SOLIDLIGHT | 1<<4 (lights) | "FastLight" hard-edged dynamic lightmap fill (E.2.2) NATIVE 0x363ca |
| FLAG_FOGLIGHT | 1<<7 (lights) | carves the 400-unit fog byte grid (E.2.8) |
| FLAG_ONLYLIGHTWORLD, FLAG_DONTLIGHTBACKFACING, FLAG_CASTSHADOWS | lights | no reader found in d3d.ren (INFERENCE; `d3d_CalcLightAdd` has no ONLYLIGHTWORLD test, comment in `3d_ops.cpp:8`) |

#### E.1.13 Blend and render-state table

Survey: all 291 SetRenderState / SetTexture / SetTextureStageState call sites. The decoded list is in
`scratch_E_materials_lighting/rs/calls.txt`. Enum values come from the DX `d3dtypes.h` in
`assets/external/gh_ltjs/ltjs/directx/include` (DX7 header; the DX6 values are unchanged).

**Global defaults** (STRICT 0x1c9e0 `d3d_SetDefaultRenderStates`, called from STRICT 0x1d210 `d3d_InitDevice`):
- Stage 0/1 TEXCOORDINDEX 0/1. FOGTABLEMODE LINEAR. FOGENABLE 0.
- **CULLMODE NONE**: the world is culled in software.
- COLORKEYENABLE 0. ZENABLE 1, ZWRITE 1, ZFUNC LESSEQUAL. SPECULARENABLE 0. SHADEMODE GOURAUD.
- Perspective correction on. DITHER on. Legacy TEXTUREADDRESS WRAP. WRAPU/V 0. FILLMODE SOLID.
- Legacy MIPMAPLODBIAS = `MipmapBias`.

STRICT 0x16750 `d3d_SetTextureStates2D` sets stage 0 COLOROP/ALPHAOP MODULATE(TEXTURE, DIFFUSE). If `UseDX6Commands` = 0
it sets the legacy TEXTUREMAPBLEND MODULATEALPHA instead.

**Per frame** (STRICT 0x1bcf0 `d3d_ReadExtraConsoleVariables`): MIN/MAG = `Bilinear` ? LINEAR : POINT; **MIPFILTER is
always POINT**; DITHER = `Dither`; fog states as in E.2.8.

**Never set anywhere:** ALPHATESTENABLE, ALPHAREF, ALPHAFUNC, TEXTUREFACTOR, ZBIAS, FOGVERTEXMODE, D3DTSS_ADDRESS*, and
any texture stage >= 2.

**Lightmap pass selection** (STRICT 0x1d210): one-pass is used only if `Force1Pass` = 1, ValidateDevice succeeds and
MaxSimultaneousTextures > 1. Otherwise the log says "Using 2 pass lightmapping." and the normal and lightmap stages are
both 0.

| path | states | evidence |
|---|---|---|
| two-pass lightmap, pass 1 (default) | lightmap in stage 0 (the cloud map for SURF_PANNINGSKY polys), MODULATE x diffuse (= light scale x 255), opaque | WRITTEN_UNPROVEN 0xcb80 `r_DrawLMDualPass`; STRICT 0x220d0 sets FLUSHBATCH before a lightmap upload |
| two-pass, pass 2 (texture x frame) | ALPHABLEND 1; SRCBLEND = `Saturate` ? DESTCOLOR : ZERO; DESTBLEND SRCCOLOR; vertex colour 0xFFFFFFFF; fog stays on in both passes | STRICT 0xe2b0 (NATIVE 0xe2d8..0xe310) |
| two-pass fullbright batches | SRCBLEND SRCALPHA, DESTBLEND SRCCOLOR, giving `tex*a + dst*tex` | STRICT 0xe2b0 (0xe4e8, 0xe65e) |
| one-pass lightmap (`Force1Pass`) | stage 0 MODULATE(TEXTURE, DIFFUSE); stage 1 MODULATE(TEXTURE, CURRENT); `LightmapsOnly` gives SELECTARG1 | STRICT 0x3e0a0, 0x3e190 |
| one-pass fullbright | ALPHABLEND 1, stage 1 DISABLE; **SRC/DESTBLEND are not set (inherited)** | STRICT 0x3da30 |
| Gouraud world polys | opaque draw; `d3d_SetLightAddStates(0)` sets SRCALPHA/ONE; with `InvertHack`, stage 0 COLOROP is MODULATEALPHA_ADDCOLOR and is unset to SELECTARG1 | STRICT 0x240e0, 0x24130 |
| Gouraud fullbright second pass | fog off, diffuse 0xFFFFFFFF, ALPHABLEND 1 with SRCALPHA/ONE: additive `tex*a` | WRITTEN_UNPROVEN 0x22ae0 (sites 0x2404e..0x240c5) |
| solid models | SRCALPHA/INVSRCALPHA preset; the indexed path sets CULLMODE CCW around DrawIndexedPrimitive, then NONE; FLAG_MODELWIREFRAME sets FILLMODE WIREFRAME | STRICT 0x29c10; WRITTEN_UNPROVEN 0x5250 |
| translucent objects (models, particles, polygrids, line systems, translucent world models, sprites) | ALPHABLEND 1, ZWRITE 0, SRCALPHA/INVSRCALPHA; alpha = texture alpha x diffuse alpha (object +0x33) | STRICT 0x168a0 `d3d_SetTranslucentObjectStates`, 0x29d80 `d3d_FlushObjectQueues` |
| model fullbright | only if the device lacks ZBUFFERLESSHSR, `ModelFullbrite` is on, the skin is fullbrite and current ALPHABLEND == 0; legacy TEXTUREMAPBLEND DECAL, ALPHABLEND 1, fog off, giving lerp(lit, tex, texA) | NATIVE 0x29406..0x29482, 0x55f8..0x5708 |
| model tint (FLAG_MODELTINT, `TintModels`, alpha 255) | pass 1 with light colour 0; pass 2 shifts vertex RGB right by 0/1/2/3/7 according to the object colour bytes, ALPHABLEND 1 | NATIVE 0x5555, 0x55d3 |
| chrome | pass 1 env map, opaque; pass 2 skin with ALPHABLEND 1, SRCALPHA/INVSRCALPHA; `EnvMapAll` draws the env map only | NATIVE 0x2963a..0x2969a, 0x299b0 |
| model shadow | texture off, fog off, SHADEMODE FLAT, ALPHABLEND 1 SRCALPHA/INVSRCALPHA, ZWRITE 1, colour alpha<<24 (black); no stencil | NATIVE 0x28698..0x29162 |
| sprites | translucent states only (**no additive sprites**); the FLAG_SPRITE_NOZ list is drawn with ZENABLE 0 | STRICT 0x30630 `d3d_DrawSprites` |
| line systems | texture off, fog off around the draw | STRICT 0x247c0 unit (0x2486e..0x24919) |
| sky | ZWRITE 0, ZENABLE 0, fog range = SkyFogNearZ/FarZ, stage 1 DISABLE; sky world models are translucent if their surface has 0x8, otherwise SRCALPHA/ONE | NATIVE 0x1b9e1..0x1bcd9 |
| camera light add | fog off, Z off, ALPHABLEND ONE/ONE, 6-vertex TL list, colour 0x00RRGGBB; the quad's z/rhw/uv are uninitialised stack | NATIVE 0x194a5..0x1963d |

#### E.1.14 Normalised material description (proposal; original semantics only)

```
struct LT1Material {                 // one per Surface (world) or per object draw (model/sprite/polygrid)
  // texture
  TextureRef base;                   // SharedTexture; mip bias = clamp(MipmapOffset + GroupOffset[group],0,3)
  bool  fullbrite;                   // DTX 0x1: alpha bit on palette 246..255 => extra unlit pass over those texels
  bool  alphaMask4;                  // DTX 0x2: 4-bit alpha (4444)
  uint8 paletteBias;                 // classic: +2^(bits-1) before ColorScale (E.1.3)
  // world surface
  enum  Lighting { Lightmap, Gouraud, Flat, CloudShadow } lighting;   // from 0x80 / 0x8000 / no-texture routing
  bool  invisible, skyPortal, translucentWM;                          // 0x4, 0x10, 0x8 (world models)
  LightmapRef lightmap;              // 565, <=16x16 texels, 20 units/texel, origin per poly, U/V axes per surface
  TexEffect effect;                  // None|Pan(u,v)|Rotate(speed)|Warble(p,q)|SpriteAnim
  // object
  uint8 rgba[4];                     // object colour; a<255 => translucent list
  uint32 objectFlags;                // FLAG_* (NOLIGHT, ENVIRONMENTMAP, MODELTINT, GLOWSPRITE, SPRITE_NOZ, ...)
  TextureRef envMap;                 // RenderStruct+0xdc (models) or PolyGrid+0x148
  // optional, externally supplied (never derived from LT1 data)
  struct Pbr { float roughness, metallic; TextureRef normal, emissive; float emissiveScale; } *pbr;
};
```

### E.2 Lighting

#### E.2.1 Static lightmaps

| aspect | fact | evidence |
|---|---|---|
| file data | per BSP, client section: uint32, then per poly a DVector LM origin (WorldPoly+0x20), then size, then for each SURF_LIGHTMAP poly: uint8 w, uint8 h, w*h WORD texels | STRICT Client 0x1be90 `w_ReadClientData` |
| texel format | RGB565 (renderer decodes 0xf800/0x07e0/0x001f) | NATIVE d3d 0x3665f, 0x366c1, 0x36706 |
| texel spacing | 20 world units: `lmUV = (dot(P - polyOrigin, LMaxis) * 0.05 + 0.5) * uvScale` | STRICT 0x37760 `d3d_BuildWorldLightmapVertex`, 0x37830 |
| per-poly size | buckets 2/4/8/16; dynamic relight only for <=16x16 | NATIVE 0x1004ea90 table; STRICT 0x220d0 `d3d_BindLightmap` |
| pages | 64x64 texels, 0x2000 bytes, FORMAT_LIGHTMAP, managed texture (caps2 0x14), 4x4-texel occupancy bitmap (128 bytes), linked on RenderContext+0 | STRICT 0x36a60 `d3d_CreateLightmapPage`; WRITTEN_UNPROVEN 0x37050 packer |
| no data | SURF_LIGHTMAP poly without data -> flags `&~0x80 | 0x1000` (falls back to Gouraud) | NATIVE 0x37628 |
| combine | default two-pass: LM x diffuse(light scale x255), then frame x texture (ZERO/SRCCOLOR; `Saturate` 1 -> DESTCOLOR/SRCCOLOR = 2x). One-pass (`Force1Pass`): stage0 TEXTURE x DIFFUSE, stage1 lightmap x CURRENT MODULATE; `LightmapsOnly` -> SELECTARG1 | STRICT 0xe2b0, 0x3e0a0, 0x1d210 |
| filtering | `Bilinear` (default 1) LINEAR else POINT; stage 1 LINEAR in one-pass; mip filter POINT; address WRAP (never clamp) | STRICT 0x1bcf0, 0x1c9e0, 0x1d210 |
| precision | 16-bit storage end to end; no overbright | STRICT |

#### E.2.2 Dynamic lights into lightmaps (d3d.ren 0x361f0 `d3d_BuildLightmap`, NATIVE; B2.0=; reconstruction WRITTEN_UNPROVEN `d3d_dynamic_lightmap.cpp`)

For a lightmapped poly with dynamic lights (WorldPoly+0x18 chain), the poly's rectangle is blitted from its static page into
a system texture of the size class (4/8/16), modified, `Load`ed into an LRU video texture and bound (STRICT 0x220d0).
Per light, per texel (texel world position = polyOrigin + i*20*U/|U| + j*20*V/|V|, NATIVE constant 20.0 at 0x59134):

```
d2 = |texel - lightPos|^2
if d2 < r^2:
   if FastLight || (light.flags & 0x10 FLAG_SOLIDLIGHT): texel = light colour as 565       (hard fill)
   else: k = LUT[ (int)((1 - d2/r^2) * 63) ]           // NATIVE 0x36651 fsubr 1.0, fmul 63.0, truncating fistp
         ch = clamp(ch8 + ((k * ((2c - 255) << 16)) >> 32), 0, 255)     // NATIVE 0x36372..0x363b8, imul 0x366a3
LUT[i] = (int)(min(1, LightSaturate * i/63) * 65536)   // STRICT 0x369d0 r_InitSaturateTable, from STRICT d3d_RenderScene
```
Falloff is quadratic in distance (`1 - d^2/r^2`), 64 steps; `LightSaturate` (default 1) steepens it. Lights accumulate
sequentially on the 8-bit (565-decoded) values.

#### E.2.3 Gouraud world lighting (vertex colours)

- Static: SPolyVertex+0x14 B,G,R baked by the preprocessor, read from the file (STRICT Client `w_LoadWorldBsp`);
  mapped through `g_LightScaleMaps[ch][v] = (v * scale16.16) >> 16` (STRICT 0x19970 builds the tables; NATIVE
  readers 0x22b62, 0x961f, 0x2c8bb, 0x338d2, 0x3c44c, 0x1a4d0).
- Dynamic: per light with |plane distance| < r, per vertex within r:
  `c += (1 - d/r) * (2*lc - 255)`, clamped 0..255. NATIVE 0x9000 (`fsubr [255.0]` 0x9099, `call sqrt` 0x9162,
  `fdiv` 0x90eb); same body for lightmapped polys' vertex colours at 0x378d0. Linear falloff, no 0.7 factor, no N.L.

#### E.2.4 Model light grid (MainWorld+0x2c LightTable)

- Built at load (STRICT Client 0x1b1a0 `w_CreateLightTable`, 0x1b380 `w_InitLightTableFromLightObjects`, 0x43040
  `ParseAmbientLight`): world box +-300, cell = `LightTableRes` (engine default 350), initialised to the WorldInfo
  `AmbientLight r g b`; then every `Light`, `DirLight`, `ObjectLight` object whose `LightObjects` (default TRUE) is set adds
  `colour * (1 - d/r)` (colour = `LightColor` or `InnerColor`, radius `LightRadius`, `Pos`), clamped per cell. NATIVE
  Client 0x1b780 `w_LightLightTable` (`fsqrt` 0x1b919, `fdiv` 0x1b92b, `fsubr` 0x1b964). **No occlusion: light passes
  through walls.** Grid colour bytes stored b,g,r,pad.
- Sampling: trilinear, integer cell clamped to Dims-1 but the +1 neighbours are read unconditionally (edge over-read;
  the +-300 margin keeps it inside in practice). STRICT d3d 0xfde0 `w_GetLightVal`.

#### E.2.5 Object dynamic light (models and sprites) (STRICT 0x12d40 `d3d_CalcLightAdd`)

`add += (2*lc - 255) * 0.7 * (1 - d/r)` over all dynamic lights with d < r, using the object position (no per-vertex
term, no N.L). `DynamicLight` cvar gates it.

#### E.2.6 Model lighting model (STRICT 0x10840 `ours_SetupModelFrameState`, 0x10680; NATIVE 0x10e70..0x11080; B2.0=)

```
A = (opaquePath ? 0 : objRGB) + ModelAdd(SceneDesc+0x1c)
if FLAG_NOLIGHT: A = clamp(A*lightScale,0,255); D = (255 - A)*lightScale
else:
  A = clamp((A + CalcLightAdd) * lightScale, 0, 255)
  D = min((gridSample + ModelDirAdd(SceneDesc+0x28)) * lightScale, 255 - A)    // per channel
  D *= cloudFactor (E.1.8)
(model hook may edit A via ModelHookData.m_LightAdd before D is formed)
table[k] = A + k * D/16, k = 0..15                          // NATIVE 0x10efd fmul [0x571cc]=0.0625
vertex colour = table[(dot(n_byte, Lnode_1024) + 0x20000) >> 14]   // NATIVE 0x1104f..0x11076
Lnode = node-space normalize(-InvView3x3 * normalize(0,-2,-1))     // STRICT 0x12840 d3d_ModelPreFrame; WRITTEN_UNPROVEN model_core.cpp:877
// [X1] "InvView" (ViewParams +0x9c) is the world->camera matrix and the node pose is (+0x9c)*obj*node, so the view
// rotation cancels: Lnode is the WORLD direction normalize(0,2,1) expressed in node space (camera-independent).
```
So the light direction is fixed relative to the camera (from above and in front), and the shading is a 16-level
half-Lambert ramp from A (back-facing) to A + 15/16 D (facing). ModelAdd = ambient add, ModelDirAdd = add to the
directional term (RELEASED WorldProperties `ModelAdd`, `ModelDirAdd`).

Sprites (NATIVE 0x2e4c0): `colour = objRGB*lightScale + gridSample + CalcLightAdd`, clamped; FLAG_NOLIGHT branch
0x2e656 uses objRGB*lightScale only.

#### E.2.7 Global light scale, camera light add

SceneDesc+0x50 `m_GlobalLightScale` (0..1 per channel; ClientDE Get/SetGlobalLightScale). Applied as: byte LUTs for
Gouraud/polygrid/sky vertex colours; diffuse colour of lightmapped and fullbright polys (`g_FrameLightColorPacked`
= round(scale*255), STRICT via `d3d_BuildWorldLightmapVertex`); multiplier on model A/D terms. SceneDesc+0x38/+0x44 are
copied and never read (see renderer_port_abi.md). Camera light add: E.1.6.

#### E.2.8 Fog

- Device fog: `FogEnable`, `FogR/G/B` (default 255), `FogNearZ` (0), `FogFarZ` (2000), `SkyFogNearZ/FarZ` for the sky
  pass. Forced off when the device lacks raster cap 0x100 (D3DPRASTERCAPS_FOGTABLE) or when FogNearZ == FogFarZ
  (STRICT 0x1bcf0; NATIVE 0x1be0d..0x1be44).
- **Table fog only**: FOGTABLEMODE LINEAR, with FOGTABLESTART/END = FogNearZ/FarZ in world units. This only works on
  drivers that do W-fog. FOGCOLOR = 0xFF000000|R<<16|G<<8|B. There is no vertex or specular fog. `CoolFog` switches
  FOGTABLEMODE to NONE. The sky pass swaps in SkyFogNearZ/FarZ.
- Fog stays on in both lightmap passes, so the fog colour is multiplied by itself. The fullbright, shadow,
  line-system and light-add passes turn fog off.
- Values come from WorldProperties (RELEASED `WorldProperties.cpp:42-48`; defaults FogColor 127, NearZ 1, FarZ 5000)
  and from VolumeBrush fog while inside water (RELEASED).
- Fog-light volume ("CoolFog", default 0): the engine keeps a byte grid (400-unit cells, box +-300, init 0xFF) that
  FLAG_FOGLIGHT lights carve: `cell -= (uint8)(d/r*255)` saturating at 0 (STRICT Client 0x5be40 `OnFogLightPacket`,
  0x1b080 `w_InitFogTable`); world vertex alpha byte SPolyVertex+0x17 = trilinear sample (`RelightWorldPoints`);
  d3d.ren samples it at the camera (`(255-s)*3/8`) and at models/sprites (0x12e60). Exact use of the result in the
  draw states is OPEN (E-open-3).

#### E.2.9 Shadows

Model shadows only (no world shadows at runtime): for up to `MaxModelShadows` (default 1) models with FLAG_SHADOW and
camera distance <= 1500, a vertical 3000-unit ray finds the floor plane (STRICT 0x126d0); the model is flattened onto
that plane with the projection matrix `(n.d)I - d n^T` (translation d*planeDist) (STRICT 0x12740) using fixed
directions set per frame (STRICT 0x12840: (0,-2,0), (0,-1,-1), (-2,-2,-2), (2,-2,-1) normalised); `ShadowZRange` 17,
`ShadowLodOffset` 100. Drawn black (colour alpha<<24), untextured, flat, SRCALPHA/INVSRCALPHA, fog off, **Z write on**,
no stencil (NATIVE 0x28698..0x29162). `ShadowLight` cvar has no reader (NATIVE scan).

#### E.2.10 Colour space and gamma

All terms are 0..255 integers or floats clamped to 0..255 and stored as 8-bit (vertex colour) or 5/6-bit (lightmap)
values; there is no gamma decode/encode, no HDR, and the D3D combiners clamp. `Gamma` (default 100, 1.0 is coerced to 100,
clamped 40..100) is sent to `IDirectDrawColorControl::SetColorControls` with DDCOLOR_GAMMA (NATIVE 0x1bd01..0x1bdf6:
struct {0x28, 0x20, ..., lGamma at +0x1c}, vtable +0x10, error string "Error changing gamma (0x%x)").
A port reproduces classic output by doing all lighting arithmetic in display (sRGB-like) space with 8-bit quantisation;
a modern path may linearise but must document it as an extension.

#### E.2.11 Renderer console variables relevant to materials/lighting (NATIVE table d3d.ren 0x4e194, 20-byte records {name, int*, float*, default})

| cvar | default | | cvar | default |
|---|---|---|---|---|
| LightMap | 1 | | DynamicLight | 1 |
| FastLight | 0 | | LightSaturate | 1.0 |
| LightModels | 1 | | ModelFullbrite | 1 |
| ColorScale | 1.0 | | MasterPaletteMode | 0 |
| MipmapOffset / GroupOffset0..9 | 0 | | MipmapBias / MipmapDist | 0 / 375 |
| Bilinear | 1 | | Dither | 1 |
| EnvMapEnable / EnvMapAll | 0 / 0 | | EnvScale / EnvPanSpeed | 1.0 / 0.0005 |
| CloudMapLight | 1 | | SkyScale | 1.0 |
| FogEnable | 0 | | FogR/G/B | 255 |
| FogNearZ / FogFarZ | 0 / 2000 | | SkyFogNearZ / SkyFogFarZ | 0 / 2000 |
| CoolFog | 0 | | Gamma | 100 |
| MaxModelShadows | 1 | | ShadowZRange / ShadowLodOffset | 17 / 100 |
| ModelWarble | 0 | | WarbleScale / WarbleSpeed | 0.92 / 25 |
| LightAddPoly | 1 | | InvertHack | 0 |
| Force1Pass / Force2Pass | 0 / 0 | | LightmapsOnly | 0 |
| TintModels | 1 | | ShowFullbriteModels | 0 |

Registered but with no direct reader in d3d.ren (NATIVE scan): `Texture4444`, `BumpMap`, `ShadowLight`, `BrightRamps`,
`SoftBrightScale` (soft.ren), `Saturate` except one read at 0xe2db.

### E.3 Static lighting in the D renderer (D:/Prog/LithTech-1-Renderer) -- audit

The lightmaps are baked by Monolith's preprocessor, which is **not** part of any shipped binary; no original code for
the bake exists. The D renderer's `static_lighting.d` / `world_file.d` read the static lamp objects from the .dat and use a
formula fitted by `tools/lighting_fit.py` against the shipped lightmaps.

Fitted formula (D: `static_lighting.d:7-9`, `modernisation.md:49-58`):
`texel = AmbientLight + sum over lamps facing the texel and not occluded of LightColor x BrightScale x (1 - d/r) x cone`,
`cone = (cos t - cos(FOV/2)) / (1 - cos(FOV/2))` for DirLight, 1 for Light; 0..255 display-space units; no N.L.

Reproduction for this closure: `lighting_fit.py` as shipped needs a runtime `d_DumpLighting` dump, so it was **not** run
as is. Its unmodified `main()` was run on DRLM records rebuilt in memory from the .dat inside `D:/Prog/blood2_check/BLOOD2.REZ`
(layout from STRICT Client `w_LoadWorldBsp`/`w_ReadClientData`); no game launch, no asset bytes written. Scripts and
numeric results: `build/claude-1012/rclose/scratch_E_materials_lighting/dfit/` (offline_fit.py, extra_checks.py, *_fit.txt).

| measure | 04_STEAMTUNNELS | 02_CITYHUB |
|---|---|---|
| lightmapped polys / texels | 15,447 / 381,665 | 8,559 / 227,454 |
| ambient (median of unreached texels) vs info-string `AmbientLight` | 8,20,16 vs 10 20 20 (= 565 truncation) | 16,20,16 vs 17 23 23 (= 565 truncation) |
| `1-d/r` fit: scale, mean abs error (ratio units) | 0.967, 0.031 | 1.027, 0.038 |
| `1-d^2/r^2` / `(1-d/r)^2` / `(1-d/r)^1.5` error | 0.068 / 0.161 / 0.078 | 0.049 / 0.185 / 0.092 |
| `(1-d/r)*N.L` error | 0.172 | 0.184 |
| sibling Quartic `(1-d^2/r^2)^2` (x N.L) | 0.053 (0.214) | 0.084 (0.288) |
| DirLight `(1-d/r)*cone` scale, error | 0.980, 0.011 (n=2353) | 0.875, 0.007 (n=16) |
| facing texels that read as shadowed | 28% | 30% |

Classification of the D renderer's conclusions:

| # | conclusion | class (brief labels) | pointer |
|---|---|---|---|
| 1 | .dat object section layout (version, object offset; per object WORD len, class, props; per prop name, BYTE type, DWORD flags, WORD len, value) | directly established from original code: STRICT Client 0x1b380 `w_InitLightTableFromLightObjects` | `world_file.d:201-204` |
| 2 | Light/DirLight/ObjectLight/GlobalDirLight exist only in the world file (CF_NORUNTIME) | RELEASED `AppHeaders/engineobjects.c:489,504,523,561` | `world_file.d:5-7` |
| 3 | Rotation = Euler pitch/yaw/roll radians | STRICT (serverde `si_GetPropRotation`); `tools/world_objects.py:55` calling it a quaternion is **wrong** (4th float always 1.0, engine reads xyz) | `world_file.d:27` |
| 4 | defaults radius 300, colour 255, BrightScale 1, FOV 90, ClipLight 1, LightObjects 1 | RELEASED `engineobjects.c:481-523` (the engine grid reader defaults radius 0: STRICT) | `world_file.d:23-30` |
| 5 | DirLight is the spot light; InnerColor == LightColor | RELEASED + STRICT (grid reader accepts both names) + SIBLING_HYPOTHESIS agreement | `world_file.d:244,275` |
| 6 | lightmap UV = `(p-origin).axis*0.05+0.5` (20-unit texels) | STRICT d3d.ren 0x37760 | `worldbsp.d:200-207` |
| 7 | lightmap stream byte w, byte h, 565 texels, origin per poly | STRICT Client 0x1be90 + NATIVE 565 decode | `worldbsp.d:336` |
| 8 | 565 expanded by shift without bit replication "as d3d.ren" | inferred approximation: d3d.ren keeps 565 and lets hardware expand (d3d 565 page) | `lighting_fit.py:51-56` |
| 9 | falloff `1-d/r`, scale ~1 | experimentally supported by original level data (reproduced, INFERENCE class); shape corroborated by the engine's STRICT/NATIVE light-grid code (same shape) | `modernisation.md:49-54` |
| 10 | no N.L but one-sided | experimental (reproduced; N.L variants 5-6x worse) | `modernisation.md:51` |
| 11 | multiply by BrightScale | experimental (per-BrightScale groups scale 0.80-1.09 when applied) + SIBLING agreement | `static_lighting.d:118` |
| 12 | per-level ambient | experimental; cause directly established: WorldInfo `AmbientLight`, STRICT Client 0x43040 `ParseAmbientLight` | `modernisation.md:52` |
| 13 | geometry occlusion (ClipLight) | experimental (~28-30% facing texels shadowed); ClipLight=0 untested (all lights 1) | `world_file.d:29` |
| 14 | spot cone formula | experimental + SIBLING agreement (`LightMapMaker.cpp:102-113`) | `static_lighting.d:9,88-95` |
| 15 | forward = (sin y cos p, -sin p, cos y cos p) | experimental (pitch sign confirmed, yaw weakly constrained) | `static_lighting.d:121-123` |
| 16 | OuterColor ignored | inferred approximation (untestable: all 1,247 lights have OuterColor 0) | `lighting_fit.py:92` |
| 17 | clamp / 0..255 display space | inferred approximation (fit drops texels >= 0.95) | `modernisation.md:8,80` |
| 18 | LightObjects lights models through the grid; ObjectLight lights only models | STRICT grid reader + RELEASED | `static_lighting.d:128` |
| 19 | "the grid was baked from the same lamps" (used to cap model lamp light) | **contradicted in part by STRICT code**: the grid is built at load by the engine with LightColor x (1-d/r) only -- no BrightScale, no cone, no occlusion, DirLight treated omni, ObjectLight included, 350-unit cells | `static_lighting.d:267` |
| 20 | per-model lamp selection, shadow atlas, world-model shadows, residual grid term | modern extension (D's own doc says "not matched native") | `static_lighting.d:12-19,166-304` |

Sibling preprocessor (Katana/Jupiter `LightMapMaker.cpp`) defaults to quartic falloff and N.L; Blood II data rejects
both, and B2's Light class has no Attenuation property: LT1 preprocessing was fixed-linear, no-N.L (experimental +
RELEASED absence). The sibling's LMGridSize default 20 agrees with B2's hard-coded 0.05. GlobalDirLight (B2's sun light)
is absent from both measured levels: unverified.

### E.4 Path-tracing readiness: what the original data contains

| quantity | in original data? | where / evidence | note for PT |
|---|---|---|---|
| static light positions | yes | .dat objects Light/DirLight/ObjectLight/GlobalDirLight `Pos` (STRICT reader; RELEASED classes) | preprocessor-only lights; the runtime has no objects for them |
| colour | yes, 0..255 display-space | `LightColor`/`InnerColor`; `OuterColor` (always 0 in measured levels) | not radiometric; must be converted and calibrated |
| intensity | `BrightScale` multiplier (0.15..1 observed) | RELEASED `engineobjects.c` | no physical units |
| radius / attenuation | `LightRadius`; falloff is a hard linear cut-off `1-d/r` | RELEASED + experimental fit + STRICT grid code | finite-range, non-inverse-square: a PT inverse-square light cannot reproduce it exactly |
| spot direction / cone | DirLight `Rotation` (Euler) + `FOV` (full angle, 30..330 seen), linear cone ramp | RELEASED + experimental | no penumbra parameter |
| sun / global directional | `GlobalDirLight` (InnerColor, OuterColor, BrightScale) | RELEASED; not present in measured levels | shape unverified |
| ambient | WorldInfo `AmbientLight r g b` | STRICT parser | constant fill, no sky dome |
| shadow casting flags | `ClipLight` (bake occlusion), FLAG_CASTSHADOWS (dynamic lights: no reader), FLAG_SHADOW (models) | RELEASED; NATIVE scan | static shadows exist only baked in lightmaps |
| world normals | yes: every poly references a DPlane (Surface+0x4c); no smoothing groups / vertex normals | STRICT loader | flat shading normals only |
| model normals | yes: byte normals per vertex (signed, ~1/127) | NATIVE model lighting 0x1103c | low precision |
| emissive regions | only implicit: DTX_FULLBRITE texels (palette 246..255) and surfaces with bright baked lightmaps/vertex colours; no emissive value or flag in data (SURF bright bit not used at runtime) | STRICT/NATIVE | must be authored/inferred externally |
| transparent materials | object alpha byte, world-model 0x8 flag, 4-bit alpha masks; no IOR, no transmission colour | STRICT | alpha blending only |
| water volumes | VolumeBrush containers: brush hull, Viscosity, Current, Damage, FogColor/Near/Far, surface PolyGrid colours/alpha | RELEASED `VolumeBrush.cpp:32-58` | no absorption/scattering coefficients; fog distances are screen-depth, not volumetric |
| fog volumes | FLAG_FOGLIGHT lights carving a 400-unit byte grid; world fog Near/Far/colour | STRICT `OnFogLightPacket`; RELEASED WorldProperties | |
| sky | sky-box objects + panning cloud shadow texture; no sky radiance | STRICT sky path | |
| baked results | lightmaps (565, 20 units), baked vertex colours, runtime light grid (350 units) | STRICT | usable as albedo-lighting reference / validation targets |
| static shadow casters | all world geometry (BSP polys) and world models; models never cast static shadows | INFERENCE from bake fit (occlusion by world geometry) | |

What is genuinely missing for a physically based model: radiometric light units, inverse-square falloff, albedo
separated from baked lighting (DTX textures are already lit-looking palette art), roughness/metalness/specular,
normal maps, emissive intensity, IOR/transmission, participating-media coefficients, smooth vertex normals for world
geometry, and an environment/sky radiance. What never existed: any physical lighting model. LT1 lighting is DEdit lamps
baked into display-space 565 lightmaps with a linear cut-off, no N.L and no bounce, plus a world-fixed directional ramp [X1]
on models. A path tracer therefore needs externally supplied material and light calibration (the optional `pbr` block of
E.1.14). The classic parity mode stays the formulas above.

### E.5 Corrections to existing docs, headers and sources (old -> new, with evidence)

1. Task/brief wording "SURF_* values from released de_codes.h/basedefs" -> **the released Blood II headers define no
   SURF_* and no DTX_* constants**. The names are sibling-only (AVP2/Jupiter); only the bits in E.1.1 have B2 evidence.
   RELEASED (grep of `assets/blood2src`), STRICT routing.
2. `docs/seed_pass/renderer_port_abi.md:274` Surface+0x24 "Lightmap origin/u-axis/v-axis" -> +0x24 = LM U axis,
   +0x30 = LM V axis, +0x3c = third LM vector (not read by d3d.ren as far as checked); the lightmap origin is per poly at
   WorldPoly+0x20. STRICT Client 0x1be90 `w_ReadClientData`, STRICT d3d 0x37760.
3. `renderer_port_abi.md:277` "0x1000 marks no data" -> 0x1000 is ORed in by d3d.ren (with 0x80 cleared) when a
   SURF_LIGHTMAP poly has no lightmap data. The bit is the sibling SURF_GOURAUDSHADE. Nothing in d3d.ren tests it
   afterwards, and the routing falls through to Gouraud because 0x80 is cleared. NATIVE 0x37628..0x37640.
4. `renderer_port_abi.md:303` SPolyVertex+0x14 "b, g, r, a (vertex light; alpha 0xff)" -> b,g,r come from the world file.
   The alpha byte (+0x17) is the fog-light value that `RelightWorldPoints` writes after each SMSG_FOGLIGHT (255 = no
   fog-light fog). STRICT Client 0x5be40 `OnFogLightPacket`; WRITTEN_UNPROVEN `shellnet.cpp:172,1347`.
5. `renderer_port_abi.md:306-307` "Lightmap pages (d3d.ren; candidate) ... written, unproven" -> page creation and
   format are STRICT (0x36a60 `d3d_CreateLightmapPage`: 64x64, 0x2000 bytes, FORMAT_LIGHTMAP). Only the 4x4-cell packer
   (0x37050) is unproven.
6. `renderer_port_abi.md:333` TextureData+0x14 "DTX_FULLBRITE, DTX_ALPHA_MASKS ..." -> the B2 values are 0x1 FULLBRITE,
   0x2 ALPHA MASKS and 0x20 keep-system-copy. AVP2 `dtxmgr.h` gives bit 1 the meaning DTX_PREFER16BIT, which does **not**
   apply to B2. STRICT 0x20fb0.
7. `recon/renderer/common/common_stuff.cpp:47` `g_FogEnableVar` (0x1004e188, "meaning unverified") -> it is the
   **`LightMap`** console variable (default 1). The `d3d_draw.cpp:184` comment "glx.ren: g_CV_LightMap" was correct.
   NATIVE cvar table record 0x4e8b0.
8. `recon/renderer/d3d/d3d_renderer_tables.cpp:107` `g_UnknownRenderState52c6c` -> the `Saturate` cvar, which selects
   2x (DESTCOLOR/SRCCOLOR) for the two-pass texture blend. STRICT 0xe2b0 + table entry 0x4e1e4.
9. `recon/renderer/common/common_draw.cpp:464-470` FrameMainWorld `m_pLightSamples`/`m_nLightSamplesX`/
   `m_LightSampleOrigin` (+0x08/+0x10/+0x20) -> these are the MainWorld **FogTable** fields (m_pData, m_Dims[0],
   XSizeTimesYSize at +0x1c, m_Min at +0x20). The 0.0025 factor is 1/400, the fog-grid spacing. INFERENCE on the STRICT
   MainWorld layout (`renderer_port_abi.md` 2.1) and STRICT `w_InitFogTable`.
10. Any statement that lightmaps are combined in one multitexture pass by default -> the default is **two-pass**;
    one-pass needs `Force1Pass 1`. STRICT 0x1d210.
11. D renderer `tools/world_objects.py:55` "PT_ROTATION quaternion x,y,z,w" -> Euler pitch/yaw/roll in radians (the 4th
    float is unused). STRICT serverde `si_GetPropRotation`; D `world_file.d:27` is right.
12. D renderer `static_lighting.d:267` "the grid was baked from the same lamps" -> the grid is built at load by the
    engine from LightColor x (1-d/r) only: no BrightScale, no cone, no occlusion; DirLight is treated as omni,
    ObjectLight is included, cells are 350 units. STRICT Client 0x1b380, NATIVE 0x1b780.
13. D renderer `texture.d:146-160` palette expansion -> d3d.ren adds `2^(bits-1)` before `ColorScale` (black lifts to
    2/31). In alpha-mask textures it also keeps palette indices 246..255 at alpha 0xF. The D renderer does neither
    (classic-parity gap; acceptable as an extension). STRICT 0x1ff40.
14. `d3d_dynamic_lightmap.cpp` header "smooth distance/color algorithm" -> the falloff is the 64-step LUT of
    `1-d^2/r^2` scaled by `LightSaturate`, and the light colour is signed `(2c-255)`. NATIVE 0x361f0; the source already
    implements this.

### E.6 Open issues (6-point format: unknown / why / affects / checked / resolves / blocks now?)

| id | unknown | why it matters | affects | already checked | experiment / reconstruction | blocks now? |
|---|---|---|---|---|---|---|
| E-open-1 (**resolved [X1]**: world-fixed normalize(0,2,1); runtime confirmation stays D open 1) | Exact space and sign of the model light direction (InvView 3x3, then transposed node pose); the source is unproven at `d3d_model_core.cpp:877-897` | Models would be lit from the wrong side | classic, legacy_plugin, x64 | STRICT direction constant (0x12840); NATIVE ramp code 0x10efd..0x11076 | Verify 0x122b5..0x12440 natively (MatVMul_InPlace_3x3 with m_mInvView, then node transpose), or capture one frame in the isolated original and compare the shading of a static model | yes (classic model shading) |
| E-open-2 | `ours_ModelOpaquePath` (0x523fc) condition that zeroes the object-colour base of A | Wrong ambient on some models | classic | strict SetupModelFrameState | Decompile ours_DrawModelBody 0x11340..0x11370 | no |
| E-open-3 | How the CoolFog fog-light samples (r_InitFrame, 0x12e60) reach draw states; FOGTABLEMODE NONE when CoolFog=1 | Fog-light volumes would be missing | classic, legacy_plugin | engine fog grid STRICT; state switch STRICT 0x1bcf0 | Decompile the users of g_FrameLightSampleValue and the 0x12e60 output in the model/sprite bodies; then run a level with FLAG_FOGLIGHT and CoolFog 1 in the isolated original | no (CoolFog default 0) |
| E-open-4 | Which dynamically lit polys use lightmap rebuild vs vertex lighting (0x378d0); how WorldPoly+0x18 light chains are built (0x241d0) | Which surfaces react to dynamic lights | classic, legacy_plugin | BuildLightmap NATIVE; BindLightmap STRICT | Decompile 0x241d0 and the 0x37b60/0xcb80 bind decision; one-light frame capture | no |
| E-open-5 | Inherited SRC/DESTBLEND in the one-pass fullbright path and the model fullbright/tint pass bodies (0x5250) | Fullbright texels in Force1Pass mode or on tinted skins could blend wrongly | classic | STRICT 0x3da30 orchestration | Trace the state at that point (the last blend set before 0x3ddc9 in the frame order) or capture it with Force1Pass 1 | no |
| E-open-6 | Shadow direction row selection, and the caller 0x28444 | Shadow placement | classic | STRICT helpers 0x126d0/0x12740/0x12840 | Decompile 0x28444 | no |
| E-open-7 | Lightmap bake: OuterColor role, ClipLight=0, GlobalDirLight shape, clamp | Needed only to re-bake or relight with original semantics | rt, pt | Offline fit on 2 levels (all OuterColor 0, ClipLight 1, no GlobalDirLight) | Run `dfit/offline_fit.py` over every shipped level including Nightmares; find levels that exercise those parameters | no |
| E-open-8 | Whether GLOBALPAN_FOGLAYER (pan entry 1) is drawn anywhere | Possible missing effect | classic | d3d.ren references to RenderStruct+0xe0 | Search Client.exe and soft.ren for reads of RenderStruct+0xf4..+0x104; check which levels set it | no |
| E-open-9 | Runtime meaning of the Surface+0x54 m_TextureFlags and of surface bits 0x1/0x2/0x40/0x100/0x200/0x800/0x2000 | A port might act on sibling meanings | classic | d3d.ren scan (bits unused) | Scan Client.exe for tests; histogram the bits in shipped levels | no |
| E-open-10 | Calibrated mapping from LT1 lamp parameters to physical lights | Any path-tracing mode that should resemble the classic levels | pt, rt, temporal | formulas in E.2/E.3 | Fit physical intensities so that a direct-light PT render matches the shipped lightmaps per level (extension work) | no |
