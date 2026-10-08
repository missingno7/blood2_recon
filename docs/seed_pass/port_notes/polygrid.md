# Port note: polygrids (d3d.ren 2.1)

**Native:**
- queue test `d3d_ProcessPolyGrid` 0x2a270 and `d3d_PolyGridPreFrame` 0x2a240 (**strict**);
- solid / translucent list drivers 0x2a2f0 / 0x2cc90;
- the draw body `r_DrawPolyGrid` 0x2a36c (9,444 B) with helpers 0x2c850, 0x2c990 (vertex), 0x2cad0 (env UVs),
  0x2cbd0 and 0x8610 (triangle classify).

**Source:** `recon/renderer/d3d/d3d_polygrid_queues.cpp` (written-unproven). The claims below were spot-checked
against native (addresses cited). Layout: `docs/seed_pass/renderer_port_abi.md` 4.7.

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

## Inputs
- **PolyGrid:**
  - flags +0x28 (bit 1 = unsigned samples; 0x20 = env-only);
  - colour/alpha +0x30..+0x33;
  - pos +0x38, rot +0x44, scale +0x54;
  - height data +0x128 (int8 or uint8, width × height);
  - index list +0x12c (WORD, built by the engine);
  - sprite +0x130 with its current frame at +0x13c (base texture);
  - env map +0x148;
  - pan x/y +0x14c / +0x150;
  - texture scale x/y +0x154 / +0x158;
  - index count +0x160;
  - width +0x170, height +0x174;
  - colour table +0x178 (256 × {r, g, b, a} floats, indexed by the sample).
- **Console variable** DrawPolyGrids (queue gate, strict).

## Queueing / order (strict)
- Solid iff object alpha == 255. Solid grids are group 3 (after solid world models); translucent grids are group 6
  (after particles, before line systems).
- Translucent grids are drawn under `d3d_SetTranslucentObjectStates` (SRCALPHA / INVSRCALPHA, Z write off).
- Within a group, reverse of the engine's order.
- Polygrids also appear in the sky list (`sky.md`), drawn with forceClip = 1.

## Transform (candidate, the structure is native-read)
- **Cull:** sphere radius = |(w/2 · sx, 128 · sy, h/2 · sz)| + 1 around pos, against the six view planes
  (`d3d_GetSphereClipFlags`, strict 0x2a1c0).
- **Object matrix:** `d3d_SetupTransformation(pos, rot, scale')` (strict 0xad10), with
  scale' = ((w + 1)/w · sx, sy, (h + 1)/h · sz).
  - It is multiplied by a centring translation: (−(w − 1)/2, flags & 2 ? −128 : 0, −(h − 1)/2).
- **Grid vertex (x, z):** local (x, sample, z) → world through that matrix.
  - So **heights are the raw int8/uint8 samples × scale.y**.
  - The grid spans the object's x/z scale.
- **No clipping needed** (the sphere is fully inside): the vertices go through FullTransform and the grid is drawn
  with **one DrawIndexedPrimitive(TRIANGLELIST, 0x1c4, verts, w·h, indices, indexCount, 0x1c)** (native 0x2ae23).
- **Clipping needed:**
  - each triangle is classified against the active planes (0x8610);
  - triangles fully inside are re-indexed and drawn with one indexed call (0x2c66e);
  - crossing triangles are clipped and drawn as individual fans (0x2c4d0).

## Colour (native-read: vertex helpers 0x2c850 unsigned, 0x2c990 signed)
- Per vertex: `c = colorTable[sample]`. The unsigned helper uses the sample; the signed helper uses sample + 128.
- rgb = `g_LightScaleMaps[trunc(c.rgb)]` (GlobalLightScale applied).
- a = trunc(c.a × objectAlpha / 255). The alpha scale is computed by the caller at 0x10053728.
- **No light grid and no dynamic lights.**
- **Neither helper writes the vertex specular.** An older source comment claimed the signed helper wrote
  0xffffffff; corrected in canonical source on 2026-10-08. This is irrelevant to the result: SPECULARENABLE is off,
  and d3d.ren uses table fog.
- **Vertex position:**
  - x comes in the x87 register;
  - y = the sample as float;
  - z = a float argument;
  - then the grid matrix is applied by the caller.

## UVs (candidate)
- Base: `u = (x + panX·uS) · (uS / texScaleX) · sx · w/(w − 1)`, likewise v with z. uS is the stage-0 UV scale of the
  bound texture.
  - The "fixed B2 UV table": in B2, uS is `g_TextureUVScale[0]` (1/texture width) regardless of stage.
- **Environment pass:** for interior vertices only,
  `u = 0.5 + (s[x−1] + s) / L`, `v = 0.5 + (s[x−w] + s) / L`, with L = |(s[x−1] + s, s[x−w] + s)|.
  - This is a slope-based pseudo-normal from the left and upper neighbours. Border vertices keep the base UVs.

## Passes and render state (native-read: no render-state calls)
- The draw body and its helpers contain **no SetRenderState and no SetTextureStageState calls**. The only device
  calls are SetTexture, DrawPrimitive and DrawIndexedPrimitive (scan of 0x2a36c..0x2c850 and the helpers).
- **Pass 1 (base):**
  - texture = the current sprite frame's texture, or untextured;
  - skipped when flags & 0x20.
- **Pass 2 (env map):**
  - if env map +0x148 is set and binds, the grid is drawn again with the env UVs;
  - **with the same blend state as pass 1.**
  - For a solid grid (blend off), pass 2 **overwrites** pass 1 where it passes the depth test (ZFUNC LESSEQUAL,
    equal depth).
  - For a translucent grid, both passes blend SRCALPHA / INVSRCALPHA.
  - **Guess:** solid env-mapped grids show only the env texture. Confirm with a trace before "fixing" it as an
    additive or multiply layer.

## Uncertainties
- The exact UV pan/scale expression order and the index-buffer growth path (candidate source; it never frees an old
  index buffer, a native leak noted in the source).
- Stage ops are inherited (guess: texture × diffuse).
