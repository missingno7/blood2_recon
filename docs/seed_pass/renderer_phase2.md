# Renderer reconstruction, phase 2 (Intel C/C++ 3.0 pinned)

Continuation of docs/seed_pass/renderer_avp2.md after the 2.0/2.1 renderer compiler was pinned (Intel C/C++ 3.0 98309,
docs/toolchain.md). Two layers are kept apart as before: **proof** = `scripts/build_renderer.py` (engverify unchanged:
identical bytes, every relocation proven, bijective symbol <-> address bindings) on the Blood II 2.1 modules **and** on the
LithTech SDK 24.2a builds of the same renderers (ICL 2.4: the second, independent compile oracle); **hypothesis** = the AVP2
seed sweep (`scripts/seedsweep.py` / `scripts/renseed.py` / `scripts/leverage.py`).

## 1. Result in one paragraph

Strict 2.1 renderer coverage went from 2,144 B / 18 functions (d3d.ren) and 3,088 B / 21 functions (soft.ren) to
**14,288 B / 81 functions (d3d.ren)** and **8,368 B / 66 functions (soft.ren)** (object bytes of EXACT_MATCH functions; the
inventory view: d3d.ren 14,103 B in 138 inventory functions of 264,276 first-party bytes, soft.ren 8,244 B in 110 of
162,023), and every new function is also proven on the SDK 24.2a oracle where that build contains it (d3d.ren@sdk
14,160 B / 75 fn, soft.ren@sdk 7,232 B / 56 fn; 74 resp. 55 of them strict on 2.1 too): **one source text, two Intel
compilers, four images.** Whole units closed (all functions of the unit that the image links): the plane clippers,
common_init (all but Init), the device-state slots of both renderers, the d3d.ren device helpers (render-state defaults,
z-buffer / attached-surface callbacks, the PowerVR / Permedia 2 check), the optimized 2D slots, d3d_draw's
Clear / ConvertMatrix / SetD3DTransformStates, soft_draw's BlitToScreen3D / Clear / InitFrameStuff, the engine's own
`counter.cpp` (compiled into both renderers), the transform setup, d3d_CalcLightAdd, the model / sprite vertex transforms and
warble, d3d_GetSphereClipFlags, the texture release side of soft.ren. The new evidence sources that carried most of it: the
**released AppHeaders** (matrix_ops.h / dlink.h / DVector.h inlines and macros, ORIGINAL_RELEASED_SOURCE), the **Jupiter
legacy/runtime sources** (polyclip.h, 3d_ops.h ClipExtra, d3d_SetupTransformation, d3d_CalcLightAdd: near-verbatim LT1
survivors), the **engine reconstruction's own sources** (counter.cpp, the LT1 quaternion routine) and the AVP2 seed for unit
shapes. Measured version deltas (SDK 24.2a vs 2.1, `D3D_SDK242`): the RenderContext is 0x434 bytes (2.1: 0x430) and
SetDefaultRenderStates has no D3DTSS_TEXCOORDINDEX stage set-up; soft.ren's float conversions use `-Qrcd`; Init differs per
renderer by #ifdef.

## 2. Task 1: the AVP2 seed sweep with ICL 3.0 (hypothesis layer)

`SEEDS['avp2_d3dren']` now compiles with `intel_cc_3.0` (`-Qvc5 -O2 -Qip`, DX7 headers, VC5 SP3 fallback kept). ICL 3.0's
front end accepts all 52 units (ICL 2.4: 46 + 6 VC5 fallbacks for the STLport units), 2,426 seed functions (was 1,796).
`PYTHONHASHSEED=0`.

| class (bytes / functions) | d3d.ren ICL 2.4 | d3d.ren **ICL 3.0** | soft.ren ICL 2.4 | soft.ren **ICL 3.0** |
|---|---|---|---|---|
| STRICT_EXACT_CANDIDATE | 48 / 1 | 48 / 1 | 48 / 1 | 48 / 1 |
| NEAR_CODEGEN_ONLY | 1,474 / 11 | **7,211 / 27** | 1,036 / 7 | **2,643 / 17** |
| NEAR_LOCAL_DELTA | 6,457 / 21 | 3,543 / 22 | 2,165 / 16 | 2,936 / 21 |
| STRUCTURALLY_RELATED | 1,216 / 9 | 1,486 / 9 | 2,293 / 6 | 2,351 / 5 |
| MAJOR_SOURCE_DELTA (name-paired) | 7,473 / 15 | 6,907 / 11 | 5,636 / 16 | 5,187 / 15 |
| **NEAR total** | 7,979 (3.0 %) | **10,802 (4.1 %)** | 3,249 (2.0 %) | **5,627 (3.5 %)** |
| NEAR, features only | 7,888 | 10,711 | 2,889 | 5,267 |

NEAR_LOCAL pairs became NEAR_CODEGEN_ONLY where the only delta was the compiler (the plane-clipper run d3d.ren 0x40a0-0x51cc:
7 functions, 4,319 B, now NEAR_CODEGEN_ONLY), and the STLport units (d3d_draw, ...) now contribute ICL code (d3d_draw near
1,353 B). Precision on the ABI-slot truth set (name+features): d3d.ren 26/30 correct (0.87; ICL 2.4: 31/32), soft.ren 27/28
(0.96; 29/29): more of the small slot functions now find a feature-paired NEAR_LOCAL look-alike in the bigger seed (Start3D,
End3D, RenderCommand, BlitToScreen in d3d.ren) -- feature pairs stay "unconfirmed" as before.

**Leverage routes** (`scripts/leverage.py`; `scripts/atlas.py` now also folds `analysis/renderer_recon_status.json`, like
the drivers' status, so renderer STRICT is visible):

| route (bytes) | d3d.ren before | after sweep | after phase 2 | soft.ren before | after sweep | after phase 2 |
|---|---|---|---|---|---|---|
| STRICT | 0 | 0 | **13,098** (76 fn) | 0 | 0 | **7,461** (59 fn) |
| SEED_NEAR | 597 | 523 | 0 | 789 | 1,042 | 0 |
| SEED_NEAR_UNCONFIRMED | 7,382 | 10,279 | 2,979 | 2,460 | 4,585 | 2,047 |
| SEED_RELATED | 8,689 | 8,393 | 5,993 | 7,929 | 7,538 | 5,001 |
| BINARY_GUIDED | 14,905 | 14,426 | 13,289 | 20,851 | 20,625 | 20,068 |
| NAMED | 30,434 | 30,506 | 30,315 | 48,875 | 48,621 | 48,553 |
| NO_PRACTICAL_ROUTE | 202,269 | 200,149 | 198,602 | 81,119 | 79,612 | 78,893 |

(The leverage STRICT column counts atlas functions whose whole extent is strict, so it is below the object-byte totals of
section 1: register-entry pairs and functions that share an atlas extent with unreconstructed code are not counted.)

## 3. Toolchain facts measured in this phase

* **Per-file flags, both compilers:** d3d.ren units are `-O1 -Qip` (common_init, common_stuff, surface, optimized surface,
  counter) or `-O2 -Qip` (clippers, d3d_init, 3d_ops, the AppHeaders inline copies) or `-O2` **without -Qip** (the transform
  unit: with -Qip the quaternion routine gets a register entry and is inlined). soft.ren is `-O2 -Qip`, and its common_init
  needs **`-Qrcd`** (float->int without the truncating control-word switch: soft.ren Init `fistp` without `fldcw`; 1 `fldcw`
  in the whole module).
* ICL 3.0 compiles unary minus as `0.0 - x` (`fld [0]; fsub`), ICL 2.4 as `fchs` -- same source (the clippers).
* ICL 3.0 emits a run of independent global stores in **reverse statement order** (d3d/soft Init): the source order is
  recovered by reversing.
* `!!x` vs `x != 0.0f`: identical out-of-line code, but only the `!!` form is not inlined into the caller by -Qip
  (d3d_IsNullRenderOn, Jupiter's form).
* `if(flag) return 0; flag = 1; return 1;` makes ICL 3.0 store the tested value back on the early path (soft Start3D 0x142b9).
* String literals are `??_C@` COMDATs (proven by contents); FP constants live in a per-object `.data1` pool referenced
  through the section symbol. **build_renderer.py change:** objects are verified as copies whose data-section symbols
  (`.data1/.data/.bss/.rdata`) are renamed per object (`qualified_copy`), the same qualification engverify applies to every
  other file-local symbol; each object's pool must still bind to exactly one image address (bijection unchanged). Without it,
  two Intel objects with FP constants could never both be strict.
* Other build_renderer.py additions: TU `object` (one source compiled more than once with different defines) and TU
  `include_dirs`.

## 4. Units (proof layer)

All rows: EXACT_MATCH under unchanged engverify rules. "SDK" = also strict on the SDK 24.2a oracle (ICL 2.4).

| unit (source) | d3d.ren 2.1 | soft.ren 2.1 | SDK d3d / soft | provenance |
|---|---|---|---|---|
| plane clippers `d3d_clip.cpp` + `polyclip.h` + `3d_ops.h` (seeded renderer_jupiter) | ClipNear/Left/Top/Right/Bottom/Far 0x40a0-0x50d9, 4,160 B | - (no out-of-line copies) | 6 / - | Jupiter runtime polyclip.h body (one edit: `int iPrev, iCur`), LT1 TLVertex/ClipExtra from Jupiter tools/shared 3d_ops.h (no specular alpha), plane tests/intersections ours |
| `transform.cpp` (seeded renderer_jupiter) | quat_ConvertToMatrix 0xac10, d3d_SetupTransformation 0xad10 | 0x95a0, 0x1acf0 | 2 / 2 | Jupiter d3d_SetupTransformation + sdk ltquatbase quat_ConvertToMatrix, LT1 types; soft.ren has them in two units (two objects) |
| `3d_ops.cpp` (seeded renderer_jupiter) | d3d_CalcLightAdd 0x12d40 | 0x1000 | 1 / 1 | Jupiter 3d_ops.cpp + AppHeaders VEC_DISTSQR |
| `common_init.cpp` (seeded renderer_avp2) | FreeDeviceList, IsNullRenderOn, ListDevices, GetHook, FreeDDraw, Term, GetSurfaceFormat, EnumModesCallback, GetSupportedModes, FreeModeList, RenderDLLSetup (11 of 12) | 10 of 11 (no ListDevices: unreferenced) + GetSurfaceFormat | 11 / 10 | ours from the binary, Talon unit shape (AVP2); `#ifdef RENDERER_SOFT` for m_bHardware and the soft Init settings |
| `d3d_init.cpp` (ours) | EnumAttachedSurfacesCallback, SetDefaultRenderStates, EnumZBufferFormatsCallback, IsConsoleVarString (+ register entry), CheckSpecialCards, DeleteContext, FreeDevice, TermDevice, RenderCommand, GetInfoFlags, Start3D, End3D, IsIn3D, SetSoftSky, InitFrameStuff, CreateContext (0x1c9c0-0x1ce7f, 0x1cea0-0x1d208) | - | 16 / - | ours; SDK RenderContext 0x434 with +0x10 = 1 and no texcoord-index stage states (`D3D_SDK242`); device globals named from their use (g_pClipper 0x52af4, g_pZBuffer 0x52af8, g_pD3DViewport 0x53228, g_pD3DMaterial 0x5322c, g_pDirect3D 0x53230, g_bZBufferEnable, g_MipMapBias, g_ZBufferFormat ...) |
| `d3d_draw.cpp` (seeded renderer_avp2) | d3d_Clear 0x19650, d3d_ConvertMatrix 0x197d0, d3d_SetD3DTransformStates 0x198a0 | - | 3 / - | ours, Talon d3d_draw shape (AVP2), D3DMATRIX transpose by value |
| `drawmodel.cpp` (seeded renderer_jupiter, own) | d3d_TransformModelVert (`__fastcall`), d3d_ResetModelWarble, d3d_TransformModelVertWarble 0x10c50-0x10dd8 | 0xf190-0xf2f8 (soft: `-Qrcd`) | - / - | Jupiter drawmodel shapes + AppHeaders MatVMul_H / VEC_MULSCALAR; no out-of-line SDK 24.2a counterpart found |
| `drawsprite.cpp` (seeded renderer_jupiter, own) | d3d_TransformSpriteVerts 0x2cbd0 | 0x1ae20 | - / - | Jupiter drawsprite + MatVMul_InPlace_H |
| `setupmodel.cpp` (ours) | d3d_GetSphereClipFlags 0x2a1c0 | 0x1ac70 | - / - | ours from the binary (Jupiter name) |
| `soft_draw.cpp` (ours) | - | d3d_BlitToScreen3D 0x23ea0, d3d_Clear 0x24000, d3d_InitFrameStuff 0x240b0 | - / 3 | ours |
| `d3d_optimizedsurface.cpp` (seeded renderer_avp2) | DestroyTiles, DeoptimizeSurface, Start/EndOptimized2D, IsInOptimized2D | - | 5 / - | ours, IDirect3DDevice3 render / texture-stage states |
| `soft_device.cpp` (ours) | - | DeleteContext, GetInfoFlags, Start3D, End3D, IsIn3D, Start/EndOptimized2D, IsInOptimized2D, SetSoftSky | - / 9 | ours (pin shapes), `memcpy` sky copy |
| `soft_texture.cpp` (ours) | - | FreeTextureData (+ register entry), UnbindTexture, QueryDeletePalette | - / 3 | ours |
| `soft_stubs.cpp` (ours) | - | + OptimizeSurface (folded with GetInfoFlags), DeoptimizeSurface (folded empty) | - / + | ours |
| engine `counter.cpp` (seeded engine_avp2, compiled for the renderers) | cnt_StartCounter, cnt_EndCounter, Counter ctor, EndMicro 0x16680-0x16700 | 0x4e10-0x4eb0 | 4 / 4 | the engine reconstruction's LT1 counter.cpp unchanged (`bdefs.h` stand-in in recon/renderer/include); unreferenced members NOT_LINKED (/OPT:REF) |
| AppHeaders inline copies `appheaders_inl*.cpp` (proxy TUs) | Mat_Identity, MatMul, MatVMul, MatVMul_3x3, MatVMul_H, MatVMul_InPlace_H, MatVMul_InPlace_3x3, dl_Insert, sb_Allocate (Misc/struct_bank.h) | Mat_Identity, MatMul, MatVMul, MatVMul_3x3, MatVMul_H, MatVMul_InPlace_3x3 | 8 / 2 | ORIGINAL_RELEASED_SOURCE bodies; the file only makes the compiler emit them (their own TUs are not reconstructed: proxy) |
| surface, common_stuff (phase 1) | unchanged (10 + 8) | unchanged (11 + 7) | | |

## 5. Residues with diagnosis

* **d3d_Init (d3d.ren 0x16010, SDK 0x17560) and soft d3d_Init (0x4580, SDK 0x4550)** -- one source for all four (soft adds
  pixeldouble / d3dmmx / d3drgb under `RENDERER_SOFT`). Everything matches except the block layout of the requested-device
  search: the binaries place the success block (`pDevice = found; -> final test`) right after the "Can't initialize" message,
  before the try-all loop, and d3d.ren (-O1) also materializes the inlined FindDevice's "not found" result (`mov ebx,0; test`).
  Tried (2.1 and SDK): goto vs `if(!pDevice)` guard, if/else orientations, FindDevice static / inline / non-static / defined
  after Init / manually inlined with a result variable or goto, early-return variants -- every non-goto form changes the
  register allocation more (pTest and pDevice coalesce). Diagnosis: source form not found (same in all four builds, so not
  the compiler).
* **d3d.ren / soft.ren ReallyBlitToScreen (2.1 only)** -- ICL 3.0 orders the frame differently (2.1: colorKey, destRect, fx,
  srcRect from the top; ours: fx, colorKey, destRect, srcRect); SDK 24.2a (ICL 2.4) is exact with the same text. Declaration
  order, scope of the colour key, local names, preceding functions (TU context), the rect copy form (inline function,
  macro, field copies, struct copy, reference helper) were tried: none changes ICL 3.0's frame order. Diagnosis: compiler build
  or an unknown TU-context input, not the statements.
* **d3d.ren SwapBuffers (2.1)** -- 19 bytes: 2.1 places the Flip path at the end and jumps to the shared epilogue; turning the
  early returns into if/else reorders the frame (201 bytes). SDK SwapBuffers (both renderers) still has the phase-1 layout
  residue. Diagnosis: block/frame layout, open.
* **soft.ren StrUpper** (2.1; the SDK's `[ebp+ebx]` operand-order residue as before): unchanged.
* **Projection with z bias** d3d.ren 0x50f0 / 0x2e6d0 (220 B each, the clipper unit's FUN_100062e0 analogue): rows 0/1 are
  evaluated right-deep (constant term loaded first) while rows 2/3 are left-deep; 256 operand-order and 120 statement-order
  variants all give the same 33-byte difference. Not integrated.

## 6. Licence hygiene

New seeded units (copy-range text only, pinned base files): `recon/seeded/renderer_jupiter` (base jupiter_jsj2008 @ 0eab1828:
polyclip.h, 3d_ops.h, transform.cpp, 3d_ops.cpp derived; d3d_clip.cpp own) and `recon/seeded/renderer_avp2` (base
gh_avp2_recon @ 589e337b: common_init.cpp, d3d_optimizedsurface.cpp, d3d_draw.cpp -- written by us, but guided closely
enough by the Talon units that their API-call lines coincide; stored as copy ranges). `recon/renderer/` holds only our text
(d3d_init.cpp's render-state defaults are written through our own `SETRS` / `SETTSS` macros, same code);
`python scripts/seedtext_audit.py recon/renderer`: no file with >= 10 verbatim seed lines (max 7: common_stuff.cpp;
d3d_init.cpp 6 of 101; the ratio flags are 1-4 line hits in tiny files: `#include "basetypes_de.h"`, soft_draw.cpp's
function signatures / `memset(&fx, 0, sizeof(fx))`).

## 7. Next renderer clusters (ranked)

| # | cluster | evidence | expected |
|---|---|---|---|
| 1 | d3d.ren device unit remainder: GetDeviceCaps 0x1c6e0 (728), **InitDevice 0x1d210-0x1decb (3.3 KB)** (SDK 0x1bce0..) | strings (z-buffer / viewport / material / lightmapping messages), AVP2 FUN_1001acc0/1001aa70 shape, DX6 interfaces; all its callees are now strict | completes the d3d_init TU (~4 KB); InitDevice is long but linear |
| 2 | soft.ren CreateContext 0x14390 (871) | lightmap colour scaling + sky set-up; SDK twin | completes soft_device |
| 3 | texture units: d3d.ren 0x1f5b0-0x22a00 (13 KB, slots Bind/Unbind/QueryDeletePalette/SetMasterPalette + format enumeration, CalcShift NEAR_CODEGEN 0.98), soft.ren 0x24f20-0x25900 (BindTexture 1.5 KB) | AVP2 d3d_texture, register-entry statics need the whole unit | large |
| 4 | the clipper unit's draw functions d3d.ren 0x1000 (5.8 KB) / 0x26d0 (6.6 KB) + projection 0x50f0, the flag dispatcher 0x9290 (416, NEAR_LOCAL 0.91) | inline clip sequences use the proven clippers | large |
| 5 | further Jupiter survivors (the 0x197d0 / 0x2a1c0 / 0x2cbd0 / 0x1ac70 / 0x1ae20 helpers are done): soft.ren 0x15f0, the rest of drawmodel / drawsprite / setupmodel around the proven helpers | pattern of this phase: Jupiter text + LT1 types + AppHeaders macros | small, cheap |
| 6 | Init / ReallyBlitToScreen / SwapBuffers residues | section 5 | needs a new idea |

## Reproduce

```
set PYTHONHASHSEED=0
python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren --recompile
python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren --features-only
python scripts/renseed.py
python scripts/build_renderer.py          # strict: d3d.ren, soft.ren, both SDK 24.2a oracles + cross-check
python scripts/atlas.py && python scripts/leverage.py
python scripts/seedtext_audit.py recon/renderer
```
