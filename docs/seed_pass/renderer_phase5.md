# Renderer reconstruction, phase 5

Continuation of docs/seed_pass/renderer_phase4.md (Intel C/C++ 3.0 98309 for the 2.1 renderers: d3d.ren -O1 -Qip,
soft.ren -O2 -Qip; ICL 2.4 for the SDK 24.2a oracle builds). Proof layer unchanged: `scripts/build_renderer.py`
(engverify: identical bytes, every relocation proven, bijective symbol <-> address bindings). Nothing in the engine
reconstruction, the engine seeded units, engverify, build_engine, recon/drivers or the deltaclass logic was touched.

Reproduce:

```
set PYTHONHASHSEED=0
python scripts/materialize_seeded.py renderer_surface renderer_jupiter renderer_avp2 renderer_misc stdlith
python scripts/build_renderer.py
python scripts/seedtext_audit.py recon/renderer
```

## 1. Result

EXACT_MATCH rows / object bytes from `build_renderer.py` (`analysis/renderer_recon_status.json`):

| image | before (phase 4) | after (phase 5) | new |
|---|---|---|---|
| d3d.ren 2.1 | 143 fn / 31,536 B | **158 fn / 34,032 B** | +15 fn / +2,496 B |
| soft.ren 2.1 | 90 fn / 10,512 B | **95 fn / 11,168 B** | +5 fn / +656 B |
| d3d.ren@sdk24.2a | 118 fn / 24,720 B | **141 fn / 31,184 B** | +23 fn / +6,464 B |
| soft.ren@sdk24.2a | 76 fn / 9,328 B | **81 fn / 9,968 B** | +5 fn / +640 B |

Inventory view: d3d.ren 33,720 B in 269 inventory functions of 264,276 first-party bytes (phase 4: 31,252 B / 242);
soft.ren 10,982 B in 159 of 162,023 (phase 4: 10,337 B / 151).

Regression check: every function strict in the phase-4 status file is still strict at the same address on all four
images (per-function comparison against the saved baseline, `lost 0` on each image). Oracle cross-check: 133 of the
136 d3d functions strict on the SDK oracle are strict on 2.1 too (the three are the CMoArray<WORD> COMDATs SetSize /
_InitArray / Init, which ICL 3.0 inlines in 2.1 -- `not_linked` there), 81/81 for soft.

## 2. Units

| unit | layer | new strict functions | images |
|---|---|---|---|
| SDK layout of the d3d texture unit (`recon/renderer/d3d/d3d_texture.cpp`, `#ifdef D3D_SDK242`) | own | d3d_CreateTextureSurface, d3d_InitLightmapPages, d3d_FreeAllTextures, d3d_LoadTexture (one argument), d3d_BindLightmap, d3d_BindTexture, d3d_UnbindTexture, d3d_InitTextures | SDK 24.2a (8); d3d_BindLightmap 0x220d0 also on 2.1 |
| particle unit `recon/renderer/d3d/d3d_particles.cpp` (new, own text) | own | d3d_ParticleSystemPreFrame, the static initialiser and atexit destructor of `CMoArray<WORD> g_ParticleIndices`; on SDK also the COMDATs CMoArray<WORD>::SetSize / _InitArray / Init | d3d 2.1 (3), SDK (6) |
| `renderer_misc` (new seeded unit: Misc/Dynarray.h) | seeded | (header for the particle unit) | -- |
| draw unit (`renderer_avp2` d3d_draw.cpp, extended) | seeded | r_SetPolyFunctions, r_DisableTexture (static copy 0x19210), r_StartDrawWorld, d3d_TermPolyDrawPools, static initialiser of `g_PrevLightScale(5,5,5)`, d3d_InitPolyDrawPools | d3d 2.1 (6), SDK (4: no separate DisableTexture copy, SetPolyFunctions differs) |
| common draw unit (`renderer_avp2` common_draw.cpp, new file of the unit; maps to src/d3dren/sys/d3d/common_draw.cpp) | seeded | r_IsPortalVisible, r_ClearLitPolyList, r_DrawCommonTerm, r_DrawCommonInit, r_InitLitPolyList | all four images (5 each) |

Details:

- **SDK texture layout.** The SDK RTexture is the 0x1c-byte inner record (UScale, VScale, D3DTexture, Surface,
  MemoryUse, FrameCode, pData) embedded at +0x18 of a 0x34-byte `RTextureNode` {DLink, WORD width/height,
  SharedTexture*, WORD fullbrite/8-bit, RTexture}. `SharedTexture::m_pRenderData` points to the node; LoadTexture takes
  only the SharedTexture; FreeTexture is an inline helper; BindTexture is `{ d3d_LoadTexture(pTexture); }`;
  the lightmap UV scale is a `float[2]` in the SDK (2.1: `float[2][2]` via the texture-UV table). One source with a
  `D3D_SDK242` define (manifest `defines` for the SDK module) and a `TEX(node)` accessor macro.
- **Particle unit.** The Linux glx.ren symbols place d3d_ParticleSystemPreFrame, d3d_ProcessParticleSystem and
  d3d_DrawParticleSystems in one file with `g_ParticleIndices` (a `CMoArray<WORD>`) and `g_ParticleSystemList`; the
  index buffer is 128 quads (0x300 indices) built on the first frame. d3d_DrawParticleSystems moved there from
  d3d_drawqueues.cpp and d3d_GetSphereClipFlags from setupmodel.cpp (setupmodel.cpp is now soft.ren only).
  The SDK out-of-line SetSize shows `_AllocateTArray` / `_DeleteAndDestroyArray` inlined and an unconditional delete
  -- the `renderer_misc` seeded unit carries the released Misc/Dynarray.h with exactly these two edits.
- **Draw / common draw.** The AVP2 common_draw.cpp / d3d_draw.cpp seeds were back-evolved to the LT1 layouts:
  ViewParams (m_Rect +0x1c, m_DeviceTimesProjection +0x15c, projection floats +0x21c..+0x230, clip planes +0x2d0,
  sky view position +0x3c0), SceneDesc (0xf0), the poly function pointers g_GouraudFn / g_FlatFn / g_LightmapFn /
  g_PanningSkyFn 0x52cdc..0x52ce8, g_SideAccept 0x52cd0, the light-scale tables, the cloud-map state, the struct banks
  (g_LightLinkBank, g_LitPolyBank, g_DLinkBank; sb_Init2 8/64/64, 8/64/64, 12/512/2048). Three globals of the earlier
  phases are renamed after their real use: g_bDeviceReady -> g_pLastCloudMap, g_pSurfaceMemory -> g_pCloudMapIntensity,
  g_bClearedThisFrame -> g_nRendersSinceClear (common_init.cpp, d3d_draw.cpp); soft_objectqueues' g_WorldModelBank is
  g_DLinkBank.

Supporting changes:

- `scripts/build_renderer.py`: a manifest function name may be `re:REGEX` (the one object symbol matching it -- for
  Intel's hashed static-initialiser names `___sti__<file>_<hash>` and atexit destructor stubs `__<hex>`, which change
  with the compile); TU key `seeded_includes` (a seeded header unit searched first). Verification code unchanged.
- `recon/renderer/manifest.json`: particle TU, common_draw TU (d3d -O1, soft -O2, both SDK modules), new draw
  functions, SDK texture define; the soft modules' common_draw static initialiser is `not_linked`.

## 3. ICL findings used in this phase

- **Chained assignment store order differs between the compilers.** `a = b = x` is stored innermost-first by ICL 3.0
  and outermost-first by ICL 2.4. d3d_BindLightmap needs `pUV[1] = pUV[0] = s` for 2.1 and the opposite chain for the
  SDK (relocation order of the two stores; a wrong order binds the symbols crosswise). Same rule fixes
  r_SetPolyFunctions / r_StartDrawWorld on 2.1.
- **Hashed compiler names.** -O1 TUs get `___sti__<file>_cpp_a50f668c` (2.1) / `___sti__<file>_cpp____7DStream__6B_`
  (SDK) static initialisers and `__<hex>` destructor stubs whose hex part changes per compile; matched by regex.
- **-Qip dual entry.** A non-static function called inside its TU gets a stack stub plus a register entry; a callee
  whose caller is missing from the TU compiles as a plain stack function (r_SetupFastProjection, 9 bytes: its caller
  r_InitFrustrum2 is not reconstructed yet).
- **Functions containing (inlined) asm are compiled almost literally.** r_InitFrustrum2 0x13e00 reloads its parameters
  every statement and computes constants such as -1.0f at run time; it can be translated statement by statement.
- **FP pool closure.** All functions of a TU that use .data1 constants bind one pool block, so a function can only be
  proven together with every pool user before it in the TU. In common_draw this ties r_IsPortalVisible (proven) to the
  remaining pool users: GetSpecularFromPoint (0x57280), SetupPerspectiveMatrix / SetupSkyStuff, r_InitFrame
  (0x572bc..0x572d4), r_InitFrustrum2 (0x572dc..0x57314, constants referenced in descending order) and r_InitFrustrum
  (0x57320..0x5732c).

## 4. Residues (UNPROVEN, with diagnosis)

| function | images | delta | diagnosis |
|---|---|---|---|
| d3d_RenderScene 0x19970 | d3d 2.1 (1422 of 1796 B), SDK 0x19290 | frame slots | Both original compilers keep the cloud-map mip pointer (pData+0x48) in a frame slot used only for its width; our build propagates it, so every later slot is 4 bytes lower. Tried mixed pData/pMip forms, casts, array decay, block scope, `register`, `volatile` (worse), an inline helper (worse). Logic and the light-map / object loops otherwise match. |
| r_EndDrawWorld 0x19760 | d3d 2.1, SDK (91 of 100 B) | inlining | Our ICL inlines the static single-call r_DrawFlatPolies; both originals call it. Tried static / non-static, definition order, `#pragma auto_inline`, a stub callee, a wrapper, a while form, -Ob variants. |
| r_DrawLightAddPoly 0x192b0 | d3d 2.1 (68 of 816 B), SDK (836 of 912 B) | store scheduling | The TLVertex coordinate stores are scheduled differently; the SDK version differs further (source or ICL 2.4). |
| d3d_ProcessParticleSystem 0x29f70 | d3d 2.1 (37 of 272 B), SDK (16 of 292 B) | block layout | The fail path of the inlined sphere clip test is placed differently; 2.1 also swaps ebx/ebp. |
| r_SetupFastProjection | all four (9 of 80 B) | missing caller | Needs r_InitFrustrum2 in the TU for the -Qip register entry. |
| common_draw static initialiser | d3d 2.1, SDK (9 of 16 B) | frame | The image has a framed empty body (push ebp / mov ebp,esp ...), ours a bare `ret`; cause not found. |
| r_SetPolyFunctions (SDK) | SDK (110 of 112 B) | source / compiler | The 2.1 form is strict; the SDK store order did not follow from the chain rule alone. |
| d3d_CreateAndLoadTexture (SDK) | SDK (916 of 1004 B) | register | iFormat in a register vs a frame slot. |
| d3d_GetPaletteData, d3d_TransferTexture | d3d 2.1 + SDK | unchanged | see renderer_phase4.md. |
| d3d_Init, soft d3d_StrUpper, soft d3d_CreateContext, soft d3d_BindTexture, soft r_CalcRamps, soft d3d_InitTextureTables | unchanged | | see renderer_phase3.md / renderer_phase4.md. |

Not reached this phase: r_DrawSprite 0x307b8 with its clipper 0x2e7f0 and helpers, the clipper draw TU (0x1000 /
0x26d0 / 0x50f0), the world / BSP path beyond RenderScene.

## 5. Licence hygiene

Seed-derived text stays in the copy-range seeded units (renderer_avp2, the new renderer_misc); the new own file
d3d_particles.cpp has 1 verbatim seed line of 49, d3d_texture.cpp 3 of 667. `python scripts/seedtext_audit.py
recon/renderer`: the highest count in any file is 7 (common_stuff.cpp, unchanged); the ratio flags are the same four
tiny files as in phase 4.

## 6. Next steps

1. Finish the common_draw TU in pool order: GetSpecularFromPoint, SetupPerspectiveMatrix, SetupSkyStuff, r_InitFrame,
   r_InitFrustrum2 (literal translation of the asm-bearing function: parameters pParams +8, pViewBox +0xc, screen
   min/max +0x10..+0x1c, pPos +0x20, pRot +0x24, pScale +0x28; near/far clamp 3..50000; inline
   quat_ConvertToMatrix), r_InitFrustrum. This also proves r_SetupFastProjection on all four images.
2. RenderScene frame slot (cloud-map mip pointer) and the r_EndDrawWorld inlining decision; both block the rest of the
   draw TU on 2.1 and SDK.
3. Sprite unit (r_DrawSprite + clipper 0x2e7f0 + projection copy 0x2e6d0 + light helpers) and the clipper draw TU.
4. ProcessParticleSystem block layout (two images, 16-37 bytes).
