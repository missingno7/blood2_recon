// Shogo Mac places r_ProcessLight alongside the sky code in the drawsky.cpp group.
// Blood II soft.ren 0x59e0.
#include "r_bsp_node.h"
#include "r_dynamic_light.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "r_lighting.h"
#include "r_world.h"
#include "r_scene.h"
#include "counter.h"
#define ASSERT(exp)
#include "struct_bank.h"
#include "r_lit_polys.h"
#include "ours_light_poly_bounds.h"

DynamicLight_t *g_VisibleLights[40];

void r_ProcessLight(DObject *pObject)
{
    CountAdder profile(g_pSceneDesc->m_pTicks_Lighting);
    DynamicLight_t *pLight = (DynamicLight_t *)pObject;
    Node_t *pending[1000];
    Node_t **pPending;
    Node_t *pNode;

    if(!g_CV_DynamicLight || (pLight->m_Flags & FLAG_FOGLIGHT))
        return;

    if(!(pLight->m_Flags & FLAG_ONLYLIGHTWORLD) && g_nVisibleLights < sizeof(g_VisibleLights) / sizeof(g_VisibleLights[0]))
        g_VisibleLights[g_nVisibleLights++] = pLight;

    pPending = pending;
    pNode = g_pWorldBsp->m_RootNode;
    for(;;)
    {
        while(pNode->m_Flags & 3)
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
        }
        else if(planeDistance > pLight->m_LightRadius)
        {
            pNode = pNode->m_Sides[1];
        }
        else
        {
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
}
