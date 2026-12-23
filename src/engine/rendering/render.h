// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (Jupiter/Engine/runtime/kernel/src/sys/win/render.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Renderer accessors. Original header name unknown.
#ifndef ENGINE_RENDER_ACCESSORS_LT1_H
#define ENGINE_RENDER_ACCESSORS_LT1_H
inline RenderStruct_t *r_GetRenderStruct() { return &g_Render; }
inline BOOL r_IsRenderInitted() { return g_Render.m_bInitted; }
#endif
