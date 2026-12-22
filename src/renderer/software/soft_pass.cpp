// Shogo Mac soft_drawmain.cpp contains r_SoftwareDraw and its dispatch helpers.
// Blood II soft.ren 0x15a80..0x15d2f.
#include "soft_polyraster.h"
#include "soft_scanline.h"
#include "r_object.h"
#include "r_object_types.h"
#include "r_world.h"
#include "r_scene.h"
#include "r_world_geometry.h"
#include "3d_ops.h"
#include "r_object_queues.h"
#include "r_lit_polys.h"
#include "StdLithDefs.h"
#include "struct_bank.h"

StructBank g_SLEdgeStructBank, g_SLPolygonStructBank;
CSLEdgeTable *g_pEdgeTable;
// Exit callbacks of the two objects: soft.ren 0x15d10 and 0x15d20.
CSLRenderer g_slRenderer;
CPolyRasterize g_polyRasterize;

// Destination surface and depth buffer for the software pass.
int g_ScreenPitch, g_ScreenPitchWords;
uint8 *g_pScreenBytes;
uint32 g_dwScreenHeight, g_dwScreenWidth, g_dwScreenWidthFixed;
int g_ZPitch, g_ZBPitchDWords;
uint32 *g_pZbuffer;

void r_UpdateBrightScale();
void r_InitSkyClipperPolies();
void r_InitWorldModelList();
void r_TagVisibleLeaves();
void r_RenderWorldModelList();
void r_TermWorldModelList();

void r_RouteWorldPoly(WorldPoly_t *poly)
{
    if(!(poly->m_pSurface->m_Flags & (SURF_INVISIBLE | 0x10)))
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
    r_InitObjectQueues();
    r_InitSkyClipperPolies();
    r_InitLitPolyList();
    r_InitWorldModelList();
    if(g_pSceneDesc->m_DrawMode == DRAWMODE_OBJECTLIST)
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
    r_FlushObjectQueues();
    r_ClearLitPolyList();
}
