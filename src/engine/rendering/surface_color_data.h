// Reconstructed source, not original Monolith source.
// Shared 255.0 colour scale (Client.exe 0x7f644). Original header name unknown.
// Variable name is OURS. Original linkage unknown.
#ifndef ENGINE_SURFACE_COLOR_DATA_H
#define ENGINE_SURFACE_COLOR_DATA_H
extern const float g_SurfaceFloatColorScale_OURS;
#include "interface_helpers.h"

// Shogo Mac ColorToWord converts 24-bit colors to the renderer's 5-6-5 or 5-5-5 format.
inline WORD ColorToWord(HDECOLOR color)
{
    if(!g_pCisRenderStruct->GetBufferFormat())
        return (WORD)(((color >> 3) & 0x1F) | ((color >> 5) & 0x7E0) | ((color >> 8) & 0xF800));
    return (WORD)(((color >> 3) & 0x1F) | ((color >> 6) & 0x3E0) | ((color >> 9) & 0x7C00));
}

#endif
