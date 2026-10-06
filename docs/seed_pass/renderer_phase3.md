# Renderer reconstruction, phase 3

Continuation of docs/seed_pass/renderer_phase2.md (Intel C/C++ 3.0 for the 2.1 renderers, ICL 2.4 for the SDK 24.2a
oracle builds). Proof layer unchanged: `scripts/build_renderer.py` (engverify: identical bytes, every relocation proven,
bijective symbol <-> address bindings). Nothing in the engine reconstruction, the engine seeded units, engverify or
build_engine was touched.

Reproduce:

```
set PYTHONHASHSEED=0
python scripts/materialize_seeded.py renderer_surface renderer_jupiter renderer_avp2
python scripts/build_renderer.py
python scripts/seedtext_audit.py recon/renderer
```

## 1. Result

EXACT_MATCH object bytes / functions from `build_renderer.py` (status file `analysis/renderer_recon_status.json`):

| image | before (phase 2) | after (phase 3) | new |
|---|---|---|---|
| d3d.ren 2.1 | 14,288 B / 81 fn | **21,888 B / 111 fn** | +30 fn |
| soft.ren 2.1 | 8,368 B / 66 fn | **9,904 B / 83 fn** | +17 fn |
| d3d.ren@sdk24.2a | 14,160 B / 75 fn | **21,008 B / 101 fn** | +26 fn |
| soft.ren@sdk24.2a | 7,232 B / 56 fn | **9,024 B / 74 fn** | +18 fn |

Inventory view: d3d.ren 21,685 B in 192 inventory functions of 264,276 first-party bytes (phase 2: 14,103 B / 138);
soft.ren 9,769 B in 142 of 162,023 (phase 2: 8,244 B / 110). No function that was strict before phase 3 lost its strict
status on any of the four images (per-function comparison against the phase-2 status file). Every function strict on an
SDK oracle is strict on the corresponding 2.1 image too (oracle cross-check: 101/101 d3d, 74/74 soft).

## 2. Per-unit results

| unit (source) | layer | new strict functions | images |
|---|---|---|---|
| d3d_init (`recon/seeded/renderer_avp2/d3d_init.cpp`, moved from `recon/renderer/d3d`) | seeded copy ranges, AVP2 d3d_init.cpp | d3d_GetDeviceCaps 0x1c6e0, d3d_InitDevice 0x1d210 (the unit is now complete: 18 fn / 6,128 B on d3d.ren) | d3d 2.1 + SDK (0x1b1f0, 0x1bcd0) |
| drawobjects (`recon/seeded/renderer_jupiter/drawobjects.cpp`) | seeded copy ranges, Jupiter drawobjects.cpp | d3d_TermObjectModules, d3d_FlushObjectQueues, d3d_InitObjectQueues, d3d_InitObjectModules (handler table g_ObjectHandlers, 20-byte entries, 10 types) | all four |
| d3d_surface (`recon/seeded/renderer_surface`) | seeded | d3d_ReallyBlitToScreen (d3d 0x1efe0, soft 0x5210), d3d_SwapBuffers (d3d 0x1f430, both SDK) | see residues for the SDK ReallyBlitToScreen |
| d3d_objectqueues.cpp (ours) | own | sprite / world-model / poly-grid / line-system PreFrame + ProcessObject, d3d_ProcessModel | d3d 2.1 + SDK |
| d3d_drawqueues.cpp (ours) | own | d3d_DrawSolidModels, d3d_DrawTranslucentModels, d3d_DrawParticleSystems | d3d 2.1 + SDK |
| d3d_drawstate.cpp (ours) | own | d3d_DisableTexture, d3d_SetTextureStates2D, d3d_Set/UnsetTranslucentObjectStates, d3d_SetTLVertexBufferSize, d3d_FreeObjectQueue | d3d 2.1 + SDK |
| d3d_lightadd.cpp (ours) | own | d3d_SetLightAddStates, d3d_UnsetLightAddStates | d3d 2.1 (no SDK copy matched) |
| d3d_clippoly.cpp (ours, -O1 -Qip) | own | d3d_ClipPolygon 0x9290 (the clip-flag dispatcher), d3d_GetPolyVertices 0x8f20 | d3d 2.1 |
| soft_objectqueues.cpp (ours) | own | sprite / poly-grid / particle-system PreFrame, ProcessSprite / PolyGrid / Model / WorldModel, d3d_DrawModels | soft 2.1 + SDK |
| soft_texture.cpp (ours) | own | d3d_SetTexture, d3d_SetTexturePolygon, d3d_DisableTexture, d3d_FreePaletteTables | soft 2.1 + SDK |
| common_stuff.cpp (ours) | own | d3d_CountSetBits on both SDK images (`#ifdef D3D_SDK242`: WORD counters) | SDK d3d + SDK soft |
| soft_device.cpp (ours) | own | d3d_CreateContext attempted, residue (section 3) | - |
| soft_draw.cpp (ours) | own | InitObjectModules / InitPolyDrawPools names and call order corrected (needed for the drawobjects binding) | - |

Method notes that carried this phase:

- **Constant propagation of pointer arguments under -Qip** (GetDeviceCaps: ICL 3.0 folds `pCaps` into absolute global
  addresses because the only caller passes a global). The source must keep the parameter; the binary has no trace of it.
- **ICL 3.0 frame slots follow first reference** (ReallyBlitToScreen: the locals had to be referenced in binary order;
  declaration order is irrelevant). Independent global stores are frequently emitted in reverse source order.
- **Block layout is CFG-based**: blocks ending in goto / break are sunk to the end; the else branch is placed first.
- **Duplicate address bindings** (two symbols at one address) fail the bijection check: one list header used both as a
  count and as a DList had to be expressed through `dl_RemoveAt` on the DList only; DrawTranslucentModels needed an early
  return plus `dl_TieOff` instead of an explicit list reset.
- **Names**: Jupiter drawobjects.cpp handler names, Shogo Linux soft.ren symbols and the Shogo Mac software-renderer PEF
  traceback TU lists (r_SetTexture etc., Mac soft_texture.cpp) for soft.ren; the rest ours.
- Released AppHeaders `dlink.h` (dl_TieOff / dl_Insert / dl_RemoveAt / dl_InitList) and StdLith `struct_bank.h`
  (sb_Allocate / sb_Free) inlines: every object queue is a 16-byte ObjectLink from g_ObjectBank linked at a list head.

## 3. Residues (UNPROVEN, with diagnosis)

| function | images | delta | diagnosis |
|---|---|---|---|
| d3d_Init (common_init) | all four (451-513 B differ) | block layout | The requested-device search: the binary places the success block before the try-all loop and reaches the final test by an unconditional jmp. About 15 control-flow forms tried (goto, break, guard flags, do/while, else-TryAll, assignment in condition, if / else-if chains). Assignment-in-condition reproduces the `mov ebx,0` of the -O1 build; a probe shows ICL sinks goto-ending blocks, so the layout probably comes from a construct not yet found (a macro-generated loop, or a different split of the function). |
| d3d_StrUpper | soft 2.1 (40 B), soft SDK (6 B) | addressing operand order | `[ebp+esi]` vs `[esi+ebp]`; expression, declaration, name and flag variants make no difference, so the operand order is decided by TU context (other functions / inlining state in the real common_stuff.cpp). |
| d3d_CreateContext (soft_device) | soft 2.1 (187 of 848 B), SDK (616 of 832 B) | sky-vertex loop | The intensity loops and the frame match. The sky loop in the binary iterates a vertex pointer without a counter; every indexed form changes the global register allocation. SDK differs more (RenderContext 0x434, ICL 2.4). |
| d3d_ReallyBlitToScreen | both SDK images | ICL 2.4 slot order | Strict on both 2.1 images after the locals-first form; ICL 2.4 assigns frame slots differently and needs its own form. |
| ProcessParticles d3d 0x29f70 | d3d 2.1 | 37 B (ebx/ebp swap, epilogue order) | Inlines GetSphereClipFlags and needs the -O1 push-style call; reverted (not in the build). |
| clipper draw functions d3d 0x1000 (5,829 B) / 0x26d0 (6,593 B) | d3d 2.1 / 2.0 | not attempted | Large rasterising draw bodies with register-entry internal callees; need the callee unit first. |
| projection copies d3d 0x50f0 / 0x2e6d0 (220 B each, identical bytes) | d3d 2.1 | not attempted | Two static copies of one inline in two different TUs; each must be emitted by its own TU (one definition would collapse to one address and fail the bijection). |
| poly-grid / sprite draw passes, d3d texture unit, soft r_CalcRamps / BindTexture | - | skipped | Need register-entry callees (r_DrawPolyGrid 0x2a36c, r_DrawSprite 0x307b8) or static callees inside the same unit; too large for this phase. |

## 4. Licence hygiene

Seed-derived text lives only in the copy-range seeded units: `recon/seeded/renderer_avp2` (d3d_init.cpp now complete
there), `recon/seeded/renderer_jupiter` (new drawobjects.cpp), `recon/seeded/renderer_surface` (d3d_surface.cpp
re-recreated). `python scripts/seedtext_audit.py recon/renderer`: highest verbatim-line count in any file is 7
(common_stuff.cpp, unchanged); the new own files have 0-6 (d3d_objectqueues 6, soft_objectqueues 4, d3d_drawstate 2,
d3d_drawqueues 1, d3d_clippoly 0, d3d_lightadd 0). The render-state functions use SETRS / SETTSS macros so the call lists
are not seed text. The four ratio flags (SEEDED-UNIT mark at the default 25 % ratio) are the same as before phase 3:
tiny files where 1-4 matching lines exceed the ratio (appheaders_inl.cpp, appheaders_inl_o1.cpp, bdefs.h, soft_draw.cpp).

## 5. Next steps

1. d3d_Init: try splitting the device search into a static helper (the 2.1 build may inline it) and the macro-loop
   hypothesis; it is the largest single residue (764-1144 B per image).
2. The model draw unit (drawmodel.cpp) and the sprite / poly-grid units: reconstruct the register-entry callees
   (r_DrawSprite, r_DrawPolyGrid) so the draw passes and ProcessParticles can join.
3. The 220-byte projection inline: place it in the two TUs whose callers sit next to 0x50f0 and 0x2e6d0.
4. ICL 2.4 forms for ReallyBlitToScreen and the SDK CreateContext.
