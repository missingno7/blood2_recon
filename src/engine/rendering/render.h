// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (Jupiter/Engine/runtime/kernel/src/sys/win/render.h). See docs/licensing.md.
// OURS: reconstructed render.h API split; the exact Blood II header ownership is not recovered.
// SIBLING_SOURCE_GUIDED: r_GetRenderStruct and r_IsRenderInitted bodies follow Jupiter/Engine/runtime/kernel/src/sys/win/render.h.
#ifndef ENGINE_RENDER_ACCESSORS_LT1_H
#define ENGINE_RENDER_ACCESSORS_LT1_H
inline RenderStruct_t *r_GetRenderStruct() { return &g_Render; }
inline BOOL r_IsRenderInitted() { return g_Render.m_bInitted; }
#endif
