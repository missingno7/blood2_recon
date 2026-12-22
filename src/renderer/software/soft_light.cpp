// Shogo Linux/Mac r_ProcessLight; soft.ren 2.1 RVA 0x59e0. The BSP traversal and the light-link writes follow
// d3d_world_light_add.cpp. In Shogo Linux soft.ren it shares a source file with the two node objects of soft_nodes.cpp.
// It is kept apart (OURS) like the Direct3D version. The file name is OURS too.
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

void r_ProcessLight(LTObject *pObject)
{
    CountAdder profile(g_pSceneDesc->m_pTicks_Lighting);
    DynamicLight *pLight = (DynamicLight *)pObject;
    Node_t *pending[1000];
    Node_t **pPending;
    Node_t *pNode;

    if(!g_CV_DynamicLight || (pLight->m_Flags & 0x80))
        return;

    if(!(pLight->m_Flags & 0x20) && g_nNumObjectDynamicLights < 0x28)
        g_ObjectDynamicLights[g_nNumObjectDynamicLights++] = pLight;

    pPending = pending;
    pNode = g_pWorldBsp->m_pDrawRoot;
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

        if(planeDistance < -pLight->m_Radius)
        {
            pNode = pNode->m_Sides[0];
        }
        else if(planeDistance > pLight->m_Radius)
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
                    LitPoly *pLit;
                    if((pLit = (LitPoly *)sb_Allocate(&g_LitPolyBank)) != 0)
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
