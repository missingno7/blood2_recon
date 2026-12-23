# Renderer reconstruction notes

Comments moved out of the renderer sources on 2026-12-21. Line numbers refer to revision `6ee95d192`.

## src/renderer/common/appheaders_inl.cpp

Lines 12–16

```cpp
// Mat_Identity (2026-10-13): back in the proxy. Its native out-of-line callers are r_DrawPolyGrid (d3d.ren 2.1 call at
// 0x2a640) and a soft.ren polygrid body (call at 0x1b4ba), neither reconstructed on the native shape yet; common_draw's
// r_InitFrustrum2 expands it inline (native optimize-off body), so common_draw no longer emits the copy.
// Flags: the module defaults (2.1 ICL 3.0 -O2 -Qip, SDK 24.2a ICL 2.4 -O2 -Qip); copies that only an -O1 unit
// reproduces are in appheaders_inl_o1.cpp.
```

## src/renderer/common/common_draw.cpp

Lines 1–1

```cpp
// Phase11 TU closure work: complete ViewParams/frustum and frame inventory. Ordinary source only.
```

Lines 5–6

```cpp
// Strict helpers verified with scripts/build_renderer.py on Blood II 2.1 and SDK 24.2a, d3d and soft.
// r_InitFrustrum2 is strict (2026-10-12): Jupiter d3d_InitFrustum2 form under the LithTech optimize-off pragma.
```

Lines 178–181

```cpp
// Definition order (2026-10-12 measurement): ICL 3.0 -Qip defers functions that call inline candidates and
// compiles them in reverse source order after the eager ones; the native code and .data1 pool order
// (DrawCommonInit, InitLitPolyList, r_InitFrame, r_InitFrustrum2, r_InitFrustrum) therefore fixes the source order
// r_InitFrustrum, r_InitFrustrum2, r_InitFrame, r_InitLitPolyList, r_DrawCommonInit.
```

Lines 454–458

```cpp
// OURS: phase 11 frame closure, BINARY_DECOMPILED from Blood II 2.1 D3D 0x135c0
// and soft 0x1a40, with the AVP2 common_draw frame setup as SIBLING_SOURCE_GUIDED
// evidence. The original private names for several frame colors, counters, and the
// world light sample gate remain unknown. Field names below are OURS labels derived
// from the recorded offsets. This is a behavior reconstruction, not a strict match.
```

### Notes from the comment pass of 2026-12-23

- Shogo groups r_CalcLightAdd through r_DrawCommonTerm in a single object for soft.ren and glx.ren. Blood II places the core at d3d.ren 0x13310–0x135bb and soft.ren 0x1760–0x1a3b, and SDK 24.2a d3d.ren at 0x14770–0x14afb.
- The AVP2-Reconstructed portal test and projection cache descend from functions identified there as FUN_1000f458 and FUN_1000f6de.
- The Jupiter FPU helper is from `Jupiter/Engine/runtime/render_a/src/sys/d3d/common_draw.h` (SHA-256 `b851092feaf7129a0af7c1a03abc2886636b505af543542366a61107fe3f72e6`).
- The two inlined leaf-loop copies follow the polygon loop at d3d.ren 0x13756 and 0x1386e. The unsigned root-node comparison is at 0x13642.

## src/renderer/common/drawmodel.cpp

Lines 1–10

```cpp
// Blood II reconstruction -- LT1 renderers, model drawing unit (partial): the per-vertex projection of model vertices
// into TLVertex (plain and with the "ModelWarble" scale) and the warble index reset. d3d.ren 2.1 0x10c50 / 0x10cd0 /
// 0x10d10 (ICL 3.0 -O2 -Qip), soft.ren 2.1 0xf190 / 0xf210 / 0xf230 (-O2 -Qip -Qrcd: the (int) conversion without the
// truncating control word); no matching copies in the SDK 24.2a builds.
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the projection is the released AppHeaders
// MatVMul_H (matrix_ops.h) storing its 1/w into rhw; the warble scale is a 32-entry wave table walked one step per vertex
// (VEC_MULSCALAR of the AppHeaders). __fastcall as in the binaries (vertex in ecx, output in edx). The AVP2 seed
// setupmodel.cpp FUN_1000ddc5 is the same projection (NEAR_CODEGEN_ONLY). Names and globals ours; the rest of the
// soft.ren unit is not reconstructed yet. This file builds soft.ren only: the d3d.ren copies belong to the model unit
// 0x10630..0x12c01 and are compiled there (recon/renderer/d3d/d3d_model_core.cpp).
```

## src/renderer/common/drawsprite.cpp

Lines 3–11

```cpp
// OURS: r_ProjectSpriteVerts name and loop body; verified with scripts/build_renderer.py at d3d.ren 2.1 0x2e7b0.
// Blood II reconstruction -- LT1 renderer sprite source candidate. Original-source ancestry is AVP2/Jupiter,
// adapted as ordinary C++ to B2.1 D3D/software and compiled under SDK 24.2a. The software list passes
// match strictly in both images; the D3D branches share both draw paths; all local layouts, function identities, and semantic branches remain labeled OURS/provisional.
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the body is the released AppHeaders
// MatVMul_InPlace_H (matrix_ops.h, inlined by the compiler: the right-deep evaluation of the y row and the double spill
// are that inline's code) in an `if(n) do {} while(--n)` loop (the while(n--) forms set the counter up differently).
// The AVP2 seed drawsprite.cpp FUN_1002eaf0 is the same function (NEAR_CODEGEN_ONLY 0.97). Name ours; the rest of the
// remaining large draw bodies below are best-effort reconstruction.
```

Lines 1130–1131

```cpp
    // SDK software has the same TLVertex/polyclip reference ABI. The six
    // identities are static role mappings; their allocator context remains unproven.
```

### Notes from the comment pass of 2026-12-23

- SDK 24.2a texture dimension reads at 0x2a9d0 and 0x2c590 reach the texture node through RTexture_t +0x18. The bind at 0x2aa44 calls 0x248f0.
- The SDK addresses the two corner-order arrays at 0x33ac0 and 0x33ad0. The corresponding Linux addresses are 0x4c6d8 and 0x4c6e8, and retail D3D VAs 0x1004ea70 and 0x1004ea80.

## src/renderer/common/lt1_project_vertex.h

Lines 2–8

```cpp
// OURS: header name, the PROJECTVERTEX_FN packaging macro and this commentary. The camera-to-screen projection
// ProjectVertexToScreen (provenance: recon/renderer/common/project_screen.cpp, binary-guided; names OURS). Evidence
// (B2 d3d.ren 2.1): the polygrid body expands it inline in its crossing-triangle loop (0x2c423..), and the units that
// see this definition also compile its out-of-line copy (the kept one is 0xaaf0): its lone 1.0 packet sits right after
// the clipper copies' packets in the polygrid pool (0x10058e94) and after the SetupTransformation copy in the
// line-system pool (0x10058dc0). ICL 3.0 compiles that copy because an extern declaration precedes the inline
// definition (an inline definition alone leaves no copy when every call is expanded; measured 2026-10-14).
```

## src/renderer/common/project_screen.cpp

Lines 5–6

```cpp
// Strictly verified by scripts/build_renderer.py: Blood II 2.1 d3d.ren 0xaaf0 and soft.ren 0x12a30;
// SDK 24.2a d3d.ren 0x22450. The SDK soft standalone copy remains unproven.
```

Lines 19–20

```cpp
// OURS: provisional name for the no-divide camera transform. Strict B2 D3D 0x3b010
// and soft 0x12aa0; SDK copies are unproven. The body uses released matrix_ops.h.
```

## src/renderer/common/setupmodel.cpp

Lines 1–8

```cpp
// Blood II reconstruction -- LT1 software renderer, model set-up unit (partial): the bounding-sphere test against the
// six view planes that yields a model's clip flags. soft.ren 2.1 0x1ac70 (ICL 3.0 -O2 -Qip). The d3d.ren 2.1 copy
// (0x2a1c0) is built with the particle-system unit it belongs to (recon/renderer/d3d/d3d_particles.cpp, where it is
// also inlined); the SDK 24.2a builds have no copy that matches (ICL 2.4 output differs; not searched further).
// OURS: written from the binary (the AVP2 seed setupmodel.cpp FUN_1000b63b is the same algorithm, paired
// NEAR_CODEGEN_ONLY 0.97 by the sweep). The plane pointer is stepped (indexing the array gives different code); the flag
// bits are the clip planes' (1 near, 2 far, 4 left, 8 top, 0x10 right, 0x20 bottom; d3d_clip.cpp). Name ours. The rest of
// this unit is not reconstructed yet.
```

## src/renderer/common/visit_pvs.cpp

Lines 5–6

```cpp
// VisitPVS entry and recursive continuation are EXACT_MATCH on all four renderer images.
// Claims are accepted only through the unchanged all-eight gate; empty software callbacks remain ambiguous.
```

## src/renderer/common/w_get_light_val.cpp

Lines 1–1

```cpp
// BINARY_GUIDED, B2 d3d.ren 2.1 RVA 0x0fde0 (strict in B2 and SDK 24.2a since 2026-10-09).
```

## src/renderer/common/tagnodes.cpp

Lines 8–11

```cpp
// Verification by unchanged scripts/build_renderer.py: wrapper is EXACT_MATCH at d3d.ren 2.1 0x40720 and SDK 24.2a 0x36320. The static
// r_VLTagPolies driver is EXACT_MATCH at 0x40340 / SDK 0x35f20 after the all-eight gate.
// Phase 9: leaf collector is strict on both D3D images; visible collector is strict on all four images.
// Callback labels and the output-bound representation remain OURS; software leaf collector is unproven.
```

Lines 277–286

```cpp
// SOURCE RECOVERY 2026-10-07. Everything below is BINARY_DECOMPILED, names OURS.
// D3D 2.1: attachments 0x3f370..0x3f3ef; leaf tag 0x3f490..0x3f813;
// BSP prepass 0x3f820..0x3fdcf; ordered draw 0x3fdd0..0x40333.
// Layouts agree with engine de_world_lt1.h; copied field names are not original symbols.
// OURS: prepass and ordered traversal are EXACT_MATCH on retail and SDK D3D after the all-eight gate.
// Leaf tagging is EXACT_MATCH on both D3D images after the unchanged all-eight publication gate.
// Shared VisitPVS traversal proof is recorded in visit_pvs.cpp.
// Software attachment/collector/leaf callback variants follow native request-proven entries.
// The software visibility driver remains UNPROVEN. Software BSP and complete world-tag/draw
// wrappers are EXACT_MATCH on both software images after the unchanged all-eight publication gate.
```

### Notes from the comment pass of 2026-12-23

- The soft BSP clipping locals Shogo calls `i` and `dot` are at retail RVAs 0x5c630 and 0x5c634 and SDK RVAs 0x58620 and 0x58624. The preceding working copy is at retail 0x5c5d0 and SDK 0x585c0.
- The software master-palette slot is RenderDLLSetup +0x68. Its shared constant-return body is at retail 0x27c10 and SDK 0x21f80.

## src/renderer/d3d/d3d_clip.cpp

Lines 7–11

```cpp
// The UV/specular callbacks (0x51d0/0x51f0/0x5200) and the colour shift (0x5210) moved to the model-draw unit
// drawmodel.cpp (lane opus-fallback). Retail clipper identities now belong to that unit; SDK plain clippers
// remain here. Retail 0x50f0 is the model unit's template instance, including its .data1+0x48 references.
// This file builds for the two SDK images only.
// Verified with scripts/build_renderer.py; SDK projection copy remains unproven.
```

## src/renderer/d3d/d3d_clipper.h

Lines 5–16

```cpp
//
// Evidence that these bodies were visible to their callers (not only declared):
//  - d3d.ren 2.1 (ICL 3.0 -Qip): 16 world/sky/sprite/model bodies contain the whole d3d_ClipPolygon expansion with all
//    six clippers inlined (g_nClipTests 0x100529f8 incremented six times per expansion; 0xe680 0x16a40 0x1a448
//    0x22ae4 0x2a360 0x2ce30 0x2e7f0 0x307b8 0x337a0 0x37b60 0x3b0a0 0x3c3f0 0x6d10 0x95a0 0xcb80 0x17dc0). The only
//    out-of-line clippers (0x40a0..0x4e30) follow the two model fallback bodies (0x1000, 0x26d0) that call them, and the
//    only out-of-line d3d_ClipPolygon (0x9290) calls them.
//  - SDK 24.2a d3d.ren (ICL 2.4): world bodies inline the d3d_ClipPolygon flag tests but call the clippers 0x97b0..
//    (e.g. 0xf5e0). OURS: D3D_CLIPPER_SDK_TEMPLATES enables the template copies evidenced by the SDK
//    sky unit's pool. The other SDK users retain their declarations pending separate unit evidence.
//  - Compiling the same body with the clippers visible reproduces the 2.1 inline expansion; with them visible ICL also
//    inlines them into an out-of-line d3d_ClipPolygon, which 0x9290 does not -- that unit only declares them.
```

Lines 29–31

```cpp
// Retail identity recovery (lane sol-twins): DoClip<C,TLVertex> is the native
// unit-A form, from Johnson Engine Tools/shared/engine/3d_ops.h, LT1 plane math.
// SDK 24.2a keeps plain ClipNear..ClipFar. Line-only consumers use d3d_line_clipper.h.
```

## src/renderer/d3d/d3d_draw.cpp

Lines 1–7

```cpp
// Phase 10: r_ReallyDrawFlatPoly is an ordinary binary-guided reconstruction using
// the existing Jupiter polyclip.h body and released matrix_ops.h. SDK transform and
// clip staging follow the Gouraud TU. See candidates/astra-iclunit/sdk/gouraud/REPORT.md.
// New layout/helper/plane labels are OURS; original names unknown.
// SDK uses six external clippers and inline transforms; B2 expands clipping locally
// and calls the separately verified camera transform. Unused vertex fields remain
// untouched, as in the oracle. No SDK software counterpart is asserted here.
```

## src/renderer/d3d/d3d_dynamic_lightmap.cpp

Lines 1–5

```cpp
// Recovered ordinary source (written-unproven) for d3d.ren 2.1 0x361f0..0x36964 and
// 0x36970..0x369c1. BINARY_DECOMPILED control flow and fields; the smooth
// distance/color algorithm is reconstructed from the instructions. No original
// filename is asserted. The texel anchor and FastLight console name are measured;
// the private field labels and C++ global label are OURS.
```

## src/renderer/d3d/d3d_draw.cpp

Lines 4–6

```cpp
// Merged 2026-10-08: r_QueueFlatPoly (formerly d3d_world_flat_queue.cpp, "OURS: binary-guided ordinary flat
// polygon queue, B2 [169e0,16a3f); native allocation is unchecked") belongs to this unit: r_CalcFillInfo calls
// its -Qip register entry (0x17d65 -> 0x169e4), and it compiles exact only here.
```

## src/renderer/d3d/d3d_lightmap_pages.cpp

Lines 2–2

```cpp
// Blood II 2.1 lightmap page / polygon-lighting unit; verification lives in the immutable search receipt.
```

Lines 10–16

```cpp
// Retail AssignWorldPolyLightmap: recovered full native extent 0x37050..0x37670, including padding.
// SDK 24.2a shares the recovered request, placement, copy and projection algorithm. Its post-decrement
// copy counters and width-before-height source extent are kept under D3D_SDK242. Retail token forms are unchanged.
// SDK call-linked counterparts 30ca4/30e30/30e80/312dc/31950 corroborate page lifecycle and layout.
// SDK PageIn full extent is 0x30e80..0x312d0 (1104 B); the old 1088-B census ended before its final RET.
// SDK Assign matches all instructions except an independent spill/reload swap at +0x2c7/+0x2ca (6 bytes).
// This recovered source is compiled against both renderer oracles; see publication receipt.
```

Lines 587–589

```cpp
// 2026-10-13: B2's d3d_ApplyWorldPolyLights (0x378d0) is the out-of-line copy of an inline function of that unit too
// (its code and FP constants lie between the unit's helpers and its single-pass body; the panning pass calls it); the
// SDK 24.2a build keeps the earlier two-argument definition here for its own (unproven) panning pass.
```

## src/renderer/d3d/d3d_init.cpp

Lines 1–4

```cpp
// OURS: ordinary source proposal for d3d.ren B2.1 RVA 0x1c2d0, extent 0x401.
// The B2.0 body is byte-identical. The routine prints DirectDraw's adapter identity
// (when the query succeeds) and the renderer's already-computed device capability
// flags. Names follow current reconstructed providers; output strings are oracle strings.
```

## src/renderer/d3d/d3d_model_backend.cpp

Lines 4–8

```cpp
// Blood II retail callable extent: stub 0x28440 + register body 0x28444,
// aligned size 3408 bytes. This shadow pass is canonical EXACT_MATCH (392d2430).
// OURS source packaging: merge the measured genuine backend caller into this
// ordinary TU to recover ICL -Qip's native stack stub / EAX register entry.
// The complete original model TU and its exact source spelling remain unknown.
```

Lines 299–303

```cpp
// BINARY_DECOMPILED, written-unproven proposal for B2.1 d3d.ren RVA 0x29190 (0x9b1 bytes).
// This is the per-model texture/render-state orchestration. Geometry submission stays at the
// separately measured helper RVA 0x05250; this unit deliberately does not absorb its large body.
// Names marked OURS are descriptive labels only. Model-instance +0x128 is the renderer-cache
// SharedTexture pointer; the optional transform-view argument remains opaque/provisional.
```

## src/renderer/d3d/d3d_model_core.cpp

Lines 3–11

```cpp
// d3d.ren 2.1 0x10630..0x12c01, SDK 24.2a 0x106e0..0x140c1 (ICL -O1 -Qip). One native unit: the bodies are contiguous
// in this order, r_DrawModel calls the body and the visibility test through their -Qip register entries, and the
// .data1 constants form one run. SDK starts at 0x4d180, with the kept w_GetLightVal word at 0x4d184
// and discarded quat_ConvertToMatrix packet at 0x4d188. Retail starts at 0x57190. The first
// four storage words are file-local, with no reloads across dalloc/dfree. SDK specializes vertex setup
// four ways instead of passing the retail callbacks. The three successor bodies occupy 0x12760..0x13a5f.
// Merged from d3d_model_frame_lighting.cpp, this file, d3d_model_sdk_vertices.cpp,
// d3d_model_shadow_helpers.cpp, d3d_model_module_lifecycle.cpp and the d3d.ren copies of
// the common/drawmodel.cpp callbacks. Provenance notes follow per section. File and Ours names are ours.
```

Lines 141–146

```cpp
// OURS, retail unit shape (measured on d3d.ren 2.1, B2 0x57190..): this object compiles w_GetLightVal's out-of-line
// copy first (its 1.0 is the pool word 0x57190, the copy itself is the kept one at 0xfde0, -O1), then the discarded
// quat_ConvertToMatrix copy (packet 1, 2, 1, 0 at 0x57194). The three lighting functions are inline functions whose
// out-of-line copies (0x10630, 0x10680, 0x10840) are compiled with the default heuristic only, which keeps the large
// light-grid sample a call (0x10a49); the draw body refuses to expand the lighting setup (inline budget). The
// headers come before those definitions, as the copies' compile order requires.
```

Lines 222–230

```cpp
// Blood II reconstruction -- LT1 renderers, model drawing unit (partial): the per-vertex projection of model vertices
// into TLVertex (plain and with the "ModelWarble" scale) and the warble index reset. d3d.ren 2.1 0x10c50 / 0x10cd0 /
// 0x10d10 (ICL 3.0 -O2 -Qip), soft.ren 2.1 0xf190 / 0xf210 / 0xf230 (-O2 -Qip -Qrcd: the (int) conversion without the
// truncating control word); no matching copies in the SDK 24.2a builds.
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the projection is the released AppHeaders
// MatVMul_H (matrix_ops.h) storing its 1/w into rhw; the warble scale is a 32-entry wave table walked one step per vertex
// (VEC_MULSCALAR of the AppHeaders). __fastcall as in the binaries (vertex in ecx, output in edx). The AVP2 seed
// setupmodel.cpp FUN_1000ddc5 is the same projection (NEAR_CODEGEN_ONLY). Names and globals ours. This section is the
// d3d.ren copy of recon/renderer/common/drawmodel.cpp, which keeps the soft.ren build.
```

Lines 315–317

```cpp
// BINARY_GUIDED B2 +0x10840 (1038 bytes). The scene's +0x1c/+0x28 vectors keep
// numeric field labels because the public SceneDesc confirms their locations,
// not their semantic names. 0x10680 is an explicit measured helper boundary.
```

Lines 644–646

```cpp
// compiler). Native reads both V terms before the tu store (fld 0x1005252c/0x10052534 ahead of fstp [edx+0x18]),
// so both texture coordinates are formed in locals before the stores; the offset-first sums give native's x87
// operand order (lane opus-d3d3, measured).
```

Lines 1058–1061

```cpp
// OURS inference. With local negation the static helper cost 297, above the 230 -Qip limit. Native expands
// the transform. Here the caller supplies the negated direction and the helper uses the released vector math.
// Indexed stores in the caller give native's x, z, y negation order and z, y, y first operands in the products.
// Direct vector component stores instead give x, y, z and x-first products (CSE trace, 2026-11-01).
```

Lines 1370–1375

```cpp
// BINARY_DECOMPILED ordinary recovery source, written-unproven.
// B2 shadow ray probe126d0/112B, parallel projection matrix12740/247B,
// and callback selection11210/25B. OURS logical names/formals retain the
// caller's measured values without claiming its native register-entry ABI.
// Probe ignores the direction passed by its caller. Native126d0 always
// traces a vertical 3000-unit segment; only its plane output escapes.
```

Lines 1421–1424

```cpp
// BINARY_DECOMPILED, written-unproven ordinary-source proposal for B2.1
// d3d.ren RVA 0x12840. The function's role as the model handler's PreFrame
// callback is inferred from the measured g_ObjectHandlers row; this name is
// OURS. It resets the model shadow direction data and the two model queues.
```

## src/renderer/d3d/drawmodel.cpp

Lines 1–1

```cpp
// RECONSTRUCTED SOURCE -- NOT original Monolith source. OURS unit name (lane opus-fallback, unit A).
```

Lines 11–21

```cpp
// build (not D3D_SDK242) also holds the object's native instance sequence, in the order of the image: Biased, Clipped,
// the out-of-line copy of r_DrawModelTrisUnclipped<TLVertex> (nothing calls it and the image does not have it; its 0.7
// is the pool entry at 0x5701c), the six DoClip<C,TLVertex> instances (0x40a0..0x4e30), the
// r_ProjectWithBias2<TLVertex,TCoord_NoTranslate> instance (0x50f0), the out-of-line Indexed copy (likewise absent from
// the image), the shift, the callbacks and r_DrawTheModelTris (lane sonnet-meshsubmit, unit-A package). d3d_clip.cpp
// retains the plain clippers and projection for SDK only. Retail clipper locators belong to this unit under
// the DoClip symbols (lane sol-twins). The biased calls at 0x1501, 0x1567, 0x15d6 and 0x1f43 all reach 0x50f0.
// Both projection literals use this object's .data1+0x48 (0x57048). The sprite twin at 0x2e6d0 uses a different pool.
// SDK D3D 24.2a uses paired template instances with UV and specular policies. The six calls at 0x1040 and
// the two indexed calls at 0x7632 and 0x7df2 identify the eight entries. SDK software compiles only the colour
// shift here (not linked there).
```

Lines 119–123

```cpp
// passed in the second callback slot). OURS inference, not a recovered B2 symbol: B2's r_DrawTheModelTris stores the
// two callback addresses of every call as two separate immediates (ICL merges one symbol passed twice into a register
// copy), while the image holds a single body per pair. That is the shape of two identical COMDAT functions folded by
// the linker (identical-COMDAT folding, recorded for the project's LINK in docs/toolchain.md); the bodies here are the
// UV copies above, byte-equal to them. Only the dispatch below uses these two symbols.
```

Lines 288–296

```cpp
// Retail (ICL 3.0) unit A: the six clippers are the native template instances DoClip<C,TLVertex> and the projection is the
// instance r_ProjectWithBias2<TLVertex,TCoord_NoTranslate>, called through the one-line wrapper r_ProjectWithBias<TLVertex>
// (lane sonnet-meshsubmit; measured against B2: the instances, both model templates and r_DrawTheModelTris byte-equal,
// the object's .data1 pool equal to 0x57000..0x5704f). Genuine names: the Sudden Attack 3d_ops.h (the later engine revision,
// assets/external/gh_suddenattack/code/Johnson_Engine/Tools/shared/engine/3d_ops.h: template DoClip<C,V>, the plane
// classes NearZClip, LeftClip, TopClip, RightClip, BottomClip, FarZClip, r_ClipPoly with the order near, left, top,
// right, bottom, far) and the Shogo Mac symbols r_ProjectWithBias<TLVertex> (a 36-byte wrapper) and
// r_ProjectWithBias2<TLVertex,TCoord_NoTranslate>. The definitions of the clip classes, DoClip and d3d_ClipPolygon follow
// r_DrawTheModelTris (OURS packaging, see there).
```

Lines 371–374

```cpp
// Genuine name from glx.ren r_MaskVertColors(TLVertex*, unsigned long) (Shogo Linux: computes the three shifts of the
// current instance colour, then shifts every vertex of the run). Inline here: B2 has no out-of-line copy, evaluates the
// run pointer and count before the GetColorShift calls (inline-argument copies) and calls the shift's register entry
// 0x5214 at every flush site (lane opus-draw2). Loop statement form measured (while + separate decrement); OURS.
```

Lines 587–592

```cpp
// B2 0x1000: genuine r_DrawModelTrisBiased<TLVertex> (glx.ren); OURS label kept (the manifest anchor; the delta
// rename op accepts only accepted rows). The models drawn with the 7.0 depth bias (hook flag 0x40).
// Formals: decal second pass, fully-inside UV callback, camera-space (clipped) UV callback, specular callback, and the
// template-type reference (unread). The setup reads the model through the typed ModelData view (field loads, no
// byte-offset additions; lane opus-iclids): with the byte-offset spelling the entry block's recycled operation ids
// put rhw[] below pVerts[] in the frame (ICL id window), B2 has pVerts[] lowest.
```

Lines 688–692

```cpp
// B2 0x26d0: genuine r_DrawModelTrisClipped<TLVertex> (glx.ren); OURS label kept as above. Models crossing a
// frustum plane. Formals as above. Measured forms (lane opus-draw2, both templates): `while(nTris--)` (glx.ren tests
// the post-decrement, `sub 1; jb`; B2's entry block then matches), the pseudo-index table read first in the setup, and
// the clipped-fan room check as a pointer comparison against pEndVert (B2 scales the count by 32, compares signed).
// Typed ModelData field reads in the setup (lane opus-iclids): they decide the pVerts[]/rhw[] frame order.
```

Lines 793–800

```cpp
// OURS: written-unproven statement forms beyond those measured. Measured against B2 0x5250 (lane sonnet-meshsubmit):
// the vertex base, the node-visibility table and the pseudo-index table are locals set before the index loop (B2 keeps
// them in edi/esi/ebp across the loop and passes the base to every DrawIndexedPrimitive); the colour mask is the
// shared r_MaskVertColors; the decal pass restores the texture blend to MODULATEALPHA. The vertex base is assigned last
// (that order fixes the two spill homes around the colour-mask loop). With it r_DrawTheModelTris is byte-equal to B2,
// and its 0.7 pool entry then sits at the native offset 0x4c of the unit's .data1 only together with the native
// instance sequence of the retail build (REPORT.txt, pool bijection); that is why the previous revision, which had no
// such sequence, assigned the base earlier (8 bytes off).
```

Lines 959–961

```cpp
		// Measured forms (lane sonnet-meshsubmit): `while(nTris--)` as in the clipped templates (glx.ren tests the
		// post-decrement; B2's entry block then matches), and the batch-full flush counts `pVert - verts` (unlike the
		// clipped templates, B2 does not fold the count to the constant 1500 in this route).
```

## src/renderer/d3d/d3d_model_pose.cpp

Lines 9–17

```cpp
// Unit shape: -Qip expands the node routine inside model_CreateTransforms2 (explicit inline) together with the
// conversion and MatMul, while the out-of-line node routine calls them (default heuristic refusals). The conversion
// copy this unit emits is a duplicate COMDAT of the one d3d_model_quat.cpp supplies (linked first, 0x3e1d0); the
// MatMul copy matches 0xfb60 like the other units' copies.
// Pool evidence (.data1 0x592a0..; SDK 0x4f180..): model_CreateTransforms packet 0x592b0, node routine 0x592d8,
// model_CreateTransforms2 0x592f8, model_GetNodeTransform 0x59320, model_InterpolateDVertices 0x59344, at the offsets
// of this unit's packets; the first 16 bytes (0.0f, 0.0f, 1.0f, 0.0f) are unidentified here (ours: the duplicate
// conversion copy's packet; no code reads either). model_CreateTransforms and model_GetNodeTransform are compiled but
// unreferenced in the renderer: the original link dropped them (no code in B2.1 d3d.ren).
```

### Notes from the comment pass of 2026-12-23

- The unlinked identity-parent variant leaves its constants at retail 0x592b0 and SDK 0x4f190. The single-node renderer copy leaves constants at retail 0x59320 and SDK 0x4f200. The deforming-vertex helper has its own constant data at retail 0x59344.

## src/renderer/d3d/d3d_model_quat.cpp

Lines 1–7

```cpp
// BINARY_DECOMPILED written-unproven unit (lane opus-d3d, OURS unit name): the out-of-line copies the model pose
// unit links against. B2 d3d.ren 0x3e1d0 is the LT1 quat_ConvertToMatrixTransposed (Shogo Linux ELF symbol
// quat_ConvertToMatrixTransposed__FPfPA3_f; the engine copy is strict at Server.dll 0x14e40, model_construct.cpp) and
// 0xfb60 the released matrix_ops.h MatMul (SDK 24.2a 0x33cd0 / 0xfae0). The pose unit expands both inside
// model_CreateTransforms2 and emits its own COMDAT copies; this unit, linked first, supplies the kept copy of the
// conversion (its 16-byte .data1 packet is the pool at 0x59290, directly before the pose unit's pool at 0x592a0).
// This is not original Monolith source.
```

Lines 64–64

```cpp
// OURS: replaces the artificial ours_Multiply4x4 identity; retained provider TU is a pool workaround.
```

## src/renderer/d3d/drawmodel.cpp

Lines 1–3

```cpp
// BINARY_DECOMPILED, written-unproven ordinary-source proposal for B2.1
// d3d.ren RVA 0x08990. Native body [0x8990,0x8e8f), 1,279 reachable bytes.
// B2.0 bytes are identical (see evidence_model_shadow_helpers.md).
```

Lines 32–33

```cpp
// Written-unproven ordinary-source restatement of native 0x8520. Its measured
// argument order is source [esp+4], destination [esp+8], float bias [esp+0xc].
```

## src/renderer/d3d/drawpolygrid.cpp

Lines 366–366

```cpp
// OURS: used setup conversion source-form diagnostics.
```

Lines 411–411

```cpp
    // OURS: named dimensions and X/Y/Z initialization reproduce native half-extent scheduling; source spelling unproven.
```

Lines 449–449

```cpp
    // OURS: late drawn-flag assignment matches setup scheduling more closely; original spelling unproven.
```

Lines 742–743

```cpp
// BINARY_DECOMPILED, written-unproven queue drivers. File name OURS.
// B2.1 2a2f0/98 and2cc90/98; SDK ordered queue calls282d0/2a0f0.
```

### Notes from the comment pass of 2026-12-23

- Shogo names the static grid working values in the retail D3D BSS window VA 0x10053718–0x1005373b. The SDK counterpart starts at VA 0x10049708.
- SDK 0x28494 calls the texture bind at 0x248f0, and the pass loop inlines its bind at 0x29f98. The retail environment-map bind expands at 0x2c68d–0x2c7e6.

## src/renderer/d3d/d3d_renderer_tables.cpp

Lines 4–7

```cpp
// OURS: binary-guided renderer data/API closure; written-unproven ordinary source.
// Table records and link storage are ordinary C++ globals. Names marked OURS are provisional.
// Source providers already present in other TUs stay extern here; this TU defines only storage
// with no provider in the current canonical tree.
```

## src/renderer/d3d/d3d_sky_objects.cpp

Lines 3–17

```cpp
//
// Unit (d3d.ren 2.1, one ICL 3.0 -O1 -Qip object, recovered 2026-10-13; formerly d3d_sky_objects.cpp and
// d3d_sky_world.cpp): code 0x1a440..0x1bce6 = r_DrawSkyPoly (stub 0x1a440, register body 0x1a448; -Qip gives
// it register arguments because its one caller is in this unit), the MatVMul_H copy 0x1b940 and r_DrawSkyObjects
// 0x1b9c0. The SDK 24.2a image has the same pair (stub 0x19cf0, objects 0x1a4f0).
// Evidence for the organization (all measured on the image and on ICL traces):
//  - Compile order poly, MatVMul_H, objects: ICL compiles a callee called from a loop of its caller after the caller,
//    but before it when the loop is inside an inlined helper (r_DrawSkyWorldModel below); MatVMul_H, refused in the
//    poly's vertex loop, compiles right after the poly.
//  - .data1 0x10057de0..0x10057e2f in compile order: the d3d_ApplyGouraudPolyLights copy's packet (an external inline
//    function refused at the poly's call site, compiled at its definition and discarded at link), the six clipper
//    copies (d3d_clipper.h), the poly (0.0 of the inlined clippers, 1.0 of the projection), MatVMul_H (1.0) and the
//    objects pass (0.0). Native has four more bytes between the clipper packets and the poly than this source
//    (unexplained; the routines linked from this unit bind at one base either way).
// SDK 0x19cf0 is the public stack entry. The register entry called by the sky walker is 0x19cf8.
```

Lines 221–223

```cpp
// OURS source-form refinement: full 5,376-byte stub-plus-body comparison is byte-equal in scratch. The transform
// loop's post-decrement test restores the count-load/stack-cleanup schedule; guarded do/while projection restores
// the native count register and zero test. Strict target/data/call binding proof belongs to the renderer search.
```

## src/renderer/d3d/d3d_world_material.cpp

Lines 1–5

```cpp
// Recovered ordinary source (written-unproven) for the SDK 24.2a counterparts of the d3d.ren 2.1 fullbrite base and
// single-pass panning passes (SDK reference only; neither body is located). The B2 bodies (0x3b0a0, 0x3c3f0) are in
// the single-pass world polygon unit, d3d_worldpoly_singlepass.cpp (2026-10-13): this file is compiled for the SDK
// image only and keeps its earlier, unproven SDK forms, including the panning pass's per-plane clip helpers (OURS).
// Function and descriptive field labels are OURS. Names and TU boundary are OURS; algorithms measured from the oracle.
```

## src/renderer/d3d/drawworldmodel.cpp

Lines 1–7

```cpp
// BINARY_DECOMPILED, written-unproven LT1 D3D world-model queue/tree unit.
// OURS: merged caller/callee context follows the measured native private
// EAX root argument; no invented register convention is declared.
// OURS: file, private views and helper names. Native B2.1 0x32d40..0x35fb3: the translucent list 0x32d40, its
// tree 0x337a0, d3d_DrawSolidWorldModels 0x35110 and the wrapper 0x35fa0 (SDK 24.2a 0x2dbb0, 0x2e720, 0x2f2d0,
// 0x301b0, same order). The solid drawer lies between the tree and the wrapper and only matches at this unit's -O2.
// This is recovered ordinary source, not original Monolith source.
```

### Notes from the comment pass of 2026-12-23

- The SDK tree at 0x2e720 + 0x865 loads both clipping results before committing either output. SDK 0x2dbb0 saves the view matrix at SP + 0x40 and full transform at SP before calling the tree at 0x2e5c5.
- The SDK routing copy only contributes a plane tolerance at VA 0x1004ef98. Retail's discarded solid walk copy leaves its constants at VA 0x10059028.

## src/renderer/d3d/d3d_worldpoly_singlepass.cpp

Lines 422–424

```cpp
// Source form (OURS, binary-verified, not original text): statement order of the AVP2 sibling FUN_10019923 (copy
// the light position, colours, light-test count, plane distance); at -O1 the vertex pointer and unsigned countdown
// are explicit, the abs is a ternary and the clamps are if/else-if chains stored after all three.
```

## src/renderer/software/soft_device.cpp

Lines 1–10

```cpp
// Blood II reconstruction -- LT1 software renderer: device-state slots (DeleteContext, GetInfoFlags, Start3D, End3D,
// IsIn3D, StartOptimized2D, EndOptimized2D, IsInOptimized2D, SetSoftSky, CreateContext). soft.ren 2.1 0x14280-0x146f6,
// LithTech SDK 24.2a 0x147b0-0x14c19. RESIDUE: CreateContext (vertex intensities of the world BSPs, the six sky box
// polygons) is UNPROVEN: the intensity loops and the frame match, the sky loop keeps a vertex counter where the
// binary iterates on the vertex pointer (docs/seed_pass/renderer_phase3.md).
// OURS: written from the binary (the software renderer keeps no Direct3D device: 3D and optimized 2D are flags, the
// context is a plain allocation, the sky is six texture pointers). DeleteContext, StartOptimized2D and EndOptimized2D
// are the shapes of the compiler pin (recon/renderer_pin/soft_slots.c); the start/end tests are `if(flag) return 0;`
// (Intel stores the tested value back on that path: soft.ren 0x142b9). Names: the RenderStruct slots (d3d_ prefix as
// in the D3D renderer, whose units soft.ren shares).
```

## src/renderer/software/soft_draw.cpp

Lines 4–8

```cpp
// Verification: scripts/build_renderer.py, soft.ren 2.1 and SDK 24.2a; RenderScene EXACT_MATCH.
// Blood II reconstruction -- LT1 software renderer, draw/device unit (partial): BlitToScreen3D (the software renderer
// has no 3D blit: plain blit), the Clear slot (colour-fill blit of the render target) and the frame set-up called by
// Init and RenderScene. soft.ren 2.1 0x23ea0, 0x23ec0, 0x24000, 0x240b0 (ICL 3.0 -O2 -Qip); the device set-up 0x240d0
// of this unit is not reconstructed yet; RenderScene is now strict on both software images.
```

## src/renderer/software/soft_gradients_perspective.cpp

Lines 3–3

```cpp
// SDK 24.2a soft.ren 0x7d00..0x81bf. Init is UNPROVEN (loop scheduling / register residue, see the lane handoff).
```

## src/renderer/software/soft_polyraster.cpp

Lines 7–12

```cpp
// Verification: the five accepted methods EXACT_MATCH on both software images; -GX enables observed exception handling.
// soft-poly-1 lane (OURS, unproven): Step is byte-exact on soft.ren 0xe050 and SDK 0xe2b0; DrawScanLineAffineStipple is
// byte-exact on soft.ren 0xe0d0 (SDK 0xe330 differs in register allocation); DrawTriangle 0xa2d0 is near (scheduling residue).
// DrawTriangle's float->int conversions carry no fldcw in either image: they need -Qrcd, as in the other soft.ren units.
// OURS: Step and DrawScanLineAffineStipple were probably header inlines emitted out of line from DrawTriangleAffine
// (soft.ren 0xc680, single non-inlined call sites 0xdc67 / 0xd8c4); here they are ordinary out-of-line members.
```

## src/renderer/software/soft_scanline.cpp

Lines 5–5

```cpp
// Verification: eight lifecycle records, SLPolygonInit and the active-edge constructor EXACT_MATCH on both software images; Term helpers remain UNPROVEN.
```

## src/renderer/software/soft_stipple.cpp

Lines 4–5

```cpp
// Verification: scripts/build_renderer.py, soft.ren 2.1 and SDK 24.2a.
// Constructors/destructors are EXACT_MATCH; InitStipplePatterns and the emitted private helpers remain UNPROVEN.
```

## src/renderer/software/soft_texture.cpp

Lines 40–41

```cpp
// g_TileRowOffsets[256] 0x10060254 and g_TileOffsets[15][256] 0x1005c654 (ours) are filled by d3d_InitTextureTables 0x25e50,
// not reconstructed here yet: its g_PaletteList / g_TextureList stores come out in a different relocation order (see docs/seed_pass/renderer_phase4.md).
```

## Software renderer units added 2026-12-22

- Shared Direct3D sources (model core and pose, particles, polygrid queues, sky, sprites) also build soft.ren under `RENDERER_SOFT`. Names come from the Shogo Linux `soft.ren` and `glx.ren` symbols; file names of the new units are OURS.
- One option set, `-O2 -Qip -Qrcd -Qmem -GX`, reproduces every newly matched unit of 2.1 except `soft_spans.cpp`, which needs no `-GX`, and `common_init.cpp`, which needs no `-Qmem`: `d3d_Init` is exact without it and wrong with it in both 2.1 (ICL 3.0) and SDK 24.2a (ICL 2.4). The same set makes `RenderTable`, `ProcessScanline`, `r_GetSpecularFromPoint` and `d3d_StrUpper` exact in SDK 24.2a.
- `CSLRenderer` is a unit of its own (0x13620..0x141ff), and `CPolyEdgePerspective` is separate from its base class: joining either pair expands a constructor or method in place that the image calls.
- `DWordClear` is the fill from the surviving LithTech `3d_ops.h`. Its `repnz stosd` (F2 AB) never comes from the compiler, whose own fills are F3 AB.
- Eight 16-byte exit callbacks belong to global and static objects: 0xa0b0..0xa0e0 to the four statics of `DrawTriangleAffine`, 0x14f30 and 0x14f40 to `g_stipple` and `g_stippleSkip`, 0x15d10 and 0x15d20 to `g_slRenderer` and `g_polyRasterize`. The compiler names them after an address in its own memory, so the name differs in every build. `scripts/coff.py` numbers them by their place in the object (`__exit_callback_<n>`) when an object has more than one. All eight have the same bytes; the exact function that registers each one gives its address, and with two addresses swapped that function no longer matches.
- The compiler gives each function its own block of the `.data1` constant section, in definition order. The addresses of these blocks therefore show which functions shared a source file and in which order they stood there.
- Sprites are one unit in every renderer. `r_TransformPoints` belongs to the polygrid unit: soft.ren 0x1ae20 reads its 1.0 from 0x6418c, between `d3d_SetupTransformation` and the clippers. d3d.ren 2.1 keeps it out of line there (0x2cbd0).
- `soft_triangles.cpp` and `soft_polyraster.cpp` were one original file (code 0xa0f0..0xe29f, constants 0x63d40..0x63dff). `CPolyEdgePerspective::Init` belongs with its constructor. Both stay split here; they were split when an alias entry was not yet possible, so a joined unit is worth a try.
- The model transform callbacks are one unit, `d3d_model_core.cpp`, in every renderer; `common/drawmodel.cpp` is gone. Shogo Linux soft.ren has `TransformStartNormal`, `TransformNormal`, `TransformStartWarble`, `TCalcNone` and `TCalcEnvMap` in this order (0x26c04..0x26d04). The two empty ones are folded into one address (soft.ren 0xf180, d3d.ren 0x5200 together with `d3d_CopyNoExtra`, whose name stood for them before).
- Every function of soft.ren 2.1 matches since 2026-12-22.
- `r_RenderWorldModelList` 0x21a80 saves and restores the two camera matrices through one pair of pointers (Linux 0x37005..0x37032, 0x37afc..0x37b18) and uses one `ViewParams` base for its three transforms (Mac 0x167bc..0x167e8). Mixed access through the global spilled a value early and made the frame 8 bytes smaller. The restore helper's boundary is inferred. SDK 24.2a 0x1eed0 stays open.
- The four side clippers of `d3d_clipper.h` store the interpolated depth in `out.z` and read it back for the constrained coordinate, as Shogo Mac does (0x50b8, 0x51b8, 0x52a8, 0x53a0). With a local depth instead, only the frame slots of the software sky extents 0x5ed0 differed.
- `RasterScanline` 0x13b20 (SDK 0x14070) loads the per-pixel slopes before the group steps (Linux 0x29171), and its paired loop reads the low pixel with the previous ramp (Mac 0xe638..0xe6fc). `CGradientsPerspective::Init` 0x7d30 (SDK 0x7eb0) converts through Mac `FloatToFixed16_16`. Both gradient units use the common option set with `-Qmem`; the affine one only in SDK 24.2a. Their constant blocks and that of `RasterScanline` have the two names of one address, each proven by an alias entry.
- `r_ClipPoly<TLVertex>` (Shogo Mac 0x3d3c, 0x17534) is the clip dispatcher of the software sky, polygon set-up and model units (`R_CLIPPOLY_TEMPLATE` in `d3d_clipper.h`).
- The constructor, `Term` and `Clear` of `CSLEdgeTable` stand with `AddPolygon`: together they give the whole constant block, with all nine mip scales, at 0x63ef0 and SDK 0x5fef0.
- `d3d_Init` clears the same seven variables in both renderers. Six are the `g_b...Initted` flags of the console variables, the seventh is `g_nFramesDrawn` (soft.ren 0x3bb20).
- SDK `r_DrawTRW` 0x15540 differs in 19 bytes: the spill of X at 0x15e0e is scheduled later.
- 26 small functions from 0x28630 on are compiler library code: `floor`, `modf`, `sin` and `cos` come from the Intel C++ 3.0 math library (`libmmt.lib`), the others from the VC5 runtime (`LIBCMT.LIB`). The correction record names the library member of each.
- `r_ProcessLight` (0x59e0) and the two node objects were one file in Shogo. The lit polygon declarations of both renderers are in `r_lit_polys.h`.

## Function identity proposals

| Existing symbol | Proposed spelling | Evidence |
|---|---|---|
| `r_DrawModelTrisBiased` | `r_DrawModelTrisBiased` | Shogo glx.ren template symbol and matching biased triangle path in drawmodel.cpp. |
| `r_DrawModelTrisClipped` | `r_DrawModelTrisClipped` | Shogo glx.ren template symbol and matching clipped triangle path in drawmodel.cpp. |
| `r_DrawTheModelTris` | `r_DrawTheModelTris` | Shogo glx.ren call graph, dispatch order and UV callback pairing in drawmodel.cpp. |
| `r_DrawModelShadows` | `r_DrawModelShadows` | Shogo glx.ren and Mac renderer symbols, with auxiliary-pass geometry corroborated in d3d_model_backend.cpp. |
| `r_IsAlphaBlendEnabled` | `ReadModelAlphaBlendState` | Its only state query is Direct3D's D3DRENDERSTATE_ALPHABLENDENABLE. This is a descriptive proposal. |
| `IntersectLine` | `QueryWorldSegment` | Both renderer BSP implementations walk the segment from objectPos to queryPos and return its hit node. This is a descriptive proposal. |
| `ours_ClipLineSegment` | `ClipLineSegment` | d3d_line_clipper.h moves both endpoints against the requested frustum planes. This is a descriptive proposal. |
| `OURS_BlitUV` | `SetBlitUV` | The helper writes tu and tv to one optimized blit vertex. This is a descriptive proposal. |

## src/renderer/common/r_console_vars.h

### Notes from the comment pass of 2026-12-23

- Retail D3D console-variable storage RVAs, omitting the common `g_CV_` prefix: CoolFog 0x52bec, FogEnable 0x52bd8, LightMap 0x4e188, FogNearZ 0x52bd4, FogFarZ 0x4e130, DrawFlat 0x52b60, EnvMapAll 0x52c38, FixTJunc 0x52c58, LightmapsOnly 0x52b58, WarbleScale 0x52c50.
- Additional retail D3D slots: ColorScale 0x52cc0, LightSaturate 0x52c68, FilterOptimized 0x52c5c, WarbleSpeed 0x52c54, EnvPanSpeed 0x4e100, EnvScale 0x52c3c, TripleBuffer 0x52bfc, UseDX6Commands 0x4e11c, InvertHack 0x52bf8, Force1Pass 0x52bf4, MMXRast 0x52be0, RGBRast 0x52be8, RefRast 0x52be4.
- Other retail D3D slots: SkyFogNearZ 0x52bd0, SkyFogFarZ 0x52bcc, MipmapOffset 0x52ba0, LockPVS 0x52bac, DrawEnable 0x4e150, ShowTextureUpload 0x52b9c, ShowFillInfo 0x52b94, DrawParticles 0x4e17c, DrawLineSystems 0x4e184, ShowSplits 0x52b8c, Wireframe 0x52b78, RenderDebug 0x52b68, ShowPolyCounts 0x52b64, GroupOffsets 0x52c00.
- The software-mode flag is at retail D3D RVA 0x52c7c and software RVA 0x3bb1c. Other software RVAs: LightMap 0x37178, SoftBrightScale 0x3bb30, BrightRamps 0x3bae4, LightModels 0x37158, RenderDebug 0x3ba08.

## src/renderer/common/r_world.h

### Notes from the comment pass of 2026-12-23

- Retail D3D world storage RVAs: g_pMainWorld 0x52a60, g_pWorldBsp 0x52a64, g_pSceneDesc 0x52a68, g_pMaxStackPos 0x54fe0, g_pPanningSkyInfo 0x52a70, g_pLMClipVerts 0x54f10 (SDK 0x4af00).
- Retail world counter RVAs: g_nSkyPortals 0x529f0, g_nVisibleLeaves 0x529f4, g_nWorldPoliesDrawn 0x52a10, g_nWorldPoliesProcessed 0x52a0c, g_TriAreaDrawn 0x529e4.

## src/renderer/d3d/d3d_texture.h

### Notes from the comment pass of 2026-12-23

- Retail D3D texture state RVAs: g_NormalTextureStage 0x5307c, g_LightmapTextureStage 0x53078, g_nTextureChanges 0x52934, g_bPowerVR 0x5320c, g_nLightTextureUploads 0x529dc, g_nTextureUploadSaves 0x529e0.
- SDK 24.2a normal stage U and V scales are at RVAs 0x4954c and 0x49548.

## src/renderer/d3d/d3d_device.h

### Notes from the comment pass of 2026-12-23

- Retail device RVAs: g_DeviceList 0x4e0f0, g_pD3DViewport 0x53228, g_pColorControl 0x52af4, g_pZBuffer 0x52af8.
- Retail flag RVAs: g_bGouraudFullbriteCapable 0x53220, g_bLightAddPolyCapable 0x53218, g_bZBufferEnable 0x53234, g_bZBufferHSR 0x53214 (SDK 0x49204), g_bLightmapCapable 0x53224, g_bSinglePassLM 0x5321c, g_bShadowCapable 0x53210.

## src/renderer/common/common_stuff.cpp

### Notes from the comment pass of 2026-12-23

- The console variable tables use 20-byte entries. Retail table RVAs are 0x4e194 in D3D and 0x37184 in software.
- Retail D3D state RVAs: g_CloudMapSize 0x52cac, g_CloudMapMask 0x52ca4, g_pLastCloudMap 0x52ca0, g_CV_OldLightSaturate 0x52c64, g_bLightSaturateInitted 0x52c60, g_CV_EnvMapEnable 0x52c34, g_CurrentWarbleScale 0x52b4c.

## src/renderer/common/r_model.h

### Notes from the comment pass of 2026-12-23

- Retail D3D model RVAs: g_TempWarbleOffset 0x52420 (SDK 0x48414, software 0x3d000), g_ModelWarbleOffset 0x52428 (software 0x3d008), g_ModelWarbleTableDiff 0x5242c, g_ModelWarbleTable 0x524ac.
- Environment U/V scales are at 0x5252c and 0x52530. U/V offsets are at 0x52538 and 0x52534, respectively.
- Other retail D3D RVAs: g_nModelTrisDrawn 0x52a04, g_LodNum 0x52410, g_pModel 0x5241c, g_pInstance 0x52418, g_pTracker 0x52414.

## src/renderer/common/lt1_light_grid_sample.h

### Notes from the comment pass of 2026-12-23

- Retail D3D inlines the grid sample in r_DrawSprite at 0x30bff–0x31433. The colour helper at 0x2e4c0 calls the out-of-line 0xfde0 copy. The inline variant's constants follow the clippers at VA 0x10058f7c.

## src/renderer/common/lt1_object_transform.h

### Notes from the comment pass of 2026-12-23

- The polygrid and line-system constant tables contain the transform's 100000, 0, 1, and -100000 values at VAs 0x10058e5c and 0x10058db0. The retail D3D out-of-line copy is at 0xad10.

## src/renderer/d3d/d3d_texture.cpp

### Notes from the comment pass of 2026-12-23

- Retail texture code occupies d3d.ren 0x1f5b0–0x22a00. SDK 24.2a places its counterpart at 0x1e100–0x21470.

## src/renderer/common/transform.cpp

### Notes from the comment pass of 2026-12-23

- Retail software places the quaternion converter and object transform in separate units, with separate constant pools. Retail D3D places the out-of-line converter immediately before its caller in one unit.

## src/renderer/common/r_sprite_transform.h

### Notes from the comment pass of 2026-12-23

- The software polygrid transform at 0x1ae20 uses the 1.0 constant at 0x6418c. In retail D3D the corresponding constant for the shared copy is at 0x58ec0.

## src/renderer/d3d/d3d_gouraud_lights.h

### Notes from the comment pass of 2026-12-23

- Inlined dynamic-light colour helpers leave the constant packets at sky VA 0x10057de0 and Gouraud VA 0x10058d40. The retained copy is in the panning sky region at RVA 0x9000.
