// Reconstructed B2.1 d3d.ren body [0x241d0,0x24692), padded extent through 0x2469f.
// OURS file/ABI/type labels are retained; genuine sibling identity is r_ProcessLight(DObject *).
// BINARY_DECOMPILED, with Shogo Linux/Mac statement and helper ancestry. The body
// assigns a dynamic light to BSP polygons whose plane and vertex bounds meet
// the native sphere tests, then records per-frame LightLink/LitPoly_t ownership.
#include "r_slots.h"
#include "r_dynamic_light.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "r_lighting.h"
#include "r_world.h"
#include "lt1_segment_query.h"
#include "counter.h"
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"
#include "r_scene.h"
#include "r_lit_polys.h"

typedef char DynamicLightObjectSize[(sizeof(DObject)==0x128)?1:-1];
typedef char DynamicLightSize[(sizeof(DynamicLight_t)==0x12c)?1:-1];
typedef char LightAddVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char LightAddVertexOffset[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char LightAddNodeSize[(sizeof(Node_t)==0x34)?1:-1];
typedef char LightAddLinkSize[(sizeof(LightLink)==8)?1:-1];
typedef char LightAddLitPolySize[(sizeof(LitPoly_t)==8)?1:-1];

#include "ours_light_poly_bounds.h"

// Genuine sibling identity: r_ProcessLight(DObject *); existing OURS B2 ABI/locator retained.
// Shogo Linux's pending range [ebp-0xfa0,ebp) is 1000 node pointers, independent of bounds storage.
void r_ProcessLight(DObject *pObject)
{
    CountAdder profile(g_pSceneDesc->m_pTicks_Lighting);
    DynamicLight_t *pLight = (DynamicLight_t *)pObject;
    Node_t *pending[1000];
    Node_t **pPending;
    Node_t *pNode;

    if(!g_CV_DynamicLight || (pLight->m_Flags & FLAG_FOGLIGHT))
        return;

    if(!(pLight->m_Flags & FLAG_ONLYLIGHTWORLD) && g_nVisibleLights < 0x28)
        g_VisibleLights[g_nVisibleLights++] = pLight;

    pPending = pending;
    pNode = g_pWorldBsp->m_RootNode;
    for(;;)
    {
        while(pNode->m_Flags & (NF_IN|NF_OUT))
        {
            if(pPending == pending)
                return;
            pNode = *--pPending;
        }

        DPlane *pPlane = pNode->m_pPlane;
        float planeDistance = pPlane->m_Normal.x * pLight->m_Pos.x;
        planeDistance += pPlane->m_Normal.y * pLight->m_Pos.y;
        planeDistance += pPlane->m_Normal.z * pLight->m_Pos.z;
        planeDistance -= pPlane->m_Dist;

        if(planeDistance < -pLight->m_LightRadius)
        {
            pNode = pNode->m_Sides[0];
            continue;
        }
        if(planeDistance > pLight->m_LightRadius)
        {
            pNode = pNode->m_Sides[1];
            continue;
        }

        WorldPoly_t *pPoly = pNode->m_pPoly;
        if(!r_DoesLightTouchPoly(pLight, pPoly, planeDistance))
        {
            ++g_nLightRejections;
        }
        else
        {
            if(!pPoly->m_pLightLinks)
            {
                LitPoly_t *pLit;
                if((pLit = (LitPoly_t *)sb_Allocate(&g_LitPolyBank)) != 0)
                {
                    pLit->m_pPoly = pPoly;
                    pLit->m_pNext = g_LitPolyHead;
                    g_LitPolyHead = pLit;
                }
            }

            LightLink *pLink;
            if((pLink = (LightLink *)sb_Allocate(&g_LightLinkBank)) != 0)
            {
                pLink->m_pLight = pLight;
                pLink->m_pNext = pPoly->m_pLightLinks;
                pPoly->m_pLightLinks = pLink;
            }
        }

        *pPending++ = pNode->m_Sides[1];
        pNode = pNode->m_Sides[0];
    }
}
