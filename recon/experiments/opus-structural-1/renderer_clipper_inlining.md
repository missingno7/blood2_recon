# Renderer: shared clipper inlining + world-unit flags (opus-structural-1, 2026-10-08)

Published (full renderer builds x2, additions only): d3d.ren 199->203, SDK d3d 173->177 strict.
- Cause A (flags): d3d_world_dispatch.cpp and d3d_world_gouraud.cpp are ICL `-O1 -Qip` units (like
  common_draw/surface/clippoly). Gains d3d_SetLightmapStageStates, r_UnsetSinglePassLMStates,
  r_DrawGouraudPolies, r_QueueGouraudPoly in both oracles; r_UpdatePanningSkyUV retained.
  Uniform ranking: d3d_clip/d3d_draw/d3d_init/d3d_texture/d3d_drawstate/objectqueues need -O2;
  common_*, surface, optimizedsurface, particles, lightadd, clippoly, world dispatch/gouraud need -O1.
- Cause B (shared helper visibility): 16 B2 bodies (~100 KB native: 0xe680 0x16a40 0x1a448 0x22ae4
  0x2a360 0x2ce30 0x2e7f0 0x307b8 0x337a0 0x37b60 0x3b0a0 0x3c3f0 0x6d10 0x95a0 0xcb80 0x17dc0) contain
  the full d3d_ClipPolygon + six-clipper expansion (six g_nClipTests increments each). Out-of-line
  clippers 0x40a0.. are called only by the model fallbacks 0x1000/0x26d0 and out-of-line 0x9290.
  SDK (ICL 2.4) inlines d3d_ClipPolygon but calls the clippers. New lowest-layer header
  recon/renderer/include/d3d_clipper.h (bodies once; d3d_clip.cpp / d3d_clippoly.cpp emit the strict
  out-of-line copies from it, neutral). Consumers still declare externs or hand-expand -> follow-up.
- Measured adoption (instructions matched vs native, stack offsets ignored): DrawSkyWorldPoly 34->1180/1562,
  CalcFillInfo 18->561/1420, CalcSkyExtents 77->561/1466 by only including the header.
- r_DrawCachedWorldTextureBatch (0xe680) private candidate (candidates/opus-clip/vG.cpp, ignored scratch):
  1387/1525 instructions modulo slot names. Facts: static (ICL register entry, caller `mov eax,ebx`),
  -O1 -Qip, SetUV(pV,u,v) inline (AVP2 sibling idiom; right-to-left x87), `for(i=n;i;i--)` walkers,
  `if(!g_ClipMask) goto NoClip` textual order. ICL inline budget follows reverse textual call-site order
  (clip-first text => MatVMul inlined, ??_H TLVertex not, as native). Open: stack slot order of
  pVertices/nVerts vs left bInside[50], one hoisted nVerts load. Declaration order and TBAA falsified.
Follow-up (renderer lane, not Opus priority): adopt header in every consumer, replace per-TU
hand-expanded B2 clip copies with calls; decide per-unit -O1/-O2 with the header in place.
