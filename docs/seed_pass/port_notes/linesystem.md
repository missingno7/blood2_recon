# Port note: line systems (d3d.ren 2.1)

**Native:**
- queue `d3d_ProcessLineSystem` 0x247c0 and `d3d_LineSystemPreFrame` 0x247b0 (**strict**);
- `d3d_DrawLineSystems` 0x24830;
- per-system body 0x24930 (5,955 B).

**Source:** `recon/renderer/d3d/d3d_line_systems.cpp` (written-unproven). The claims below were spot-checked
against native. Layout: `docs/seed_pass/renderer_port_abi.md` 4.8.

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

## Inputs
- **LineSystem:**
  - object alpha +0x33;
  - pos +0x38, rot +0x44, scale +0x54;
  - segment list: first at +0x170, sentinel object+0x130.
- **Segment (0x44):** start +0x00, start RGBA floats +0x0c, end +0x1c, end RGBA floats +0x28, next +0x40.

## Queueing / order (strict)
- Every processed line system is queued (no cull).
- Drawn as group 7 (after translucent polygrids, before translucent world models), under the translucent object
  states (SRCALPHA / INVSRCALPHA, Z write off, Z test on).
- Reverse of the engine's order.

## Transform (native-read)
- Object matrix via `d3d_SetupTransformation(+0x38, +0x44, +0x54)` (strict 0xad10, call 0x24986).
- Then `objectToCamera = m_mView × object` (MatMul with 0x10052678, call 0x249a0).
- **Segment points are system-local.**

## Geometry (native-read)
- Each segment is clipped in camera space against near, left, top, right, bottom, far:
  - all six planes always (no clip mask);
  - interpolating colour.
- It is then projected and drawn as `DrawPrimitive(LINELIST = 2, 0x1c4, v, 2, 0x1c)` (0x25f53..).
- **One draw call per segment; no width:** D3D lines are one pixel wide.

## Colour (native-read 0x24a13..0x24ac6: FISTP with the default round-to-nearest; constant 255.0 at 0x10058dcc)
- rgb = round(segment colour × 255) per endpoint.
  - **No object colour, no GlobalLightScale and no lighting.**
- a = round(segment alpha × object alpha) (native reads byte +0x33 at 0x249a5).
- Untextured.

## Render state (strict `d3d_DrawLineSystems` 0x24830)
- Before the list:
  - if a texture is bound on the normal stage, `SetTexture(stage, NULL)`;
  - if FogEnable, `FOGENABLE = FALSE` (state 0x1c).
- After the list: FOGENABLE = TRUE again if FogEnable.
- **Lines are never fogged.**

## Uncertainties
- Whether the engine ever passes line systems with alpha 255 expecting opaque lines. They are still drawn in the
  blended group.
