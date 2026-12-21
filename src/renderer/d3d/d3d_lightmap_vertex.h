#ifndef D3D_LIGHTMAP_VERTEX_H
#define D3D_LIGHTMAP_VERTEX_H

#include "r_tl_vertex.h"

// The 0x24-byte FVF 0x244 vertex used by the D3D lightmap passes.
struct WorldLMVertex
{
#ifdef D3D_SDK242
    static WorldLMVertex *GetClipVerts();
#endif
    static void ClipExtra(WorldLMVertex *pPrev, WorldLMVertex *pCur, WorldLMVertex *pOut, float t);

    DVector m_Vec;                      // +0x00
    float rhw;                          // +0x0c
    union
    {
        TLRGB rgb;
        uint32 color;                   // +0x10
    };
    float m_U, m_V;                     // +0x14, +0x18
    float m_LMU, m_LMV;                 // +0x1c, +0x20
};

#endif
