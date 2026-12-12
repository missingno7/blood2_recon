// Recovered ordinary source for the LT1 Direct3D sky visibility pass.
// Names are OURS. Evidence: Blood II 2.1 D3D 0x2ce30..0x2e272 and 0x2e280..0x2e447
// (byte-identical in B2.0), with SDK 24.2a D3D 0x2a260 / 0x2a770 call-linked
// corroboration. The SDK body calls shared clip helpers; B2 inlines their behavior.
// Extra TLVertex attributes do not contribute to the extents result. Their initial stack values are undefined.

#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include <stddef.h>
#include "matrix_ops.h"
#include "3d_ops.h"
#define ASSERT(exp) ((void)0)
#include "struct_bank.h"



struct SkyWorldVertex
{
    DVector *m_pPosition;                    // WorldPoly vertex +0x00
    float m_U, m_V;                           // +0x04, +0x08 (not used by extents)
    uint8 m_Unknown0c[0x0c];                  // +0x0c .. +0x17
};

struct WorldPoly
{
    uint8 m_Unknown00[0x40];
    WORD m_nVertices;                         // +0x40
    WORD m_nExtraVertices;                    // +0x42
    SkyWorldVertex m_Vertices[1];             // +0x44, stride 0x18
};

struct SkyPolyLink
{
    SkyPolyLink *m_pNext;                     // +0x00
    SkyPolyLink *m_pPrev;                     // +0x04
    WorldPoly *m_pPoly;                       // +0x08
};

typedef char OursSkyAssert_Link[(sizeof(SkyPolyLink)==12)?1:-1];
typedef char OursSkyAssert_Vertex[(sizeof(SkyWorldVertex)==0x18)?1:-1];
typedef char OursSkyAssert_Poly[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char OursSkyAssert_Pos[(offsetof(ViewParams,m_Pos)==0x3b4)?1:-1];
typedef char OursSkyAssert_SkyPos[(offsetof(ViewParams,m_SkyViewPos)==0x3c0)?1:-1];

struct LMSceneDesc;
extern LMSceneDesc *g_pSceneDesc;
struct SkySceneDescView
{
    uint8 m_Unknown00[0xa4];
    int m_nSkyObjects;                        // +0xa4
    uint8 m_Unknowna8[0x18];
    float m_FarZ;                             // +0xc0
    uint8 m_Unknownc4[0x0c];
    DRotation m_Rotation;                     // +0xd0
};
extern int g_CV_DrawSky;                      // B2 D3D RVA 0x4e154; OURS label.
extern float g_CV_SkyScale;                   // B2 D3D RVA 0x4e110; OURS label.
ViewParams g_SkyViewParams;                   // B2 D3D RVA 0x53750; OURS label.
extern DMatrix g_ViewMat;                     // B2 D3D RVA 0x52678.
extern TLVertex *g_pClipVerts;                // shared 300-vertex clip-output arena.
extern float g_NearZ, g_FarZ;
extern int g_nClipTests;                      // B2 D3D RVA 0x529f8.
extern int g_nSkyPortals;                     // B2 D3D RVA 0x529f0.
extern StructBank g_DLinkBank;                 // common_draw.cpp; 12-byte queue links.
float g_SkyMinX, g_SkyMinY, g_SkyMaxX, g_SkyMaxY; // OURS names for B2 extents at 0x5374c..0x53740.

// B2: the shared clippers and their dispatcher (d3d_clipper.h), expanded inline in r_CalcSkyExtents. Their copies
// compile first in this unit (their packets head its .data1 at 0x58ed0, as in the other clip units).
// SDK 24.2a: 0x2a260 expands the dispatcher but calls the six plane routines. Their discarded
// template copies leave ten float literals between the extents and draw packets (0x4ee50..0x4ee77).
#ifdef D3D_SDK242
#define D3D_CLIPPER_SDK_TEMPLATES
#endif
#include "d3d_clipper.h"
extern int r_InitFrustrum2(ViewParams *, ViewBoxDef *, float, float, float, float,
                           DVector *, DRotation *, DVector *);
extern void ours_DrawSkyObjects();           // Object-pass body recovered separately.

static SkyPolyLink g_SkyQueueSentinel;

void r_InitSkyClipperPolies()
{
    g_SkyQueueSentinel.m_pNext = &g_SkyQueueSentinel;
    g_SkyQueueSentinel.m_pPrev = &g_SkyQueueSentinel;
}

void r_AddSkyPoly(WorldPoly *pPoly)
{
    DLink *pLink;
    if ((pLink = (DLink *)sb_Allocate(&g_DLinkBank)) != 0)
    {
        pLink->m_pData = pPoly;
        dl_Insert((DLink *)&g_SkyQueueSentinel, pLink);
    }
}

void r_TermSkyClipperPolies()
{
    SkyPolyLink *pLink = g_SkyQueueSentinel.m_pPrev;
    while (pLink != &g_SkyQueueSentinel)
    {
        SkyPolyLink *pPrev = pLink->m_pPrev;
        sb_Free(&g_DLinkBank, pLink);
        pLink = pPrev;
    }
    g_SkyQueueSentinel.m_pNext = &g_SkyQueueSentinel;
    g_SkyQueueSentinel.m_pPrev = &g_SkyQueueSentinel;
}

// B2 0x2ce30: the screen extents of the queued sky-portal polygons. Each polygon goes through the view matrix
// (MatVMul_H) into a 50-vertex local, is clipped by the shared dispatcher against all six planes (inlined with its
// clippers), and its clipped vertices widen the extents through the device projection; the queue links go back to
// the bank. The chained initialisations give B2's store order (MinX, MinY, MaxY, MaxX).
int r_CalcSkyExtents()
{
    TLVertex vertices[50];
    TLVertex *pVerts, *pVert, *pEnd;
    int nVerts, i;
    SkyPolyLink *pLink, *pPrev;
    WorldPoly *pPoly;
    DVector vScreen;

    g_SkyMinX = g_SkyMinY = 10000.0f;
    g_SkyMaxX = g_SkyMaxY = -10000.0f;

    for(pLink = g_SkyQueueSentinel.m_pPrev; pLink != &g_SkyQueueSentinel; pLink = pPrev)
    {
        pPoly = pLink->m_pPoly;
        for(i=0; i < pPoly->m_nVertices; i++)
            MatVMul_H(&vertices[i].m_Vec, &g_ViewMat, pPoly->m_Vertices[i].m_pPosition);

        pVerts = vertices;
        nVerts = pPoly->m_nVertices;
        if(d3d_ClipPolygon(0x3f, &pVerts, &nVerts))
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

        pPrev = pLink->m_pPrev;
        sb_Free(&g_DLinkBank, pLink);
    }

    g_SkyQueueSentinel.m_pNext = &g_SkyQueueSentinel;
    g_SkyQueueSentinel.m_pPrev = &g_SkyQueueSentinel;
    return (g_SkyMaxX - g_SkyMinX > 0.9f) && (g_SkyMaxY - g_SkyMinY > 0.9f);
}

static float r_LerpSkyWindow(float start, float end, float amount)
{
    return start + (end - start) * amount;
}

// Both compilers share the width and height reciprocals across the divisions. Explicit
// reciprocal locals change the SDK x87 order at 0x2a837. The division form is also seen
// in the later Johnson Engine common_draw.cpp d3d_InitViewBox2 (its COP math differs).
// B2 0x2e280 (strict shape): the window lerps run from COP-WindowSize to COP+WindowSize on both axes (no
// COP.y negation; y is negated after the lerp); left/top are converted before the extents' integer
// width/height (the binary reads them straight from memory); COP.z is written before the halved sizes
// (the .data1 constant order 0.0, 1.0, 1.0, 0.5, 0.01 at 0x58f0c follows it). Scene reads are unchecked.
void r_DrawSky()
{
    float width, height;
    float left, top;
    float xMin, yMin, xMax, yMax;
    ViewBoxDef skyBox;

    if (!g_CV_DrawSky)
        return;
    if (((SkySceneDescView *)g_pSceneDesc)->m_nSkyObjects <= 0)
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
    skyBox.m_FarZ = ((SkySceneDescView *)g_pSceneDesc)->m_FarZ;

    DVector scale(g_CV_SkyScale, g_CV_SkyScale, g_CV_SkyScale);
    r_InitFrustrum2(&g_SkyViewParams, &skyBox,
                    g_SkyMinX, g_SkyMinY, g_SkyMaxX, g_SkyMaxY,
                    &g_ViewParams.m_SkyViewPos, &((SkySceneDescView *)g_pSceneDesc)->m_Rotation, &scale);
    ours_DrawSkyObjects();
}
