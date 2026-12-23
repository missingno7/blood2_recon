#ifndef D3D_CACHED_LIGHTMAP_H
#define D3D_CACHED_LIGHTMAP_H

#include "d3d_texture_types.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "r_world_geometry.h"

// Bind a cached lightmap page and account for its first use this frame. Blood II 2.1 0xc6c0.
inline int r_SetLightmap(WorldPoly_t *pPoly)
{
    LMPage_t *pPage = pPoly->m_pLightmapPage;

    if(!pPage)
        return 0;
    if((RTexture_t *)pPage == g_CurTex[g_LightmapTextureStage])
        return 1;

    if(pPage->m_FrameCode != g_CurFrameCode)
    {
        g_pStruct->m_SceneMemory[1] += pPage->m_MemoryUse;
        pPage->m_FrameCode = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(g_LightmapTextureStage, pPage->m_pTexture);
    g_CurTex[g_LightmapTextureStage] = (RTexture_t *)pPage;
    return 1;
}

#endif
