// Soft 2.1, 0x15a80..0x15d2f. Shogo soft.ren entry points and globals.
// The direct object-list mode draws the list of the scene description instead of the world.
#include "soft_polyraster.h"
#include "soft_scanline.h"
#include "r_object.h"
#include "r_object_types.h"
#include "r_world.h"
#include "r_scene.h"
#include "r_world_geometry.h"
#include "3d_ops.h"

CSLEdgeTable *g_pEdgeTable;
// Exit callbacks of the two objects: soft.ren 0x15d10 and 0x15d20.
CSLRenderer g_slRenderer;
CPolyRasterize g_polyRasterize;

void r_UpdateBrightScale();
void d3d_InitObjectQueues();
void r_InitSkyClipperPolies();
void r_InitLitPolyList();
void r_InitWorldModelList();
void r_TagVisibleLeaves();
void r_RenderWorldModelList();
void r_TermWorldModelList();
void d3d_FlushObjectQueues();
void r_ClearLitPolyList();

void r_RouteWorldPoly(WorldPoly_t *poly)
{
    if(!(poly->m_pSurface->m_Flags & 0x14))
        g_pEdgeTable->AddPolygon(poly, &g_ViewParams, 1);
}

static inline void r_ProcessObjectList(DObject **list, int count)
{
    for(int i=0; i<count; ++i)
    {
        DObject *obj = list[i];
        if(obj)
        {
            int type = obj->m_ObjectType;
            if(type >= 0 && type < NUM_OBJECTTYPES && g_ObjectHandlers[type].m_ProcessObjectFn)
                g_ObjectHandlers[type].m_ProcessObjectFn(obj);
        }
    }
}

void r_SoftwareDraw()
{
    if(!g_pEdgeTable)
    {
        g_pEdgeTable = new CSLEdgeTable;
        g_pEdgeTable->Init(g_dwScreenHeight);
    }
    g_pEdgeTable->Clear();
    g_polyRasterize.SetDestBuffer((WORD *)g_pScreenBytes, g_dwScreenWidth,
        g_dwScreenHeight, g_ScreenPitchWords);
    r_UpdateBrightScale();
    d3d_InitObjectQueues();
    r_InitSkyClipperPolies();
    r_InitLitPolyList();
    r_InitWorldModelList();
    if(g_pSceneDesc->m_DrawMode == 2)
    {
        int *rect = g_ViewParams.m_Rect;
        int left = rect[0];
        int width = rect[2] - left;
        // 0x15bdb..0x15c07: same inline repne stosd fill as the model path.
        for(int y=rect[1]; y<rect[3]; ++y)
            DWordClear(g_pZbuffer + y*g_dwScreenWidth + left, 0xffffffff, width);
        r_ProcessObjectList(g_pSceneDesc->m_pObjectList, g_pSceneDesc->m_ObjectListSize);
    }
    else
        r_TagVisibleLeaves();

    g_slRenderer.Init();
    g_slRenderer.RenderTable(g_pEdgeTable);
    r_RenderWorldModelList();
    r_TermWorldModelList();
    d3d_FlushObjectQueues();
    r_ClearLitPolyList();
}
