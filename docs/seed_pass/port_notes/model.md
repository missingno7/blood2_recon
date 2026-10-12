# Port note: model chain (d3d.ren 2.1)

> **Correction (2026-10-12, `docs/renderer_closure.md` X1):** the model directional light is **world-fixed**
> (`normalize(0,2,1)` in world space), not camera-relative as "Lighting" below states: ViewParams +0x9c is the
> world->camera matrix and the lighting pose is (+0x9c)*obj*node, so the view rotation cancels (NATIVE d3d.ren
> 0x1199d..0x119d6, 0x121a0..0x1227f, 0x143b6..0x14621). LOD/warble/console-variable corrections: D "Corrections".

Units, in pipeline order:
- `recon/renderer/d3d/d3d_model_core.cpp`, the native model unit 0x10630..0x12c01 up to `d3d_DrawModel`: frame
  lighting (0x10840 / 0x10630 / 0x10680), the vertex callbacks, the draw body (0x11230), visibility (0x12580),
  `d3d_DrawModel` (0x12670); its tail (shadow helpers, PreFrame 0x12840, warble table, term) is
  `d3d_model_shadow_helpers.cpp`;
- `d3d_model_blend_frame.cpp` (0x3f200, the frame-vertex blend);
- `d3d_model_pose.cpp` (0x3e710 / 0x3e2d0 / 0x3e1d0);
- the hook/transform callbacks in `d3d_model_core.cpp` (0x10e7c, 0x10c50..0x10d10; `common/drawmodel.cpp` is the
  soft.ren copy);
- `d3d_model_backend.cpp` (0x29190);
- `d3d_model_mesh.cpp` (0x5250);
- the clipped fallbacks `d3d_model_fallback.cpp` (0x26d0) and `d3d_model_biased_fallback.cpp` (0x1000).

Layouts are in `docs/seed_pass/renderer_port_abi.md` section 4.2-4.3.

**Confidence labels.** **strict** = byte-exact function; **candidate** = written-unproven source that follows the
native instruction stream; **guess** = interpretation.

**Strict pieces:**
- `d3d_ProcessModel` and the solid/translucent queue draws;
- `d3d_TransformModelVert` and `d3d_TransformModelVertWarble`;
- `d3d_ResetModelWarble`;
- `r_SetupWarbleTable` and `d3d_ModelInit` (warble tables, module init);
- `d3d_ModelPreFrame` (light/shadow directions);
- the per-frame model lighting `ours_SetupModelFrameState` (0x10840: ambient, hook, directional cap);
- `quat_ConvertToMatrix`;
- the shadow finalize, the shadow ground probe (0x126d0) and the shadow vertex projection (0x8520).

Everything else below is candidate unless marked otherwise.

## Inputs
- **Object** (ModelInstance):
  - flags +0x28: FLAG_MODELTINT 0x4, FLAG_ENVIRONMENTMAP 0x20, FLAG_REALLYCLOSE 0x40, FLAG_NOLIGHT 0x200;
  - colour/alpha +0x30..+0x33;
  - pos +0x38;
  - rot +0x44;
  - scale +0x54;
  - skin SharedTexture +0x128;
  - tracker +0x12c: prev anim +0x14c, prev frame index +0x158, cur anim +0x15c, cur frame index +0x168,
    blend percent +0x16c;
  - hidden nodes +0x17c.
- **Model:**
  - nodes;
  - vertices +0x98 (0x1c each);
  - +0x9c vertex count;
  - faces +0xa4 (10 bytes);
  - per-face UV +0xa8;
  - LOD table +0xb0..+0xc4;
  - node matrix output +0xc8;
  - +0xcc node count;
  - +0xd8 indexed-path distance.
- **SceneDesc:**
  - +0x1c ModelAdd;
  - +0x28 ModelDirAdd;
  - +0x50 GlobalLightScale;
  - +0xe8/+0xec model hook;
  - +0x08 model tick counter.
- **MainWorld:** +0x2c light grid; +0x08 fog table (CoolFog).
- **Console variables:**
  - DrawModels;
  - EnvMapEnable;
  - EnvMapAll;
  - CoolFog;
  - CloudMapLight (default 1);
  - FogEnable;
  - ModelWarble (candidate default 0.92);
  - the LOD scale and base offset (the console names of `ours_ModelLODScale` / `ours_ModelBaseFrame` are in the
    d3d CV table).

## Per-object flow (`d3d_DrawModel` strict; the body 0x11230 is candidate)
1. **Visibility** (0x12580, strict): skipped entirely when DrawModels = 0.
   - Take the bounding radius as max(prev anim radius, cur anim radius) at ModelAnim +0x30, times the largest
     scale axis.
   - Test the sphere against the 6 view clip planes. FLAG_REALLYCLOSE selects the "really close" plane set.
   - The clip mask keeps bits only for planes the sphere crosses.
   - Outside any plane (distance < -radius): not drawn. Otherwise the body runs inside a Counter whose ticks are
     added to SceneDesc's model tick counter.
2. **Camera distance and LOD:**
   - d = |pos - camera|.
   - With s = the LOD scale console variable, near = model+0xb4 × s, step = +0xb8 × s, far = +0xbc × s.
   - If d < near, LOD 0. If d > far, **the model is not drawn**. Otherwise LOD = trunc((d - near) / step).
   - Add the base offset, then clamp to [0, model+0xb0 - 1].
   - Draw only if LOD×2 < model+0xa0 (the face count).
   - `ModelMode` (indexed path) = d ≥ model+0xd8.
3. **Frame lighting** (section "Lighting").
4. **Object matrix** (candidate, native 0x11691..0x11914):
   - Sanitize the quaternion in place: components outside ±100000 (or NaN) reset to (0,0,0,1).
   - M = quat_ConvertToMatrix(rot), with the columns scaled by scale.xyz.
   - **Negate the whole third column (m[0..3][2])**, the LT1 left-handed to device-handed flip.
   - Translation = pos.
5. **Pose:** see "Animation". Node matrices go to model+0xc8, one 4x4 per node in **pre-order**.
   - Unclipped: the pose is composed with g_ViewParams.FullTransform (world to screen device space).
   - Clipped (any clip-plane bit set): composed with the view matrix only, so the clipper projects afterwards.
6. **Per-node light direction** (section "Lighting").
7. **Hidden nodes:** every node is visible by default; each index in the 0xff-terminated list hides its node.
   Faces are skipped when their selector byte (+9) maps to a hidden node.
8. **Vertex processing** (0x10e7c, candidate), for each vertex from the LOD's first vertex (WORD table +0xc4[LOD]):
   - TL position = node matrix [vertex+0x17] × position, projected with 1/w into rhw (`d3d_TransformModelVert`,
     strict: MatVMul_H).
   - The colour comes from the light ramp (section "Lighting").
   - The UV is (u, v) from the vertex.
   - ModelWarble variant (strict): the position is scaled by table1[i&31]×ModelWarble + table2[i&31] before the
     transform, and the index advances per vertex.
   - Warble tables (strict, `r_SetupWarbleTable`; rebuilt when the ModelWarble console value changes and at module
     init). With s = the raw console value and a = (1 - clamp(s, 0, 1)) × 0.5:
     table2[i] = s + a + a × sin(2π i / 32), and table1[i] = table2[(i+1) & 31] - table2[i], for i = 0..31.
     Only the amplitude uses the clamped value; out-of-range s still shifts the base.
   - LOD-collapsed vertices (the per-LOD tail, walked backwards) redirect two remap slots (+0x18/+0x1a) to the
     surviving vertex: a progressive-mesh vertex collapse (guess at semantics; the mechanics are candidate).

## Lighting (answers "Model normals"; native-read where marked, otherwise candidate)
- **Normal encoding:** ModelVertex +0x14..+0x16 are int8 x, y, z (unit normal × 127). Normals are not transformed
  per vertex. Instead, the light direction is transformed into each node's space.
  - The light direction is a fixed vector, normalize(0, -2, -1) (strict: model PreFrame 0x12840, VEC_SET + VEC_NORM;
    the same callback sets the shadow directions normalize(0, -2, 0) and the three table rows normalize(0, -1, -1),
    normalize(-2, -2, -2), normalize(2, -2, -1)), negated and transformed by the inverse view matrix.
    That makes it camera-relative: the light comes from above and behind the viewer. Shadows use separate
    directions.
  - It is then transformed by each node pose (transpose of the 3x3, i.e. world to node).
  - It is normalized and stored as an integer vector × 1024. If |v| falls outside 1e-4..1e4, it becomes (1,0,0).
- **Ambient** (strict `ours_SetupModelFrameState` 0x10840..0x109df; strict hook call 0x10630): A = object colour (0 when the model-tint opaque path is active) + ModelAdd.
  - Without FLAG_NOLIGHT: add the dynamic lights' contribution at the object (`d3d_CalcLightAdd`, **strict**):
    for each light with d < radius, add `(c - (255 - c)) × 0.7 × (1 - d / radius)` per channel, i.e.
    (2c - 255): a light colour below 128 **darkens**. This is the LT1 light-colour convention; see
    `worldmodels.md` for the same form in the world light loops.
  - Multiply by GlobalLightScale and clamp to 0..255.
  - Then the **model hook** runs with ModelHookData {object, flags = 1, object flags, &A}; the client may modify A.
- **Directional** (strict 0x109e4..0x10b3b; grid sampler call 0xfde0): D = the light-grid sample (b, g, r) at the object position + ModelDirAdd.
  - Multiply by GlobalLightScale and cap per channel at 255 − A (strict 0x10840: the cap is **not** scaled; an earlier
    version of this note scaled it).
  - **Cloud shadow (strict 0x10680):** with CloudMapLight on, a cloud intensity map and a world BSP, segment-query
    the BSP root (WorldBsp +0x44) from the object position to the point 200 units below. If it hits a poly whose
    surface flag 0x8000 is set:
    u = (PanningSky.offsetX + pos.x) / PanningSky.scaleX, v = (PanningSky.offsetZ + pos.z) / PanningSky.scaleZ;
    x = (int)u & maskX, y = (int)v & maskY (truncation);
    light = (pos.y − hit.y) × 0.0025 + map[x + y × sizeX] / 255, clamped to 0.2..1;
    then D ×= light per channel.
  - With FLAG_NOLIGHT: D = (255 - A) × scale, with no grid and no dynamic lights.
- **Light-grid sample (strict `w_GetLightVal` 0xfde0 B2 / 0xfe40 SDK 24.2a; also used by sprites):**
  - Table: 4-byte (b, g, r, a) records, dims[3], dimsMinus1[3], xy = dimX·dimY, invBlockSize, lookupStart.
  - p = (pos − lookupStart) ⊙ invBlockSize. cell = (int)p (truncation), then clamped to 0..dimsMinus1 per axis.
  - f = p − floor(p) from the **unclamped** p; inv = 1 − f.
  - base = data[cell.z·xy + cell.y·dimX + cell.x]. The 8 corners are base, base + 1, base + dimX, base + dimX + 1
    and the same four + xy. There is **no top-edge back-up** (AVP2 later added one): at cell = dimsMinus1 the +1
    neighbours are read anyway, so a port should pad the grid by one cell or clamp the neighbour index.
  - Lerp in y, then x, then z per channel; results are truncated to bytes; alpha is left untouched.
- **Per-vertex colour** (native-read 0x10e7c: step = D × 0.0625 at 0x10ef7..; index at 0x1103c..0x11073): a 16-step
  ramp, colour[k] = A + k × D / 16 for k = 0..15 (FISTP, round-to-nearest), with alpha = object alpha.
  - k = (n·l_node + 0x20000) >> 14, where n·l_node is the int8 normal dotted with the ×1024 integer light.
  - So k ≈ 8 × (1 + cos θ): **wrapped ("half-Lambert") lighting**. Back faces relative to the light still get A, and
    the lit side gets up to A + 15/16 D.
  - Packed as D3DCOLOR (b, g, r, a).
- **CoolFog** (`ours_SampleModelFogAlpha`, B2 0x12e60, in the 3d_ops unit; strict in SDK 24.2a 0x14330, B2 differs
  only in stack layout): samples MainWorld's fog table at the object position into a fog alpha. The caller then
  subtracts a bias, clamping at 0.
  - CoolFog off: alpha = 255.
  - Fog table at MainWorld +0x08: byte data, dims[3] at +8, xy = dimX·dimY at +0x14, min corner at +0x18; cells
    are 400 units (p = (pos − min) × 0.0025).
  - Exactly the light-grid sampler's form (below) on one byte channel, but **without any clamp**: cell = (int)p,
    f = p − floor(p), base = data[cell.z·xy + cell.y·dimX + cell.x], corners and y → x → z blend as for the
    grid; truncated to a byte.

## Animation (candidate; pose unit)
- **Per-node keyframes:** 0x1c bytes {pos[3], quat[4]}, indexed by frame. The tracker supplies (prevAnim,
  prevFrame) and (curAnim, curFrame) plus percent t; normal playback uses the same anim for both.
- **Blend:** slerp(qA, qB, t), flipping qB when the dot product is negative, with linear fallback when 1 - dot ≤
  1e-5; the position is lerped.
- **Local matrix:** quat → matrix; translation = lerped pos. World = parent × local.
  - **The rotation is the transpose of the standard quaternion matrix** (**strict** since 2026-10-08:
    `ours_D3DQuatToMatrix` 0x3e1d0 / SDK 0x33cd0 is EXACT_MATCH). With s = 2 / |q|², xx = x·x·s, xy = x·y·s, wz = w·z·s
    and so on:
    - m[0][0] = 1 − (yy + zz), m[0][1] = xy + wz, m[0][2] = xz − wy;
    - m[1][0] = xy − wz, m[1][1] = 1 − (xx + zz), m[1][2] = yz + wx;
    - m[2][0] = xz + wy, m[2][1] = yz − wx, m[2][2] = 1 − (xx + yy).
    - The canonical source previously wrote the untransposed form (a transposed node rotation). A port that used
      the older source should transpose its node rotation. Children recurse with this
  node as parent, in **pre-order**, writing consecutive 4x4 matrices.
- **Optional affine (node flags bit 4):** a 6-float record at AnimNode +0x10 (scale diagonal + translation) is
  lerped and post-multiplied onto the node *after* its children were posed from the unmodified matrix.
- **Hierarchy:** AnimNode (0x34) → ModelNode (0x38); children at +0x30 with stride 0x34 (anim) / 0x38 (model);
  child count at ModelNode +0x34.
- **Root:** ModelAnim +0x40.

## Geometry produced (candidate)
- **Vertex format:** D3D TL vertex, FVF 0x1c4 (XYZRHW | DIFFUSE | SPECULAR | TEX1), 32 bytes.
- **LOD:** LOD n drops 2 faces per level (the face list starts at face 2n) and starts its vertex list at
  +0xc4[n]; collapsed vertices are remapped as above.
- **Near models** (d < model+0xd8): faces are streamed in batches of ≤ 1500 vertices.
  - **UVs come from the per-face table:** model+0xa8 + LOD×0x30, three (u, v) float pairs per face, 0x18 bytes per
    face. They are not per-vertex UVs.
  - **Back faces are culled in software:** a face is drawn only if its screen-space signed area,
    (x1-x0)(y2-y0) - (y1-y0)(x2-x0), exceeds 0.7. Screen y points down, so front faces are clockwise on screen.
- **Far models:** indexed DrawIndexedPrimitive with per-vertex UVs and hardware CULL_CCW (CULLMODE 3, restored to
  NONE after).
- **Clipped models:** the clipped fallback (0x26d0) clips against the crossing planes. FLAG_REALLYCLOSE uses the
  biased fallback (0x1000) with z-bias 7.0 and near Z 0.01 (restored to 7.0).
- **UV scale:** UVs are multiplied by the bound texture's 1/size (RTexture +0 / +4). Model UVs are in texels.

## Render state per pass (candidate; 0x29190 + 0x5250)
- **Base pass:**
  - texture stage = skin (when bound and texture gates allow);
  - TEXTUREMAPBLEND MODULATEALPHA (4), which is the renderer default;
  - ALPHABLEND as set by the queue (solid list: off; translucent list: on).
  - FLAG_MODELWIREFRAME-style debug (global bit 0x10) sets FILLMODE wireframe.
- **Fullbright second pass** (texture has DTX fullbrite and the fullbrite gates are on): same geometry,
  TEXTUREMAPBLEND DECAL (1), ALPHABLENDENABLE on, FOGENABLE off; then MODULATEALPHA, blend off and fog back on.
- **Tint pass** (FLAG_MODELTINT with object alpha 255):
  - Vertex colours are shifted right per channel by the object colour bucket: ≥253 → 0, ≥126 → 1, ≥62 → 2,
    ≥30 → 3, else 7 (bucket function strict: `ours_ColorChannelShift`, 0x5210).
  - Then the mesh is redrawn with alpha blending.
- **Environment map** (FLAG_ENVIRONMENTMAP or EnvMapAll, with EnvMapEnable and RenderStruct+0xdc set):
  1. First, the env texture with UVs from the env-map callback (0x10de0, candidate): u = (n·row0 of the node's
     object-to-world pose) × EnvUScale + EnvUAdd, v = (n·row1) × EnvVScale + EnvVAdd, with the int8 normal n.
     This is normal-projected, not reflection-vector, mapping.
  2. Then the skin with ALPHABLEND on, SRCALPHA / INVSRCALPHA.
  3. Then restore.

## Draw order and queueing
- Models are queued by `d3d_ProcessModel` (strict) into a solid list and a translucent list (+0x523f0 / +0x523e4).
  **Solid iff object alpha (+0x33) == 255** (strict). Nothing is depth-sorted; queue order is insertion order.
- Flush order: section 5 of the ABI doc (solid models first, translucent models after solid world models and
  polygrids).

## Uncertainties
- The semantic names of model +0x90/+0x94 buffers, face bytes +6..+8 and the remap words.
- The exact console variable names of the LOD scale/offset globals (recorded by address).
- Whether the camera-relative light direction is intended (it is what the code does).
- All x87 ordering; the candidate units are written-unproven (no byte-exact proof of the formulas beyond the strict
  helpers listed above).
