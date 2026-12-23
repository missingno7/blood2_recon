#ifndef D3D_TEXTURE_POLY_QUEUE_H
#define D3D_TEXTURE_POLY_QUEUE_H

#include "d3d_polygon_queue.h"
#include "ours_d3d_texture_queue.h"
#include "r_shared_texture.h"
#include "r_object_queues.h"
#include "r_world_geometry.h"
#include "struct_bank.h"

// c650: put the poly on its texture's queue for the given queue slot (a new TextureQ_t goes on *ppHead). The native
// layout keeps the TextureQ_t allocation in line, as an early skip produces (a plain if-block is laid out of line).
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
