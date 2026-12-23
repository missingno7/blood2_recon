#ifndef D3D_TEXTURE_POLY_QUEUE_H
#define D3D_TEXTURE_POLY_QUEUE_H

#include "d3d_polygon_queue.h"
#include "ours_d3d_texture_queue.h"
#include "r_shared_texture.h"
#include "r_object_queues.h"
#include "r_world_geometry.h"
#include "struct_bank.h"

// Queues the polygon by texture. d3d.ren 2.1 RVA 0xc650.
// Keep the early skip so allocation stays in line for the build to match.
inline PolyQ_t *r_SortIntoTextureLists(WorldPoly_t *pPoly, TextureQ_t **ppHead, int iQueue)
{
    SharedTexture *pTexture = pPoly->m_pSurface->m_pTexture;
    TextureQ_t *pTextureQ = pTexture->m_pQueues[iQueue];
    PolyQ_t *pPolyQ;

    if(pTextureQ)
        goto HaveQueue;

    pTextureQ = (TextureQ_t *)sb_Allocate(&g_TextureQBank);
    pTextureQ->m_pTexture = pTexture;
    pTexture->m_pQueues[iQueue] = pTextureQ;
    pTextureQ->m_pPolies = 0;
    pTextureQ->m_pNext = *ppHead;
    *ppHead = pTextureQ;

HaveQueue:
    pPolyQ = (PolyQ_t *)sb_Allocate(&g_PolyQBank);
    pPolyQ->m_pNext = pTextureQ->m_pPolies;
    pTextureQ->m_pPolies = pPolyQ;
    pPolyQ->m_pPoly = pPoly;
    return pPolyQ;
}

#endif
