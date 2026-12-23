// Clips sky portals to screen extents and draws sky objects through the resulting view.
// Original file name unknown. The related Shogo Mac sky code is in drawsky.cpp.
// Retail d3d.ren 0x2ce30 and 0x2e280. SDK 24.2a 0x2a260 and 0x2a770.
// Reconstructed source, not original Monolith source.

#include "r_slots.h"
#include "r_world_geometry.h"
#include "d3d_clip_state.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "r_scene.h"
#include "ours_lt1_view_params.h"
#include <stddef.h>
#include "matrix_ops.h"
#include "3d_ops.h"
#define ASSERT(exp) ((void)0)
#include "struct_bank.h"

typedef char OursSkyAssert_Vertex[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char OursSkyAssert_Poly[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char OursSkyAssert_Pos[(offsetof(ViewParams_t,m_Pos)==0x3b4)?1:-1];
typedef char OursSkyAssert_SkyPos[(offsetof(ViewParams_t,m_SkyViewPos)==0x3c0)?1:-1];

// Each link holds a sky-portal WorldPoly_t.
DLink g_SkyClipperPolies;
// Shogo software reserves 100 vertices here. Blood II also allocates a separate stack buffer.
TLVertex g_SkyClipVerts[100];
ViewParams_t g_SkyParams;
float g_SkyMinX, g_SkyMinY, g_SkyMaxX, g_SkyMaxY;

// Keep d3d_clipper.h here for the sky unit's constants to match.
#ifdef D3D_SDK242
#define D3D_CLIPPER_SDK_TEMPLATES
#elif defined(RENDERER_SOFT)
#define R_CLIPPOLY_TEMPLATE
#endif
#include "d3d_clipper.h"
extern int r_InitFrustrum2(ViewParams_t *, ViewBoxDef_t *, float, float, float, float,
                           DVector *, DRotation *, DVector *);


void r_InitSkyClipperPolies()
{
    dl_TieOff(&g_SkyClipperPolies);
}

// Shogo names this helper. The software copy at 0x5e60 queues bare links for r_CalcSkyExtents.
void r_QueueSkyClipperPoly(WorldPoly_t *pPoly)
{
    DLink *pLink;
    if ((pLink = (DLink *)sb_Allocate(&g_DLinkBank)) != 0)
    {
        pLink->m_pData = pPoly;
        dl_Insert(&g_SkyClipperPolies, pLink);
    }
}

#ifndef RENDERER_SOFT
void r_TermSkyClipperPolies()
{
    DLink *pLink = g_SkyClipperPolies.m_pNext;
    while (pLink != &g_SkyClipperPolies)
    {
        DLink *pNext = pLink->m_pNext;
        sb_Free(&g_DLinkBank, pLink);
        pLink = pNext;
    }
    dl_TieOff(&g_SkyClipperPolies);
}

#endif

// d3d.ren 2.1 RVA 0x2ce30. Clips and projects portals with at most 50 vertices.
// Returns false for a rectangle less than 0.9 pixels wide or high.
int r_CalcSkyExtents()
{
    TLVertex vertices[50];
    TLVertex *pVerts, *pVert, *pEnd;
    int nVerts, i;
    DLink *pLink, *pNext;
    WorldPoly_t *pPoly;
    DVector vScreen;

    g_SkyMinX = g_SkyMinY = 10000.0f;
    g_SkyMaxX = g_SkyMaxY = -10000.0f;

    for(pLink = g_SkyClipperPolies.m_pNext; pLink != &g_SkyClipperPolies; pLink = pNext)
    {
        pPoly = (WorldPoly_t *)pLink->m_pData;
        for(i=0; i < pPoly->m_nVertices; i++)
            MatVMul_H(&vertices[i].m_Vec, &g_ViewParams.m_mView, pPoly->m_Vertices[i].m_pPoint);

        pVerts = vertices;
        nVerts = pPoly->m_nVertices;
#ifdef RENDERER_SOFT
        if(r_ClipPoly(ALL_CLIP_FLAGS, &pVerts, &nVerts))
#else
        if(d3d_ClipPolygon(ALL_CLIP_FLAGS, &pVerts, &nVerts))
#endif
        {
            pEnd = pVerts + nVerts;
            for(pVert = pVerts; pVert != pEnd; pVert++)
            {
                MatVMul_H(&vScreen, &g_ViewParams.m_DeviceTimesProjection, &pVert->m_Vec);
                g_SkyMinX = DMIN(g_SkyMinX, vScreen.x);
                g_SkyMinY = DMIN(g_SkyMinY, vScreen.y);
                g_SkyMaxX = DMAX(g_SkyMaxX, vScreen.x);
                g_SkyMaxY = DMAX(g_SkyMaxY, vScreen.y);
            }
            ++g_nSkyPortals;
        }

        pNext = pLink->m_pNext;
        sb_Free(&g_DLinkBank, pLink);
    }

    g_SkyClipperPolies.m_pPrev = &g_SkyClipperPolies;
    g_SkyClipperPolies.m_pNext = &g_SkyClipperPolies;
    return (g_SkyMaxX - g_SkyMinX > 0.9f) && (g_SkyMaxY - g_SkyMinY > 0.9f);
}

static float r_LerpSkyWindow(float start, float end, float amount)
{
    return start + (end - start) * amount;
}

// d3d.ren 2.1 RVA 0x2e280. Keep the divisions in this form so the sky projection matches.
void r_DrawSky()
{
    float width, height;
    float left, top;
    float xMin, yMin, xMax, yMax;
    ViewBoxDef_t skyBox;

    if (!g_CV_DrawSky)
        return;
    if (g_pSceneDesc->m_nSkyObjects <= 0)
        return;
    if (!r_CalcSkyExtents())
        return;

    left = (float)g_ViewParams.m_Rect[0];
    top = (float)g_ViewParams.m_Rect[1];
    width = (float)(g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]);
    height = (float)(g_ViewParams.m_Rect[3] - g_ViewParams.m_Rect[1]);
    xMin = r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.x - g_ViewParams.m_ViewBox.m_WindowSize[0],
                           g_ViewParams.m_ViewBox.m_COP.x + g_ViewParams.m_ViewBox.m_WindowSize[0],
                           (g_SkyMinX - left) / width);
    yMin = -r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.y - g_ViewParams.m_ViewBox.m_WindowSize[1],
                            g_ViewParams.m_ViewBox.m_COP.y + g_ViewParams.m_ViewBox.m_WindowSize[1],
                            (g_SkyMinY - top) / height);
    xMax = r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.x - g_ViewParams.m_ViewBox.m_WindowSize[0],
                           g_ViewParams.m_ViewBox.m_COP.x + g_ViewParams.m_ViewBox.m_WindowSize[0],
                           (g_SkyMaxX - left) / width);
    yMax = -r_LerpSkyWindow(g_ViewParams.m_ViewBox.m_COP.y - g_ViewParams.m_ViewBox.m_WindowSize[1],
                            g_ViewParams.m_ViewBox.m_COP.y + g_ViewParams.m_ViewBox.m_WindowSize[1],
                            (g_SkyMaxY - top) / height);
    skyBox.m_COP.z = 1.0f;
    skyBox.m_COP.y = yMin + (yMax - yMin) * 0.5f;
    skyBox.m_COP.x = xMin + (xMax - xMin) * 0.5f;
    skyBox.m_WindowSize[1] = -(yMax - yMin) * 0.5f;
    skyBox.m_WindowSize[0] = (xMax - xMin) * 0.5f;
    skyBox.m_NearZ = 0.01f;
    skyBox.m_FarZ = g_pSceneDesc->m_FarZ;

    DVector scale(g_CV_SkyScale, g_CV_SkyScale, g_CV_SkyScale);
    r_InitFrustrum2(&g_SkyParams, &skyBox,
                    g_SkyMinX, g_SkyMinY, g_SkyMaxX, g_SkyMaxY,
                    &g_ViewParams.m_SkyViewPos, &g_pSceneDesc->m_Rotation, &scale);
    r_DrawSkyObjects();
}
