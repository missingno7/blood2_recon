# Renderer reconstruction, phase 4

Continuation of docs/seed_pass/renderer_phase3.md (Intel C/C++ 3.0 98309 for the 2.1 renderers: d3d.ren -O1 -Qip,
soft.ren -O2 -Qip; ICL 2.4 for the SDK 24.2a oracle builds). Proof layer unchanged: `scripts/build_renderer.py`
(engverify: identical bytes, every relocation proven, bijective symbol <-> address bindings). Nothing in the engine
reconstruction, the engine seeded units, engverify, build_engine, recon/drivers or the deltaclass logic was touched.

Reproduce:

```
set PYTHONHASHSEED=0
python scripts/materialize_seeded.py renderer_surface renderer_jupiter renderer_avp2
python scripts/build_renderer.py
python scripts/seedtext_audit.py recon/renderer
```

## 1. Result

EXACT_MATCH functions / object bytes from `build_renderer.py` (`analysis/renderer_recon_status.json`):

| image | before (phase 3) | after (phase 4) | new |
|---|---|---|---|
| d3d.ren 2.1 | 111 fn / 21,888 B | **143 fn / 31,536 B** | +32 fn / +9,648 B |
| soft.ren 2.1 | 83 fn / 9,904 B | **90 fn / 10,512 B** | +7 fn / +608 B |
| d3d.ren@sdk24.2a | 101 fn / 21,008 B | **118 fn / 24,720 B** | +17 fn / +3,712 B |
| soft.ren@sdk24.2a | 74 fn / 9,024 B | **76 fn / 9,328 B** | +2 fn / +304 B |

(Counts are status-file rows; dalloc / dalloc_z are strict in both columns under a new mangling, `unsigned long`, see 2.)

Inventory view: d3d.ren 31,252 B in 242 inventory functions of 264,276 first-party bytes (phase 3: 21,685 B / 192);
soft.ren 10,337 B in 151 of 162,023 (phase 3: 9,769 B / 142).

Regression check: every function strict in the phase-3 status file is still strict at the same address on all four
images (per-function comparison, `lost 0` on each image). Oracle cross-check: 118/118 d3d and 76/76 soft functions strict
on an SDK oracle are strict on the 2.1 image too.

## 2. Units

| unit | layer | new strict functions | images |
|---|---|---|---|
| d3d texture unit `recon/renderer/d3d/d3d_texture.cpp` (new, own text) | own (BINARY_DECOMPILED) | 26 functions 0x1f5b0..0x22a00: d3d_AddToString, d3d_GetPFFlagString, d3d_PrintFormatInfo, d3d_CalcShift, d3d_EnumTextureFormatsCallback, d3d_Get{Alpha,Interface,Normal,Lightmap}TextureFormat, d3d_FreePaletteData, d3d_CreateTextureSurface, d3d_CreateAndLoadTexture, d3d_InitLightmapPages, d3d_TermTextures, d3d_FreeAllTextures, d3d_FreeTexture, d3d_Clear/ShowTextureUploadStats, d3d_ListTextureFormats, d3d_LoadTexture, d3d_IsTextureFullbrite, d3d_BindTexture, d3d_UnbindTexture, d3d_QueryDeletePalette, d3d_SetMasterPalette, d3d_InitTextures | d3d 2.1 (all 26); SDK 24.2a: the 16 that are layout-identical there (format enumeration, palette free, stats, list, QueryDeletePalette, SetMasterPalette, TermTextures) |
| StdLith struct_bank (`struct_bank.cpp`, seeded `stdlith`, the engine's seeded unit compiled unchanged) | seeded (read-only reuse) | sb_Init, sb_Init2, sb_Term2, sb_Term, sb_AllocateNewStructPage | d3d 2.1 (0x41080..0x41150), soft 2.1 (0x284c0..0x285d0). The library member is linked into both renderers with the same bytes as in Server.dll / Client.exe; built with Visual C++ 5.0 SP3 and the engine's StdLith flags. |
| soft texture unit `recon/renderer/soft/soft_texture.cpp` (extended, own text) | own | r_GetPaletteTable 0x24f20, d3d_UpdatePaletteRamps 0x25880 | soft 2.1 + SDK (0x217a0, 0x220e0) |

Supporting changes:

- `scripts/build_renderer.py`: a translation unit may name its own `toolchain` / `compiler` (needed for the VC5 StdLith
  member). Verification code is unchanged.
- `recon/renderer/include/r_common.h`, `common/common_stuff.cpp`: `dalloc` / `dalloc_z` take `unsigned long` (the
  struct_bank member calls `?dalloc@@YAPAXK@Z`; the `unsigned int` mangling was a binding conflict). RenderStruct gains the
  texture memory counters at +0x48 / +0x4c.
- `recon/renderer/d3d/d3d_drawstate.cpp`: `g_pBoundTextures` is `RTexture *[2]` (defined in d3d_texture.cpp).
- `recon/renderer/manifest.json`: d3d_texture TU, struct_bank TU, soft_texture additions; `not_linked` for the inline
  copies the compiler emits standalone (dl_AddAfter, dl_Insert, sb_Allocate_z, d3d_CreateLightmapTexture).

## 3. ICL 3.0 findings used in this phase

- Inline asm: a function containing `__asm` loses the -Qip register convention. The 16-bit converter of
  d3d_TransferTexture is a separate inline function holding the asm (ICL inlines asm inline functions; the caller keeps
  its register parameters and ebp frame). ICL's assembler encodes `loopne`/`loope` as E1 and `loopnz`/`loopz` as E0;
  the binary has E0, so the source says `loopnz`.
- Static data layout: the .bss order of static variables follows their first reference in the TU (the palette remap
  `if(g_bRemapPalette) {...} else memcpy` order fixes it).
- FP constant pool: each compiled function gets its own .data1 entries, including the standalone copy of a non-static
  function that is later inlined everywhere and discarded by the linker. d3d_CreateLightmapTexture must stay non-static
  to produce the binary's three-entry 1.0f pool; it is listed as `not_linked`.
- Independent stores to globals come out roughly in reverse statement order; static (not address-exposed) globals can be
  scheduled past loads and calls. Relocation order matters to engverify even when the masked bytes match: a store pair in
  the wrong order binds two symbols crosswise and demotes other functions of the TU to CODEGEN_EQUIVALENT.
- `memcpy` of a DDPIXELFORMAT (not member-wise copy); `int` vs `uint32` loop counters change strength reduction; frame
  slots: function locals bottom-up in first-appearance order, block-scope / inline locals above them, inline parameters
  at the bottom.

## 4. Residues (UNPROVEN, with diagnosis)

| function | images | delta | diagnosis |
|---|---|---|---|
| d3d_TransferTexture 0x20460 | d3d 2.1 (1272 of 1864 B), SDK | register allocation | Frame layout matches for the first 23 slots; the remaining difference is the edi/ebx choice for the surface pointer and the `&ddsd` temporary, which shifts every following instruction. Needs a different local/temporary structure around the Lock call. |
| d3d_GetPaletteData 0x1ff40 | d3d 2.1 (1023 of 1164 B), SDK | frame slots | The DirectDraw-palette loop keeps its results at -0x70..-0x68 and pData in a frame slot; our build keeps pData in a register. |
| d3d_BindLightmap 0x220d0 | d3d 2.1 (78 of 724 B), SDK (160 B) | register choice | Tail stores of the UV scale and the return flag use a different register pair. |
| soft d3d_InitTextureTables 0x25e50 | soft 2.1 / SDK 0x22670 | relocation order only | Masked bytes match, but the five list-reset stores bind `g_PaletteList+4` / `+8` in the opposite order (binary: count, pal.prev, tex.prev, pal.next, tex.next; every form gives pal.next before pal.prev). Tried: all 120 orders of explicit stores, dl_InitList / dl_TieOff / chained-assignment forms (48), placement before / between / after the table loops, the function at the top of the TU, static / defined lists. Because the swapped binding demoted four strict functions of the TU, the function is not in the build; its tables g_TileRowOffsets 0x60254 / g_TileOffsets 0x5c654 are noted in the source. |
| soft r_CalcRamps 0x25900 | soft 2.1 / SDK | frame size | Frame 0x184c vs 0x185c: one 16-byte block of temporaries (the color/delta arrays and the float conversions) is laid out differently. |
| soft d3d_BindTexture 0x24fd0 | soft 2.1 / SDK | structure | The swizzle loops are reconstructed (tile addressing via g_WidthShifts); loop form and the mip-count clamp differ. |
| SDK texture unit variants | d3d SDK (CreateTextureSurface, CreateAndLoadTexture, FreeAllTextures, LoadTexture, UnbindTexture, InitTextures (1 B: `sizeof(RTexture)` 0x34), InitLightmapPages, ...) | layout | The SDK RTexture is 0x34 bytes with a different field order (SharedTexture at +0x28, a WORD at +0x2c, self pointer at +0x30), LoadTexture takes one argument and FreeTexture / IsTextureFullbrite do not exist. Needs a `D3D_SDK242` layout of the unit. |
| d3d_Init, d3d_StrUpper, soft d3d_CreateContext, SDK ReallyBlitToScreen | unchanged from phase 3 | | see renderer_phase3.md. |

Not attempted this phase (targets 1, 2, 4): r_DrawSprite 0x307b8 (9,378 B) with its clipper 0x2e7f0 (7,565 B), the poly
grid, the clipper draw functions 0x1000 (5,829 B) / 0x26d0 (6,593 B), RenderScene 0x19970. The two 220-byte projection
copies are static helpers of exactly these units: 0x50f0 is called only by 0x1000 (it follows ClipFar, so the d3d_clip
templates and the 0x1000 / 0x26d0 draw functions are one TU in the original), 0x2e6d0 only by r_DrawSprite. Both read the
same 4x4 matrix at 0x526b8 and divide by their own TU's 1.0f constant (0x57048 / 0x58f50), so each can only be proven
together with its caller's unit.

## 5. Licence hygiene

Seed-derived text stays in the copy-range seeded units; the StdLith struct_bank member is the engine's seeded unit
referenced read-only (not copied). `python scripts/seedtext_audit.py recon/renderer`: the new d3d_texture.cpp has 3
verbatim seed lines of 581, soft_texture.cpp 4 of 166; the highest count in any file is 7 (common_stuff.cpp, as in
phase 3). The ratio flags are the same four tiny files as before.

## 6. Next steps

1. Sprite unit: r_DrawSprite + its clipper 0x2e7f0 + the projection copy 0x2e6d0 + the light helpers 0x2e4c0 / 0x2e7b0
   (callees with register entry; the seeded drawsprite.cpp already holds d3d_TransformSpriteVerts).
2. Clipper draw TU: merge the d3d_clip templates with the draw functions 0x1000 / 0x26d0 and the projection copy 0x50f0
   (one TU in the original, see 4).
3. D3D_SDK242 layout of the texture unit (SDK RTexture 0x34) for the dual-oracle proof of the remaining 12 functions.
4. d3d_BindLightmap (78 B) and soft d3d_InitTextureTables (relocation order only) are the closest residues.
